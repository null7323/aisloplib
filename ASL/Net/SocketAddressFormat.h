// ASL/Net/SocketAddressFormat.h
// 主机端口地址拼接与拆分工具
#ifndef ASL_NET_SOCKETADDRESSFORMAT_H
#define ASL_NET_SOCKETADDRESSFORMAT_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "Ipv4SubnetInfo.h"
#include "PortRangeParse.h"
namespace ASL::Net
{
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
}
#endif  // ASL_NET_SOCKETADDRESSFORMAT_H
