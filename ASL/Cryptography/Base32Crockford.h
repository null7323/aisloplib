// ASL/Cryptography/Base32Crockford.h
// Crockford Base32：无 I/L/O/U、大小写不敏感、忽略连字符
#ifndef ASL_CRYPTOGRAPHY_BASE32CROCKFORD_H
#define ASL_CRYPTOGRAPHY_BASE32CROCKFORD_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Cryptography
{
    /// <summary>Crockford Base32 编解码器。</summary>
    class Base32Crockford final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Base32Crockford() = delete;

        /// <summary>字母表。</summary>
        /// <returns>32 字符表指针。</returns>
        [[nodiscard]] static const char* Alphabet() noexcept
        {
            return "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
        }

        /// <summary>编码字节串为 Crockford Base32（无填充）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>编码文本；空输入返回空串。</returns>
        [[nodiscard]] static String Encode(const UInt8* data, SizeType length)
        {
            if (data == nullptr || length == 0) { return String(); }
            const char* alphabet = Alphabet();
            String output;
            UInt32 buffer = 0;
            UInt32 bits = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                buffer = (buffer << 8) | data[i];
                bits += 8;
                while (bits >= 5)
                {
                    bits -= 5;
                    output.PushBack(alphabet[(buffer >> bits) & 31u]);
                }
            }
            if (bits > 0)
            {
                output.PushBack(alphabet[(buffer << (5 - bits)) & 31u]);
            }
            return output;
        }

        /// <summary>解码 Crockford Base32。</summary>
        /// <param name="text">输入文本（忽略连字符与大小写）。</param>
        /// <param name="output">输出字节列表（失败时清空）。</param>
        /// <returns>字符合法返回 true。</returns>
        [[nodiscard]] static bool Decode(StringView text, Collections::List<UInt8>& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            UInt32 buffer = 0;
            UInt32 bits = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '-') { continue; }
                const int value = ValueOf(text[i]);
                if (value < 0)
                {
                    output.Clear();
                    return false;
                }
                buffer = (buffer << 5) | static_cast<UInt32>(value);
                bits += 5;
                if (bits >= 8)
                {
                    bits -= 8;
                    output.PushBack(static_cast<UInt8>((buffer >> bits) & 0xFFu));
                }
            }
            return true;
        }

        /// <summary>字符转 5 位数值（I/L→1，O→0，大小写不敏感）。</summary>
        /// <param name="ch">输入字符。</param>
        /// <returns>0-31 或 -1。</returns>
        [[nodiscard]] static int ValueOf(char ch) noexcept
        {
            if (ch >= 'a' && ch <= 'z') { ch = static_cast<char>(ch - 'a' + 'A'); }
            if (ch == 'O') { ch = '0'; }
            if (ch == 'I' || ch == 'L') { ch = '1'; }
            const StringView alphabet(Alphabet());
            for (SizeType i = 0; i < alphabet.Length(); ++i)
            {
                if (alphabet[i] == ch) { return static_cast<int>(i); }
            }
            return -1;
        }
    };
}  // namespace ASL::Cryptography

#endif  // ASL_CRYPTOGRAPHY_BASE32CROCKFORD_H
