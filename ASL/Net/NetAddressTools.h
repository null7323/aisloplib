// ASL/Net/NetAddressTools.h
// 网络地址、子网、主机、端口与字节序工具（由 19 个单类小头合并）
#ifndef ASL_NET_NETADDRESSTOOLS_H
#define ASL_NET_NETADDRESSTOOLS_H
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

    /// <summary>IPv6 地址解析与规范化工具。</summary>
    class Ipv6AddressParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        Ipv6AddressParse() = delete;

        /// <summary>解析标准或双冒号压缩的 IPv6 地址。</summary>
        /// <param name="text">IPv6 文本。</param>
        /// <param name="groups">输出 8 个 16 位分组。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseGroups(StringView text, UInt16 groups[8]) noexcept
        {
            if (text.IsEmpty() || text.Length() > 45) { return false; }
            String normalized(text.Data(), text.Length());
            if (normalized.Contains(StringView(".")))
            {
                const SizeType lastColon = normalized.LastIndexOf(':');
                if (lastColon == InvalidIndex) { return false; }
                UInt32 ip4 = 0;
                if (!Ipv4SubnetInfo::ParseAddress(normalized.SubString(lastColon + 1), ip4)) { return false; }
                char hex[16];
                const int n = std::snprintf(hex, sizeof(hex), "%x:%x",
                                            static_cast<unsigned>(ip4 >> 16), static_cast<unsigned>(ip4 & 0xFFFFu));
                normalized = normalized.SubString(0, lastColon + 1) + String(hex, static_cast<SizeType>(n));
            }
            auto parseSide = [](StringView part, UInt16* out, SizeType& count) -> bool
            {
                count = 0;
                if (part.IsEmpty()) { return true; }
                SizeType start = 0;
                for (SizeType i = 0; i <= part.Length(); ++i)
                {
                    if (i != part.Length() && part[i] != ':') { continue; }
                    const StringView seg = part.SubView(start, i - start);
                    if (seg.IsEmpty() || seg.Length() > 4 || count >= 8) { return false; }
                    UInt32 value = 0;
                    for (SizeType k = 0; k < seg.Length(); ++k)
                    {
                        const char hc = seg[k];
                        UInt32 v = 0;
                        if (hc >= '0' && hc <= '9') { v = static_cast<UInt32>(hc - '0'); }
                        else if (hc >= 'a' && hc <= 'f') { v = static_cast<UInt32>(hc - 'a' + 10); }
                        else if (hc >= 'A' && hc <= 'F') { v = static_cast<UInt32>(hc - 'A' + 10); }
                        else { return false; }
                        value = value * 16 + v;
                    }
                    out[count++] = static_cast<UInt16>(value);
                    start = i + 1;
                }
                return true;
            };
            const SizeType dd = normalized.IndexOf(StringView("::"));
            UInt16 left[8] = {}, right[8] = {};
            SizeType leftCount = 0, rightCount = 0;
            if (dd != InvalidIndex)
            {
                if (normalized.IndexOf(StringView("::"), dd + 2) != InvalidIndex) { return false; }
                if (!parseSide(StringView(normalized.Data(), dd), left, leftCount)) { return false; }
                if (!parseSide(StringView(normalized.Data() + dd + 2, normalized.Length() - dd - 2), right, rightCount)) { return false; }
                const SizeType zeros = 8 - leftCount - rightCount;
                if (zeros == 0) { return false; }
                for (SizeType i = 0; i < 8; ++i)
                {
                    groups[i] = i < leftCount ? left[i] : (i < leftCount + zeros ? 0 : right[i - leftCount - zeros]);
                }
                return true;
            }
            if (!parseSide(StringView(normalized.Data(), normalized.Length()), left, leftCount)) { return false; }
            if (leftCount != 8) { return false; }
            for (SizeType i = 0; i < 8; ++i) { groups[i] = left[i]; }
            return true;
        }

        /// <summary>判断 IPv6 文本是否为回环地址。</summary>
        /// <param name="text">IPv6 文本。</param>
        /// <returns>是回环地址返回 true。</returns>
        [[nodiscard]] static bool IsLoopback(StringView text) noexcept
        {
            UInt16 groups[8];
            if (!ParseGroups(text, groups)) { return false; }
            for (SizeType i = 0; i < 7; ++i) { if (groups[i] != 0) { return false; } }
            return groups[7] == 1;
        }

        /// <summary>判断 IPv6 文本是否为 IPv4 映射地址。</summary>
        /// <param name="text">IPv6 文本。</param>
        /// <returns>形如 ::ffff:a.b.c.d 返回 true。</returns>
        [[nodiscard]] static bool IsIpv4Mapped(StringView text) noexcept
        {
            UInt16 groups[8];
            if (!ParseGroups(text, groups)) { return false; }
            for (SizeType i = 0; i < 5; ++i) { if (groups[i] != 0) { return false; } }
            return groups[5] == 0xFFFFu;
        }

        /// <summary>将 8 个 16 位分组格式化为最短压缩 IPv6 文本。</summary>
        /// <param name="groups">8 个 16 位分组。</param>
        /// <returns>压缩后的 IPv6 文本。</returns>
        [[nodiscard]] static String FormatGroups(const UInt16 groups[8]) noexcept
        {
            SizeType bestStart = 8, bestLen = 0;
            for (SizeType i = 0; i < 8;)
            {
                if (groups[i] != 0) { ++i; continue; }
                SizeType j = i;
                while (j < 8 && groups[j] == 0) { ++j; }
                if (j - i > bestLen) { bestStart = i; bestLen = j - i; }
                i = j;
            }
            StringBuilder out;
            for (SizeType i = 0; i < 8;)
            {
                if (i == bestStart && bestLen >= 2)
                {
                    out.Append(StringView("::"));
                    i += bestLen;
                    continue;
                }
                if (i > 0 && i != bestStart + bestLen) { out.Append(':'); }
                char buf[5];
                UInt32 v = groups[i];
                SizeType n = 0;
                do { buf[n++] = static_cast<char>((v & 0xFu) < 10 ? '0' + (v & 0xFu) : 'a' + (v & 0xFu) - 10); v >>= 4; } while (v != 0);
                while (n > 0) { out.Append(buf[--n]); }
                ++i;
            }
            return out.ToStringMove();
        }

        /// <summary>将 IPv6 前缀长度转换为 8 组掩码。</summary>
        /// <param name="prefix">前缀长度（0-128）。</param>
        /// <param name="mask">输出 8 组掩码。</param>
        /// <returns>前缀合法返回 true。</returns>
        [[nodiscard]] static bool PrefixToMask(Int32 prefix, UInt16 mask[8]) noexcept
        {
            if (prefix < 0 || prefix > 128) { return false; }
            for (SizeType i = 0; i < 8; ++i)
            {
                const Int32 bits = prefix - static_cast<Int32>(i) * 16;
                if (bits >= 16) { mask[i] = 0xFFFFu; }
                else if (bits <= 0) { mask[i] = 0; }
                else { mask[i] = static_cast<UInt16>(0xFFFFu << (16 - bits)); }
            }
            return true;
        }

    };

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

    /// <summary>端口与端口范围解析工具。</summary>
    class PortRangeParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        PortRangeParse() = delete;

        /// <summary>解析单个十进制端口号。</summary>
        /// <param name="text">端口文本。</param>
        /// <param name="port">输出端口号。</param>
        /// <returns>合法（0-65535）返回 true。</returns>
        [[nodiscard]] static bool ParsePort(StringView text, UInt16& port) noexcept
        {
            if (text.IsEmpty() || text.Length() > 5) { return false; }
            UInt32 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return false; }
                value = value * 10 + static_cast<UInt32>(text[i] - '0');
            }
            if (value > 65535u) { return false; }
            port = static_cast<UInt16>(value);
            return true;
        }

        /// <summary>解析单端口或闭区间端口范围。</summary>
        /// <param name="text">形如 80 或 8000-8080 的文本。</param>
        /// <param name="low">输出下界。</param>
        /// <param name="high">输出上界。</param>
        /// <returns>解析且下界不超过上界返回 true。</returns>
        [[nodiscard]] static bool ParseRange(StringView text, UInt16& low, UInt16& high) noexcept
        {
            const SizeType dash = text.IndexOf('-');
            if (dash == InvalidIndex)
            {
                if (!ParsePort(text, low)) { return false; }
                high = low;
                return true;
            }
            if (!ParsePort(text.SubView(0, dash), low) || !ParsePort(text.SubView(dash + 1), high)) { return false; }
            return low <= high;
        }

        /// <summary>判断端口是否落在闭区间内。</summary>
        /// <param name="port">待判定端口。</param>
        /// <param name="low">下界。</param>
        /// <param name="high">上界。</param>
        /// <returns>落在区间内返回 true。</returns>
        [[nodiscard]] static bool InRange(UInt16 port, UInt16 low, UInt16 high) noexcept
        {
            return low <= high && port >= low && port <= high;
        }

        /// <summary>判断两个端口范围是否重叠。</summary>
        /// <param name="aLow">范围 A 下界。</param>
        /// <param name="aHigh">范围 A 上界。</param>
        /// <param name="bLow">范围 B 下界。</param>
        /// <param name="bHigh">范围 B 上界。</param>
        /// <returns>存在公共端口返回 true。</returns>
        [[nodiscard]] static bool Overlaps(UInt16 aLow, UInt16 aHigh, UInt16 bLow, UInt16 bHigh) noexcept
        {
            return aLow <= aHigh && bLow <= bHigh && aLow <= bHigh && bLow <= aHigh;
        }

        /// <summary>判断是否为 0-1023 范围内的知名端口。</summary>
        /// <param name="port">端口号。</param>
        /// <returns>知名端口返回 true。</returns>
        [[nodiscard]] static bool IsWellKnown(UInt16 port) noexcept
        {
            return port < 1024u;
        }

    };

    /// <summary>MAC 地址解析与格式化工具。</summary>
    class MacAddressParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        MacAddressParse() = delete;

        /// <summary>解析冒号、连字符或点分格式 MAC 地址。</summary>
        /// <param name="text">MAC 地址文本。</param>
        /// <param name="mac">输出 6 字节地址。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, UInt8 mac[6]) noexcept
        {
            UInt8 nibbles[12] = {};
            SizeType count = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char ch = text[i];
                Int32 v = -1;
                if (ch >= '0' && ch <= '9') { v = ch - '0'; }
                else if (ch >= 'a' && ch <= 'f') { v = ch - 'a' + 10; }
                else if (ch >= 'A' && ch <= 'F') { v = ch - 'A' + 10; }
                if (v >= 0)
                {
                    if (count >= 12) { return false; }
                    nibbles[count++] = static_cast<UInt8>(v);
                }
                else if (ch == ':' || ch == '-' || ch == '.')
                {
                    if (count == 0) { return false; }
                }
                else { return false; }
            }
            if (count != 12) { return false; }
            for (SizeType i = 0; i < 6; ++i) { mac[i] = static_cast<UInt8>((nibbles[i * 2] << 4) | nibbles[i * 2 + 1]); }
            return true;
        }

        /// <summary>将 6 字节 MAC 格式化为小写冒号分隔文本。</summary>
        /// <param name="mac">6 字节地址。</param>
        /// <returns>格式化文本。</returns>
        [[nodiscard]] static String Format(const UInt8 mac[6]) noexcept
        {
            static const char kHex[] = "0123456789abcdef";
            StringBuilder out;
            for (SizeType i = 0; i < 6; ++i)
            {
                if (i > 0) { out.Append(':'); }
                out.Append(kHex[mac[i] >> 4]);
                out.Append(kHex[mac[i] & 0xFu]);
            }
            return out.ToStringMove();
        }

        /// <summary>规范化任意受支持格式的 MAC 文本。</summary>
        /// <param name="text">输入 MAC 文本。</param>
        /// <returns>小写冒号文本；输入非法返回空串。</returns>
        [[nodiscard]] static String Normalize(StringView text) noexcept
        {
            UInt8 mac[6];
            if (!Parse(text, mac)) { return String(); }
            return Format(mac);
        }

        /// <summary>判断是否为组播 MAC（首字节最低位为 1）。</summary>
        /// <param name="mac">6 字节地址。</param>
        /// <returns>组播地址返回 true。</returns>
        [[nodiscard]] static bool IsMulticast(const UInt8 mac[6]) noexcept
        {
            return (mac[0] & 0x01u) != 0;
        }

        /// <summary>判断是否为本地管理地址（首字节次低位为 1）。</summary>
        /// <param name="mac">6 字节地址。</param>
        /// <returns>本地管理地址返回 true。</returns>
        [[nodiscard]] static bool IsLocallyAdministered(const UInt8 mac[6]) noexcept
        {
            return (mac[0] & 0x02u) != 0;
        }

    };

    /// <summary>主机端口地址拼接与拆分工具。</summary>
    class SocketAddressFormat final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        SocketAddressFormat() = delete;

        /// <summary>将 IPv4 整数与端口拼为 host:port 文本。</summary>
        /// <param name="address">IPv4 地址整数。</param>
        /// <param name="port">端口号。</param>
        /// <returns>主机端口文本。</returns>
        [[nodiscard]] static String FormatIpv4(UInt32 address, UInt16 port) noexcept
        {
            return Ipv4SubnetInfo::ToText(address) + String(":") + Runtime::Convert::ToString(static_cast<Int32>(port));
        }

        /// <summary>拆分 host:port 文本，兼容带方括号的 IPv6 字面量。</summary>
        /// <param name="text">地址文本。</param>
        /// <param name="host">输出主机文本。</param>
        /// <param name="port">输出端口。</param>
        /// <returns>拆分成功返回 true。</returns>
        [[nodiscard]] static bool SplitHostPort(StringView text, String& host, UInt16& port) noexcept
        {
            host.Clear();
            port = 0;
            if (text.IsEmpty()) { return false; }
            if (text[0] == '[')
            {
                const SizeType close = text.IndexOf(']');
                if (close == InvalidIndex) { return false; }
                host = String(text.SubView(1, close - 1));
                if (close + 1 >= text.Length() || text[close + 1] != ':') { return false; }
                return PortRangeParse::ParsePort(text.SubView(close + 2), port);
            }
            const SizeType colon = text.LastIndexOf(':');
            if (colon == InvalidIndex || text.IndexOf(':') != colon) { return false; }
            host = String(text.SubView(0, colon));
            return PortRangeParse::ParsePort(text.SubView(colon + 1), port);
        }

        /// <summary>为包含冒号的 IPv6 主机文本补方括号。</summary>
        /// <param name="host">主机文本。</param>
        /// <returns>带方括号或原样返回的文本。</returns>
        [[nodiscard]] static String BracketIpv6(StringView host) noexcept
        {
            if (host.IsEmpty()) { return String(); }
            if (host[0] == '[') { return String(host); }
            if (host.IndexOf(':') == InvalidIndex) { return String(host); }
            return String("[") + String(host) + String("]");
        }

        /// <summary>判断文本是否为方括号包裹的 IPv6 字面量。</summary>
        /// <param name="text">主机文本。</param>
        /// <returns>是方括号 IPv6 返回 true。</returns>
        [[nodiscard]] static bool IsBracketedIpv6(StringView text) noexcept
        {
            return text.Length() >= 4 && text[0] == '[' && text[text.Length() - 1] == ']' &&
                   text.SubView(1, text.Length() - 2).IndexOf(':') != InvalidIndex;
        }

        /// <summary>按常见协议名返回默认端口。</summary>
        /// <param name="scheme">协议名（大小写不敏感）。</param>
        /// <returns>默认端口；未知协议返回 0。</returns>
        [[nodiscard]] static UInt16 DefaultPort(StringView scheme) noexcept
        {
            char lower[16] = {};
            if (scheme.Length() >= 16) { return 0; }
            for (SizeType i = 0; i < scheme.Length(); ++i)
            {
                const char ch = scheme[i];
                lower[i] = ch >= 'A' && ch <= 'Z' ? static_cast<char>(ch + 32) : ch;
            }
            const StringView s(lower, scheme.Length());
            if (s == StringView("http") || s == StringView("ws")) { return 80; }
            if (s == StringView("https") || s == StringView("wss")) { return 443; }
            if (s == StringView("ftp")) { return 21; }
            if (s == StringView("ssh")) { return 22; }
            if (s == StringView("smtp")) { return 25; }
            if (s == StringView("dns")) { return 53; }
            if (s == StringView("imap")) { return 143; }
            if (s == StringView("ldap")) { return 389; }
            if (s == StringView("mqtt")) { return 1883; }
            if (s == StringView("redis")) { return 6379; }
            return 0;
        }

    };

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

    /// <summary>网络字节序批量读写工具。</summary>
    class NetworkByteOrder final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        NetworkByteOrder() = delete;

        /// <summary>按大端网络字节序读取 16 位无符号整数。</summary>
        /// <param name="data">2 字节缓冲。</param>
        /// <returns>主机序 16 位值。</returns>
        [[nodiscard]] static UInt16 Read16(const UInt8* data) noexcept
        {
            return static_cast<UInt16>((static_cast<UInt16>(data[0]) << 8) | static_cast<UInt16>(data[1]));
        }

        /// <summary>按大端网络字节序读取 32 位无符号整数。</summary>
        /// <param name="data">4 字节缓冲。</param>
        /// <returns>主机序 32 位值。</returns>
        [[nodiscard]] static UInt32 Read32(const UInt8* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) | (static_cast<UInt32>(data[1]) << 16) |
                   (static_cast<UInt32>(data[2]) << 8) | static_cast<UInt32>(data[3]);
        }

        /// <summary>按大端网络字节序读取 64 位无符号整数。</summary>
        /// <param name="data">8 字节缓冲。</param>
        /// <returns>主机序 64 位值。</returns>
        [[nodiscard]] static UInt64 Read64(const UInt8* data) noexcept
        {
            UInt64 v = 0;
            for (SizeType i = 0; i < 8; ++i) { v = (v << 8) | static_cast<UInt64>(data[i]); }
            return v;
        }

        /// <summary>按大端网络字节序写入 16 位整数。</summary>
        /// <param name="data">输出 2 字节缓冲。</param>
        /// <param name="value">主机序数值。</param>
        /// <returns>无返回值。</returns>
        static void Write16(UInt8* data, UInt16 value) noexcept
        {
            data[0] = static_cast<UInt8>(value >> 8);
            data[1] = static_cast<UInt8>(value & 0xFFu);
        }

        /// <summary>按大端网络字节序写入 32 位整数。</summary>
        /// <param name="data">输出 4 字节缓冲。</param>
        /// <param name="value">主机序数值。</param>
        /// <returns>无返回值。</returns>
        static void Write32(UInt8* data, UInt32 value) noexcept
        {
            data[0] = static_cast<UInt8>(value >> 24);
            data[1] = static_cast<UInt8>(value >> 16);
            data[2] = static_cast<UInt8>(value >> 8);
            data[3] = static_cast<UInt8>(value & 0xFFu);
        }

    };

    /// <summary>主机端口拆分工具。</summary>
    class HostPortSplit final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HostPortSplit() = delete;
        /// <summary>拆分主机与端口，支持方括号 IPv6 形式。</summary>
        /// <param name="hostPort">主机端口文本。</param>
        /// <param name="host">输出主机（先清空）。</param>
        /// <param name="port">输出端口，未指定时为 0。</param>
        /// <returns>成功解析端口返回 true。</returns>
        [[nodiscard]] static bool Split(StringView hostPort, String& host, UInt16& port)
        {
            host.Clear();
            host.Reserve(hostPort.Length());
            port = 0;
            SizeType colon = InvalidIndex;
            SizeType start = 0;
            if (!hostPort.IsEmpty() && hostPort[0] == '[')
            {
                SizeType close = InvalidIndex;
                for (SizeType i = 1; i < hostPort.Length(); ++i)
                {
                    if (hostPort[i] == ']') { close = i; break; }
                }
                if (close == InvalidIndex) { return false; }
                for (SizeType i = 1; i < close; ++i) { host.PushBack(hostPort[i]); }
                if (close + 1 >= hostPort.Length() || hostPort[close + 1] != ':') { return false; }
                start = close + 2;
                if (start >= hostPort.Length()) { return false; }
            }
            else
            {
                const SizeType hostPortLength = hostPort.Length();
                for (SizeType i = 0; i < hostPortLength; ++i)
                {
                    if (hostPort[i] == ':') { colon = i; break; }
                }
                if (colon == InvalidIndex)
                {
                    for (SizeType i = 0; i < hostPort.Length(); ++i) { host.PushBack(hostPort[i]); }
                    return false;
                }
                for (SizeType i = 0; i < colon; ++i) { host.PushBack(hostPort[i]); }
                start = colon + 1;
            }
            if (start >= hostPort.Length()) { return false; }
            UInt32 value = 0;
            for (SizeType i = start; i < hostPort.Length(); ++i)
            {
                if (hostPort[i] < '0' || hostPort[i] > '9') { return false; }
                value = value * 10 + static_cast<UInt32>(hostPort[i] - '0');
                if (value > 65535) { return false; }
            }
            port = static_cast<UInt16>(value);
            return true;
        }
    };

    /// <summary>主机名标签校验工具。</summary>
    class HostLabelValidate final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HostLabelValidate() = delete;
        /// <summary>校验点分主机名是否合法。</summary>
        /// <param name="host">主机名（总长不超过 253）。</param>
        /// <returns>标签 1..63、首尾字母数字且字符集合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView host) noexcept
        {
            if (host.IsEmpty() || host.Length() > 253) { return false; }
            SizeType start = 0;
            while (start <= host.Length())
            {
                SizeType end = start;
                while (end < host.Length() && host[end] != '.') { ++end; }
                const SizeType len = end - start;
                if (len == 0 || len > 63) { return false; }
                if (!IsAlnum(host[start]) || !IsAlnum(host[end - 1])) { return false; }
                for (SizeType i = start; i < end; ++i)
                {
                    const char ch = host[i];
                    if (!IsAlnum(ch) && ch != '-') { return false; }
                }
                if (end >= host.Length()) { break; }
                start = end + 1;
            }
            return true;
        }
    private:
        /// <summary>是否 ASCII 字母数字。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>是返回 true。</returns>
        [[nodiscard]] static bool IsAlnum(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                   (ch >= '0' && ch <= '9');
        }
    };

    /// <summary>主机名通配匹配工具（忽略大小写）。</summary>
    class HostnameMatch final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HostnameMatch() = delete;

        /// <summary>判断主机名是否匹配模式。</summary>
        /// <param name="pattern">模式：精确、*.后缀、.后缀 或 *。</param>
        /// <param name="host">待匹配主机名。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool Match(StringView pattern, StringView host) noexcept
        {
            if (pattern.IsEmpty() || host.IsEmpty()) { return false; }
            if (pattern == StringView("*")) { return true; }
            if (pattern.Length() > 2 && pattern[0] == '*' && pattern[1] == '.')
            {
                const StringView suffix = pattern.SubString(1);
                if (host.Length() <= suffix.Length()) { return false; }
                return EqualsIgnoreCase(host.SubString(host.Length() - suffix.Length()), suffix);
            }
            if (pattern[0] == '.')
            {
                if (EqualsIgnoreCase(host, pattern.SubString(1))) { return true; }
                if (host.Length() <= pattern.Length()) { return false; }
                return EqualsIgnoreCase(host.SubString(host.Length() - pattern.Length()),
                                        pattern);
            }
            return EqualsIgnoreCase(host, pattern);
        }

    private:
        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>忽略大小写一致返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left,
                                                     StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                char a = left[i];
                char b = right[i];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };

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

    /// <summary>IPv6 方括号剥离工具。</summary>
    class Ipv6BracketStrip final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Ipv6BracketStrip() = delete;
        /// <summary>剥离 IPv6 字面量两侧的方括号，非方括号形式原样复制。</summary>
        /// <param name="host">主机文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输入为合法方括号形式返回 true。</returns>
        [[nodiscard]] static bool Extract(StringView host, String& output)
        {
            output.Clear();
            output.Reserve(host.Length());
            if (host.Length() >= 2 && host[0] == '[' && host[host.Length() - 1] == ']')
            {
                for (SizeType i = 1; i + 1 < host.Length(); ++i) { output.PushBack(host[i]); }
                return true;
            }
            const SizeType hostLength = host.Length();
            for (SizeType i = 0; i < hostLength; ++i) { output.PushBack(host[i]); }
            return false;
        }
    };

    /// <summary>IPv6 字符串压缩与解析轻量工具内核。</summary>
    class Ipv6CompressLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Ipv6CompressLite() = delete;
        /// <summary>解析 8 组十六进制 IPv6 地址。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="groups">输出 8 个 16 位组。</param>
        /// <returns>格式合法返回 true。</returns>
        [[nodiscard]] static bool Parse(const char* text, UInt16* groups) noexcept
        {
            if (text == nullptr) { return false; }
            SizeType count = 0, i = 0;
            while (count < 8)
            {
                SizeType digits = 0;
                UInt32 value = 0;
                while (text[i] != '\0' && text[i] != ':')
                {
                    const char ch = text[i];
                    UInt32 nibble = 0;
                    if (ch >= '0' && ch <= '9') { nibble = static_cast<UInt32>(ch - '0'); }
                    else if (ch >= 'a' && ch <= 'f') { nibble = static_cast<UInt32>(ch - 'a' + 10); }
                    else if (ch >= 'A' && ch <= 'F') { nibble = static_cast<UInt32>(ch - 'A' + 10); }
                    else { return false; }
                    value = (value << 4) | nibble;
                    ++digits; ++i;
                    if (digits > 4) { return false; }
                }
                if (digits == 0) { return false; }
                groups[count++] = static_cast<UInt16>(value);
                if (text[i] == '\0') { break; }
                ++i;
                if (text[i] == '\0') { return false; }
            }
            return count == 8 && text[i] == '\0';
        }
        /// <summary>以小写十六进制与冒号格式化 IPv6 地址。</summary>
        /// <param name="groups">8 个 16 位组。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Format(const UInt16* groups, String& output)
        {
            static const char hex[] = "0123456789abcdef";
            output.Clear();
            for (SizeType i = 0; i < 8; ++i)
            {
                if (i > 0) { output.PushBack(':'); }
                const UInt16 v = groups[i];
                bool started = false;
                for (int shift = 12; shift >= 0; shift -= 4)
                {
                    const UInt32 nibble = (static_cast<UInt32>(v) >> shift) & 0xFu;
                    if (nibble != 0 || started || shift == 0)
                    {
                        output.PushBack(hex[nibble]);
                        started = true;
                    }
                }
            }
            return output.Length();
        }
        /// <summary>判断是否为 ::1 回环地址。</summary>
        /// <param name="groups">8 个 16 位组。</param>
        /// <returns>是回环返回 true。</returns>
        [[nodiscard]] static bool IsLoopback(const UInt16* groups) noexcept
        {
            for (SizeType i = 0; i < 7; ++i)
            {
                if (groups[i] != 0) { return false; }
            }
            return groups[7] == 1;
        }
    };

    /// <summary>IPv4 前缀掩码与归属判定内核内核。</summary>
    class IpPrefixKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IpPrefixKernels() = delete;
        /// <summary>生成前缀网络掩码。</summary>
        /// <param name="prefix">前缀长度 0..32。</param>
        /// <returns>网络掩码，非法前缀返回 0。</returns>
        [[nodiscard]] static UInt32 MaskFor(UInt32 prefix) noexcept
        {
            if (prefix > 32) { return 0; }
            return (prefix == 0) ? 0u : (0xFFFFFFFFu << (32 - prefix));
        }
        /// <summary>解析 CIDR 记法为网络号与前缀长度。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="network">输出网络号。</param>
        /// <param name="prefix">输出前缀长度。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseCidr(StringView text, UInt32& network, UInt32& prefix) noexcept
        {
            network = 0; prefix = 0;
            SizeType slash = text.Length();
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '/') { if (slash != text.Length()) { return false; } slash = i; break; }
            }
            if (slash == text.Length()) { return false; }
            UInt32 value = 0;
            SizeType parts = 0, i = 0;
            while (i < slash)
            {
                const SizeType start = i;
                UInt32 octet = 0;
                while (i < slash && text[i] != '.')
                {
                    if (text[i] < '0' || text[i] > '9') { return false; }
                    octet = octet * 10u + static_cast<UInt32>(text[i] - '0');
                    ++i;
                    if (octet > 255u || i - start > 3) { return false; }
                }
                if (i == start || ++parts > 4) { return false; }
                value = (value << 8) | octet;
                if (i < slash) { ++i; if (i == slash) { return false; } }
            }
            if (parts != 4 || slash + 1 >= text.Length()) { return false; }
            UInt32 bits = 0;
            for (SizeType k = slash + 1; k < text.Length(); ++k)
            {
                if (text[k] < '0' || text[k] > '9') { return false; }
                bits = bits * 10u + static_cast<UInt32>(text[k] - '0');
                if (bits > 32u) { return false; }
            }
            const UInt32 mask = MaskFor(bits);
            if (bits > 0 && (value & ~mask) != 0u) { return false; }
            network = value; prefix = bits;
            return true;
        }
        /// <summary>判断地址是否属于规范网络前缀。</summary>
        /// <param name="network">网络号。</param>
        /// <param name="prefix">前缀长度。</param>
        /// <param name="address">待查地址。</param>
        /// <returns>归属返回 true。</returns>
        [[nodiscard]] static bool Contains(UInt32 network, UInt32 prefix, UInt32 address) noexcept
        {
            if (prefix > 32) { return false; }
            const UInt32 mask = MaskFor(prefix);
            return (address & mask) == (network & mask);
        }
    };

    /// <summary>端口列表解析与匹配内核内核。</summary>
    class PortListKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PortListKernels() = delete;
        /// <summary>解析逗号分隔端口号及区间（如 80,443,8000-8010）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="ports">输出端口数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>展开后端口数，格式或容量非法返回 0。</returns>
        static SizeType Parse(StringView text, UInt16* ports, SizeType capacity)
        {
            if (text.IsEmpty()) { return 0; }
            SizeType written = 0, i = 0;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                const SizeType start = i;
                UInt32 low = 0;
                while (i < text.Length() && text[i] >= '0' && text[i] <= '9')
                {
                    low = low * 10u + static_cast<UInt32>(text[i] - '0');
                    ++i;
                    if (low > 65535u) { return 0; }
                }
                if (i == start) { return 0; }
                UInt32 high = low;
                if (i < text.Length() && text[i] == '-')
                {
                    ++i;
                    const SizeType hstart = i;
                    high = 0;
                    while (i < text.Length() && text[i] >= '0' && text[i] <= '9')
                    {
                        high = high * 10u + static_cast<UInt32>(text[i] - '0');
                        ++i;
                        if (high > 65535u) { return 0; }
                    }
                    if (i == hstart || high < low) { return 0; }
                }
                if (high - low + 1u > capacity - written) { return 0; }
                for (UInt32 p = low; p <= high; ++p) { ports[written++] = static_cast<UInt16>(p); }
                if (i < text.Length())
                {
                    if (text[i] != ',') { return 0; }
                    ++i;
                    if (i == text.Length()) { return 0; }
                }
            }
            return written;
        }
        /// <summary>判断端口列表中是否包含目标端口。</summary>
        /// <param name="ports">端口数组。</param>
        /// <param name="count">元素数。</param>
        /// <param name="target">目标端口。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] static bool Contains(const UInt16* ports, SizeType count, UInt16 target) noexcept
        {
            for (SizeType i = 0; i < count; ++i)
            {
                if (ports[i] == target) { return true; }
            }
            return false;
        }
        /// <summary>把端口数组格式化为逗号分隔文本。</summary>
        /// <param name="ports">端口数组。</param>
        /// <param name="count">元素数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Format(const UInt16* ports, SizeType count, String& output)
        {
            output.Clear();
            output.Reserve(count);
            char digits[5];
            for (SizeType i = 0; i < count; ++i)
            {
                if (i > 0) { output.PushBack(','); }
                UInt32 v = ports[i]; SizeType n = 0;
                do { digits[n++] = static_cast<char>('0' + v % 10u); v /= 10u; } while (v != 0);
                while (n > 0) { output.PushBack(digits[--n]); }
            }
            return output.Length();
        }
    };
}
#endif  // ASL_NET_NETADDRESSTOOLS_H
