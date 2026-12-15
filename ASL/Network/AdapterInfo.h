#pragma once

// ============================================================================
//  ASL/Network/AdapterInfo.h
//  本机适配器 / 地址 / 网关 / DNS / 流量统计（只读）
//
//    AdapterAddress      —— 单个单播地址 + 前缀长度 + 地址族
//    AdapterInfo         —— 一块网卡的名称、描述、MAC、速率、MTU、地址集合
//    AdapterEnumerator   —— 枚举 / 按名称查找 / 默认路由出口
//    AdapterStatistics   —— 单接口收发计数快照
//    AdapterStatsReader  —— 读取计数并按两次采样估算速率
//    NetworkEnvironment  —— 联网状态、本机 IPv4、主 DNS 后缀
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 全部接口只读：不调用 SetIfEntry / NotifyAddrChange 等任何会改变
//     接口状态或注册回调的 API。
//  2. Windows 侧统一走 GetAdaptersAddresses 与 GetIfEntry2（iphlpapi），
//     使用方需要链接 iphlpapi.lib。
//  3. 不引入 wininet：IsNetworkAvailable 直接分析适配器快照
//     （Up、非环回、带单播地址），因此不需要 InternetGetConnectedState，
//     也不会给调用方新增 wininet.lib 的链接依赖。
//  4. 不抛异常：失败时 List / FindByName / Default / Read 返回空列表或
//     false，error 用 FormatMessageW 把系统错误码翻译成可读文本；
//     成功时 error 被清空。
//  5. 所有文本均为 UTF-8（与 ASL::String 的口径一致），适配器名称直接
//     来自 FriendlyName，不用 AdapterName（后者是 {GUID} 形式）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Features.h"
#include "../Core/Types.h"
#include "../String.h"
#include "IPAddress.h"
#include "SocketPlatform.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS

    // SocketPlatform.h 已经引入 winsock2.h / windows.h 并执行过宏清理，
    // 这里再引入 IP Helper 的公开头。iphlpapi.h 会带进 netioapi.h
    // （GetIfEntry2 / MIB_IF_ROW2）与 ipifcons.h（IF_TYPE_* 常量）。
    #include <iphlpapi.h>

    // 与 ASL 其他引入点保持一致：SDK 头之后再执行一遍 ANSI/WIDE 映射宏
    // 清理，保证本头里的声明不会随 TU 的 UNICODE 设置改名。
    #include "../Internal/WindowsAnsiMapping.h"

    #include <string>

namespace ASL::Network
{
    // ========================================================================
    //  内部辅助
    // ========================================================================
    namespace AdapterDetail
    {
        /// <summary>
        /// 宽字符转 UTF-8。length 为字符数且不含结尾 NUL；text 为空或
        /// length 不为正时返回空串。
        /// </summary>
        /// <param name="text">以 UTF-16 编码的源文本，可以为 nullptr。</param>
        /// <param name="length">源文本的字符数（不含结尾 NUL）。</param>
        /// <returns>UTF-8 文本；转换失败时返回空串。</returns>
        [[nodiscard]] inline String FromWide(const wchar_t* text, int length)
        {
            if (text == nullptr || length <= 0)
            {
                return String();
            }
            const int needed = ::WideCharToMultiByte(CP_UTF8, 0, text, length,
                                                     nullptr, 0, nullptr, nullptr);
            if (needed <= 0)
            {
                return String();
            }
            std::string buffer(static_cast<std::size_t>(needed), '\0');
            const int written = ::WideCharToMultiByte(CP_UTF8, 0, text, length,
                                                      buffer.data(), needed, nullptr, nullptr);
            if (written <= 0)
            {
                return String();
            }
            return String(buffer.data(), static_cast<SizeType>(written));
        }

        /// <summary>以 NUL 结尾的宽字符串转 UTF-8；空指针或空串返回空串。</summary>
        /// <param name="text">以 NUL 结尾的 UTF-16 文本。</param>
        /// <returns>UTF-8 文本；转换失败时返回空串。</returns>
        [[nodiscard]] inline String FromWide(const wchar_t* text)
        {
            if (text == nullptr || *text == L'\0')
            {
                return String();
            }
            int length = 0;
            while (text[length] != L'\0')
            {
                ++length;
            }
            return FromWide(text, length);
        }

