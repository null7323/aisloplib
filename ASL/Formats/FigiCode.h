// ASL/Formats/FigiCode.h
// FIGI 金融工具全球标识符的校验
#ifndef ASL_FORMATS_FIGICODE_H
#define ASL_FORMATS_FIGICODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>FIGI 代码拆解结果。</summary>
    struct FigiCodeInfo
    {
        /// <summary>完整 12 位代码。</summary>
        String Code;
        /// <summary>前缀（前 2 位，标识数据提供方，如 BB、GG）。</summary>
        String Prefix;
        /// <summary>工具编号（第 4 至第 11 位，共 8 位）。</summary>
        String Body;
        /// <summary>校验位字符。</summary>
        char CheckDigit = '0';
    };

    /// <summary>FIGI 代码解析器。</summary>
    /// <remarks>
    /// FIGI 固定 12 位：2 位前缀 + 1 位固定字母 G + 8 位工具编号 +
    /// 1 位校验位。校验算法与 CUSIP 相同：前 11 位逐位取 1、2 交替权重，
    /// 字母按 A=10 … Z=35 取值，乘积分十位与个位累加后再对 10 取补。
    /// </remarks>
    class FigiCode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FigiCode() = delete;
        /// <summary>解析 FIGI 代码。</summary>
        /// <param name="code">待解析文本。</param>
        /// <param name="info">输出拆解结果。</param>
        /// <returns>代码通过校验时返回 true。</returns>
        static bool Parse(StringView code, FigiCodeInfo& info)
        {
            if (!Validate(code)) { return false; }
            FigiCodeInfo result;
            result.Code = String(code);
            result.Prefix = String(code.SubString(0, 2));
            result.Body = String(code.SubString(3, 8));
            result.CheckDigit = code.Data()[11];
            info = std::move(result);
            return true;
        }
        /// <summary>校验代码长度、前缀与校验位。</summary>
        /// <param name="code">待校验文本。</param>
        /// <returns>完全合法返回 true。</returns>
        [[nodiscard]] static bool Validate(StringView code) noexcept
        {
            if (code.Length() != 12) { return false; }
            const char* text = code.Data();
            for (SizeType index = 0; index < 2; ++index)
            {
                if (text[index] < 'A' || text[index] > 'Z') { return false; }
            }
            if (text[11] < '0' || text[11] > '9') { return false; }
            return CheckDigit(code.SubString(0, 11)) == text[11];
        }
        /// <summary>计算 11 位本体对应的校验位。</summary>
        /// <param name="body">前 11 位文本。</param>
        /// <returns>校验位字符；本体非法时返回 '0'。</returns>
        [[nodiscard]] static char CheckDigit(StringView body) noexcept
        {
            if (body.Length() != 11) { return '0'; }
            int total = 0;
            for (SizeType index = 0; index < 11; ++index)
            {
                const int value = Value(body.Data()[index]);
                if (value < 0) { return '0'; }
                const int product = (index % 2 == 0) ? value : value * 2;
                total += product / 10 + product % 10;
            }
            return static_cast<char>('0' + (10 - total % 10) % 10);
        }
    private:
        /// <summary>把单个字符换算成 FIGI 数值。</summary>
        /// <param name="value">字符。</param>
        /// <returns>数值；非法字符返回 -1。</returns>
        static int Value(char value) noexcept
        {
            if (value >= '0' && value <= '9') { return static_cast<int>(value - '0'); }
            if (value >= 'A' && value <= 'Z') { return static_cast<int>(value - 'A') + 10; }
            return -1;
        }
    };
}
#endif  // ASL_FORMATS_FIGICODE_H
