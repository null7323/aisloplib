// ASL/Formats/YamlFrontMatter.h
// Markdown YAML front matter 切分
#ifndef ASL_FORMATS_YAMLFRONTMATTER_H
#define ASL_FORMATS_YAMLFRONTMATTER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>front matter 与正文的偏移。</summary>
    struct FrontMatterSplit
    {
        /// <summary>是否找到 front matter。</summary>
        bool Found = false;
        /// <summary>front matter 内容起始（'---' 行之后）。</summary>
        SizeType MatterOffset = 0;
        /// <summary>front matter 内容长度（不含两侧 ---）。</summary>
        SizeType MatterLength = 0;
        /// <summary>正文起始偏移。</summary>
        SizeType BodyOffset = 0;
    };

    /// <summary>front matter 解析器。</summary>
    class YamlFrontMatter final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        YamlFrontMatter() = delete;
        /// <summary>切分 front matter。</summary>
        /// <param name="text">文档文本。</param>
        /// <returns>切分结果；无 front matter 时 BodyOffset 为 0。</returns>
        [[nodiscard]] static FrontMatterSplit Split(StringView text)
        {
            FrontMatterSplit split;
            SizeType index = 0;
            if (text.Length() >= 3 && static_cast<Byte>(text.Data()[0]) == 0xEF
                && static_cast<Byte>(text.Data()[1]) == 0xBB
                && static_cast<Byte>(text.Data()[2]) == 0xBF)
            {
                index = 3;
            }
            if (!IsFence(text, index)) { return split; }
            const SizeType matterBegin = EndOfLine(text, index);
            SizeType cursor = matterBegin;
            const SizeType textLength = text.Length();
            while (cursor < textLength)
            {
                if (IsFence(text, cursor))
                {
                    split.Found = true;
                    split.MatterOffset = matterBegin;
                    split.MatterLength = cursor - matterBegin;
                    split.BodyOffset = EndOfLine(text, cursor);
                    return split;
                }
                cursor = EndOfLine(text, cursor);
            }
            return split;
        }
        /// <summary>取 front matter 内容视图。</summary>
        /// <param name="text">文档文本。</param>
        /// <returns>内容视图；无 front matter 返回空视图。</returns>
        [[nodiscard]] static StringView Matter(StringView text)
        {
            const FrontMatterSplit split = Split(text);
            if (!split.Found) { return StringView(); }
            return text.SubString(split.MatterOffset, split.MatterLength);
        }
        /// <summary>取正文视图。</summary>
        /// <param name="text">文档文本。</param>
        /// <returns>正文视图。</returns>
        [[nodiscard]] static StringView Body(StringView text)
        {
            const FrontMatterSplit split = Split(text);
            if (!split.Found) { return text; }
            return text.SubString(split.BodyOffset);
        }
    private:
        /// <summary>判断 offset 处是否为 '---' 行。</summary>
        /// <param name="text">文本。</param>
        /// <param name="offset">偏移。</param>
        /// <returns>是围栏返回 true。</returns>
        [[nodiscard]] static bool IsFence(StringView text, SizeType offset) noexcept
        {
            if (offset + 3 > text.Length()) { return false; }
            if (!(text.Data()[offset] == '-' && text.Data()[offset + 1] == '-'
                  && text.Data()[offset + 2] == '-'))
            {
                return false;
            }
            SizeType cursor = offset + 3;
            while (cursor < text.Length() && (text.Data()[cursor] == ' ' || text.Data()[cursor] == '\t'))
            {
                ++cursor;
            }
            return cursor >= text.Length() || text.Data()[cursor] == '\n' || text.Data()[cursor] == '\r';
        }
        /// <summary>返回该行结束之后的位置。</summary>
        /// <param name="text">文本。</param>
        /// <param name="offset">行起始。</param>
        /// <returns>下一行起点。</returns>
        [[nodiscard]] static SizeType EndOfLine(StringView text, SizeType offset) noexcept
        {
            SizeType cursor = offset;
            while (cursor < text.Length() && text.Data()[cursor] != '\n' && text.Data()[cursor] != '\r')
            {
                ++cursor;
            }
            while (cursor < text.Length() && (text.Data()[cursor] == '\n' || text.Data()[cursor] == '\r'))
            {
                ++cursor;
            }
            return cursor;
        }
    };
}
#endif  // ASL_FORMATS_YAMLFRONTMATTER_H
