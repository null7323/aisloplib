// ASL/Cryptography/Base58CheckLite.h
// Base58 编解码与校验工具
#ifndef ASL_CRYPTOGRAPHY_BASE58CHECKLITE_H
#define ASL_CRYPTOGRAPHY_BASE58CHECKLITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>Base58 编解码与校验工具。</summary>
    class Base58CheckLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Base58CheckLite() = delete;
        /// <summary>Base58 字符值。</summary>
        /// <param name="ch">输入字符。</param>
        /// <returns>0..57，非法返回 -1。</returns>
        [[nodiscard]] static int DigitValue(char ch) noexcept
        {
            static const char alphabet[] = "123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz";
            for (SizeType i = 0; i < 58; ++i) { if (alphabet[i] == ch) { return static_cast<int>(i); } }
            return -1;
        }
        /// <summary>FNV-1a 32 位校验和。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>校验和。</returns>
        [[nodiscard]] static UInt32 Checksum32(const UInt8* data, SizeType length) noexcept
        {
            UInt32 hash = 0x811C9DC5u;
            for (SizeType i = 0; i < length; ++i) { hash ^= data[i]; hash *= 0x01000193u; }
            return hash;
        }
        /// <summary>把字节编码为 Base58 文本。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Encode(const UInt8* data, SizeType length, String& output)
        {
            output.Clear();
            if (data == nullptr || length == 0) { return 0; }
            static const char alphabet[] = "123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz";
            UInt8 buffer[64] = {};
            if (length > 32) { return 0; }
            SizeType zeros = 0;
            while (zeros < length && data[zeros] == 0) { ++zeros; }
            SizeType size = 0;
            for (SizeType i = zeros; i < length; ++i)
            {
                UInt32 carry = data[i];
                for (SizeType j = 0; j < size; ++j)
                {
                    carry += static_cast<UInt32>(buffer[j]) << 8;
                    buffer[j] = static_cast<UInt8>(carry % 58u);
                    carry /= 58u;
                }
                while (carry > 0)
                {
                    buffer[size++] = static_cast<UInt8>(carry % 58u);
                    carry /= 58u;
                }
            }
            for (SizeType i = 0; i < zeros; ++i) { output.PushBack('1'); }
            while (size > 0) { output.PushBack(alphabet[buffer[--size]]); }
            return output.Length();
        }
        /// <summary>解码 Base58 文本为字节。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="capacity">容量。</param>
        /// <param name="written">输出字节数。</param>
        /// <returns>合法且容量足够返回 true。</returns>
        static bool Decode(StringView text, UInt8* output, SizeType capacity, SizeType& written)
        {
            written = 0;
            if (text.IsEmpty() || capacity == 0) { return false; }
            SizeType zeros = 0;
            while (zeros < text.Length() && text[zeros] == '1') { ++zeros; }
            UInt8 buffer[64] = {};
            SizeType size = 0;
            for (SizeType i = zeros; i < text.Length(); ++i)
            {
                const int value = DigitValue(text[i]);
                if (value < 0) { return false; }
                UInt32 carry = static_cast<UInt32>(value);
                for (SizeType j = 0; j < size; ++j)
                {
                    carry += static_cast<UInt32>(buffer[j]) * 58u;
                    buffer[j] = static_cast<UInt8>(carry & 0xFFu);
                    carry >>= 8;
                }
                while (carry > 0)
                {
                    if (size >= sizeof(buffer)) { return false; }
                    buffer[size++] = static_cast<UInt8>(carry & 0xFFu);
                    carry >>= 8;
                }
            }
            if (zeros + size > capacity) { return false; }
            for (SizeType i = 0; i < zeros; ++i) { output[written++] = 0; }
            while (size > 0) { output[written++] = buffer[--size]; }
            return true;
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_BASE58CHECKLITE_H
