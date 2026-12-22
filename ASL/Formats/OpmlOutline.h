// ASL/Formats/OpmlOutline.h
// OPML 大纲
#ifndef ASL_FORMATS_OPMLOUTLINE_H
#define ASL_FORMATS_OPMLOUTLINE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>OPML 大纲节点。</summary>
    struct OpmlNode
    {
        /// <summary>显示文本（text 或 title 属性）。</summary>
        String Text;
        /// <summary>订阅地址（xmlUrl 属性）。</summary>
        String XmlUrl;
        /// <summary>网页地址（htmlUrl 属性）。</summary>
        String HtmlUrl;
        /// <summary>类型（type 属性，如 rss）。</summary>
        String Type;
    };

    /// <summary>OPML 文档摘要。</summary>
    struct OpmlFlatDocument
    {
        /// <summary>文档标题。</summary>
        String Title;
        /// <summary>节点列表（已拍平）。</summary>
        Collections::List<OpmlNode> Nodes;
    };

    /// <summary>OPML 大纲解析器。</summary>
    /// <remarks>
    /// outline 元素可以互相嵌套，这里不还原层级，而是把所有节点按出现顺序拍平，
    /// 每个节点保留自己的属性。属性值可能用双引号也可能用单引号包裹，
    /// 解析时两种都接受。
    /// </remarks>
    class OpmlOutlineParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        OpmlOutlineParser() = delete;
        /// <summary>解析 OPML 文本。</summary>
        /// <param name="text">XML 文本。</param>
        /// <param name="document">输出摘要。</param>
        /// <returns>节点条数。</returns>
        static SizeType Parse(StringView text, OpmlFlatDocument& document)
        {
            OpmlFlatDocument result;
            const String source(text);
            String lower(text);
            lower.ToLowerInPlace();
            const char* data = lower.CStr();
            const SizeType length = lower.Length();
            const SizeType titleOpen = Find(data, length, 0, "<title");
            if (titleOpen != StringView::NPos)
            {
                const SizeType start = lower.IndexOf('>', titleOpen);
                const SizeType close = start == StringView::NPos
                                           ? StringView::NPos
                                           : lower.IndexOf(StringView("</title"), start + 1);
                if (close != StringView::NPos)
                {
                    result.Title = String(source.SubView(start + 1, close - start - 1).Trim());
                }
            }
            SizeType cursor = 0;
            while (true)
            {
                const SizeType open = Find(data, length, cursor, "<outline");
                if (open == StringView::NPos) { break; }
                const SizeType close = lower.IndexOf('>', open);
                if (close == StringView::NPos) { break; }
                const StringView lowerTag = lower.SubView(open, close - open);
                const StringView rawTag = source.SubView(open, close - open);
                OpmlNode node;
                node.Text = Attribute(lowerTag, rawTag, "text");
                if (node.Text.IsEmpty()) { node.Text = Attribute(lowerTag, rawTag, "title"); }
                node.XmlUrl = Attribute(lowerTag, rawTag, "xmlurl");
                node.HtmlUrl = Attribute(lowerTag, rawTag, "htmlurl");
                node.Type = Attribute(lowerTag, rawTag, "type");
                result.Nodes.PushBack(std::move(node));
                cursor = close + 1;
            }
            document = std::move(result);
            return document.Nodes.Count();
        }
        /// <summary>统计带订阅地址的节点个数。</summary>
        /// <param name="document">文档摘要。</param>
        /// <returns>带 xmlUrl 的节点个数。</returns>
        [[nodiscard]] static SizeType FeedCount(const OpmlFlatDocument& document) noexcept
        {
            SizeType total = 0;
            for (SizeType index = 0; index < document.Nodes.Count(); ++index)
            {
                total += document.Nodes[index].XmlUrl.IsEmpty() ? 0u : 1u;
            }
            return total;
        }
    private:
        /// <summary>不区分大小写查找子串。</summary>
        /// <param name="data">小写文本。</param>
        /// <param name="length">长度。</param>
        /// <param name="start">起点。</param>
        /// <param name="pattern">小写模式。</param>
        /// <returns>位置；未找到返回 NPos。</returns>
        static SizeType Find(const char* data, SizeType length, SizeType start,
                             const char* pattern) noexcept
        {
            const SizeType patternLength = StringView(pattern).Length();
            if (patternLength == 0 || start >= length) { return StringView::NPos; }
            for (SizeType index = start; index + patternLength <= length; ++index)
            {
                SizeType matched = 0;
                while (matched < patternLength && data[index + matched] == pattern[matched])
                {
                    ++matched;
                }
                if (matched == patternLength) { return index; }
            }
            return StringView::NPos;
        }
        /// <summary>抽取标签内的属性值。</summary>
        /// <param name="lowerTag">小写标签文本（用于定位）。</param>
        /// <param name="rawTag">原始大小写标签文本（用于取值）。</param>
        /// <param name="name">小写属性名。</param>
        /// <returns>属性值；缺失返回空串。</returns>
        static String Attribute(StringView lowerTag, StringView rawTag, const char* name)
        {
            const StringView key(name);
            const SizeType position = lowerTag.IndexOf(key);
            if (position == StringView::NPos) { return String(); }
            const SizeType equals = lowerTag.IndexOf('=', position);
            if (equals == StringView::NPos) { return String(); }
            SizeType start = equals + 1;
            while (start < lowerTag.Length() && lowerTag.Data()[start] == ' ') { ++start; }
            if (start >= lowerTag.Length()) { return String(); }
            const char quote = lowerTag.Data()[start];
            if (quote != '"' && quote != '\'') { return String(); }
            const SizeType close = lowerTag.IndexOf(quote, start + 1);
            if (close == StringView::NPos) { return String(); }
            return String(rawTag.SubString(start + 1, close - start - 1));
        }
    };
}
#endif  // ASL_FORMATS_OPMLOUTLINE_H
