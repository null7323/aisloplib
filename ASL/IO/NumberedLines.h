// ASL/IO/NumberedLines.h
// 行号前缀格式化
#ifndef ASL_IO_NUMBEREDLINES_H
#define ASL_IO_NUMBEREDLINES_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>行号前缀格式化工具。</summary>
    class NumberedLines final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NumberedLines() = delete;
        /// <summary>统计文本行数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>行数。</returns>
        [[nodiscard]] static SizeType CountLines(StringView text) noexcept
        {
            if (text.IsEmpty()) { return 0; }
            SizeType lines = 1;
            for (SizeType i = 0; i + 1 < text.Length(); ++i)
            {
                if (text[i] == '\n') { ++lines; }
            }
            return lines;
        }
        /// <summary>返回给定最大行号的十进制位数。</summary>
        /// <param name="lineCount">行数。</param>
        /// <returns>位数（至少 1）。</returns>
        [[nodiscard]] static SizeType LineNumberWidth(SizeType lineCount) noexcept
        {
            SizeType width = 1;
            while (lineCount >= 10) { lineCount /= 10; ++width; }
            return width;
        }
        /// <summary>格式化单行行号前缀。</summary>
        /// <param name="lineNumber">行号。</param>
        /// <param name="content">行内容。</param>
        /// <param name="width">行号最小宽度。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType FormatLine(UInt32 lineNumber, StringView content, SizeType width, String& output)
        {
            output.Clear();
            output.Reserve(content.Length());
            char digits[16] = {};
            SizeType count = 0;
            UInt32 value = lineNumber;
            do { digits[count++] = static_cast<char>('0' + (value % 10u)); value /= 10u; }
            while (value > 0);
            for (SizeType pad = count; pad < width; ++pad) { output.PushBack(' '); }
            while (count > 0) { output.PushBack(digits[--count]); }
            output.Append(StringView(": "));
            const SizeType contentLength = content.Length();
            for (SizeType i = 0; i < contentLength; ++i) { output.PushBack(content[i]); }
            return output.Length();
        }
        /// <summary>为多行文本添加行号前缀。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="startLine">起始行号。</param>
        /// <param name="width">行号最小宽度，0 表示自动。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Apply(StringView text, String& output, SizeType startLine = 1, SizeType width = 0)
        {
            output.Clear();
            output.Reserve(text.Length());
            if (text.IsEmpty()) { return 0; }
            if (width == 0) { width = LineNumberWidth(startLine + CountLines(text) - 1); }
            SizeType lineNumber = startLine;
            SizeType lineStart = 0;
            for (SizeType i = 0; i <= text.Length(); ++i)
            {
                if (i == text.Length() && lineStart == i) { break; }
                if (i == text.Length() || text[i] == '\n')
                {
                    const StringView content = text.SubView(lineStart, i - lineStart);
                    char digits[24] = {};
                    SizeType count = 0;
                    SizeType value = lineNumber;
                    do { digits[count++] = static_cast<char>('0' + (value % 10u)); value /= 10u; }
                    while (value > 0);
                    for (SizeType pad = count; pad < width; ++pad) { output.PushBack(' '); }
                    while (count > 0) { output.PushBack(digits[--count]); }
                    output.Append(StringView(": "));
                    for (SizeType k = 0; k < content.Length(); ++k) { output.PushBack(content[k]); }
                    if (i < text.Length()) { output.PushBack('\n'); }
                    ++lineNumber;
                    lineStart = i + 1;
                }
            }
            return output.Length();
        }
    };
}
#endif  // ASL_IO_NUMBEREDLINES_H
