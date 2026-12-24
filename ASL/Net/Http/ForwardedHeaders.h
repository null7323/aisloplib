#pragma once

// ============================================================================
//  ASL/Net/Http/ForwardedHeaders.h
//  反向代理链解析：RFC 7239 Forwarded 与 X-Forwarded-*
//
//  为什么需要（安全相关）
//  --------------------------------------------------------------------------
//    服务部署在反向代理后面时，TCP 对端是代理而不是真实客户端。常见错误是
//    直接取 X-Forwarded-For 的**最左值**：客户端只要自己发一个
//    `X-Forwarded-For: 1.2.3.4`，就能伪造成任意 IP。正确做法是从右往左
//    跳过「已知可信代理」，遇到的第一个不可信跳才是客户端。
//    同理，只有当直连对端本身可信时，X-Forwarded-Proto / Host 才有意义；
//    否则客户端可以自己声明 https 绕过 Secure Cookie 或重定向校验。
//
//  支持的输入
//  --------------------------------------------------------------------------
//    Forwarded: for=192.0.2.43, for="[2001:db8::1]:4711";proto=https;host=example.com
//    X-Forwarded-For / -Proto / -Host / -Port（逗号列表）
//    hop 支持 IPv4、IPv4:port、[IPv6]:port、纯 IPv6；unknown / _hidden /
//    混淆标识符解析为无效跳（不可信）。
//
//  语义约定
//  --------------------------------------------------------------------------
//    * Forwarded 头优先于 X-Forwarded-For；两者都给时只用前者；
//    * Proto / Host / Port 只在「直连对端可信」时采信，否则回退；
//    * Proto 只接受 http / https；Host 允许带 :port，会自动拆分；
//    * ProxyChain 按原文从左到右排列，包含直连对端；
//    * 可信代理用 CIDR（IPNetwork）判定，可多个；无配置时不信任任何跳。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../Network/IPAddress.h"
#include "../../String.h"
#include "../Web.h"

#include <string>
#include <vector>

namespace ASL::Net::Http
{
    /// <summary>一次请求里与转发相关的输入。</summary>
    struct ForwardedRequest
    {
        /// <summary>RFC 7239 Forwarded 头值，可为空。</summary>
        String Forwarded;
        /// <summary>X-Forwarded-For 头值，可为空。</summary>
        String XForwardedFor;
        /// <summary>X-Forwarded-Proto 头值，可为空。</summary>
        String XForwardedProto;
        /// <summary>X-Forwarded-Host 头值，可为空。</summary>
        String XForwardedHost;
        /// <summary>X-Forwarded-Port 头值，可为空。</summary>
        String XForwardedPort;
        /// <summary>TCP 直连对端地址。</summary>
        ASL::Network::IPAddress PeerAddress;
        /// <summary>是否提供了直连对端地址。</summary>
        bool HasPeerAddress = false;
        /// <summary>无可信转发头时使用的 scheme。</summary>
        String FallbackScheme = String("http");
        /// <summary>无可信转发头时使用的 host。</summary>
        String FallbackHost;
    };

    /// <summary>解析 RFC 7239 Forwarded 头得到的单个元素。</summary>
    struct ForwardedElement
    {
        /// <summary>for 参数原文。</summary>
        String For;
        /// <summary>proto 参数原文。</summary>
        String Proto;
        /// <summary>host 参数原文。</summary>
        String Host;
    };

    /// <summary>解析后的请求来源信息。</summary>
    struct ForwardedContext
    {
        /// <summary>推断出的客户端地址原文。</summary>
        String ClientAddressText;
        /// <summary>推断出的客户端 IP。</summary>
        ASL::Network::IPAddress ClientAddress;
        /// <summary>客户端 IP 是否解析成功。</summary>
        bool HasClientAddress = false;
        /// <summary>最终采用的 scheme。</summary>
        String Scheme;
        /// <summary>最终采用的 host（不含端口）。</summary>
        String Host;
        /// <summary>最终采用的端口；0 表示未知。</summary>
        Int32 Port = 0;
        /// <summary>从左到右的完整跳链（含直连对端）。</summary>
        Collections::List<String> ProxyChain;
        /// <summary>从右往左连续剥掉的可信跳数。</summary>
        SizeType TrustedHops = 0;
        /// <summary>直连对端是否为可信代理（决定能否采信 Proto / Host）。</summary>
        bool ForwardedHeadersTrusted = false;
        /// <summary>是否实际采信了转发的 Proto。</summary>
        bool ProtoTrusted = false;
        /// <summary>是否实际采信了转发的 Host。</summary>
        bool HostTrusted = false;
    };

