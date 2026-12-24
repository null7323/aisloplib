// ============================================================================
//  ASL/Formats/Base32.h
//  RFC 4648 Base32 编解码
//
//    * 字母表 A-Z2-7，编码可选是否补 '=' 到 8 字符倍数；
//    * 解码忽略 ASCII 空白、接受小写字母与无填充输入；
//    * 拒绝非法字符、错位/多余填充与非零尾随位；失败不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_BASE32_H
#define ASL_FORMATS_BASE32_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>Base32 编解码器。</summary>
    class Base32 final
    {
    public:
        /// <summary>编码字节数据。</summary>
        /// <param name="data">数据指针。</param>
        /// <param name="length">字节数。</param>
        /// <param name="padding">是否补 '=' 到 8 的倍数。</param>
        /// <returns>Base32 文本。</returns>
        [[nodiscard]] static String Encode(const void* data, SizeType length,
                                           bool padding = true)
        {
            static const char* alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";
            const unsigned char* bytes = static_cast<const unsigned char*>(data);
            String out;
            unsigned int buffer = 0;
            int bits = 0;
            for (SizeType i = 0; i < length && bytes != nullptr; ++i)
            {
                buffer = (buffer << 8) | bytes[i];
                bits += 8;
                while (bits >= 5)
                {
                    out.PushBack(alphabet[(buffer >> (bits - 5)) & 31]);
                    bits -= 5;
                }
            }
            if (bits > 0)
            {
                out.PushBack(alphabet[(buffer << (5 - bits)) & 31]);
            }
            if (padding)
            {
                while (out.Length() % 8 != 0) { out.PushBack('='); }
            }
            return out;
        }

        /// <summary>编码字符串的 UTF-8 字节。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="padding">是否补齐。</param>
        /// <returns>Base32 文本。</returns>
        [[nodiscard]] static String Encode(StringView text, bool padding = true)
        {
            return Encode(text.Data(), text.Length(), padding);
        }

        /// <summary>解码 Base32 文本。</summary>
        /// <param name="text">Base32 文本。</param>
        /// <param name="output">解码字节（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Decode(StringView text, Collections::List<Byte>& output,
                                         String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Collections::List<Byte> bytes;
            unsigned int buffer = 0;
            int bits = 0;
            SizeType symbols = 0;
            SizeType padding = 0;
            SizeType expectedPadding = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') { continue; }
                if (ch == '=')
                {
                    if (symbols == 0)
                    {
                        if (error != nullptr) { *error = String("misplaced padding"); }
                        return false;
                    }
                    if (padding == 0)
                    {
                        const SizeType remainder = symbols % 8;
                        if (remainder != 2 && remainder != 4 && remainder != 5 &&
                            remainder != 7)
                        {
                            if (error != nullptr) { *error = String("misplaced padding"); }
                            return false;
                        }
                        expectedPadding = 8 - remainder;
                    }
                    ++padding;
                    if (padding > expectedPadding)
                    {
                        if (error != nullptr) { *error = String("too much padding"); }
                        return false;
                    }
                    continue;
                }
                if (padding != 0)
                {
                    if (error != nullptr) { *error = String("data after padding"); }
                    return false;
                }
                int value = -1;
                if (ch >= 'A' && ch <= 'Z') { value = ch - 'A'; }
                else if (ch >= 'a' && ch <= 'z') { value = ch - 'a'; }
                else if (ch >= '2' && ch <= '7') { value = 26 + (ch - '2'); }
                if (value < 0)
                {
                    if (error != nullptr) { *error = String("invalid base32 character"); }
                    return false;
                }
                ++symbols;
                buffer = (buffer << 5) | static_cast<unsigned int>(value);
                bits += 5;
                if (bits >= 8)
                {
                    bytes.PushBack(static_cast<Byte>((buffer >> (bits - 8)) & 0xFF));
                    bits -= 8;
                }
            }
            if (padding != 0 && padding != expectedPadding)
            {
                if (error != nullptr) { *error = String("invalid padding length"); }
                return false;
            }
            if (bits >= 5 || (buffer & ((1u << bits) - 1u)) != 0)
            {
                if (error != nullptr) { *error = String("non-zero trailing bits"); }
                return false;
            }
            // 无填充时尾部符号数必须是合法余数（1..7 且不是 1/3/6 个剩余位组合）
            const SizeType remainder = symbols % 8;
            if (padding == 0 && (remainder == 1 || remainder == 3 || remainder == 6))
            {
                if (error != nullptr) { *error = String("invalid base32 length"); }
                return false;
            }
            output = std::move(bytes);
            return true;
        }

        /// <summary>解码为文本（UTF-8 字节）。</summary>
        /// <param name="text">Base32 文本。</param>
        /// <param name="output">解码文本。</param>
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
