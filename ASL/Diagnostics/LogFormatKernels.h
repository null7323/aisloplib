// ASL/Diagnostics/LogFormatKernels.h
// 日志前缀与转义内核
#ifndef ASL_DIAGNOSTICS_LOGFORMATKERNELS_H
#define ASL_DIAGNOSTICS_LOGFORMATKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>日志前缀与转义内核工具。</summary>
    class LogFormatKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LogFormatKernels() = delete;
        /// <summary>把数值日志级别映射为名称。</summary>
        /// <param name="level">级别数值（0-5）。</param>
        /// <returns>名称视图。</returns>
        [[nodiscard]] static StringView LevelName(UInt8 level) noexcept
        {
            switch (level)
            {
            case 0: return StringView("Trace");
            case 1: return StringView("Debug");
            case 2: return StringView("Info");
            case 3: return StringView("Warn");
            case 4: return StringView("Error");
            case 5: return StringView("Fatal");
            default: return StringView("Unknown");
            }
        }
        /// <summary>格式化日志前缀 [Level][timestamp]。</summary>
        /// <param name="level">级别数值。</param>
        /// <param name="timestamp">时间戳。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType FormatPrefix(UInt8 level, UInt64 timestamp, String& output)
        {
            output.Clear();
            const StringView name = LevelName(level);
            output.PushBack('[');
            for (SizeType i = 0; i < name.Length(); ++i) { output.PushBack(name[i]); }
            output.PushBack(']');
            output.PushBack('[');
            char digits[24] = {};
            SizeType count = 0;
            do { digits[count++] = static_cast<char>('0' + (timestamp % 10ull)); timestamp /= 10ull; }
            while (timestamp > 0);
            while (count > 0) { output.PushBack(digits[--count]); }
            output.PushBack(']');
            return output.Length();
        }
        /// <summary>转义日志值中的反斜杠、换行、制表符与控制字符。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType EscapeValue(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            static const char hex[] = "0123456789ABCDEF";
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(text[i]);
                if (ch == '\\') { output.PushBack('\\'); output.PushBack('\\'); }
                else if (ch == '\n') { output.PushBack('\\'); output.PushBack('n'); }
                else if (ch == '\r') { output.PushBack('\\'); output.PushBack('r'); }
                else if (ch == '\t') { output.PushBack('\\'); output.PushBack('t'); }
                else if (ch < 0x20u || ch == 0x7Fu)
                {
                    output.PushBack('\\');
                    output.PushBack('x');
                    output.PushBack(hex[ch >> 4]);
                    output.PushBack(hex[ch & 0x0Fu]);
                }
                else { output.PushBack(text[i]); }
            }
            return output.Length();
        }
        /// <summary>统计以指定前缀开头的行数。</summary>
        /// <param name="text">多行文本。</param>
        /// <param name="prefix">行前缀。</param>
        /// <returns>匹配行数。</returns>
        [[nodiscard]] static SizeType CountLinesStartingWith(StringView text, StringView prefix) noexcept
        {
            SizeType count = 0, position = 0;
            const SizeType textLength = text.Length();
            while (position < textLength)
            {
                SizeType end = position;
                while (end < text.Length() && text[end] != '\n') { ++end; }
                const StringView line = text.SubView(position, end - position);
                if (line.Length() >= prefix.Length())
                {
                    SizeType k = 0;
                    while (k < prefix.Length() && line[k] == prefix[k]) { ++k; }
                    if (k == prefix.Length()) { ++count; }
                }
                position = end < text.Length() ? end + 1 : end;
            }
            return count;
        }
        /// <summary>右侧填充文本到最小宽度。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="width">目标最小宽度。</param>
        /// <param name="fill">填充字符。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType PadRight(StringView text, SizeType width, char fill, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i) { output.PushBack(text[i]); }
            for (SizeType i = text.Length(); i < width; ++i) { output.PushBack(fill); }
            return output.Length();
        }
    };
}
#endif  // ASL_DIAGNOSTICS_LOGFORMATKERNELS_H
