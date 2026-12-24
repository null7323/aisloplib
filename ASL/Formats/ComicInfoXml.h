// ASL/Formats/ComicInfoXml.h
// ComicInfo.xml 漫画元数据
#ifndef ASL_FORMATS_COMICINFOXML_H
#define ASL_FORMATS_COMICINFOXML_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ComicInfo.xml 摘要字段。</summary>
    struct ComicInfoXmlInfo
    {
        /// <summary>系列名（&lt;Series&gt;）。</summary>
        String Series;
        /// <summary>期号（&lt;Number&gt;）。</summary>
        String Number;
        /// <summary>标题（&lt;Title&gt;）。</summary>
        String Title;
        /// <summary>简介（&lt;Summary&gt;）。</summary>
        String Summary;
        /// <summary>页数（&lt;PageCount&gt;）；缺失或非数字为 0。</summary>
        Int32 PageCount = 0;
    };

    /// <summary>ComicInfo.xml 解析器。</summary>
    /// <remarks>
    /// 只取根元素下的简单文本子元素，不支持命名空间、嵌套同名元素或 CDATA。
    /// 元素内容会先做首尾空白裁剪。
    /// </remarks>
    class ComicInfoXml final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ComicInfoXml() = delete;

        /// <summary>解析 ComicInfo.xml 文本。</summary>
        /// <param name="xml">XML 文本。</param>
        /// <param name="info">输出摘要。</param>
        /// <returns>至少命中一个已知元素时返回 true。</returns>
        static bool Parse(StringView xml, ComicInfoXmlInfo& info)
        {
            if (xml.IsEmpty()) { return false; }
            ComicInfoXmlInfo result;
            String text;
            bool found = false;
            if (ReadElement(xml, "Series", text)) { result.Series = text; found = true; }
            if (ReadElement(xml, "Number", text)) { result.Number = text; found = true; }
            if (ReadElement(xml, "Title", text)) { result.Title = text; found = true; }
            if (ReadElement(xml, "Summary", text)) { result.Summary = text; found = true; }
            if (ReadElement(xml, "PageCount", text))
            {
                result.PageCount = ToInt(text);
                found = true;
            }
            if (!found) { return false; }
            info = std::move(result);
            return true;
        }

        /// <summary>判断文本是否是 ComicInfo 文档。</summary>
        /// <param name="xml">XML 文本。</param>
        /// <returns>首个非空白字符起以 &lt;ComicInfo 开头返回 true。</returns>
        static bool HasRoot(StringView xml) noexcept
        {
            return xml.TrimStart().StartsWith(StringView("<ComicInfo"));
        }

    private:
        /// <summary>读取一个简单元素的内容。</summary>
        /// <param name="xml">XML 文本。</param>
        /// <param name="name">元素名。</param>
        /// <param name="value">输出内容。</param>
        /// <returns>开闭标签都找到返回 true。</returns>
        static bool ReadElement(StringView xml, StringView name, String& value)
        {
            String open("<");
            open.Append(name);
            open.Append('>');
            const SizeType start = xml.IndexOf(open.View());
            if (start == StringView::NPos) { return false; }
            const SizeType contentStart = start + open.Length();
            String close("</");
            close.Append(name);
            close.Append('>');
            const SizeType end = xml.IndexOf(close.View(), contentStart);
            if (end == StringView::NPos) { return false; }
            value = String(xml.SubString(contentStart, end - contentStart).Trim());
            return true;
        }

        /// <summary>把十进制文本转成整数。</summary>
        /// <param name="text">文本。</param>
        /// <returns>数值；遇到非数字停止，全非数字返回 0。</returns>
        static Int32 ToInt(StringView text) noexcept
        {
            Int32 value = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text.Data()[index];
                if (ch < '0' || ch > '9') { break; }
                value = value * 10 + static_cast<Int32>(ch - '0');
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_COMICINFOXML_H
