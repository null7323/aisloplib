// ASL/Formats/MarkdownFootnote.h
// Markdown 脚注
#ifndef ASL_FORMATS_MARKDOWN_FOOTNOTE_H
#define ASL_FORMATS_MARKDOWN_FOOTNOTE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>脚注定义。</summary>
    struct MarkdownFootnote
    {
        /// <summary>标签名（不含 [^ 与 ]）。</summary>
        String Label;
        /// <summary>脚注正文。</summary>
        String Text;
    };

    /// <summary>Markdown 脚注解析器。</summary>
    class MarkdownFootnoteParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MarkdownFootnoteParser() = delete;
        /// <summary>收集脚注定义。</summary>
        /// <param name="text">Markdown 文本。</param>
        /// <param name="footnotes">输出脚注（先清空）。</param>
        /// <returns>脚注个数。</returns>
        static SizeType Parse(StringView text, Collections::List<MarkdownFootnote>& footnotes)
        {
            footnotes.Clear();
            footnotes.Reserve(text.Length());
            SizeType index = 0;
            MarkdownFootnote current;
            bool hasCurrent = false;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const SizeType begin = index;
                while (index < text.Length() && text.Data()[index] != '\n' && text.Data()[index] != '\r')
                {
                    ++index;
                }
                const StringView line = text.SubString(begin, index - begin);
                while (index < text.Length()
                       && (text.Data()[index] == '\n' || text.Data()[index] == '\r'))
                {
                    ++index;
                }
                const StringView trimmed = line.Trim();
                if (trimmed.StartsWith(StringView("[^")))
                {
                    const SizeType close = trimmed.IndexOf(StringView("]"));
                    if (close == InvalidIndex) { continue; }
                    const SizeType colon = trimmed.IndexOf(StringView(":"));
                    if (colon == InvalidIndex || colon < close) { continue; }
                    if (hasCurrent)
                    {
                        footnotes.PushBack(std::move(current));
                        current = MarkdownFootnote();
                    }
                    current.Label = trimmed.SubString(2, close - 2).ToString();
                    current.Text = trimmed.SubString(colon + 1).Trim().ToString();
                    hasCurrent = true;
                    continue;
                }
                if (!hasCurrent || trimmed.Length() == 0) { continue; }
                const bool indented = line.Length() > 0
                    && (line.Data()[0] == ' ' || line.Data()[0] == '\t');
                if (indented)
                {
                    if (!current.Text.IsEmpty()) { current.Text.PushBack(' '); }
                    current.Text.Append(trimmed);
                }
                else
                {
                    footnotes.PushBack(std::move(current));
                    current = MarkdownFootnote();
                    hasCurrent = false;
                }
            }
            if (hasCurrent) { footnotes.PushBack(std::move(current)); }
            return footnotes.Count();
        }
        /// <summary>按标签查找脚注。</summary>
        /// <param name="footnotes">脚注列表。</param>
        /// <param name="label">标签。</param>
        /// <returns>命中返回指针，否则 nullptr。</returns>
        [[nodiscard]] static const MarkdownFootnote* Find(
            const Collections::List<MarkdownFootnote>& footnotes, StringView label)
        {
            for (SizeType index = 0; index < footnotes.Count(); ++index)
            {
                if (footnotes[index].Label == String(label)) { return &footnotes[index]; }
            }
            return nullptr;
        }
    };
}
#endif  // ASL_FORMATS_MARKDOWN_FOOTNOTE_H
