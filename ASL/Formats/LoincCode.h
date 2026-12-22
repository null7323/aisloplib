// ASL/Formats/LoincCode.h
// LOINC 检验项目编码的校验
#ifndef ASL_FORMATS_LOINCCODE_H
#define ASL_FORMATS_LOINCCODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>LOINC 编码拆解结果。</summary>
    struct LoincCodeInfo
    {
        /// <summary>完整编码文本（形如 12345-5）。</summary>
        String Code;
        /// <summary>数字部分（连字符之前的 5 位）。</summary>
        String NumberPart;
        /// <summary>校验位字符。</summary>
        char CheckDigit = '0';
    };

    /// <summary>LOINC 编码解析器。</summary>
    /// <remarks>
    /// LOINC 编码由 5 位数字、一个连字符和 1 位校验数字组成。校验时把
    /// 5 位数字自左向右按 2、1、2、1、2 加权，乘积的十位与个位分别
    /// 累加，校验位为 (10 - 和 mod 10) mod 10。
    /// </remarks>
    class LoincCode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LoincCode() = delete;
        /// <summary>解析编码。</summary>
        /// <param name="code">待解析文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>编码通过校验时返回 true。</returns>
        static bool Parse(StringView code, LoincCodeInfo& info)
        {
            if (!Validate(code)) { return false; }
            LoincCodeInfo result;
            result.Code = String(code);
            result.NumberPart = String(code.SubString(0, 5));
            result.CheckDigit = code.Data()[6];
            info = std::move(result);
            return true;
        }
        /// <summary>校验编码格式与校验位。</summary>
        /// <param name="code">待校验文本。</param>
        /// <returns>格式为 5 位数字 + 连字符 + 1 位数字且校验位正确时返回 true。</returns>
        [[nodiscard]] static bool Validate(StringView code) noexcept
        {
            if (code.Length() != 7) { return false; }
            const char* text = code.Data();
            for (SizeType index = 0; index < 5; ++index)
            {
                if (text[index] < '0' || text[index] > '9') { return false; }
            }
            if (text[5] != '-') { return false; }
            if (text[6] < '0' || text[6] > '9') { return false; }
            return CheckDigit(code.SubString(0, 5)) == text[6];
        }
        /// <summary>计算 5 位数字部分对应的校验位。</summary>
        /// <param name="number">5 位数字文本。</param>
        /// <returns>校验位字符；入参非法时返回 '0'。</returns>
        [[nodiscard]] static char CheckDigit(StringView number) noexcept
        {
            if (number.Length() != 5) { return '0'; }
            int total = 0;
            for (SizeType index = 0; index < 5; ++index)
            {
                const char ch = number.Data()[index];
                if (ch < '0' || ch > '9') { return '0'; }
                const int product = static_cast<int>(ch - '0') * ((index % 2 == 0) ? 2 : 1);
                total += product / 10 + product % 10;
            }
            return static_cast<char>('0' + (10 - total % 10) % 10);
        }
    };
}
#endif  // ASL_FORMATS_LOINCCODE_H
