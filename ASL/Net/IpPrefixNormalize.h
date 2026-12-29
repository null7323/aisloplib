// ASL/Net/IpPrefixNormalize.h
// IP 前缀规范化与超网计算工具
#ifndef ASL_NET_IPPREFIXNORMALIZE_H
#define ASL_NET_IPPREFIXNORMALIZE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "CidrListMatch.h"
#include "Ipv4SubnetInfo.h"
namespace ASL::Net
{
    /// <summary>IP 前缀规范化与超网计算工具。</summary>
    class IpPrefixNormalize final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        IpPrefixNormalize() = delete;

        /// <summary>把 IPv4 CIDR 规范化为网络地址加前缀长度。</summary>
        /// <param name="cidr">CIDR 文本。</param>
        /// <returns>规范文本；非法返回空串。</returns>
        [[nodiscard]] static String NormalizeIpv4(StringView cidr) noexcept
        {
            return CidrListMatch::Normalize(cidr);
        }

        /// <summary>将地址与前缀格式化为 CIDR 文本。</summary>
        /// <param name="address">IPv4 地址。</param>
        /// <param name="prefix">前缀长度。</param>
        /// <returns>CIDR 文本。</returns>
        [[nodiscard]] static String ToText(UInt32 address, Int32 prefix) noexcept
        {
            return Ipv4SubnetInfo::ToText(Ipv4SubnetInfo::NetworkAddress(address, prefix)) +
                   String("/") + Runtime::Convert::ToString(prefix);
        }

        /// <summary>判断两个地址是否位于同一前缀下。</summary>
        /// <param name="a">地址 A。</param>
        /// <param name="b">地址 B。</param>
        /// <param name="prefix">前缀长度。</param>
        /// <returns>同网段返回 true。</returns>
        [[nodiscard]] static bool SameNetwork(UInt32 a, UInt32 b, Int32 prefix) noexcept
        {
            return Ipv4SubnetInfo::Contains(a, prefix, b);
        }

        /// <summary>向聚合方向或更具体方向调整前缀长度。</summary>
        /// <param name="prefix">原始前缀长度。</param>
        /// <param name="delta">变化量（负数为聚合）。</param>
        /// <returns>钳制到 0-32 的新前缀长度。</returns>
        [[nodiscard]] static Int32 Supernet(Int32 prefix, Int32 delta) noexcept
        {
            const Int32 result = prefix + delta;
            if (result < 0) { return 0; }
            return result > 32 ? 32 : result;
        }

        /// <summary>判断是否为默认路由前缀。</summary>
        /// <param name="prefix">前缀长度。</param>
        /// <returns>等于 0 返回 true。</returns>
        [[nodiscard]] static bool IsDefaultRoute(Int32 prefix) noexcept
        {
            return prefix == 0;
        }

    };
}
#endif  // ASL_NET_IPPREFIXNORMALIZE_H
