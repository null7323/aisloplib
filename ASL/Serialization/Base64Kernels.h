// ASL/Serialization/Base64Kernels.h
// Base64 编解码内核
#ifndef ASL_SERIALIZATION_BASE64KERNELS_H
#define ASL_SERIALIZATION_BASE64KERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>Base64 编解码内核工具。</summary>
    class Base64Kernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Base64Kernels() = delete;
        /// <summary>计算 Base64 编码输出长度（含或不含填充）。</summary>
        /// <param name="length">输入字节数。</param>
        /// <param name="padded">是否包含 '=' 填充。</param>
        /// <returns>输出字符数。</returns>
        [[nodiscard]] static SizeType EncodedSize(SizeType length, bool padded = true) noexcept
        {
            const SizeType full = length / 3;
            const SizeType rest = length % 3;
            if (padded) { return (length + 2) / 3 * 4; }
            return full * 4 + (rest == 1 ? 2 : rest == 2 ? 3 : 0);
        }
        /// <summary>Base64 编码字节缓冲区。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出缓冲区（不写结尾零）。</param>
        /// <param name="capacity">输出容量。</param>
        /// <param name="padded">是否输出 '=' 填充。</param>
        /// <returns>写入字符数；容量不足返回 0。</returns>
        static SizeType Encode(const UInt8* data, SizeType length, char* output,
                               SizeType capacity, bool padded = true) noexcept
        {
            const SizeType needed = EncodedSize(length, padded);
            if ((length > 0 && data == nullptr) || output == nullptr || capacity < needed) { return 0; }
            static const char table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
            SizeType written = 0;
            SizeType i = 0;
            while (i + 3 <= length)
            {
                const UInt32 block = (static_cast<UInt32>(data[i]) << 16) |
                                     (static_cast<UInt32>(data[i + 1]) << 8) |
                                     static_cast<UInt32>(data[i + 2]);
                output[written++] = table[(block >> 18) & 63u];
                output[written++] = table[(block >> 12) & 63u];
                output[written++] = table[(block >> 6) & 63u];
                output[written++] = table[block & 63u];
                i += 3;
            }
            const SizeType rest = length - i;
            if (rest == 1)
            {
                const UInt32 block = static_cast<UInt32>(data[i]) << 16;
                output[written++] = table[(block >> 18) & 63u];
                output[written++] = table[(block >> 12) & 63u];
                if (padded) { output[written++] = '='; output[written++] = '='; }
            }
            else if (rest == 2)
            {
                const UInt32 block = (static_cast<UInt32>(data[i]) << 16) |
                                     (static_cast<UInt32>(data[i + 1]) << 8);
                output[written++] = table[(block >> 18) & 63u];
                output[written++] = table[(block >> 12) & 63u];
                output[written++] = table[(block >> 6) & 63u];
                if (padded) { output[written++] = '='; }
            }
            return written;
        }
        /// <summary>Base64 解码为字节缓冲区。</summary>
        /// <param name="text">Base64 文本。</param>
        /// <param name="length">字符数。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <param name="capacity">输出容量。</param>
        /// <param name="written">输出字节数（失败清零）。</param>
        /// <returns>合法且容量足够返回 true。</returns>
        [[nodiscard]] static bool Decode(const char* text, SizeType length,
                                         UInt8* output, SizeType capacity,
                                         SizeType& written) noexcept
        {
            written = 0;
            if (text == nullptr) { return false; }
            UInt32 buffer = 0;
            UInt32 bits = 0;
            SizeType valid = 0, padding = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                const char ch = text[i];
                if (ch == '=')
                {
                    ++padding;
                    if (padding > 2) { return false; }
                    continue;
                }
                if (padding > 0) { return false; }
                const int value = Sextet(ch);
                if (value < 0) { return false; }
                ++valid;
                buffer = (buffer << 6) | static_cast<UInt32>(value);
                bits += 6;
                if (bits >= 8)
                {
                    bits -= 8;
                    if (written >= capacity) { written = 0; return false; }
                    output[written++] = static_cast<UInt8>((buffer >> bits) & 0xFFu);
                }
            }
            if (bits >= 6) { written = 0; return false; }
            if (padding > 0 && ((valid + padding) % 4u) != 0u) { written = 0; return false; }
            if (padding == 0 && (valid % 4u) == 1u) { written = 0; return false; }
            return true;
        }
    private:
        /// <summary>Base64 字符转 6 位数值。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>0-63；非法返回 -1。</returns>
        [[nodiscard]] static int Sextet(char ch) noexcept
        {
            if (ch >= 'A' && ch <= 'Z') { return ch - 'A'; }
            if (ch >= 'a' && ch <= 'z') { return ch - 'a' + 26; }
            if (ch >= '0' && ch <= '9') { return ch - '0' + 52; }
            if (ch == '+') { return 62; }
            if (ch == '/') { return 63; }
            return -1;
        }
    };
}
#endif  // ASL_SERIALIZATION_BASE64KERNELS_H
