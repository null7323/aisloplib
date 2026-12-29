// ASL/Net/Socks5Handshake.h
// SOCKS5 握手帧编解码工具
#ifndef ASL_NET_SOCKS5HANDSHAKE_H
#define ASL_NET_SOCKS5HANDSHAKE_H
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
    /// <summary>SOCKS5 握手帧编解码工具。</summary>
    class Socks5Handshake final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        Socks5Handshake() = delete;

        /// <summary>构造 SOCKS5 方法协商问候帧。</summary>
        /// <param name="methods">支持的认证方法编号列表。</param>
        /// <returns>问候帧字节串。</returns>
        [[nodiscard]] static String Greeting(const Collections::List<UInt8>& methods) noexcept
        {
            String frame;
            frame.PushBack(static_cast<char>(0x05));
            frame.PushBack(static_cast<char>(methods.Count() & 0xFFu));
            for (SizeType i = 0; i < methods.Count(); ++i) { frame.PushBack(static_cast<char>(methods[i])); }
            return frame;
        }

        /// <summary>解析服务端方法选择响应。</summary>
        /// <param name="frame">响应字节。</param>
        /// <param name="method">输出选定方法。</param>
        /// <returns>响应合法返回 true。</returns>
        [[nodiscard]] static bool ParseGreetingResponse(StringView frame, UInt8& method) noexcept
        {
            method = 0xFFu;
            if (frame.Length() < 2 || static_cast<UInt8>(frame[0]) != 0x05) { return false; }
            method = static_cast<UInt8>(frame[1]);
            return method != 0xFFu;
        }

        /// <summary>构造 SOCKS5 IPv4 或域名 CONNECT 请求帧。</summary>
        /// <param name="host">目标主机（IPv4 或域名）。</param>
        /// <param name="port">目标端口。</param>
        /// <returns>CONNECT 请求字节串。</returns>
        [[nodiscard]] static String ConnectRequest(StringView host, UInt16 port) noexcept
        {
            String frame;
            frame.PushBack(static_cast<char>(0x05));
            frame.PushBack(static_cast<char>(0x01));
            frame.PushBack(static_cast<char>(0x00));
            UInt32 ip = 0;
            if (Ipv4SubnetInfo::ParseAddress(host, ip))
            {
                frame.PushBack(static_cast<char>(0x01));
                for (Int32 shift = 24; shift >= 0; shift -= 8) { frame.PushBack(static_cast<char>((ip >> shift) & 0xFFu)); }
            }
            else
            {
                if (host.IsEmpty() || host.Length() > 255) { return String(); }
                frame.PushBack(static_cast<char>(0x03));
                frame.PushBack(static_cast<char>(host.Length() & 0xFFu));
                frame.Append(host);
            }
            frame.PushBack(static_cast<char>((port >> 8) & 0xFFu));
            frame.PushBack(static_cast<char>(port & 0xFFu));
            return frame;
        }

        /// <summary>解析 SOCKS5 请求回复前 4 字节。</summary>
        /// <param name="frame">回复字节。</param>
        /// <param name="status">输出回复状态码。</param>
        /// <param name="addressType">输出绑定地址类型。</param>
        /// <returns>回复头合法返回 true。</returns>
        [[nodiscard]] static bool ParseReply(StringView frame, UInt8& status, UInt8& addressType) noexcept
        {
            status = 0xFFu; addressType = 0;
            if (frame.Length() < 4 || static_cast<UInt8>(frame[0]) != 0x05) { return false; }
            status = static_cast<UInt8>(frame[1]);
            addressType = static_cast<UInt8>(frame[3]);
            return status == 0x00;
        }

        /// <summary>返回 SOCKS5 回复状态码说明。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>说明文本。</returns>
        [[nodiscard]] static StringView StatusText(UInt8 status) noexcept
        {
            switch (status)
            {
            case 0x00: return StringView("succeeded");
            case 0x01: return StringView("general SOCKS server failure");
            case 0x02: return StringView("connection not allowed");
            case 0x03: return StringView("network unreachable");
            case 0x04: return StringView("host unreachable");
            case 0x05: return StringView("connection refused");
            case 0x07: return StringView("command not supported");
            case 0x08: return StringView("address type not supported");
            default: return StringView("unknown");
            }
        }

    };
}
#endif  // ASL_NET_SOCKS5HANDSHAKE_H