    /// <summary>可信代理链解析器。</summary>
    class ForwardedHeaders final
    {
    private:
        /// <summary>可信代理 CIDR 列表。</summary>
        Collections::List<ASL::Net::IPNetwork> trusted_;

        /// <summary>一条转发跳。</summary>
        struct Hop
        {
            /// <summary>原文（用于输出 ProxyChain）。</summary>
            std::string Raw;
            /// <summary>解析出的地址。</summary>
            ASL::Network::IPAddress Address;
            /// <summary>是否为合法 IP。</summary>
            bool Valid = false;
        };

        /// <summary>字符是否为空白或引号。</summary>
        /// <param name="c">字符。</param>
        /// <returns>需要修剪时 true。</returns>
        [[nodiscard]] static bool IsSpace(char c) noexcept
        {
            return c == ' ' || c == '\t' || c == '\r' || c == '\n';
        }

        /// <summary>修剪首尾空白与配对引号。</summary>
        /// <param name="text">原始文本。</param>
        /// <returns>修剪结果。</returns>
        [[nodiscard]] static std::string Trim(const std::string& text)
        {
            SizeType start = 0;
            SizeType end = text.size();
            while (start < end && IsSpace(text[start])) { ++start; }
            while (end > start && IsSpace(text[end - 1])) { --end; }
            if (end - start >= 2 && text[start] == '"' && text[end - 1] == '"')
            {
                ++start;
                --end;
            }
            return text.substr(start, end - start);
        }

        /// <summary>按分隔符切分（忽略引号内的分隔符）。</summary>
        /// <param name="text">原文。</param>
        /// <param name="separator">分隔符。</param>
        /// <returns>分段列表。</returns>
        [[nodiscard]] static std::vector<std::string> Split(
            const std::string& text, char separator)
        {
            std::vector<std::string> result;
            std::string current;
            bool inQuotes = false;
            for (const char c : text)
            {
                if (c == '"') { inQuotes = !inQuotes; current.push_back(c); }
                else if (c == separator && !inQuotes)
                {
                    result.push_back(Trim(current));
                    current.clear();
                }
                else { current.push_back(c); }
            }
            result.push_back(Trim(current));
            return result;
        }

        /// <summary>解析单跳（IPv4 / IPv4:port / [IPv6]:port / 纯 IPv6）。</summary>
        /// <param name="raw">单跳原文。</param>
        /// <returns>跳信息。</returns>
        [[nodiscard]] static Hop ParseHop(const std::string& raw)
        {
            Hop hop;
            hop.Raw = Trim(raw);
            std::string addressText = hop.Raw;
            if (!addressText.empty() && addressText[0] == '[')
            {
                const SizeType close = addressText.find(']');
                if (close != std::string::npos)
                {
                    addressText = addressText.substr(1, close - 1);
                }
            }
            else
            {
                SizeType colons = 0;
                SizeType lastColon = std::string::npos;
                for (SizeType i = 0; i < addressText.size(); ++i)
                {
                    if (addressText[i] == ':') { ++colons; lastColon = i; }
                }
                if (colons == 1 && lastColon != std::string::npos)
                {
                    addressText = addressText.substr(0, lastColon);
                }
            }
            if (!addressText.empty())
            {
                hop.Valid = ASL::Network::IPAddress::TryParse(addressText.c_str(),
                                                              hop.Address);
            }
            return hop;
        }

        /// <summary>取逗号列表的第一个非空值。</summary>
        /// <param name="text">头值。</param>
        /// <returns>第一个值。</returns>
        [[nodiscard]] static std::string FirstValue(const std::string& text)
        {
            for (const std::string& item : Split(text, ','))
            {
                if (!item.empty()) { return item; }
            }
            return std::string();
        }

