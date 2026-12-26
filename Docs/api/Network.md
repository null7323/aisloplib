# ASL API 参考 · Network

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 11 |
| 类型 / 别名 | 30 |
| 方法 / 函数 | 194 |
| 字段 | 46 |
| 枚举值 | 43 |
| 符号总数 | 313 |
| 已文档化 | 313 |

## 头文件

- `ASL/Network/AdapterInfo.h`
- `ASL/Network/Dns.h`
- `ASL/Network/DnsClient.h`
- `ASL/Network/EndPoint.h`
- `ASL/Network/IPAddress.h`
- `ASL/Network/Network.h`
- `ASL/Network/ProtocolPerfKernels.h`
- `ASL/Network/Socket.h`
- `ASL/Network/SocketPlatform.h`
- `ASL/Network/Tcp.h`
- `ASL/Network/Udp.h`

## ASL/Network/AdapterInfo.h

#### `FromWide`（方法）

```cpp
inline String FromWide(const wchar_t* text, int length)
```

宽字符转 UTF-8。length 为字符数且不含结尾 NUL；text 为空或 length 不为正时返回空串。

- 参数 `text`：以 UTF-16 编码的源文本，可以为 nullptr。
- 参数 `length`：源文本的字符数（不含结尾 NUL）。
- 返回：UTF-8 文本；转换失败时返回空串。
#### `FromWide`（方法）

```cpp
inline String FromWide(const wchar_t* text)
```

以 NUL 结尾的宽字符串转 UTF-8；空指针或空串返回空串。

- 参数 `text`：以 NUL 结尾的 UTF-16 文本。
- 返回：UTF-8 文本；转换失败时返回空串。
#### `FormatWin32Error`（方法）

```cpp
inline String FormatWin32Error(const char* operation, ULONG code)
```

Win32 / IP Helper 错误码转可读文本。

- 参数 `operation`：失败操作的名称，例如 GetAdaptersAddresses。
- 参数 `code`：系统返回的错误码（ULONG / DWORD 同宽）。
- 返回：形如 `GetIfEntry2: 系统找不到指定的文件。 (Win32 error 2)` 的文本。
- 说明：正文来自 FormatMessageW，去掉系统消息尾部的空白、换行与句号； 系统没有对应描述时退回固定短语，并始终附上十进制错误码，便于定位。
#### `AddressFromSockaddr`（方法）

```cpp
inline IPAddress AddressFromSockaddr(const SOCKET_ADDRESS& address)
```

把 SOCKET_ADDRESS / NET_LUID 等结构里的原生地址转成 IPAddress。 只接受 AF_INET 与 AF_INET6，其余族返回 Family() == Unknown 的空对象。

- 参数 `address`：GetAdaptersAddresses 给出的地址条目。
- 返回：对应地址；族不受支持时返回未知族对象。
#### `MacText`（方法）

```cpp
inline String MacText(const BYTE* address, ULONG length)
```

物理地址转 `AA-BB-CC-DD-EE-FF` 形式（大写十六进制、短横线分隔）。 长度大于协议规定的 8 字节时按实际长度输出；长度为 0 或指针为空 时返回空串（回环等无物理地址的接口）。

- 参数 `address`：PhysicalAddress 指向的字节数组。
- 参数 `length`：有效字节数，来自 PhysicalAddressLength。
- 返回：分隔的十六进制文本；无物理地址时为空串。
#### `LowerAscii`（方法）

```cpp
inline char LowerAscii(char value) noexcept
```

只折叠 ASCII 大写字母；非 ASCII 字节原样保留。

- 参数 `value`：待折叠的字符。
- 返回：小写形式（仅 ASCII 范围内生效）。
#### `ContainsIgnoreCase`（方法）

```cpp
inline bool ContainsIgnoreCase(const String& text, const String& keyword)
```

大小写不敏感的“包含”判断（ASCII 折叠），用于按名称 / 描述查找适配器。 空关键字视为匹配任意文本。

- 参数 `text`：被搜索的文本。
- 参数 `keyword`：要查找的关键字。
- 返回：keyword 为空或作为子串出现时返回 true。
#### `EnumerateRaw`（方法）

```cpp
inline bool EnumerateRaw(ULONG flags, Collections::List<Byte>& storage, IP_ADAPTER_ADDRESSES*& head, ULONG& errorCode)
```

调用 GetAdaptersAddresses，按 ERROR_BUFFER_OVERFLOW 自动扩容重试。

- 参数 `flags`：传给 GetAdaptersAddresses 的 GAA_FLAG_* 组合。
- 参数 `storage`：接收原始缓冲区的字节列表。
- 参数 `head`：成功时指向首个 IP_ADAPTER_ADDRESSES；失败为 nullptr。
- 参数 `errorCode`：成功时为 ERROR_SUCCESS，失败时为系统错误码。
- 返回：成功返回 true；非溢出错误或重试耗尽返回 false。
- 说明：storage 由调用方持有，成功时其中的内存就是 head 指向的链表； 因此 storage 的生命周期必须覆盖整次遍历。最多重试 8 轮， 足以覆盖接口数量在两次调用之间持续增长的极端情况。
#### `AdapterAddress`（类型）

```cpp
struct AdapterAddress {
```

适配器上的一个单播地址。

#### `AdapterAddress::Address`（字段）

```cpp
String Address
```

点分 IPv4 或 RFC 5952 压缩形式的 IPv6 文本（UTF-8）。

#### `AdapterAddress::PrefixLength`（字段）

```cpp
UInt32 PrefixLength
```

网络前缀长度（如 IPv4 的 24、IPv6 的 64），来自 OnLinkPrefixLength。

#### `AdapterAddress::IsIpv6`（字段）

```cpp
bool IsIpv6 = false
```

地址族是否为 IPv6；false 表示 IPv4。

#### `AdapterInfo`（类型）

```cpp
struct AdapterInfo {
```

一块本机网卡的只读快照。

#### `AdapterInfo::Name`（字段）

```cpp
String Name
```

用户可见名称，来自 FriendlyName（如“以太网”“WLAN”）。

#### `AdapterInfo::Description`（字段）

```cpp
String Description
```

驱动 / 厂商描述，来自 Description。

#### `AdapterInfo::MacAddress`（字段）

```cpp
String MacAddress
```

物理地址，形如 `AA-BB-CC-DD-EE-FF`；无物理地址（如回环）时为空。

#### `AdapterInfo::SpeedBitsPerSecond`（字段）

```cpp
UInt64 SpeedBitsPerSecond
```

发送链路速率，单位 bit/s，来自 TransmitLinkSpeed；未知时为 0。

#### `AdapterInfo::InterfaceIndex`（字段）

```cpp
UInt32 InterfaceIndex
```

接口索引，来自 IfIndex；为 0 时退回 Ipv6IfIndex， 可直接传给 GetIfEntry2 / AdapterStatsReader::Read。

#### `AdapterInfo::Mtu`（字段）

```cpp
UInt32 Mtu
```

接口最大传输单元，单位字节，来自 IP_ADAPTER_ADDRESSES::Mtu。

#### `AdapterInfo::IsUp`（字段）

```cpp
bool IsUp = false
```

OperStatus 是否为 IfOperStatusUp（链路可用，不代表已联网）。

#### `AdapterInfo::IsLoopback`（字段）

```cpp
bool IsLoopback = false
```

IfType 是否为 IF_TYPE_SOFTWARE_LOOPBACK。

#### `AdapterInfo::IsWireless`（字段）

```cpp
bool IsWireless = false
```

IfType 是否为 IF_TYPE_IEEE80211（Wi-Fi）。

#### `AdapterInfo::Unicast`（字段）

```cpp
Collections::List<AdapterAddress> Unicast
```

单播地址集合（IPv4 与 IPv6 混排，顺序沿用系统返回顺序）。

#### `AdapterInfo::Gateways`（字段）

```cpp
Collections::List<String> Gateways
```

默认网关文本集合，仅枚举 GetAdaptersAddresses 报告的条目。

#### `AdapterInfo::DnsServers`（字段）

