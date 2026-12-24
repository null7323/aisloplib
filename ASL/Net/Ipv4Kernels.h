// ASL/Net/Ipv4Kernels.h
// IPv4 地址解析与分类内核
#ifndef ASL_NET_IPV4KERNELS_H
#define ASL_NET_IPV4KERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>IPv4 地址解析与分类内核工具。</summary>
    class Ipv4Kernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Ipv4Kernels() = delete;
        /// <summary>解析点分十进制 IPv4 地址。</summary>
        /// <param name="text">地址文本。</param>
        /// <param name="value">输出主机序 32 位地址。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, UInt32& value) noexcept
        {
            value = 0;
            if (text.IsEmpty()) { return false; }
            UInt32 result = 0;
            SizeType parts = 0, index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const SizeType start = index;
                UInt32 octet = 0;
                while (index < text.Length() && text[index] != '.')
                {
                    const char ch = text[index];
                    if (ch < '0' || ch > '9') { return false; }
                    octet = octet * 10u + static_cast<UInt32>(ch - '0');
                    ++index;
                    if (octet > 255u || index - start > 3) { return false; }
                }
                if (index == start || ++parts > 4) { return false; }
                result = (result << 8) | octet;
                if (index < text.Length())
                {
                    ++index;
                    if (index == text.Length()) { return false; }
                }
            }
            if (parts != 4) { return false; }
            value = result;
            return true;
        }
        /// <summary>把 IPv4 地址格式化为点分十进制。</summary>
        /// <param name="value">主机序地址。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Format(UInt32 value, String& output)
        {
            output.Clear();
            for (int shift = 24; shift >= 0; shift -= 8)
            {
                if (shift < 24) { output.PushBack('.'); }
                UInt32 octet = (value >> shift) & 0xFFu;
                char digits[3] = {};
                SizeType count = 0;
                do { digits[count++] = static_cast<char>('0' + octet % 10u); octet /= 10u; }
                while (octet != 0 && count < 3);
                while (count > 0) { output.PushBack(digits[--count]); }
            }
            return output.Length();
        }
        /// <summary>判断是否为私有地址（10/8、172.16/12、192.168/16）。</summary>
        /// <param name="value">主机序地址。</param>
        /// <returns>私有地址返回 true。</returns>
        [[nodiscard]] static bool IsPrivate(UInt32 value) noexcept
        {
            const UInt32 first = (value >> 24) & 0xFFu;
            const UInt32 second = (value >> 16) & 0xFFu;
            if (first == 10u) { return true; }
            if (first == 172u && second >= 16u && second <= 31u) { return true; }
            if (first == 192u && second == 168u) { return true; }
            return false;
        }
        /// <summary>判断是否为环回地址（127/8）。</summary>
        /// <param name="value">主机序地址。</param>
        /// <returns>环回地址返回 true。</returns>
        [[nodiscard]] static bool IsLoopback(UInt32 value) noexcept
        {
            return ((value >> 24) & 0xFFu) == 127u;
        }
        /// <summary>按前缀长度屏蔽地址主机位。</summary>
        /// <param name="value">主机序地址。</param>
        /// <param name="prefix">前缀长度（0-32）。</param>
        /// <returns>网络地址。</returns>
        [[nodiscard]] static UInt32 Mask(UInt32 value, UInt8 prefix) noexcept
        {
            if (prefix == 0) { return 0; }
            if (prefix >= 32) { return value; }
            return value & (0xFFFFFFFFu << (32u - prefix));
        }
    };
}
#endif  // ASL_NET_IPV4KERNELS_H
