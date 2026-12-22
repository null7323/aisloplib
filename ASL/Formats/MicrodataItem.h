// ASL/Formats/MicrodataItem.h
// HTML 微数据条目
#ifndef ASL_FORMATS_MICRODATAITEM_H
#define ASL_FORMATS_MICRODATAITEM_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>微数据条目摘要。</summary>
    struct MicrodataItem
    {
        /// <summary>itemtype 属性值。</summary>
        String ItemType;
        /// <summary>带 name 属性时的名称。</summary>
        String ItemName;
        /// <summary>范围内出现的 itemprop 值（按出现顺序）。</summary>
        Collections::List<String> Properties;
    };

    /// <summary>微数据（microdata）抽取器。</summary>
    /// <remarks>
    /// 微数据靠属性而不是标签表达结构，因此只需逐个扫描标签：
    /// 遇到 itemscope 说明进入一个条目，遇到 itemtype 记下类型，
    /// 其余标签上的 itemprop 收集成属性名列表。属性名可能带 "a.b" 这样的路径，
    /// 这里按原样保留，交由调用方解释。
    /// </remarks>
    class MicrodataItemParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MicrodataItemParser() = delete;
        /// <summary>抽取第一个微数据条目。</summary>
        /// <param name="html">HTML 文本。</param>
        /// <param name="item">输出条目。</param>
        /// <returns>itemprop 个数。</returns>
        static SizeType Parse(StringView html, MicrodataItem& item)
        {
            MicrodataItem result;
            const String source(html);
            String lower(html);
            lower.ToLowerInPlace();
            const char* data = lower.CStr();
            const SizeType length = lower.Length();
            SizeType cursor = 0;
            while (cursor < length)
            {
                const SizeType open = Find(data, length, cursor, "<");
                if (open == StringView::NPos) { break; }
                const SizeType close = lower.IndexOf('>', open);
                if (close == StringView::NPos) { break; }
                const StringView lowerTag = lower.SubView(open, close - open);
                const StringView rawTag = source.SubView(open, close - open);
                if (result.ItemType.IsEmpty() && lowerTag.Contains(StringView("itemtype")))
                {
                    result.ItemType = Attribute(lowerTag, rawTag, "itemtype");
                }
                if (result.ItemName.IsEmpty() && lowerTag.Contains(StringView("itemscope")) &&
                    lowerTag.Contains(StringView("name")))
                {
                    result.ItemName = Attribute(lowerTag, rawTag, "name");
                }
                if (lowerTag.Contains(StringView("itemprop")))
                {
                    const String value = Attribute(lowerTag, rawTag, "itemprop");
                    if (!value.IsEmpty()) { result.Properties.PushBack(value); }
                }
                cursor = close + 1;
            }
            const SizeType count = result.Properties.Count();
            item = std::move(result);
            return count;
        }
    private:
        /// <summary>按小写标签定位、从原始标签取值。</summary>
        /// <param name="lowerTag">小写标签文本。</param>
        /// <param name="rawTag">原始标签文本。</param>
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
            if (start >= lowerTag.Length()) { return String(); }
            const char quote = lowerTag.Data()[start];
            SizeType valueStart = start;
            if (quote == '"' || quote == '\'')
            {
                valueStart = start + 1;
                const SizeType close = lowerTag.IndexOf(quote, valueStart);
                if (close == StringView::NPos) { return String(); }
                return String(rawTag.SubString(valueStart, close - valueStart));
            }
            SizeType end = valueStart;
            while (end < lowerTag.Length() && lowerTag.Data()[end] != ' ' &&
                   lowerTag.Data()[end] != '/')
            {
                ++end;
            }
            return String(rawTag.SubString(valueStart, end - valueStart));
        }
        /// <summary>查找子串。</summary>
        /// <param name="data">小写文本。</param>
        /// <param name="length">长度。</param>
        /// <param name="start">起点。</param>
        /// <param name="pattern">小写模式。</param>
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
    };
}
#endif  // ASL_FORMATS_MICRODATAITEM_H
