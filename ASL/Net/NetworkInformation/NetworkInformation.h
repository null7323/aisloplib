#pragma once

// ============================================================================
//  ASL/Net/NetworkInformation/NetworkInformation.h
//  本机网络接口信息（对应 System.Net.NetworkInformation）
//
//    OperationalStatus            —— 接口状态（Up / Down / Dormant ...）
//    NetworkInterfaceType         —— 接口类型（Ethernet / Wireless80211 / Loopback ...）
//    UnicastIPAddressInformation  —— 单个单播地址 + 前缀长度
//    IPInterfaceProperties        —— 某接口的地址集合 / DNS 服务器
//    NetworkInterface             —— 一块网卡：名称、描述、状态、速率、地址
//
//  平台实现
//  --------------------------------------------------------------------------
//  * Windows：GetAdaptersAddresses（iphlpapi），需要链接 iphlpapi；
//  * POSIX：getifaddrs + inet_ntop。
//
//  用法
//  --------------------------------------------------------------------------
//      for (const NetworkInformation::NetworkInterface& nic :
//           NetworkInformation::NetworkInterface::GetAllNetworkInterfaces())
//      {
//          if (nic.Status() != NetworkInformation::OperationalStatus::Up)
//          {
//              continue;
//          }
//          for (const auto& unicast : nic.GetIPProperties().UnicastAddresses)
//          {
//              // unicast.Address / unicast.PrefixLength
//          }
//      }
//
//      bool online = NetworkInformation::NetworkInterface::GetIsNetworkAvailable();
//
//  说明
//  --------------------------------------------------------------------------
//  * 只做"读取本机配置"，不涉及路由表管理、不修改任何接口状态；
//  * 查询失败时返回空列表（与 .NET 抛 NetworkInformationException 不同，
//    这里选择让调用方用 IsEmpty 判断，避免在容器里到处 try/catch）。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../Memory/Allocator.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"
#include "../../Network/IPAddress.h"
#include "../../Network/SocketPlatform.h"

#include <cstring>

#if defined(_WIN32)
    #include <iphlpapi.h>
#else
    #include <ifaddrs.h>
    #include <net/if.h>
    #include <netinet/in.h>
    #include <sys/socket.h>
#endif

namespace ASL::Net::NetworkInformation
{
    // 地址类型复用 Network 门类的实现（与 System.Net.IPAddress 对应）
    /// <summary>别名 <c>ASL::Network::AddressFamily</c>：等价于声明中的目标类型。</summary>
    using ASL::Network::AddressFamily;
    /// <summary>别名 <c>ASL::Network::IPAddress</c>：等价于声明中的目标类型。</summary>
    using ASL::Network::IPAddress;

    // ========================================================================
    //  枚举
    // ========================================================================
    /// <summary>类型 <c>OperationalStatus</c>：职责与用法见下列公开成员。</summary>
    enum class OperationalStatus : UInt8
    {
        /// <summary>枚举值 <c>Up</c>。</summary>
        Up = 1,
        /// <summary>枚举值 <c>Down</c>。</summary>
        Down = 2,
        /// <summary>枚举值 <c>Testing</c>。</summary>
        Testing = 3,
        /// <summary>枚举值 <c>Unknown</c>。</summary>
        Unknown = 4,
        /// <summary>枚举值 <c>Dormant</c>。</summary>
        Dormant = 5,
        /// <summary>枚举值 <c>NotPresent</c>。</summary>
        NotPresent = 6,
        /// <summary>枚举值 <c>LowerLayerDown</c>。</summary>
        LowerLayerDown = 7
    };

