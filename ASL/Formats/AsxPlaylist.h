// ASL/Formats/AsxPlaylist.h
// ASX 播放列表
#ifndef ASL_FORMATS_ASXPLAYLIST_H
#define ASL_FORMATS_ASXPLAYLIST_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ASX 条目。</summary>
    struct AsxEntry
    {
        /// <summary>标题。</summary>
        String Title;
        /// <summary>媒体地址（ref href）。</summary>
        String Reference;
    };

    /// <summary>ASX 播放列表摘要。</summary>
    struct AsxPlaylist
    {
        /// <summary>标题（顶层 title）。</summary>
        String Title;
        /// <summary>条目列表。</summary>
        Collections::List<AsxEntry> Entries;
    };

    /// <summary>ASX 播放列表解析器。</summary>
    /// <remarks>
    /// ASX 是宽松的 XML：这里不建 DOM，而是在 <c>&lt;entry&gt;</c> 与
    /// <c>&lt;ref&gt;</c> 之间做顺序扫描。遇到 entry 开始新条目，
    /// title 填标题，ref 的 href 属性填地址，遇到 entry 结束就收尾。
    /// </remarks>
    class AsxPlaylistParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AsxPlaylistParser() = delete;
        /// <summary>解析 ASX 文本。</summary>
        /// <param name="text">文本。</param>
        /// <param name="playlist">输出摘要。</param>
        /// <returns>条目条数。</returns>
        static SizeType Parse(StringView text, AsxPlaylist& playlist)
        {
            AsxPlaylist result;
            const String source(text);
            const String lower = ToLowerCopy(text);
            const char* data = lower.CStr();
            const SizeType length = lower.Length();
            SizeType cursor = 0;
            while (cursor < length)
            {
                const SizeType entry = Find(data, length, cursor, "<entry");
                if (entry == StringView::NPos) { break; }
                const SizeType entryEnd = Find(data, length, entry, "</entry");
                if (entryEnd == StringView::NPos) { break; }
                AsxEntry item;
                const SizeType titleOpen = Find(data, length, entry, "<title");
                if (titleOpen != StringView::NPos && titleOpen < entryEnd)
                {
                    item.Title = ExtractText(source, lower, titleOpen, entryEnd);
                }
                const SizeType refOpen = Find(data, length, entry, "<ref");
                if (refOpen != StringView::NPos && refOpen < entryEnd)
                {
                    item.Reference = ExtractAttribute(source, lower, refOpen, entryEnd, "href");
                }
                result.Entries.PushBack(std::move(item));
                cursor = entryEnd + 8;
            }
            const SizeType titleOpen = Find(data, length, 0, "<title");
            if (titleOpen != StringView::NPos)
            {
                result.Title = ExtractText(source, lower, titleOpen, length);
            }
            playlist = std::move(result);
            return playlist.Entries.Count();
        }
    private:
        /// <summary>转小写副本（仅 ASCII）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>小写文本。</returns>
        static String ToLowerCopy(StringView text)
        {
            String result(text);
            result.ToLowerInPlace();
            return result;
        }
        /// <summary>查找子串位置。</summary>
        /// <param name="data">文本。</param>
        /// <param name="length">长度。</param>
        /// <param name="start">起点。</param>
        /// <param name="pattern">模式。</param>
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
        /// <summary>抽取 &lt;tag&gt;文本&lt;/tag&gt; 中的文本。</summary>
        /// <param name="original">原始大小写文本。</param>
        /// <param name="lower">小写文本（用于定位）。</param>
        /// <param name="open">开标签位置。</param>
        /// <param name="limit">搜索上限。</param>
        /// <returns>标签内文本（已去空白）。</returns>
        static String ExtractText(const String& original, const String& lower, SizeType open,
                                  SizeType limit)
        {
            const SizeType start = lower.IndexOf('>', open);
            if (start == StringView::NPos || start >= limit) { return String(); }
            const SizeType close = lower.IndexOf(StringView("</"), start + 1);
            if (close == StringView::NPos || close > limit) { return String(); }
            return String(original.SubView(start + 1, close - start - 1).Trim());
        }
        /// <summary>抽取标签属性值。</summary>
        /// <param name="original">原始大小写文本。</param>
        /// <param name="lower">小写文本（用于定位）。</param>
        /// <param name="open">标签位置。</param>
        /// <param name="limit">搜索上限。</param>
        /// <param name="name">属性名。</param>
        /// <returns>属性值；缺失返回空串。</returns>
        static String ExtractAttribute(const String& original, const String& lower, SizeType open,
                                       SizeType limit, const char* name)
        {
            const SizeType end = lower.IndexOf('>', open);
            if (end == StringView::NPos || end > limit) { return String(); }
            const StringView inner = lower.SubView(open, end - open);
            const StringView key(name);
            const SizeType keyPos = inner.IndexOf(key);
            if (keyPos == StringView::NPos) { return String(); }
            const SizeType equals = inner.IndexOf('=', keyPos);
            if (equals == StringView::NPos) { return String(); }
            SizeType start = equals + 1;
            char quote = '"';
            if (start < inner.Length() && (inner.Data()[start] == '"' || inner.Data()[start] == '\''))
            {
                quote = inner.Data()[start];
                ++start;
            }
            const SizeType close = inner.IndexOf(quote, start);
            if (close == StringView::NPos) { return String(); }
            return String(original.SubView(open + start, close - start));
        }
    };
}
#endif  // ASL_FORMATS_ASXPLAYLIST_H
