// ASL/Formats/RtfHeader.h
// 富文本格式 RTF 头部
#ifndef ASL_FORMATS_RTFHEADER_H
#define ASL_FORMATS_RTFHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>RTF 头部字段。</summary>
    struct RtfFields
    {
        /// <summary>RTF 版本号，即 {\rtf1 里的 1。</summary>
        Int32 Version = 0;
        /// <summary>是否声明 \ansi 字符集。</summary>
        bool HasAnsi = false;
        /// <summary>是否声明默认字体 \deff0。</summary>
        bool HasDefaultFont = false;
        /// <summary>是否含字体表 \fonttbl。</summary>
        bool HasFontTable = false;
    };

    /// <summary>RTF 头部解析器。</summary>
    /// <remarks>
    /// RTF 文件以 "{\rtf" 紧跟版本号开头，随后是字符集（\ansi / \mac / \pc）、
    /// 默认字体号（\deff0）与字体表（\fonttbl）。版本号只能是紧随其后的十进制
    /// 数字，缺失即视为非法文件。
    /// </remarks>
    class RtfHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RtfHeader() = delete;
        /// <summary>解析 RTF 头部。</summary>
        /// <param name="text">文件开头的文本。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>以 {\rtf 加版本号开头时返回 true。</returns>
        static bool Parse(StringView text, RtfFields& fields)
        {
            if (!text.StartsWith(StringView("{\\rtf"))) { return false; }
            SizeType index = 5;
            Int32 version = 0;
            bool hasDigits = false;
            while (index < text.Length() && text[index] >= '0' && text[index] <= '9')
            {
                version = version * 10 + static_cast<Int32>(text[index] - '0');
                hasDigits = true;
                ++index;
            }
            if (!hasDigits) { return false; }
            RtfFields result;
            result.Version = version;
            result.HasAnsi = text.Contains(StringView("\\ansi"));
            result.HasDefaultFont = text.Contains(StringView("\\deff0"));
            result.HasFontTable = text.Contains(StringView("\\fonttbl"));
            fields = std::move(result);
            return true;
        }
        /// <summary>判断是否为 RTF 1.x。</summary>
        /// <param name="fields">字段。</param>
        /// <returns>版本号等于 1 时返回 true。</returns>
        [[nodiscard]] static bool IsVersion1(const RtfFields& fields) noexcept
        {
            return fields.Version == 1;
        }
    };
}
#endif  // ASL_FORMATS_RTFHEADER_H