        /// <summary>ASCII 小写化。</summary>
        /// <param name="text">文本。</param>
        /// <returns>小写文本。</returns>
        [[nodiscard]] static std::string Lower(std::string text)
        {
            for (char& c : text)
            {
                if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c - 'A' + 'a'); }
            }
            return text;
        }

        /// <summary>把 String 转字节串（空串不触碰空指针）。</summary>
        /// <param name="text">字符串。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStd(const String& text)
        {
            return text.IsEmpty()
                 ? std::string()
                 : std::string(text.Data(), text.Length());
        }

        /// <summary>从 host 文本中拆出端口。</summary>
        /// <param name="host">输入输出：host（会被改为不含端口）。</param>
        /// <returns>端口；0 表示没有。</returns>
        [[nodiscard]] static Int32 ExtractPort(std::string& host)
        {
            if (host.size() > 2 && host[0] == '[')
            {
                const SizeType close = host.find(']');
                if (close != std::string::npos)
                {
                    std::string tail = host.substr(close + 1);
                    host = host.substr(1, close - 1);
                    if (tail.size() > 1 && tail[0] == ':')
                    {
                        Int32 port = 0;
                        for (SizeType i = 1; i < tail.size(); ++i)
                        {
                            if (tail[i] < '0' || tail[i] > '9') { return 0; }
                            port = port * 10 + (tail[i] - '0');
                            if (port > 65535) { return 0; }
                        }
                        return port;
                    }
                    return 0;
                }
            }
            const SizeType colon = host.rfind(':');
            if (colon == std::string::npos || colon + 1 >= host.size()) { return 0; }
            Int32 port = 0;
            for (SizeType i = colon + 1; i < host.size(); ++i)
            {
                if (host[i] < '0' || host[i] > '9') { return 0; }
                port = port * 10 + (host[i] - '0');
                if (port > 65535) { return 0; }
            }
            host = host.substr(0, colon);
            return port;
        }

    public:
        /// <summary>构造空的可信代理列表。</summary>
        ForwardedHeaders() = default;

        /// <summary>按 CIDR 列表构造。</summary>
        /// <param name="trustedCidrs">可信代理网段文本（如 10.0.0.0/8）。</param>
        explicit ForwardedHeaders(const Collections::List<String>& trustedCidrs)
        {
            for (SizeType i = 0; i < trustedCidrs.Count(); ++i)
            {
                (void)AddTrustedProxy(trustedCidrs[i]);
            }
        }

        /// <summary>增加一个可信代理网段。</summary>
        /// <param name="cidr">CIDR 文本，也可写单个 IP（按 /32 或 /128）。</param>
        /// <returns>解析成功时 true。</returns>
        bool AddTrustedProxy(const String& cidr)
        {
            ASL::Net::IPNetwork network;
            if (!network.TryParse(cidr)) { return false; }
            trusted_.Add(network);
            return true;
        }

        /// <summary>清空可信代理列表。</summary>
        void ClearTrustedProxies() { trusted_ = Collections::List<ASL::Net::IPNetwork>(); }

        /// <summary>可信代理网段数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType TrustedProxyCount() const noexcept { return trusted_.Count(); }

        /// <summary>地址是否落在任一可信网段内。</summary>
        /// <param name="address">IP 地址。</param>
        /// <returns>可信时 true。</returns>
        [[nodiscard]] bool IsTrusted(const ASL::Network::IPAddress& address) const
        {
            const SizeType trusted_Count = trusted_.Count();
            for (SizeType i = 0; i < trusted_Count; ++i)
            {
                if (trusted_[i].Contains(address)) { return true; }
            }
            return false;
        }

        /// <summary>解析 RFC 7239 Forwarded 头。</summary>
        /// <param name="text">头值。</param>
        /// <returns>按原文顺序的元素列表。</returns>
        [[nodiscard]] static Collections::List<ForwardedElement> ParseForwarded(
            const String& text)
        {
            Collections::List<ForwardedElement> result;
            const std::string source = ToStd(text);
            if (source.empty()) { return result; }
            for (const std::string& elementText : Split(source, ','))
            {
                if (elementText.empty()) { continue; }
                ForwardedElement element;
                for (const std::string& parameter : Split(elementText, ';'))
                {
                    const SizeType equals = parameter.find('=');
                    if (equals == std::string::npos) { continue; }
                    const std::string key = Lower(Trim(parameter.substr(0, equals)));
                    const std::string value = Trim(parameter.substr(equals + 1));
                    if (key == "for") { element.For = String(value.data(), static_cast<SizeType>(value.size())); }
                    else if (key == "proto") { element.Proto = String(value.data(), static_cast<SizeType>(value.size())); }
                    else if (key == "host") { element.Host = String(value.data(), static_cast<SizeType>(value.size())); }
                }
                result.Add(element);
            }
            return result;
        }

        /// <summary>解析整条转发链，得到客户端来源与可信的 scheme / host。</summary>
        /// <param name="request">请求里的转发头与直连对端。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] ForwardedContext Resolve(const ForwardedRequest& request) const
        {
            ForwardedContext context;
            std::vector<Hop> hops;
            Collections::List<ForwardedElement> elements;
            const bool useRfc = !request.Forwarded.IsEmpty();
            if (useRfc)
            {
                elements = ParseForwarded(request.Forwarded);
                for (SizeType i = 0; i < elements.Count(); ++i)
                {
                    if (elements[i].For.IsEmpty()) { continue; }
                    hops.push_back(ParseHop(ToStd(elements[i].For)));
                }
            }
            else if (!request.XForwardedFor.IsEmpty())
            {
                for (const std::string& item : Split(ToStd(request.XForwardedFor), ','))
                {
                    if (!item.empty()) { hops.push_back(ParseHop(item)); }
                }
            }
            if (request.HasPeerAddress)
            {
                Hop peer;
                peer.Address = request.PeerAddress;
                peer.Valid = true;
                peer.Raw = ToStd(request.PeerAddress.ToString());
                hops.push_back(peer);
            }
            for (const Hop& hop : hops)
            {
                context.ProxyChain.Add(String(hop.Raw.data(),
                                              static_cast<SizeType>(hop.Raw.size())));
            }

            // 从右往左剥可信跳；第一个不可信跳即客户端
            SizeType index = hops.size();
            while (index > 0)
            {
                const Hop& hop = hops[index - 1];
                if (hop.Valid && IsTrusted(hop.Address))
                {
                    ++context.TrustedHops;
                    --index;
                    continue;
                }
                break;
            }
            const SizeType clientIndex = index == 0 ? 0 : index - 1;
            if (!hops.empty())
            {
                const Hop& client = hops[clientIndex];
                context.ClientAddressText = String(client.Raw.data(),
                                                   static_cast<SizeType>(client.Raw.size()));
                context.HasClientAddress = client.Valid;
                if (client.Valid) { context.ClientAddress = client.Address; }
            }
            context.ForwardedHeadersTrusted =
                !hops.empty() && hops.back().Valid && IsTrusted(hops.back().Address);

            // Proto：只在直连对端可信时采信
            std::string proto = request.FallbackScheme.IsEmpty()
                              ? std::string("http") : ToStd(request.FallbackScheme);
            std::string forwardedProto;
            if (useRfc)
            {
                for (SizeType i = 0; i < elements.Count(); ++i)
                {
                    if (!elements[i].Proto.IsEmpty())
                    {
                        forwardedProto = ToStd(elements[i].Proto);
                        break;
                    }
                }
            }
            else
            {
                forwardedProto = FirstValue(ToStd(request.XForwardedProto));
            }
            const std::string normalizedProto = Lower(Trim(forwardedProto));
            if (context.ForwardedHeadersTrusted &&
                (normalizedProto == "http" || normalizedProto == "https"))
            {
                proto = normalizedProto;
                context.ProtoTrusted = true;
            }
            context.Scheme = String(proto.data(), static_cast<SizeType>(proto.size()));

            // Host / Port：同样只在直连对端可信时采信
            std::string host = ToStd(request.FallbackHost);
            Int32 port = 0;
            std::string forwardedHost;
            if (useRfc)
            {
                for (SizeType i = 0; i < elements.Count(); ++i)
                {
                    if (!elements[i].Host.IsEmpty())
                    {
                        forwardedHost = ToStd(elements[i].Host);
                        break;
                    }
                }
            }
            else
            {
                forwardedHost = FirstValue(ToStd(request.XForwardedHost));
            }
            if (context.ForwardedHeadersTrusted && !forwardedHost.empty())
            {
                host = forwardedHost;
                port = ExtractPort(host);
                context.HostTrusted = true;
            }
            const std::string portText = FirstValue(ToStd(request.XForwardedPort));
            if (context.ForwardedHeadersTrusted && !portText.empty())
            {
                Int32 parsed = 0;
                bool digits = true;
                for (const char c : portText)
                {
                    if (c < '0' || c > '9') { digits = false; break; }
                    parsed = parsed * 10 + (c - '0');
                    if (parsed > 65535) { digits = false; break; }
                }
                if (digits && parsed > 0) { port = parsed; }
            }
            if (port == 0)
            {
                port = context.Scheme == String("https") ? 443 : 80;
            }
            context.Host = String(host.data(), static_cast<SizeType>(host.size()));
            context.Port = port;
            return context;
        }
    };
}
