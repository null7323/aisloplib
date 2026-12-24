// ============================================================================
//  ASL/Formats/Base91.h
//  basE91 二进制到文本编码（91 字符字母表）
//
//    * 13 位一组或 14 位一组（>= 89 时）输出 2 个字符，尾部 1 个或 2 个字符；
//    * 字母表为 91 个可打印 ASCII（标准 basE91 顺序），解码拒绝字母表外字符；
//    * 失败不修改输出；无全局状态，可用于任意二进制数据。
// ============================================================================
#ifndef ASL_FORMATS_BASE91_H
#define ASL_FORMATS_BASE91_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>basE91 编解码器。</summary>
    class Base91 final
    {
    public:
        /// <summary>标准 basE91 字母表。</summary>
        /// <returns>91 字符字母表。</returns>
        [[nodiscard]] static StringView Alphabet()
        {
            return StringView(
                "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789"
                "!#$%&()*+,./:;<=>?@[]^_`{|}~\"");
        }

        /// <summary>编码字节序列。</summary>
        /// <param name="data">数据指针。</param>
        /// <param name="length">字节数。</param>
        /// <returns>Base91 文本。</returns>
        [[nodiscard]] static String Encode(const void* data, SizeType length)
        {
            const StringView alphabet = Alphabet();
            const unsigned char* bytes = static_cast<const unsigned char*>(data);
            String out;
            int bitCount = 0;
            int accumulator = 0;
            for (SizeType i = 0; i < length && bytes != nullptr; ++i)
            {
                accumulator |= static_cast<int>(bytes[i]) << bitCount;
                bitCount += 8;
                if (bitCount > 13)
                {
                    int value = accumulator & 8191;
                    if (value > 88)
                    {
                        accumulator >>= 13;
                        bitCount -= 13;
                    }
                    else
                    {
                        value = accumulator & 16383;
                        accumulator >>= 14;
                        bitCount -= 14;
                    }
                    out.PushBack(alphabet[value % 91]);
                    out.PushBack(alphabet[value / 91]);
                }
            }
            if (bitCount > 0)
            {
                out.PushBack(alphabet[accumulator % 91]);
                if (bitCount > 7 || accumulator > 90)
                {
                    out.PushBack(alphabet[accumulator / 91]);
                }
            }
            return out;
        }

        /// <summary>编码文本字节。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>Base91 文本。</returns>
        [[nodiscard]] static String Encode(StringView text)
        {
            return Encode(text.Data(), text.Length());
        }

        /// <summary>解码 Base91 文本。</summary>
        /// <param name="text">Base91 文本。</param>
        /// <param name="output">输出字节（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Decode(StringView text, Collections::List<Byte>& output,
                                         String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            int map[128];
            for (int i = 0; i < 128; ++i) { map[i] = -1; }
            const StringView alphabet = Alphabet();
            for (SizeType i = 0; i < alphabet.Length(); ++i)
            {
                map[static_cast<unsigned char>(alphabet[i])] = static_cast<int>(i);
            }
            Collections::List<Byte> bytes;
            unsigned int accumulator = 0;
            int bitCount = 0;
            int pending = -1;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(text[i]);
                if (ch >= 128 || map[ch] < 0)
                {
                    if (error != nullptr) { *error = String("invalid base91 character"); }
                    return false;
                }
                if (pending < 0)
                {
                    pending = map[ch];
                    continue;
                }
                const unsigned int value = static_cast<unsigned int>(pending) +
                                           static_cast<unsigned int>(map[ch]) * 91u;
                pending = -1;
                accumulator |= value << bitCount;
                bitCount += (value & 8191u) > 88u ? 13 : 14;
                while (bitCount > 7)
                {
                    bytes.PushBack(static_cast<Byte>(accumulator & 0xFFu));
                    accumulator >>= 8;
                    bitCount -= 8;
                }
            }
            if (pending >= 0)
            {
                accumulator |= static_cast<unsigned int>(pending) << bitCount;
                bitCount += 7;
            }
            while (bitCount > 7)
            {
                bytes.PushBack(static_cast<Byte>(accumulator & 0xFFu));
                accumulator >>= 8;
                bitCount -= 8;
            }
            output = std::move(bytes);
            return true;
        }

        /// <summary>解码为文本字节。</summary>
        /// <param name="text">Base91 文本。</param>
        /// <param name="output">输出文本。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool DecodeText(StringView text, String& output,
                                             String* error = nullptr)
        {
            Collections::List<Byte> bytes;
            if (!Decode(text, bytes, error)) { return false; }
            String result;
            for (Byte value : bytes) { result.PushBack(static_cast<char>(value)); }
            output = std::move(result);
            return true;
        }
    };
}  // namespace ASL::Formats
#endif
