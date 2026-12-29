// ASL/Net/Ipv4HostRange.h
// IPv4 子网可用主机范围工具
#ifndef ASL_NET_IPV4HOSTRANGE_H
#define ASL_NET_IPV4HOSTRANGE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "Ipv4SubnetInfo.h"
#include "SubnetMaskOps.h"
namespace ASL::Net
{
    /// <summary>IPv4 子网可用主机范围工具。</summary>
    class Ipv4HostRange final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        Ipv4HostRange() = delete;

        /// <summary>计算子网首个可用主机地址。</summary>
        /// <param name="network">子网内任意地址。</param>
        /// <param name="prefix">CIDR 前缀长度。</param>
        /// <returns>首主机地址；前缀 31 或 32 返回网络地址本身。</returns>
        [[nodiscard]] static UInt32 FirstHost(UInt32 network, Int32 prefix) noexcept
        {
            const UInt32 base = Ipv4SubnetInfo::NetworkAddress(network, prefix);
            return prefix >= 31 ? base : base + 1;
        }

        /// <summary>计算子网最后一个可用主机地址。</summary>
        /// <param name="network">子网内任意地址。</param>
        /// <param name="prefix">CIDR 前缀长度。</param>
        /// <returns>末主机地址；前缀 31 或 32 返回网络地址本身。</returns>
        [[nodiscard]] static UInt32 LastHost(UInt32 network, Int32 prefix) noexcept
        {
            const UInt32 base = Ipv4SubnetInfo::NetworkAddress(network, prefix);
            if (prefix >= 31) { return base; }
            return Ipv4SubnetInfo::BroadcastAddress(network, prefix) - 1;
        }

        /// <summary>计算子网可用主机地址数（排除网络与广播地址）。</summary>
        /// <param name="prefix">CIDR 前缀长度。</param>
        /// <returns>可用主机数。</returns>
        [[nodiscard]] static UInt64 UsableHostCount(Int32 prefix) noexcept
        {
            const UInt64 total = SubnetMaskOps::HostCount(prefix);
            if (total == 0) { return 0; }
            return prefix >= 31 ? total : total - 2;
        }

        /// <summary>判断地址是否为该子网内可用主机地址。</summary>
        /// <param name="address">待判定地址。</param>
        /// <param name="network">子网内任意地址。</param>
        /// <param name="prefix">CIDR 前缀长度。</param>
        /// <returns>可用主机地址返回 true。</returns>
        [[nodiscard]] static bool IsUsable(UInt32 address, UInt32 network, Int32 prefix) noexcept
        {
            const UInt32 first = FirstHost(network, prefix);
            const UInt32 last = LastHost(network, prefix);
            return address >= first && address <= last;
        }

        /// <summary>计算父网络可划分的子网个数。</summary>
        /// <param name="parentPrefix">父网络前缀长度。</param>
        /// <param name="childPrefix">子网前缀长度。</param>
        /// <returns>子网数量；childPrefix 小于 parentPrefix 返回 0。</returns>
        [[nodiscard]] static UInt64 SubnetCount(Int32 parentPrefix, Int32 childPrefix) noexcept
        {
            if (childPrefix < parentPrefix || childPrefix > 32 || parentPrefix < 0) { return 0; }
            return 1ull << (childPrefix - parentPrefix);
        }

    };
}
#endif  // ASL_NET_IPV4HOSTRANGE_H
