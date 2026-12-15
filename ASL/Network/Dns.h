#pragma once

// ============================================================================
//  ASL/Network/Dns.h
//  域名解析
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 直接使用 getaddrinfo，天然支持 IPv4 / IPv6 双栈与 scope id；
//     Windows 上由 ws2tcpip.h 提供同名接口，无需条件编译。
//  2. 返回结果按 getaddrinfo 的顺序（系统已按策略排序），
//     调用方可以按“先 IPv6 后 IPv4”之类的顺序择优。
//  3. 传入的字面量地址（如 "127.0.0.1"）也能解析，便于统一处理。
// ============================================================================

#include "../Collections/List.h"
#include "../String.h"
#include "EndPoint.h"
#include "IPAddress.h"
#include "Socket.h"
#include "SocketPlatform.h"

namespace ASL::Network
{
    /// <summary>类型 <c>Dns</c>：职责与用法见下列公开成员。</summary>
    class Dns
    {
    public:
        /// <summary>解析主机名，返回所有端点（失败时返回空列表）</summary>
        /// <param name="hostName">其类型与用途由方法签名决定。</param>
        /// <param name="port">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<IPEndPoint> GetEndPoints(const char* hostName, UInt16 port)
        {
            Collections::List<IPEndPoint> results;
            if (hostName == nullptr || *hostName == '\0')
            {
                return results;
            }

            Implementation::EnsureInitialized();

            addrinfo hints;
            std::memset(static_cast<void*>(&hints), 0, sizeof(hints));
            hints.ai_family = AF_UNSPEC;       // 同时接受 IPv4 / IPv6
            hints.ai_socktype = SOCK_STREAM;
            hints.ai_protocol = IPPROTO_TCP;

            addrinfo* chain = nullptr;
            if (::getaddrinfo(hostName, nullptr, &hints, &chain) != 0)
            {
                return results;
            }

            for (addrinfo* node = chain; node != nullptr; node = node->ai_next)
            {
                if (node->ai_family != AF_INET && node->ai_family != AF_INET6)
                {
                    continue;
                }
                sockaddr_storage storage;
                std::memset(static_cast<void*>(&storage), 0, sizeof(storage));
                SizeType copyLength = node->ai_addrlen;
                if (copyLength > sizeof(storage))
                {
                    copyLength = sizeof(storage);
                }
                std::memcpy(static_cast<void*>(&storage), static_cast<const void*>(node->ai_addr), copyLength);

                // 端口在 hints 中未给出，这里统一写入
                if (storage.ss_family == AF_INET6)
                {
                    reinterpret_cast<sockaddr_in6*>(&storage)->sin6_port = htons(port);
                }
                else
                {
                    reinterpret_cast<sockaddr_in*>(&storage)->sin_port = htons(port);
                }

                IPEndPoint endPoint = Implementation::FromNativeAddress(storage);
                bool duplicated = false;
                for (SizeType i = 0; i < results.Count(); ++i)
                {
                    if (results[i] == endPoint)
                    {
                        duplicated = true;
                        break;
                    }
                }
                if (!duplicated)
                {
                    results.PushBack(endPoint);
                }
            }

            ::freeaddrinfo(chain);
            return results;
        }

        /// <summary>解析并只取第一个端点</summary>
        /// <param name="hostName">其类型与用途由方法签名决定。</param>
        /// <param name="port">其类型与用途由方法签名决定。</param>
        /// <param name="endPoint">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool TryResolve(const char* hostName, UInt16 port, IPEndPoint& endPoint)
        {
            Collections::List<IPEndPoint> results = GetEndPoints(hostName, port);
            if (results.IsEmpty())
            {
                return false;
            }
            endPoint = results[0];
            return true;
        }

        /// <summary>
        /// 按 DnsEndPoint 解析：地址族限定 InterNetwork / InterNetworkV6 时
        /// 只保留对应族的结果，Unspecified / Unknown 则不过滤。
        /// </summary>
        /// <param name="endPoint">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<IPEndPoint> GetEndPoints(const DnsEndPoint& endPoint)
        {
            Collections::List<IPEndPoint> all =
                GetEndPoints(endPoint.Host().CStr(), endPoint.Port());
            const AddressFamily wanted = endPoint.Family();
            if (wanted != AddressFamily::InterNetwork
                && wanted != AddressFamily::InterNetworkV6)
            {
                return all;
            }

            Collections::List<IPEndPoint> filtered;
            for (SizeType i = 0; i < all.Count(); ++i)
            {
                if (all[i].Family() == wanted) { filtered.PushBack(all[i]); }
            }
            return filtered;
        }

        /// <summary>尝试完成 <c>TryResolve</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="endPoint">其类型与用途由方法签名决定。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] static bool TryResolve(const DnsEndPoint& endPoint, IPEndPoint& result)
        {
            Collections::List<IPEndPoint> resolved = GetEndPoints(endPoint);
            if (resolved.IsEmpty()) { return false; }
            result = resolved[0];
            return true;
        }

        /// <summary>本机主机名</summary>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] static String GetHostName()
        {
            char buffer[256];
            if (::gethostname(buffer, static_cast<int>(sizeof(buffer))) != 0)
            {
                return String();
            }
            buffer[sizeof(buffer) - 1] = '\0';
            return String(buffer);
        }
    };
}  // namespace ASL::Network