```cpp
Collections::List<String> DnsServers
```

本接口配置的 DNS 服务器文本集合。

#### `AdapterInfo::ToText`（方法）

```cpp
String ToText() const
```

把快照格式化成单行可读文本，供日志与断言输出。

- 返回：包含名称、描述、MAC、速率、索引、MTU、状态标志以及地址 / 网关 / DNS 列表的非空文本。适配器名与描述原样输出，不做转义。
#### `AdapterEnumerator`（类型）

```cpp
class AdapterEnumerator final {
```

本机适配器枚举器。所有方法都是静态的、只读且不抛异常。

#### `AdapterEnumerator::List`（方法）

```cpp
static Collections::List<AdapterInfo> List(String& error)
```

枚举全部适配器（IPv4 / IPv6 双栈，包含未启用与回环接口）。

- 参数 `error`：成功时清空；失败时写入 FormatMessageW 生成的文本。
- 返回：适配器列表；失败时为空列表，具体原因见 error。
- 说明：调用 GetAdaptersAddresses(AF_UNSPEC, GAA_FLAG_INCLUDE_GATEWAYS | GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_INCLUDE_PREFIX)。 额外加上 INCLUDE_PREFIX 是为了让 OnLinkPrefixLength 有效——不加时 系统把前缀长度留作 0。缓冲区不足（ERROR_BUFFER_OVERFLOW）时按系统 回写的大小扩容重试，最多 8 轮。
#### `AdapterEnumerator::FindByName`（方法）

```cpp
static bool FindByName(const String& keyword, AdapterInfo& out, String& error)
```

按名称或描述的模糊匹配查找第一个适配器。

- 参数 `keyword`：名称 / 描述中的子串，例如 "loopback"。
- 参数 `out`：命中时写入完整快照；未命中保持不变。
- 参数 `error`：成功时清空；枚举失败或没有匹配时写入原因。
- 返回：命中返回 true；枚举失败或无匹配返回 false。
- 说明：匹配规则：忽略 ASCII 大小写，关键字作为子串出现即可。 先检查 Name（FriendlyName），再检查 Description；关键字为空时返回 false。
#### `AdapterEnumerator::Default`（方法）

```cpp
static bool Default(AdapterInfo& out, String& error)
```

选取默认路由出口适配器。

- 参数 `out`：命中时写入完整快照；未命中保持不变。
- 参数 `error`：成功时清空；枚举失败或没有候选时写入原因。
- 返回：命中返回 true；失败返回 false。
- 说明：判定顺序按枚举顺序取第一个同时满足“IsUp、非 Loopback、至少有一个网关” 的接口。这里不读取路由表，因此多默认路由的场景下结果取决于系统的 接口顺序；对常见单出口主机与系统首选路径一致。
#### `AdapterStatistics`（类型）

```cpp
struct AdapterStatistics {
```

单个接口的累计收发计数快照（来自 MIB_IF_ROW2）。

#### `AdapterStatistics::InOctets`（字段）

```cpp
UInt64 InOctets
```

累计接收字节数，来自 InOctets（单位字节，驱动统计，可能回绕）。

#### `AdapterStatistics::OutOctets`（字段）

```cpp
UInt64 OutOctets
```

累计发送字节数，来自 OutOctets（单位字节）。

#### `AdapterStatistics::InUcastPackets`（字段）

```cpp
UInt64 InUcastPackets
```

累计接收单播包数，来自 InUcastPkts。

#### `AdapterStatistics::OutUcastPackets`（字段）

```cpp
UInt64 OutUcastPackets
```

累计发送单播包数，来自 OutUcastPkts。

#### `AdapterStatistics::InErrors`（字段）

```cpp
UInt64 InErrors
```

累计接收错误数，来自 InErrors。

#### `AdapterStatistics::OutErrors`（字段）

```cpp
UInt64 OutErrors
```

累计发送错误数，来自 OutErrors。

#### `AdapterStatistics::InDiscards`（字段）

```cpp
UInt64 InDiscards
```

累计接收丢弃数，来自 InDiscards。

#### `AdapterStatistics::OutDiscards`（字段）

```cpp
UInt64 OutDiscards
```

累计发送丢弃数，来自 OutDiscards。

#### `AdapterStatistics::ToText`（方法）

```cpp
String ToText() const
```

把计数格式化成单行可读文本，供日志与断言输出。

- 返回：各字段以 `Name=value` 形式用分号分隔的非空文本。
#### `AdapterStatsReader`（类型）

```cpp
class AdapterStatsReader final {
```

接口计数读取器。只调用 GetIfEntry2，不修改任何接口状态。

#### `AdapterStatsReader::Read`（方法）

```cpp
static bool Read(UInt32 interfaceIndex, AdapterStatistics& out, String& error)
```

读取指定接口的累计计数。

- 参数 `interfaceIndex`：适配器索引，取自 AdapterInfo::InterfaceIndex。
- 参数 `out`：成功时写入计数快照；失败保持不变。
- 参数 `error`：成功时清空；失败时写入 FormatMessageW 生成的文本。
- 返回：接口存在且读取成功返回 true；否则 false。
- 说明：以 InterfaceIndex 作为键调用 GetIfEntry2；接口不存在时系统返回 ERROR_FILE_NOT_FOUND / ERROR_NOT_FOUND，本方法原样翻译到 error。 输出的计数是驱动自接口创建以来的累计值，不因本调用归零。
#### `AdapterStatsReader::Rate`（方法）

```cpp
static bool Rate(const AdapterStatistics& before, const AdapterStatistics& after, Int64 elapsedMs, double& inBps, double& outBps)
```

由两次采样估算平均速率。

- 参数 `before`：第一次采样。
- 参数 `after`：第二次采样，应晚于 before。
- 参数 `elapsedMs`：两次采样的间隔，单位毫秒。
- 参数 `inBps`：输出接收速率（bit/s）；失败时不变。
- 参数 `outBps`：输出发送速率（bit/s）；失败时不变。
- 返回：elapsedMs 大于 0 时返回 true，否则 false。
- 说明：速率为 `(after - before) * 8 / (elapsedMs / 1000)`，单位 bit/s。 计数器在两次采样之间回绕（after 小于 before）时该方向按 0 处理， 避免负数；elapsedMs 不为正时直接失败。
#### `NetworkEnvironment`（类型）

```cpp
class NetworkEnvironment final {
```

主机级网络环境快照。全部方法只读、不抛异常。

#### `NetworkEnvironment::IsNetworkAvailable`（方法）

```cpp
static bool IsNetworkAvailable()
```

是否存在“可用”的网络连接。

- 返回：存在满足条件的接口时返回 true；枚举失败返回 false。
- 说明：判定标准与 AdapterEnumerator::List 的快照一致：至少有一块 OperStatus 为 Up、非环回、且带至少一个单播地址的接口。 这里特意不用 InternetGetConnectedState，以免给使用方新增 wininet.lib 的链接依赖；因此它是“链路可用”而非“能访问互联网” 的判定，nat / 强制门户等场景可能返回 true。
#### `NetworkEnvironment::LocalIpv4Addresses`（方法）

```cpp
static Collections::List<String> LocalIpv4Addresses()
```

本机全部 IPv4 单播地址（包含回环 127.0.0.1 与未启用接口上的地址）。

- 返回：点分 IPv4 文本列表；没有地址或枚举失败时为空列表。
- 说明：地址按适配器枚举顺序输出，重复值只保留第一次出现。 枚举失败时返回空列表——本方法没有 error 参数，需要原因时改用 AdapterEnumerator::List。
#### `NetworkEnvironment::PrimaryDnsSuffix`（方法）

```cpp
static String PrimaryDnsSuffix()
```

主 DNS 后缀（例如域环境中的 corp.example.com）。

- 返回：UTF-8 后缀文本；未配置时为空串。
- 说明：优先取默认路由出口适配器的 DnsSuffix；该字段为空时退回 GetComputerNameExW(ComputerNameDnsDomain)。二者都没有配置时返回空串， 这在工作组机器上是正常结果，不是错误。
#### `ToText`（方法）

