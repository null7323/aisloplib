// ============================================================================
//  ASL/Formats/Base85.h
//  Base85 编解码：Adobe Ascii85 与 ZeroMQ Z85
//
//    * Ascii85：4 字节 → 5 个字符（'!'..'u'），全零组可用 'z'，末组不足 4 字节
//      输出 n+1 个字符；解码支持 <~ ~> 包裹与空白，拒绝非法字符与错位 z；
//    * Z85：RFC 32 字符字母表，输入/输出长度分别必须是 4/5 的倍数。
// ============================================================================
#ifndef ASL_FORMATS_BASE85_H
#define ASL_FORMATS_BASE85_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>Base85 编解码器。</summary>
    class Base85 final
    {
    public:
        /// <summary>Ascii85 编码。</summary>
        /// <param name="data">字节指针。</param>
        /// <param name="length">字节数。</param>
        /// <param name="useZ">是否用 'z' 压缩全零 4 字节组。</param>
        /// <returns>Ascii85 文本。</returns>
        [[nodiscard]] static String EncodeAscii85(const void* data, SizeType length,
                                                  bool useZ = true)
        {
            const unsigned char* bytes = static_cast<const unsigned char*>(data);
            String out;
            for (SizeType offset = 0; offset < length; offset += 4)
            {
                const SizeType chunk = length - offset < 4 ? length - offset : 4;
                unsigned int value = 0;
                for (SizeType i = 0; i < 4; ++i)
                {
                    value = (value << 8) |
                            (i < chunk ? bytes[offset + i] : 0u);
                }
                if (chunk == 4 && value == 0 && useZ)
                {
                    out.PushBack('z');
                    continue;
                }
                char digits[5];
                for (int i = 4; i >= 0; --i)
                {
                    digits[i] = static_cast<char>('!' + value % 85);
                    value /= 85;
                }
                for (SizeType i = 0; i < chunk + 1; ++i) { out.PushBack(digits[i]); }
            }
            return out;
        }

        /// <summary>Ascii85 编码文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="useZ">是否使用 z 缩写。</param>
        /// <returns>Ascii85 文本。</returns>
        [[nodiscard]] static String EncodeAscii85(StringView text, bool useZ = true)
        {
            return EncodeAscii85(text.Data(), text.Length(), useZ);
        }

        /// <summary>Ascii85 解码。</summary>
        /// <param name="text">Ascii85 文本。</param>
        /// <param name="output">输出字节（成功时写回）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool DecodeAscii85(StringView text,
                                                Collections::List<Byte>& output,
                                                String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Collections::List<Byte> bytes;
            unsigned int group[5] = {0, 0, 0, 0, 0};
            SizeType count = 0;
            SizeType pos = 0;
            if (text.Length() >= 2 && text[0] == '<' && text[1] == '~') { pos = 2; }
            bool ended = false;
            for (; pos < text.Length(); ++pos)
            {
                char ch = text[pos];
                if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') { continue; }
                if (ch == '~')
                {
                    if (pos + 1 < text.Length() && text[pos + 1] == '>')
                    {
                        ended = true;
                        ++pos;
                        break;
                    }
                    if (error != nullptr) { *error = String("invalid '~' in Ascii85"); }
                    return false;
                }
                if (ch == 'z')
                {
                    if (count != 0)
                    {
                        if (error != nullptr) { *error = String("misplaced z in Ascii85"); }
                        return false;
                    }
                    for (int i = 0; i < 4; ++i) { bytes.PushBack(0); }
                    continue;
                }
                if (ch < '!' || ch > 'u')
                {
                    if (error != nullptr) { *error = String("invalid Ascii85 character"); }
                    return false;
                }
                group[count++] = static_cast<unsigned int>(ch - '!');
                if (count == 5)
                {
                    if (!AppendGroup(group, 4, bytes, error)) { return false; }
                    count = 0;
                }
            }
            if (ended)
            {
                for (SizeType rest = pos + 1; rest < text.Length(); ++rest)
                {
                    const char ch = text[rest];
                    if (ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n')
                    {
                        if (error != nullptr) { *error = String("data after Ascii85 terminator"); }
                        return false;
                    }
                }
            }
            if (count == 1)
            {
                if (error != nullptr) { *error = String("truncated Ascii85 group"); }
                return false;
            }
            if (count > 1)
            {
                for (SizeType i = count; i < 5; ++i) { group[i] = 84; }
                if (!AppendGroup(group, count - 1, bytes, error)) { return false; }
            }
            output = std::move(bytes);
            return true;
        }

        /// <summary>Z85 字母表。</summary>
        /// <returns>RFC 32 字符字母表。</returns>
        [[nodiscard]] static StringView Z85Alphabet()
        {
            return StringView("0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ.-:+=^!/*?&<>()[]{}@%$#");
        }

        /// <summary>Z85 编码（输入长度必须是 4 的倍数）。</summary>
        /// <param name="data">字节指针。</param>
        /// <param name="length">字节数。</param>
        /// <returns>Z85 文本；长度非法返回空串。</returns>
        [[nodiscard]] static String EncodeZ85(const void* data, SizeType length)
        {
            if (length % 4 != 0) { return String(); }
            const StringView alphabet = Z85Alphabet();
            const unsigned char* bytes = static_cast<const unsigned char*>(data);
            String out;
            for (SizeType offset = 0; offset < length; offset += 4)
            {
                unsigned int value = (static_cast<unsigned int>(bytes[offset]) << 24) |
                                     (static_cast<unsigned int>(bytes[offset + 1]) << 16) |
                                     (static_cast<unsigned int>(bytes[offset + 2]) << 8) |
                                     static_cast<unsigned int>(bytes[offset + 3]);
                char buffer[5];
                for (int i = 4; i >= 0; --i)
                {
                    buffer[i] = alphabet[value % 85];
                    value /= 85;
                }
                for (int i = 0; i < 5; ++i) { out.PushBack(buffer[i]); }
            }
            return out;
        }

        /// <summary>Z85 解码（文本长度必须是 5 的倍数）。</summary>
        /// <param name="text">Z85 文本。</param>
        /// <param name="output">输出字节（成功时写回）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool DecodeZ85(StringView text, Collections::List<Byte>& output,
                                            String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (text.Length() % 5 != 0)
            {
                if (error != nullptr) { *error = String("Z85 length must be a multiple of 5"); }
                return false;
            }
            int map[128];
            for (int i = 0; i < 128; ++i) { map[i] = -1; }
            const StringView alphabet = Z85Alphabet();
            for (SizeType i = 0; i < alphabet.Length(); ++i)
            {
                map[static_cast<unsigned char>(alphabet[i])] = static_cast<int>(i);
            }
            Collections::List<Byte> bytes;
            const SizeType textLength = text.Length();
            for (SizeType offset = 0; offset < textLength; offset += 5)
            {
                unsigned long long value = 0;
                for (int i = 0; i < 5; ++i)
                {
                    const unsigned char ch = static_cast<unsigned char>(text[offset + i]);
                    if (ch >= 128 || map[ch] < 0)
                    {
                        if (error != nullptr) { *error = String("invalid Z85 character"); }
                        return false;
                    }
                    value = value * 85 + static_cast<unsigned long long>(map[ch]);
                }
                if (value > 0xFFFFFFFFull)
                {
                    if (error != nullptr) { *error = String("Z85 group overflow"); }
                    return false;
                }
                bytes.PushBack(static_cast<Byte>((value >> 24) & 0xFF));
                bytes.PushBack(static_cast<Byte>((value >> 16) & 0xFF));
                bytes.PushBack(static_cast<Byte>((value >> 8) & 0xFF));
                bytes.PushBack(static_cast<Byte>(value & 0xFF));
            }
            output = std::move(bytes);
            return true;
        }

    private:
        static bool AppendGroup(const unsigned int* group, SizeType outBytes,
                                Collections::List<Byte>& target, String* error)
        {
            unsigned long long value = 0;
            for (int i = 0; i < 5; ++i)
            {
                value = value * 85 + group[i];
            }
            if (value > 0xFFFFFFFFull)
            {
                if (error != nullptr) { *error = String("Ascii85 group overflow"); }
                return false;
            }
            for (SizeType i = 0; i < outBytes; ++i)
            {
                target.PushBack(static_cast<Byte>((value >> (24 - 8 * i)) & 0xFF));
            }
            return true;
        }
    };
}  // namespace ASL::Formats
#endif
