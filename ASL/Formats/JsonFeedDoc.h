// ASL/Formats/JsonFeedDoc.h
// JSON Feed 文档版本与条目计数
#ifndef ASL_FORMATS_JSONFEEDDOC_H
#define ASL_FORMATS_JSONFEEDDOC_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>JSON Feed 文档字段。</summary>
    struct JsonFeedDocInfo
    {
        /// <summary>version 字段值。</summary>
        String Version;
        /// <summary>title 字段值。</summary>
        String Title;
        /// <summary>条目数，按 items 里的 id 键计数。</summary>
        SizeType ItemCount = 0;
    };

    /// <summary>JSON Feed 文档解析器。</summary>
    /// <remarks>
    /// version 必须含 jsonfeed.org 才算合法 JSON Feed；标题取第一个 title
    /// 字符串值，条目数按 id 键出现次数统计。
    /// </remarks>
    class JsonFeedDoc final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JsonFeedDoc() = delete;
        /// <summary>扫描 Feed 文本。</summary>
        /// <param name="text">JSON 文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>version 指向 jsonfeed.org 时返回 true。</returns>
        static bool Parse(StringView text, JsonFeedDocInfo& info)
        {
            const StringView version = ReadStringValue(text, StringView("\"version\""));
            if (!version.Contains(StringView("jsonfeed.org"))) { return false; }
            JsonFeedDocInfo result;
            result.Version = String(version);
            result.Title = String(ReadStringValue(text, StringView("\"title\"")));
            result.ItemCount = CountOccurrences(text, StringView("\"id\""));
            info = std::move(result);
            return true;
        }
        /// <summary>统计子串出现次数。</summary>
        /// <param name="text">JSON 文本。</param>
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
    private:
        /// <summary>取键后面第一个字符串值。</summary>
        /// <param name="text">JSON 文本。</param>
        /// <param name="key">含引号的键文本。</param>
        /// <returns>字符串值；未找到返回空视图。</returns>
        static StringView ReadStringValue(StringView text, StringView key)
        {
            const SizeType at = text.IndexOf(key);
            if (at == StringView::NPos) { return StringView(); }
            SizeType index = at + key.Length();
            while (index < text.Length() && text[index] != '"') { ++index; }
            if (index >= text.Length()) { return StringView(); }
            const SizeType start = index + 1;
            index = start;
            while (index < text.Length() && text[index] != '"') { ++index; }
            return text.SubView(start, index - start);
        }
    };
}
#endif  // ASL_FORMATS_JSONFEEDDOC_H