        /// <summary>
        /// Win32 / IP Helper 错误码转可读文本。
        /// </summary>
        /// <remarks>
        /// 正文来自 FormatMessageW，去掉系统消息尾部的空白、换行与句号；
        /// 系统没有对应描述时退回固定短语，并始终附上十进制错误码，便于定位。
        /// </remarks>
        /// <param name="operation">失败操作的名称，例如 GetAdaptersAddresses。</param>
        /// <param name="code">系统返回的错误码（ULONG / DWORD 同宽）。</param>
        /// <returns>形如 <c>GetIfEntry2: 系统找不到指定的文件。 (Win32 error 2)</c> 的文本。</returns>
        [[nodiscard]] inline String FormatWin32Error(const char* operation, ULONG code)
        {
            String result;
            if (operation != nullptr && *operation != '\0')
            {
                result += String(operation);
                result += ": ";
            }

            wchar_t buffer[1024] = {};
            DWORD length = ::FormatMessageW(
                FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                nullptr,
                code,
                0,
                buffer,
                static_cast<DWORD>(sizeof(buffer) / sizeof(buffer[0])),
                nullptr);
            if (length != 0)
            {
                while (length > 0)
                {
                    const wchar_t tail = buffer[length - 1];
                    if (tail == L'\r' || tail == L'\n' || tail == L' ' ||
                        tail == L'\t' || tail == L'.')
                    {
                        --length;
                        continue;
                    }
                    break;
                }
                result += FromWide(buffer, static_cast<int>(length));
            }
            else
            {
                result += String("unknown Win32 error");
            }

            result += " (Win32 error ";
            result += std::to_string(code).c_str();
            result += ')';
            return result;
        }

        /// <summary>
        /// 把 SOCKET_ADDRESS / NET_LUID 等结构里的原生地址转成 IPAddress。
        /// 只接受 AF_INET 与 AF_INET6，其余族返回 Family() == Unknown 的空对象。
        /// </summary>
        /// <param name="address">GetAdaptersAddresses 给出的地址条目。</param>
        /// <returns>对应地址；族不受支持时返回未知族对象。</returns>
        [[nodiscard]] inline IPAddress AddressFromSockaddr(const SOCKET_ADDRESS& address)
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

        /// <summary>
        /// 物理地址转 <c>AA-BB-CC-DD-EE-FF</c> 形式（大写十六进制、短横线分隔）。
        /// 长度大于协议规定的 8 字节时按实际长度输出；长度为 0 或指针为空
        /// 时返回空串（回环等无物理地址的接口）。
        /// </summary>
        /// <param name="address">PhysicalAddress 指向的字节数组。</param>
        /// <param name="length">有效字节数，来自 PhysicalAddressLength。</param>
        /// <returns>分隔的十六进制文本；无物理地址时为空串。</returns>
        [[nodiscard]] inline String MacText(const BYTE* address, ULONG length)
        {
            if (address == nullptr || length == 0)
            {
                return String();
            }
            static const char digits[] = "0123456789ABCDEF";
            String text;
            text.Reserve(static_cast<SizeType>(length) * 3);
            for (ULONG i = 0; i < length; ++i)
            {
                if (i != 0)
                {
                    text += '-';
                }
                text += digits[(address[i] >> 4) & 0x0F];
                text += digits[address[i] & 0x0F];
            }
            return text;
        }

        /// <summary>只折叠 ASCII 大写字母；非 ASCII 字节原样保留。</summary>
        /// <param name="value">待折叠的字符。</param>
        /// <returns>小写形式（仅 ASCII 范围内生效）。</returns>
        [[nodiscard]] inline char LowerAscii(char value) noexcept
        {
            if (value >= 'A' && value <= 'Z')
            {
                return static_cast<char>(value - 'A' + 'a');
            }
            return value;
        }