```cpp
inline String AdapterInfo::ToText() const
```

函数 `ToText`：按参数完成对应操作。

- 返回：操作结果。
#### `ToText`（方法）

```cpp
inline String AdapterStatistics::ToText() const
```

函数 `ToText`：按参数完成对应操作。

- 返回：操作结果。
## ASL/Network/Dns.h

#### `Dns`（类型）

```cpp
class Dns {
```

类型 `Dns`：职责与用法见下列公开成员。

#### `Dns::GetEndPoints`（方法）

```cpp
static Collections::List<IPEndPoint> GetEndPoints(const char* hostName, UInt16 port)
```

解析主机名，返回所有端点（失败时返回空列表）

- 参数 `hostName`：其类型与用途由方法签名决定。
- 参数 `port`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dns::TryResolve`（方法）

```cpp
static bool TryResolve(const char* hostName, UInt16 port, IPEndPoint& endPoint)
```

解析并只取第一个端点

- 参数 `hostName`：其类型与用途由方法签名决定。
- 参数 `port`：其类型与用途由方法签名决定。
- 参数 `endPoint`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dns::GetEndPoints`（方法）

```cpp
static Collections::List<IPEndPoint> GetEndPoints(const DnsEndPoint& endPoint)
```

按 DnsEndPoint 解析：地址族限定 InterNetwork / InterNetworkV6 时 只保留对应族的结果，Unspecified / Unknown 则不过滤。

- 参数 `endPoint`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dns::TryResolve`（方法）

```cpp
static bool TryResolve(const DnsEndPoint& endPoint, IPEndPoint& result)
```

尝试完成 `TryResolve` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `endPoint`：其类型与用途由方法签名决定。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Dns::GetHostName`（方法）

```cpp
static String GetHostName()
```

本机主机名

- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
## ASL/Network/DnsClient.h

#### `DnsRecordType`（类型）

```cpp
enum class DnsRecordType : UInt16 {
```

DNS 记录类型（常用子集）。

#### `A`（枚举值）

```cpp
A = 1
```

IPv4 地址。

#### `Ns`（枚举值）

```cpp
Ns = 2
```

权威名称服务器。

#### `CName`（枚举值）

```cpp
CName = 5
```

规范名称。

#### `Soa`（枚举值）

```cpp
Soa = 6
```

权威区起始。

#### `Ptr`（枚举值）

```cpp
Ptr = 12
```

反向指针。

#### `Mx`（枚举值）

```cpp
Mx = 15
```

邮件交换。

#### `Txt`（枚举值）

```cpp
Txt = 16
```

文本。

#### `Aaaa`（枚举值）

```cpp
Aaaa = 28
```

IPv6 地址（RFC 3596）。

#### `Srv`（枚举值）

```cpp
Srv = 33
```

服务定位（RFC 2782）。

#### `Caa`（枚举值）

```cpp
Caa = 257
```

证书颁发机构授权（RFC 8659）。

#### `DnsResponseCode`（类型）

```cpp
enum class DnsResponseCode : UInt8 {
```

DNS 响应码（RCODE）。

#### `NoError`（枚举值）

```cpp
NoError = 0
```

无错误。

#### `FormatError`（枚举值）

```cpp
FormatError = 1
```

格式错误。

#### `ServerFailure`（枚举值）

```cpp
ServerFailure = 2
```

服务器失败。

#### `NameError`（枚举值）

```cpp
NameError = 3
```

域名不存在（NXDOMAIN）。

#### `NotImplemented`（枚举值）

```cpp
NotImplemented = 4
```

未实现。

#### `Refused`（枚举值）

```cpp
Refused = 5
```

拒绝。

#### `DnsQuestion`（类型）

```cpp
struct DnsQuestion {
```

问题区条目。

#### `DnsQuestion::Name`（字段）

```cpp
String Name
```

查询名（已解压的点分形式）。

#### `DnsQuestion::Type`（字段）

```cpp
UInt16 Type = 1
```

记录类型。

#### `DnsQuestion::Class`（字段）

```cpp
UInt16 Class = 1
```

类（通常 1 = IN）。

#### `DnsResourceRecord`（类型）

```cpp
struct DnsResourceRecord {
```

资源记录。

#### `DnsResourceRecord::Name`（字段）

```cpp
String Name
```

记录名（已解压）。

#### `DnsResourceRecord::Type`（字段）

```cpp
UInt16 Type = 1
```

记录类型。

#### `DnsResourceRecord::Class`（字段）

```cpp
UInt16 Class = 1
```

类。

#### `DnsResourceRecord::Ttl`（字段）

```cpp
UInt32 Ttl
```

生存时间（秒）。

#### `DnsResourceRecord::Rdata`（字段）

```cpp
Collections::List<Byte> Rdata
```

Rdata 原始字节。

#### `DnsResourceRecord::RdataOffset`（字段）

```cpp
SizeType RdataOffset
```

Rdata 在完整报文里的绝对偏移（解码时填写； 供 CNAME / MX / SRV 等解析压缩指针使用；手工构造的记录为 0）。

#### `DnsResourceRecord::TryGetAddress`（方法）

```cpp
bool TryGetAddress(IPAddress& address) const
```

把 Rdata 解释为 IPv4 地址（仅 A 记录）。

- 参数 `address`：输出地址。
- 返回：类型不符或长度不对时 false。
#### `DnsResourceRecord::TryGetDomainName`（方法）

```cpp
bool TryGetDomainName(const Collections::List<Byte>& message, String& name) const
```

把 Rdata 解释为域名（CNAME / NS / PTR）。

- 参数 `message`：完整报文字节（供指针压缩解引用）。
- 参数 `name`：输出域名。
- 返回：类型不符或解压失败时 false。
#### `DnsResourceRecord::TryGetTexts`（方法）

```cpp
bool TryGetTexts(Collections::List<String>& texts) const
```

把 Rdata 解释为 TXT 字符串集（每段一串）。

- 参数 `texts`：输出字符串列表。
- 返回：类型不符或段长非法时 false。
#### `DnsResourceRecord::TryGetMailExchange`（方法）

```cpp
bool TryGetMailExchange(const Collections::List<Byte>& message, UInt16& preference, String& exchange) const
```

把 Rdata 解释为 MX（优先级 + 交换主机）。

- 参数 `message`：完整报文（解压缩用）。
- 参数 `preference`：输出优先级。
- 参数 `exchange`：输出交换主机名。
- 返回：是否成功。
#### `DnsResourceRecord::TryGetService`（方法）

```cpp
bool TryGetService(const Collections::List<Byte>& message, UInt16& priority, UInt16& weight, UInt16& port, String& target) const
```

把 Rdata 解释为 SRV（优先级 权重 端口 目标）。

- 参数 `message`：完整报文（解压缩用）。
- 参数 `priority`：输出优先级。
- 参数 `weight`：输出权重。
- 参数 `port`：输出端口。
- 参数 `target`：输出目标主机。
- 返回：是否成功。
#### `DnsResourceRecord::DecodeName`（方法）

```cpp
static bool DecodeName(const Byte* message, SizeType messageLength, SizeType& position, String& output)
```

解压域名字符串（支持 RFC 1035 指针压缩；跟随深度限 32）。

- 参数 `message`：完整报文。
- 参数 `messageLength`：报文长度。
- 参数 `position`：起点偏移（成功后移动到 Rdata 内的下一个元素；指针跳转不推进）。
- 参数 `output`：输出点分域名。
- 返回：是否成功。
#### `DnsMessage`（类型）

```cpp
class DnsMessage final {
```

类型 `DnsMessage`：职责与用法见下列公开成员。

#### `DnsMessage::Id`（字段）

```cpp
UInt16 Id
```

事务 ID。

#### `DnsMessage::Flags`（字段）

```cpp
UInt16 Flags
```

标志位原始值（QR/Opcode/AA/TC/RD/RA/Z/RCODE）。

#### `DnsMessage::Questions`（字段）

```cpp
Collections::List<DnsQuestion> Questions
```

问题区。

#### `DnsMessage::Answers`（字段）

