// ============================================================================
//  ASL/Text/GlobMatchFast.h
//  通配符匹配快速路径：* ? 与字符类 [abc]/[a-z]/[!x]，单星回溯
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  文件筛选、路由规则与配置键匹配广泛使用 shell 风格通配符。递归匹配在
//  多个 * 下可能指数回溯；本文件用经典的"最近星号位置 + 匹配起点"双指针
//  回溯，只保留一个回溯点，最坏 O(模式长度 × 文本长度)，零分配且不递归。
// ============================================================================
#ifndef ASL_TEXT_GLOBMATCHFAST_H
#define ASL_TEXT_GLOBMATCHFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>shell 风格通配符匹配工具。</summary>
    class GlobMatchFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GlobMatchFast() = delete;

        /// <summary>判断文本是否匹配通配模式。</summary>
        /// <param name="pattern">模式，支持 *、?、[abc]、[a-z]、[!abc] 与反斜杠转义。</param>
        /// <param name="text">待匹配文本。</param>
        /// <returns>完全匹配返回 true。</returns>
        [[nodiscard]] static bool Match(StringView pattern, StringView text) noexcept
        {
            SizeType p = 0;
            SizeType t = 0;
            const SizeType pLength = pattern.Length();
            const SizeType tLength = text.Length();
            SizeType star = static_cast<SizeType>(-1);
            SizeType starText = 0;
            while (t < tLength)
            {
                if (p < pLength && pattern[p] == '*')
                {
                    star = p++;
                    starText = t;
                    continue;
                }
                if (p < pLength && pattern[p] == '?')
                {
                    ++p;
                    ++t;
                    continue;
                }
                if (p < pLength && pattern[p] == '[')
                {
                    SizeType next = 0;
                    if (MatchClass(pattern, p, text[t], next))
                    {
                        p = next;
                        ++t;
                        continue;
                    }
                }
                else if (p < pLength && pattern[p] == '\\' && p + 1 < pLength)
                {
                    if (pattern[p + 1] == text[t])
                    {
                        p += 2;
                        ++t;
                        continue;
                    }
                }
                else if (p < pLength && pattern[p] == text[t])
                {
                    ++p;
                    ++t;
                    continue;
                }
                if (star == static_cast<SizeType>(-1)) { return false; }
                p = star + 1;
                t = ++starText;
            }
            while (p < pLength && pattern[p] == '*') { ++p; }
            return p == pLength;
        }

        /// <summary>判断模式中是否含有未转义的通配符。</summary>
        /// <param name="pattern">模式文本。</param>
        /// <returns>含有 *、? 或字符类返回 true。</returns>
        [[nodiscard]] static bool HasWildcard(StringView pattern) noexcept
        {
            for (SizeType i = 0; i < pattern.Length(); ++i)
            {
                const char ch = pattern[i];
                if (ch == '\\' && i + 1 < pattern.Length())
                {
                    ++i;
                    continue;
                }
                if (ch == '*' || ch == '?' || ch == '[') { return true; }
            }
            return false;
        }

        /// <summary>统计一组文本中匹配模式的数量。</summary>
        /// <param name="pattern">通配模式。</param>
        /// <param name="texts">待匹配文本数组。</param>
        /// <param name="count">文本个数。</param>
        /// <returns>匹配成功的文本个数；texts 为空指针时返回 0。</returns>
        [[nodiscard]] static SizeType CountMatches(StringView pattern,
                                                    const StringView* texts,
                                                    SizeType count) noexcept
        {
            if (texts == nullptr) { return 0; }
            SizeType matched = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (Match(pattern, texts[i])) { ++matched; }
            }
            return matched;
        }

    private:
        [[nodiscard]] static bool MatchClass(StringView pattern, SizeType openPos,
                                              char value, SizeType& nextPos) noexcept
        {
            SizeType p = openPos + 1;
            if (p >= pattern.Length()) { return false; }
            bool negate = false;
            if (pattern[p] == '!' || pattern[p] == '^')
            {
                negate = true;
                ++p;
            }
            bool matched = false;
            bool first = true;
            while (p < pattern.Length())
            {
                if (pattern[p] == ']' && !first)
                {
                    nextPos = p + 1;
                    return matched != negate;
                }
                first = false;
                char low = pattern[p++];
                if (low == '\\' && p < pattern.Length()) { low = pattern[p++]; }
                char high = low;
                if (p + 1 < pattern.Length() && pattern[p] == '-' &&
                    pattern[p + 1] != ']')
                {
                    ++p;
                    high = pattern[p++];
                    if (high == '\\' && p < pattern.Length()) { high = pattern[p++]; }
                }
                const unsigned char v = static_cast<unsigned char>(value);
                const unsigned char lo = static_cast<unsigned char>(low);
                const unsigned char hi = static_cast<unsigned char>(high);
                if (v >= lo && v <= hi) { matched = true; }
            }
            return false;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_GLOBMATCHFAST_H
