#pragma once

/// <summary>
/// ASL/Configuration/PolicyEvaluator.h —— 策略规则求值器（header-only，自包含）。
/// </summary>
/// <remarks>
/// 规则由三元组 Action / Resource / Subject 描述，匹配采用单段通配符：
/// 字段模式恰为 "*" 时匹配任意值，否则按大小写敏感逐字符精确比较，不做正则。
/// 多个规则同时命中时，Priority 数值大者优先；优先级相同则 Deny 优先于 Allow。
/// 没有任何规则命中时返回 PolicyEffect::None。
/// </remarks>
/// <example>
/// <code>
/// PolicyEvaluator evaluator;
/// evaluator.AddRule(PolicyRule{ String("read"), String("*"), String("alice"),
///                               PolicyEffect::Allow, 10 });
/// PolicyEffect effect = evaluator.Evaluate("read", "doc/1", "alice"); // Allow
/// </code>
/// </example>

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"

namespace ASL::Configuration
{
    /// <summary>策略判定结果。</summary>
    enum class PolicyEffect
    {
        /// <summary>无匹配规则（不表态）。</summary>
        None,

        /// <summary>允许。</summary>
        Allow,

        /// <summary>拒绝。</summary>
        Deny
    };

    /// <summary>一条策略规则。</summary>
    struct PolicyRule final
    {
        /// <summary>动作字段模式；空串在加入求值器时按 "*" 处理。</summary>
        String Action;

        /// <summary>资源字段模式；"*" 匹配任意资源。</summary>
        String Resource;

        /// <summary>主体字段模式；"*" 匹配任意主体。</summary>
        String Subject;

        /// <summary>规则的判定效果，默认为 Allow。</summary>
        PolicyEffect Effect = PolicyEffect::Allow;

        /// <summary>优先级，数值大者优先，默认为 0。</summary>
        Int32 Priority = 0;
    };

    /// <summary>
    /// 策略求值器：维护一组规则，并对给定的 (action, resource, subject) 三元组
    /// 按「优先级高者胜、同级 Deny 胜」的规则给出判定。
    /// </summary>
    class PolicyEvaluator final
    {
    public:
        /// <summary>
        /// 增加一条规则。若 rule.Action 为空串，则按 "*" 存储（匹配任意动作）。
        /// </summary>
        /// <param name="rule">待加入的规则（按值拷贝）。</param>
        void AddRule(const PolicyRule& rule)
        {
            PolicyRule stored = rule;
            if (stored.Action.IsEmpty())
            {
                stored.Action = String("*");
            }
            rules.PushBack(stored);
        }

        /// <summary>
        /// 对三元组求值：返回所有命中规则中优先级最高者的效果；
        /// 优先级相同则 Deny 胜出；无命中规则返回 PolicyEffect::None。
        /// 比较大小写敏感。
        /// </summary>
        /// <param name="action">待判定的动作。</param>
        /// <param name="resource">待判定的资源。</param>
        /// <param name="subject">待判定的主体。</param>
        /// <returns>判定结果。</returns>
        [[nodiscard]] PolicyEffect Evaluate(StringView action, StringView resource, StringView subject) const
        {
            bool matched = false;
            Int32 bestPriority = 0;
            PolicyEffect bestEffect = PolicyEffect::None;

            for (const PolicyRule& rule : rules)
            {
                if (!Matches(rule.Action, action) ||
                    !Matches(rule.Resource, resource) ||
                    !Matches(rule.Subject, subject))
                {
                    continue;
                }

                if (!matched ||
                    rule.Priority > bestPriority ||
                    (rule.Priority == bestPriority && rule.Effect == PolicyEffect::Deny))
                {
                    matched = true;
                    bestPriority = rule.Priority;
                    bestEffect = rule.Effect;
                }
            }

            return matched ? bestEffect : PolicyEffect::None;
        }

        /// <summary>返回当前规则数量。</summary>
        /// <returns>规则条数。</returns>
        [[nodiscard]] SizeType RuleCount() const noexcept
        {
            return rules.Count();
        }

        /// <summary>清空全部规则。</summary>
        void Clear() noexcept
        {
            rules.Clear();
        }

    private:
        /// <summary>
        /// 单段匹配：pattern 恰为 "*" 时匹配任意值；否则大小写敏感逐字符精确比较。
        /// 不做正则，也不支持模式中间的 "*"。
        /// </summary>
        /// <param name="pattern">字段模式。</param>
        /// <param name="value">待比较的值。</param>
        /// <returns>匹配返回 true，否则返回 false。</returns>
        [[nodiscard]] static bool Matches(StringView pattern, StringView value) noexcept
        {
            if (pattern.Length() == 1 && pattern[0] == '*')
            {
                return true;
            }
            if (pattern.Length() != value.Length())
            {
                return false;
            }
            const SizeType patternLength = pattern.Length();
            for (SizeType i = 0; i < patternLength; ++i)
            {
                if (pattern[i] != value[i])
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>字段 <c>rules</c>，按加入顺序保存。</summary>
        Collections::List<PolicyRule> rules;
    };
}
