// ASL/Formats/MarkdownBlockQuote.h
// Markdown 引用块
#ifndef ASL_FORMATS_MARKDOWNBLOCKQUOTE_H
#define ASL_FORMATS_MARKDOWNBLOCKQUOTE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>引用块。</summary>
    struct MarkdownBlockQuote
    {
        /// <summary>引用层级（'>' 个数）。</summary>
        SizeType Depth = 1;
        /// <summary>引用文本（多行以 \n 连接）。</summary>
        String Text;
    };

    /// <summary>Markdown 引用块解析器。</summary>
    class MarkdownBlockQuoteParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MarkdownBlockQuoteParser() = delete;
        /// <summary>提取引用块。</summary>
        /// <param name="text">Markdown 文本。</param>
        /// <param name="quotes">输出引用块（先清空）。</param>
        /// <returns>引用块个数。</returns>
        static SizeType Parse(StringView text, Collections::List<MarkdownBlockQuote>& quotes)
        {
            quotes.Clear();
            quotes.Reserve(text.Length());
            SizeType index = 0;
            MarkdownBlockQuote current;
            bool open = false;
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
                SizeType depth = 0;
                SizeType cursor = 0;
                while (cursor < line.Length() && line.Data()[cursor] == ' ') { ++cursor; }
                while (cursor < line.Length() && line.Data()[cursor] == '>')
                {
                    ++depth;
                    ++cursor;
                    if (cursor < line.Length() && line.Data()[cursor] == ' ') { ++cursor; }
                }
                if (depth == 0)
                {
                    if (open)
                    {
                        quotes.PushBack(std::move(current));
                        current = MarkdownBlockQuote();
                        open = false;
                    }
                    continue;
                }
                if (!open)
                {
                    current = MarkdownBlockQuote();
                    current.Depth = depth;
                    open = true;
                }
                if (!current.Text.IsEmpty()) { current.Text.PushBack('\n'); }
                current.Text.Append(line.SubString(cursor));
            }
            if (open) { quotes.PushBack(std::move(current)); }
            return quotes.Count();
        }
    };
}
#endif  // ASL_FORMATS_MARKDOWNBLOCKQUOTE_H
