#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/NetworkInterfaces.h
//  本机网络接口枚举（GetAdaptersAddresses 薄封装）
//
//  只读快照，不做任何配置修改：
//    * Enumerate(includeLoopback) —— 逐个适配器给出名称/描述/索引/类型/
//      MTU/链路速率/运行状态/MAC 与 IPv4 地址文本；
//    * TryFind(name)             —— 按友好名（缺失时退回描述）线性查找；
//    * CountUp(includeLoopback)   —— 统计 OperStatus == Up 的接口数。
//  地址文本只格式化 IPv4（避免为了 inet_ntop 把 winsock 头拖进平台层），
//  IPv6 仅通过 HasIPv6 标记存在性。
// ============================================================================

#include "Internal/Api.h"
#include "../../Core/Types.h"
#include "../../Collections/List.h"
#include "../../String.h"

#include <cstdio>
#include <string>
#include <vector>

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

namespace ASL::OSLibrary::Windows
{
    /// <summary>一个网络接口的只读快照。</summary>
    struct NetworkInterfaceInfo final
    {
        /// <summary>友好名（FriendlyName；为空时退回描述）。</summary>
        String Name;
        /// <summary>驱动描述（设备管理器中的名称）。</summary>
        String Description;
        /// <summary>接口索引（IfIndex）。</summary>
        UInt32 Index = 0;
        /// <summary>IANA 接口类型（IF_TYPE_*；以太网 6、回环 24、Wi-Fi 71）。</summary>
        UInt32 IfType = 0;
        /// <summary>最大传输单元。</summary>
        UInt32 Mtu = 0;
        /// <summary>发送链路速率（bit/s；未知为 0）。</summary>
        UInt64 Speed = 0;
        /// <summary>介质访问控制地址（"AA-BB-CC-DD-EE-FF"；无物理地址为空串）。</summary>
        String MacAddress;
        /// <summary>IPv4 单播地址文本（不含前缀长度）。</summary>
        Collections::List<String> IPv4Addresses;
        /// <summary>是否存在 IPv6 单播地址。</summary>
        bool HasIPv6 = false;
        /// <summary>是否处于 Up 状态（IfOperStatusUp）。</summary>
        bool IsUp = false;
        /// <summary>是否为软件回环接口（IF_TYPE_SOFTWARE_LOOPBACK）。</summary>
        bool IsLoopback = false;

        /// <summary>是否至少有一个 IPv4 地址。</summary>
        /// <returns>有地址返回 true。</returns>
        [[nodiscard]] bool HasIPv4() const noexcept { return !IPv4Addresses.IsEmpty(); }
    };

    /// <summary>本机网络接口静态门面。</summary>
    class NetworkInterfaces final
    {
    public:
        /// <summary>构造 <c>NetworkInterfaces</c>：按参数初始化实例。</summary>
        NetworkInterfaces() = delete;

        /// <summary>枚举全部网络接口（含未连接/虚拟适配器）。</summary>
        /// <param name="includeLoopback">是否包含软件回环接口。</param>
        /// <returns>接口快照列表；API 失败时为空。</returns>
        [[nodiscard]] static Collections::List<NetworkInterfaceInfo> Enumerate(
            bool includeLoopback = true)
        {
            Collections::List<NetworkInterfaceInfo> interfaces;
            std::vector<BYTE> buffer(16 * 1024, 0);
            ULONG size = static_cast<ULONG>(buffer.size());
            ULONG status = ERROR_BUFFER_OVERFLOW;
            for (Int32 attempt = 0; attempt < 3; ++attempt)
            {
                status = ::GetAdaptersAddresses(
                    AF_UNSPEC,
                    GAA_FLAG_INCLUDE_PREFIX | GAA_FLAG_SKIP_ANYCAST |
                        GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER,
                    nullptr, reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buffer.data()), &size);
                if (status == ERROR_SUCCESS) { break; }
                if (status != ERROR_BUFFER_OVERFLOW) { return interfaces; }
                buffer.resize(static_cast<SizeType>(size), 0);
            }
            if (status != ERROR_SUCCESS) { return interfaces; }

