// ASL/Text/SqlLikeMatch.h
// SQL LIKE 模式匹配工具
#ifndef ASL_TEXT_SQLLIKEMATCH_H
#define ASL_TEXT_SQLLIKEMATCH_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>SQL LIKE 模式匹配工具内核。</summary>
    class SqlLikeMatch final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SqlLikeMatch() = delete;
        /// <summary>匹配 %（任意串）与 _（单字符）模式，支持转义。</summary>
        /// <param name="pattern">LIKE 模式。</param>
        /// <param name="text">待匹配文本。</param>
        /// <param name="escape">转义字符。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool Match(StringView pattern, StringView text, char escape = '\\') noexcept
        {
            SizeType p = 0, t = 0, star = pattern.Length(), matched = 0;
            const SizeType textLength = text.Length();
            while (t < textLength)
            {
                if (p < pattern.Length())
                {
                    if (pattern[p] == escape && p + 1 < pattern.Length())
                    {
                        if (text[t] == pattern[p + 1]) { p += 2; ++t; continue; }
                    }
                    else if (pattern[p] == '_' || pattern[p] == text[t]) { ++p; ++t; continue; }
                    else if (pattern[p] == '%') { star = p++; matched = t; continue; }
                }
                if (star < pattern.Length()) { p = star + 1; t = ++matched; }
                else { return false; }
            }
            const SizeType patternLength = pattern.Length();
            while (p < patternLength)
            {
                if (pattern[p] == '%') { ++p; continue; }
                if (pattern[p] == escape && p + 1 < pattern.Length() && escape != '%' && escape != '_')
                {
                    p += 2; continue;
                }
                break;
            }
            return p == pattern.Length();
        }
    };
}
#endif  // ASL_TEXT_SQLLIKEMATCH_H
