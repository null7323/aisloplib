// ASL/Net/Ipv4SubnetInfo.h
// IPv4 地址与子网计算工具
#ifndef ASL_NET_IPV4SUBNETINFO_H
#define ASL_NET_IPV4SUBNETINFO_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
namespace ASL::Net
{
    /// <summary>IPv4 地址与子网计算工具。</summary>
    class Ipv4SubnetInfo final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        Ipv4SubnetInfo() = delete;

        /// <summary>解析点分十进制 IPv4 地址。</summary>
        /// <param name="text">点分十进制文本。</param>
        /// <param name="address">输出的网络字节序主机整数值。</param>
        /// <returns>解析成功返回 true，否则 false。</returns>
        [[nodiscard]] static bool ParseAddress(StringView text, UInt32& address) noexcept
        {
            address = 0;
            if (text.IsEmpty() || text.Length() > 15) { return false; }
            UInt32 result = 0;
            SizeType part = 0;
            SizeType digits = 0;
            UInt32 value = 0;
            for (SizeType i = 0; i <= text.Length(); ++i)
            {
                const char ch = i == text.Length() ? '.' : text[i];
                if (ch >= '0' && ch <= '9')
                {
                    if (digits >= 3) { return false; }
                    if (digits == 1 && value == 0) { return false; }
                    value = value * 10 + static_cast<UInt32>(ch - '0');
                    ++digits;
                    continue;
                }
                if (ch != '.' || digits == 0 || value > 255) { return false; }
                result = (result << 8) | value;
                ++part;
                if (part > 4 || (i == text.Length() && part != 4)) { return false; }
                value = 0;
                digits = 0;
            }
            address = result;
            return true;
        }

        /// <summary>将 CIDR 前缀长度转换为 IPv4 子网掩码。</summary>
        /// <param name="prefix">前缀长度（0-32）。</param>
        /// <returns>掩码整数；前缀非法返回 0。</returns>
        [[nodiscard]] static UInt32 PrefixToMask(Int32 prefix) noexcept
        {
            if (prefix < 0 || prefix > 32) { return 0; }
            return prefix == 0 ? 0u : (0xFFFFFFFFu << (32 - prefix));
        }

        /// <summary>计算地址所属子网的网络地址。</summary>
        /// <param name="address">IPv4 地址整数。</param>
        /// <param name="prefix">CIDR 前缀长度。</param>
        /// <returns>网络地址整数。</returns>
        [[nodiscard]] static UInt32 NetworkAddress(UInt32 address, Int32 prefix) noexcept
        {
            return address & PrefixToMask(prefix);
        }

        /// <summary>计算地址所属子网的广播地址。</summary>
        /// <param name="address">IPv4 地址整数。</param>
        /// <param name="prefix">CIDR 前缀长度。</param>
        /// <returns>广播地址整数。</returns>
        [[nodiscard]] static UInt32 BroadcastAddress(UInt32 address, Int32 prefix) noexcept
        {
            return NetworkAddress(address, prefix) | ~PrefixToMask(prefix);
        }

        /// <summary>将 IPv4 整数格式化为点分十进制文本。</summary>
        /// <param name="address">IPv4 地址整数。</param>
        /// <returns>点分十进制文本。</returns>
        [[nodiscard]] static String ToText(UInt32 address) noexcept
        {
            char buf[16];
            SizeType n = 0;
            for (Int32 shift = 24; shift >= 0; shift -= 8)
            {
                UInt32 v = (address >> shift) & 0xFFu;
                if (v >= 100) { buf[n++] = static_cast<char>('0' + v / 100); v %= 100; }
                if (v >= 10) { buf[n++] = static_cast<char>('0' + v / 10); v %= 10; }
                buf[n++] = static_cast<char>('0' + v);
                if (shift > 0) { buf[n++] = '.'; }
            }
            return String(buf, n);
        }

        /// <summary>判断地址是否落在指定 CIDR 子网内。</summary>
        /// <param name="network">子网内任意地址。</param>
        /// <param name="prefix">CIDR 前缀长度。</param>
        /// <param name="address">待判定地址。</param>
        /// <returns>属于该子网返回 true。</returns>
        [[nodiscard]] static bool Contains(UInt32 network, Int32 prefix, UInt32 address) noexcept
        {
            const UInt32 mask = PrefixToMask(prefix);
            return (address & mask) == (network & mask);
        }

    };
}
#endif  // ASL_NET_IPV4SUBNETINFO_H