            const auto* entry =
                reinterpret_cast<const IP_ADAPTER_ADDRESSES*>(buffer.data());
            for (; entry != nullptr; entry = entry->Next)
            {
                NetworkInterfaceInfo info;
                info.Name = Internal::Narrow(entry->FriendlyName);
                info.Description = Internal::Narrow(entry->Description);
                if (info.Name.IsEmpty()) { info.Name = info.Description; }
                info.Index = entry->IfIndex;
                info.IfType = entry->IfType;
                info.Mtu = entry->Mtu;
                info.Speed = static_cast<UInt64>(entry->TransmitLinkSpeed);
                info.IsUp = entry->OperStatus == IfOperStatusUp;
                info.IsLoopback = entry->IfType == IF_TYPE_SOFTWARE_LOOPBACK;
                info.MacAddress = FormatMac(entry->PhysicalAddress,
                                            entry->PhysicalAddressLength);
                for (const IP_ADAPTER_UNICAST_ADDRESS* unicast = entry->FirstUnicastAddress;
                     unicast != nullptr; unicast = unicast->Next)
                {
                    if (unicast->Address.lpSockaddr == nullptr) { continue; }
                    if (unicast->Address.lpSockaddr->sa_family == AF_INET)
                    {
                        info.IPv4Addresses.PushBack(FormatIPv4(unicast->Address.lpSockaddr));
                    }
                    else if (unicast->Address.lpSockaddr->sa_family == AF_INET6)
                    {
                        info.HasIPv6 = true;
                    }
                }
                if (info.IsLoopback && !includeLoopback) { continue; }
                interfaces.PushBack(std::move(info));
            }
            return interfaces;
        }

        /// <summary>按名称（友好名或描述）查找接口。</summary>
        /// <param name="name">名称。</param>
        /// <param name="result">命中的快照。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool TryFind(const String& name,
                                          NetworkInterfaceInfo& result)
        {
            if (name.IsEmpty()) { return false; }
            for (const NetworkInterfaceInfo& info : Enumerate(true))
            {
                if (info.Name == name || info.Description == name)
                {
                    result = info;
                    return true;
                }
            }
            return false;
        }

        /// <summary>统计处于 Up 状态的接口数。</summary>
        /// <param name="includeLoopback">是否包含软件回环接口。</param>
        /// <returns>数量。</returns>
        [[nodiscard]] static SizeType CountUp(bool includeLoopback = true)
        {
            SizeType count = 0;
            for (const NetworkInterfaceInfo& info : Enumerate(includeLoopback))
            {
                if (info.IsUp) { ++count; }
            }
            return count;
        }

    private:
        /// <summary>把 MAC 字节格式化成 "AA-BB-..."。</summary>
        /// <param name="bytes">地址字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>文本；无地址时为空串。</returns>
        [[nodiscard]] static String FormatMac(const BYTE* bytes, ULONG length)
        {
            if (bytes == nullptr || length == 0) { return String(); }
            const ULONG limit = length < 16 ? length : 16;
            std::string text;
            text.reserve(static_cast<SizeType>(limit) * 3);
            char cell[4] = {};
            for (ULONG index = 0; index < limit; ++index)
            {
                std::snprintf(cell, sizeof(cell), "%02X", bytes[index]);
                if (index > 0) { text.push_back('-'); }
                text.append(cell, 2);
            }
            return String(text.c_str(), static_cast<SizeType>(text.size()));
        }

        /// <summary>格式化 IPv4 地址。</summary>
        /// <param name="address">sockaddr 指针（调用方保证 AF_INET）。</param>
        /// <returns>点分十进制文本。</returns>
        [[nodiscard]] static String FormatIPv4(const sockaddr* address)
        {
            const auto* ipv4 = reinterpret_cast<const sockaddr_in*>(address);
            const auto* bytes = reinterpret_cast<const UInt8*>(&ipv4->sin_addr);
            char buffer[24] = {};
            std::snprintf(buffer, sizeof(buffer), "%u.%u.%u.%u",
                          static_cast<unsigned>(bytes[0]),
                          static_cast<unsigned>(bytes[1]),
                          static_cast<unsigned>(bytes[2]),
                          static_cast<unsigned>(bytes[3]));
            return String(buffer);
        }
    };
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
