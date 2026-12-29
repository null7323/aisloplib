// ASL/Net/CidrListMatch.h
// CIDR 列表匹配与最长前缀查找工具
#ifndef ASL_NET_CIDRLISTMATCH_H
#define ASL_NET_CIDRLISTMATCH_H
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
    /// <summary>CIDR 列表匹配与最长前缀查找工具。</summary>
    class CidrListMatch final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        CidrListMatch() = delete;

        /// <summary>解析 IPv4 CIDR 文本。</summary>
        /// <param name="text">形如 10.0.0.0/8 的文本。</param>
        /// <param name="network">输出网络地址。</param>
        /// <param name="prefix">输出前缀长度。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseCidr(StringView text, UInt32& network, Int32& prefix) noexcept
        {
            const SizeType slash = text.IndexOf('/');
            if (slash == InvalidIndex) { return false; }
            UInt32 addr = 0;
            if (!Ipv4SubnetInfo::ParseAddress(text.SubView(0, slash), addr)) { return false; }
            StringView p = text.SubView(slash + 1);
            if (p.IsEmpty() || p.Length() > 2) { return false; }
            Int32 bits = 0;
            for (SizeType i = 0; i < p.Length(); ++i)
            {
                if (p[i] < '0' || p[i] > '9') { return false; }
                bits = bits * 10 + (p[i] - '0');
            }
            if (bits < 0 || bits > 32) { return false; }
            network = Ipv4SubnetInfo::NetworkAddress(addr, bits);
            prefix = bits;
            return true;
        }

        /// <summary>判断地址是否匹配单条 CIDR 规则。</summary>
        /// <param name="cidr">CIDR 文本。</param>
        /// <param name="address">IPv4 地址整数。</param>
        /// <returns>匹配返回 true；规则非法返回 false。</returns>
        [[nodiscard]] static bool Matches(StringView cidr, UInt32 address) noexcept
        {
            UInt32 network = 0;
            Int32 prefix = 0;
            if (!ParseCidr(cidr, network, prefix)) { return false; }
            return Ipv4SubnetInfo::Contains(network, prefix, address);
        }

        /// <summary>在 CIDR 列表中查找匹配地址的最长前缀。</summary>
        /// <param name="cidrs">CIDR 文本列表。</param>
        /// <param name="address">IPv4 地址整数。</param>
        /// <returns>最长前缀长度；无匹配返回 -1。</returns>
        [[nodiscard]] static Int32 LongestPrefix(const Collections::List<StringView>& cidrs, UInt32 address) noexcept
        {
            Int32 best = -1;
            for (SizeType i = 0; i < cidrs.Count(); ++i)
            {
                UInt32 network = 0;
                Int32 prefix = 0;
                if (ParseCidr(cidrs[i], network, prefix) && prefix > best &&
                    Ipv4SubnetInfo::Contains(network, prefix, address))
                {
                    best = prefix;
                }
            }
            return best;
        }

        /// <summary>将 CIDR 规范化为主机位清零的标准文本。</summary>
        /// <param name="cidr">CIDR 文本。</param>
        /// <returns>规范化文本；输入非法返回空串。</returns>
        [[nodiscard]] static String Normalize(StringView cidr) noexcept
        {
            UInt32 network = 0;
            Int32 prefix = 0;
            if (!ParseCidr(cidr, network, prefix)) { return String(); }
            return Ipv4SubnetInfo::ToText(network) + String("/") +
                   Runtime::Convert::ToString(prefix);
        }

        /// <summary>判断地址是否命中 CIDR 列表中的任意规则。</summary>
        /// <param name="cidrs">CIDR 文本列表。</param>
        /// <param name="address">IPv4 地址整数。</param>
        /// <returns>命中任意规则返回 true。</returns>
        [[nodiscard]] static bool ContainsAny(const Collections::List<StringView>& cidrs, UInt32 address) noexcept
        {
            for (SizeType i = 0; i < cidrs.Count(); ++i)
            {
                if (Matches(cidrs[i], address)) { return true; }
            }
            return false;
        }

    };
}
#endif  // ASL_NET_CIDRLISTMATCH_H
