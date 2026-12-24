// ASL/IO/PathGlobOps.h
// 路径 glob 星号方括号匹配工具
#ifndef ASL_IO_PATHGLOBOPS_H
#define ASL_IO_PATHGLOBOPS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>路径 glob 星号方括号匹配工具。</summary>
    class PathGlobOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PathGlobOps() = delete;
        /// <summary>解析字符类 [...] 并返回是否命中；p 指向 [ 之后。</summary>
        /// <param name="pattern">完整模式。</param>
        /// <param name="p">当前下标（读取后前移过 ]）。</param>
        /// <param name="ch">待匹配字符。</param>
        /// <param name="matched">输出是否命中。</param>
        /// <returns>字符类闭合返回 true。</returns>
        [[nodiscard]] static bool MatchBracket(StringView pattern, SizeType& p, char ch, bool& matched) noexcept
        {
            bool negate = false;
            if (p < pattern.Length() && pattern[p] == '!') { negate = true; ++p; }
            bool hit = false;
            while (p < pattern.Length() && pattern[p] != ']')
            {
                if (p + 2 < pattern.Length() && pattern[p + 1] == '-' && pattern[p + 2] != ']')
                {
                    if (ch >= pattern[p] && ch <= pattern[p + 2]) { hit = true; }
                    p += 3;
                }
                else
                {
                    if (pattern[p] == ch) { hit = true; }
                    ++p;
                }
            }
            if (p < pattern.Length() && pattern[p] == ']') { ++p; }
            else { matched = false; return false; }
            matched = negate ? !hit : hit;
            return true;
        }
        /// <summary>路径通配符匹配：* 不跨 /，** 跨目录，? 单字符，[abc] 字符类。</summary>
        /// <param name="pattern">模式。</param>
        /// <param name="text">路径。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool Match(StringView pattern, StringView text) noexcept
        {
            SizeType p = 0, t = 0, starP = pattern.Length(), starT = 0, starStep = 1;
            while (t < text.Length())
            {
                if (p < pattern.Length() && pattern[p] == '*')
                {
                    if (p + 1 < pattern.Length() && pattern[p + 1] == '*')
                    {
                        starP = p + 2; starT = t; starStep = 1; p = starP; continue;
                    }
                    starP = p + 1; starT = t; starStep = 0; p = starP; continue;
                }
                if (p < pattern.Length() && pattern[p] == '?')
                {
                    if (text[t] == '/') { /* fallthrough to mismatch */ }
                    else { ++p; ++t; continue; }
                }
                if (p < pattern.Length() && pattern[p] == '[')
                {
                    SizeType q = p + 1; bool hit = false;
                    if (MatchBracket(pattern, q, text[t], hit) && hit) { p = q; ++t; continue; }
                }
                if (p < pattern.Length() && pattern[p] != '*' && pattern[p] == text[t]) { ++p; ++t; continue; }
                if (starP < pattern.Length())
                {
                    ++starT;
                    t = starT;
                    p = starP;
                    if (starStep == 0 && starT > 0 && t > 0 && text[t - 1] == '/') { return false; }
                    continue;
                }
                return false;
            }
            while (p < pattern.Length() && pattern[p] == '*') { ++p; }
            return p == pattern.Length();
        }
        /// <summary>判断模式是否含通配符。</summary>
        /// <param name="pattern">模式。</param>
        /// <returns>含 * ? [ 返回 true。</returns>
        [[nodiscard]] static bool HasWildcard(StringView pattern) noexcept
        {
            for (SizeType i = 0; i < pattern.Length(); ++i)
            {
                if (pattern[i] == '*' || pattern[i] == '?' || pattern[i] == '[') { return true; }
            }
            return false;
        }
    };
}
#endif  // ASL_IO_PATHGLOBOPS_H
