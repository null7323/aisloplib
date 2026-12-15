#pragma once

// ============================================================================
//  Extension/ConfigProfile.h
//  分层配置合并、占位符插值与配置差异审计
//
//  与现有模块的分工
//  --------------------------------------------------------------------------
//    ASL/Configuration/ConfigurationManager.h 对齐 .NET 的 AppSettings /
//    ConnectionStrings（单张键值表 + XML 配置文件）；Extension/EnvFile.h 解析
//    .env 文本并做一次性的变量展开。两者都没有「多来源按优先级叠加」这一层：
//    真实服务的取值顺序是 defaults 小于 配置文件 小于 环境变量 小于 命令行覆盖。
//    本头补的就是这一层，并提供 .NET IConfiguration 风格的点分键读取。
//
//  规则
//  --------------------------------------------------------------------------
//    * 键大小写不敏感（ASCII 小写规范化），层内同名键后写覆盖先写；
//    * 取值按 Overrides / Environment / File / Defaults 依次回落；
//    * ${Key} 引用同一 profile 的其它键，递归展开；自引用与循环引用保留原文
//      并标记 unresolved，绝不无限递归；未知引用同样保留原文，便于启动自检；
//    * 数值 / 布尔读取要求**整串**可解析，带尾缀的字符串不会被静默截断；
//    * Diff 比较的是插值后的有效值，不是原始文本。
//
//  命名空间按功能命名为 ASL::Configuration，不带 Extension 层。
// ============================================================================

