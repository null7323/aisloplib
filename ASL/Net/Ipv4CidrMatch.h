// ASL/Net/Ipv4CidrMatch.h
// IPv4 CIDR 匹配
#ifndef ASL_NET_IPV4CIDRMATCH_H
#define ASL_NET_IPV4CIDRMATCH_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>IPv4 CIDR 匹配工具。</summary>
    class Ipv4CidrMatch final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Ipv4CidrMatch() = delete;
        /// <summary>判断点分十进制 IPv4 地址是否落在 CIDR 网段内。</summary>
        /// <param name="address">IPv4 地址，如 192.168.1.10。</param>
        /// <param name="cidr">CIDR 表示，如 192.168.1.0/24。</param>
        /// <returns>格式合法且地址命中网段返回 true。</returns>
        [[nodiscard]] static bool Match(StringView address, StringView cidr)
        {
            UInt32 ip = 0, net = 0;
            SizeType prefix = 33;
            if (!ParseIpv4(address, ip)) { return false; }
            SizeType slash = cidr.Length();
            const SizeType cidrLength = cidr.Length();
            for (SizeType i = 0; i < cidrLength; ++i)
            {
                if (cidr[i] == '/') { slash = i; break; }
            }
            if (slash == cidr.Length() || slash + 1 == cidr.Length()) { return false; }
            if (!ParseIpv4(cidr.SubView(0, slash), net)) { return false; }
            prefix = 0;
            for (SizeType i = slash + 1; i < cidr.Length(); ++i)
            {
                if (cidr[i] < '0' || cidr[i] > '9') { return false; }
                prefix = prefix * 10 + static_cast<SizeType>(cidr[i] - '0');
                if (prefix > 32) { return false; }
            }
            const UInt32 mask = prefix == 0 ? 0u : (0xFFFFFFFFu << (32 - prefix));
            return (ip & mask) == (net & mask);
        }
    private:
        /// <summary>解析点分十进制 IPv4 地址为主机序 32 位整数。</summary>
        /// <param name="text">地址文本。</param>
        /// <param name="value">输出 32 位数值。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool ParseIpv4(StringView text, UInt32& value)
        {
            UInt32 result = 0;
            SizeType start = 0, parts = 0;
            for (SizeType i = 0; i <= text.Length(); ++i)
            {
                if (i == text.Length() || text[i] == '.')
                {
                    if (i == start || parts >= 4) { return false; }
                    UInt32 octet = 0;
                    for (SizeType k = start; k < i; ++k)
                    {
                        if (text[k] < '0' || text[k] > '9') { return false; }
                        octet = octet * 10 + static_cast<UInt32>(text[k] - '0');
                        if (octet > 255) { return false; }
                    }
                    result = (result << 8) | octet;
                    ++parts;
                    start = i + 1;
                }
            }
            if (parts != 4) { return false; }
            value = result;
            return true;
        }
    };
}
#endif  // ASL_NET_IPV4CIDRMATCH_H
