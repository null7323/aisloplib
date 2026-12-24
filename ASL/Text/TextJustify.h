// ASL/Text/TextJustify.h
// 文本两端对齐与换行
#ifndef ASL_TEXT_TEXTJUSTIFY_H
#define ASL_TEXT_TEXTJUSTIFY_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>文本两端对齐与换行工具。</summary>
    class TextJustify final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TextJustify() = delete;
        /// <summary>统计文本中的单词数量。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>单词数。</returns>
        [[nodiscard]] static SizeType WordCount(StringView text) noexcept
        {
            SizeType count = 0;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                while (index < text.Length() && IsSpace(text[index])) { ++index; }
                if (index >= text.Length()) { break; }
                ++count;
                while (index < text.Length() && !IsSpace(text[index])) { ++index; }
            }
            return count;
        }
        /// <summary>返回最长单词视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>最长单词；无单词返回空视图。</returns>
        [[nodiscard]] static StringView LongestWord(StringView text) noexcept
        {
            StringView best;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                while (index < text.Length() && IsSpace(text[index])) { ++index; }
                const SizeType start = index;
                while (index < text.Length() && !IsSpace(text[index])) { ++index; }
                const StringView word = text.SubView(start, index - start);
                if (word.Length() > best.Length()) { best = word; }
            }
            return best;
        }
        /// <summary>把单行文本两端对齐到指定显示宽度。</summary>
        /// <param name="line">输入行。</param>
        /// <param name="width">目标宽度。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Justify(StringView line, SizeType width, String& output)
        {
            output.Clear();
            output.Reserve(line.Length());
            StringView words[64];
            SizeType wordCount = 0, letters = 0;
            SizeType index = 0;
            while (index < line.Length() && wordCount < 64)
            {
                while (index < line.Length() && IsSpace(line[index])) { ++index; }
                const SizeType start = index;
                while (index < line.Length() && !IsSpace(line[index])) { ++index; }
                if (index > start)
                {
                    words[wordCount] = line.SubView(start, index - start);
                    letters += words[wordCount].Length();
                    ++wordCount;
                }
            }
            if (wordCount == 0) { return 0; }
            if (wordCount == 1 || letters + wordCount - 1 >= width)
            {
                for (SizeType i = 0; i < wordCount; ++i)
                {
                    if (i > 0) { output.PushBack(' '); }
                    for (SizeType k = 0; k < words[i].Length(); ++k) { output.PushBack(words[i][k]); }
                }
                return output.Length();
            }
            const SizeType gaps = wordCount - 1;
            const SizeType spaces = width - letters;
            const SizeType base = spaces / gaps;
            const SizeType extra = spaces % gaps;
            for (SizeType i = 0; i < wordCount; ++i)
            {
                if (i > 0)
                {
                    const SizeType count = base + (i - 1 < extra ? 1 : 0);
                    for (SizeType k = 0; k < count; ++k) { output.PushBack(' '); }
                }
                for (SizeType k = 0; k < words[i].Length(); ++k) { output.PushBack(words[i][k]); }
            }
            return output.Length();
        }
        /// <summary>按最大宽度贪心换行。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="width">每行最大宽度。</param>
        /// <param name="lines">输出行列表（先清空）。</param>
        /// <returns>行数。</returns>
        static SizeType WrapWords(StringView text, SizeType width, Collections::List<String>& lines)
        {
            lines.Clear();
            lines.Reserve(text.Length());
            if (width == 0) { width = 1; }
            String current;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                while (index < text.Length() && IsSpace(text[index])) { ++index; }
                const SizeType start = index;
                while (index < text.Length() && !IsSpace(text[index])) { ++index; }
                if (index == start) { break; }
                const StringView word = text.SubView(start, index - start);
                if (current.IsEmpty() || current.Length() + 1 + word.Length() <= width)
                {
                    if (!current.IsEmpty()) { current.PushBack(' '); }
                    for (SizeType k = 0; k < word.Length(); ++k) { current.PushBack(word[k]); }
                }
                else
                {
                    lines.PushBack(current);
                    current.Clear();
                    for (SizeType k = 0; k < word.Length(); ++k) { current.PushBack(word[k]); }
                }
            }
            if (!current.IsEmpty()) { lines.PushBack(current); }
            return lines.Count();
        }
    private:
        /// <summary>是否为 ASCII 空白。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>空白返回 true。</returns>
        [[nodiscard]] static bool IsSpace(char ch) noexcept
        {
            return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r';
        }
    };
}
#endif  // ASL_TEXT_TEXTJUSTIFY_H
