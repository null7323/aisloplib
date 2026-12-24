// ASL/Text/ContainsIgnoreCase.h
// 忽略大小写子串包含
#ifndef ASL_TEXT_CONTAINSIGNORECASE_H
#define ASL_TEXT_CONTAINSIGNORECASE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>忽略大小写子串包含工具。</summary>
    class ContainsIgnoreCase final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ContainsIgnoreCase() = delete;
        /// <summary>判断文本是否包含指定子串，比较时忽略 ASCII 大小写。</summary>
        /// <param name="text">被搜索文本。</param>
        /// <param name="pattern">模式串，空串视为总是命中。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] static bool Contains(StringView text, StringView pattern)
        {
            if (pattern.IsEmpty()) { return true; }
            if (pattern.Length() > text.Length()) { return false; }
            for (SizeType i = 0; i + pattern.Length() <= text.Length(); ++i)
            {
                bool match = true;
                const SizeType patternLength = pattern.Length();
                for (SizeType k = 0; k < patternLength; ++k)
                {
                    if (Lower(text[i + k]) != Lower(pattern[k])) { match = false; break; }
                }
                if (match) { return true; }
            }
            return false;
        }
    private:
        /// <summary>把 ASCII 大写字母转为小写。</summary>
        /// <param name="ch">输入字符。</param>
        /// <returns>小写字符。</returns>
        [[nodiscard]] static char Lower(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch - 'A' + 'a') : ch;
        }
    };
}
#endif  // ASL_TEXT_CONTAINSIGNORECASE_H
