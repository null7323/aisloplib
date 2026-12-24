// ASL/Serialization/JsonEscapeKernels.h
// JSON 字符串转义内核
#ifndef ASL_SERIALIZATION_JSONESCAPEKERNELS_H
#define ASL_SERIALIZATION_JSONESCAPEKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>JSON 字符串转义内核工具。</summary>
    class JsonEscapeKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JsonEscapeKernels() = delete;
        /// <summary>判断文本是否需要 JSON 转义。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>需要转义返回 true。</returns>
        [[nodiscard]] static bool NeedsEscape(StringView text) noexcept
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(text[i]);
                if (ch < 0x20u || ch == '"' || ch == '\\') { return true; }
            }
            return false;
        }
        /// <summary>计算 JSON 转义后的字节长度。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>输出长度。</returns>
        [[nodiscard]] static SizeType EscapedSize(StringView text) noexcept
        {
            SizeType total = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(text[i]);
                if (ch == '"' || ch == '\\' || ch == '\b' || ch == '\f' ||
                    ch == '\n' || ch == '\r' || ch == '\t') { total += 2; }
                else if (ch < 0x20u) { total += 6; }
                else { ++total; }
            }
            return total;
        }
        /// <summary>把文本转义为 JSON 字符串内容（不含外层引号）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Escape(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            static const char hex[] = "0123456789abcdef";
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(text[i]);
                if (ch == '"') { output.PushBack('\\'); output.PushBack('"'); }
                else if (ch == '\\') { output.PushBack('\\'); output.PushBack('\\'); }
                else if (ch == '\b') { output.PushBack('\\'); output.PushBack('b'); }
                else if (ch == '\f') { output.PushBack('\\'); output.PushBack('f'); }
                else if (ch == '\n') { output.PushBack('\\'); output.PushBack('n'); }
                else if (ch == '\r') { output.PushBack('\\'); output.PushBack('r'); }
                else if (ch == '\t') { output.PushBack('\\'); output.PushBack('t'); }
                else if (ch < 0x20u)
                {
                    output.PushBack('\\');
                    output.PushBack('u');
                    output.PushBack('0');
                    output.PushBack('0');
                    output.PushBack(hex[ch >> 4]);
                    output.PushBack(hex[ch & 0x0Fu]);
                }
                else { output.PushBack(text[i]); }
            }
            return output.Length();
        }
        /// <summary>反转义 JSON 字符串内容（不含外层引号）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>转义序列合法返回 true。</returns>
        [[nodiscard]] static bool Unescape(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch != '\\') { output.PushBack(ch); continue; }
                if (i + 1 >= text.Length()) { output.Clear(); return false; }
                const char next = text[++i];
                switch (next)
                {
                case '"': output.PushBack('"'); break;
                case '\\': output.PushBack('\\'); break;
                case '/': output.PushBack('/'); break;
                case 'b': output.PushBack('\b'); break;
                case 'f': output.PushBack('\f'); break;
                case 'n': output.PushBack('\n'); break;
                case 'r': output.PushBack('\r'); break;
                case 't': output.PushBack('\t'); break;
                case 'u':
                {
                    if (i + 4 >= text.Length()) { output.Clear(); return false; }
                    UInt32 code = 0;
                    for (SizeType k = 1; k <= 4; ++k)
                    {
                        const int nibble = Hex(text[i + k]);
                        if (nibble < 0) { output.Clear(); return false; }
                        code = (code << 4) | static_cast<UInt32>(nibble);
                    }
                    i += 4;
                    if (code >= 0xD800u && code <= 0xDFFFu) { output.Clear(); return false; }
                    AppendUtf8(code, output);
                    break;
                }
                default: output.Clear(); return false;
                }
            }
            return true;
        }
        /// <summary>转义到固定缓冲区（不写结尾零）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>写入字节数；容量不足返回 0。</returns>
        static SizeType EscapeToBuffer(StringView text, char* output, SizeType capacity)
        {
            if (output == nullptr || EscapedSize(text) > capacity) { return 0; }
            String temporary;
            const SizeType written = Escape(text, temporary);
            for (SizeType i = 0; i < written; ++i) { output[i] = temporary[i]; }
            return written;
        }
    private:
        /// <summary>十六进制字符转数值。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>0-15 或 -1。</returns>
        [[nodiscard]] static int Hex(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }
        /// <summary>追加 UTF-8 编码码点。</summary>
        /// <param name="code">码点。</param>
        /// <param name="output">目标字符串。</param>
        /// <returns>无返回值。</returns>
        static void AppendUtf8(UInt32 code, String& output)
        {
            if (code < 0x80u) { output.PushBack(static_cast<char>(code)); }
            else if (code < 0x800u)
            {
                output.PushBack(static_cast<char>(0xC0u | (code >> 6)));
                output.PushBack(static_cast<char>(0x80u | (code & 0x3Fu)));
            }
            else
            {
                output.PushBack(static_cast<char>(0xE0u | (code >> 12)));
                output.PushBack(static_cast<char>(0x80u | ((code >> 6) & 0x3Fu)));
                output.PushBack(static_cast<char>(0x80u | (code & 0x3Fu)));
            }
        }
    };
}
#endif  // ASL_SERIALIZATION_JSONESCAPEKERNELS_H
