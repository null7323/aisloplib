// ASL/Net/DnsRecordFormat.h
// DNS 资源记录文本格式化工具
#ifndef ASL_NET_DNSRECORDFORMAT_H
#define ASL_NET_DNSRECORDFORMAT_H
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
    /// <summary>DNS 资源记录文本格式化工具。</summary>
    class DnsRecordFormat final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        DnsRecordFormat() = delete;

        /// <summary>格式化 A 记录文本。</summary>
        /// <param name="name">域名。</param>
        /// <param name="address">IPv4 地址。</param>
        /// <param name="ttl">存活秒数。</param>
        /// <returns>形如 name ttl IN A x.x.x.x 的记录行。</returns>
        [[nodiscard]] static String A(StringView name, UInt32 address, UInt32 ttl) noexcept
        {
            return String(name) + String(" ") + Runtime::Convert::ToString(static_cast<Int32>(ttl)) +
                   String(" IN A ") + Ipv4SubnetInfo::ToText(address);
        }

        /// <summary>格式化 AAAA 记录文本。</summary>
        /// <param name="name">域名。</param>
        /// <param name="ipv6">IPv6 文本。</param>
        /// <param name="ttl">存活秒数。</param>
        /// <returns>AAAA 记录行。</returns>
        [[nodiscard]] static String Aaaa(StringView name, StringView ipv6, UInt32 ttl) noexcept
        {
            return String(name) + String(" ") + Runtime::Convert::ToString(static_cast<Int32>(ttl)) +
                   String(" IN AAAA ") + String(ipv6);
        }

        /// <summary>格式化 CNAME 记录文本。</summary>
        /// <param name="name">域名。</param>
        /// <param name="target">目标域名。</param>
        /// <param name="ttl">存活秒数。</param>
        /// <returns>CNAME 记录行。</returns>
        [[nodiscard]] static String Cname(StringView name, StringView target, UInt32 ttl) noexcept
        {
            return String(name) + String(" ") + Runtime::Convert::ToString(static_cast<Int32>(ttl)) +
                   String(" IN CNAME ") + String(target);
        }

        /// <summary>格式化 TXT 记录文本（自动加引号）。</summary>
        /// <param name="name">域名。</param>
        /// <param name="value">TXT 内容。</param>
        /// <param name="ttl">存活秒数。</param>
        /// <returns>TXT 记录行。</returns>
        [[nodiscard]] static String Txt(StringView name, StringView value, UInt32 ttl) noexcept
        {
            return String(name) + String(" ") + Runtime::Convert::ToString(static_cast<Int32>(ttl)) +
                   String(" IN TXT \"") + String(value) + String("\"");
        }

        /// <summary>格式化 MX 记录文本。</summary>
        /// <param name="name">域名。</param>
        /// <param name="exchange">邮件交换主机。</param>
        /// <param name="preference">优先级。</param>
        /// <param name="ttl">存活秒数。</param>
        /// <returns>MX 记录行。</returns>
        [[nodiscard]] static String Mx(StringView name, StringView exchange, UInt32 preference, UInt32 ttl) noexcept
        {
            return String(name) + String(" ") + Runtime::Convert::ToString(static_cast<Int32>(ttl)) +
                   String(" IN MX ") + Runtime::Convert::ToString(static_cast<Int32>(preference)) +
                   String(" ") + String(exchange);
        }

    };
}
#endif  // ASL_NET_DNSRECORDFORMAT_H
