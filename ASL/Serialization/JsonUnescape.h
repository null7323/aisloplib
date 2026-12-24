// ============================================================================
//  ASL/Serialization/JsonUnescape.h
//  JSON 字符串反转义：标准转义与 UTF-16 代理对转 UTF-8
// ============================================================================
#ifndef ASL_SERIALIZATION_JSONUNESCAPE_H
#define ASL_SERIALIZATION_JSONUNESCAPE_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Serialization
{
    /// <summary>JSON 字符串内容反转义工具。</summary>
    class JsonUnescape final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JsonUnescape() = delete;

        /// <summary>反转义 JSON 字符串内容（不包含外层引号）。</summary>
        /// <param name="input">转义文本。</param>
        /// <param name="output">输出字符串（先清空；失败时为空）。</param>
        /// <returns>全部转义合法返回 true。</returns>
        [[nodiscard]] static bool Decode(StringView input, String& output)
        {
            output.Clear();
            output.Reserve(input.Length());
            String result;
            SizeType position = 0;
            const SizeType inputLength = input.Length();
            while (position < inputLength)
            {
                const char ch = input[position++];
                if (ch != '\\')
                {
                    result.PushBack(ch);
                    continue;
                }
                if (position >= input.Length())
                {
                    output.Clear();
                    return false;
                }
                const char escape = input[position++];
                switch (escape)
                {
                case '"': result.PushBack('"'); break;
                case '\\': result.PushBack('\\'); break;
                case '/': result.PushBack('/'); break;
                case 'b': result.PushBack('\b'); break;
                case 'f': result.PushBack('\f'); break;
                case 'n': result.PushBack('\n'); break;
                case 'r': result.PushBack('\r'); break;
                case 't': result.PushBack('\t'); break;
                case 'u':
                {
                    UInt32 code = 0;
                    if (!ReadHex4(input, position, code))
                    {
                        output.Clear();
                        return false;
                    }
                    if (code >= 0xD800u && code <= 0xDBFFu)
                    {
                        if (position + 1 >= input.Length() || input[position] != '\\' ||
                            input[position + 1] != 'u')
                        {
                            output.Clear();
                            return false;
                        }
                        position += 2;
                        UInt32 low = 0;
                        if (!ReadHex4(input, position, low) || low < 0xDC00u || low > 0xDFFFu)
                        {
                            output.Clear();
                            return false;
                        }
                        code = 0x10000u + ((code - 0xD800u) << 10) + (low - 0xDC00u);
                    }
                    else if (code >= 0xDC00u && code <= 0xDFFFu)
                    {
                        output.Clear();
                        return false;
                    }
                    AppendUtf8(code, result);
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

    private:
        /// <summary>解析 4 位十六进制码元。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="position">游标，成功推进 4。</param>
        /// <param name="code">输出码元。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool ReadHex4(StringView text, SizeType& position,
                                             UInt32& code) noexcept
        {
            if (position + 4 > text.Length()) { return false; }
            UInt32 value = 0;
            for (int i = 0; i < 4; ++i)
            {
                const char ch = text[position + static_cast<SizeType>(i)];
                UInt32 digit = 0;
                if (ch >= '0' && ch <= '9') { digit = static_cast<UInt32>(ch - '0'); }
                else if (ch >= 'a' && ch <= 'f') { digit = static_cast<UInt32>(ch - 'a' + 10); }
                else if (ch >= 'A' && ch <= 'F') { digit = static_cast<UInt32>(ch - 'A' + 10); }
                else { return false; }
                value = (value << 4) | digit;
            }
            position += 4;
            code = value;
            return true;
        }

        /// <summary>把码点按 UTF-8 追加。</summary>
        /// <param name="code">Unicode 码点。</param>
        /// <param name="output">目标字符串。</param>
        static void AppendUtf8(UInt32 code, String& output)
        {
            if (code <= 0x7Fu)
            {
                output.PushBack(static_cast<char>(code));
            }
            else if (code <= 0x7FFu)
            {
                output.PushBack(static_cast<char>(0xC0u | (code >> 6)));
                output.PushBack(static_cast<char>(0x80u | (code & 0x3Fu)));
            }
            else if (code <= 0xFFFFu)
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
    };
}  // namespace ASL::Serialization

#endif  // ASL_SERIALIZATION_JSONUNESCAPE_H