        /// <summary>
        /// 大小写不敏感的“包含”判断（ASCII 折叠），用于按名称 / 描述查找适配器。
        /// 空关键字视为匹配任意文本。
        /// </summary>
        /// <param name="text">被搜索的文本。</param>
        /// <param name="keyword">要查找的关键字。</param>
        /// <returns>keyword 为空或作为子串出现时返回 true。</returns>
        [[nodiscard]] inline bool ContainsIgnoreCase(const String& text, const String& keyword)
        {
            const SizeType keywordLength = keyword.Length();
            if (keywordLength == 0)
            {
                return true;
            }
            const SizeType textLength = text.Length();
            if (textLength < keywordLength)
            {
                return false;
            }
            for (SizeType start = 0; start + keywordLength <= textLength; ++start)
            {
                SizeType offset = 0;
                while (offset < keywordLength &&
                       LowerAscii(text[start + offset]) == LowerAscii(keyword[offset]))
                {
                    ++offset;
                }
                if (offset == keywordLength)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>
        /// 调用 GetAdaptersAddresses，按 ERROR_BUFFER_OVERFLOW 自动扩容重试。
        /// </summary>
        /// <remarks>
        /// storage 由调用方持有，成功时其中的内存就是 head 指向的链表；
        /// 因此 storage 的生命周期必须覆盖整次遍历。最多重试 8 轮，
        /// 足以覆盖接口数量在两次调用之间持续增长的极端情况。
        /// </remarks>
        /// <param name="flags">传给 GetAdaptersAddresses 的 GAA_FLAG_* 组合。</param>
        /// <param name="storage">接收原始缓冲区的字节列表。</param>
        /// <param name="head">成功时指向首个 IP_ADAPTER_ADDRESSES；失败为 nullptr。</param>
        /// <param name="errorCode">成功时为 ERROR_SUCCESS，失败时为系统错误码。</param>
        /// <returns>成功返回 true；非溢出错误或重试耗尽返回 false。</returns>
        [[nodiscard]] inline bool EnumerateRaw(ULONG flags, Collections::List<Byte>& storage,
                                               IP_ADAPTER_ADDRESSES*& head, ULONG& errorCode)
        {
            head = nullptr;
            errorCode = ERROR_SUCCESS;
            ULONG bufferSize = 16 * 1024;
            for (int attempt = 0; attempt < 8; ++attempt)
            {
                storage.Resize(static_cast<SizeType>(bufferSize));
                IP_ADAPTER_ADDRESSES* addresses =
                    reinterpret_cast<IP_ADAPTER_ADDRESSES*>(storage.Data());
                if (addresses == nullptr)
                {
                    errorCode = ERROR_NOT_ENOUGH_MEMORY;
                    return false;
                }
                const ULONG status = ::GetAdaptersAddresses(AF_UNSPEC, flags, nullptr,
                                                            addresses, &bufferSize);
                if (status == ERROR_SUCCESS)
                {
                    head = addresses;
                    return true;
                }
                errorCode = status;
                if (status != ERROR_BUFFER_OVERFLOW)
                {
                    return false;
                }
                // API 已把所需字节数写回 bufferSize，下一轮据此扩容。
            }
            return false;
        }
    }  // namespace AdapterDetail

    // ========================================================================
    //  AdapterAddress
    // ========================================================================
    /// <summary>
    /// 适配器上的一个单播地址。
    /// </summary>
    struct AdapterAddress
    {
        /// <summary>点分 IPv4 或 RFC 5952 压缩形式的 IPv6 文本（UTF-8）。</summary>
        String Address;
        /// <summary>网络前缀长度（如 IPv4 的 24、IPv6 的 64），来自 OnLinkPrefixLength。</summary>
        UInt32 PrefixLength = 0;
        /// <summary>地址族是否为 IPv6；false 表示 IPv4。</summary>
        bool IsIpv6 = false;
    };

    // ========================================================================
    //  AdapterInfo
    // ========================================================================
    /// <summary>
    /// 一块本机网卡的只读快照。
    /// </summary>
    struct AdapterInfo
    {
        /// <summary>用户可见名称，来自 FriendlyName（如“以太网”“WLAN”）。</summary>
        String Name;
        /// <summary>驱动 / 厂商描述，来自 Description。</summary>
        String Description;
        /// <summary>物理地址，形如 <c>AA-BB-CC-DD-EE-FF</c>；无物理地址（如回环）时为空。</summary>
        String MacAddress;
        /// <summary>发送链路速率，单位 bit/s，来自 TransmitLinkSpeed；未知时为 0。</summary>
        UInt64 SpeedBitsPerSecond = 0;
        /// <summary>
        /// 接口索引，来自 IfIndex；为 0 时退回 Ipv6IfIndex，
        /// 可直接传给 GetIfEntry2 / AdapterStatsReader::Read。
        /// </summary>
        UInt32 InterfaceIndex = 0;
        /// <summary>接口最大传输单元，单位字节，来自 IP_ADAPTER_ADDRESSES::Mtu。</summary>
        UInt32 Mtu = 0;
        /// <summary>OperStatus 是否为 IfOperStatusUp（链路可用，不代表已联网）。</summary>
        bool IsUp = false;
        /// <summary>IfType 是否为 IF_TYPE_SOFTWARE_LOOPBACK。</summary>
        bool IsLoopback = false;
        /// <summary>IfType 是否为 IF_TYPE_IEEE80211（Wi-Fi）。</summary>
        bool IsWireless = false;
        /// <summary>单播地址集合（IPv4 与 IPv6 混排，顺序沿用系统返回顺序）。</summary>
        Collections::List<AdapterAddress> Unicast;
        /// <summary>默认网关文本集合，仅枚举 GetAdaptersAddresses 报告的条目。</summary>
        Collections::List<String> Gateways;
        /// <summary>本接口配置的 DNS 服务器文本集合。</summary>
        Collections::List<String> DnsServers;

        /// <summary>
        /// 把快照格式化成单行可读文本，供日志与断言输出。
        /// </summary>
        /// <returns>
        /// 包含名称、描述、MAC、速率、索引、MTU、状态标志以及地址 / 网关 / DNS
        /// 列表的非空文本。适配器名与描述原样输出，不做转义。
        /// </returns>
        [[nodiscard]] String ToText() const;
    };

    // ========================================================================
    //  AdapterEnumerator
    // ========================================================================
    /// <summary>
    /// 本机适配器枚举器。所有方法都是静态的、只读且不抛异常。
    /// </summary>
    class AdapterEnumerator final
    {
    public:
        /// <summary>
        /// 枚举全部适配器（IPv4 / IPv6 双栈，包含未启用与回环接口）。
        /// </summary>
        /// <remarks>
        /// 调用 GetAdaptersAddresses(AF_UNSPEC, GAA_FLAG_INCLUDE_GATEWAYS |
        /// GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_INCLUDE_PREFIX)。
        /// 额外加上 INCLUDE_PREFIX 是为了让 OnLinkPrefixLength 有效——不加时
        /// 系统把前缀长度留作 0。缓冲区不足（ERROR_BUFFER_OVERFLOW）时按系统
        /// 回写的大小扩容重试，最多 8 轮。
        /// </remarks>
        /// <param name="error">成功时清空；失败时写入 FormatMessageW 生成的文本。</param>
        /// <returns>适配器列表；失败时为空列表，具体原因见 error。</returns>
        [[nodiscard]] static Collections::List<AdapterInfo> List(String& error)
        {
            error = String();
            Collections::List<AdapterInfo> result;

            const ULONG flags = GAA_FLAG_INCLUDE_GATEWAYS | GAA_FLAG_INCLUDE_PREFIX |
                                GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST;
            Collections::List<Byte> storage;
            IP_ADAPTER_ADDRESSES* head = nullptr;
            ULONG code = ERROR_SUCCESS;
            if (!AdapterDetail::EnumerateRaw(flags, storage, head, code))
            {
                error = AdapterDetail::FormatWin32Error("GetAdaptersAddresses", code);
                return result;
            }

            for (const IP_ADAPTER_ADDRESSES* adapter = head; adapter != nullptr;
                 adapter = adapter->Next)
            {
                AdapterInfo info;
                info.Name = AdapterDetail::FromWide(adapter->FriendlyName);
                info.Description = AdapterDetail::FromWide(adapter->Description);
                info.MacAddress = AdapterDetail::MacText(adapter->PhysicalAddress,
                                                         adapter->PhysicalAddressLength);
                info.SpeedBitsPerSecond = static_cast<UInt64>(adapter->TransmitLinkSpeed);
                info.InterfaceIndex = adapter->IfIndex != 0
                                          ? static_cast<UInt32>(adapter->IfIndex)
                                          : static_cast<UInt32>(adapter->Ipv6IfIndex);
                info.Mtu = static_cast<UInt32>(adapter->Mtu);
                info.IsUp = adapter->OperStatus == IfOperStatusUp;
                info.IsLoopback = adapter->IfType == IF_TYPE_SOFTWARE_LOOPBACK;
                info.IsWireless = adapter->IfType == IF_TYPE_IEEE80211;

                for (const IP_ADAPTER_UNICAST_ADDRESS* unicast = adapter->FirstUnicastAddress;
                     unicast != nullptr; unicast = unicast->Next)
                {
                    const IPAddress address = AdapterDetail::AddressFromSockaddr(unicast->Address);
                    if (address.Family() == AddressFamily::Unknown)
                    {
                        continue;
                    }
                    AdapterAddress entry;
                    entry.Address = address.ToString();
                    entry.PrefixLength = static_cast<UInt32>(unicast->OnLinkPrefixLength);
                    entry.IsIpv6 = address.IsIPv6();
                    info.Unicast.PushBack(std::move(entry));
                }

                for (const IP_ADAPTER_GATEWAY_ADDRESS_LH* gateway = adapter->FirstGatewayAddress;
                     gateway != nullptr; gateway = gateway->Next)
                {
                    const IPAddress address = AdapterDetail::AddressFromSockaddr(gateway->Address);
                    if (address.Family() != AddressFamily::Unknown)
                    {
                        info.Gateways.PushBack(address.ToString());
                    }
                }

                for (const IP_ADAPTER_DNS_SERVER_ADDRESS_XP* dns = adapter->FirstDnsServerAddress;
                     dns != nullptr; dns = dns->Next)
                {
                    const IPAddress address = AdapterDetail::AddressFromSockaddr(dns->Address);
                    if (address.Family() != AddressFamily::Unknown)
                    {
                        info.DnsServers.PushBack(address.ToString());
                    }
                }

                result.PushBack(std::move(info));
            }
            return result;
        }

        /// <summary>
        /// 按名称或描述的模糊匹配查找第一个适配器。
        /// </summary>
        /// <remarks>
        /// 匹配规则：忽略 ASCII 大小写，关键字作为子串出现即可。
        /// 先检查 Name（FriendlyName），再检查 Description；关键字为空时返回 false。
        /// </remarks>
        /// <param name="keyword">名称 / 描述中的子串，例如 "loopback"。</param>
        /// <param name="out">命中时写入完整快照；未命中保持不变。</param>
        /// <param name="error">成功时清空；枚举失败或没有匹配时写入原因。</param>
        /// <returns>命中返回 true；枚举失败或无匹配返回 false。</returns>
        [[nodiscard]] static bool FindByName(const String& keyword, AdapterInfo& out, String& error)
        {
            const Collections::List<AdapterInfo> adapters = List(error);
            if (!error.IsEmpty())
            {
                return false;
            }
            if (keyword.IsEmpty())
            {
                error = String("adapter keyword is empty");
                return false;
            }
            for (SizeType i = 0; i < adapters.Count(); ++i)
            {
                if (AdapterDetail::ContainsIgnoreCase(adapters[i].Name, keyword) ||
                    AdapterDetail::ContainsIgnoreCase(adapters[i].Description, keyword))
                {
                    out = adapters[i];
                    return true;
                }
            }
            error = String("no adapter matches '");
            error += keyword;
            error += '\'';
            return false;
        }

        /// <summary>
        /// 选取默认路由出口适配器。
        /// </summary>
        /// <remarks>
        /// 判定顺序按枚举顺序取第一个同时满足“IsUp、非 Loopback、至少有一个网关”
        /// 的接口。这里不读取路由表，因此多默认路由的场景下结果取决于系统的
        /// 接口顺序；对常见单出口主机与系统首选路径一致。
        /// </remarks>
        /// <param name="out">命中时写入完整快照；未命中保持不变。</param>
        /// <param name="error">成功时清空；枚举失败或没有候选时写入原因。</param>
        /// <returns>命中返回 true；失败返回 false。</returns>
        [[nodiscard]] static bool Default(AdapterInfo& out, String& error)
        {
            const Collections::List<AdapterInfo> adapters = List(error);
            if (!error.IsEmpty())
            {
                return false;
            }
            for (SizeType i = 0; i < adapters.Count(); ++i)
            {
                if (adapters[i].IsUp && !adapters[i].IsLoopback && !adapters[i].Gateways.IsEmpty())
                {
                    out = adapters[i];
                    return true;
                }
            }
            error = String("no default route adapter found");
            return false;
        }
    };

    // ========================================================================
    //  AdapterStatistics
    // ========================================================================
    /// <summary>
    /// 单个接口的累计收发计数快照（来自 MIB_IF_ROW2）。
    /// </summary>
    struct AdapterStatistics
    {
        /// <summary>累计接收字节数，来自 InOctets（单位字节，驱动统计，可能回绕）。</summary>
        UInt64 InOctets = 0;
        /// <summary>累计发送字节数，来自 OutOctets（单位字节）。</summary>
        UInt64 OutOctets = 0;
        /// <summary>累计接收单播包数，来自 InUcastPkts。</summary>
        UInt64 InUcastPackets = 0;
        /// <summary>累计发送单播包数，来自 OutUcastPkts。</summary>
        UInt64 OutUcastPackets = 0;
        /// <summary>累计接收错误数，来自 InErrors。</summary>
        UInt64 InErrors = 0;
        /// <summary>累计发送错误数，来自 OutErrors。</summary>
        UInt64 OutErrors = 0;
        /// <summary>累计接收丢弃数，来自 InDiscards。</summary>
        UInt64 InDiscards = 0;
        /// <summary>累计发送丢弃数，来自 OutDiscards。</summary>
        UInt64 OutDiscards = 0;

        /// <summary>
        /// 把计数格式化成单行可读文本，供日志与断言输出。
        /// </summary>
        /// <returns>各字段以 <c>Name=value</c> 形式用分号分隔的非空文本。</returns>
        [[nodiscard]] String ToText() const;
    };

    // ========================================================================
    //  AdapterStatsReader
    // ========================================================================
    /// <summary>
    /// 接口计数读取器。只调用 GetIfEntry2，不修改任何接口状态。
    /// </summary>
    class AdapterStatsReader final
    {
    public:
        /// <summary>
        /// 读取指定接口的累计计数。
        /// </summary>
        /// <remarks>
        /// 以 InterfaceIndex 作为键调用 GetIfEntry2；接口不存在时系统返回
        /// ERROR_FILE_NOT_FOUND / ERROR_NOT_FOUND，本方法原样翻译到 error。
        /// 输出的计数是驱动自接口创建以来的累计值，不因本调用归零。
        /// </remarks>
        /// <param name="interfaceIndex">适配器索引，取自 AdapterInfo::InterfaceIndex。</param>
        /// <param name="out">成功时写入计数快照；失败保持不变。</param>
        /// <param name="error">成功时清空；失败时写入 FormatMessageW 生成的文本。</param>
        /// <returns>接口存在且读取成功返回 true；否则 false。</returns>
        [[nodiscard]] static bool Read(UInt32 interfaceIndex, AdapterStatistics& out, String& error)
        {
            error = String();
            MIB_IF_ROW2 row = {};
            row.InterfaceIndex = static_cast<NET_IFINDEX>(interfaceIndex);
            const ULONG status = ::GetIfEntry2(&row);
            if (status != NO_ERROR)
            {
                error = AdapterDetail::FormatWin32Error("GetIfEntry2", status);
                return false;
            }

            out.InOctets = static_cast<UInt64>(row.InOctets);
            out.OutOctets = static_cast<UInt64>(row.OutOctets);
            out.InUcastPackets = static_cast<UInt64>(row.InUcastPkts);
            out.OutUcastPackets = static_cast<UInt64>(row.OutUcastPkts);
            out.InErrors = static_cast<UInt64>(row.InErrors);
            out.OutErrors = static_cast<UInt64>(row.OutErrors);
            out.InDiscards = static_cast<UInt64>(row.InDiscards);
            out.OutDiscards = static_cast<UInt64>(row.OutDiscards);
            return true;
        }

        /// <summary>
        /// 由两次采样估算平均速率。
        /// </summary>
        /// <remarks>
        /// 速率为 <c>(after - before) * 8 / (elapsedMs / 1000)</c>，单位 bit/s。
        /// 计数器在两次采样之间回绕（after 小于 before）时该方向按 0 处理，
        /// 避免负数；elapsedMs 不为正时直接失败。
        /// </remarks>
        /// <param name="before">第一次采样。</param>
        /// <param name="after">第二次采样，应晚于 before。</param>
        /// <param name="elapsedMs">两次采样的间隔，单位毫秒。</param>
        /// <param name="inBps">输出接收速率（bit/s）；失败时不变。</param>
        /// <param name="outBps">输出发送速率（bit/s）；失败时不变。</param>
        /// <returns>elapsedMs 大于 0 时返回 true，否则 false。</returns>
        [[nodiscard]] static bool Rate(const AdapterStatistics& before,
                                       const AdapterStatistics& after,
                                       Int64 elapsedMs, double& inBps, double& outBps)
        {
            if (elapsedMs <= 0)
            {
                return false;
            }
            const double seconds = static_cast<double>(elapsedMs) / 1000.0;
            const UInt64 inBytes = after.InOctets >= before.InOctets
                                       ? after.InOctets - before.InOctets
                                       : 0;
            const UInt64 outBytes = after.OutOctets >= before.OutOctets
                                        ? after.OutOctets - before.OutOctets
                                        : 0;
            inBps = static_cast<double>(inBytes) * 8.0 / seconds;
            outBps = static_cast<double>(outBytes) * 8.0 / seconds;
            return true;
        }
    };

    // ========================================================================
    //  NetworkEnvironment
    // ========================================================================
    /// <summary>
    /// 主机级网络环境快照。全部方法只读、不抛异常。
    /// </summary>
    class NetworkEnvironment final
    {
    public:
        /// <summary>
        /// 是否存在“可用”的网络连接。
        /// </summary>
        /// <remarks>
        /// 判定标准与 AdapterEnumerator::List 的快照一致：至少有一块
        /// OperStatus 为 Up、非环回、且带至少一个单播地址的接口。
        /// 这里特意不用 InternetGetConnectedState，以免给使用方新增
        /// wininet.lib 的链接依赖；因此它是“链路可用”而非“能访问互联网”
        /// 的判定，nat / 强制门户等场景可能返回 true。
        /// </remarks>
        /// <returns>存在满足条件的接口时返回 true；枚举失败返回 false。</returns>
        [[nodiscard]] static bool IsNetworkAvailable()
        {
            String error;
            const Collections::List<AdapterInfo> adapters = AdapterEnumerator::List(error);
            if (!error.IsEmpty())
            {
                return false;
            }
            for (SizeType i = 0; i < adapters.Count(); ++i)
            {
                if (adapters[i].IsUp && !adapters[i].IsLoopback && !adapters[i].Unicast.IsEmpty())
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>
        /// 本机全部 IPv4 单播地址（包含回环 127.0.0.1 与未启用接口上的地址）。
        /// </summary>
        /// <remarks>
        /// 地址按适配器枚举顺序输出，重复值只保留第一次出现。
        /// 枚举失败时返回空列表——本方法没有 error 参数，需要原因时改用
        /// AdapterEnumerator::List。
        /// </remarks>
        /// <returns>点分 IPv4 文本列表；没有地址或枚举失败时为空列表。</returns>
        [[nodiscard]] static Collections::List<String> LocalIpv4Addresses()
        {
            Collections::List<String> result;
            String error;
            const Collections::List<AdapterInfo> adapters = AdapterEnumerator::List(error);
            if (!error.IsEmpty())
            {
                return result;
            }
            for (SizeType i = 0; i < adapters.Count(); ++i)
            {
                for (SizeType j = 0; j < adapters[i].Unicast.Count(); ++j)
                {
                    const AdapterAddress& address = adapters[i].Unicast[j];
                    if (address.IsIpv6)
                    {
                        continue;
                    }
                    bool duplicated = false;
                    for (SizeType k = 0; k < result.Count(); ++k)
                    {
                        if (result[k] == address.Address)
                        {
                            duplicated = true;
                            break;
                        }
                    }
                    if (!duplicated)
                    {
                        result.PushBack(address.Address);
                    }
                }
            }
            return result;
        }

        /// <summary>
        /// 主 DNS 后缀（例如域环境中的 corp.example.com）。
        /// </summary>
        /// <remarks>
        /// 优先取默认路由出口适配器的 DnsSuffix；该字段为空时退回
        /// GetComputerNameExW(ComputerNameDnsDomain)。二者都没有配置时返回空串，
        /// 这在工作组机器上是正常结果，不是错误。
        /// </remarks>
        /// <returns>UTF-8 后缀文本；未配置时为空串。</returns>
        [[nodiscard]] static String PrimaryDnsSuffix()
        {
            const ULONG flags = GAA_FLAG_INCLUDE_GATEWAYS | GAA_FLAG_SKIP_ANYCAST |
                                GAA_FLAG_SKIP_MULTICAST;
            Collections::List<Byte> storage;
            IP_ADAPTER_ADDRESSES* head = nullptr;
            ULONG code = ERROR_SUCCESS;
            if (AdapterDetail::EnumerateRaw(flags, storage, head, code))
            {
                for (const IP_ADAPTER_ADDRESSES* adapter = head; adapter != nullptr;
                     adapter = adapter->Next)
                {
                    if (adapter->OperStatus != IfOperStatusUp ||
                        adapter->IfType == IF_TYPE_SOFTWARE_LOOPBACK)
                    {
                        continue;
                    }
                    if (adapter->FirstGatewayAddress == nullptr)
                    {
                        continue;
                    }
                    if (adapter->DnsSuffix != nullptr && *adapter->DnsSuffix != L'\0')
                    {
                        return AdapterDetail::FromWide(adapter->DnsSuffix);
                    }
                }
            }

            wchar_t buffer[256] = {};
            DWORD length = static_cast<DWORD>(sizeof(buffer) / sizeof(buffer[0]));
            if (::GetComputerNameExW(ComputerNameDnsDomain, buffer, &length) != 0 && length > 0)
            {
                return AdapterDetail::FromWide(buffer, static_cast<int>(length));
            }
            return String();
        }
    };

    // ========================================================================
    //  ToText 实现
    // ========================================================================
    /// <summary>函数 <c>ToText</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline String AdapterInfo::ToText() const
    {
        String text("Name='");
        text += Name;
        text += "'; Description='";
        text += Description;
        text += "'; Mac='";
        text += MacAddress;
        text += "'; SpeedBitsPerSecond=";
        text += std::to_string(SpeedBitsPerSecond).c_str();
        text += "; InterfaceIndex=";
        text += std::to_string(InterfaceIndex).c_str();
        text += "; Mtu=";
        text += std::to_string(Mtu).c_str();
        text += "; IsUp=";
        text += IsUp ? "true" : "false";
        text += "; IsLoopback=";
        text += IsLoopback ? "true" : "false";
        text += "; IsWireless=";
        text += IsWireless ? "true" : "false";

        text += "; Addresses=[";
        for (SizeType i = 0; i < Unicast.Count(); ++i)
        {
            if (i != 0)
            {
                text += ", ";
            }
            text += Unicast[i].Address;
            text += '/';
            text += std::to_string(Unicast[i].PrefixLength).c_str();
        }
        text += "]";

        text += "; Gateways=[";
        for (SizeType i = 0; i < Gateways.Count(); ++i)
        {
            if (i != 0)
            {
                text += ", ";
            }
            text += Gateways[i];
        }
        text += "]";

        text += "; DnsServers=[";
        for (SizeType i = 0; i < DnsServers.Count(); ++i)
        {
            if (i != 0)
            {
                text += ", ";
            }
            text += DnsServers[i];
        }
        text += ']';
        return text;
    }

    /// <summary>函数 <c>ToText</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline String AdapterStatistics::ToText() const
    {
        String text("InOctets=");
        text += std::to_string(InOctets).c_str();
        text += "; OutOctets=";
        text += std::to_string(OutOctets).c_str();
        text += "; InUcastPackets=";
        text += std::to_string(InUcastPackets).c_str();
        text += "; OutUcastPackets=";
        text += std::to_string(OutUcastPackets).c_str();
        text += "; InErrors=";
        text += std::to_string(InErrors).c_str();
        text += "; OutErrors=";
        text += std::to_string(OutErrors).c_str();
        text += "; InDiscards=";
        text += std::to_string(InDiscards).c_str();
        text += "; OutDiscards=";
        text += std::to_string(OutDiscards).c_str();
        return text;
    }
}  // namespace ASL::Network

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS
