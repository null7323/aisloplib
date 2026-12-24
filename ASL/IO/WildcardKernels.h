// ASL/IO/WildcardKernels.h
// 星号问号通配符匹配内核
#ifndef ASL_IO_WILDCARDKERNELS_H
#define ASL_IO_WILDCARDKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>星号问号通配符匹配内核内核。</summary>
    class WildcardKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WildcardKernels() = delete;
        /// <summary>匹配 *（任意串）与 ?（单字符）通配符。</summary>
        /// <param name="pattern">通配符模式。</param>
        /// <param name="text">待匹配文本。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool Match(StringView pattern, StringView text) noexcept
        {
            SizeType p = 0, t = 0, star = pattern.Length(), matched = 0;
            const SizeType textLength = text.Length();
            while (t < textLength)
            {
                if (p < pattern.Length() && (pattern[p] == '?' || pattern[p] == text[t]))
                {
                    ++p; ++t;
                }
                else if (p < pattern.Length() && pattern[p] == '*')
                {
                    star = p++; matched = t;
                }
                else if (star < pattern.Length())
                {
                    p = star + 1; t = ++matched;
                }
                else { return false; }
            }
            while (p < pattern.Length() && pattern[p] == '*') { ++p; }
            return p == pattern.Length();
        }
        /// <summary>ASCII 字符转小写。</summary>
        /// <param name="ch">输入字符。</param>
        /// <returns>小写字符。</returns>
        [[nodiscard]] static char FoldAscii(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch - 'A' + 'a') : ch;
        }
        /// <summary>忽略 ASCII 大小写的通配符匹配。</summary>
        /// <param name="pattern">通配符模式。</param>
        /// <param name="text">待匹配文本。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool MatchIgnoreCase(StringView pattern, StringView text) noexcept
        {
            SizeType p = 0, t = 0, star = pattern.Length(), matched = 0;
            const SizeType textLength = text.Length();
            while (t < textLength)
            {
                if (p < pattern.Length() &&
                    (pattern[p] == '?' || FoldAscii(pattern[p]) == FoldAscii(text[t])))
                {
                    ++p; ++t;
                }
                else if (p < pattern.Length() && pattern[p] == '*')
                {
                    star = p++; matched = t;
                }
                else if (star < pattern.Length())
                {
                    p = star + 1; t = ++matched;
                }
                else { return false; }
            }
            while (p < pattern.Length() && pattern[p] == '*') { ++p; }
            return p == pattern.Length();
        }
        /// <summary>判断模式是否包含通配符。</summary>
        /// <param name="pattern">输入模式。</param>
        /// <returns>包含 * 或 ? 返回 true。</returns>
        [[nodiscard]] static bool HasWildcard(StringView pattern) noexcept
        {
            const SizeType patternLength = pattern.Length();
            for (SizeType i = 0; i < patternLength; ++i)
            {
                if (pattern[i] == '*' || pattern[i] == '?') { return true; }
            }
            return false;
        }
    };
}
#endif  // ASL_IO_WILDCARDKERNELS_H
