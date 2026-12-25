// ASL/Cryptography/Base32Kernels.h
// RFC 4648 Base32 编解码内核
#ifndef ASL_CRYPTOGRAPHY_BASE32KERNELS_H
#define ASL_CRYPTOGRAPHY_BASE32KERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>RFC 4648 Base32 编解码内核工具。</summary>
    class Base32Kernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Base32Kernels() = delete;
        /// <summary>计算 Base32 编码长度。</summary>
        /// <param name="length">输入字节数。</param>
        /// <param name="padded">是否含 '=' 填充。</param>
        /// <returns>输出字符数。</returns>
        [[nodiscard]] static SizeType EncodedSize(SizeType length, bool padded = true) noexcept
        {
            static const SizeType tail[5] = {0, 2, 4, 5, 7};
            SizeType chars = (length / 5) * 8 + tail[length % 5];
            if (padded && (chars % 8) != 0) { chars += 8 - (chars % 8); }
            return chars;
        }
        /// <summary>Base32 编码。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出缓冲区（不写结尾零）。</param>
        /// <param name="capacity">输出容量。</param>
        /// <param name="padded">是否补齐 '='。</param>
        /// <returns>写入字符数；容量不足返回 0。</returns>
        static SizeType Encode(const UInt8* data, SizeType length, char* output,
                               SizeType capacity, bool padded = true) noexcept
        {
            const SizeType needed = EncodedSize(length, padded);
            if ((length > 0 && data == nullptr) || output == nullptr || capacity < needed) { return 0; }
            static const char table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";
            SizeType written = 0;
            UInt32 buffer = 0, bits = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                buffer = (buffer << 8) | data[i];
                bits += 8;
                while (bits >= 5)
                {
                    bits -= 5;
                    output[written++] = table[(buffer >> bits) & 31u];
                }
            }
            if (bits > 0) { output[written++] = table[(buffer << (5u - bits)) & 31u]; }
            if (padded)
            {
                while ((written % 8u) != 0u) { output[written++] = '='; }
            }
            return written;
        }
        /// <summary>Base32 解码（大小写不敏感，支持填充）。</summary>
        /// <param name="text">编码文本。</param>
        /// <param name="length">字符数。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <param name="capacity">输出容量。</param>
        /// <param name="written">输出字节数（失败清零）。</param>
        /// <returns>合法且容量足够返回 true。</returns>
        [[nodiscard]] static bool Decode(const char* text, SizeType length, UInt8* output,
                                         SizeType capacity, SizeType& written) noexcept
        {
            written = 0;
            if (text == nullptr) { return false; }
            SizeType padding = 0;
            SizeType valid = 0;
            UInt32 buffer = 0, bits = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                const char ch = text[i];
                if (ch == '=')
                {
                    ++padding;
                    continue;
                }
                if (padding > 0) { return false; }
                const int value = Sextet(ch);
                if (value < 0) { return false; }
                ++valid;
                buffer = (buffer << 5) | static_cast<UInt32>(value);
                bits += 5;
                if (bits >= 8)
                {
                    bits -= 8;
                    if (written >= capacity) { written = 0; return false; }
                    output[written++] = static_cast<UInt8>((buffer >> bits) & 0xFFu);
                }
            }
            if (bits >= 5 || (valid % 8u) == 1u || (valid % 8u) == 3u || (valid % 8u) == 6u)
            {
                written = 0;
                return false;
            }
            if (padding > 0 && ((valid + padding) % 8u) != 0u) { written = 0; return false; }
            return true;
        }
        /// <summary>判断字符是否为 Base32 字母表字符（含填充）。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsBase32Char(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                   (ch >= '2' && ch <= '7') || ch == '=';
        }
        /// <summary>校验 Base32 文本格式与填充。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="length">字符数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool Validate(const char* text, SizeType length) noexcept
        {
            UInt8 buffer[64] = {};
            SizeType written = 0;
            if (length == 0) { return text != nullptr; }
            if (text == nullptr) { return false; }
            UInt8* dynamic = length / 8 * 5 + 8 > 64 ? new UInt8[length] : buffer;
            const bool ok = Decode(text, length, dynamic, length, written);
            if (dynamic != buffer) { delete[] dynamic; }
            return ok;
        }
    private:
        /// <summary>Base32 字符转 5 位数值。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>0-31；非法返回 -1。</returns>
        [[nodiscard]] static int Sextet(char ch) noexcept
        {
            if (ch >= 'A' && ch <= 'Z') { return ch - 'A'; }
            if (ch >= 'a' && ch <= 'z') { return ch - 'a'; }
            if (ch >= '2' && ch <= '7') { return ch - '2' + 26; }
            return -1;
        }

        public:
        /// <summary>Murmur3 64 位雪崩混合（无分支、无随机访问）。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>混合后的 64 位值。</returns>
        [[nodiscard]] static UInt64 Mix64(UInt64 value) noexcept
        {
            value ^= value >> 33;
            value *= 0xFF51AFD7ED558CCDull;
            value ^= value >> 33;
            value *= 0xC4CEB9FE1A85EC53ull;
            return value ^ (value >> 33);
        }

        /// <summary>32 位整数扩位混合（低位分辨率友好）。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>混合后的 64 位值。</returns>
        [[nodiscard]] static UInt64 Mix32(UInt32 value) noexcept
        {
            UInt64 v = static_cast<UInt64>(value) * 0x9E3779B97F4A7C15ull;
            v = (v ^ (v >> 30)) * 0xBF58476D1CE4E5B9ull;
            return v ^ (v >> 27);
        }

        /// <summary>顺序敏感哈希组合（黄金比例混合）。</summary>
        /// <param name="seed">已有哈希。</param>
        /// <param name="value">待混入的值。</param>
        /// <returns>组合后的哈希。</returns>
        [[nodiscard]] static UInt64 CombineHash(UInt64 seed, UInt64 value) noexcept
        {
            return Mix64(seed ^ (value + 0x9E3779B97F4A7C15ull + (seed << 6) + (seed >> 2)));
        }

        /// <summary>短字节序列快速非密码学指纹（FNV-1a + 末尾雪崩）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="seed">可选种子。</param>
        /// <returns>64 位指纹；空输入返回种子混合值。</returns>
        [[nodiscard]] static UInt64 HashBytesLite(const UInt8* data, SizeType length, UInt64 seed = 0) noexcept
        {
            UInt64 hash = seed == 0 ? 0xCBF29CE484222325ull : seed;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    hash = (hash ^ static_cast<UInt64>(data[i])) * 0x100000001B3ull;
                }
            }
            return Mix64(hash);
        }

        /// <summary>以空字符结尾字符串的快速指纹。</summary>
        /// <param name="text">输入 C 字符串，可为 nullptr。</param>
        /// <returns>64 位指纹。</returns>
        [[nodiscard]] static UInt64 HashStringLite(const char* text) noexcept
        {
            if (text == nullptr) { return Mix64(0xCBF29CE484222325ull); }
            UInt64 hash = 0xCBF29CE484222325ull;
            for (const char* cursor = text; *cursor != '\0'; ++cursor)
            {
                hash = (hash ^ static_cast<UInt64>(static_cast<unsigned char>(*cursor))) * 0x100000001B3ull;
            }
            return Mix64(hash);
        }

    };
}
#endif  // ASL_CRYPTOGRAPHY_BASE32KERNELS_H