    /// <summary>类型 <c>NetworkInterfaceType</c>：职责与用法见下列公开成员。</summary>
    enum class NetworkInterfaceType : UInt16
    {
        /// <summary>枚举值 <c>Unknown</c>。</summary>
        Unknown = 1,
        /// <summary>枚举值 <c>Ethernet</c>。</summary>
        Ethernet = 6,
        /// <summary>枚举值 <c>TokenRing</c>。</summary>
        TokenRing = 9,
        /// <summary>枚举值 <c>Fddi</c>。</summary>
        Fddi = 15,
        /// <summary>枚举值 <c>BasicIsdn</c>。</summary>
        BasicIsdn = 20,
        /// <summary>枚举值 <c>PrimaryIsdn</c>。</summary>
        PrimaryIsdn = 21,
        /// <summary>枚举值 <c>Ppp</c>。</summary>
        Ppp = 23,
        /// <summary>枚举值 <c>Loopback</c>。</summary>
        Loopback = 24,
        /// <summary>枚举值 <c>Ethernet3Megabit</c>。</summary>
        Ethernet3Megabit = 26,
        /// <summary>枚举值 <c>Slip</c>。</summary>
        Slip = 28,
        /// <summary>枚举值 <c>Atm</c>。</summary>
        Atm = 37,
        /// <summary>枚举值 <c>GenericModem</c>。</summary>
        GenericModem = 48,
        /// <summary>枚举值 <c>FastEthernetT</c>。</summary>
        FastEthernetT = 62,
        /// <summary>枚举值 <c>Isdn</c>。</summary>
        Isdn = 63,
        /// <summary>枚举值 <c>FastEthernetFx</c>。</summary>
        FastEthernetFx = 69,
        /// <summary>枚举值 <c>Wireless80211</c>。</summary>
        Wireless80211 = 71,
        /// <summary>枚举值 <c>AsymmetricDsl</c>。</summary>
        AsymmetricDsl = 94,
        /// <summary>枚举值 <c>RateAdaptDsl</c>。</summary>
        RateAdaptDsl = 95,
        /// <summary>枚举值 <c>SymmetricDsl</c>。</summary>
        SymmetricDsl = 96,
        /// <summary>枚举值 <c>VeryHighSpeedDsl</c>。</summary>
        VeryHighSpeedDsl = 97,
        /// <summary>枚举值 <c>IPOverAtm</c>。</summary>
        IPOverAtm = 114,
        /// <summary>枚举值 <c>GigabitEthernet</c>。</summary>
        GigabitEthernet = 117,
        /// <summary>枚举值 <c>Tunnel</c>。</summary>
        Tunnel = 131,
        /// <summary>枚举值 <c>MultiRateSymmetricDsl</c>。</summary>
        MultiRateSymmetricDsl = 143,
        /// <summary>枚举值 <c>HighPerformanceSerialBus</c>。</summary>
        HighPerformanceSerialBus = 144,
        /// <summary>枚举值 <c>Wman</c>。</summary>
        Wman = 237,
        /// <summary>枚举值 <c>Wwanpp</c>。</summary>
        Wwanpp = 243,
        /// <summary>枚举值 <c>Wwanpp2</c>。</summary>
        Wwanpp2 = 244
    };

    /// <summary>枚举名称（日志 / 诊断输出用）</summary>
    class NetworkInterfaceTypeExtensions
    {
    public:
        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="type">类型标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const char* Name(NetworkInterfaceType type) noexcept
        {
            switch (type)
            {
            case NetworkInterfaceType::Ethernet: return "Ethernet";
            case NetworkInterfaceType::TokenRing: return "TokenRing";
            case NetworkInterfaceType::Fddi: return "Fddi";
            case NetworkInterfaceType::Loopback: return "Loopback";
            case NetworkInterfaceType::Wireless80211: return "Wireless80211";
            case NetworkInterfaceType::GigabitEthernet: return "GigabitEthernet";
            case NetworkInterfaceType::Tunnel: return "Tunnel";
            case NetworkInterfaceType::Ppp: return "Ppp";
            case NetworkInterfaceType::Wwanpp: return "Wwanpp";
            case NetworkInterfaceType::Wwanpp2: return "Wwanpp2";
            default: return "Unknown";
            }
        }

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="status">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const char* Name(OperationalStatus status) noexcept
        {
            switch (status)
            {
            case OperationalStatus::Up: return "Up";
            case OperationalStatus::Down: return "Down";
            case OperationalStatus::Testing: return "Testing";
            case OperationalStatus::Dormant: return "Dormant";
            case OperationalStatus::NotPresent: return "NotPresent";
            case OperationalStatus::LowerLayerDown: return "LowerLayerDown";
            default: return "Unknown";
            }
        }
    };

