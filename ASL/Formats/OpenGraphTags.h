// ASL/Formats/OpenGraphTags.h
// Open Graph 元标签
#ifndef ASL_FORMATS_OPENGRAPHTAGS_H
#define ASL_FORMATS_OPENGRAPHTAGS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Open Graph 元数据。</summary>
    struct OpenGraphTags
    {
        /// <summary>og:title。</summary>
        String Title;
        /// <summary>og:description。</summary>
        String Description;
        /// <summary>og:image。</summary>
        String Image;
        /// <summary>og:url。</summary>
        String Url;
        /// <summary>og:site_name。</summary>
        String SiteName;
        /// <summary>og:type。</summary>
        String Type;
        /// <summary>命中的 og 标签个数。</summary>
        SizeType TagCount = 0;
    };

    /// <summary>Open Graph 标签解析器。</summary>
    /// <remarks>
    /// 只扫描 &lt;meta&gt; 标签：属性顺序不固定，因此先取出整个标签文本，
    /// 再分别找 property 与 content 两个属性的值。同名标签以首次出现为准，
    /// 与浏览器的处理一致。
    /// </remarks>
    class OpenGraphTagsParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        OpenGraphTagsParser() = delete;
        /// <summary>解析 HTML 文本中的 og 标签。</summary>
        /// <param name="text">HTML 文本。</param>
        /// <param name="tags">输出元数据。</param>
        /// <returns>命中的 og 标签个数。</returns>
        static SizeType Parse(StringView text, OpenGraphTags& tags)
        {
            OpenGraphTags result;
            const String source(text);
            String lower(text);
            lower.ToLowerInPlace();
            const char* data = lower.CStr();
            const SizeType length = lower.Length();
            SizeType cursor = 0;
            while (cursor < length)
            {
                const SizeType open = Find(data, length, cursor, "<meta");
                if (open == StringView::NPos) { break; }
                const SizeType close = lower.IndexOf('>', open);
                if (close == StringView::NPos) { break; }
                const StringView tag = lower.SubView(open, close - open);
                const StringView rawTag = source.SubView(open, close - open);
                const StringView property = Attribute(tag, "property");
                if (property.StartsWith(StringView("og:")))
                {
                    const StringView content = Attribute(rawTag, "content");
                    ++result.TagCount;
                    const StringView name = property.SubString(3);
                    if (name == StringView("title")) { result.Title = String(content); }
                    else if (name == StringView("description"))
                    {
                        result.Description = String(content);
                    }
                    else if (name == StringView("image")) { result.Image = String(content); }
                    else if (name == StringView("url")) { result.Url = String(content); }
                    else if (name == StringView("site_name"))
                    {
                        result.SiteName = String(content);
                    }
                    else if (name == StringView("type")) { result.Type = String(content); }
                }
                cursor = close + 1;
            }
            tags = std::move(result);
            return tags.TagCount;
        }
    private:
        /// <summary>查找子串。</summary>
        /// <param name="data">文本。</param>
        /// <param name="length">长度。</param>
        /// <param name="start">起点。</param>
        /// <param name="pattern">模式。</param>
        /// <returns>位置；未找到返回 NPos。</returns>
        static SizeType Find(const char* data, SizeType length, SizeType start,
                             const char* pattern) noexcept
        {
            const SizeType patternLength = StringView(pattern).Length();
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
        /// <summary>取标签属性值。</summary>
        /// <param name="tag">小写标签文本。</param>
        /// <param name="name">小写属性名。</param>
        /// <returns>属性值；缺失返回空视图。</returns>
        static StringView Attribute(StringView tag, const char* name) noexcept
        {
            const StringView key(name);
            const SizeType position = tag.IndexOf(key);
            if (position == StringView::NPos) { return StringView(); }
            const SizeType equals = tag.IndexOf('=', position);
            if (equals == StringView::NPos) { return StringView(); }
            SizeType start = equals + 1;
            while (start < tag.Length() && tag.Data()[start] == ' ') { ++start; }
            if (start >= tag.Length()) { return StringView(); }
            const char quote = tag.Data()[start];
            if (quote != '"' && quote != '\'') { return StringView(); }
            const SizeType close = tag.IndexOf(quote, start + 1);
            if (close == StringView::NPos) { return StringView(); }
            return tag.SubString(start + 1, close - start - 1);
        }
    };
}
#endif  // ASL_FORMATS_OPENGRAPHTAGS_H
