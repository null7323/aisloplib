// ASL/Net/IpAddressClassify.h
// IPv4 地址用途分类工具
#ifndef ASL_NET_IPADDRESSCLASSIFY_H
#define ASL_NET_IPADDRESSCLASSIFY_H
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
    /// <summary>IPv4 地址用途分类工具。</summary>
    class IpAddressClassify final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        IpAddressClassify() = delete;

        /// <summary>判断是否为 RFC1918 私有地址。</summary>
        /// <param name="address">IPv4 地址整数。</param>
        /// <returns>私有地址返回 true。</returns>
        [[nodiscard]] static bool IsPrivate(UInt32 address) noexcept
        {
            return (address >> 24) == 10u ||
                   (address >> 20) == 0xAC1u ||
                   (address >> 16) == 0xC0A8u;
        }

        /// <summary>判断是否为 127.0.0.0/8 回环地址。</summary>
        /// <param name="address">IPv4 地址整数。</param>
        /// <returns>回环地址返回 true。</returns>
        [[nodiscard]] static bool IsLoopback(UInt32 address) noexcept
        {
            return (address >> 24) == 127u;
        }

        /// <summary>判断是否为 169.254.0.0/16 链路本地地址。</summary>
        /// <param name="address">IPv4 地址整数。</param>
        /// <returns>链路本地地址返回 true。</returns>
        [[nodiscard]] static bool IsLinkLocal(UInt32 address) noexcept
        {
            return (address >> 16) == 0xA9FEu;
        }

        /// <summary>判断是否为 224.0.0.0/4 组播地址。</summary>
        /// <param name="address">IPv4 地址整数。</param>
        /// <returns>组播地址返回 true。</returns>
        [[nodiscard]] static bool IsMulticast(UInt32 address) noexcept
        {
            return (address >> 28) == 0xEu;
        }

        /// <summary>判断是否可路由的全局单播地址。</summary>
        /// <param name="address">IPv4 地址整数。</param>
        /// <returns>全局单播返回 true。</returns>
        [[nodiscard]] static bool IsGlobalUnicast(UInt32 address) noexcept
        {
            if (IsPrivate(address) || IsLoopback(address) || IsLinkLocal(address) || IsMulticast(address)) { return false; }
            const UInt32 first = address >> 24;
            if (first == 0u || first >= 240u || first == 100u && ((address >> 16) & 0xFFu) >= 64u && ((address >> 16) & 0xFFu) <= 127u) { return false; }
            return true;
        }

    };
}
#endif  // ASL_NET_IPADDRESSCLASSIFY_H