    // ========================================================================
    //  UnicastIPAddressInformation
    // ========================================================================
    /// <summary>类型 <c>UnicastIPAddressInformation</c>：职责与用法见下列公开成员。</summary>
    class UnicastIPAddressInformation
    {
    public:
        /// <summary>保存 <c>Address</c> 的状态；类型与取值范围见声明。</summary>
        IPAddress Address;
        /// <summary>保存 <c>PrefixLength</c> 的状态；类型与取值范围见声明。</summary>
        UInt8 PrefixLength;

        /// <summary>提供 <c>UnicastIPAddressInformation</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        UnicastIPAddressInformation() noexcept
            : PrefixLength(0)
        {}

        /// <summary>提供 <c>UnicastIPAddressInformation</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <param name="prefixLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        UnicastIPAddressInformation(const IPAddress& address, UInt8 prefixLength) noexcept
            : Address(address)
            , PrefixLength(prefixLength)
        {}
    };

    // ========================================================================
    //  IPInterfaceProperties
    // ========================================================================
    /// <summary>类型 <c>IPInterfaceProperties</c>：职责与用法见下列公开成员。</summary>
    class IPInterfaceProperties
    {
    public:
        /// <summary>保存 <c>UnicastAddresses</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<UnicastIPAddressInformation> UnicastAddresses;
        /// <summary>保存 <c>DnsAddresses</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<IPAddress> DnsAddresses;

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return UnicastAddresses.IsEmpty();
        }
    };

    // ========================================================================
    //  NetworkInterface
    // ========================================================================
    /// <summary>类型 <c>NetworkInterface</c>：职责与用法见下列公开成员。</summary>
    class NetworkInterface
    {
    private:
        /// <summary>保存 <c>interfaceName</c> 的状态；类型与取值范围见声明。</summary>
        String interfaceName;
        /// <summary>保存 <c>interfaceDescription</c> 的状态；类型与取值范围见声明。</summary>
        String interfaceDescription;
        /// <summary>保存 <c>interfaceId</c> 的状态；类型与取值范围见声明。</summary>
        String interfaceId;
        /// <summary>保存 <c>interfaceType</c> 的状态；类型与取值范围见声明。</summary>
        NetworkInterfaceType interfaceType;
        /// <summary>保存 <c>status</c> 的状态；类型与取值范围见声明。</summary>
        OperationalStatus status;
        /// <summary>保存 <c>linkSpeed</c> 的状态；类型与取值范围见声明。</summary>
        Int64 linkSpeed;
        /// <summary>保存 <c>multicast</c> 的状态；类型与取值范围见声明。</summary>
        bool multicast;
        /// <summary>保存 <c>properties</c> 的状态；类型与取值范围见声明。</summary>
        IPInterfaceProperties properties;

    public:
        /// <summary>提供 <c>NetworkInterface</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        NetworkInterface()
            : interfaceType(NetworkInterfaceType::Unknown)
            , status(OperationalStatus::Unknown)
            , linkSpeed(0)
            , multicast(false)
        {}

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const noexcept { return interfaceName; }
        /// <summary>提供 <c>Description</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Description() const noexcept { return interfaceDescription; }
        /// <summary>提供 <c>Id</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Id() const noexcept { return interfaceId; }
        /// <summary>提供 <c>InterfaceType</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] NetworkInterfaceType InterfaceType() const noexcept { return interfaceType; }
        /// <summary>提供 <c>Status</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] OperationalStatus Status() const noexcept { return status; }

        /// <summary>链路速率（bit/s）；未知时为 0</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Speed() const noexcept { return linkSpeed; }

        /// <summary>提供 <c>SupportsMulticast</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool SupportsMulticast() const noexcept { return multicast; }

        /// <summary>获取 <c>GetIPProperties</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const IPInterfaceProperties& GetIPProperties() const noexcept
        {
            return properties;
        }

        /// <summary>判断 <c>IsUp</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsUp() const noexcept
        {
            return status == OperationalStatus::Up;
        }

        /// <summary>判断 <c>IsLoopback</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsLoopback() const noexcept
        {
            return interfaceType == NetworkInterfaceType::Loopback;
        }

        /// <summary>便捷：该接口上的第一个 IPv4 地址（没有则返回 IPv4 的 0.0.0.0）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] IPAddress GetFirstIPv4Address() const
        {
            const Collections::List<UnicastIPAddressInformation>& addresses = properties.UnicastAddresses;
            for (SizeType i = 0; i < addresses.Count(); ++i)
            {
                if (addresses[i].Address.IsIPv4())
                {
                    return addresses[i].Address;
                }
            }
            return IPAddress::Any();
        }

        // --------------------------------------------------------------------
        // 静态查询
        // --------------------------------------------------------------------
        /// <summary>枚举本机所有接口；失败时返回空列表</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static Collections::List<NetworkInterface> GetAllNetworkInterfaces();

        /// <summary>是否存在处于 Up 状态、非环回、且带单播地址的接口</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool GetIsNetworkAvailable()
        {
            Collections::List<NetworkInterface> interfaces = GetAllNetworkInterfaces();
            for (SizeType i = 0; i < interfaces.Count(); ++i)
            {
                if (interfaces[i].IsUp() && !interfaces[i].IsLoopback() &&
                    !interfaces[i].GetIPProperties().UnicastAddresses.IsEmpty())
                {
                    return true;
                }
            }
            return false;
        }
    };

    namespace Implementation
    {
#if defined(_WIN32)
        /// <summary>函数 <c>WideToUtf8</c>：按参数完成对应操作。</summary>
        /// <param name="text">输入参数 <c>text</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] inline String WideToUtf8(const wchar_t* text)
        {
            if (text == nullptr || *text == L'\0')
            {
                return String();
            }
            int length = ::WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
            if (length <= 1)
            {
                return String();
            }
            // length 含结尾 '\0'，减去后再转换。
            // 缓冲走分配器 + RAII：String 构造若抛异常也不会漏内存。
            Memory::ArrayOwner<char> bufferOwner(static_cast<SizeType>(length));
            char* buffer = bufferOwner.Data();
            if (buffer == nullptr)
            {
                return String();
            }
            const int written =
                ::WideCharToMultiByte(CP_UTF8, 0, text, -1, buffer, length, nullptr, nullptr);
            return written > 0 ? String(buffer, static_cast<SizeType>(written - 1)) : String();
        }

        /// <summary>从输入构造或解析出 <c>FromIfType</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="ifType">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline NetworkInterfaceType FromIfType(ULONG ifType) noexcept
        {
            switch (ifType)
            {
            case IF_TYPE_ETHERNET_CSMACD: return NetworkInterfaceType::Ethernet;
            case IF_TYPE_IEEE80211: return NetworkInterfaceType::Wireless80211;
            case IF_TYPE_SOFTWARE_LOOPBACK: return NetworkInterfaceType::Loopback;
            case IF_TYPE_TUNNEL: return NetworkInterfaceType::Tunnel;
            case IF_TYPE_PPP: return NetworkInterfaceType::Ppp;
            case IF_TYPE_ATM: return NetworkInterfaceType::Atm;
            case IF_TYPE_IEEE1394: return NetworkInterfaceType::HighPerformanceSerialBus;
            case IF_TYPE_WWANPP: return NetworkInterfaceType::Wwanpp;
            case IF_TYPE_WWANPP2: return NetworkInterfaceType::Wwanpp2;
            default: return NetworkInterfaceType::Unknown;
            }
        }

        /// <summary>从输入构造或解析出 <c>FromOperStatus</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline OperationalStatus FromOperStatus(IF_OPER_STATUS value) noexcept
        {
            switch (value)
            {
            case IfOperStatusUp: return OperationalStatus::Up;
            case IfOperStatusDown: return OperationalStatus::Down;
            case IfOperStatusTesting: return OperationalStatus::Testing;
            case IfOperStatusDormant: return OperationalStatus::Dormant;
            case IfOperStatusNotPresent: return OperationalStatus::NotPresent;
            case IfOperStatusLowerLayerDown: return OperationalStatus::LowerLayerDown;
            default: return OperationalStatus::Unknown;
            }
        }

        /// <summary>从输入构造或解析出 <c>FromSockaddr</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline IPAddress FromSockaddr(const SOCKET_ADDRESS& address)
        {
            if (address.lpSockaddr == nullptr)
            {
                return IPAddress();
            }
            if (address.lpSockaddr->sa_family == AF_INET)
            {
                const sockaddr_in* v4 = reinterpret_cast<const sockaddr_in*>(address.lpSockaddr);
                return IPAddress(AddressFamily::InterNetwork,
                                 reinterpret_cast<const Byte*>(&v4->sin_addr), 4);
            }
            if (address.lpSockaddr->sa_family == AF_INET6)
            {
                const sockaddr_in6* v6 = reinterpret_cast<const sockaddr_in6*>(address.lpSockaddr);
                return IPAddress(AddressFamily::InterNetworkV6,
                                 reinterpret_cast<const Byte*>(&v6->sin6_addr), 16,
                                 static_cast<UInt32>(v6->sin6_scope_id));
            }
            return IPAddress();
        }
#else
        /// <summary>函数 <c>FromSockaddr</c>：按参数完成对应操作。</summary>
        /// <param name="address">输入参数 <c>address</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] inline IPAddress FromSockaddr(const struct sockaddr* address)
        {
            if (address == nullptr)
            {
                return IPAddress();
            }
            if (address->sa_family == AF_INET)
            {
                const struct sockaddr_in* v4 = reinterpret_cast<const struct sockaddr_in*>(address);
                return IPAddress(AddressFamily::InterNetwork,
                                 reinterpret_cast<const Byte*>(&v4->sin_addr), 4);
            }
            if (address->sa_family == AF_INET6)
            {
                const struct sockaddr_in6* v6 = reinterpret_cast<const struct sockaddr_in6*>(address);
                return IPAddress(AddressFamily::InterNetworkV6,
                                 reinterpret_cast<const Byte*>(&v6->sin6_addr), 16,
                                 static_cast<UInt32>(v6->sin6_scope_id));
            }
            return IPAddress();
        }
#endif
    }  // namespace Implementation

    // ========================================================================
    //  实现
    // ========================================================================
