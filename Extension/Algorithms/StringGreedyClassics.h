#pragma once

// ============================================================================
//  Extension/Algorithms/StringGreedyClassics.h
//  字符串贪心经典题：划分字母区间 / 最小窗口子序列 / 替换后的最长重复字符 /
//  有效的括号字符串（含通配符）
//
//  为什么放在 Extension
//  --------------------------------------------------------------------------
//  四题都以“一次或两次扫描 + 贪心边界”为核心，属于明确的题面求解；核心
//  `Algorithms/` 保留通用字符串结构。实现只依赖 StringView 与固定数组，
//  不构造子串、不做正则。
//
//  约定
//  --------------------------------------------------------------------------
//  * `PartitionLabels`：小写字母串，返回可划分的段数；
//  * `MinimumWindowSubsequence`：返回最短窗口长度，source 不包含 pattern
//    子序列时返回 0；pattern 为空返回 0；
//  * `LongestRepeatingCharacterReplacement`：输入为大写字母串，最多替换 k 个
//    字符，返回最长连续同字符窗口长度；
//  * `ValidParenthesisString`：只含 '('、')'、'*'，'*' 可当 '('、')' 或空，
//    返回能否匹配；其他字符按非法处理返回 false。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

namespace ASL::Algorithms
{
    /// <summary>字符串贪心经典问题求解器。</summary>
    class StringGreedyClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        StringGreedyClassics() = delete;

        /// <summary>划分字母区间：同一字母只出现在一个段内。</summary>
        [[nodiscard]] static SizeType PartitionLabels(StringView text) noexcept
        {
            if (text.Length() == 0)
            {
                return 0;
            }
            Int32 last[256];
            for (Int32& value : last) { value = -1; }
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                last[static_cast<UInt8>(text[i])] = static_cast<Int32>(i);
            }
            SizeType partitions = 0;
            SizeType end = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const SizeType current = static_cast<SizeType>(
                    last[static_cast<UInt8>(text[i])]);
                if (current > end) { end = current; }
                if (i == end) { ++partitions; }
            }
            return partitions;
        }

        /// <summary>最小窗口子序列长度。</summary>
        [[nodiscard]] static Int32 MinimumWindowSubsequence(StringView source,
                                                            StringView pattern) noexcept
        {
            if (pattern.Length() == 0 || source.Length() == 0
                || pattern.Length() > source.Length())
            {
                return 0;
            }
            const SizeType sourceLength = source.Length();
            const SizeType patternLength = pattern.Length();
            SizeType best = 0;
            bool found = false;
            SizeType start = 0;
            while (start + patternLength <= sourceLength)
            {
                // 前向匹配到 pattern 的最后一个字符。
                SizeType patternIndex = 0;
                SizeType cursor = start;
                while (cursor < sourceLength && patternIndex < patternLength)
                {
                    if (source[cursor] == pattern[patternIndex]) { ++patternIndex; }
                    ++cursor;
                }
                if (patternIndex < patternLength)
                {
                    break;
                }
                const SizeType end = cursor - 1;
                // 从 end 反向收缩，得到以 end 结尾的最短窗口。
                SizeType back = end + 1;
                SizeType need = patternLength;
                while (back > 0)
                {
                    --back;
                    if (source[back] == pattern[need - 1])
                    {
                        --need;
                        if (need == 0) { break; }
                    }
                }
                const SizeType window = end - back + 1;
                if (!found || window < best)
                {
                    best = window;
                    found = true;
                }
                start = back + 1;
            }
            return found ? static_cast<Int32>(best) : 0;
        }

        /// <summary>最多替换 k 个字符后的最长重复字符窗口。</summary>
        [[nodiscard]] static SizeType LongestRepeatingCharacterReplacement(StringView text,
                                                                           SizeType k) noexcept
        {
            if (text.Length() == 0)
            {
                return 0;
            }
            SizeType counts[26] = {};
            SizeType left = 0;
            SizeType maxCount = 0;
            SizeType best = 0;
            for (SizeType right = 0; right < text.Length(); ++right)
            {
                const char c = text[right];
                if (c < 'A' || c > 'Z')
                {
                    // 非大写字母不属于题面输入，跳过但不影响其他字符。
                    continue;
                }
                const SizeType index = static_cast<SizeType>(c - 'A');
                ++counts[index];
                if (counts[index] > maxCount) { maxCount = counts[index]; }
                while ((right - left + 1) - maxCount > k)
                {
                    const char removed = text[left];
                    if (removed >= 'A' && removed <= 'Z')
                    {
                        --counts[static_cast<SizeType>(removed - 'A')];
                    }
                    ++left;
                }
                const SizeType window = right - left + 1;
                if (window > best) { best = window; }
            }
            return best;
        }

        /// <summary>含通配符的括号串是否有效。</summary>
        [[nodiscard]] static bool ValidParenthesisString(StringView text) noexcept
        {
            Int32 low = 0;
            Int32 high = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c == '(')
                {
                    ++low;
                    ++high;
                }
                else if (c == ')')
                {
                    --low;
                    --high;
                }
                else if (c == '*')
                {
                    --low;
                    ++high;
                }
                else
                {
                    return false;
                }
                if (high < 0)
                {
                    return false;
                }
                if (low < 0) { low = 0; }
            }
            return low == 0;
        }
    };
}  // namespace ASL::Algorithms
