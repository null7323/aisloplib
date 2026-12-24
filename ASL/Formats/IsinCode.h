// ASL/Formats/IsinCode.h
// ISIN 国际证券识别码的组成与 Luhn 校验
#ifndef ASL_FORMATS_ISINCODE_H
#define ASL_FORMATS_ISINCODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ISIN 代码拆解结果。</summary>
    struct IsinCodeInfo
    {
        /// <summary>完整 12 位代码。</summary>
        String Code;
        /// <summary>国家或地区码（前两位大写字母）。</summary>
        String CountryCode;
        /// <summary>NSIN 本体（第 3 至第 11 位，共 9 位）。</summary>
        String Nsin;
        /// <summary>校验位字符。</summary>
        char CheckDigit = '0';
    };

    /// <summary>ISIN 代码解析器。</summary>
    /// <remarks>
    /// ISIN 固定 12 位：2 位国家码 + 9 位 NSIN + 1 位校验位。校验采用
    /// Luhn 算法，但需先把字母展开成两位数字（A=10 … Z=35），因此
    /// US0378331005 实际参与计算的是 14 位数字序列。
    /// </remarks>
    class IsinCode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IsinCode() = delete;
        /// <summary>解析 ISIN 代码。</summary>
        /// <param name="code">待解析文本。</param>
        /// <param name="info">输出拆解结果。</param>
        /// <returns>代码通过校验时返回 true。</returns>
        static bool Parse(StringView code, IsinCodeInfo& info)
        {
            if (!Validate(code)) { return false; }
            IsinCodeInfo result;
            result.Code = String(code);
            result.CountryCode = String(code.SubString(0, 2));
            result.Nsin = String(code.SubString(2, 9));
            result.CheckDigit = code.Data()[11];
            info = std::move(result);
            return true;
        }
        /// <summary>校验代码的长度、字符集与 Luhn 校验位。</summary>
        /// <param name="code">待校验文本。</param>
        /// <returns>完全合法返回 true。</returns>
        [[nodiscard]] static bool Validate(StringView code) noexcept
        {
            if (code.Length() != 12) { return false; }
            const char* text = code.Data();
            if (!IsUpperLetter(text[0]) || !IsUpperLetter(text[1])) { return false; }
            if (text[11] < '0' || text[11] > '9') { return false; }
            UInt8 digits[24] = {0};
            const SizeType count = Expand(code, digits, 24);
            if (count == 0) { return false; }
            int total = 0;
            bool doubled = false;
            for (SizeType index = count; index > 0; --index)
            {
                int digit = digits[index - 1];
                if (doubled)
                {
                    digit *= 2;
                    if (digit > 9) { digit -= 9; }
                }
                total += digit;
                doubled = !doubled;
            }
            return total % 10 == 0;
        }
        /// <summary>计算 11 位本体对应的校验位。</summary>
        /// <param name="body">含国家码与 NSIN 的 11 位文本。</param>
        /// <returns>校验位字符；本体非法时返回 '0'。</returns>
        [[nodiscard]] static char CheckDigit(StringView body) noexcept
        {
            UInt8 digits[24] = {0};
            const SizeType count = Expand(body, digits, 24);
            if (count == 0) { return '0'; }
            int total = 0;
            bool doubled = true;
            for (SizeType index = count; index > 0; --index)
            {
                int digit = digits[index - 1];
                if (doubled)
                {
                    digit *= 2;
                    if (digit > 9) { digit -= 9; }
                }
                total += digit;
                doubled = !doubled;
            }
            return static_cast<char>('0' + (10 - total % 10) % 10);
        }
    private:
        /// <summary>判断是否为大写字母。</summary>
        /// <param name="value">字符。</param>
        /// <returns>属于 A 至 Z 返回 true。</returns>
        static bool IsUpperLetter(char value) noexcept
        {
            return value >= 'A' && value <= 'Z';
        }
        /// <summary>把字母展开成两位数字写入缓冲。</summary>
        /// <param name="code">源文本。</param>
        /// <param name="digits">输出缓冲。</param>
        /// <param name="capacity">缓冲可容纳的数字个数。</param>
        /// <returns>写出的数字个数；含非法字符或空间不足返回 0。</returns>
        static SizeType Expand(StringView code, UInt8* digits, SizeType capacity) noexcept
        {
            SizeType count = 0;
            const SizeType codeLength = code.Length();
            for (SizeType index = 0; index < codeLength; ++index)
            {
                const char ch = code.Data()[index];
                if (ch >= '0' && ch <= '9')
                {
                    if (count >= capacity) { return 0; }
                    digits[count++] = static_cast<UInt8>(ch - '0');
                    continue;
                }
                if (!IsUpperLetter(ch)) { return 0; }
                if (count + 2 > capacity) { return 0; }
                const int value = static_cast<int>(ch - 'A') + 10;
                digits[count++] = static_cast<UInt8>(value / 10);
                digits[count++] = static_cast<UInt8>(value % 10);
            }
            return count;
        }
    };
}
#endif  // ASL_FORMATS_ISINCODE_H
