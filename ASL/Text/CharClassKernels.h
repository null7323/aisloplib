// ASL/Text/CharClassKernels.h
// ASCII 字符分类批量扫描内核
#ifndef ASL_TEXT_CHARCLASSKERNELS_H
#define ASL_TEXT_CHARCLASSKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>ASCII 字符分类批量扫描内核内核。</summary>
    class CharClassKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CharClassKernels() = delete;
        /// <summary>判断 ASCII 空白字符。</summary>
        /// <param name="ch">待判断字符。</param>
        /// <returns>为空白返回 true。</returns>
        [[nodiscard]] static bool IsWhite(char ch) noexcept
        {
            return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f';
        }
        /// <summary>判断 ASCII 十进制数字。</summary>
        /// <param name="ch">待判断字符。</param>
        /// <returns>为数字返回 true。</returns>
        [[nodiscard]] static bool IsDigit(char ch) noexcept
        {
            return ch >= '0' && ch <= '9';
        }
        /// <summary>判断 ASCII 十六进制数字。</summary>
        /// <param name="ch">待判断字符。</param>
        /// <returns>为十六进制数字返回 true。</returns>
        [[nodiscard]] static bool IsHexDigit(char ch) noexcept
        {
            return IsDigit(ch) || (ch >= 'a' && ch <= 'f') || (ch >= 'A' && ch <= 'F');
        }
        /// <summary>按位掩码统计字符类别数量（1=数字、2=字母、4=空白、8=十六进制）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="mask">类别掩码。</param>
        /// <returns>命中字符数。</returns>
        [[nodiscard]] static SizeType CountClass(StringView text, UInt32 mask) noexcept
        {
            SizeType total = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                const bool digit = IsDigit(ch);
                const bool alpha = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
                const bool white = IsWhite(ch);
                const bool hex = digit || (ch >= 'a' && ch <= 'f') || (ch >= 'A' && ch <= 'F');
                if (((mask & 1u) && digit) || ((mask & 2u) && alpha) ||
                    ((mask & 4u) && white) || ((mask & 8u) && hex)) { ++total; }
            }
            return total;
        }
    };
}
#endif  // ASL_TEXT_CHARCLASSKERNELS_H
