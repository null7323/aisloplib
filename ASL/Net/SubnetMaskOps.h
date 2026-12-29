// ASL/Net/SubnetMaskOps.h
// 子网掩码位运算与主机容量工具
#ifndef ASL_NET_SUBNETMASKOPS_H
#define ASL_NET_SUBNETMASKOPS_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "Ipv4SubnetInfo.h"
namespace ASL::Net
{
    /// <summary>子网掩码位运算与主机容量工具。</summary>
    class SubnetMaskOps final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        SubnetMaskOps() = delete;

        /// <summary>统计连续子网掩码中的置位数。</summary>
        /// <param name="mask">子网掩码整数。</param>
        /// <returns>置位数；非连续掩码返回 -1。</returns>
        [[nodiscard]] static Int32 BitsFromMask(UInt32 mask) noexcept
        {
            if (!IsContiguousMask(mask)) { return -1; }
            Int32 bits = 0;
            UInt32 v = mask;
            while (v != 0) { v &= v - 1; ++bits; }
            return bits;
        }

        /// <summary>按前缀位数构造子网掩码。</summary>
        /// <param name="bits">前缀位数（0-32）。</param>
        /// <returns>掩码整数；非法返回 0。</returns>
        [[nodiscard]] static UInt32 MaskFromBits(Int32 bits) noexcept
        {
            return Ipv4SubnetInfo::PrefixToMask(bits);
        }

        /// <summary>计算 OSPF 等协议使用的反掩码。</summary>
        /// <param name="mask">子网掩码整数。</param>
        /// <returns>按位取反后的掩码。</returns>
        [[nodiscard]] static UInt32 WildcardMask(UInt32 mask) noexcept
        {
            return ~mask;
        }

        /// <summary>判断掩码是否为从左到右连续的 1 后接连续的 0。</summary>
        /// <param name="mask">待判定掩码。</param>
        /// <returns>连续掩码返回 true。</returns>
        [[nodiscard]] static bool IsContiguousMask(UInt32 mask) noexcept
        {
            const UInt32 inverted = ~mask;
            return (inverted & (inverted + 1u)) == 0;
        }

        /// <summary>计算 CIDR 子网内 IP 总数（含网络与广播地址）。</summary>
        /// <param name="prefix">CIDR 前缀长度。</param>
        /// <returns>地址总数；非法前缀返回 0。</returns>
        [[nodiscard]] static UInt64 HostCount(Int32 prefix) noexcept
        {
            if (prefix < 0 || prefix > 32) { return 0; }
            return 1ull << (32 - prefix);
        }

    };
}
#endif  // ASL_NET_SUBNETMASKOPS_H
