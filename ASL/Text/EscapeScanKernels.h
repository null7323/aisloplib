// ASL/Text/EscapeScanKernels.h
// 转义序列扫描与还原内核
#ifndef ASL_TEXT_ESCAPESCANKERNELS_H
#define ASL_TEXT_ESCAPESCANKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>转义序列扫描与还原内核内核。</summary>
    class EscapeScanKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EscapeScanKernels() = delete;
        /// <summary>统计反斜杠转义序列数量。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>转义序列数。</returns>
        [[nodiscard]] static SizeType CountEscapes(StringView text) noexcept
        {
            SizeType count = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\\' && i + 1 < text.Length()) { ++count; ++i; }
            }
            return count;
        }
        /// <summary>还原常见转义序列（\n、\t、\r、\\、\"）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数，结尾孤立反斜杠返回 0。</returns>
        static SizeType UnescapeLite(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\\')
                {
                    if (i + 1 >= text.Length()) { output.Clear(); return 0; }
                    const char next = text[++i];
                    if (next == 'n') { output.PushBack('\n'); }
                    else if (next == 't') { output.PushBack('\t'); }
                    else if (next == 'r') { output.PushBack('\r'); }
                    else if (next == '\\' || next == '"') { output.PushBack(next); }
                    else { output.PushBack('\\'); output.PushBack(next); }
                }
                else { output.PushBack(text[i]); }
            }
            return output.Length();
        }
        /// <summary>把低于 0x20 的字符转义为 \xNN。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType EscapeNonPrintable(StringView text, String& output)
        {
            static const char hex[] = "0123456789ABCDEF";
            output.Clear();
            output.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const UInt8 byte = static_cast<UInt8>(text[i]);
                if (byte < 0x20u || byte == 0x7Fu)
                {
                    output.PushBack('\\'); output.PushBack('x');
                    output.PushBack(hex[(byte >> 4) & 0xFu]);
                    output.PushBack(hex[byte & 0xFu]);
                }
                else { output.PushBack(text[i]); }
            }
            return output.Length();
        }
    };
}
#endif  // ASL_TEXT_ESCAPESCANKERNELS_H
