// ASL/Formats/CifHeader.h
// mmCIF 数据块名与标签统计
#ifndef ASL_FORMATS_CIFHEADER_H
#define ASL_FORMATS_CIFHEADER_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>mmCIF 头部字段。</summary>
    struct CifHeaderInfo
    {
        /// <summary>data_ 之后的数据块名。</summary>
        String BlockName;
        /// <summary>以 _ 开头的标签条数。</summary>
        SizeType TagCount = 0;
        /// <summary>_cell_length_a 标签的值。</summary>
        String CellLengthA;
    };

    /// <summary>mmCIF 头部解析器。</summary>
    /// <remarks>
    /// 逐行扫描：data_ 开头的行给出块名，# 开头的行是注释，
    /// 下划线开头的行计为标签，标签值与标签用空白分隔。
    /// </remarks>
    class CifHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CifHeader() = delete;
        /// <summary>解析头部文本。</summary>
        /// <param name="text">mmCIF 文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>标签条数。</returns>
        static SizeType Parse(StringView text, CifHeaderInfo& info)
        {
            CifHeaderInfo result;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index].Trim();
                if (line.IsEmpty() || line[0] == '#') { continue; }
                if (line.StartsWith(StringView("data_")))
                {
                    result.BlockName = String(line.SubView(5).Trim());
                    continue;
                }
                if (line[0] != '_') { continue; }
                ++result.TagCount;
                if (line.StartsWith(StringView("_cell_length_a")))
                {
                    result.CellLengthA = String(TagValue(line));
                }
            }
            info = std::move(result);
            return info.TagCount;
        }
        /// <summary>取标签名之后的值。</summary>
        /// <param name="line">单行文本。</param>
        /// <returns>标签值；没有值返回空视图。</returns>
        [[nodiscard]] static StringView TagValue(StringView line) noexcept
        {
            SizeType index = 0;
            while (index < line.Length() && line[index] != ' ' && line[index] != '\t') { ++index; }
            while (index < line.Length() && (line[index] == ' ' || line[index] == '\t')) { ++index; }
            return line.SubView(index);
        }
    };
}
#endif  // ASL_FORMATS_CIFHEADER_H
