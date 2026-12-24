// ASL/Formats/LeiCode.h
// LEI 法律实体标识符的模 97 校验
#ifndef ASL_FORMATS_LEICODE_H
#define ASL_FORMATS_LEICODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>LEI 代码拆解结果。</summary>
    struct LeiCodeInfo
    {
        /// <summary>完整 20 位代码。</summary>
        String Code;
        /// <summary>本地运营单位代码（前 4 位，由 LOU 发放）。</summary>
        String Lou;
        /// <summary>实体编号（第 5 至第 18 位）。</summary>
        String EntityId;
        /// <summary>两位校验数字。</summary>
        String CheckDigits;
    };

    /// <summary>LEI 代码解析器。</summary>
    /// <remarks>
    /// 按 ISO 17442，LEI 固定 20 位：前 18 位为大写字母或数字的本体，
    /// 后 2 位是校验数字。校验沿用 IBAN 的模 97 方案：把字母按
    /// A=10 … Z=35 展开，本体之后补两位 0 求余，校验值 = 98 - 余数；
    /// 因此含校验位的 20 位整体对 97 取余必须等于 1。
    /// </remarks>
    class LeiCode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LeiCode() = delete;
        /// <summary>解析 LEI 代码。</summary>
        /// <param name="code">待解析文本。</param>
        /// <param name="info">输出拆解结果。</param>
        /// <returns>代码通过模 97 校验时返回 true。</returns>
        static bool Parse(StringView code, LeiCodeInfo& info)
        {
            if (!Validate(code)) { return false; }
            LeiCodeInfo result;
            result.Code = String(code);
            result.Lou = String(code.SubString(0, 4));
            result.EntityId = String(code.SubString(4, 14));
            result.CheckDigits = String(code.SubString(18, 2));
            info = std::move(result);
            return true;
        }
        /// <summary>校验长度、字符集与模 97 校验位。</summary>
        /// <param name="code">待校验文本。</param>
        /// <returns>完全合法返回 true。</returns>
        [[nodiscard]] static bool Validate(StringView code) noexcept
        {
            if (code.Length() != 20) { return false; }
            const char* text = code.Data();
            if (text[18] < '0' || text[18] > '9') { return false; }
            if (text[19] < '0' || text[19] > '9') { return false; }
            const int remainder = Remainder(code);
            return remainder == 1;
        }
        /// <summary>计算 18 位本体对应的两位校验数字。</summary>
        /// <param name="body">前 18 位文本。</param>
        /// <returns>两位校验数字文本；本体非法时返回空串。</returns>
        [[nodiscard]] static String CheckDigits(StringView body)
        {
            if (body.Length() != 18) { return String(); }
            const int remainder = Remainder(body);
            if (remainder < 0) { return String(); }
            const int value = 98 - (remainder * 100) % 97;
            String result;
            result.PushBack(static_cast<char>('0' + value / 10));
            result.PushBack(static_cast<char>('0' + value % 10));
            return result;
        }
    private:
        /// <summary>按 ISO 17442 规则对文本求模 97 余数。</summary>
        /// <param name="text">待求余文本。</param>
        /// <returns>余数；含非法字符返回 -1。</returns>
        static int Remainder(StringView text) noexcept
        {
            int remainder = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text.Data()[index];
                if (ch >= '0' && ch <= '9')
                {
                    remainder = (remainder * 10 + static_cast<int>(ch - '0')) % 97;
                    continue;
                }
                if (ch < 'A' || ch > 'Z') { return -1; }
                const int value = static_cast<int>(ch - 'A') + 10;
                remainder = (remainder * 100 + value) % 97;
            }
            return remainder;
        }
    };
}
#endif  // ASL_FORMATS_LEICODE_H