#include "../../ASL/Collections/Dictionary.h"
#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Configuration
{
    /// <summary>配置来源层，数值越大优先级越高。</summary>
    enum class ConfigLayer : UInt8
    {
        /// <summary>代码内置默认值。</summary>
        Defaults = 0,
        /// <summary>配置文件。</summary>
        File = 1,
        /// <summary>环境变量。</summary>
        Environment = 2,
        /// <summary>命令行 / 运行时显式覆盖。</summary>
        Overrides = 3
    };

    /// <summary>配置差异类型。</summary>
    enum class ConfigChangeKind : UInt8
    {
        /// <summary>目标新增了键。</summary>
        Added,
        /// <summary>目标移除了键。</summary>
        Removed,
        /// <summary>有效值发生变化。</summary>
        Modified
    };

    /// <summary>一条配置差异。</summary>
    struct ConfigChange
    {
        /// <summary>键（已小写规范化）。</summary>
        String Key;
        /// <summary>当前有效值；Added 时为空。</summary>
        String OldValue;
        /// <summary>目标有效值；Removed 时为空。</summary>
        String NewValue;
        /// <summary>差异类型。</summary>
        ConfigChangeKind Kind = ConfigChangeKind::Modified;
    };

    /// <summary>分层配置表。</summary>
    class ConfigProfile final
    {
    private:
        /// <summary>单条原始配置。</summary>
        struct Entry
        {
            /// <summary>规范化键。</summary>
            std::string Key;
            /// <summary>原始值（未插值）。</summary>
            std::string Value;
            /// <summary>所属层。</summary>
            ConfigLayer Layer = ConfigLayer::Defaults;
        };

        /// <summary>全部条目。</summary>
        std::vector<Entry> entries_;
        /// <summary>是否启用占位符插值。</summary>
        bool interpolationEnabled_ = true;
        /// <summary>递归展开的最大深度。</summary>
        static constexpr SizeType MaxResolveDepth = 16;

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

        /// <summary>ASCII 小写化。</summary>
        /// <param name="text">文本。</param>
        /// <returns>小写文本。</returns>
        [[nodiscard]] static std::string Lower(const std::string& text)
        {
            std::string result = text;
            for (char& c : result)
            {
                if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c - 'A' + 'a'); }
            }
            return result;
        }

        /// <summary>去掉首尾空白。</summary>
        /// <param name="text">文本。</param>
        /// <returns>修剪结果。</returns>
        [[nodiscard]] static std::string Trim(const std::string& text)
        {
            std::string::size_type begin = 0;
            std::string::size_type end = text.size();
            while (begin < end && (text[begin] == ' ' || text[begin] == '\t' ||
                                   text[begin] == '\r' || text[begin] == '\n')) { ++begin; }
            while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t' ||
                                   text[end - 1] == '\r' || text[end - 1] == '\n')) { --end; }
            return text.substr(begin, end - begin);
        }

        /// <summary>键规范化。</summary>
        /// <param name="key">原始键。</param>
        /// <returns>规范化键；非法时为空。</returns>
        [[nodiscard]] static std::string NormalizeKey(const String& key)
        {
            const std::string trimmed = Trim(ToStd(key));
            if (trimmed.empty()) { return std::string(); }
            for (const char c : trimmed)
            {
                const unsigned char u = static_cast<unsigned char>(c);
                if (u < 0x20 || u == 0x7F) { return std::string(); }
            }
            return Lower(trimmed);
        }

        /// <summary>查找某层内的条目下标。</summary>
        /// <param name="key">规范化键。</param>
        /// <param name="layer">层。</param>
        /// <returns>下标；不存在时返回 entries_.size()。</returns>
        [[nodiscard]] std::vector<Entry>::size_type Find(const std::string& key,
                                                         ConfigLayer layer) const
        {
            for (std::vector<Entry>::size_type i = 0; i < entries_.size(); ++i)
            {
                if (entries_[i].Key == key && entries_[i].Layer == layer) { return i; }
            }
            return entries_.size();
        }

        /// <summary>取得最高优先级的条目。</summary>
        /// <param name="key">规范化键。</param>
        /// <returns>条目指针；不存在时为空。</returns>
        [[nodiscard]] const Entry* Lookup(const std::string& key) const
        {
            const Entry* best = nullptr;
            for (const Entry& entry : entries_)
            {
                if (entry.Key != key) { continue; }
                if (best == nullptr || static_cast<UInt8>(entry.Layer) >
                                           static_cast<UInt8>(best->Layer))
                {
                    best = &entry;
                }
            }
            return best;
        }

        /// <summary>递归展开占位符。</summary>
        /// <param name="raw">原始文本。</param>
        /// <param name="stack">当前访问链（用于循环检测）。</param>
        /// <param name="out">展开结果。</param>
        /// <param name="unresolved">是否保留了未解析占位符。</param>
        void Resolve(const std::string& raw, std::vector<std::string>& stack,
                     std::string& out, bool& unresolved) const
        {
            std::string result;
            std::string::size_type pos = 0;
            while (pos < raw.size())
            {
                const std::string::size_type open = raw.find("${", pos);
                if (open == std::string::npos)
                {
                    result += raw.substr(pos);
                    break;
                }
                result += raw.substr(pos, open - pos);
                const std::string::size_type close = raw.find('}', open + 2);
                if (close == std::string::npos)
                {
                    result += raw.substr(open);
                    unresolved = true;
                    break;
                }
                const std::string reference = Lower(Trim(
                    raw.substr(open + 2, close - open - 2)));
                const Entry* target = reference.empty() ? nullptr : Lookup(reference);
                const bool cyclic = std::find(stack.begin(), stack.end(), reference) !=
                                    stack.end();
                if (target == nullptr || cyclic || stack.size() >= MaxResolveDepth)
                {
                    // 未知、循环或过深：保留原文，绝不静默替换成空串
                    result += raw.substr(open, close - open + 1);
                    unresolved = true;
                }
                else
                {
                    std::string inner;
                    bool innerUnresolved = false;
                    stack.push_back(reference);
                    Resolve(target->Value, stack, inner, innerUnresolved);
                    stack.pop_back();
                    result += inner;
                    if (innerUnresolved) { unresolved = true; }
                }
                pos = close + 1;
            }
            out = result;
        }

        /// <summary>按键取有效值（已插值）。</summary>
        /// <param name="key">规范化键。</param>
        /// <returns>有效值。</returns>
        [[nodiscard]] std::string EffectiveValue(const std::string& key) const
        {
            const Entry* entry = Lookup(key);
            if (entry == nullptr) { return std::string(); }
            if (!interpolationEnabled_) { return entry->Value; }
            std::vector<std::string> stack;
            stack.push_back(key);
            std::string out;
            bool unresolved = false;
            Resolve(entry->Value, stack, out, unresolved);
            return out;
        }

        /// <summary>整串解析整数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="value">解析结果。</param>
        /// <returns>整串可解析且在 Int32 范围内时 true。</returns>
        [[nodiscard]] static bool ParseInt32(const std::string& text, Int32& value)
        {
            if (text.empty()) { return false; }
            errno = 0;
            char* end = nullptr;
            const long long parsed = std::strtoll(text.c_str(), &end, 10);
            if (errno == ERANGE || end != text.c_str() + text.size()) { return false; }
            if (parsed < static_cast<long long>(std::numeric_limits<Int32>::min()) ||
                parsed > static_cast<long long>(std::numeric_limits<Int32>::max()))
            {
                return false;
            }
            value = static_cast<Int32>(parsed);
            return true;
        }

        /// <summary>整串解析浮点数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="value">解析结果。</param>
        /// <returns>整串可解析且为有限值时 true。</returns>
        [[nodiscard]] static bool ParseFloat64(const std::string& text, Float64& value)
        {
            if (text.empty()) { return false; }
            errno = 0;
            char* end = nullptr;
            const double parsed = std::strtod(text.c_str(), &end);
            if (end != text.c_str() + text.size() || !std::isfinite(parsed)) { return false; }
            value = static_cast<Float64>(parsed);
            return true;
        }

    public:
        /// <summary>构造空配置表。</summary>
        ConfigProfile() = default;

        /// <summary>写入一条配置（同层同名键覆盖）。</summary>
        /// <param name="layer">来源层。</param>
        /// <param name="key">键。</param>
        /// <param name="value">原始值，可含 ${Key} 占位符。</param>
        /// <returns>键合法时 true。</returns>
        bool Set(ConfigLayer layer, const String& key, const String& value)
        {
            const std::string normalized = NormalizeKey(key);
            if (normalized.empty()) { return false; }
            const std::string raw = ToStd(value);
            const auto index = Find(normalized, layer);
            if (index == entries_.size())
            {
                Entry entry;
                entry.Key = normalized;
                entry.Value = raw;
                entry.Layer = layer;
                entries_.push_back(std::move(entry));
            }
            else
            {
                entries_[index].Value = raw;
            }
            return true;
        }

        /// <summary>删除某层的一条配置。</summary>
        /// <param name="layer">来源层。</param>
        /// <param name="key">键。</param>
        /// <returns>原本存在时 true。</returns>
        bool Remove(ConfigLayer layer, const String& key)
        {
            const std::string normalized = NormalizeKey(key);
            if (normalized.empty()) { return false; }
            const auto index = Find(normalized, layer);
            if (index == entries_.size()) { return false; }
            entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(index));
            return true;
        }

        /// <summary>读取插值后的有效值。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">找到时写入有效值。</param>
        /// <returns>键存在时 true。</returns>
        [[nodiscard]] bool TryGet(const String& key, String& value) const
        {
            const std::string normalized = NormalizeKey(key);
            if (normalized.empty() || Lookup(normalized) == nullptr) { return false; }
            value = MakeString(EffectiveValue(normalized));
            return true;
        }

        /// <summary>读取有效值，不存在时返回默认值。</summary>
        /// <param name="key">键。</param>
        /// <param name="fallback">默认值。</param>
        /// <returns>有效值或默认值。</returns>
        [[nodiscard]] String Get(const String& key, const String& fallback) const
        {
            String value;
            return TryGet(key, value) ? value : fallback;
        }

        /// <summary>查询某个键的生效来源层。</summary>
        /// <param name="key">键。</param>
        /// <param name="layer">生效层。</param>
        /// <returns>键存在时 true。</returns>
        [[nodiscard]] bool TryGetLayer(const String& key, ConfigLayer& layer) const
        {
            const Entry* entry = Lookup(NormalizeKey(key));
            if (entry == nullptr) { return false; }
            layer = entry->Layer;
            return true;
        }

        /// <summary>是否包含键。</summary>
        /// <param name="key">键。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool Contains(const String& key) const
        {
            return Lookup(NormalizeKey(key)) != nullptr;
        }

        /// <summary>全部键（已小写规范化并按字典序排列）。</summary>
        /// <returns>键列表。</returns>
        [[nodiscard]] Collections::List<String> Keys() const
        {
            std::vector<std::string> keys;
            for (const Entry& entry : entries_) { keys.push_back(entry.Key); }
            std::sort(keys.begin(), keys.end());
            keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
            Collections::List<String> result;
            for (const std::string& key : keys) { result.Add(MakeString(key)); }
            return result;
        }

        /// <summary>插值后的全量快照。</summary>
        /// <returns>键到有效值的字典。</returns>
        [[nodiscard]] Collections::Dictionary<String, String> Snapshot() const
        {
            Collections::Dictionary<String, String> result;
            const Collections::List<String> keys = Keys();
            for (SizeType i = 0; i < keys.Count(); ++i)
            {
                result.Add(keys[i], MakeString(EffectiveValue(ToStd(keys[i]))));
            }
            return result;
        }

        /// <summary>合并后键的数量。</summary>
        /// <returns>去重后的键数量。</returns>
        [[nodiscard]] SizeType Count() const { return Keys().Count(); }

        /// <summary>清空全部条目（保留插值开关）。</summary>
        void Clear() noexcept { entries_.clear(); }

        /// <summary>开关占位符插值。</summary>
        /// <param name="enabled">是否启用。</param>
        void SetInterpolationEnabled(bool enabled) noexcept
        {
            interpolationEnabled_ = enabled;
        }

        /// <summary>插值是否启用。</summary>
        /// <returns>启用时 true。</returns>
        [[nodiscard]] bool IsInterpolationEnabled() const noexcept
        {
            return interpolationEnabled_;
        }

        /// <summary>是否存在未解析的占位符（未知键、循环引用或深度超限）。</summary>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool HasUnresolvedPlaceholders() const
        {
            const Collections::List<String> keys = Keys();
            for (SizeType i = 0; i < keys.Count(); ++i)
            {
                const std::string value = EffectiveValue(ToStd(keys[i]));
                if (value.find("${") != std::string::npos) { return true; }
            }
            return false;
        }

        /// <summary>整串读取 Int32。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">解析结果。</param>
        /// <returns>存在且整串可解析时 true。</returns>
        [[nodiscard]] bool TryGetInt32(const String& key, Int32& value) const
        {
            const Entry* entry = Lookup(NormalizeKey(key));
            if (entry == nullptr) { return false; }
            return ParseInt32(Trim(EffectiveValue(entry->Key)), value);
        }

        /// <summary>整串读取 Float64。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">解析结果。</param>
        /// <returns>存在且整串可解析时 true。</returns>
        [[nodiscard]] bool TryGetFloat64(const String& key, Float64& value) const
        {
            const Entry* entry = Lookup(NormalizeKey(key));
            if (entry == nullptr) { return false; }
            return ParseFloat64(Trim(EffectiveValue(entry->Key)), value);
        }

        /// <summary>读取布尔值。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">解析结果。</param>
        /// <returns>存在且是受支持的布尔字面量时 true。</returns>
        [[nodiscard]] bool TryGetBool(const String& key, bool& value) const
        {
            const Entry* entry = Lookup(NormalizeKey(key));
            if (entry == nullptr) { return false; }
            const std::string text = Lower(Trim(EffectiveValue(entry->Key)));
            if (text == "true" || text == "1" || text == "yes" || text == "on")
            {
                value = true;
                return true;
            }
            if (text == "false" || text == "0" || text == "no" || text == "off")
            {
                value = false;
                return true;
            }
            return false;
        }

        /// <summary>与另一份配置比较有效值差异。</summary>
        /// <param name="other">目标配置。</param>
        /// <returns>按键排序的差异列表。</returns>
        [[nodiscard]] Collections::List<ConfigChange> Diff(
            const ConfigProfile& other) const
        {
            std::vector<std::string> keys;
            const Collections::List<String> selfKeys = Keys();
            const Collections::List<String> otherKeys = other.Keys();
            for (SizeType i = 0; i < selfKeys.Count(); ++i)
            {
                keys.push_back(ToStd(selfKeys[i]));
            }
            for (SizeType i = 0; i < otherKeys.Count(); ++i)
            {
                keys.push_back(ToStd(otherKeys[i]));
            }
            std::sort(keys.begin(), keys.end());
            keys.erase(std::unique(keys.begin(), keys.end()), keys.end());

            Collections::List<ConfigChange> result;
            for (const std::string& key : keys)
            {
                const Entry* selfEntry = Lookup(key);
                const Entry* otherEntry = other.Lookup(key);
                if (selfEntry == nullptr && otherEntry == nullptr) { continue; }
                if (selfEntry != nullptr && otherEntry != nullptr)
                {
                    const std::string left = EffectiveValue(key);
                    const std::string right = other.EffectiveValue(key);
                    if (left == right) { continue; }
                    ConfigChange change;
                    change.Key = MakeString(key);
                    change.OldValue = MakeString(left);
                    change.NewValue = MakeString(right);
                    change.Kind = ConfigChangeKind::Modified;
                    result.Add(change);
                }
                else if (selfEntry == nullptr)
                {
                    ConfigChange change;
                    change.Key = MakeString(key);
                    change.NewValue = MakeString(other.EffectiveValue(key));
                    change.Kind = ConfigChangeKind::Added;
                    result.Add(change);
                }
                else
                {
                    ConfigChange change;
                    change.Key = MakeString(key);
                    change.OldValue = MakeString(EffectiveValue(key));
                    change.Kind = ConfigChangeKind::Removed;
                    result.Add(change);
                }
            }
            return result;
        }

        /// <summary>配置层的可读名称。</summary>
        /// <param name="layer">层。</param>
        /// <returns>名称。</returns>
        [[nodiscard]] static String LayerName(ConfigLayer layer)
        {
            switch (layer)
            {
                case ConfigLayer::Defaults: return String("Defaults");
                case ConfigLayer::File: return String("File");
                case ConfigLayer::Environment: return String("Environment");
                case ConfigLayer::Overrides: return String("Overrides");
                default: return String("Unknown");
            }
        }
    };
}  // namespace ASL::Configuration
