// ============================================================================
//  ASL/Formats/Base58.h
//  Base58 编解码（默认 Bitcoin 字母表，可自定义 58 字符字母表）
//
//    * 大整数按 256→58 / 58→256 转换，前导零字节映射为字母表首字符；
//    * 解码拒绝非法字符，输出失败不修改；字母表必须为 58 个互异 ASCII 字符；
//    * 编码使用调用方提供的工作缓冲，不引入额外分配器或全局状态。
// ============================================================================
#ifndef ASL_FORMATS_BASE58_H
#define ASL_FORMATS_BASE58_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>Base58 编解码器。</summary>
    class Base58 final
    {
    public:
        /// <summary>默认 Bitcoin 字母表。</summary>
        /// <returns>58 字符字母表视图。</returns>
        [[nodiscard]] static StringView DefaultAlphabet()
        {
            return StringView("123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz");
        }

        /// <summary>编码字节序列。</summary>
        /// <param name="data">数据指针。</param>
        /// <param name="length">字节数。</param>
        /// <param name="alphabet">58 字符字母表。</param>
        /// <returns>Base58 文本；字母表非法时返回空串。</returns>
        [[nodiscard]] static String Encode(const void* data, SizeType length,
                                           StringView alphabet = DefaultAlphabet())
        {
            if (!ValidAlphabet(alphabet)) { return String(); }
            const unsigned char* bytes = static_cast<const unsigned char*>(data);
            String out;
            if (length == 0 || bytes == nullptr) { return out; }
            SizeType zeros = 0;
            while (zeros < length && bytes[zeros] == 0)
            {
                out.PushBack(alphabet[0]);
                ++zeros;
            }
            Collections::List<unsigned char> digits;
            for (SizeType i = zeros; i < length; ++i)
            {
                unsigned int carry = bytes[i];
                for (SizeType j = 0; j < digits.Count(); ++j)
                {
                    carry += static_cast<unsigned int>(digits[j]) << 8;
                    digits[j] = static_cast<unsigned char>(carry % 58);
                    carry /= 58;
                }
                while (carry > 0)
                {
                    digits.PushBack(static_cast<unsigned char>(carry % 58));
                    carry /= 58;
                }
            }
            for (SizeType j = digits.Count(); j > 0; --j)
            {
                out.PushBack(alphabet[digits[j - 1]]);
            }
            return out;
        }

        /// <summary>编码字符串的 UTF-8 字节。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="alphabet">字母表。</param>
        /// <returns>Base58 文本。</returns>
        [[nodiscard]] static String Encode(StringView text,
                                           StringView alphabet = DefaultAlphabet())
        {
            return Encode(text.Data(), text.Length(), alphabet);
        }

        /// <summary>解码 Base58 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字节（成功时写入）。</param>
        /// <param name="alphabet">字母表。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Decode(StringView text, Collections::List<Byte>& output,
                                         StringView alphabet = DefaultAlphabet(),
                                         String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (!ValidAlphabet(alphabet))
            {
                if (error != nullptr) { *error = String("invalid base58 alphabet"); }
                return false;
            }
            int map[128];
            for (int i = 0; i < 128; ++i) { map[i] = -1; }
            const SizeType alphabetLength = alphabet.Length();
            for (SizeType i = 0; i < alphabetLength; ++i)
            {
                map[static_cast<unsigned char>(alphabet[i])] = static_cast<int>(i);
            }
            Collections::List<Byte> bytes;
            SizeType zeros = 0;
            while (zeros < text.Length() && text[zeros] == alphabet[0]) { ++zeros; }
            Collections::List<unsigned char> digits;
            for (SizeType i = zeros; i < text.Length(); ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(text[i]);
                if (ch >= 128 || map[ch] < 0)
                {
                    if (error != nullptr) { *error = String("invalid base58 character"); }
                    return false;
                }
                unsigned int carry = static_cast<unsigned int>(map[ch]);
                for (SizeType j = 0; j < digits.Count(); ++j)
                {
                    carry += static_cast<unsigned int>(digits[j]) * 58u;
                    digits[j] = static_cast<unsigned char>(carry & 0xFF);
                    carry >>= 8;
                }
                while (carry > 0)
                {
                    digits.PushBack(static_cast<unsigned char>(carry & 0xFF));
                    carry >>= 8;
                }
            }
            for (SizeType i = 0; i < zeros; ++i) { bytes.PushBack(static_cast<Byte>(0)); }
            for (SizeType j = digits.Count(); j > 0; --j)
            {
                bytes.PushBack(static_cast<Byte>(digits[j - 1]));
            }
            output = std::move(bytes);
            return true;
        }

        /// <summary>解码为文本字节。</summary>
        /// <param name="text">Base58 文本。</param>
        /// <param name="output">输出文本。</param>
        /// <param name="alphabet">字母表。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool DecodeText(StringView text, String& output,
                                             StringView alphabet = DefaultAlphabet(),
                                             String* error = nullptr)
        {
            Collections::List<Byte> bytes;
            if (!Decode(text, bytes, alphabet, error)) { return false; }
            String result;
            for (Byte value : bytes) { result.PushBack(static_cast<char>(value)); }
            output = std::move(result);
            return true;
        }

    private:
        [[nodiscard]] static bool ValidAlphabet(StringView alphabet)
        {
            if (alphabet.Length() != 58) { return false; }
            bool seen[128] = {};
            for (SizeType i = 0; i < 58; ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(alphabet[i]);
                if (ch >= 128 || seen[ch]) { return false; }
                seen[ch] = true;
            }
            return true;
        }
    };
}  // namespace ASL::Formats
#endif
