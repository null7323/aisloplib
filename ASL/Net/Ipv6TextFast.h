// ============================================================================
//  ASL/Net/Ipv6TextFast.h
//  IPv6 文本解析快速路径：压缩 ::、IPv4 尾部映射与 128 位前缀比较
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  网络配置、访问日志与 ACL 需要把 2001:db8::1、::ffff:192.0.2.1 等文本
//  转成 16 字节地址。通用 inet_pton 依赖平台且调用频繁；本文件在单遍
//  扫描中解析十六进制分组、记录 :: 压缩位置并支持 IPv4 嵌入尾部，所有
//  校验通过后才写入输出，失败不污染调用方缓冲，另提供前缀位比较。
// ============================================================================
#ifndef ASL_NET_IPV6TEXTFAST_H
#define ASL_NET_IPV6TEXTFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>IPv6 文本解析与前缀比较工具。</summary>
    class Ipv6TextFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Ipv6TextFast() = delete;

        /// <summary>把 IPv6 文本解析为 16 字节大端地址。</summary>
        /// <param name="text">IPv6 文本，支持 :: 压缩与内嵌 IPv4 尾部。</param>
        /// <param name="output">长度至少 16 字节的输出缓冲，失败时保持不变。</param>
        /// <returns>解析成功返回 true；格式非法返回 false。</returns>
        [[nodiscard]] static bool Parse(StringView text, UInt8* output) noexcept
        {
            if (output == nullptr || text.IsEmpty()) { return false; }
            const SizeType length = text.Length();
            UInt16 groups[8] = {};
            SizeType groupCount = 0;
            bool compressed = false;
            SizeType compressedIndex = 0;
            SizeType pos = 0;
            if (text[0] == ':')
            {
                if (length < 2 || text[1] != ':') { return false; }
                compressed = true;
                compressedIndex = 0;
                pos = 2;
            }
            while (pos < length)
            {
                if (groupCount >= 8) { return false; }
                const SizeType start = pos;
                UInt32 value = 0;
                SizeType digits = 0;
                while (pos < length)
                {
                    const int digit = HexValue(text[pos]);
                    if (digit < 0) { break; }
                    value = (value << 4) | static_cast<UInt32>(digit);
                    ++digits;
                    ++pos;
                    if (digits > 4) { return false; }
                }
                if (pos < length && text[pos] == '.')
                {
                    if (digits == 0 || groupCount + 2 > 8) { return false; }
                    UInt16 high = 0;
                    UInt16 low = 0;
                    if (!ParseIpv4Tail(text, start, high, low)) { return false; }
                    groups[groupCount++] = high;
                    groups[groupCount++] = low;
                    pos = length;
                    break;
                }
                if (digits == 0) { return false; }
                groups[groupCount++] = static_cast<UInt16>(value);
                if (pos == length) { break; }
                if (text[pos] != ':') { return false; }
                ++pos;
                if (pos < length && text[pos] == ':')
                {
                    if (compressed) { return false; }
                    compressed = true;
                    compressedIndex = groupCount;
                    ++pos;
                    if (pos == length) { break; }
                }
                else if (pos == length)
                {
                    return false;
                }
            }
            if (compressed)
            {
                const SizeType zeros = 8 - groupCount;
                if (zeros == 0) { return false; }
                for (SizeType i = groupCount; i > compressedIndex; --i)
                {
                    groups[i - 1 + zeros] = groups[i - 1];
                }
                for (SizeType i = compressedIndex; i < compressedIndex + zeros; ++i)
                {
                    groups[i] = 0;
                }
                groupCount = 8;
            }
            else if (groupCount != 8)
            {
                return false;
            }
            for (SizeType i = 0; i < 8; ++i)
            {
                output[i * 2] = static_cast<UInt8>(groups[i] >> 8);
                output[i * 2 + 1] = static_cast<UInt8>(groups[i] & 0xFFu);
            }
            return true;
        }

        /// <summary>判断文本是否为合法 IPv6 地址。</summary>
        /// <param name="text">IPv6 文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView text) noexcept
        {
            UInt8 address[16] = {};
            return Parse(text, address);
        }

        /// <summary>比较两个 128 位地址的前 bits 位是否相同。</summary>
        /// <param name="left">左地址 16 字节。</param>
        /// <param name="right">右地址 16 字节。</param>
        /// <param name="bits">比较的前缀位数，超过 128 按 128 处理。</param>
        /// <returns>前缀相同返回 true；空指针返回 false。</returns>
        [[nodiscard]] static bool PrefixEqual(const UInt8* left, const UInt8* right,
                                               UInt32 bits) noexcept
        {
            if (left == nullptr || right == nullptr) { return false; }
            if (bits > 128) { bits = 128; }
            const SizeType fullBytes = bits / 8;
            for (SizeType i = 0; i < fullBytes; ++i)
            {
                if (left[i] != right[i]) { return false; }
            }
            const UInt32 remaining = bits % 8;
            if (remaining != 0)
            {
                const UInt8 mask = static_cast<UInt8>(0xFFu << (8u - remaining));
                if (((left[fullBytes] ^ right[fullBytes]) & mask) != 0)
                {
                    return false;
                }
            }
            return true;
        }

    private:
        [[nodiscard]] static int HexValue(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }

        [[nodiscard]] static bool ParseIpv4Tail(StringView text, SizeType start,
                                                  UInt16& high,
                                                  UInt16& low) noexcept
        {
            UInt32 octets[4] = {};
            const SizeType length = text.Length();
            SizeType pos = start;
            for (SizeType index = 0; index < 4; ++index)
            {
                if (pos >= length || text[pos] < '0' || text[pos] > '9')
                {
                    return false;
                }
                UInt32 value = 0;
                SizeType digits = 0;
                while (pos < length && text[pos] >= '0' && text[pos] <= '9')
                {
                    value = value * 10u + static_cast<UInt32>(text[pos] - '0');
                    ++digits;
                    ++pos;
                    if (digits > 3 || value > 255u) { return false; }
                }
                octets[index] = value;
                if (index < 3)
                {
                    if (pos >= length || text[pos] != '.') { return false; }
                    ++pos;
                }
                else if (pos != length)
                {
                    return false;
                }
            }
            high = static_cast<UInt16>((octets[0] << 8) | octets[1]);
            low = static_cast<UInt16>((octets[2] << 8) | octets[3]);
            return true;
        }
    };
}  // namespace ASL::Net

#endif  // ASL_NET_IPV6TEXTFAST_H
