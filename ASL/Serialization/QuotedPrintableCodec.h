// ASL/Serialization/QuotedPrintableCodec.h
// Quoted-Printable 编解码
#ifndef ASL_SERIALIZATION_QUOTEDPRINTABLECODEC_H
#define ASL_SERIALIZATION_QUOTEDPRINTABLECODEC_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>Quoted-Printable 编解码工具。</summary>
    class QuotedPrintableCodec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        QuotedPrintableCodec() = delete;
        /// <summary>判断文本是否包含需要转义的字节。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>需要编码返回 true。</returns>
        [[nodiscard]] static bool NeedsEncoding(StringView text) noexcept
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(text[i]);
                if (ch == '=' || ch < 0x20u || ch > 0x7Eu) { return true; }
            }
            return false;
        }
        /// <summary>把文本编码为 Quoted-Printable（含软换行）。</summary>
        /// <param name="input">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Encode(StringView input, String& output)
        {
            output.Clear();
            output.Reserve(input.Length());
            static const char hex[] = "0123456789ABCDEF";
            SizeType lineLength = 0;
            const SizeType inputLength = input.Length();
            for (SizeType i = 0; i < inputLength; ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(input[i]);
                if (ch == '\r' || ch == '\n')
                {
                    output.PushBack(static_cast<char>(ch));
                    lineLength = 0;
                    continue;
                }
                bool encode = ch == '=' || ch < 0x20u || ch > 0x7Eu;
                if ((ch == ' ' || ch == '\t') &&
                    (i + 1 == input.Length() || input[i + 1] == '\r' || input[i + 1] == '\n'))
                {
                    encode = true;
                }
                const SizeType needed = encode ? 3 : 1;
                if (lineLength + needed > 75)
                {
                    output.Append(StringView("=\r\n"));
                    lineLength = 0;
                }
                if (encode)
                {
                    output.PushBack('=');
                    output.PushBack(hex[ch >> 4]);
                    output.PushBack(hex[ch & 0x0Fu]);
                }
                else { output.PushBack(static_cast<char>(ch)); }
                lineLength += needed;
            }
            return output.Length();
        }
        /// <summary>解码 Quoted-Printable 文本。</summary>
        /// <param name="input">编码文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>合法返回 true；失败清空。</returns>
        [[nodiscard]] static bool Decode(StringView input, String& output)
        {
            output.Clear();
            output.Reserve(input.Length());
            const SizeType inputLength = input.Length();
            for (SizeType i = 0; i < inputLength; ++i)
            {
                const char ch = input[i];
                if (ch != '=') { output.PushBack(ch); continue; }
                if (i + 2 < input.Length() && input[i + 1] == '\r' && input[i + 2] == '\n')
                {
                    i += 2;
                    continue;
                }
                if (i + 2 >= input.Length()) { output.Clear(); return false; }
                const int high = Hex(input[i + 1]);
                const int low = Hex(input[i + 2]);
                if (high < 0 || low < 0) { output.Clear(); return false; }
                output.PushBack(static_cast<char>((high << 4) | low));
                i += 2;
            }
            return true;
        }
        /// <summary>估算编码后最大字节数。</summary>
        /// <param name="length">输入字节数。</param>
        /// <returns>上界字节数。</returns>
        [[nodiscard]] static SizeType EncodedBound(SizeType length) noexcept
        {
            return length * 3 + (length / 25 + 1) * 3 + 4;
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
    };
}
#endif  // ASL_SERIALIZATION_QUOTEDPRINTABLECODEC_H
