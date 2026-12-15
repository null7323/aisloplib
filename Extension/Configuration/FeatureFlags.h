#pragma once

// ============================================================================
//  Extension/FeatureFlags.h
//  特性开关：确定性分桶、白名单、百分比放量与依赖链
//
//  为什么独立成头
//  --------------------------------------------------------------------------
//    手写灰度开关最常见的三个坑：用 rand() 或指针地址分桶（同一用户每次请求
//    结果不同）、把所有匿名用户都塞进同一个空 bucketKey（于是一起开或一起关）、
//    以及开关之间的依赖成环导致求值递归爆栈。本头把求值做成**纯函数**：
//    给定 flagKey / bucketKey / salt 就永远得到同一个桶，与注册顺序、容器布局
//    和线程调度都无关。
//
//  求值优先级（从高到低）
//  --------------------------------------------------------------------------
//    1. 未注册 → 关闭（NotFound）；
//    2. 显式关闭 → 关闭（kill switch，优先级最高）；
//    3. 依赖开关未启用 → 关闭；依赖链成环 → 关闭并标记 DependencyCycle；
//    4. 显式开启 → 开启；
//    5. 命中白名单（UserId / TenantId / BucketKey 精确匹配）→ 开启；
//    6. 配置百分比放量 → 按 FNV-1a 64 的稳定桶判定；
//    7. 否则回落注册时的默认值。
//
//  分桶约定
//  --------------------------------------------------------------------------
//    * 哈希输入为 salt + "|" + 规范化 flagKey + "|" + bucketKey；
//    * bucket = FNV1a64(input) mod 100，命中条件为 bucket 小于百分比；
//    * bucketKey 为空时回退 UserId；两者都空时判定 MissingBucketKey 并回落默认，
//      **绝不做「空串命中」**，避免匿名用户被整体放量；
//    * 百分比 0 恒关、100 恒开，超出 0..100 的配置直接拒绝。
//
//  命名空间按功能命名为 ASL::Configuration，不带 Extension 层。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Configuration
{
    /// <summary>开关命中 / 未命中的原因（便于审计与日志）。</summary>
    enum class FeatureFlagReason : UInt8
    {
        /// <summary>开关未注册。</summary>
        NotFound,
        /// <summary>显式关闭。</summary>
        ExplicitOff,
        /// <summary>依赖开关未启用。</summary>
        DependencyDisabled,
        /// <summary>依赖链成环。</summary>
        DependencyCycle,
        /// <summary>显式开启。</summary>
        ExplicitOn,
        /// <summary>命中白名单。</summary>
        AllowList,
        /// <summary>由百分比放量决定。</summary>
        PercentageRollout,
        /// <summary>默认开启。</summary>
        DefaultOn,
        /// <summary>默认关闭。</summary>
        DefaultOff,
        /// <summary>缺少分桶键，回落默认值。</summary>
        MissingBucketKey
    };

    /// <summary>一次开关求值的上下文。</summary>
    struct FeatureFlagContext
    {
        /// <summary>用户标识。</summary>
        String UserId;
        /// <summary>租户标识。</summary>
        String TenantId;
        /// <summary>分桶键；为空时回退 UserId。</summary>
        String BucketKey;
    };

    /// <summary>开关求值结果。</summary>
    struct FeatureFlagResult
    {
        /// <summary>是否启用。</summary>
        bool Enabled = false;
        /// <summary>决策原因。</summary>
        FeatureFlagReason Reason = FeatureFlagReason::NotFound;
        /// <summary>计算得到的桶号（0..99）。</summary>
        UInt32 Bucket = 0;
        /// <summary>生效的放量百分比。</summary>
        UInt32 Percentage = 0;
    };

    /// <summary>特性开关注册表与求值器。</summary>
    class FeatureFlags final
    {
    private:
        /// <summary>单个开关的规则。</summary>
        struct Rule
        {
            /// <summary>规范化开关名。</summary>
            std::string Key;
            /// <summary>注册时的默认值。</summary>
            bool DefaultEnabled = false;
            /// <summary>是否存在显式覆盖。</summary>
            bool HasExplicit = false;
            /// <summary>显式覆盖值。</summary>
            bool ExplicitEnabled = false;
            /// <summary>是否配置了百分比放量。</summary>
            bool HasRollout = false;
            /// <summary>放量百分比（0..100）。</summary>
            UInt32 Percentage = 0;
            /// <summary>白名单条目。</summary>
            std::vector<std::string> AllowList;
            /// <summary>依赖的开关名；空串表示无依赖。</summary>
            std::string Dependency;
        };

        /// <summary>全部规则。</summary>
        std::vector<Rule> rules_;
        /// <summary>分桶盐值。</summary>
        std::string salt_;
        /// <summary>依赖递归最大深度。</summary>
        static constexpr SizeType MaxDependencyDepth = 32;

        /// <summary>String 转 std::string。</summary>
        /// <param name="text">文本。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStd(const String& text)
        {
            return std::string(text.Data(), text.Length());
        }

        /// <summary>std::string 转 String。</summary>
        /// <param name="text">文本。</param>
        /// <returns>String。</returns>
        [[nodiscard]] static String MakeString(const std::string& text)
        {
            return String(text.data(), text.size());
        }

        /// <summary>去掉首尾空白。</summary>
        /// <param name="text">文本。</param>
        /// <returns>修剪结果。</returns>
        [[nodiscard]] static std::string Trim(const std::string& text)
        {
            std::string::size_type begin = 0;
            std::string::size_type end = text.size();
            while (begin < end && (text[begin] == ' ' || text[begin] == '\t')) { ++begin; }
            while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.substr(begin, end - begin);
        }

        /// <summary>开关名规范化（小写）。</summary>
        /// <param name="key">原始名。</param>
        /// <returns>规范化名；非法时为空。</returns>
        [[nodiscard]] static std::string NormalizeKey(const String& key)
        {
            const std::string trimmed = Trim(ToStd(key));
            if (trimmed.empty()) { return std::string(); }
            std::string result = trimmed;
            for (char& c : result)
            {
                const unsigned char u = static_cast<unsigned char>(c);
                if (u < 0x20 || u == 0x7F) { return std::string(); }
                if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c - 'A' + 'a'); }
            }
            return result;
        }

        /// <summary>查找规则下标。</summary>
        /// <param name="key">规范化名。</param>
        /// <returns>下标；不存在时返回 rules_.size()。</returns>
        [[nodiscard]] std::vector<Rule>::size_type FindIndex(const std::string& key) const
        {
            for (std::vector<Rule>::size_type i = 0; i < rules_.size(); ++i)
            {
                if (rules_[i].Key == key) { return i; }
            }
            return rules_.size();
        }

        /// <summary>查找规则。</summary>
        /// <param name="key">规范化名。</param>
        /// <returns>规则指针；不存在时为空。</returns>
        [[nodiscard]] const Rule* FindRule(const std::string& key) const
        {
            const auto index = FindIndex(key);
            return index == rules_.size() ? nullptr : &rules_[index];
        }

        /// <summary>FNV-1a 64 位哈希。</summary>
        /// <param name="text">输入。</param>
        /// <returns>哈希值。</returns>
        [[nodiscard]] static UInt64 Fnv1a64(const std::string& text)
        {
            UInt64 hash = 14695981039346656037ULL;
            for (const char c : text)
            {
                hash ^= static_cast<UInt64>(static_cast<unsigned char>(c));
                hash *= 1099511628211ULL;
            }
            return hash;
        }

        /// <summary>构造关闭结果。</summary>
        /// <param name="reason">原因。</param>
        /// <returns>结果。</returns>
        [[nodiscard]] static FeatureFlagResult Off(FeatureFlagReason reason)
        {
            FeatureFlagResult result;
            result.Reason = reason;
            return result;
        }

        /// <summary>构造开启结果。</summary>
        /// <param name="reason">原因。</param>
        /// <returns>结果。</returns>
        [[nodiscard]] static FeatureFlagResult On(FeatureFlagReason reason)
        {
            FeatureFlagResult result;
            result.Enabled = true;
            result.Reason = reason;
            return result;
        }

        /// <summary>递归求值；visiting 按值传递，天然避免漏 pop 造成的假环。</summary>
        /// <param name="key">规范化开关名。</param>
        /// <param name="context">上下文。</param>
        /// <param name="visiting">当前依赖链。</param>
        /// <param name="depth">当前深度。</param>
        /// <returns>求值结果。</returns>
        [[nodiscard]] FeatureFlagResult EvaluateInternal(
            const std::string& key, const FeatureFlagContext& context,
            std::vector<std::string> visiting, SizeType depth) const
        {
            if (depth > MaxDependencyDepth ||
                std::find(visiting.begin(), visiting.end(), key) != visiting.end())
            {
                return Off(FeatureFlagReason::DependencyCycle);
            }
            const Rule* rule = FindRule(key);
            if (rule == nullptr) { return Off(FeatureFlagReason::NotFound); }
            visiting.push_back(key);

            if (rule->HasExplicit && !rule->ExplicitEnabled)
            {
                return Off(FeatureFlagReason::ExplicitOff);
            }

            if (!rule->Dependency.empty())
            {
                const FeatureFlagResult dependency = EvaluateInternal(
                    rule->Dependency, context, visiting, depth + 1);
                if (!dependency.Enabled)
                {
                    return dependency.Reason == FeatureFlagReason::DependencyCycle
                               ? Off(FeatureFlagReason::DependencyCycle)
                               : Off(FeatureFlagReason::DependencyDisabled);
                }
            }

            if (rule->HasExplicit && rule->ExplicitEnabled)
            {
                return On(FeatureFlagReason::ExplicitOn);
            }

            const std::string user = ToStd(context.UserId);
            const std::string tenant = ToStd(context.TenantId);
            const std::string bucket = ToStd(context.BucketKey);
            for (const std::string& entry : rule->AllowList)
            {
                if ((!user.empty() && entry == user) ||
                    (!tenant.empty() && entry == tenant) ||
                    (!bucket.empty() && entry == bucket))
                {
                    return On(FeatureFlagReason::AllowList);
                }
            }

            if (rule->HasRollout)
            {
                FeatureFlagResult result;
                result.Percentage = rule->Percentage;
                const std::string bucketKey = bucket.empty() ? user : bucket;
                if (bucketKey.empty())
                {
                    result.Reason = FeatureFlagReason::MissingBucketKey;
                    result.Enabled = rule->DefaultEnabled;
                    return result;
                }
                result.Bucket = BucketOf(MakeString(key), MakeString(bucketKey),
                                         MakeString(salt_));
                result.Enabled = result.Bucket < rule->Percentage;
                result.Reason = FeatureFlagReason::PercentageRollout;
                return result;
            }

            return rule->DefaultEnabled ? On(FeatureFlagReason::DefaultOn)
                                        : Off(FeatureFlagReason::DefaultOff);
        }

    public:
        /// <summary>构造空注册表。</summary>
        FeatureFlags() = default;

        /// <summary>稳定分桶：FNV-1a 64 对输入取模 100。</summary>
        /// <param name="flagKey">开关名。</param>
        /// <param name="bucketKey">分桶键。</param>
        /// <param name="salt">盐值，可为空。</param>
        /// <returns>0..99 的桶号。</returns>
        [[nodiscard]] static UInt32 BucketOf(const String& flagKey,
                                             const String& bucketKey,
                                             const String& salt = String())
        {
            const std::string input = ToStd(salt) + "|" + NormalizeKey(flagKey) +
                                      "|" + ToStd(bucketKey);
            return static_cast<UInt32>(Fnv1a64(input) % 100ULL);
        }

        /// <summary>注册一个开关（重名返回 false，不覆盖已有规则）。</summary>
        /// <param name="key">开关名。</param>
        /// <param name="defaultEnabled">默认值。</param>
        /// <returns>注册成功时 true。</returns>
        bool Register(const String& key, bool defaultEnabled = false)
        {
            const std::string normalized = NormalizeKey(key);
            if (normalized.empty() || FindIndex(normalized) != rules_.size()) { return false; }
            Rule rule;
            rule.Key = normalized;
            rule.DefaultEnabled = defaultEnabled;
            rules_.push_back(std::move(rule));
            return true;
        }

        /// <summary>删除一个开关。</summary>
        /// <param name="key">开关名。</param>
        /// <returns>原本存在时 true。</returns>
        bool Remove(const String& key)
        {
            const std::string normalized = NormalizeKey(key);
            const auto index = FindIndex(normalized);
            if (index == rules_.size()) { return false; }
            rules_.erase(rules_.begin() + static_cast<std::ptrdiff_t>(index));
            return true;
        }

        /// <summary>是否注册了某开关。</summary>
        /// <param name="key">开关名。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool Contains(const String& key) const
        {
            return FindRule(NormalizeKey(key)) != nullptr;
        }

        /// <summary>开关数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return static_cast<SizeType>(rules_.size());
        }

        /// <summary>清空全部开关（保留盐值）。</summary>
        void Clear() noexcept { rules_.clear(); }

        /// <summary>设置分桶盐值。</summary>
        /// <param name="salt">盐值。</param>
        void SetSalt(const String& salt) { salt_ = ToStd(salt); }

        /// <summary>读取分桶盐值。</summary>
        /// <returns>盐值。</returns>
        [[nodiscard]] String Salt() const { return MakeString(salt_); }

        /// <summary>设置显式覆盖（最高优先级的开或关）。</summary>
        /// <param name="key">开关名。</param>
        /// <param name="enabled">开启或关闭。</param>
        /// <returns>开关存在时 true。</returns>
        bool SetExplicit(const String& key, bool enabled)
        {
            const std::string normalized = NormalizeKey(key);
            const auto index = FindIndex(normalized);
            if (index == rules_.size()) { return false; }
            rules_[index].HasExplicit = true;
            rules_[index].ExplicitEnabled = enabled;
            return true;
        }

        /// <summary>清除显式覆盖。</summary>
        /// <param name="key">开关名。</param>
        /// <returns>开关存在时 true。</returns>
        bool ClearExplicit(const String& key)
        {
            const std::string normalized = NormalizeKey(key);
            const auto index = FindIndex(normalized);
            if (index == rules_.size()) { return false; }
            rules_[index].HasExplicit = false;
            rules_[index].ExplicitEnabled = false;
            return true;
        }

        /// <summary>设置百分比放量（0..100）。</summary>
        /// <param name="key">开关名。</param>
        /// <param name="percentage">百分比，超出范围时拒绝且不改动规则。</param>
        /// <returns>配置成功时 true。</returns>
        bool SetRollout(const String& key, UInt32 percentage)
        {
            if (percentage > 100) { return false; }
            const std::string normalized = NormalizeKey(key);
            const auto index = FindIndex(normalized);
            if (index == rules_.size()) { return false; }
            rules_[index].HasRollout = true;
            rules_[index].Percentage = percentage;
            return true;
        }

        /// <summary>清除百分比放量。</summary>
        /// <param name="key">开关名。</param>
        /// <returns>开关存在时 true。</returns>
        bool ClearRollout(const String& key)
        {
            const std::string normalized = NormalizeKey(key);
            const auto index = FindIndex(normalized);
            if (index == rules_.size()) { return false; }
            rules_[index].HasRollout = false;
            rules_[index].Percentage = 0;
            return true;
        }

        /// <summary>追加白名单条目（自动去重）。</summary>
        /// <param name="key">开关名。</param>
        /// <param name="identity">用户 / 租户 / 分桶键原文。</param>
        /// <returns>配置成功时 true。</returns>
        bool AddAllowListEntry(const String& key, const String& identity)
        {
            const std::string normalized = NormalizeKey(key);
            const std::string entry = Trim(ToStd(identity));
            const auto index = FindIndex(normalized);
            if (index == rules_.size() || entry.empty()) { return false; }
            std::vector<std::string>& list = rules_[index].AllowList;
            if (std::find(list.begin(), list.end(), entry) == list.end())
            {
                list.push_back(entry);
            }
            return true;
        }

        /// <summary>清空白名单。</summary>
        /// <param name="key">开关名。</param>
        /// <returns>开关存在时 true。</returns>
        bool ClearAllowList(const String& key)
        {
            const std::string normalized = NormalizeKey(key);
            const auto index = FindIndex(normalized);
            if (index == rules_.size()) { return false; }
            rules_[index].AllowList.clear();
            return true;
        }

        /// <summary>白名单条目数量。</summary>
        /// <param name="key">开关名。</param>
        /// <returns>数量；不存在时返回 0。</returns>
        [[nodiscard]] SizeType AllowListCount(const String& key) const
        {
            const Rule* rule = FindRule(NormalizeKey(key));
            return rule == nullptr ? 0 : static_cast<SizeType>(rule->AllowList.size());
        }

        /// <summary>设置依赖开关；空串表示清除依赖。</summary>
        /// <param name="key">开关名。</param>
        /// <param name="requiresKey">依赖的开关名，允许尚未注册。</param>
        /// <returns>开关存在时 true。</returns>
        bool SetDependency(const String& key, const String& requiresKey)
        {
            const std::string normalized = NormalizeKey(key);
            const auto index = FindIndex(normalized);
            if (index == rules_.size()) { return false; }
            rules_[index].Dependency = NormalizeKey(requiresKey);
            return true;
        }

        /// <summary>检测依赖链是否成环（含自依赖）。</summary>
        /// <param name="key">起始开关名。</param>
        /// <returns>成环时 true。</returns>
        [[nodiscard]] bool HasDependencyCycle(const String& key) const
        {
            std::vector<std::string> visited;
            std::string current = NormalizeKey(key);
            while (!current.empty() && visited.size() <= MaxDependencyDepth)
            {
                if (std::find(visited.begin(), visited.end(), current) != visited.end())
                {
                    return true;
                }
                visited.push_back(current);
                const Rule* rule = FindRule(current);
                if (rule == nullptr || rule->Dependency.empty()) { return false; }
                current = rule->Dependency;
            }
            return false;
        }

        /// <summary>求值一个开关。</summary>
        /// <param name="key">开关名。</param>
        /// <param name="context">上下文。</param>
        /// <returns>是否启用、原因与桶号。</returns>
        [[nodiscard]] FeatureFlagResult Evaluate(const String& key,
                                                 const FeatureFlagContext& context) const
        {
            return EvaluateInternal(NormalizeKey(key), context,
                                    std::vector<std::string>(), 0);
        }

        /// <summary>求值一个开关的布尔结果。</summary>
        /// <param name="key">开关名。</param>
        /// <param name="context">上下文。</param>
        /// <returns>启用时 true。</returns>
        [[nodiscard]] bool IsEnabled(const String& key,
                                     const FeatureFlagContext& context) const
        {
            return Evaluate(key, context).Enabled;
        }
    };
}  // namespace ASL::Configuration
