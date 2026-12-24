// ASL/Formats/MarkdownCodeFence.h
// Markdown 围栏代码块
#ifndef ASL_FORMATS_MARKDOWNCODEFENCE_H
#define ASL_FORMATS_MARKDOWNCODEFENCE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>代码块。</summary>
    struct MarkdownCodeBlock
    {
        /// <summary>语言标记（可为空）。</summary>
        String Language;
        /// <summary>代码内容。</summary>
        String Content;
        /// <summary>起始行号（1 基）。</summary>
        SizeType StartLine = 0;
    };

    /// <summary>围栏代码块解析器。</summary>
    class MarkdownCodeFence final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MarkdownCodeFence() = delete;
        /// <summary>提取所有围栏代码块。</summary>
        /// <param name="text">Markdown 文本。</param>
        /// <param name="blocks">输出代码块（先清空）。</param>
        /// <returns>代码块个数。</returns>
        static SizeType Parse(StringView text, Collections::List<MarkdownCodeBlock>& blocks)
        {
            blocks.Clear();
            blocks.Reserve(text.Length());
            SizeType index = 0;
            SizeType lineNumber = 0;
            MarkdownCodeBlock current;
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
                ++lineNumber;
                if (line.StartsWith(StringView("```")) || line.StartsWith(StringView("~~~")))
                {
                    if (!open)
                    {
                        current = MarkdownCodeBlock();
                        current.Language = line.SubString(3).Trim().ToString();
                        current.StartLine = lineNumber;
                        open = true;
                    }
                    else
                    {
                        blocks.PushBack(std::move(current));
                        current = MarkdownCodeBlock();
                        open = false;
                    }
                    continue;
                }
                if (!open) { continue; }
                if (!current.Content.IsEmpty()) { current.Content.PushBack('\n'); }
                current.Content.Append(line);
            }
            return blocks.Count();
        }
        /// <summary>统计代码行总数。</summary>
        /// <param name="blocks">代码块。</param>
        /// <returns>行数。</returns>
        [[nodiscard]] static SizeType TotalLines(const Collections::List<MarkdownCodeBlock>& blocks)
        {
            SizeType total = 0;
            for (SizeType index = 0; index < blocks.Count(); ++index)
            {
                if (blocks[index].Content.IsEmpty()) { continue; }
                ++total;
                for (SizeType i = 0; i < blocks[index].Content.Length(); ++i)
                {
                    if (blocks[index].Content[i] == '\n') { ++total; }
                }
            }
            return total;
        }
    };
}
#endif  // ASL_FORMATS_MARKDOWNCODEFENCE_H