#if defined(_WIN32)
    /// <summary>函数 <c>GetAllNetworkInterfaces</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline Collections::List<NetworkInterface> NetworkInterface::GetAllNetworkInterfaces()
    {
        Collections::List<NetworkInterface> result;

        const ULONG flags = GAA_FLAG_INCLUDE_PREFIX | GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST;
        ULONG bufferSize = 16 * 1024;
        Collections::List<Byte> buffer;

        IP_ADAPTER_ADDRESSES* adapters = nullptr;
        for (int attempt = 0; attempt < 4; ++attempt)
        {
            buffer.Resize(bufferSize);
            ULONG status = ::GetAdaptersAddresses(AF_UNSPEC, flags, nullptr,
                                                  reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buffer.Data()),
                                                  &bufferSize);
            if (status == ERROR_SUCCESS)
            {
                adapters = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buffer.Data());
                break;
            }
            if (status != ERROR_BUFFER_OVERFLOW)
            {
                return result;
            }
        }
        if (adapters == nullptr)
        {
            return result;
        }

        for (IP_ADAPTER_ADDRESSES* adapter = adapters; adapter != nullptr; adapter = adapter->Next)
        {
            NetworkInterface nic;
            nic.interfaceName = Implementation::WideToUtf8(adapter->FriendlyName);
            nic.interfaceDescription = Implementation::WideToUtf8(adapter->Description);
            nic.interfaceId = adapter->AdapterName != nullptr ? String(adapter->AdapterName) : String();
            nic.interfaceType = Implementation::FromIfType(adapter->IfType);
            nic.status = Implementation::FromOperStatus(adapter->OperStatus);
            nic.linkSpeed = static_cast<Int64>(adapter->TransmitLinkSpeed);
            nic.multicast = (adapter->Flags & IP_ADAPTER_NO_MULTICAST) == 0;

            for (IP_ADAPTER_UNICAST_ADDRESS* unicast = adapter->FirstUnicastAddress;
                 unicast != nullptr; unicast = unicast->Next)
            {
                IPAddress address = Implementation::FromSockaddr(unicast->Address);
                if (address.Family() == AddressFamily::Unknown)
                {
                    continue;
                }
                nic.properties.UnicastAddresses.PushBack(
                    UnicastIPAddressInformation(address,
                                                static_cast<UInt8>(unicast->OnLinkPrefixLength)));
            }

            for (IP_ADAPTER_DNS_SERVER_ADDRESS* dns = adapter->FirstDnsServerAddress;
                 dns != nullptr; dns = dns->Next)
            {
                IPAddress address = Implementation::FromSockaddr(dns->Address);
                if (address.Family() != AddressFamily::Unknown)
                {
                    nic.properties.DnsAddresses.PushBack(address);
                }
            }

            result.PushBack(std::move(nic));
        }
        return result;
    }
