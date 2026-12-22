// ASL/Formats/RssAtomFeed.h
// RSS 2.0 与 Atom 1.0 订阅源
#ifndef ASL_FORMATS_RSSATOMFEED_H
#define ASL_FORMATS_RSSATOMFEED_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>订阅源条目。</summary>
    struct FeedItem
    {
        /// <summary>标题。</summary>
        String Title;
        /// <summary>链接。</summary>
        String Link;
        /// <summary>唯一标识（RSS 的 guid / Atom 的 id）。</summary>
        String Identifier;
        /// <summary>发布时间文本。</summary>
        String Published;
    };

    /// <summary>订阅源摘要。</summary>
    struct FeedDocument
    {
        /// <summary>是否为 Atom 格式。</summary>
        bool IsAtom = false;
        /// <summary>频道标题。</summary>
        String Title;
        /// <summary>频道主页。</summary>
        String Link;
        /// <summary>条目列表。</summary>
        Collections::List<FeedItem> Items;
    };

    /// <summary>RSS / Atom 订阅源解析器。</summary>
    /// <remarks>
    /// 两种格式的条目分别是 &lt;item&gt; 与 &lt;entry&gt;，字段名也不同
    /// （pubDate / guid 对 updated / id），因此用一次不区分大小写的标签定位，
    /// 再按字段名分别取值。Atom 的 link 是带 href 属性的空标签，需要单独处理。
    /// </remarks>
    class RssAtomFeed final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RssAtomFeed() = delete;
        /// <summary>解析订阅源文本。</summary>
        /// <param name="text">XML 文本。</param>
        /// <param name="document">输出摘要。</param>
        /// <returns>条目条数。</returns>
        static SizeType Parse(StringView text, FeedDocument& document)
        {
            FeedDocument result;
            const String source(text);
            String lower(text);
            lower.ToLowerInPlace();
            const char* data = lower.CStr();
            const SizeType length = lower.Length();
            const SizeType atomEntry = Find(data, length, 0, "<entry");
            result.IsAtom = atomEntry != StringView::NPos;
            const char* openTag = result.IsAtom ? "<entry" : "<item";
            const char* closeTag = result.IsAtom ? "</entry" : "</item";
            SizeType cursor = 0;
            while (true)
            {
                const SizeType begin = Find(data, length, cursor, openTag);
                if (begin == StringView::NPos) { break; }
                const SizeType end = Find(data, length, begin, closeTag);
                if (end == StringView::NPos) { break; }
                FeedItem item;
                item.Title = TagText(source, lower, begin, end, "title");
                item.Link = result.IsAtom ? AttributeValue(source, lower, begin, end, "href")
                                          : TagText(source, lower, begin, end, "link");
                item.Identifier = result.IsAtom
                                      ? TagText(source, lower, begin, end, "id")
                                      : TagText(source, lower, begin, end, "guid");
                item.Published = result.IsAtom
                                     ? TagText(source, lower, begin, end, "updated")
                                     : TagText(source, lower, begin, end, "pubdate");
                result.Items.PushBack(std::move(item));
                cursor = end + 7;
            }
            const SizeType channelEnd = Find(data, length, 0, openTag);
            const SizeType channelLimit = channelEnd == StringView::NPos ? length : channelEnd;
            if (channelLimit > 0)
            {
                result.Title = TagTextWithin(source, lower, 0, channelLimit, "title");
                if (!result.IsAtom)
                {
                    result.Link = TagTextWithin(source, lower, 0, channelLimit, "link");
                }
            }
            document = std::move(result);
            return document.Items.Count();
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
        /// <summary>在区间内抽取标签文本。</summary>
        /// <param name="original">原始大小写文本。</param>
        /// <param name="lower">小写文本（用于定位）。</param>
        /// <param name="begin">区间起点。</param>
        /// <param name="end">区间终点。</param>
        /// <param name="tag">小写标签名。</param>
        /// <returns>标签文本；缺失返回空串。</returns>
        static String TagText(const String& original, const String& lower, SizeType begin,
                              SizeType end, const char* tag)
        {
            return TagTextWithin(original, lower, begin, end, tag);
        }
        /// <summary>在给定区间内抽取第一个同名标签的文本。</summary>
        /// <param name="original">原始大小写文本。</param>
        /// <param name="lower">小写文本（用于定位）。</param>
        /// <param name="begin">区间起点。</param>
        /// <param name="end">区间终点。</param>
        /// <param name="tag">小写标签名。</param>
        /// <returns>标签文本；缺失返回空串。</returns>
        static String TagTextWithin(const String& original, const String& lower, SizeType begin,
                                    SizeType end, const char* tag)
        {
            String opening("<");
            opening.Append(tag);
            const SizeType open = lower.IndexOf(opening, begin);
            if (open == StringView::NPos || open >= end) { return String(); }
            const SizeType contentStart = lower.IndexOf('>', open);
            if (contentStart == StringView::NPos || contentStart >= end) { return String(); }
            String closing("</");
            closing.Append(tag);
            const SizeType close = lower.IndexOf(closing, contentStart + 1);
            if (close == StringView::NPos || close > end) { return String(); }
            return String(original.SubView(contentStart + 1, close - contentStart - 1).Trim());
        }
        /// <summary>在区间内抽取属性值。</summary>
        /// <param name="original">原始大小写文本。</param>
        /// <param name="lower">小写文本（用于定位）。</param>
        /// <param name="begin">区间起点。</param>
        /// <param name="end">区间终点。</param>
        /// <param name="name">小写属性名。</param>
        /// <returns>属性值；缺失返回空串。</returns>
        static String AttributeValue(const String& original, const String& lower, SizeType begin,
                                     SizeType end, const char* name)
        {
            const SizeType open = lower.IndexOf(String("<link"), begin);
            if (open == StringView::NPos || open >= end) { return String(); }
            const SizeType tagEnd = lower.IndexOf('>', open);
            if (tagEnd == StringView::NPos || tagEnd > end) { return String(); }
            const StringView inner = lower.SubView(open, tagEnd - open);
            const SizeType key = inner.IndexOf(StringView(name));
            if (key == StringView::NPos) { return String(); }
            const SizeType equals = inner.IndexOf('=', key);
            if (equals == StringView::NPos) { return String(); }
            SizeType start = equals + 1;
            if (start >= inner.Length()) { return String(); }
            const char quote = inner.Data()[start];
            if (quote != '"' && quote != '\'') { return String(); }
            const SizeType close = inner.IndexOf(quote, start + 1);
            if (close == StringView::NPos) { return String(); }
            return String(original.SubView(open + start + 1, close - start - 1));
        }
    };
}
#endif  // ASL_FORMATS_RSSATOMFEED_H
