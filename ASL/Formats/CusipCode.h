// ASL/Formats/CusipCode.h
// CUSIP 北美证券识别码的组成与模 10 校验
#ifndef ASL_FORMATS_CUSIPCODE_H
#define ASL_FORMATS_CUSIPCODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>CUSIP 代码拆解结果。</summary>
    struct CusipCodeInfo
    {
        /// <summary>完整 9 位代码。</summary>
        String Code;
        /// <summary>发行方代码（前 6 位）。</summary>
        String Issuer;
        /// <summary>证券代码（第 7 至第 8 位）。</summary>
        String Issue;
        /// <summary>校验位字符。</summary>
        char CheckDigit = '0';
    };

    /// <summary>CUSIP 代码解析器。</summary>
    /// <remarks>
    /// CUSIP 固定 9 位：6 位发行方 + 2 位证券编号 + 1 位校验位。前 8 位
    /// 逐位取 1、2 交替权重相乘，字母按 A=10 … Z=35 取值，特殊符号
    /// * = 36、@ = 37、# = 38；乘积的十位与个位分别累加，再用
    /// (10 - 和 mod 10) mod 10 得到校验位。
    /// </remarks>
    class CusipCode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CusipCode() = delete;
        /// <summary>解析 CUSIP 代码。</summary>
        /// <param name="code">待解析文本。</param>
        /// <param name="info">输出拆解结果。</param>
        /// <returns>代码通过校验时返回 true。</returns>
        static bool Parse(StringView code, CusipCodeInfo& info)
        {
            if (!Validate(code)) { return false; }
            CusipCodeInfo result;
            result.Code = String(code);
            result.Issuer = String(code.SubString(0, 6));
            result.Issue = String(code.SubString(6, 2));
            result.CheckDigit = code.Data()[8];
            info = std::move(result);
            return true;
        }
        /// <summary>校验代码长度、字符集与校验位。</summary>
        /// <param name="code">待校验文本。</param>
        /// <returns>完全合法返回 true。</returns>
        [[nodiscard]] static bool Validate(StringView code) noexcept
        {
            if (code.Length() != 9) { return false; }
            const char* text = code.Data();
            if (text[8] < '0' || text[8] > '9') { return false; }
            for (SizeType index = 0; index < 8; ++index)
            {
                if (Value(text[index]) < 0) { return false; }
            }
            return CheckDigit(code.SubString(0, 8)) == text[8];
        }
        /// <summary>计算 8 位本体对应的校验位。</summary>
        /// <param name="body">前 8 位文本。</param>
        /// <returns>校验位字符；本体非法时返回 '0'。</returns>
        [[nodiscard]] static char CheckDigit(StringView body) noexcept
        {
            if (body.Length() != 8) { return '0'; }
            int total = 0;
            for (SizeType index = 0; index < 8; ++index)
            {
                const int value = Value(body.Data()[index]);
                if (value < 0) { return '0'; }
                const int product = (index % 2 == 0) ? value : value * 2;
                total += product / 10 + product % 10;
            }
            return static_cast<char>('0' + (10 - total % 10) % 10);
        }
    private:
        /// <summary>把单个字符换算成 CUSIP 数值。</summary>
        /// <param name="value">字符。</param>
        /// <returns>数值；非法字符返回 -1。</returns>
        static int Value(char value) noexcept
        {
            if (value >= '0' && value <= '9') { return static_cast<int>(value - '0'); }
            if (value >= 'A' && value <= 'Z') { return static_cast<int>(value - 'A') + 10; }
            if (value == '*') { return 36; }
            if (value == '@') { return 37; }
            if (value == '#') { return 38; }
            return -1;
        }
    };
}
#endif  // ASL_FORMATS_CUSIPCODE_H
