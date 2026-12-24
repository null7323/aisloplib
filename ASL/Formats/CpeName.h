// ASL/Formats/CpeName.h
// CPE 2.3 格式化名称
#ifndef ASL_FORMATS_CPENAME_H
#define ASL_FORMATS_CPENAME_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>CPE 字段。</summary>
    struct CpeNameInfo
    {
        /// <summary>部件（a 应用、o 操作系统、h 硬件）。</summary>
        String Part;
        /// <summary>厂商（已反转义）。</summary>
        String Vendor;
        /// <summary>产品（已反转义）。</summary>
        String Product;
        /// <summary>版本（已反转义）。</summary>
        String Version;
        /// <summary>实际切出的段数（合法值为 13）。</summary>
        SizeType ComponentCount = 0;
        /// <summary>是否合法。</summary>
        bool IsValid = false;
    };

    /// <summary>CPE 2.3 解析器。</summary>
    /// <remarks>
    /// 格式为 cpe:2.3:part:vendor:product:version:update:edition:language:
    /// sw_edition:target_sw:target_hw:other，共 13 段。
    /// 段内的 "\:" 是转义冒号，切分时必须跳过；"*" 与 "-" 分别表示任意与不适用。
    /// </remarks>
    class CpeName final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CpeName() = delete;

        /// <summary>合法段数。</summary>
        static constexpr SizeType TotalComponents = 13;

        /// <summary>解析 CPE 2.3 名称。</summary>
        /// <param name="name">CPE 文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>13 段且前两段为 cpe、2.3 时返回 true。</returns>
        static bool Parse(StringView name, CpeNameInfo& info)
        {
            const Collections::List<StringView> parts = SplitSegments(name);
            if (parts.Count() != TotalComponents) { return false; }
            if (parts[0] != StringView("cpe") || parts[1] != StringView("2.3")) { return false; }
            CpeNameInfo result;
            result.Part = Unescape(parts[2]);
            result.Vendor = Unescape(parts[3]);
            result.Product = Unescape(parts[4]);
            result.Version = Unescape(parts[5]);
            result.ComponentCount = parts.Count();
            result.IsValid = true;
            info = std::move(result);
            return true;
        }

        /// <summary>去掉反斜杠转义。</summary>
        /// <param name="field">段文本。</param>
        /// <returns>反转义后的文本。</returns>
        static String Unescape(StringView field)
        {
            String result;
            const SizeType fieldLength = field.Length();
            for (SizeType index = 0; index < fieldLength; ++index)
            {
                const char ch = field.Data()[index];
                if (ch == '\\' && index + 1 < field.Length())
                {
                    ++index;
                    result.PushBack(field.Data()[index]);
                    continue;
                }
                result.PushBack(ch);
            }
            return result;
        }

        /// <summary>判断部件字符是否合法。</summary>
        /// <param name="part">部件字符。</param>
        /// <returns>a、o、h 或通配 * 之一返回 true。</returns>
        static bool IsValidPart(char part) noexcept
        {
            return part == 'a' || part == 'o' || part == 'h' || part == '*';
        }

    private:
        /// <summary>按未转义的冒号切段。</summary>
        /// <param name="name">CPE 文本。</param>
        /// <returns>段列表。</returns>
        static Collections::List<StringView> SplitSegments(StringView name)
        {
            Collections::List<StringView> parts;
            SizeType start = 0;
            for (SizeType index = 0; index <= name.Length(); ++index)
            {
                const bool atEnd = index == name.Length();
                if (!atEnd)
                {
                    const char ch = name.Data()[index];
                    if (ch == '\\')
                    {
                        ++index;
                        continue;
                    }
                    if (ch != ':') { continue; }
                }
                parts.PushBack(name.SubString(start, index - start));
                start = index + 1;
            }
            return parts;
        }
    };
}
#endif  // ASL_FORMATS_CPENAME_H