```cpp
Collections::List<DnsResourceRecord> Answers
```

回答区。

#### `DnsMessage::Authority`（字段）

```cpp
Collections::List<DnsResourceRecord> Authority
```

权威区。

#### `DnsMessage::Additional`（字段）

```cpp
Collections::List<DnsResourceRecord> Additional
```

附加区。

#### `DnsMessage::IsResponse`（方法）

```cpp
bool IsResponse() const noexcept
```

是否为响应（QR 位）。

- 返回：QR 位值。
#### `DnsMessage::SetResponse`（方法）

```cpp
void SetResponse(bool isResponse) noexcept
```

设置 QR 位。

- 参数 `isResponse`：是否响应。
#### `DnsMessage::RecursionDesired`（方法）

```cpp
bool RecursionDesired() const noexcept
```

递归期望（RD 位）。

- 返回：RD 位值。
#### `DnsMessage::SetRecursionDesired`（方法）

```cpp
void SetRecursionDesired(bool desired) noexcept
```

设置 RD 位。

- 参数 `desired`：是否递归期望。
#### `DnsMessage::Truncated`（方法）

```cpp
bool Truncated() const noexcept
```

报文被截断（TC 位）。

- 返回：TC 位值。
#### `DnsMessage::ResponseCode`（方法）

```cpp
DnsResponseCode ResponseCode() const noexcept
```

响应码（RCODE 低 4 位）。

- 返回：RCODE。
#### `DnsMessage::Encode`（方法）

```cpp
Collections::List<Byte> Encode() const
```

编码为线上格式字节。

- 返回：报文字节。
#### `DnsMessage::TryDecode`（方法）

```cpp
static bool TryDecode(const Byte* data, SizeType length, DnsMessage& output)
```

从线上格式解码（指针压缩全解）。

- 参数 `data`：数据起点。
- 参数 `length`：数据字节数。
- 参数 `output`：输出报文；失败时不修改。
- 返回：格式非法时 false。
#### `DnsClient`（类型）

```cpp
class DnsClient final {
```

类型 `DnsClient`：职责与用法见下列公开成员。

#### `DnsClient::DefaultPort`（字段）

```cpp
static constexpr UInt16 DefaultPort = 53
```

DNS 服务端默认端口。

#### `DnsClient::MaxUdpSize`（字段）

```cpp
static constexpr SizeType MaxUdpSize = 512
```

UDP 报文建议上限（超过则必须走 TCP）。

#### `DnsClient::DnsClient`（方法）

```cpp
DnsClient()
```

构造 `DnsClient`：按参数初始化实例。

#### `DnsClient::BuildQuery`（方法）

```cpp
static Collections::List<Byte> BuildQuery(UInt16 id, const StringView& name, DnsRecordType type)
```

构造标准递归查询报文。

- 参数 `id`：事务 ID（调用方随机生成）。
- 参数 `name`：查询名（点分形式）。
- 参数 `type`：记录类型。
- 返回：查询报文字节。
#### `DnsClient::TryQueryUdp`（方法）

```cpp
static bool TryQueryUdp(const IPAddress& server, const Collections::List<Byte>& query, Collections::List<Byte>& response, Int32 timeoutMilliseconds = 3000, UInt16 port = DefaultPort)
```

通过 UDP 向指定服务器发送查询并等待响应。

- 参数 `server`：DNS 服务器地址。
- 参数 `query`：查询报文。
- 参数 `response`：输出响应报文字节。
- 参数 `timeoutMilliseconds`：等待超时（毫秒）。
- 参数 `port`：服务器端口。
- 返回：收发失败 / 超时 / 响应截断时 false。
#### `DnsClient::TryQueryTcp`（方法）

```cpp
static bool TryQueryTcp(const IPAddress& server, const Collections::List<Byte>& query, Collections::List<Byte>& response, Int32 timeoutMilliseconds = 3000, UInt16 port = DefaultPort)
```

通过 TCP 向指定服务器发送查询（带 2 字节长度前缀）。

- 参数 `server`：DNS 服务器地址。
- 参数 `query`：查询报文。
- 参数 `response`：输出响应报文字节（不含长度前缀）。
- 参数 `timeoutMilliseconds`：等待超时（毫秒）。
- 参数 `port`：服务器端口。
- 返回：是否成功。
#### `DnsClient::TryQuery`（方法）

```cpp
static bool TryQuery(const IPAddress& server, const Collections::List<Byte>& query, DnsMessage& response, Int32 timeoutMilliseconds = 3000, UInt16 port = DefaultPort)
```

完整查询：先 UDP，若响应带 TC 位再回退 TCP。

- 参数 `server`：DNS 服务器地址。
- 参数 `query`：查询报文。
- 参数 `response`：输出解析后的响应报文。
- 参数 `timeoutMilliseconds`：每次尝试的超时（毫秒）。
- 参数 `port`：服务器端口。
- 返回：是否成功（含 RCODE 校验由调用方决定）。
#### `TryQueryTcp`（方法）

```cpp
inline bool DnsClient::TryQueryTcp(const IPAddress& server, const Collections::List<Byte>& query, Collections::List<Byte>& response, Int32 timeoutMilliseconds, UInt16 port)
```

通过 TCP 向指定服务器发送查询（带 2 字节长度前缀）。

## ASL/Network/EndPoint.h

#### `EndPoint`（类型）

```cpp
class EndPoint {
```

类型 `EndPoint`：职责与用法见下列公开成员。

#### `EndPoint::AddressFamilyName`（方法）

```cpp
static const char* AddressFamilyName(AddressFamily family) noexcept
```

地址族名称，与 .NET 的枚举名一致（用于 DnsEndPoint::ToString）

