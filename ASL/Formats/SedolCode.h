// ASL/Formats/SedolCode.h
// SEDOL 伦敦证券交易所代码的加权校验
#ifndef ASL_FORMATS_SEDOLCODE_H
#define ASL_FORMATS_SEDOLCODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>SEDOL 代码拆解结果。</summary>
    struct SedolCodeInfo
    {
        /// <summary>完整 7 位代码。</summary>
        String Code;
        /// <summary>代码本体（前 6 位）。</summary>
        String Body;
        /// <summary>校验位字符。</summary>
        char CheckDigit = '0';
    };

    /// <summary>SEDOL 代码解析器。</summary>
    /// <remarks>
    /// SEDOL 固定 7 位，全部为大写字母或数字，且不含元音字母。
    /// 前 6 位按 1、3、1、7、3、9 加权，第 7 位校验位权重为 1，
    /// 全部乘积之和能被 10 整除即为合法，例如 0263494。
    /// </remarks>
    class SedolCode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SedolCode() = delete;
        /// <summary>解析 SEDOL 代码。</summary>
        /// <param name="code">待解析文本。</param>
        /// <param name="info">输出拆解结果。</param>
        /// <returns>代码通过校验时返回 true。</returns>
        static bool Parse(StringView code, SedolCodeInfo& info)
        {
            if (!Validate(code)) { return false; }
            SedolCodeInfo result;
            result.Code = String(code);
            result.Body = String(code.SubString(0, 6));
            result.CheckDigit = code.Data()[6];
            info = std::move(result);
            return true;
        }
        /// <summary>校验代码长度、字符集与加权校验位。</summary>
        /// <param name="code">待校验文本。</param>
        /// <returns>完全合法返回 true。</returns>
        [[nodiscard]] static bool Validate(StringView code) noexcept
        {
            if (code.Length() != 7) { return false; }
            int total = 0;
            for (SizeType index = 0; index < 7; ++index)
            {
                const int value = Value(code.Data()[index]);
                if (value < 0) { return false; }
                total += value * Weight(index);
            }
            return total % 10 == 0;
        }
        /// <summary>计算 6 位本体对应的校验位。</summary>
        /// <param name="body">前 6 位文本。</param>
        /// <returns>校验位字符；本体非法时返回 '0'。</returns>
        [[nodiscard]] static char CheckDigit(StringView body) noexcept
        {
            if (body.Length() != 6) { return '0'; }
            int total = 0;
            for (SizeType index = 0; index < 6; ++index)
            {
                const int value = Value(body.Data()[index]);
                if (value < 0) { return '0'; }
                total += value * Weight(index);
            }
            return static_cast<char>('0' + (10 - total % 10) % 10);
        }
    private:
        /// <summary>返回指定位置的权重。</summary>
        /// <param name="index">0 基下标。</param>
        /// <returns>1、3、1、7、3、9、1 之一。</returns>
        static int Weight(SizeType index) noexcept
        {
            switch (index)
            {
                case 1: return 3;
                case 3: return 7;
                case 4: return 3;
                case 5: return 9;
                default: return 1;
            }
        }
        /// <summary>把单个字符换算成 SEDOL 数值。</summary>
        /// <param name="value">字符。</param>
        /// <returns>数值；小写、元音或符号返回 -1。</returns>
        static int Value(char value) noexcept
        {
            if (value >= '0' && value <= '9') { return static_cast<int>(value - '0'); }
            if (value < 'A' || value > 'Z') { return -1; }
            if (value == 'A' || value == 'E' || value == 'I' || value == 'O' || value == 'U') { return -1; }
            return static_cast<int>(value - 'A') + 10;
        }
    };
}
#endif  // ASL_FORMATS_SEDOLCODE_H
