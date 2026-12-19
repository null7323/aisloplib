// ============================================================================
//  ASL/Text/WordWrapFast.h
//  贪心单词换行快速路径：单遍扫描 + 精确预留 + 长词可选硬切
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  终端表格、日志摘要与纯文本邮件经常按固定列宽折行。逐字符拼接再构造
//  临时的 break 位置列表会产生额外分配。本文件单遍扫描输入并在行内记录
//  最近的空白位置，宽度到达时直接把该位置写成换行（必要时回退覆盖行尾
//  空格），输出一次预留容量；硬换行字符保留为强制断行。
// ============================================================================
#ifndef ASL_TEXT_WORDWRAPFAST_H
#define ASL_TEXT_WORDWRAPFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>按目标列宽的贪心单词换行工具。</summary>
    class WordWrapFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WordWrapFast() = delete;

        /// <summary>把文本按列宽折行并追加到输出。</summary>
        /// <param name="text">输入文本；换行符按硬断行处理。</param>
        /// <param name="width">每行最大列数；0 表示只保留硬断行。</param>
        /// <param name="output">追加目标。</param>
        /// <param name="breakLongWords">为 true 时超长单词在列宽处直接切断。</param>
        static void WrapInto(StringView text, SizeType width, String& output,
                             bool breakLongWords = false)
        {
            if (width == 0)
            {
                for (SizeType i = 0; i < text.Length(); ++i)
                {
                    const char ch = text[i];
                    if (ch == '\r')
                    {
                        output.PushBack('\n');
                        if (i + 1 < text.Length() && text[i + 1] == '\n') { ++i; }
                    }
                    else
                    {
                        output.PushBack(ch);
                    }
                }
                return;
            }
            output.Reserve(output.Length() + text.Length() + text.Length() / width + 1);
            SizeType column = 0;
            SizeType lastSpace = InvalidIndex;
            SizeType lineStart = output.Length();
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char ch = text[i];
                if (ch == '\r' || ch == '\n')
                {
                    if (ch == '\r' && i + 1 < text.Length() && text[i + 1] == '\n') { ++i; }
                    output.PushBack('\n');
                    column = 0;
                    lastSpace = InvalidIndex;
                    lineStart = output.Length();
                    continue;
                }
                const bool breakable = (ch == ' ' || ch == '\t');
                if (!breakable && column >= width)
                {
                    if (lastSpace != InvalidIndex && lastSpace >= lineStart)
                    {
                        output[lastSpace] = '\n';
                        column = output.Length() - lastSpace - 1;
                        lineStart = lastSpace + 1;
                        lastSpace = InvalidIndex;
                    }
                    else if (breakLongWords)
                    {
                        output.PushBack('\n');
                        column = 0;
                        lineStart = output.Length();
                        lastSpace = InvalidIndex;
                    }
                }
                if (breakable) { lastSpace = output.Length(); }
                output.PushBack(ch);
                ++column;
            }
        }

        /// <summary>折行文本并返回新字符串。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="width">每行最大列数；0 表示只保留硬断行。</param>
        /// <param name="breakLongWords">是否硬切超长单词。</param>
        /// <returns>折行结果。</returns>
        [[nodiscard]] static String Wrap(StringView text, SizeType width,
                                          bool breakLongWords = false)
        {
            String output;
            WrapInto(text, width, output, breakLongWords);
            return output;
        }

        /// <summary>统计按指定宽度折行后的逻辑行数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="width">每行最大列数；0 表示只按硬断行计。</param>
        /// <param name="breakLongWords">是否硬切超长单词。</param>
        /// <returns>行数；空文本返回 1。</returns>
        [[nodiscard]] static SizeType LineCount(StringView text, SizeType width,
                                                 bool breakLongWords = false)
        {
            const String wrapped = Wrap(text, width, breakLongWords);
            SizeType lines = 1;
            for (SizeType i = 0; i < wrapped.Length(); ++i)
            {
                if (wrapped[i] == '\n') { ++lines; }
            }
            return lines;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_WORDWRAPFAST_H
