// ASL/CodeDom/StringLiteral.h
// C 风格字符串字面量转义与反转义（控制字符输出 \xHH）
#ifndef ASL_CODEDOM_STRINGLITERAL_H
#define ASL_CODEDOM_STRINGLITERAL_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>字符串字面量转义工具。</summary>
    class StringLiteral final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StringLiteral() = delete;

        /// <summary>转义文本为字面量内容。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="quote">包围引号字符（用于转义该字符）。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="includeQuotes">是否包含首尾引号。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Escape(StringView text, char quote, String& output,
                               bool includeQuotes = true)
        {
            output.Clear();
            output.Reserve(text.Length());
            if (includeQuotes) { output.PushBack(quote); }
            static const char* digits = "0123456789abcdef";
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(text[i]);
                if (ch == static_cast<unsigned char>(quote)) { output.PushBack('\\'); output.PushBack(quote); }
                else if (ch == '\\') { output.Append(StringView("\\\\")); }
                else if (ch == '\n') { output.Append(StringView("\\n")); }
                else if (ch == '\r') { output.Append(StringView("\\r")); }
                else if (ch == '\t') { output.Append(StringView("\\t")); }
                else if (ch == '\0') { output.Append(StringView("\\0")); }
                else if (ch < 0x20 || ch == 0x7F)
                {
                    output.Append(StringView("\\x"));
                    output.PushBack(digits[(ch >> 4) & 0xFu]);
                    output.PushBack(digits[ch & 0xFu]);
                }
                else
                {
                    output.PushBack(static_cast<char>(ch));
                }
            }
            if (includeQuotes) { output.PushBack(quote); }
            return output.Length();
        }

        /// <summary>反转义字面量内容（不含外层引号）。</summary>
        /// <param name="text">转义文本。</param>
        /// <param name="output">输出字符串（先清空；失败时为空）。</param>
        /// <returns>转义序列全部合法返回 true。</returns>
        [[nodiscard]] static bool Unescape(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            String result;
            SizeType i = 0;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                const char ch = text[i++];
                if (ch != '\\')
                {
                    result.PushBack(ch);
                    continue;
                }
                if (i >= text.Length()) { output.Clear(); return false; }
                const char escape = text[i++];
                switch (escape)
                {
                case '\\': result.PushBack('\\'); break;
                case '"': result.PushBack('"'); break;
                case '\'': result.PushBack('\''); break;
                case 'n': result.PushBack('\n'); break;
                case 'r': result.PushBack('\r'); break;
                case 't': result.PushBack('\t'); break;
                case '0': result.PushBack('\0'); break;
                case 'x':
                {
                    if (i + 2 > text.Length()) { output.Clear(); return false; }
                    int value = 0;
                    for (int k = 0; k < 2; ++k)
                    {
                        const char h = text[i++];
                        int digit = -1;
                        if (h >= '0' && h <= '9') { digit = h - '0'; }
                        else if (h >= 'a' && h <= 'f') { digit = h - 'a' + 10; }
                        else if (h >= 'A' && h <= 'F') { digit = h - 'A' + 10; }
                        if (digit < 0) { output.Clear(); return false; }
                        value = (value << 4) | digit;
                    }
                    result.PushBack(static_cast<char>(value));
                    break;
                }
                default:
                    output.Clear();
                    return false;
                }
            }
            output = result;
            return true;
        }
    };
}  // namespace ASL::CodeDom

#endif  // ASL_CODEDOM_STRINGLITERAL_H
