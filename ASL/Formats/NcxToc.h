// ASL/Formats/NcxToc.h
// EPUB NCX 目录统计
#ifndef ASL_FORMATS_NCXTOC_H
#define ASL_FORMATS_NCXTOC_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>NCX 目录字段。</summary>
    struct NcxTocInfo
    {
        /// <summary>navPoint 元素个数。</summary>
        SizeType NavPointCount = 0;
        /// <summary>首个 text 元素的文本。</summary>
        String FirstText;
    };

    /// <summary>NCX 目录解析器。</summary>
    class NcxToc final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NcxToc() = delete;
        /// <summary>统计目录条目。</summary>
        /// <param name="text">NCX XML 文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>navPoint 元素个数。</returns>
        static SizeType Parse(StringView text, NcxTocInfo& info)
        {
            NcxTocInfo result;
            result.NavPointCount = CountOccurrences(text, StringView("<navPoint"));
            result.FirstText = String(ElementText(text, StringView("<text>"), StringView("</text>")));
            info = std::move(result);
            return info.NavPointCount;
        }
        /// <summary>取首个元素标签之间的文本。</summary>
        /// <param name="text">XML 文本。</param>
        /// <param name="openTag">起始标签。</param>
        /// <param name="closeTag">结束标签。</param>
        /// <returns>元素文本；未找到返回空视图。</returns>
        static StringView ElementText(StringView text, StringView openTag, StringView closeTag)
        {
            const SizeType open = text.IndexOf(openTag);
            if (open == StringView::NPos) { return StringView(); }
            const SizeType start = open + openTag.Length();
            const SizeType close = text.IndexOf(closeTag, start);
            if (close == StringView::NPos) { return StringView(); }
            return text.SubView(start, close - start).Trim();
        }
        /// <summary>统计子串出现次数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="pattern">子串。</param>
        /// <returns>出现次数。</returns>
        static SizeType CountOccurrences(StringView text, StringView pattern) noexcept
        {
            if (pattern.IsEmpty()) { return 0; }
            SizeType count = 0;
            SizeType start = 0;
            const SizeType textLength = text.Length();
            while (start < textLength)
            {
                const SizeType at = text.IndexOf(pattern, start);
                if (at == StringView::NPos) { break; }
                ++count;
                start = at + pattern.Length();
            }
            return count;
        }
    };
}
#endif  // ASL_FORMATS_NCXTOC_H
