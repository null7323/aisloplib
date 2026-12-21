// ============================================================================
//  ASL/Net/Base64UrlFast.h
//  URL 安全无填充 Base64：'-'/'_' 字母表、严格尾位校验与容量预检
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  JWT、URL 参数与内容寻址令牌使用不带 '=' 填充的 URL 安全 Base64
//  （'+'→'-'、'/'→'_'）。通用 Base64 编解码会拒绝或产生不安全的 URL 字符；
//  本文件用 64 项字符表与 256 项反查表实现无填充编解码，并严格拒绝
//  非法字符与末字符未使用的非零尾位。
// ============================================================================
#ifndef ASL_NET_BASE64URLFAST_H
#define ASL_NET_BASE64URLFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>URL 安全无填充 Base64 编解码工具。</summary>
    class Base64UrlFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Base64UrlFast() = delete;

        /// <summary>计算无填充编码后的字符数。</summary>
        /// <param name="byteCount">原始字节数。</param>
        /// <returns>Base64Url 字符数；0 字节返回 0。</returns>
        [[nodiscard]] static SizeType EncodedLength(SizeType byteCount) noexcept
        {
            return (byteCount * 4 + 2) / 3;
        }

        /// <summary>计算合法文本解码后的精确字节数。</summary>
        /// <param name="text">Base64Url 文本。</param>
        /// <returns>字节数；长度模 4 为 1 或含非法字符返回 0。</returns>
        [[nodiscard]] static SizeType DecodedLength(StringView text) noexcept
        {
            const SizeType n = text.Length();
            const SizeType rem = n % 4;
            if (rem == 1) { return 0; }
            for (SizeType i = 0; i < n; ++i)
            {
                if (ReverseTable()[static_cast<unsigned char>(text[i])] == 255u)
                {
                    return 0;
                }
            }
            if (rem == 2 &&
                (ReverseTable()[static_cast<unsigned char>(text[n - 1])] & 0x0Fu) != 0)
            {
                return 0;
            }
            if (rem == 3 &&
                (ReverseTable()[static_cast<unsigned char>(text[n - 1])] & 0x03u) != 0)
            {
                return 0;
            }
            return (n / 4) * 3 + (rem == 2 ? 1 : (rem == 3 ? 2 : 0));
        }

        /// <summary>编码字节串为 URL 安全无填充 Base64。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字符数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType Encode(const UInt8* data, SizeType length,
                                               String& output)
        {
            output.Clear();
            if (data == nullptr || length == 0) { return 0; }
            static const char* alphabet =
                "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
            output.Reserve(EncodedLength(length));
            SizeType i = 0;
            while (i + 3 <= length)
            {
                const UInt32 value = (static_cast<UInt32>(data[i]) << 16) |
                                     (static_cast<UInt32>(data[i + 1]) << 8) |
                                     static_cast<UInt32>(data[i + 2]);
                output.PushBack(alphabet[(value >> 18) & 63u]);
                output.PushBack(alphabet[(value >> 12) & 63u]);
                output.PushBack(alphabet[(value >> 6) & 63u]);
                output.PushBack(alphabet[value & 63u]);
                i += 3;
            }
            const SizeType remainder = length - i;
            if (remainder == 1)
            {
                const UInt32 value = static_cast<UInt32>(data[i]) << 16;
                output.PushBack(alphabet[(value >> 18) & 63u]);
                output.PushBack(alphabet[(value >> 12) & 63u]);
            }
            else if (remainder == 2)
            {
                const UInt32 value = (static_cast<UInt32>(data[i]) << 16) |
                                     (static_cast<UInt32>(data[i + 1]) << 8);
                output.PushBack(alphabet[(value >> 18) & 63u]);
                output.PushBack(alphabet[(value >> 12) & 63u]);
                output.PushBack(alphabet[(value >> 6) & 63u]);
            }
            return output.Length();
        }

        /// <summary>解码 URL 安全无填充 Base64。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字节缓冲。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>写出字节数；非法字符、尾位非零或容量不足返回 0 且不写缓冲。</returns>
        [[nodiscard]] static SizeType Decode(StringView text, UInt8* output,
                                               SizeType capacity) noexcept
        {
            if (output == nullptr) { return 0; }
            const SizeType decoded = DecodedLength(text);
            if (decoded == 0 || decoded > capacity) { return 0; }
            const UInt8* table = ReverseTable();
            SizeType written = 0;
            SizeType i = 0;
            const SizeType fullGroups = (text.Length() / 4) * 4;
            while (i < fullGroups)
            {
                const UInt32 a = table[static_cast<unsigned char>(text[i])];
                const UInt32 b = table[static_cast<unsigned char>(text[i + 1])];
                const UInt32 c = table[static_cast<unsigned char>(text[i + 2])];
                const UInt32 d = table[static_cast<unsigned char>(text[i + 3])];
                const UInt32 value = (a << 18) | (b << 12) | (c << 6) | d;
                output[written++] = static_cast<UInt8>(value >> 16);
                output[written++] = static_cast<UInt8>((value >> 8) & 0xFFu);
                output[written++] = static_cast<UInt8>(value & 0xFFu);
                i += 4;
            }
            const SizeType rem = text.Length() - i;
            if (rem == 2)
            {
                const UInt32 a = table[static_cast<unsigned char>(text[i])];
                const UInt32 b = table[static_cast<unsigned char>(text[i + 1])];
                output[written++] = static_cast<UInt8>((a << 2) | (b >> 4));
            }
            else if (rem == 3)
            {
                const UInt32 a = table[static_cast<unsigned char>(text[i])];
                const UInt32 b = table[static_cast<unsigned char>(text[i + 1])];
                const UInt32 c = table[static_cast<unsigned char>(text[i + 2])];
                output[written++] = static_cast<UInt8>((a << 2) | (b >> 4));
                output[written++] = static_cast<UInt8>(((b & 0x0Fu) << 4) | (c >> 2));
            }
            return written;
        }

    private:
        [[nodiscard]] static const UInt8* ReverseTable() noexcept
        {
            struct TableData
            {
                UInt8 values[256];
                TableData()
                {
                    for (SizeType i = 0; i < 256; ++i) { values[i] = 255u; }
                    const char* alphabet =
                        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
                    for (UInt32 i = 0; i < 64; ++i)
                    {
                        values[static_cast<unsigned char>(alphabet[i])] =
                            static_cast<UInt8>(i);
                    }
                }
            };
            static const TableData table;
            return table.values;
        }
    };
}  // namespace ASL::Net

#endif  // ASL_NET_BASE64URLFAST_H
