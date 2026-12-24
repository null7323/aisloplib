// ASL/Formats/MarkdownHeadingTree.h
// Markdown 标题层级
#ifndef ASL_FORMATS_MARKDOWNHEADINGTREE_H
#define ASL_FORMATS_MARKDOWNHEADINGTREE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>标题节点。</summary>
    struct MarkdownHeading
    {
        /// <summary>级别（1-6）。</summary>
        SizeType Level = 1;
        /// <summary>标题文本。</summary>
        String Text;
        /// <summary>父标题下标（无父为 InvalidIndex）。</summary>
        SizeType Parent = InvalidIndex;
    };

    /// <summary>Markdown 标题解析器。</summary>
    class MarkdownHeadingTree final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MarkdownHeadingTree() = delete;
        /// <summary>提取标题并记录父子关系。</summary>
        /// <param name="text">Markdown 文本。</param>
        /// <param name="headings">输出标题（先清空）。</param>
        /// <returns>标题个数。</returns>
        static SizeType Parse(StringView text, Collections::List<MarkdownHeading>& headings)
        {
            headings.Clear();
            headings.Reserve(text.Length());
            SizeType index = 0;
            bool inFence = false;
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
                if (line.StartsWith(StringView("```")))
                {
                    inFence = !inFence;
                    continue;
                }
                if (inFence) { continue; }
                SizeType level = 0;
                while (level < line.Length() && level < 7 && line.Data()[level] == '#') { ++level; }
                if (level == 0 || level > 6) { continue; }
                if (level >= line.Length() || line.Data()[level] != ' ') { continue; }
                MarkdownHeading heading;
                heading.Level = level;
                heading.Text = line.SubString(level + 1).Trim().ToString();
                for (SizeType parent = headings.Count(); parent > 0; --parent)
                {
                    if (headings[parent - 1].Level < level)
                    {
                        heading.Parent = parent - 1;
                        break;
                    }
                }
                headings.PushBack(std::move(heading));
            }
            return headings.Count();
        }
        /// <summary>最大标题级别。</summary>
        /// <param name="headings">标题列表。</param>
        /// <returns>最大级别；空列表返回 0。</returns>
        [[nodiscard]] static SizeType MaxLevel(const Collections::List<MarkdownHeading>& headings) noexcept
        {
            SizeType level = 0;
            for (SizeType index = 0; index < headings.Count(); ++index)
            {
                if (headings[index].Level > level) { level = headings[index].Level; }
            }
            return level;
        }
    };
}
#endif  // ASL_FORMATS_MARKDOWNHEADINGTREE_H
