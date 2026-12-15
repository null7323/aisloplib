#pragma once

// ============================================================================
//  ASL/Configuration/FeatureToggle.h
//  功能开关（Feature Toggle / Feature Flag）—— 确定性百分比灰度
//
//  内容
//  --------------------------------------------------------------------------
//    FeatureToggle           一条开关定义（键 / 总开关 / 百分比 / 种子 / 白名单）
//    FeatureToggleEvaluator  注册表 + 求值器
//
//  求值顺序
//  --------------------------------------------------------------------------
//    1. key 未注册                                  -> false
//    2. Enabled == false                            -> false
//    3. AllowedSubjects 非空且 subject 不在其中      -> false
//    4. FNV-1a("<seed>:<key>:<subject>") % 100 < RolloutPercentage
//
//  说明
//  --------------------------------------------------------------------------
//  * 分桶完全由 (Seed, Key, Subject) 决定：同一组合永远得到同一结果，
//    跨进程 / 跨平台一致（FNV-1a 32 位，偏移基数与质数固定）。
//  * RolloutPercentage = 100 恒为 true，= 0 恒为 false。
//  * 同一 Key 重复 Register 覆盖旧条目。
//
//  header-only，自包含。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Collections/Dictionary.h"

#include <string>

namespace ASL::Configuration
{
    /// <summary>一条功能开关的定义。</summary>
    struct FeatureToggle final
    {
        /// <summary>开关的唯一键；注册与查询都以它为准。</summary>
        String Key;

        /// <summary>总开关；为 false 时该开关对所有 subject 关闭。</summary>
        bool Enabled = false;

        /// <summary>放量百分比，取值 0..100；100 表示全量，0 表示不放量。</summary>
        UInt32 RolloutPercentage = 0;

        /// <summary>灰度哈希种子，参与确定性分桶。</summary>
        Int32 Seed = 0;

        /// <summary>subject 白名单；为空表示不限制。</summary>
        Collections::List<String> AllowedSubjects;
    };

    /// <summary>功能开关求值器：维护注册表并提供确定性灰度判定。</summary>
    class FeatureToggleEvaluator final
    {
    public:
        /// <summary>注册一条开关；同 Key 重复注册覆盖已有条目。</summary>
        /// <param name="toggle">待注册的开关，按其 <c>Key</c> 建立索引。</param>
        void Register(const FeatureToggle& toggle)
        {
            (void)toggles.InsertOrAssign(toggle.Key, toggle);
        }

        /// <summary>判断某个 key 对给定 subject 是否启用。</summary>
        /// <param name="key">开关键；未注册返回 false。</param>
        /// <param name="subject">主体标识；白名单与百分比分桶都使用它。</param>
        /// <returns>启用返回 true，否则返回 false。</returns>
        [[nodiscard]] bool IsEnabled(StringView key, StringView subject = StringView()) const
        {
            const String keyText(key);
            const FeatureToggle* toggle = toggles.TryGetValue(keyText);
            if (toggle == nullptr || !toggle->Enabled)
            {
                return false;
            }

            if (!toggle->AllowedSubjects.IsEmpty())
            {
                bool allowed = false;
                for (const String& candidate : toggle->AllowedSubjects)
                {
                    if (candidate.Equals(subject))
                    {
                        allowed = true;
                        break;
                    }
                }
                if (!allowed)
                {
                    return false;
                }
            }

            if (toggle->RolloutPercentage == 0)
            {
                return false;
            }
            if (toggle->RolloutPercentage >= 100)
            {
                return true;
            }

            return Bucket(toggle->Seed, key, subject) < toggle->RolloutPercentage;
        }

        /// <summary>查询某个 key 是否已注册。</summary>
        /// <param name="key">开关键。</param>
        /// <returns>已注册返回 true，否则返回 false。</returns>
        [[nodiscard]] bool Contains(StringView key) const noexcept
        {
            const String keyText(key);
            return toggles.ContainsKey(keyText);
        }

        /// <summary>清空所有已注册开关。</summary>
        void Clear() noexcept
        {
            toggles.Clear();
        }

    private:
        /// <summary>计算 (seed, key, subject) 的确定性灰度桶号（0..99）。</summary>
        /// <param name="seed">哈希种子。</param>
        /// <param name="key">开关键。</param>
        /// <param name="subject">主体标识。</param>
        /// <returns>0..99 的桶号。</returns>
        [[nodiscard]] static UInt32 Bucket(Int32 seed, StringView key, StringView subject)
        {
            std::string text = std::to_string(seed);
            text.push_back(':');
            if (key.Length() != 0 && key.Data() != nullptr)
            {
                text.append(key.Data(), key.Length());
            }
            text.push_back(':');
            if (subject.Length() != 0 && subject.Data() != nullptr)
            {
                text.append(subject.Data(), subject.Length());
            }

            constexpr UInt32 offsetBasis = 2166136261u;
            constexpr UInt32 prime      = 16777619u;
            UInt32 hash = offsetBasis;
            for (unsigned char byte : text)
            {
                hash ^= static_cast<UInt32>(byte);
                hash *= prime;
            }
            return hash % 100u;
        }

        /// <summary>已注册开关表，按 Key 索引。</summary>
        Collections::Dictionary<String, FeatureToggle> toggles;
    };
}  // namespace ASL::Configuration
