// ASL/Formats/HtmlMetaTags.h
// HTML meta 标签抽取（name / property 与 content）
#ifndef ASL_FORMATS_HTMLMETATAGS_H
#define ASL_FORMATS_HTMLMETATAGS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>单条 meta 标签字段。</summary>
    struct HtmlMetaTagsInfo
    {
        /// <summary>name 或 property 属性的值。</summary>
        String Name;
        /// <summary>content 属性的值。</summary>
        String Content;
        /// <summary>键是否取自 property 属性。</summary>
        bool IsProperty = false;
    };

    /// <summary>HTML meta 标签抽取器。</summary>
    /// <remarks>
    /// 逐个定位 meta 起始标签并按 &gt; 截断，再从中取 name、property、
    /// content 三个属性；没有 name 也没有 property 的标签跳过不计数。
    /// 结果写入调用方数组，超出容量时只计数不写入。
    /// </remarks>
    class HtmlMetaTags final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HtmlMetaTags() = delete;
        /// <summary>抽取全部 meta 标签。</summary>
        /// <param name="html">HTML 文本。</param>
        /// <param name="output">调用方数组，可为空。</param>
        /// <param name="capacity">数组容量。</param>
        /// <returns>命中的 meta 标签总数。</returns>
        static SizeType Parse(StringView html, HtmlMetaTagsInfo* output, SizeType capacity)
        {
            SizeType count = 0;
            SizeType offset = 0;
            while (true)
            {
                const SizeType open = html.IndexOf(StringView("<meta"), offset);
                if (open == StringView::NPos) { break; }
                const SizeType close = html.IndexOf('>', open);
                if (close == StringView::NPos) { break; }
                const StringView tag = html.SubView(open, close - open + 1);
                offset = close + 1;
                const StringView name = Attribute(tag, StringView("name"));
                const StringView property = Attribute(tag, StringView("property"));
                if (name.IsEmpty() && property.IsEmpty()) { continue; }
                if (output != nullptr && count < capacity)
                {
                    HtmlMetaTagsInfo item;
                    item.Name = String(name.IsEmpty() ? property : name);
                    item.Content = String(Attribute(tag, StringView("content")));
                    item.IsProperty = name.IsEmpty();
                    output[count] = std::move(item);
                }
                ++count;
            }
            return count;
        }
        /// <summary>取标签里的属性值。</summary>
        /// <param name="tag">标签文本。</param>
        /// <param name="name">属性名。</param>
        /// <returns>属性值；未找到返回空视图。</returns>
        static StringView Attribute(StringView tag, StringView name)
        {
            const SizeType at = tag.IndexOf(name);
            if (at == StringView::NPos) { return StringView(); }
            SizeType index = at + name.Length();
            while (index < tag.Length() && (tag[index] == ' ' || tag[index] == '=')) { ++index; }
            if (index >= tag.Length()) { return StringView(); }
            const char quote = tag[index];
            if (quote != '"' && quote != '\'') { return StringView(); }
            const SizeType start = index + 1;
            const SizeType end = tag.IndexOf(quote, start);
            if (end == StringView::NPos) { return StringView(); }
            return tag.SubView(start, end - start);
        }
    };
}
#endif  // ASL_FORMATS_HTMLMETATAGS_H
