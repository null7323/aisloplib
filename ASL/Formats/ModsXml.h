// ASL/Formats/ModsXml.h
// MODS 元数据摘要
#ifndef ASL_FORMATS_MODSXML_H
#define ASL_FORMATS_MODSXML_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>MODS 元数据摘要。</summary>
    struct ModsXmlDocument
    {
        /// <summary>标题（第一个 title 元素文本）。</summary>
        String Title;
        /// <summary>名称（第一个 namePart 元素文本）。</summary>
        String NamePart;
        /// <summary>主题元素个数。</summary>
        SizeType SubjectCount = 0;
    };

    /// <summary>MODS 元数据解析器。</summary>
    /// <remarks>
    /// MODS（Metadata Object Description Schema）以 mods 为根元素，
    /// 标题写在 titleInfo/title，责任者写在 name/namePart，主题在 subject 里。
    /// 本类只取第一个标题、第一个名称部分并统计 subject 个数，
    /// 不处理命名空间前缀、属性与嵌套角色。
    /// </remarks>
    class ModsXml final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ModsXml() = delete;
        /// <summary>解析 MODS 摘要。</summary>
        /// <param name="text">文档全文。</param>
        /// <param name="document">输出摘要。</param>
        /// <returns>含 mods 根元素返回 true。</returns>
        static bool Parse(StringView text, ModsXmlDocument& document)
        {
            if (!IsValid(text)) { return false; }
            ModsXmlDocument result;
            result.Title = ElementText(text, StringView("<title>"), StringView("</title>"));
            result.NamePart = ElementText(text, StringView("<namePart>"), StringView("</namePart>"));
            result.SubjectCount = CountTag(text, StringView("<subject"));
            document = std::move(result);
            return true;
        }
        /// <summary>粗略判断是否为 MODS 文档。</summary>
        /// <param name="text">文档全文。</param>
        /// <returns>含 mods 根元素返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView text) noexcept
        {
            return text.Contains(StringView("<mods"));
        }
        /// <summary>判断是否含主题。</summary>
        /// <param name="document">摘要。</param>
        /// <returns>主题个数大于 0 返回 true。</returns>
        [[nodiscard]] static bool HasSubjects(const ModsXmlDocument& document) noexcept
        {
            return document.SubjectCount > 0;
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
#endif  // ASL_FORMATS_MODSXML_H
