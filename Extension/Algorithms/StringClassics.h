#pragma once

// ============================================================================
//  Extension/Algorithms/StringClassics.h
//  字符串算法四件套：有效括号 / 最长回文子串 / 无重复最长子串 / 最小覆盖子串
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  算法题中最经典的一组字符串问题，分别对应：栈匹配、中心扩展、滑动窗口
//  （去重）、滑动窗口（计数覆盖）。这四种技巧是处理文本、协议解析、日志
//  匹配的基础。本文件给出可直接复用的实现，可用 Python 独立对拍。
//
//  实现要点
//  * IsValidParentheses：栈 + 配对表；
//  * LongestPalindromeLength：对每个中心做奇偶两种扩展；
//  * LongestUniqueSubstringLength：last-seen + 左边界滑动窗口；
//  * MinimumWindowSubstringLength：need/missing 计数 + 收缩左边界。
//
//  边界
//  --------------------------------------------------------------------------
//  空串返回 0；最小覆盖无解返回 -1。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>经典字符串算法。</summary>
    class StringClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        StringClassics() = delete;

        /// <summary>括号是否合法。</summary>
        /// <param name="text">只含 ()[]{} 的文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidParentheses(StringView text)
        {
            std::vector<char> stack;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c == '(' || c == '[' || c == '{')
                {
                    stack.push_back(c);
                }
                else if (c == ')' || c == ']' || c == '}')
                {
                    if (stack.empty()) { return false; }
                    const char open = stack.back();
                    stack.pop_back();
                    const bool matched = (c == ')' && open == '(')
                        || (c == ']' && open == '[')
                        || (c == '}' && open == '{');
                    if (!matched) { return false; }
                }
                else
                {
                    return false;   // 非法字符
                }
            }
            return stack.empty();
        }

        /// <summary>最长回文子串长度。</summary>
        /// <param name="text">文本。</param>
        /// <returns>长度。</returns>
        [[nodiscard]] static SizeType LongestPalindromeLength(StringView text)
        {
            SizeType best = 0;
            for (SizeType center = 0; center < text.Length(); ++center)
            {
                // 奇数长度
                SizeType left = center;
                SizeType right = center;
                while (true)
                {
                    if (left > 0 && right + 1 < text.Length()
                        && text[left - 1] == text[right + 1])
                    {
                        --left;
                        ++right;
                    }
                    else
                    {
                        break;
                    }
                }
                const SizeType odd = (left <= right) ? (right - left + 1) : 0;
                if (odd > best) { best = odd; }
                // 偶数长度：lo/hi 表示当前匹配的左右端，匹配成功后向两边扩。
                // 用 Int64 避免 left-- 在 0 处无符号下溢。
                Int64 lo = static_cast<Int64>(center);
                Int64 hi = static_cast<Int64>(center) + 1;
                while (lo >= 0 && hi < static_cast<Int64>(text.Length())
                       && text[static_cast<SizeType>(lo)] == text[static_cast<SizeType>(hi)])
                {
                    --lo;
                    ++hi;
                }
                const SizeType even = (hi - lo - 1 > 0)
                    ? static_cast<SizeType>(hi - lo - 1) : 0;
                if (even > best) { best = even; }
            }
            return best;
        }

        /// <summary>无重复字符最长子串长度。</summary>
        /// <param name="text">文本。</param>
        /// <returns>长度。</returns>
        [[nodiscard]] static SizeType LongestUniqueSubstringLength(StringView text) noexcept
        {
            // 字符值域 0..255，用 Int64 存 last-seen（-1 表示未出现）。
            // 不能用 SizeType(-1)：其 +1 会回绕成 0，把左边界错误重置。
            Int64 last[256];
            for (SizeType i = 0; i < 256; ++i) { last[i] = -1; }
            SizeType left = 0;
            SizeType best = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const SizeType code = static_cast<unsigned char>(text[i]);
                if (last[code] >= static_cast<Int64>(left))
                {
                    left = static_cast<SizeType>(last[code] + 1);
                }
                last[code] = static_cast<Int64>(i);
                const SizeType length = i - left + 1;
                if (length > best) { best = length; }
            }
            return best;
        }

        /// <summary>最小覆盖子串长度。</summary>
        /// <param name="text">源串。</param>
        /// <param name="pattern">目标字符集（可重复，表示计数）。</param>
        /// <returns>长度；无解返回 -1。</returns>
        [[nodiscard]] static Int32 MinimumWindowSubstringLength(StringView text, StringView pattern)
        {
            if (pattern.Length() == 0) { return 0; }
            // need 必须可为负：某个字符超出需求时计数要降到 -1 以下。
            // 用 SizeType 会下溢成 SIZE_MAX，收缩窗口时永远退不出来。
            Int32 need[256] = {0};
            for (SizeType i = 0; i < pattern.Length(); ++i)
            {
                ++need[static_cast<unsigned char>(pattern[i])];
            }
            Int32 missing = static_cast<Int32>(pattern.Length());
            SizeType left = 0;
            Int32 best = static_cast<Int32>(0x7FFFFFFF);
            for (SizeType right = 0; right < text.Length(); ++right)
            {
                const SizeType rightCode = static_cast<unsigned char>(text[right]);
                if (need[rightCode] > 0) { --missing; }
                --need[rightCode];
                if (missing == 0)
                {
                    while (left < text.Length()
                           && need[static_cast<unsigned char>(text[left])] < 0)
                    {
                        ++need[static_cast<unsigned char>(text[left])];
                        ++left;
                    }
                    const Int32 length = static_cast<Int32>(right - left + 1);
                    if (length < best) { best = length; }
                    ++need[static_cast<unsigned char>(text[left])];
                    ++missing;
                    ++left;
                }
            }
            return best == static_cast<Int32>(0x7FFFFFFF) ? -1 : best;
        }
    };
}  // namespace ASL::Algorithms