#else
    /// <summary>函数 <c>GetAllNetworkInterfaces</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline Collections::List<NetworkInterface> NetworkInterface::GetAllNetworkInterfaces()
    {
        Collections::List<NetworkInterface> result;

        struct ifaddrs* head = nullptr;
        if (::getifaddrs(&head) != 0 || head == nullptr)
        {
            return result;
        }

        // 同一个接口会产生多条记录（IPv4 / IPv6 / 链路层），按名字合并
        for (struct ifaddrs* entry = head; entry != nullptr; entry = entry->ifa_next)
        {
            if (entry->ifa_name == nullptr || entry->ifa_addr == nullptr)
            {
                continue;
            }
            String name(entry->ifa_name);
            SizeType index = InvalidIndex;
            for (SizeType i = 0; i < result.Count(); ++i)
            {
                if (result[i].Name() == name)
                {
                    index = i;
                    break;
                }
            }
            if (index == InvalidIndex)
            {
                NetworkInterface nic;
                nic.interfaceName = name;
                nic.interfaceDescription = name;
                nic.interfaceId = name;
                nic.status = (entry->ifa_flags & IFF_UP) != 0 ? OperationalStatus::Up
                                                              : OperationalStatus::Down;
                nic.multicast = (entry->ifa_flags & IFF_MULTICAST) != 0;
                nic.interfaceType = (entry->ifa_flags & IFF_LOOPBACK) != 0
                    ? NetworkInterfaceType::Loopback
                    : NetworkInterfaceType::Ethernet;
                result.PushBack(std::move(nic));
                index = result.Count() - 1;
            }

            IPAddress address = Implementation::FromSockaddr(entry->ifa_addr);
            if (address.Family() == AddressFamily::Unknown)
            {
                continue;
            }
            // getifaddrs 不直接给出前缀长度，这里用 0 表示"未知"
            result[index].properties.UnicastAddresses.PushBack(
                UnicastIPAddressInformation(address, 0));
        }

        ::freeifaddrs(head);
        return result;
    }
#endif
}  // namespace ASL::Net::NetworkInformation
