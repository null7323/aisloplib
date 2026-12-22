// ASL/Formats/MicCode.h
// MIC 市场识别代码（ISO 10383）
#ifndef ASL_FORMATS_MICCODE_H
#define ASL_FORMATS_MICCODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>MIC 市场识别代码字段。</summary>
    struct MicCodeInfo
    {
        /// <summary>4 位代码原文。</summary>
        String Code;
        /// <summary>是否属于测试用代码（末位为 Z）。</summary>
        bool IsTest = false;
        /// <summary>是否属于分段代码（第 3 位为操作单位分隔码 X）。</summary>
        bool IsSegment = false;
    };

    /// <summary>MIC 代码解析器。</summary>
    /// <remarks>
    /// ISO 10383 规定 MIC 为 4 位大写字母数字：前 2 位表示国家或地区，
    /// 第 3 位表示市场类型，第 4 位区分同一国家内的不同市场。以 Z 结尾
    /// 的代码属于测试环境，不得用于真实成交数据。
    /// </remarks>
    class MicCode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MicCode() = delete;
        /// <summary>解析 MIC 代码。</summary>
        /// <param name="code">待解析文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>4 位且字符合法时返回 true。</returns>
        static bool Parse(StringView code, MicCodeInfo& info)
        {
            if (!Validate(code)) { return false; }
            MicCodeInfo result;
            result.Code = String(code);
            result.IsTest = IsTestCode(code);
            result.IsSegment = code.Data()[2] == 'X';
            info = std::move(result);
            return true;
        }
        /// <summary>校验代码长度与字符集。</summary>
        /// <param name="code">待校验文本。</param>
        /// <returns>恰为 4 位大写字母或数字时返回 true。</returns>
        [[nodiscard]] static bool Validate(StringView code) noexcept
        {
            if (code.Length() != 4) { return false; }
            for (SizeType index = 0; index < 4; ++index)
            {
                const char ch = code.Data()[index];
                const bool digit = ch >= '0' && ch <= '9';
                const bool letter = ch >= 'A' && ch <= 'Z';
                if (!digit && !letter) { return false; }
            }
            return true;
        }
        /// <summary>判断是否为测试用代码。</summary>
        /// <param name="code">待判断文本。</param>
        /// <returns>长度为 4 且末位为 Z 时返回 true。</returns>
        [[nodiscard]] static bool IsTestCode(StringView code) noexcept
        {
            if (code.Length() != 4) { return false; }
            return code.Data()[3] == 'Z';
        }
    };
}
#endif  // ASL_FORMATS_MICCODE_H
