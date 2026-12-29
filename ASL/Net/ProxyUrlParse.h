// ASL/Net/ProxyUrlParse.h
// 代理 URL 解析与类型识别工具
#ifndef ASL_NET_PROXYURLPARSE_H
#define ASL_NET_PROXYURLPARSE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "SocketAddressFormat.h"
#include "UrlAuthorityParse.h"
#include "UrlSchemeValidate.h"
namespace ASL::Net
{
    /// <summary>代理 URL 解析与类型识别工具。</summary>
    class ProxyUrlParse final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        ProxyUrlParse() = delete;

        /// <summary>解析 http/https/socks5/socks5h 代理 URL。</summary>
        /// <param name="url">代理 URL。</param>
        /// <param name="scheme">输出协议。</param>
        /// <param name="host">输出代理主机。</param>
        /// <param name="port">输出端口。</param>
        /// <param name="userinfo">输出认证信息。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView url, String& scheme, String& host, UInt16& port, String& userinfo) noexcept
        {
            scheme.Clear(); host.Clear(); userinfo.Clear(); port = 0;
            String s;
            if (!UrlSchemeValidate::ExtractScheme(url, s)) { return false; }
            if (s != String("http") && s != String("https") && s != String("socks5") && s != String("socks5h")) { return false; }
            const SizeType start = s.Length() + 3;
            if (url.Length() <= start || url.SubView(s.Length(), 3) != StringView("://")) { return false; }
            StringView auth = url.SubView(start);
            const SizeType slash = auth.IndexOf('/');
            if (slash != InvalidIndex) { auth = auth.SubView(0, slash); }
            String u, h;
            if (!UrlAuthorityParse::Split(auth, u, h, port)) { return false; }
            scheme = s;
            userinfo = u;
            host = UrlAuthorityParse::HostOnly(auth);
            if (port == 0) { port = UrlSchemeValidate::DefaultPort(StringView(s.Data(), s.Length())); }
            return port != 0 && !host.IsEmpty();
        }

        /// <summary>判断协议是否为 SOCKS5 代理。</summary>
        /// <param name="scheme">协议名。</param>
        /// <returns>socks5 或 socks5h 返回 true。</returns>
        [[nodiscard]] static bool IsSocks(StringView scheme) noexcept
        {
            return UrlSchemeValidate::EqualsAscii(scheme, StringView("socks5")) ||
                   UrlSchemeValidate::EqualsAscii(scheme, StringView("socks5h"));
        }

        /// <summary>判断协议是否为 HTTP 代理。</summary>
        /// <param name="scheme">协议名。</param>
        /// <returns>http 或 https 返回 true。</returns>
        [[nodiscard]] static bool IsHttpProxy(StringView scheme) noexcept
        {
            return UrlSchemeValidate::EqualsAscii(scheme, StringView("http")) ||
                   UrlSchemeValidate::EqualsAscii(scheme, StringView("https"));
        }

        /// <summary>判断代理 URL 是否携带认证信息。</summary>
        /// <param name="userinfo">用户信息文本。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] static bool NeedsAuth(StringView userinfo) noexcept
        {
            return !userinfo.IsEmpty();
        }

        /// <summary>由组成部分构造代理 URL。</summary>
        /// <param name="scheme">协议名。</param>
        /// <param name="host">代理主机。</param>
        /// <param name="port">端口。</param>
        /// <param name="userinfo">可选认证信息。</param>
        /// <returns>代理 URL 文本。</returns>
        [[nodiscard]] static String Format(StringView scheme, StringView host, UInt16 port, StringView userinfo) noexcept
        {
            StringBuilder out;
            out.Append(scheme); out.Append(StringView("://"));
            if (!userinfo.IsEmpty()) { out.Append(userinfo); out.Append('@'); }
            out.Append(SocketAddressFormat::BracketIpv6(host));
            out.Append(':');
            out.Append(Runtime::Convert::ToString(static_cast<Int32>(port)));
            return out.ToStringMove();
        }

    };
}
#endif  // ASL_NET_PROXYURLPARSE_H
