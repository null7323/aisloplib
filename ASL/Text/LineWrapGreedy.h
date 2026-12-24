// ASL/Text/LineWrapGreedy.h
// 贪心按词换行排版工具
#ifndef ASL_TEXT_LINEWRAPGREEDY_H
#define ASL_TEXT_LINEWRAPGREEDY_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>贪心按词换行排版工具内核。</summary>
    class LineWrapGreedy final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LineWrapGreedy() = delete;
        /// <summary>判断空白字符。</summary>
        /// <param name="ch">输入字符。</param>
        /// <returns>为空白返回 true。</returns>
        [[nodiscard]] static bool IsSpace(char ch) noexcept
        {
            return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
        }
        /// <summary>按最大宽度贪心换行，超长单词整词独占一行。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="maxWidth">最大行宽（至少 1）。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数，maxWidth 为 0 返回 0。</returns>
        static SizeType Wrap(StringView text, SizeType maxWidth, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            if (maxWidth == 0) { return 0; }
            SizeType lineWidth = 0, i = 0;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                while (i < text.Length() && IsSpace(text[i])) { ++i; }
                if (i >= text.Length()) { break; }
                const SizeType wordStart = i;
                while (i < text.Length() && !IsSpace(text[i])) { ++i; }
                const SizeType wordLen = i - wordStart;
                if (lineWidth > 0)
                {
                    if (lineWidth + 1 + wordLen <= maxWidth)
                    {
                        output.PushBack(' '); ++lineWidth;
                    }
                    else
                    {
                        output.PushBack('\n'); lineWidth = 0;
                    }
                }
                if (wordLen > maxWidth)
                {
                    for (SizeType k = 0; k < wordLen; ++k)
                    {
                        output.PushBack(text[wordStart + k]);
                        ++lineWidth;
                        if (lineWidth == maxWidth && k + 1 < wordLen)
                        {
                            output.PushBack('\n'); lineWidth = 0;
                        }
                    }
                }
                else
                {
                    for (SizeType k = 0; k < wordLen; ++k) { output.PushBack(text[wordStart + k]); }
                    lineWidth += wordLen;
                }
            }
            return output.Length();
        }
        /// <summary>统计输出文本行数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>行数。</returns>
        [[nodiscard]] static SizeType CountLines(StringView text) noexcept
        {
            if (text.IsEmpty()) { return 0; }
            SizeType count = 1;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\n' && i + 1 < text.Length()) { ++count; }
            }
            return count;
        }
    };
}
#endif  // ASL_TEXT_LINEWRAPGREEDY_H
