// ASL/Text/UnicodeEscapeDecode.h
// JSON \uXXXX 转义序列解码工具
#ifndef ASL_TEXT_UNICODEESCAPEDECODE_H
#define ASL_TEXT_UNICODEESCAPEDECODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>JSON \uXXXX 转义序列解码工具内核。</summary>
    class UnicodeEscapeDecode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UnicodeEscapeDecode() = delete;
        /// <summary>解析单个十六进制字符。</summary>
        /// <param name="ch">输入字符。</param>
        /// <param name="value">输出 0..15 值。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool HexValue(char ch, UInt32& value) noexcept
        {
            if (ch >= '0' && ch <= '9') { value = static_cast<UInt32>(ch - '0'); return true; }
            if (ch >= 'a' && ch <= 'f') { value = static_cast<UInt32>(ch - 'a' + 10); return true; }
            if (ch >= 'A' && ch <= 'F') { value = static_cast<UInt32>(ch - 'A' + 10); return true; }
            return false;
        }
        /// <summary>把 \uXXXX 与代理对解码为 UTF-8。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>转义序列合法返回 true。</returns>
        static bool Decode(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            SizeType i = 0;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                if (text[i] != '\\' || i + 1 >= text.Length() || text[i + 1] != 'u')
                {
                    output.PushBack(text[i++]);
                    continue;
                }
                if (i + 6 > text.Length()) { output.Clear(); return false; }
                UInt32 code = 0;
                for (SizeType k = 0; k < 4; ++k)
                {
                    UInt32 nibble = 0;
                    if (!HexValue(text[i + 2 + k], nibble)) { output.Clear(); return false; }
                    code = (code << 4) | nibble;
                }
                i += 6;
                if (code >= 0xD800u && code <= 0xDBFFu)
                {
                    if (i + 6 > text.Length() || text[i] != '\\' || text[i + 1] != 'u') { output.Clear(); return false; }
                    UInt32 low = 0;
                    for (SizeType k = 0; k < 4; ++k)
                    {
                        UInt32 nibble = 0;
                        if (!HexValue(text[i + 2 + k], nibble)) { output.Clear(); return false; }
                        low = (low << 4) | nibble;
                    }
                    if (low < 0xDC00u || low > 0xDFFFu) { output.Clear(); return false; }
                    code = 0x10000u + ((code - 0xD800u) << 10) + (low - 0xDC00u);
                    i += 6;
                }
                else if (code >= 0xDC00u && code <= 0xDFFFu) { output.Clear(); return false; }
                if (code < 0x80u) { output.PushBack(static_cast<char>(code)); }
                else if (code < 0x800u)
                {
                    output.PushBack(static_cast<char>(0xC0u | (code >> 6)));
                    output.PushBack(static_cast<char>(0x80u | (code & 0x3Fu)));
                }
                else if (code < 0x10000u)
                {
                    output.PushBack(static_cast<char>(0xE0u | (code >> 12)));
                    output.PushBack(static_cast<char>(0x80u | ((code >> 6) & 0x3Fu)));
                    output.PushBack(static_cast<char>(0x80u | (code & 0x3Fu)));
                }
                else
                {
                    output.PushBack(static_cast<char>(0xF0u | (code >> 18)));
                    output.PushBack(static_cast<char>(0x80u | ((code >> 12) & 0x3Fu)));
                    output.PushBack(static_cast<char>(0x80u | ((code >> 6) & 0x3Fu)));
                    output.PushBack(static_cast<char>(0x80u | (code & 0x3Fu)));
                }
            }
            return true;
        }
    };
}
#endif  // ASL_TEXT_UNICODEESCAPEDECODE_H
