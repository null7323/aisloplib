// ASL/Formats/SamHeader.h
// SAM 头部（@HD / @SQ / @RG）解析
#ifndef ASL_FORMATS_SAMHEADER_H
#define ASL_FORMATS_SAMHEADER_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>SAM 头部字段。</summary>
    struct SamHeaderInfo
    {
        /// <summary>@HD 行里的 VN 值，即格式版本。</summary>
        String Version;
        /// <summary>@SQ 行数，即参考序列数。</summary>
        SizeType ReferenceCount = 0;
        /// <summary>@RG 行数。</summary>
        SizeType ReadGroupCount = 0;
    };

    /// <summary>SAM 头部解析器。</summary>
    /// <remarks>
    /// 头部行以 @ 开头，字段用制表符分隔。解析只关心 @HD 的 VN 值、
    /// @SQ 与 @RG 的行数，其余头部行仅计入行数。
    /// </remarks>
    class SamHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SamHeader() = delete;
        /// <summary>解析头部文本。</summary>
        /// <param name="text">SAM 文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>头部行数。</returns>
        static SizeType Parse(StringView text, SamHeaderInfo& info)
        {
            SamHeaderInfo result;
            SizeType lineCount = 0;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index];
                if (!line.StartsWith(StringView("@"))) { continue; }
                ++lineCount;
                if (line.StartsWith(StringView("@HD")))
                {
                    result.Version = String(TagValue(line, StringView("VN:")));
                }
                else if (line.StartsWith(StringView("@SQ")))
                {
                    ++result.ReferenceCount;
                }
                else if (line.StartsWith(StringView("@RG")))
                {
                    ++result.ReadGroupCount;
                }
            }
            info = std::move(result);
            return lineCount;
        }
        /// <summary>取制表符分隔字段中某个标签的值。</summary>
        /// <param name="line">单行文本。</param>
        /// <param name="tag">含冒号的标签，如 VN:。</param>
        /// <returns>标签值；未找到返回空视图。</returns>
        static StringView TagValue(StringView line, StringView tag)
        {
            const SizeType at = line.IndexOf(tag);
            if (at == StringView::NPos) { return StringView(); }
            const SizeType start = at + tag.Length();
            SizeType index = start;
            while (index < line.Length() && line[index] != '\t' && line[index] != '\r') { ++index; }
            return line.SubView(start, index - start);
        }
    };
}
#endif  // ASL_FORMATS_SAMHEADER_H
