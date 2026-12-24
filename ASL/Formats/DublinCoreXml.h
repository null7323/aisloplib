// ASL/Formats/DublinCoreXml.h
// Dublin Core 元数据
#ifndef ASL_FORMATS_DUBLINCOREXML_H
#define ASL_FORMATS_DUBLINCOREXML_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Dublin Core 元数据字段。</summary>
    struct DublinCoreFields
    {
        /// <summary>标题（dc:title）。</summary>
        String Title;
        /// <summary>责任者（dc:creator）。</summary>
        String Creator;
        /// <summary>日期（dc:date）。</summary>
        String Date;
        /// <summary>语种（dc:language）。</summary>
        String Language;
        /// <summary>主题元素个数。</summary>
        SizeType SubjectCount = 0;
    };

    /// <summary>Dublin Core 元数据解析器。</summary>
    /// <remarks>
    /// Dublin Core 用带 dc 前缀的 15 个核心元素描述资源：dc:title、dc:creator、
    /// dc:subject、dc:date、dc:language 等，既可内嵌在 XML 文档里，
    /// 也可出现在 OAI-PMH 等封装中。本类只取首个标题、责任者、日期、语种，
    /// 并统计 dc:subject 个数，不解析命名空间声明与属性。
    /// </remarks>
    class DublinCoreXml final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DublinCoreXml() = delete;
        /// <summary>解析 Dublin Core 字段。</summary>
        /// <param name="text">文档全文。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>含 dc 前缀元素返回 true。</returns>
        static bool Parse(StringView text, DublinCoreFields& fields)
        {
            if (!IsValid(text)) { return false; }
            DublinCoreFields result;
            result.Title = ElementText(text, StringView("<dc:title>"), StringView("</dc:title>"));
            result.Creator = ElementText(text, StringView("<dc:creator>"), StringView("</dc:creator>"));
            result.Date = ElementText(text, StringView("<dc:date>"), StringView("</dc:date>"));
            result.Language = ElementText(text, StringView("<dc:language>"), StringView("</dc:language>"));
            result.SubjectCount = CountTag(text, StringView("<dc:subject"));
            fields = std::move(result);
            return true;
        }
        /// <summary>粗略判断是否为 Dublin Core 文档。</summary>
        /// <param name="text">文档全文。</param>
        /// <returns>含 dc: 前缀元素返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView text) noexcept
        {
            return text.Contains(StringView("<dc:"));
        }
        /// <summary>判断是否取到责任者。</summary>
        /// <param name="fields">字段。</param>
        /// <returns>责任者非空返回 true。</returns>
        [[nodiscard]] static bool HasCreator(const DublinCoreFields& fields) noexcept
        {
            return !fields.Creator.IsEmpty();
        }
    private:
        /// <summary>取元素文本。</summary>
        /// <param name="text">文档全文。</param>
        /// <param name="open">开始标签。</param>
        /// <param name="close">结束标签。</param>
        /// <returns>文本；缺失返回空串。</returns>
        static String ElementText(StringView text, StringView open, StringView close)
        {
            const SizeType start = text.IndexOf(open);
            if (start == StringView::NPos) { return String(); }
            const SizeType contentStart = start + open.Length();
            const SizeType end = text.IndexOf(close, contentStart);
            if (end == StringView::NPos) { return String(); }
            return String(text.SubView(contentStart, end - contentStart).Trim());
        }
        /// <summary>统计标签出现次数。</summary>
        /// <param name="text">文档全文。</param>
        /// <param name="tag">标签前缀。</param>
        /// <returns>出现次数。</returns>
        static SizeType CountTag(StringView text, StringView tag) noexcept
        {
            SizeType count = 0;
            SizeType start = 0;
            const SizeType textLength = text.Length();
            while (start < textLength)
            {
                const SizeType found = text.IndexOf(tag, start);
                if (found == StringView::NPos) { break; }
                ++count;
                start = found + tag.Length();
            }
            return count;
        }
    };
}
#endif  // ASL_FORMATS_DUBLINCOREXML_H
