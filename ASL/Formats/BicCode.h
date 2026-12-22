// ASL/Formats/BicCode.h
// BIC / SWIFT 银行识别码的分段解析
#ifndef ASL_FORMATS_BICCODE_H
#define ASL_FORMATS_BICCODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>BIC 代码分段结果。</summary>
    struct BicCodeInfo
    {
        /// <summary>银行代码（前 4 位字母）。</summary>
        String BankCode;
        /// <summary>国家代码（第 5 至第 6 位字母，ISO 3166-1）。</summary>
        String CountryCode;
        /// <summary>地区代码（第 7 至第 8 位字母数字）。</summary>
        String LocationCode;
        /// <summary>分行代码（第 9 至第 11 位，8 位 BIC 时为空）。</summary>
        String BranchCode;
        /// <summary>代码总长度，取值 8 或 11；非法时为 0。</summary>
        SizeType Length = 0;
    };

    /// <summary>BIC 代码解析器。</summary>
    /// <remarks>
    /// BIC 有 8 位与 11 位两种长度：4 位银行代码 + 2 位国家代码 +
    /// 2 位地区代码构成 8 位主码，再补 3 位分行代码则为 11 位。
    /// 主要分行常把分行代码写成 XXX，表示由总部处理。
    /// </remarks>
    class BicCode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BicCode() = delete;
        /// <summary>解析 BIC 代码。</summary>
        /// <param name="code">待解析文本。</param>
        /// <param name="info">输出分段结果。</param>
        /// <returns>长度与字符集合法时返回 true。</returns>
        static bool Parse(StringView code, BicCodeInfo& info)
        {
            if (!Validate(code)) { return false; }
            BicCodeInfo result;
            result.BankCode = String(code.SubString(0, 4));
            result.CountryCode = String(code.SubString(4, 2));
            result.LocationCode = String(code.SubString(6, 2));
            if (code.Length() == 11) { result.BranchCode = String(code.SubString(8, 3)); }
            result.Length = code.Length();
            info = std::move(result);
            return true;
        }
        /// <summary>校验长度与字符集。</summary>
        /// <param name="code">待校验文本。</param>
        /// <returns>8 位或 11 位且各段字符类型正确时返回 true。</returns>
        [[nodiscard]] static bool Validate(StringView code) noexcept
        {
            if (code.Length() != 8 && code.Length() != 11) { return false; }
            const char* text = code.Data();
            for (SizeType index = 0; index < 6; ++index)
            {
                if (text[index] < 'A' || text[index] > 'Z') { return false; }
            }
            for (SizeType index = 6; index < code.Length(); ++index)
            {
                if (!IsUpperAlnum(text[index])) { return false; }
            }
            return true;
        }
        /// <summary>判断是否为 11 位带分行代码的 BIC。</summary>
        /// <param name="code">待判断文本。</param>
        /// <returns>长度为 11 时返回 true。</returns>
        [[nodiscard]] static bool HasBranch(StringView code) noexcept
        {
            return code.Length() == 11;
        }
    private:
        /// <summary>判断是否为大写字母或数字。</summary>
        /// <param name="value">字符。</param>
        /// <returns>属于 0 至 9 或 A 至 Z 返回 true。</returns>
        static bool IsUpperAlnum(char value) noexcept
        {
            if (value >= '0' && value <= '9') { return true; }
            return value >= 'A' && value <= 'Z';
        }
    };
}
#endif  // ASL_FORMATS_BICCODE_H