- 参数 `family`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DnsEndPoint`（类型）

```cpp
class DnsEndPoint : public EndPoint {
```

类型 `DnsEndPoint`：职责与用法见下列公开成员。

#### `DnsEndPoint::DnsEndPoint`（方法）

```cpp
DnsEndPoint()
```

默认构造得到一个空端点（仅便于放进容器）；显式构造会严格校验

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DnsEndPoint::DnsEndPoint`（方法）

```cpp
DnsEndPoint(const String& host, int port, AddressFamily family = AddressFamily::Unspecified)
```

构造 `DnsEndPoint`：按参数初始化实例。

- 参数 `host`：输入参数 `host`。
- 参数 `port`：输入参数 `port`。
- 参数 `family`：输入参数 `family`。
#### `DnsEndPoint::DnsEndPoint`（方法）

```cpp
DnsEndPoint(const char* host, int port, AddressFamily family = AddressFamily::Unspecified) : DnsEndPoint(String(host), port, family)
```

构造 `DnsEndPoint`：按参数初始化实例。

- 参数 `host`：输入参数 `host`。
- 参数 `port`：输入参数 `port`。
- 参数 `family`：输入参数 `family`。
#### `DnsEndPoint::Host`（方法）

```cpp
const String& Host() const noexcept
```

提供 `Host` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DnsEndPoint::SetHost`（方法）

```cpp
void SetHost(const String& host)
```

设置 `SetHost` 对应的值；校验与副作用见实现。

- 参数 `host`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DnsEndPoint::Port`（方法）

```cpp
UInt16 Port() const noexcept
```

提供 `Port` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DnsEndPoint::SetPort`（方法）

```cpp
void SetPort(int port)
```

设置 `SetPort` 对应的值；校验与副作用见实现。

- 参数 `port`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DnsEndPoint::Family`（方法）

```cpp
AddressFamily Family() const noexcept
```

C++ 里方法名不能与 AddressFamily 类型同名，因此用 Family()

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DnsEndPoint::GetAddressFamily`（方法）

```cpp
AddressFamily GetAddressFamily() const noexcept
```

获取 `GetAddressFamily` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `DnsEndPoint::SetAddressFamily`（方法）

```cpp
void SetAddressFamily(AddressFamily family) noexcept
```

设置 `SetAddressFamily` 对应的值；校验与副作用见实现。

- 参数 `family`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DnsEndPoint::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `DnsEndPoint::Equals`（方法）

```cpp
bool Equals(const DnsEndPoint& other) const
```

主机名大小写不敏感（.NET 行为），端口与地址族也必须相同

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `DnsEndPoint::operator`（方法）

```cpp
bool operator==(const DnsEndPoint& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DnsEndPoint::operator`（方法）

```cpp
bool operator!=(const DnsEndPoint& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DnsEndPoint::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const noexcept
```

获取 `GetHashCode` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
## ASL/Network/IPAddress.h

#### `IPAddress`（类型）

```cpp
class IPAddress {
```

类型 `IPAddress`：职责与用法见下列公开成员。

#### `IPAddress::MaxBytes`（字段）

```cpp
static constexpr SizeType MaxBytes = 16
```

保存 `MaxBytes` 的状态；类型与取值范围见声明。

#### `IPAddress::IPAddress`（方法）

```cpp
IPAddress() noexcept : bytes
```

提供 `IPAddress` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPAddress::IPAddress`（方法）

```cpp
IPAddress(AddressFamily addressFamily, const Byte* rawBytes, SizeType length, UInt32 scope = 0) noexcept : bytes
```

提供 `IPAddress` 相关的功能；具体语义见实现。

- 参数 `addressFamily`：其类型与用途由方法签名决定。
- 参数 `rawBytes`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `scope`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPAddress::memcpy`（方法）

```cpp
std::memcpy(static_cast<void*>(bytes), static_cast<const void*>(rawBytes), copyCount)
```

函数 `memcpy`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `static_cast<void*>(bytes)`。
- 参数 `arg2`：输入参数 `static_cast<const void*>(rawBytes)`。
- 参数 `copyCount`：输入参数 `copyCount`。
- 返回：操作结果。
#### `IPAddress::FromIPv4`（方法）

```cpp
static IPAddress FromIPv4(Byte a, Byte b, Byte c, Byte d) noexcept
```

由 4 个字节构造 IPv4

- 参数 `a`：其类型与用途由方法签名决定。
- 参数 `b`：其类型与用途由方法签名决定。
- 参数 `c`：其类型与用途由方法签名决定。
- 参数 `d`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPAddress::FromIPv6`（方法）

```cpp
static IPAddress FromIPv6(const Byte raw[16], UInt32 scope = 0) noexcept
```

由 16 个字节构造 IPv6

#### `IPAddress::Any`（方法）

```cpp
static IPAddress Any(AddressFamily addressFamily = AddressFamily::InterNetwork) noexcept
```

提供 `Any` 相关的功能；具体语义见实现。

- 参数 `addressFamily`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPAddress::Loopback`（方法）

```cpp
static IPAddress Loopback(AddressFamily addressFamily = AddressFamily::InterNetwork) noexcept
```

提供 `Loopback` 相关的功能；具体语义见实现。

- 参数 `addressFamily`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPAddress::Broadcast`（方法）

```cpp
static IPAddress Broadcast() noexcept
```

提供 `Broadcast` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPAddress::Family`（方法）

```cpp
AddressFamily Family() const noexcept
```

提供 `Family` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPAddress::ScopeId`（方法）

```cpp
UInt32 ScopeId() const noexcept
```

提供 `ScopeId` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPAddress::IsIPv4`（方法）

```cpp
bool IsIPv4() const noexcept
```

判断 `IsIPv4` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IPAddress::IsIPv6`（方法）

```cpp
bool IsIPv6() const noexcept
```

判断 `IsIPv6` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IPAddress::IsUnspecified`（方法）

```cpp
bool IsUnspecified() const noexcept
```

判断 `IsUnspecified` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IPAddress::IsLoopback`（方法）

```cpp
bool IsLoopback() const noexcept
```

判断 `IsLoopback` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IPAddress::GetBytes`（方法）

```cpp
const Byte* GetBytes() const noexcept
```

取原始字节（IPv4 为 4 字节，IPv6 为 16 字节）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IPAddress::ByteCount`（方法）

```cpp
SizeType ByteCount() const noexcept
```

提供 `ByteCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPAddress::TryParse`（方法）

```cpp
static bool TryParse(const char* text, IPAddress& out) noexcept
```

解析并写入 out；失败返回 false（out 保持原值）

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `out`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPAddress::Parse`（方法）

```cpp
static IPAddress Parse(const char* text) noexcept
```

解析，失败返回未指定地址

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPAddress::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `IPAddress::ToString`（方法）

```cpp
String ToString(const String& format) const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 参数 `format`：目标格式。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `IPAddress::operator`（方法）

```cpp
bool operator==(const IPAddress& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `IPAddress::operator`（方法）

```cpp
bool operator!=(const IPAddress& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `IPAddress::operator`（方法）

```cpp
bool operator<(const IPAddress& other) const noexcept
```

字典序比较（按字节比较，便于放进有序容器）

#### `IPAddress::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const noexcept
```

获取 `GetHashCode` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `IPEndPoint`（类型）

```cpp
class IPEndPoint : public EndPoint {
```

类型 `IPEndPoint`：职责与用法见下列公开成员。

#### `IPEndPoint::IPEndPoint`（方法）

```cpp
IPEndPoint() noexcept : address() , port(0)
```

提供 `IPEndPoint` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPEndPoint::IPEndPoint`（方法）

```cpp
IPEndPoint(const IPAddress& endpointAddress, UInt16 endpointPort) noexcept : address(endpointAddress) , port(endpointPort)
```

提供 `IPEndPoint` 相关的功能；具体语义见实现。

- 参数 `endpointAddress`：其类型与用途由方法签名决定。
- 参数 `endpointPort`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPEndPoint::Address`（方法）

```cpp
const IPAddress& Address() const noexcept
```

提供 `Address` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPEndPoint::Port`（方法）

```cpp
UInt16 Port() const noexcept
```

提供 `Port` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPEndPoint::Family`（方法）

```cpp
AddressFamily Family() const noexcept
```

对应 .NET EndPoint.AddressFamily（C++ 里避开与类型同名的属性）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPEndPoint::GetAddressFamily`（方法）

```cpp
AddressFamily GetAddressFamily() const noexcept
```

获取 `GetAddressFamily` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `IPEndPoint::SetAddress`（方法）

```cpp
void SetAddress(const IPAddress& value) noexcept
```

设置 `SetAddress` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPEndPoint::SetPort`（方法）

```cpp
void SetPort(UInt16 value) noexcept
```

设置 `SetPort` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPEndPoint::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `IPEndPoint::operator`（方法）

```cpp
bool operator==(const IPEndPoint& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `IPEndPoint::operator`（方法）

```cpp
bool operator!=(const IPEndPoint& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `IPEndPoint::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const noexcept
```

获取 `GetHashCode` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
## ASL/Network/ProtocolPerfKernels.h

#### `ProtocolPerfKernels`（类型）

```cpp
class ProtocolPerfKernels final {
```

协议文本解析与哈希内核。

#### `ProtocolPerfKernels::ProtocolPerfKernels`（方法）

```cpp
ProtocolPerfKernels()
```

静态类，禁止实例化。

#### `ProtocolPerfKernels::ProtocolPerfKernelsParseUInt32`（方法）

```cpp
static bool ProtocolPerfKernelsParseUInt32(const char* text, SizeType length, UInt32& out) noexcept
```

零分配无符号整数解析（指针扫描与溢出前置检查，对比 substr + stoul）。

- 参数 `text`：十进制数字视图。
- 参数 `length`：字符个数。
- 参数 `out`：解析结果输出。
- 返回：解析成功返回 true。
#### `ProtocolPerfKernels::ProtocolPerfKernelsHash64`（方法）

```cpp
static UInt64 ProtocolPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
#### `ProtocolPerfKernels::ProtocolPerfKernelsFindFirstInSet`（方法）

```cpp
static SizeType ProtocolPerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
```

在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `candidates`：候选字节集合。
- 参数 `count`：候选个数。
- 返回：首个命中下标；未命中返回 length。
## ASL/Network/Socket.h

#### `ToNativeAddress`（方法）

```cpp
inline int ToNativeAddress(const IPEndPoint& endPoint, sockaddr_storage& storage) noexcept
```

IPEndPoint -> sockaddr_storage；返回写入的字节数（0 表示失败）

#### `FromNativeAddress`（方法）

```cpp
inline IPEndPoint FromNativeAddress(const sockaddr_storage& storage) noexcept
```

sockaddr_storage -> IPEndPoint

- 参数 `storage`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket`（类型）

```cpp
class Socket {
```

类型 `Socket`：职责与用法见下列公开成员。

#### `Socket::Socket`（方法）

```cpp
Socket() noexcept : handle(InvalidSocket) , family(AddressFamily::Unknown) , type(SocketType::Stream)
```

提供 `Socket` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::Socket`（方法）

```cpp
Socket(AddressFamily addressFamily, SocketType socketType) noexcept : handle(InvalidSocket) , family(addressFamily) , type(socketType)
```

提供 `Socket` 相关的功能；具体语义见实现。

- 参数 `addressFamily`：其类型与用途由方法签名决定。
- 参数 `socketType`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::~Socket`（方法）

```cpp
~Socket()
```

提供 `~Socket` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::Socket`（方法）

```cpp
Socket(const Socket&)
```

构造 `Socket`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Socket&`。
#### `Socket::operator`（方法）

```cpp
Socket& operator=(const Socket&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Socket::Socket`（方法）

```cpp
Socket(Socket&& other) noexcept : handle(other.handle) , family(other.family) , type(other.type)
```

提供 `Socket` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::operator`（方法）

```cpp
Socket& operator=(Socket&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Socket::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断 `IsValid` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Socket::Handle`（方法）

```cpp
NativeSocket Handle() const noexcept
```

提供 `Handle` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::Family`（方法）

```cpp
AddressFamily Family() const noexcept
```

提供 `Family` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::Type`（方法）

```cpp
SocketType Type() const noexcept
```

提供 `Type` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::Open`（方法）

```cpp
SocketError Open(AddressFamily addressFamily, SocketType socketType) noexcept
```

创建底层套接字（已在构造时自动完成，重复调用会先关闭旧的）

- 参数 `addressFamily`：其类型与用途由方法签名决定。
- 参数 `socketType`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::Close`（方法）

```cpp
void Close() noexcept
```

执行 `Close` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::Release`（方法）

```cpp
NativeSocket Release() noexcept
```

交出所有权，之后本对象不再持有套接字

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::Bind`（方法）

```cpp
SocketError Bind(const IPEndPoint& localEndPoint) noexcept
```

提供 `Bind` 相关的功能；具体语义见实现。

- 参数 `localEndPoint`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::Listen`（方法）

```cpp
SocketError Listen(int backlog = 128) noexcept
```

提供 `Listen` 相关的功能；具体语义见实现。

- 参数 `backlog`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::Connect`（方法）

```cpp
SocketError Connect(const IPEndPoint& remoteEndPoint, Int32 timeoutMilliseconds = -1) noexcept
```

连接远端；timeoutMilliseconds < 0 表示不限时

- 参数 `remoteEndPoint`：其类型与用途由方法签名决定。
- 参数 `timeoutMilliseconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::Accept`（方法）

```cpp
SocketError Accept(Socket& accepted) const noexcept
```

接受连接（阻塞；配合 SetReceiveTimeout 可限时）

- 参数 `accepted`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::Send`（方法）

```cpp
IoStatus Send(const void* data, SizeType length) const noexcept
```

发送数据；Transferred 为本次实际发送的字节数

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::Receive`（方法）

```cpp
IoStatus Receive(void* buffer, SizeType capacity) const noexcept
```

接收数据；返回 0 字节且 Error == Closed 表示对端已关闭

- 参数 `buffer`：目标缓冲区。
- 参数 `capacity`：容量上限。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::SendTo`（方法）

```cpp
IoStatus SendTo(const void* data, SizeType length, const IPEndPoint& destination) const noexcept
```

提供 `SendTo` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `destination`：目标对象或目标缓冲区。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::ReceiveFrom`（方法）

```cpp
IoStatus ReceiveFrom(void* buffer, SizeType capacity, IPEndPoint& sender) const noexcept
```

提供 `ReceiveFrom` 相关的功能；具体语义见实现。

- 参数 `buffer`：目标缓冲区。
- 参数 `capacity`：容量上限。
- 参数 `sender`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::Shutdown`（方法）

```cpp
SocketError Shutdown(SocketShutdown direction) noexcept
```

提供 `Shutdown` 相关的功能；具体语义见实现。

- 参数 `direction`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::SetReceiveTimeout`（方法）

```cpp
SocketError SetReceiveTimeout(Int32 milliseconds) noexcept
```

设置 `SetReceiveTimeout` 对应的值；校验与副作用见实现。

- 参数 `milliseconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::SetSendTimeout`（方法）

```cpp
SocketError SetSendTimeout(Int32 milliseconds) noexcept
```

设置 `SetSendTimeout` 对应的值；校验与副作用见实现。

- 参数 `milliseconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::SetNonBlocking`（方法）

```cpp
SocketError SetNonBlocking(bool enabled) noexcept
```

设置 `SetNonBlocking` 对应的值；校验与副作用见实现。

- 参数 `enabled`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::SetReuseAddress`（方法）

```cpp
SocketError SetReuseAddress(bool enabled) noexcept
```

设置 `SetReuseAddress` 对应的值；校验与副作用见实现。

- 参数 `enabled`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::SetNoDelay`（方法）

```cpp
SocketError SetNoDelay(bool enabled) noexcept
```

关闭 Nagle 算法（低延迟场景）

- 参数 `enabled`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::SetReceiveBufferSize`（方法）

```cpp
SocketError SetReceiveBufferSize(Int32 bytes) noexcept
```

设置 `SetReceiveBufferSize` 对应的值；校验与副作用见实现。

- 参数 `bytes`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::SetSendBufferSize`（方法）

```cpp
SocketError SetSendBufferSize(Int32 bytes) noexcept
```

设置 `SetSendBufferSize` 对应的值；校验与副作用见实现。

- 参数 `bytes`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::Wait`（方法）

```cpp
SocketError Wait(Int32 milliseconds, bool forRead = true, bool forWrite = false) const noexcept
```

等待可读 / 可写

- 参数 `milliseconds`：其类型与用途由方法签名决定。
- 参数 `forRead`：其类型与用途由方法签名决定。
- 参数 `forWrite`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::LocalEndPoint`（方法）

```cpp
IPEndPoint LocalEndPoint() const noexcept
```

提供 `LocalEndPoint` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Socket::RemoteEndPoint`（方法）

```cpp
IPEndPoint RemoteEndPoint() const noexcept
```

提供 `RemoteEndPoint` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SendAll`（方法）

```cpp
inline IoStatus SendAll(const Socket& socket, const void* data, SizeType length) noexcept
```

循环发送直到全部写完

- 参数 `socket`：其类型与用途由方法签名决定。
- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReceiveExact`（方法）

```cpp
inline IoStatus ReceiveExact(const Socket& socket, void* buffer, SizeType length) noexcept
```

读取恰好 length 字节；不足时返回已读字节数并带 Closed / 错误

- 参数 `socket`：其类型与用途由方法签名决定。
- 参数 `buffer`：目标缓冲区。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Network/SocketPlatform.h

#### `SocketError`（类型）

```cpp
enum class SocketError : Int32 {
```

类型 `SocketError`：职责与用法见下列公开成员。

#### `None`（枚举值）

```cpp
None = 0,               // 成功
```

枚举值 `None`。

#### `WouldBlock`（枚举值）

```cpp
WouldBlock = 1,         // 非阻塞模式下暂时不可读写
```

枚举值 `WouldBlock`。

#### `TimedOut`（枚举值）

```cpp
TimedOut = 2,           // 超时
```

枚举值 `TimedOut`。

#### `ConnectionReset`（枚举值）

```cpp
ConnectionReset = 3,    // 连接被对端重置
```

枚举值 `ConnectionReset`。

#### `ConnectionAborted`（枚举值）

```cpp
ConnectionAborted = 4,  // 本地中止
```

枚举值 `ConnectionAborted`。

#### `ConnectionRefused`（枚举值）

```cpp
ConnectionRefused = 5,  // 对端拒绝（端口未监听）
```

枚举值 `ConnectionRefused`。

#### `NotConnected`（枚举值）

```cpp
NotConnected = 6,       // 套接字未连接
```

枚举值 `NotConnected`。

#### `AddressInUse`（枚举值）

```cpp
AddressInUse = 7,       // 地址 / 端口已被占用
```

枚举值 `AddressInUse`。

#### `AddressNotAvailable`（枚举值）

```cpp
AddressNotAvailable = 8
```

枚举值 `AddressNotAvailable`。

#### `NetworkUnreachable`（枚举值）

```cpp
NetworkUnreachable = 9
```

枚举值 `NetworkUnreachable`。

#### `HostUnreachable`（枚举值）

```cpp
HostUnreachable = 10
```

枚举值 `HostUnreachable`。

#### `InvalidArgument`（枚举值）

```cpp
InvalidArgument = 11
```

枚举值 `InvalidArgument`。

#### `NotSupported`（枚举值）

```cpp
NotSupported = 12
```

枚举值 `NotSupported`。

#### `OutOfMemory`（枚举值）

```cpp
OutOfMemory = 13
```

枚举值 `OutOfMemory`。

#### `PermissionDenied`（枚举值）

```cpp
PermissionDenied = 14
```

枚举值 `PermissionDenied`。

#### `Interrupted`（枚举值）

```cpp
Interrupted = 15,       // 被信号打断，可重试
```

枚举值 `Interrupted`。

#### `Closed`（枚举值）

```cpp
Closed = 16,            // 连接正常关闭
```

枚举值 `Closed`。

#### `Unknown`（枚举值）

```cpp
Unknown = 99
```

枚举值 `Unknown`。

#### `AddressFamily`（类型）

```cpp
enum class AddressFamily : Int32 {
```

地址族（数值与系统保持一致，便于直接转换）

#### `Unknown`（枚举值）

```cpp
Unknown = -1
```

枚举值 `Unknown`。

#### `Unspecified`（枚举值）

```cpp
Unspecified = 0,       // DnsEndPoint 默认族（.NET AddressFamily.Unspecified）
```

枚举值 `Unspecified`。

#### `InterNetwork`（枚举值）

```cpp
InterNetwork = 2,      // IPv4
```

枚举值 `InterNetwork`。

#### `InterNetworkV6`（枚举值）

```cpp
InterNetworkV6 = 23    // IPv6
```

枚举值 `InterNetworkV6`。

#### `SocketType`（类型）

```cpp
enum class SocketType : Int32 {
```

套接字类型

#### `Stream`（枚举值）

```cpp
Stream = 1,   // TCP
```

枚举值 `Stream`。

#### `Datagram`（枚举值）

```cpp
Datagram = 2  // UDP
```

枚举值 `Datagram`。

#### `SocketShutdown`（类型）

```cpp
enum class SocketShutdown : Int32 {
```

关闭方向

#### `Receive`（枚举值）

```cpp
Receive = 0
```

枚举值 `Receive`。

#### `Send`（枚举值）

```cpp
Send = 1
```

枚举值 `Send`。

#### `Both`（枚举值）

```cpp
Both = 2
```

枚举值 `Both`。

#### `NativeSocket`（别名）

```cpp
using NativeSocket = SOCKET
```

别名 `NativeSocket`：等价于声明中的目标类型。

#### `InvalidSocket`（字段）

```cpp
inline constexpr NativeSocket InvalidSocket = INVALID_SOCKET
```

保存 `InvalidSocket` 的状态；类型与取值范围见声明。

#### `NativeSocket`（别名）

```cpp
using NativeSocket = int
```

别名 `NativeSocket`：等价于声明中的目标类型。

#### `InvalidSocket`（字段）

```cpp
inline constexpr NativeSocket InvalidSocket = -1
```

保存 `InvalidSocket` 的状态；类型与取值范围见声明。

#### `IoStatus`（类型）

```cpp
struct IoStatus {
```

一次 I/O 的结果：成功时 Error == None，Transferred 为字节数

#### `IoStatus::Transferred`（字段）

```cpp
SizeType Transferred
```

保存 `Transferred` 的状态；类型与取值范围见声明。

#### `IoStatus::Error`（字段）

```cpp
SocketError Error
```

保存 `Error` 的状态；类型与取值范围见声明。

#### `IoStatus::bool`（方法）

```cpp
explicit operator bool() const noexcept
```

提供 `bool` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IoStatus::IsSuccess`（方法）

```cpp
bool IsSuccess() const noexcept
```

判断 `IsSuccess` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IoStatus::IsClosed`（方法）

```cpp
bool IsClosed() const noexcept
```

判断 `IsClosed` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SocketRuntime`（类型）

```cpp
struct SocketRuntime {
```

Winsock 启动器：仅在 Windows 上有实际动作

#### `SocketRuntime::SocketRuntime`（方法）

```cpp
SocketRuntime() noexcept
```

提供 `SocketRuntime` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SocketRuntime::~SocketRuntime`（方法）

```cpp
~SocketRuntime()
```

提供 `~SocketRuntime` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SocketRuntime::started`（字段）

```cpp
bool started = true
```

保存 `started` 的状态；类型与取值范围见声明。

#### `EnsureInitialized`（方法）

```cpp
inline void EnsureInitialized() noexcept
```

保证网络子系统已初始化（进程内只执行一次）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GetLastSystemError`（方法）

```cpp
inline Int32 GetLastSystemError() noexcept
```

取最近一次系统错误码

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TranslateError`（方法）

```cpp
inline SocketError TranslateError(Int32 code) noexcept
```

系统错误码 -> SocketError

- 参数 `code`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CloseSocket`（方法）

```cpp
inline void CloseSocket(NativeSocket handle) noexcept
```

关闭套接字

- 参数 `handle`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CreateSocket`（方法）

```cpp
inline NativeSocket CreateSocket(AddressFamily family, SocketType type, Int32 protocol = 0) noexcept
```

创建套接字

#### `SetBlocking`（方法）

```cpp
inline SocketError SetBlocking(NativeSocket handle, bool blocking) noexcept
```

设置阻塞 / 非阻塞

- 参数 `handle`：其类型与用途由方法签名决定。
- 参数 `blocking`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SetSocketTimeout`（方法）

```cpp
inline SocketError SetSocketTimeout(NativeSocket handle, bool receive, Int32 timeoutMilliseconds) noexcept
```

设置收发超时（毫秒；负数表示无限等待）

- 参数 `handle`：其类型与用途由方法签名决定。
- 参数 `receive`：其类型与用途由方法签名决定。
- 参数 `timeoutMilliseconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SetIntOption`（方法）

```cpp
inline SocketError SetIntOption(NativeSocket handle, Int32 level, Int32 option, Int32 value) noexcept
```

设置整型套接字选项

- 参数 `handle`：其类型与用途由方法签名决定。
- 参数 `level`：其类型与用途由方法签名决定。
- 参数 `option`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GetIntOption`（方法）

```cpp
inline SocketError GetIntOption(NativeSocket handle, Int32 level, Int32 option, Int32& value) noexcept
```

读取整型套接字选项

#### `WaitSocket`（方法）

```cpp
inline SocketError WaitSocket(NativeSocket handle, bool forRead, bool forWrite, Int32 timeoutMilliseconds) noexcept
```

等待套接字可读 / 可写（select 封装） 返回 None 表示就绪，TimedOut 表示超时

## ASL/Network/Tcp.h

#### `TcpListener`（类型）

```cpp
class TcpListener {
```

类型 `TcpListener`：职责与用法见下列公开成员。

#### `TcpListener::TcpListener`（方法）

```cpp
TcpListener() noexcept
```

提供 `TcpListener` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpListener::TcpListener`（方法）

```cpp
explicit TcpListener(const IPEndPoint& localEndPoint, int backlog = 128)
```

提供 `TcpListener` 相关的功能；具体语义见实现。

- 参数 `localEndPoint`：其类型与用途由方法签名决定。
- 参数 `backlog`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpListener::Start`（方法）

```cpp
SocketError Start(const IPEndPoint& localEndPoint, int backlog = 128, bool reuseAddress = true)
```

绑定并开始监听；端口为 0 时由系统分配

- 参数 `localEndPoint`：其类型与用途由方法签名决定。
- 参数 `backlog`：其类型与用途由方法签名决定。
- 参数 `reuseAddress`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpListener::Accept`（方法）

```cpp
SocketError Accept(Socket& clientSocket) const noexcept
```

接受一个连接（阻塞；可先调用 SetAcceptTimeout 限时）

- 参数 `clientSocket`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpListener::Stop`（方法）

```cpp
void Stop() noexcept
```

提供 `Stop` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpListener::IsListening`（方法）

```cpp
bool IsListening() const noexcept
```

判断 `IsListening` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `TcpListener::LocalEndPoint`（方法）

```cpp
IPEndPoint LocalEndPoint() const noexcept
```

提供 `LocalEndPoint` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpListener::GetSocket`（方法）

```cpp
Socket& GetSocket() noexcept
```

监听套接字本身（用于设置 SO_RCVTIMEO 等选项）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpListener::GetSocket`（方法）

```cpp
const Socket& GetSocket() const noexcept
```

获取 `GetSocket` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `TcpClient`（类型）

```cpp
class TcpClient {
```

类型 `TcpClient`：职责与用法见下列公开成员。

#### `TcpClient::TcpClient`（方法）

```cpp
TcpClient() noexcept : noDelay(false)
```

提供 `TcpClient` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpClient::TcpClient`（方法）

```cpp
explicit TcpClient(AddressFamily addressFamily) noexcept : clientSocket(addressFamily, SocketType::Stream) , noDelay(false)
```

提供 `TcpClient` 相关的功能；具体语义见实现。

- 参数 `addressFamily`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpClient::TcpClient`（方法）

```cpp
explicit TcpClient(Socket&& acceptedSocket) noexcept : clientSocket(std::move(acceptedSocket)) , noDelay(false)
```

接管一个已建立的连接（例如 TcpListener::Accept 的结果）

- 参数 `acceptedSocket`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpClient::Connect`（方法）

```cpp
SocketError Connect(const IPEndPoint& remoteEndPoint, Int32 timeoutMilliseconds = -1)
```

提供 `Connect` 相关的功能；具体语义见实现。

- 参数 `remoteEndPoint`：其类型与用途由方法签名决定。
- 参数 `timeoutMilliseconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpClient::Close`（方法）

```cpp
void Close() noexcept
```

执行 `Close` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpClient::IsConnected`（方法）

```cpp
bool IsConnected() const noexcept
```

判断 `IsConnected` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `TcpClient::Send`（方法）

```cpp
IoStatus Send(const void* data, SizeType length) const noexcept
```

提供 `Send` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpClient::Send`（方法）

```cpp
IoStatus Send(const String& text) const noexcept
```

提供 `Send` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpClient::Receive`（方法）

```cpp
IoStatus Receive(void* buffer, SizeType capacity) const noexcept
```

提供 `Receive` 相关的功能；具体语义见实现。

- 参数 `buffer`：目标缓冲区。
- 参数 `capacity`：容量上限。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpClient::ReceiveExact`（方法）

```cpp
IoStatus ReceiveExact(void* buffer, SizeType length) const noexcept
```

提供 `ReceiveExact` 相关的功能；具体语义见实现。

- 参数 `buffer`：目标缓冲区。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpClient::ReceiveToEnd`（方法）

```cpp
SocketError ReceiveToEnd(Collections::List<Byte>& output, SizeType chunkSize = 4096) const
```

读取直到对端关闭或缓冲写满，结果写入 List（返回时 Count 为已读字节数）

- 参数 `output`：输出缓冲；成功时被写入结果。
- 参数 `chunkSize`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpClient::SetReceiveTimeout`（方法）

```cpp
void SetReceiveTimeout(Int32 milliseconds) noexcept
```

设置 `SetReceiveTimeout` 对应的值；校验与副作用见实现。

- 参数 `milliseconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpClient::SetSendTimeout`（方法）

```cpp
void SetSendTimeout(Int32 milliseconds) noexcept
```

设置 `SetSendTimeout` 对应的值；校验与副作用见实现。

- 参数 `milliseconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpClient::SetNoDelay`（方法）

```cpp
void SetNoDelay(bool enabled) noexcept
```

设置 `SetNoDelay` 对应的值；校验与副作用见实现。

- 参数 `enabled`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpClient::Shutdown`（方法）

```cpp
SocketError Shutdown(SocketShutdown direction) noexcept
```

提供 `Shutdown` 相关的功能；具体语义见实现。

- 参数 `direction`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpClient::LocalEndPoint`（方法）

```cpp
IPEndPoint LocalEndPoint() const noexcept
```

提供 `LocalEndPoint` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpClient::RemoteEndPoint`（方法）

```cpp
IPEndPoint RemoteEndPoint() const noexcept
```

提供 `RemoteEndPoint` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TcpClient::GetSocket`（方法）

```cpp
Socket& GetSocket() noexcept
```

获取 `GetSocket` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `TcpClient::GetSocket`（方法）

```cpp
const Socket& GetSocket() const noexcept
```

获取 `GetSocket` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
## ASL/Network/Udp.h

#### `UdpSocket`（类型）

```cpp
class UdpSocket {
```

类型 `UdpSocket`：职责与用法见下列公开成员。

#### `UdpSocket::UdpSocket`（方法）

```cpp
UdpSocket() noexcept
```

提供 `UdpSocket` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UdpSocket::Bind`（方法）

```cpp
SocketError Bind(const IPEndPoint& localEndPoint)
```

绑定本地端点；端口为 0 时由系统分配

- 参数 `localEndPoint`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UdpSocket::Close`（方法）

```cpp
void Close() noexcept
```

执行 `Close` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UdpSocket::IsOpen`（方法）

```cpp
bool IsOpen() const noexcept
```

判断 `IsOpen` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `UdpSocket::SendTo`（方法）

```cpp
IoStatus SendTo(const void* data, SizeType length, const IPEndPoint& destination) const noexcept
```

单次发送（数据报不可拆分）

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `destination`：目标对象或目标缓冲区。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `UdpSocket::SendTo`（方法）

```cpp
IoStatus SendTo(const Collections::List<Byte>& data, const IPEndPoint& destination) const noexcept
```

提供 `SendTo` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `destination`：目标对象或目标缓冲区。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UdpSocket::ReceiveFrom`（方法）

```cpp
IoStatus ReceiveFrom(void* buffer, SizeType capacity, IPEndPoint& sender) const noexcept
```

单次接收；sender 回填来源地址

- 参数 `buffer`：目标缓冲区。
- 参数 `capacity`：容量上限。
- 参数 `sender`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UdpSocket::ReceiveFrom`（方法）

```cpp
IoStatus ReceiveFrom(Collections::List<Byte>& output, SizeType capacity, IPEndPoint& sender) const
```

接收并追加到 List

#### `UdpSocket::SetReceiveTimeout`（方法）

```cpp
void SetReceiveTimeout(Int32 milliseconds) noexcept
```

设置 `SetReceiveTimeout` 对应的值；校验与副作用见实现。

- 参数 `milliseconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UdpSocket::SetSendTimeout`（方法）

```cpp
void SetSendTimeout(Int32 milliseconds) noexcept
```

设置 `SetSendTimeout` 对应的值；校验与副作用见实现。

- 参数 `milliseconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UdpSocket::LocalEndPoint`（方法）

```cpp
IPEndPoint LocalEndPoint() const noexcept
```

提供 `LocalEndPoint` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UdpSocket::GetSocket`（方法）

```cpp
Socket& GetSocket() noexcept
```

获取 `GetSocket` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `UdpSocket::GetSocket`（方法）

```cpp
const Socket& GetSocket() const noexcept
```

获取 `GetSocket` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。