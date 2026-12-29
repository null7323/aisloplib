# ASL API 参考 · Net

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 192 |
| 类型 / 别名 | 452 |
| 方法 / 函数 | 1890 |
| 字段 | 611 |
| 枚举值 | 462 |
| 符号总数 | 3415 |
| 已文档化 | 3415 |

## 头文件

- `ASL/Net/AcceptLanguageParse.h`
- `ASL/Net/AuthBasicCodec.h`
- `ASL/Net/AuthBearerToken.h`
- `ASL/Net/CidrListMatch.h`
- `ASL/Net/CircuitBreakerState.h`
- `ASL/Net/CoapMessage.h`
- `ASL/Net/ConnectionPoolPolicy.h`
- `ASL/Net/ContentDisposition.h`
- `ASL/Net/ContentTypeParse.h`
- `ASL/Net/CookieList.h`
- `ASL/Net/CookieParse.h`
- `ASL/Net/DhcpPacket.h`
- `ASL/Net/DigestAuth.h`
- `ASL/Net/DnsCache.h`
- `ASL/Net/DnsNameValidate.h`
- `ASL/Net/DnsRecordFormat.h`
- `ASL/Net/GitSmartHttpParse.h`
- `ASL/Net/HeaderCaseNorm.h`
- `ASL/Net/HeaderMapKernels.h`
- `ASL/Net/HeaderNameLookup.h`
- `ASL/Net/HeaderQuality.h`
- `ASL/Net/HeaderTokenSplit.h`
- `ASL/Net/HeaderValueTrim.h`
- `ASL/Net/HostHeaderScan.h`
- `ASL/Net/HostLabelValidate.h`
- `ASL/Net/HostPortSplit.h`
- `ASL/Net/HostnameMatch.h`
- `ASL/Net/Http3Frame.h`
- `ASL/Net/HttpAcceptParse.h`
- `ASL/Net/HttpAuthChallenge.h`
- `ASL/Net/HttpBearer.h`
- `ASL/Net/HttpCacheControl.h`
- `ASL/Net/HttpCacheKey.h`
- `ASL/Net/HttpCookieBuild.h`
- `ASL/Net/HttpDateEpoch.h`
- `ASL/Net/HttpDateParseLite.h`
- `ASL/Net/HttpETag.h`
- `ASL/Net/HttpFieldSplit.h`
- `ASL/Net/HttpForwardedFor.h`
- `ASL/Net/HttpHeaderBuild.h`
- `ASL/Net/HttpHeaderKernels.h`
- `ASL/Net/HttpHeaderScan.h`
- `ASL/Net/HttpLanguage.h`
- `ASL/Net/HttpMediaTypeParse.h`
- `ASL/Net/HttpMethodClassify.h`
- `ASL/Net/HttpMethodTable.h`
- `ASL/Net/HttpMiddleware.h`
- `ASL/Net/HttpMultipartBuild.h`
- `ASL/Net/HttpQueryScan.h`
- `ASL/Net/HttpRangeHeader.h`
- `ASL/Net/HttpRangeMerge.h`
- `ASL/Net/HttpRequestLine.h`
- `ASL/Net/HttpRetryPolicy.h`
- `ASL/Net/HttpRouter.h`
- `ASL/Net/HttpStatusClass.h`
- `ASL/Net/HttpStatusReason.h`
- `ASL/Net/HttpStatusText.h`
- `ASL/Net/HttpTrailerParse.h`
- `ASL/Net/HttpVersionParse.h`
- `ASL/Net/HttpViaParse.h`
- `ASL/Net/Icmpv6Packet.h`
- `ASL/Net/ImapParser.h`
- `ASL/Net/IpAddressClassify.h`
- `ASL/Net/IpPrefixKernels.h`
- `ASL/Net/IpPrefixNormalize.h`
- `ASL/Net/Ipv4CidrMatch.h`
- `ASL/Net/Ipv4HostRange.h`
- `ASL/Net/Ipv4Kernels.h`
- `ASL/Net/Ipv4SubnetInfo.h`
- `ASL/Net/Ipv6AddressParse.h`
- `ASL/Net/Ipv6BracketStrip.h`
- `ASL/Net/Ipv6CompressLite.h`
- `ASL/Net/IrcMessage.h`
- `ASL/Net/JsonRpcDispatcher.h`
- `ASL/Net/LineDelimiterFraming.h`
- `ASL/Net/LoadBalancerPick.h`
- `ASL/Net/MacAddress.h`
- `ASL/Net/MacAddressParse.h`
- `ASL/Net/MacKernels.h`
- `ASL/Net/MemcachedText.h`
- `ASL/Net/MimeTypeTable.h`
- `ASL/Net/MimeTypes.h`
- `ASL/Net/ModbusFrame.h`
- `ASL/Net/MqttTopicMatch.h`
- `ASL/Net/MqttVarintCodec.h`
- `ASL/Net/Net.h`
- `ASL/Net/NetworkAddressing.h`
- `ASL/Net/NetworkByteOrder.h`
- `ASL/Net/NetworkProtocols.h`
- `ASL/Net/NtpPacket.h`
- `ASL/Net/OriginPolicyCheck.h`
- `ASL/Net/PacketScanPerfKernels.h`
- `ASL/Net/PortListKernels.h`
- `ASL/Net/PortRangeParse.h`
- `ASL/Net/ProxyProtocol.h`
- `ASL/Net/ProxyProtocolV2.h`
- `ASL/Net/ProxyUrlParse.h`
- `ASL/Net/QpackStatic.h`
- `ASL/Net/QueryKeyScan.h`
- `ASL/Net/QueryStringBuilder.h`
- `ASL/Net/QuicPacket.h`
- `ASL/Net/RadiusPacket.h`
- `ASL/Net/RateLimiterSlidingWindow.h`
- `ASL/Net/RateLimiterTokenBucket.h`
- `ASL/Net/RedisResp.h`
- `ASL/Net/RtcpPacket.h`
- `ASL/Net/RtpHeaderParse.h`
- `ASL/Net/RtpPacket.h`
- `ASL/Net/SecurityHeaderBuild.h`
- `ASL/Net/SipMessage.h`
- `ASL/Net/SmtpAddressParse.h`
- `ASL/Net/SmtpReplyParse.h`
- `ASL/Net/SnmpMessage.h`
- `ASL/Net/SntpTimestamp.h`
- `ASL/Net/SocketAddressFormat.h`
- `ASL/Net/Socks5.h`
- `ASL/Net/Socks5Handshake.h`
- `ASL/Net/SseWriter.h`
- `ASL/Net/SshHostKeyFormat.h`
- `ASL/Net/StatusLineSplit.h`
- `ASL/Net/Stun.h`
- `ASL/Net/StunAttributeParse.h`
- `ASL/Net/SubnetMaskOps.h`
- `ASL/Net/Syslog.h`
- `ASL/Net/TcpFrameFraming.h`
- `ASL/Net/TftpPacket.h`
- `ASL/Net/TlsCertFingerprint.h`
- `ASL/Net/TlsCipherSuite.h`
- `ASL/Net/TurnMessage.h`
- `ASL/Net/Uri.h`
- `ASL/Net/UriBuilder.h`
- `ASL/Net/UrlAuthorityParse.h`
- `ASL/Net/UrlBaseResolve.h`
- `ASL/Net/UrlDecodeKernels.h`
- `ASL/Net/UrlEmailParse.h`
- `ASL/Net/UrlFragmentParse.h`
- `ASL/Net/UrlHostExtract.h`
- `ASL/Net/UrlHostLabelCheck.h`
- `ASL/Net/UrlPathCombine.h`
- `ASL/Net/UrlPathNormalize.h`
- `ASL/Net/UrlPercentDecode.h`
- `ASL/Net/UrlPercentFast.h`
- `ASL/Net/UrlPortNormalize.h`
- `ASL/Net/UrlQueryHasKey.h`
- `ASL/Net/UrlQueryMerge.h`
- `ASL/Net/UrlQuerySort.h`
- `ASL/Net/UrlScanKernels.h`
- `ASL/Net/UrlSchemeScan.h`
- `ASL/Net/UrlSchemeValidate.h`
- `ASL/Net/UrlUserInfoSplit.h`
- `ASL/Net/Web.h`
- `ASL/Net/WebClient.h`
- `ASL/Net/WebSocketFrameLite.h`
- `ASL/Net/Html/HtmlParser.h`
- `ASL/Net/Http/CachePolicy.h`
- `ASL/Net/Http/Chunked.h`
- `ASL/Net/Http/ConditionalRequests.h`
- `ASL/Net/Http/ContentDisposition.h`
- `ASL/Net/Http/ContentNegotiation.h`
- `ASL/Net/Http/CookieSession.h`
- `ASL/Net/Http/CorsPolicy.h`
- `ASL/Net/Http/ForwardedHeaders.h`
- `ASL/Net/Http/Headers.h`
- `ASL/Net/Http/Hpack.h`
- `ASL/Net/Http/Http.h`
- `ASL/Net/Http/Http2Connection.h`
- `ASL/Net/Http/Http2Framing.h`
- `ASL/Net/Http/Http2Priority.h`
- `ASL/Net/Http/HttpClient.h`
- `ASL/Net/Http/HttpDate.h`
- `ASL/Net/Http/HttpServerCodec.h`
- `ASL/Net/Http/Multipart.h`
- `ASL/Net/Http/PercentEncoding.h`
- `ASL/Net/Http/ProblemDetails.h`
- `ASL/Net/Http/RangeRequests.h`
- `ASL/Net/Http/RetryAfter.h`
- `ASL/Net/Http/SecurityHeaders.h`
- `ASL/Net/Http/UserAgentParser.h`
- `ASL/Net/Mail/Mail.h`
- `ASL/Net/Mqtt/MqttCodec.h`
- `ASL/Net/NetworkInformation/NetworkInformation.h`
- `ASL/Net/Security/Jwt.h`
- `ASL/Net/Security/SslStream.h`
- `ASL/Net/Security/Tls13Client.h`
- `ASL/Net/Sockets/Sockets.h`
- `ASL/Net/WebSockets/WebSockets.h`
- `Extension/Net/HttpRouteTable.h`
- `Extension/Net/PathRouteTable.h`
- `Extension/Net/QueryString.h`
- `Extension/Net/UriTemplate.h`
- `Extension/Net/Http/AuthenticationChallenges.h`
- `Extension/Net/Http/LinkHeader.h`

## ASL/Net/AcceptLanguageParse.h

#### `AcceptLanguageParse`（类型）

```cpp
class AcceptLanguageParse final {
```

Accept-Language 质量值解析工具内核。

#### `AcceptLanguageParse::AcceptLanguageParse`（方法）

```cpp
AcceptLanguageParse()
```

静态类，禁止实例化。

#### `AcceptLanguageParse::ParseTag`（方法）

```cpp
static bool ParseTag(StringView tag, StringView& language, double& quality)
```

解析单个语言标签及 q 权重。

- 参数 `tag`：单个标签文本。
- 参数 `language`：输出语言标签。
- 参数 `quality`：输出权重 0..1。
- 返回：格式合法返回 true。
#### `AcceptLanguageParse::Parse`（方法）

```cpp
static SizeType Parse(StringView header, StringView* languages, double* qualities, SizeType capacity)
```

解析完整 Accept-Language 头并按权重不作排序输出。

- 参数 `header`：头值文本。
- 参数 `languages`：输出语言数组。
- 参数 `qualities`：输出权重数组。
- 参数 `capacity`：输出容量。
- 返回：条目数，格式非法返回 0。
#### `AcceptLanguageParse::BestIndex`（方法）

```cpp
static SizeType BestIndex(const double* qualities, SizeType count) noexcept
```

返回权重最高的条目下标（并列取靠前）。

- 参数 `qualities`：权重数组。
- 参数 `count`：条目数。
- 返回：下标。
## ASL/Net/AuthBasicCodec.h

#### `AuthBasicCodec`（类型）

```cpp
class AuthBasicCodec final {
```

HTTP Basic 认证凭据编解码工具。

#### `AuthBasicCodec::AuthBasicCodec`（方法）

```cpp
AuthBasicCodec()
```

静态工具类，禁止实例化。

#### `AuthBasicCodec::Encode`（方法）

```cpp
static String Encode(StringView user, StringView password) noexcept
```

将用户名与密码编码为 Base64 凭据。

- 参数 `user`：用户名。
- 参数 `password`：密码。
- 返回：Base64 文本。
#### `AuthBasicCodec::Decode`（方法）

```cpp
static bool Decode(StringView base64, String& raw) noexcept
```

解码 Base64 凭据文本。

- 参数 `base64`：Base64 文本。
- 参数 `raw`：输出 user:password 文本。
- 返回：解码成功返回 true。
#### `AuthBasicCodec::ParseCredentials`（方法）

```cpp
static bool ParseCredentials(StringView base64, String& user, String& password) noexcept
```

解码并拆分 Base64 凭据为用户名与密码。

- 参数 `base64`：Base64 凭据。
- 参数 `user`：输出用户名。
- 参数 `password`：输出密码。
- 返回：解析成功返回 true。
#### `AuthBasicCodec::IsBasicHeader`（方法）

```cpp
static bool IsBasicHeader(StringView header) noexcept
```

判断 Authorization 头是否为 Basic 方案。

- 参数 `header`：Authorization 头值。
- 返回：Basic 方案返回 true。
#### `AuthBasicCodec::Header`（方法）

```cpp
static String Header(StringView user, StringView password) noexcept
```

构造完整 Authorization: Basic 头值。

- 参数 `user`：用户名。
- 参数 `password`：密码。
- 返回：形如 Basic 后接 Base64 凭据的头值。
## ASL/Net/AuthBearerToken.h

#### `AuthBearerToken`（类型）

```cpp
class AuthBearerToken final {
```

Bearer 令牌提取与轻量声明检查工具。

#### `AuthBearerToken::AuthBearerToken`（方法）

```cpp
AuthBearerToken()
```

静态工具类，禁止实例化。

#### `AuthBearerToken::Extract`（方法）

```cpp
static bool Extract(StringView header, String& token) noexcept
```

从 Authorization: Bearer 头提取令牌文本。

- 参数 `header`：Authorization 头值。
- 参数 `token`：输出令牌。
- 返回：提取成功返回 true。
#### `AuthBearerToken::IsJwtShape`（方法）

```cpp
static bool IsJwtShape(StringView token) noexcept
```

判断令牌是否具备 JWT 三段点分结构。

- 参数 `token`：令牌文本。
- 返回：三段非空且仅含 base64url 字符返回 true。
#### `AuthBearerToken::PayloadSegment`（方法）

```cpp
static StringView PayloadSegment(StringView token) noexcept
```

提取 JWT 第二段载荷文本。

- 参数 `token`：JWT 文本。
- 返回：载荷段视图；结构非法返回空视图。
#### `AuthBearerToken::ParseNumericClaim`（方法）

```cpp
static Int64 ParseNumericClaim(StringView payload, StringView key) noexcept
```

在 JSON 载荷中查找数值型声明（如 exp、iat）。

- 参数 `payload`：JWT 载荷 JSON。
- 参数 `key`：声明名。
- 返回：数值；未找到返回 -1。
#### `AuthBearerToken::IsExpiredClaim`（方法）

```cpp
static bool IsExpiredClaim(StringView payload, Int64 nowEpoch) noexcept
```

按 exp 声明判断令牌是否过期。

- 参数 `payload`：JWT 载荷 JSON。
- 参数 `nowEpoch`：当前 Unix 秒。
- 返回：含 exp 且已过期返回 true；无 exp 返回 false。
## ASL/Net/CidrListMatch.h

#### `CidrListMatch`（类型）

```cpp
class CidrListMatch final {
```

CIDR 列表匹配与最长前缀查找工具。

#### `CidrListMatch::CidrListMatch`（方法）

```cpp
CidrListMatch()
```

静态工具类，禁止实例化。

#### `CidrListMatch::ParseCidr`（方法）

```cpp
static bool ParseCidr(StringView text, UInt32& network, Int32& prefix) noexcept
```

解析 IPv4 CIDR 文本。

- 参数 `text`：形如 10.0.0.0/8 的文本。
- 参数 `network`：输出网络地址。
- 参数 `prefix`：输出前缀长度。
- 返回：解析成功返回 true。
#### `CidrListMatch::Matches`（方法）

```cpp
static bool Matches(StringView cidr, UInt32 address) noexcept
```

判断地址是否匹配单条 CIDR 规则。

- 参数 `cidr`：CIDR 文本。
- 参数 `address`：IPv4 地址整数。
- 返回：匹配返回 true；规则非法返回 false。
#### `CidrListMatch::LongestPrefix`（方法）

```cpp
static Int32 LongestPrefix(const Collections::List<StringView>& cidrs, UInt32 address) noexcept
```

在 CIDR 列表中查找匹配地址的最长前缀。

- 参数 `cidrs`：CIDR 文本列表。
- 参数 `address`：IPv4 地址整数。
- 返回：最长前缀长度；无匹配返回 -1。
#### `CidrListMatch::Normalize`（方法）

```cpp
static String Normalize(StringView cidr) noexcept
```

将 CIDR 规范化为主机位清零的标准文本。

- 参数 `cidr`：CIDR 文本。
- 返回：规范化文本；输入非法返回空串。
#### `CidrListMatch::ContainsAny`（方法）

```cpp
static bool ContainsAny(const Collections::List<StringView>& cidrs, UInt32 address) noexcept
```

判断地址是否命中 CIDR 列表中的任意规则。

- 参数 `cidrs`：CIDR 文本列表。
- 参数 `address`：IPv4 地址整数。
- 返回：命中任意规则返回 true。
## ASL/Net/CircuitBreakerState.h

#### `CircuitBreakerState`（类型）

```cpp
class CircuitBreakerState final {
```

熔断器状态转换工具。

#### `CircuitBreakerState::CircuitBreakerState`（方法）

```cpp
CircuitBreakerState()
```

静态工具类，禁止实例化。

#### `CircuitBreakerState::ShouldOpen`（方法）

```cpp
static bool ShouldOpen(SizeType consecutiveFailures, SizeType threshold) noexcept
```

判断连续失败数是否达到熔断阈值。

- 参数 `consecutiveFailures`：连续失败次数。
- 参数 `threshold`：熔断阈值。
- 返回：应打开熔断返回 true。
#### `CircuitBreakerState::ShouldHalfOpen`（方法）

```cpp
static bool ShouldHalfOpen(Int64 openedAtMs, Int64 nowMs, Int64 coolDownMs) noexcept
```

判断冷却期是否已结束可进入半开探测。

- 参数 `openedAtMs`：熔断打开时间戳。
- 参数 `nowMs`：当前时间戳。
- 参数 `coolDownMs`：冷却毫秒数。
- 返回：允许半开返回 true。
#### `CircuitBreakerState::ShouldClose`（方法）

```cpp
static bool ShouldClose(SizeType halfOpenSuccesses, SizeType requiredSuccesses) noexcept
```

判断半开探测成功数是否足以闭合熔断器。

- 参数 `halfOpenSuccesses`：半开成功次数。
- 参数 `requiredSuccesses`：所需成功次数。
- 返回：应闭合返回 true。
#### `CircuitBreakerState::NextFailureCount`（方法）

```cpp
static SizeType NextFailureCount(SizeType current, bool succeeded, SizeType cap) noexcept
```

按请求结果更新连续失败计数。

- 参数 `current`：当前连续失败数。
- 参数 `succeeded`：本次是否成功。
- 参数 `cap`：计数上限。
- 返回：更新后的失败计数。
#### `CircuitBreakerState::AllowsRequest`（方法）

```cpp
static bool AllowsRequest(bool open, Int64 openedAtMs, Int64 nowMs, Int64 coolDownMs) noexcept
```

判断当前状态下是否允许请求通过。

- 参数 `open`：是否处于熔断打开状态。
- 参数 `openedAtMs`：打开时间戳。
- 参数 `nowMs`：当前时间戳。
- 参数 `coolDownMs`：冷却毫秒数。
- 返回：允许返回 true。
## ASL/Net/CoapMessage.h

#### `CoapType`（类型）

```cpp
enum class CoapType : UInt8 {
```

CoAP 消息类型。

#### `Confirmable`（枚举值）

```cpp
Confirmable = 0
```

需要确认。

#### `NonConfirmable`（枚举值）

```cpp
NonConfirmable = 1
```

不需要确认。

#### `Acknowledgment`（枚举值）

```cpp
Acknowledgment = 2
```

确认应答。

#### `Reset`（枚举值）

```cpp
Reset = 3
```

复位。

#### `CoapOption`（类型）

```cpp
struct CoapOption final {
```

一个 CoAP 选项。

#### `CoapOption::Number`（字段）

```cpp
UInt32 Number
```

选项编号。

#### `CoapOption::Value`（字段）

```cpp
std::vector<UInt8> Value
```

选项值。

#### `CoapMessage`（类型）

```cpp
struct CoapMessage final {
```

一个 CoAP 报文。

#### `CoapMessage::Type`（字段）

```cpp
CoapType Type = CoapType::Confirmable
```

消息类型。

#### `CoapMessage::Code`（字段）

```cpp
UInt8 Code
```

代码（方法/响应/0.00）。

#### `CoapMessage::MessageId`（字段）

```cpp
UInt16 MessageId
```

消息标识。

#### `CoapMessage::Token`（字段）

```cpp
std::vector<UInt8> Token
```

令牌（0..8 字节）。

#### `CoapMessage::Options`（字段）

```cpp
std::vector<CoapOption> Options
```

选项列表（编码时按编号排序）。

#### `CoapMessage::Payload`（字段）

```cpp
std::vector<UInt8> Payload
```

负载。

#### `CoapCodec`（类型）

```cpp
class CoapCodec final {
```

CoAP 解析与编码。

#### `CoapCodec::HeaderSize`（字段）

```cpp
static constexpr SizeType HeaderSize = 4
```

固定头长度。

#### `CoapCodec::MaximumToken`（字段）

```cpp
static constexpr SizeType MaximumToken = 8
```

令牌最大长度。

#### `CoapCodec::MaximumSize`（字段）

```cpp
static constexpr SizeType MaximumSize = 65535
```

报文最大长度。

#### `CoapCodec::MaximumOptionValue`（字段）

```cpp
static constexpr UInt32 MaximumOptionValue = 65804
```

选项值最大长度。

#### `CoapCodec::CoapCodec`（方法）

```cpp
CoapCodec()
```

构造 `CoapCodec`：按参数初始化实例。

#### `CoapCodec::Parse`（方法）

```cpp
static bool Parse(const UInt8* data, SizeType size, CoapMessage& message)
```

解析一个 CoAP 报文。

- 参数 `data`：报文起始地址。
- 参数 `size`：字节数。
- 参数 `message`：输出；失败时保持原值。
- 返回：头部、选项与负载均合法时返回 true。
#### `CoapCodec::Write`（方法）

```cpp
static bool Write(const CoapMessage& message, std::vector<UInt8>& output)
```

编码一个 CoAP 报文。

- 参数 `message`：报文内容。
- 参数 `output`：输出字节（覆盖旧内容）。
- 返回：字段与选项合法时返回 true。
#### `CoapCodec::FindOption`（方法）

```cpp
static bool FindOption(const CoapMessage& message, UInt32 number, const CoapOption*& option)
```

查找编号最小的指定选项。

- 参数 `message`：报文。
- 参数 `number`：选项编号。
- 参数 `option`：输出指针；未找到时保持原值。
- 返回：找到时返回 true。
## ASL/Net/ConnectionPoolPolicy.h

#### `ConnectionPoolPolicy`（类型）

```cpp
class ConnectionPoolPolicy final {
```

连接池容量与空闲回收策略工具。

#### `ConnectionPoolPolicy::ConnectionPoolPolicy`（方法）

```cpp
ConnectionPoolPolicy()
```

静态工具类，禁止实例化。

#### `ConnectionPoolPolicy::EffectiveSize`（方法）

```cpp
static SizeType EffectiveSize(SizeType requested, SizeType minSize, SizeType maxSize) noexcept
```

把请求连接数钳制到池容量上下界。

- 参数 `requested`：期望容量。
- 参数 `minSize`：最小容量。
- 参数 `maxSize`：最大容量。
- 返回：有效容量。
#### `ConnectionPoolPolicy::ShouldEvict`（方法）

```cpp
static bool ShouldEvict(Int64 idleMs, Int64 maxIdleMs, SizeType current, SizeType minSize) noexcept
```

判断空闲连接是否应被回收。

- 参数 `idleMs`：已空闲毫秒。
- 参数 `maxIdleMs`：最大空闲毫秒。
- 参数 `current`：当前连接数。
- 参数 `minSize`：最小保活连接数。
- 返回：应回收返回 true。
#### `ConnectionPoolPolicy::ScaleUp`（方法）

```cpp
static SizeType ScaleUp(SizeType current, SizeType pending, SizeType maxSize) noexcept
```

按等待请求数计算需要扩容的连接数。

- 参数 `current`：当前连接数。
- 参数 `pending`：等待请求数。
- 参数 `maxSize`：最大容量。
- 返回：目标连接数。
#### `ConnectionPoolPolicy::Utilization`（方法）

```cpp
static double Utilization(SizeType active, SizeType capacity) noexcept
```

计算连接池使用率。

- 参数 `active`：活跃连接数。
- 参数 `capacity`：总容量。
- 返回：0 到 1 的使用率；容量为 0 返回 0。
#### `ConnectionPoolPolicy::IsSaturated`（方法）

```cpp
static bool IsSaturated(SizeType active, SizeType capacity) noexcept
```

判断连接池是否已满载。

- 参数 `active`：活跃连接数。
- 参数 `capacity`：总容量。
- 返回：满载返回 true。
## ASL/Net/ContentDisposition.h

#### `ContentDisposition`（类型）

```cpp
class ContentDisposition final {
```

Content-Disposition 头解析工具。

#### `ContentDisposition::ContentDisposition`（方法）

```cpp
ContentDisposition()
```

静态类，禁止实例化。

#### `ContentDisposition::Type`（方法）

```cpp
static StringView Type(StringView header) noexcept
```

提取处置类型（第一个分号前的词）。

- 参数 `header`：头字段值。
- 返回：类型视图。
#### `ContentDisposition::IsAttachment`（方法）

```cpp
static bool IsAttachment(StringView header) noexcept
```

判断处置类型是否为 attachment。

- 参数 `header`：头字段值。
- 返回：是 attachment 返回 true。
#### `ContentDisposition::Parameter`（方法）

```cpp
static bool Parameter(StringView header, StringView key, String& value, bool& quoted)
```

按参数名提取参数值（支持引号与反斜杠转义）。

- 参数 `header`：头字段值。
- 参数 `key`：参数名（忽略大小写）。
- 参数 `value`：输出参数值（先清空）。
- 参数 `quoted`：输出是否带引号。
- 返回：找到返回 true。
#### `ContentDisposition::FileName`（方法）

```cpp
static bool FileName(StringView header, String& filename)
```

提取文件名参数（优先 filename，其次 filename*）。

- 参数 `header`：头字段值。
- 参数 `filename`：输出文件名（先清空）。
- 返回：找到返回 true。
## ASL/Net/ContentTypeParse.h

#### `ContentTypeParse`（类型）

```cpp
class ContentTypeParse final {
```

Content-Type 头解析工具。

#### `ContentTypeParse::ContentTypeParse`（方法）

```cpp
ContentTypeParse()
```

静态类，禁止实例化。

#### `ContentTypeParse::Parse`（方法）

```cpp
static bool Parse(StringView value, String& mime, String& charset)
```

解析 Content-Type 头中的媒体类型与 charset 参数。

- 参数 `value`：头字段值。
- 参数 `mime`：输出小写媒体类型（先清空）。
- 参数 `charset`：输出 charset 值；不存在时清空。
- 返回：存在非空媒体类型返回 true。
#### `ContentTypeParse::Xorshift64`（方法）

```cpp
static UInt64 Xorshift64(UInt64& state) noexcept
```

xorshift64* 伪随机步进（统计近似，非密码学安全）。

- 参数 `state`：原地更新的状态。
- 返回：64 位伪随机数。
#### `ContentTypeParse::Pcg32`（方法）

```cpp
static UInt32 Pcg32(UInt64& state) noexcept
```

PCG 风格 32 位伪随机步进（线性同余 + 位移输出）。

- 参数 `state`：原地更新的状态。
- 返回：32 位伪随机数。
#### `ContentTypeParse::Lcg32`（方法）

```cpp
static UInt32 Lcg32(UInt32& state) noexcept
```

快速 32 位线性同余伪随机步进（低位均匀性较弱）。

- 参数 `state`：原地更新的状态。
- 返回：32 位伪随机数。
#### `ContentTypeParse::ApproxUniform01`（方法）

```cpp
static double ApproxUniform01(UInt64& state) noexcept
```

把 xorshift64* 输出映射到 [0, 1) 区间（精度损失约 2 的 -53 次方）。

- 参数 `state`：原地更新的状态。
- 返回：近似均匀随机浮点数。
#### `ContentTypeParse::ApproxRandBelow`（方法）

```cpp
static UInt32 ApproxRandBelow(UInt64& state, UInt32 bound) noexcept
```

取模缩放到 [0, bound)（存在取模偏置，适合非严格均匀场景）。

- 参数 `state`：原地更新的状态。
- 参数 `bound`：上界，须大于 0。
- 返回：近似均匀的下标。
## ASL/Net/CookieList.h

#### `CookieList`（类型）

```cpp
class CookieList final {
```

Cookie 头全量键值解析工具。

#### `CookieList::CookieList`（方法）

```cpp
CookieList()
```

静态类，禁止实例化。

#### `CookieList::Pair`（类型）

```cpp
struct Pair {
```

Cookie 键值对视图。

#### `CookieList::Pair::Name`（字段）

```cpp
StringView Name
```

名称视图。

#### `CookieList::Pair::Value`（字段）

```cpp
StringView Value
```

值视图。

#### `CookieList::Parse`（方法）

```cpp
static bool Parse(StringView header, Pair* pairs, SizeType capacity, SizeType& count) noexcept
```

解析 Cookie 头中所有 name=value 对。

- 参数 `header`：Cookie 头文本。
- 参数 `pairs`：输出数组。
- 参数 `capacity`：数组容量。
- 参数 `count`：输出键值对数量。
- 返回：全部项合法且未溢出返回 true。
#### `CookieList::Find`（方法）

```cpp
static bool Find(StringView header, StringView name, StringView& value) noexcept
```

查找指定名称的 Cookie 值。

- 参数 `header`：Cookie 头文本。
- 参数 `name`：名称（区分大小写）。
- 参数 `value`：输出值视图。
- 返回：找到返回 true。
#### `CookieList::Count`（方法）

```cpp
static SizeType Count(StringView header) noexcept
```

统计 Cookie 键值对数量。

- 参数 `header`：Cookie 头文本。
- 返回：合法键值对数量。
#### `CookieList::Format`（方法）

```cpp
static SizeType Format(const Pair* pairs, SizeType count, String& output)
```

把键值对格式化为 Cookie 头文本。

- 参数 `pairs`：键值对数组。
- 参数 `count`：数量。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Net/CookieParse.h

#### `CookieParse`（类型）

```cpp
class CookieParse final {
```

Cookie 首对解析工具。

#### `CookieParse::CookieParse`（方法）

```cpp
CookieParse()
```

静态类，禁止实例化。

#### `CookieParse::Parse`（方法）

```cpp
static bool Parse(StringView header, String& name, String& value)
```

解析 Cookie 请求头中的首个 name=value 对，忽略首尾空白。

- 参数 `header`：Cookie 头文本。
- 参数 `name`：输出名称。
- 参数 `value`：输出值。
- 返回：存在合法键值对返回 true。
#### `CookieParse::Pair`（类型）

```cpp
struct Pair {
```

解析出的名称/值视图对。

#### `CookieParse::Pair::Name`（字段）

```cpp
StringView Name
```

去除两端 OWS 的 Cookie 名称。

#### `CookieParse::Pair::Value`（字段）

```cpp
StringView Value
```

去除两端 OWS 的 Cookie 值（保留引号原样）。

#### `CookieParse::Parse`（方法）

```cpp
static bool Parse(StringView header, Collections::List<Pair>& pairs)
```

解析 Cookie 头为键值视图列表。

- 参数 `header`：Cookie 头字段值（不含 "Cookie:"）。
- 参数 `pairs`：输出列表（成功时覆盖，失败保持不变）。
- 返回：每段均含非空名称与 '=' 返回 true；空段忽略。
#### `CookieParse::TryGet`（方法）

```cpp
static bool TryGet(StringView header, StringView name, StringView& value)
```

按名称查找第一个匹配的 Cookie 值。

- 参数 `header`：Cookie 头值。
- 参数 `name`：目标名称（区分大小写、精确匹配）。
- 参数 `value`：命中时写入值视图。
- 返回：找到返回 true；未找到或格式错误返回 false 且不修改 value。
#### `CookieParse::TrimOws`（方法）

```cpp
static StringView TrimOws(StringView text) noexcept
```

裁剪首尾可选空白（空格与制表符）。

- 参数 `text`：输入视图。
- 返回：裁剪后的视图。
#### `CookieParse::AsciiWhitespaceCount`（方法）

```cpp
static SizeType AsciiWhitespaceCount(const char* data, SizeType length) noexcept
```

统计 ASCII 空白字符个数（空格与 0x09 到 0x0D）。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：空白个数。
#### `CookieParse::AsciiDigitCount`（方法）

```cpp
static SizeType AsciiDigitCount(const char* data, SizeType length) noexcept
```

统计 ASCII 十进制数字个数。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：数字个数。
#### `CookieParse::AsciiLowerCount`（方法）

```cpp
static SizeType AsciiLowerCount(const char* data, SizeType length) noexcept
```

统计 ASCII 小写字母个数。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：小写字母个数。
#### `CookieParse::IsAllAscii`（方法）

```cpp
static bool IsAllAscii(const char* data, SizeType length) noexcept
```

判定字节序列是否全部为 ASCII（非 0x80 以上字节）。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：全部为 ASCII 返回 true。
#### `CookieParse::AsciiWordCount`（方法）

```cpp
static SizeType AsciiWordCount(const char* data, SizeType length) noexcept
```

按 ASCII 字母数字分段统计词数（连续非字母数字视为分隔）。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：词数。
## ASL/Net/DhcpPacket.h

#### `DhcpHeaderSize`（字段）

```cpp
inline constexpr SizeType DhcpHeaderSize = 240
```

DHCP 固定头与魔数长度。

#### `DhcpMaximumSize`（字段）

```cpp
inline constexpr SizeType DhcpMaximumSize = 4096
```

DHCP 报文最大长度。

#### `DhcpMessageType`（类型）

```cpp
enum class DhcpMessageType : UInt8 {
```

DHCP 消息类型（选项 53）。

#### `Discover`（枚举值）

```cpp
Discover = 1
```

DISCOVER。

#### `Offer`（枚举值）

```cpp
Offer = 2
```

OFFER。

#### `Request`（枚举值）

```cpp
Request = 3
```

REQUEST。

#### `Decline`（枚举值）

```cpp
Decline = 4
```

DECLINE。

#### `Ack`（枚举值）

```cpp
Ack = 5
```

ACK。

#### `Nak`（枚举值）

```cpp
Nak = 6
```

NAK。

#### `Release`（枚举值）

```cpp
Release = 7
```

RELEASE。

#### `Inform`（枚举值）

```cpp
Inform = 8
```

INFORM。

#### `DhcpOption`（类型）

```cpp
struct DhcpOption final {
```

一个 DHCP 选项。

#### `DhcpOption::Code`（字段）

```cpp
UInt8 Code
```

选项代码（1..254）。

#### `DhcpOption::Value`（字段）

```cpp
std::vector<UInt8> Value
```

选项值（0..255 字节）。

#### `DhcpPacket`（类型）

```cpp
struct DhcpPacket final {
```

一个 DHCP 报文。

#### `DhcpPacket::Op`（字段）

```cpp
UInt8 Op = 1
```

操作码：1 请求，2 应答。

#### `DhcpPacket::HardwareType`（字段）

```cpp
UInt8 HardwareType = 1
```

硬件类型（1 为以太网）。

#### `DhcpPacket::HardwareLength`（字段）

```cpp
UInt8 HardwareLength = 6
```

硬件地址长度（以太网为 6）。

#### `DhcpPacket::Hops`（字段）

```cpp
UInt8 Hops
```

中继跳数。

#### `DhcpPacket::TransactionId`（字段）

```cpp
UInt32 TransactionId
```

事务标识。

#### `DhcpPacket::Seconds`（字段）

```cpp
UInt16 Seconds
```

客户端已用秒数。

#### `DhcpPacket::Flags`（字段）

```cpp
UInt16 Flags
```

标志位（最高位为广播）。

#### `DhcpPacket::ClientAddress`（字段）

```cpp
std::array<UInt8, 4> ClientAddress = {}
```

客户端地址。

#### `DhcpPacket::YourAddress`（字段）

```cpp
std::array<UInt8, 4> YourAddress = {}
```

分配给客户端的地址。

#### `DhcpPacket::ServerAddress`（字段）

```cpp
std::array<UInt8, 4> ServerAddress = {}
```

下一跳服务器地址。

#### `DhcpPacket::GatewayAddress`（字段）

```cpp
std::array<UInt8, 4> GatewayAddress = {}
```

中继代理地址。

#### `DhcpPacket::ClientHardware`（字段）

```cpp
std::array<UInt8, 16> ClientHardware = {}
```

客户端硬件地址（16 字节，前 HardwareLength 有效）。

#### `DhcpPacket::ServerName`（字段）

```cpp
std::string ServerName
```

服务器名（最多 63 字节）。

#### `DhcpPacket::BootFile`（字段）

```cpp
std::string BootFile
```

启动文件名（最多 127 字节）。

#### `DhcpPacket::Options`（字段）

```cpp
std::vector<DhcpOption> Options
```

选项列表（不含 PAD/END）。

#### `DhcpCodec`（类型）

```cpp
class DhcpCodec final {
```

DHCP 解析与编码。

#### `DhcpCodec::DhcpCodec`（方法）

```cpp
DhcpCodec()
```

构造 `DhcpCodec`：按参数初始化实例。

#### `DhcpCodec::Parse`（方法）

```cpp
static bool Parse(const UInt8* data, SizeType size, DhcpPacket& packet)
```

解析一个 DHCP 报文。

- 参数 `data`：报文起始地址。
- 参数 `size`：可用字节数。
- 参数 `packet`：输出；失败时保持原值。
- 返回：结构完整且选项合法时返回 true。
#### `DhcpCodec::Write`（方法）

```cpp
static bool Write(const DhcpPacket& packet, std::vector<UInt8>& output)
```

编码一个 DHCP 报文。

- 参数 `packet`：报文内容。
- 参数 `output`：输出字节（覆盖旧内容）。
- 返回：字段与选项合法时返回 true。
#### `DhcpCodec::FindOption`（方法）

```cpp
static bool FindOption(const DhcpPacket& packet, UInt8 code, const DhcpOption*& option)
```

查找第一个指定代码的选项。

- 参数 `packet`：报文。
- 参数 `code`：选项代码。
- 参数 `option`：输出指针；未找到时保持原值。
- 返回：找到时返回 true。
#### `DhcpCodec::FindMessageType`（方法）

```cpp
static bool FindMessageType(const DhcpPacket& packet, DhcpMessageType& type)
```

读取消息类型（选项 53）。

- 参数 `packet`：报文。
- 参数 `type`：输出消息类型。
- 返回：选项存在且长度为 1 时返回 true。
#### `DhcpCodec::FindAddress`（方法）

```cpp
static bool FindAddress(const DhcpPacket& packet, UInt8 code, std::array<UInt8, 4>& address)
```

读取 4 字节地址选项。

- 参数 `packet`：报文。
- 参数 `code`：选项代码。
- 参数 `address`：输出地址。
- 返回：选项存在且长度为 4 时返回 true。
#### `DhcpCodec::AddOption`（方法）

```cpp
static bool AddOption(DhcpPacket& packet, UInt8 code, std::vector<UInt8> value)
```

追加一个选项。

- 参数 `packet`：报文。
- 参数 `code`：选项代码（1..254）。
- 参数 `value`：选项值（最多 255 字节）。
- 返回：代码与长度合法时返回 true。
#### `DhcpCodec::AddAddress`（方法）

```cpp
static bool AddAddress(DhcpPacket& packet, UInt8 code, const std::array<UInt8, 4>& address)
```

追加一个地址选项。

- 参数 `packet`：报文。
- 参数 `code`：选项代码（1..254）。
- 参数 `address`：4 字节地址。
- 返回：代码合法时返回 true。
## ASL/Net/DigestAuth.h

#### `DigestChallenge`（类型）

```cpp
struct DigestChallenge final {
```

Digest challenge。

#### `DigestChallenge::Realm`（字段）

```cpp
std::string Realm
```

realm。

#### `DigestChallenge::Nonce`（字段）

```cpp
std::string Nonce
```

nonce。

#### `DigestChallenge::Opaque`（字段）

```cpp
std::string Opaque
```

opaque（可选）。

#### `DigestChallenge::Algorithm`（字段）

```cpp
std::string Algorithm = "MD5"
```

算法（默认 MD5）。

#### `DigestChallenge::Qop`（字段）

```cpp
std::string Qop
```

选中的 qop；空表示 RFC 2069 形式。

#### `DigestChallenge::Stale`（字段）

```cpp
bool Stale = false
```

stale 标志。

#### `DigestCredentials`（类型）

```cpp
struct DigestCredentials final {
```

生成 Authorization 所需的凭据。

#### `DigestCredentials::Username`（字段）

```cpp
std::string Username
```

用户名。

#### `DigestCredentials::Password`（字段）

```cpp
std::string Password
```

密码（仅用于本地计算，不写入头部）。

#### `DigestCredentials::Method`（字段）

```cpp
std::string Method
```

HTTP 方法（GET/POST…）。

#### `DigestCredentials::Uri`（字段）

```cpp
std::string Uri
```

请求 URI（路径 + 查询）。

#### `DigestCredentials::Cnonce`（字段）

```cpp
std::string Cnonce
```

客户端 nonce（qop 模式必填）。

#### `DigestCredentials::NonceCount`（字段）

```cpp
UInt32 NonceCount = 1
```

nonce 计数（qop 模式从 1 开始）。

#### `DigestAuth`（类型）

```cpp
class DigestAuth final {
```

Digest 认证工具。

#### `DigestAuth::DigestAuth`（方法）

```cpp
DigestAuth()
```

构造 `DigestAuth`：按参数初始化实例。

#### `DigestAuth::ParseChallenge`（方法）

```cpp
static bool ParseChallenge(const std::string& header, DigestChallenge& challenge)
```

解析 WWW-Authenticate 值（可带 "Digest " 前缀）。

#### `DigestAuth::ComputeResponse`（方法）

```cpp
static std::string ComputeResponse( const DigestChallenge& challenge, const DigestCredentials& credentials)
```

计算响应值（十六进制小写）。

#### `DigestAuth::BuildAuthorization`（方法）

```cpp
static bool BuildAuthorization( const DigestChallenge& challenge, const DigestCredentials& credentials, std::string& header)
```

生成 Authorization 头部值；失败返回 false。

## ASL/Net/DnsCache.h

#### `DnsCacheEntry`（类型）

```cpp
struct DnsCacheEntry final {
```

DNS 缓存中的一条记录：地址列表加上绝对过期时刻

#### `DnsCacheEntry::Addresses`（字段）

```cpp
Collections::List<String> Addresses
```

解析出的地址列表；为空表示 NXDOMAIN（已查询但域名没有可用地址）

#### `DnsCacheEntry::ExpiresAtMs`（字段）

```cpp
Int64 ExpiresAtMs
```

绝对过期时刻（毫秒，与 Put 的 nowMs 同一时间基准）；nowMs >= 本值时条目已过期

#### `DnsHostHash`（类型）

```cpp
struct DnsHostHash final {
```

host 哈希策略：按 OrdinalIgnoreCase 折叠 ASCII 大小写，与 DnsHostEqual 配套

#### `DnsHostHash::operator`（方法）

```cpp
UInt64 operator()(const String& host) const noexcept
```

计算 host 的大小写不敏感哈希值

- 参数 `host`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DnsHostEqual`（类型）

```cpp
struct DnsHostEqual final {
```

host 相等策略：OrdinalIgnoreCase（ASCII 大小写折叠）

#### `DnsHostEqual::operator`（方法）

```cpp
bool operator()(const String& left, const String& right) const noexcept
```

判断两个 host 是否大小写不敏感地相等

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DnsCache`（类型）

```cpp
class DnsCache final {
```

DNS 解析结果的缓存容器；非线程安全，多线程使用需外部同步

#### `DnsCache::DnsCache`（方法）

```cpp
DnsCache() noexcept
```

以默认 TTL（60000ms）构造空缓存

#### `DnsCache::DnsCache`（方法）

```cpp
explicit DnsCache(Int64 ttlValueMs) noexcept : ttlMs(ttlValueMs)
```

以指定 TTL 构造空缓存

- 参数 `ttlValueMs`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
- 说明：TTL <= 0 表示条目立即过期；正数 TTL 按饱和加法计算过期时刻。
#### `DnsCache::Put`（方法）

```cpp
void Put(StringView host, const Collections::List<String>& addresses, Int64 nowMs)
```

写入或覆盖一个 host 的解析结果

- 参数 `host`：其类型与用途由方法签名决定。
- 参数 `addresses`：其类型与用途由方法签名决定。
- 参数 `nowMs`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
- 说明：空地址列表也会被缓存：它表示"已查询过但没有可用地址"（NXDOMAIN）语义，后续查询会命中缓存而非重新解析。host 按 OrdinalIgnoreCase 作为键，因此 "WWW.Example.COM" 与 "www.example.com" 是同一条记录。
#### `DnsCache::TryGet`（方法）

```cpp
bool TryGet(StringView host, Collections::List<String>& addresses, Int64 nowMs) const
```

尝试读取未过期的解析结果；过期项返回 false，但不会从缓存中移除

- 参数 `host`：其类型与用途由方法签名决定。
- 参数 `addresses`：其类型与用途由方法签名决定。
- 参数 `nowMs`：其类型与用途由方法签名决定。
- 返回：存在且未过期返回 true，否则返回 false。
- 说明：未命中（不存在或已过期）时不修改 addresses；命中时其内容被整体覆盖。host 大小写不敏感。
#### `DnsCache::Contains`（方法）

```cpp
bool Contains(StringView host, Int64 nowMs) const
```

缓存中是否存在该 host 的未过期记录；不修改缓存内容

- 参数 `host`：其类型与用途由方法签名决定。
- 参数 `nowMs`：其类型与用途由方法签名决定。
- 返回：存在且未过期返回 true，否则返回 false。
#### `DnsCache::Count`（方法）

```cpp
SizeType Count() const noexcept
```

缓存条目数，包含尚未被 PurgeExpired 清理的过期项

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DnsCache::PurgeExpired`（方法）

```cpp
SizeType PurgeExpired(Int64 nowMs)
```

清理所有已过期条目（nowMs >= ExpiresAtMs）

- 参数 `nowMs`：其类型与用途由方法签名决定。
- 返回：实际移除的条目数。
#### `DnsCache::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部条目（含未过期条目）

## ASL/Net/DnsNameValidate.h

#### `DnsNameValidate`（类型）

```cpp
class DnsNameValidate final {
```

DNS 域名与标签合法性工具。

#### `DnsNameValidate::DnsNameValidate`（方法）

```cpp
DnsNameValidate()
```

静态工具类，禁止实例化。

#### `DnsNameValidate::IsValidLabel`（方法）

```cpp
static bool IsValidLabel(StringView label) noexcept
```

校验 DNS 标签（1-63 字节 LDH 规则）。

- 参数 `label`：标签文本。
- 返回：合法返回 true。
#### `DnsNameValidate::IsValidName`（方法）

```cpp
static bool IsValidName(StringView name) noexcept
```

校验完整 DNS 域名（允许结尾根点）。

- 参数 `name`：域名文本。
- 返回：合法返回 true。
#### `DnsNameValidate::IsIdnAce`（方法）

```cpp
static bool IsIdnAce(StringView name) noexcept
```

判断域名是否包含 punycode ACE 前缀。

- 参数 `name`：域名文本。
- 返回：含 xn-- 标签返回 true。
#### `DnsNameValidate::IsWildcard`（方法）

```cpp
static bool IsWildcard(StringView name) noexcept
```

判断是否为通配符证书域名（首标签为星号）。

- 参数 `name`：域名文本。
- 返回：以星号标签开头返回 true。
#### `DnsNameValidate::LabelCount`（方法）

```cpp
static SizeType LabelCount(StringView name) noexcept
```

统计域名标签数量。

- 参数 `name`：域名文本。
- 返回：标签数。
## ASL/Net/DnsRecordFormat.h

#### `DnsRecordFormat`（类型）

```cpp
class DnsRecordFormat final {
```

DNS 资源记录文本格式化工具。

#### `DnsRecordFormat::DnsRecordFormat`（方法）

```cpp
DnsRecordFormat()
```

静态工具类，禁止实例化。

#### `DnsRecordFormat::A`（方法）

```cpp
static String A(StringView name, UInt32 address, UInt32 ttl) noexcept
```

格式化 A 记录文本。

- 参数 `name`：域名。
- 参数 `address`：IPv4 地址。
- 参数 `ttl`：存活秒数。
- 返回：形如 name ttl IN A x.x.x.x 的记录行。
#### `DnsRecordFormat::Aaaa`（方法）

```cpp
static String Aaaa(StringView name, StringView ipv6, UInt32 ttl) noexcept
```

格式化 AAAA 记录文本。

- 参数 `name`：域名。
- 参数 `ipv6`：IPv6 文本。
- 参数 `ttl`：存活秒数。
- 返回：AAAA 记录行。
#### `DnsRecordFormat::Cname`（方法）

```cpp
static String Cname(StringView name, StringView target, UInt32 ttl) noexcept
```

格式化 CNAME 记录文本。

- 参数 `name`：域名。
- 参数 `target`：目标域名。
- 参数 `ttl`：存活秒数。
- 返回：CNAME 记录行。
#### `DnsRecordFormat::Txt`（方法）

```cpp
static String Txt(StringView name, StringView value, UInt32 ttl) noexcept
```

格式化 TXT 记录文本（自动加引号）。

- 参数 `name`：域名。
- 参数 `value`：TXT 内容。
- 参数 `ttl`：存活秒数。
- 返回：TXT 记录行。
#### `DnsRecordFormat::Mx`（方法）

```cpp
static String Mx(StringView name, StringView exchange, UInt32 preference, UInt32 ttl) noexcept
```

格式化 MX 记录文本。

- 参数 `name`：域名。
- 参数 `exchange`：邮件交换主机。
- 参数 `preference`：优先级。
- 参数 `ttl`：存活秒数。
- 返回：MX 记录行。
## ASL/Net/GitSmartHttpParse.h

#### `GitSmartHttpParse`（类型）

```cpp
class GitSmartHttpParse final {
```

Git Smart HTTP 服务路径识别工具。

#### `GitSmartHttpParse::GitSmartHttpParse`（方法）

```cpp
GitSmartHttpParse()
```

静态工具类，禁止实例化。

#### `GitSmartHttpParse::IsInfoRefs`（方法）

```cpp
static bool IsInfoRefs(StringView path) noexcept
```

判断是否为 info/refs 服务发现路径。

- 参数 `path`：请求路径。
- 返回：是 info/refs 返回 true。
#### `GitSmartHttpParse::IsUploadPack`（方法）

```cpp
static bool IsUploadPack(StringView path) noexcept
```

判断是否为 git-upload-pack 路径。

- 参数 `path`：请求路径。
- 返回：是上传包路径返回 true。
#### `GitSmartHttpParse::IsReceivePack`（方法）

```cpp
static bool IsReceivePack(StringView path) noexcept
```

判断是否为 git-receive-pack 路径。

- 参数 `path`：请求路径。
- 返回：是接收包路径返回 true。
#### `GitSmartHttpParse::ServiceFromQuery`（方法）

```cpp
static StringView ServiceFromQuery(StringView query) noexcept
```

从 info/refs 查询串提取 service 参数。

- 参数 `query`：查询串。
- 返回：服务名视图；未找到返回空视图。
#### `GitSmartHttpParse::ContentType`（方法）

```cpp
static String ContentType(StringView service) noexcept
```

返回 Git Smart HTTP 对应的 Content-Type。

- 参数 `service`：git-upload-pack 或 git-receive-pack。
- 返回：Content-Type 头值。
## ASL/Net/HeaderCaseNorm.h

#### `HeaderCaseNorm`（类型）

```cpp
class HeaderCaseNorm final {
```

HTTP 头部名规范化工具。

#### `HeaderCaseNorm::HeaderCaseNorm`（方法）

```cpp
HeaderCaseNorm()
```

静态类，禁止实例化。

#### `HeaderCaseNorm::Apply`（方法）

```cpp
static void Apply(String& name) noexcept
```

HTTP 头部名规范化（原地修改）。

- 参数 `name`：待处理字符串。
- 返回：无返回值。
#### `HeaderCaseNorm::Convert`（方法）

```cpp
static String Convert(StringView input) noexcept
```

HTTP 头部名规范化并返回新串。

- 参数 `input`：输入视图。
- 返回：处理结果。
#### `HeaderCaseNorm::Equivalent`（方法）

```cpp
static bool Equivalent(StringView left, StringView right) noexcept
```

判定两个字符串经处理后的结果是否一致。

- 参数 `left`：左侧文本。
- 参数 `right`：右侧文本。
- 返回：一致返回 true。
#### `HeaderCaseNorm::IsEmpty`（方法）

```cpp
static bool IsEmpty(StringView input) noexcept
```

判定文本经裁剪后是否为空。

- 参数 `input`：输入视图。
- 返回：结果为空返回 true。
## ASL/Net/HeaderMapKernels.h

#### `HeaderMapKernels`（类型）

```cpp
class HeaderMapKernels final {
```

HTTP 头名大小写不敏感查找内核内核。

#### `HeaderMapKernels::HeaderMapKernels`（方法）

```cpp
HeaderMapKernels()
```

静态类，禁止实例化。

#### `HeaderMapKernels::EqualsIgnoreCase`（方法）

```cpp
static bool EqualsIgnoreCase(StringView a, StringView b) noexcept
```

ASCII 大小写不敏感比较。

- 参数 `a`：第一段文本。
- 参数 `b`：第二段文本。
- 返回：相等返回 true。
#### `HeaderMapKernels::Find`（方法）

```cpp
static bool Find(const StringView* names, const StringView* values, SizeType count, StringView key, String& output)
```

查找首个匹配的头值。

- 参数 `names`：头名数组。
- 参数 `values`：头值数组。
- 参数 `count`：头数量。
- 参数 `key`：目标头名。
- 参数 `output`：输出头值（先清空）。
- 返回：找到返回 true。
#### `HeaderMapKernels::Count`（方法）

```cpp
static SizeType Count(const StringView* names, SizeType count, StringView key) noexcept
```

统计同名头出现次数。

- 参数 `names`：头名数组。
- 参数 `count`：头数量。
- 参数 `key`：目标头名。
- 返回：命中次数。
#### `HeaderMapKernels::HammingDistance`（方法）

```cpp
static SizeType HammingDistance(UInt64 left, UInt64 right) noexcept
```

两个 64 位字的汉明距离（SWAR 位计数）。

- 参数 `left`：左侧字。
- 参数 `right`：右侧字。
- 返回：不同位的个数。
#### `HeaderMapKernels::JaccardBits`（方法）

```cpp
static double JaccardBits(UInt64 left, UInt64 right) noexcept
```

两个位集的 Jaccard 相似度（交集除以并集）。

- 参数 `left`：左侧位集。
- 参数 `right`：右侧位集。
- 返回：0 到 1 的相似度。
#### `HeaderMapKernels::BoundedLevenshteinLite`（方法）

```cpp
static SizeType BoundedLevenshteinLite(const char* first, SizeType firstLength, const char* second, SizeType secondLength, SizeType limit) noexcept
```

带上限截断的编辑距离（第二串不超过 64 字符，超过上限返回 limit + 1）。

- 参数 `first`：第一串。
- 参数 `firstLength`：第一串长度。
- 参数 `second`：第二串。
- 参数 `secondLength`：第二串长度，须不大于 64。
- 参数 `limit`：距离上限。
- 返回：编辑距离；超过上限或未支持长度返回 limit + 1。
#### `HeaderMapKernels::ApproxSimilarity`（方法）

```cpp
static double ApproxSimilarity(const char* first, SizeType firstLength, const char* second, SizeType secondLength) noexcept
```

基于字节直方图的近似相似度（允许精度损失，线性时间）。

- 参数 `first`：第一串。
- 参数 `firstLength`：第一串长度。
- 参数 `second`：第二串。
- 参数 `secondLength`：第二串长度。
- 返回：0 到 1 的相似度。
#### `HeaderMapKernels::CommonPrefixLength`（方法）

```cpp
static SizeType CommonPrefixLength(const char* first, SizeType firstLength, const char* second, SizeType secondLength) noexcept
```

公共前缀长度（每次比较 8 字节块的快速路径）。

- 参数 `first`：第一串。
- 参数 `firstLength`：第一串长度。
- 参数 `second`：第二串。
- 参数 `secondLength`：第二串长度。
- 返回：公共前缀字符数。
## ASL/Net/HeaderNameLookup.h

#### `HeaderNameLookup`（类型）

```cpp
class HeaderNameLookup final {
```

常见 HTTP 头名的大小写不敏感识别。

- 说明：先按长度与首字母分派，再做逐字符比较，避免为每个头名建哈希； 识别结果是枚举，后续 switch 比字符串比较更快。
#### `HeaderNameLookup::Field`（类型）

```cpp
enum class Field {
```

常见头字段标识。

#### `HeaderNameLookup::Unknown`（枚举值）

```cpp
Unknown = 0
```

未知字段。

#### `HeaderNameLookup::ContentLength`（枚举值）

```cpp
ContentLength
```

Content-Length。

#### `HeaderNameLookup::ContentType`（枚举值）

```cpp
ContentType
```

Content-Type。

#### `HeaderNameLookup::Host`（枚举值）

```cpp
Host
```

Host。

#### `HeaderNameLookup::Connection`（枚举值）

```cpp
Connection
```

Connection。

#### `HeaderNameLookup::TransferEncoding`（枚举值）

```cpp
TransferEncoding
```

Transfer-Encoding。

#### `HeaderNameLookup::Accept`（枚举值）

```cpp
Accept
```

Accept。

#### `HeaderNameLookup::AcceptEncoding`（枚举值）

```cpp
AcceptEncoding
```

Accept-Encoding。

#### `HeaderNameLookup::UserAgent`（枚举值）

```cpp
UserAgent
```

User-Agent。

#### `HeaderNameLookup::Cookie`（枚举值）

```cpp
Cookie
```

Cookie。

#### `HeaderNameLookup::CacheControl`（枚举值）

```cpp
CacheControl
```

Cache-Control。

#### `HeaderNameLookup::Authorization`（枚举值）

```cpp
Authorization
```

Authorization。

#### `HeaderNameLookup::Referer`（枚举值）

```cpp
Referer
```

Referer。

#### `HeaderNameLookup::ETag`（枚举值）

```cpp
ETag
```

ETag。

#### `HeaderNameLookup::Server`（枚举值）

```cpp
Server
```

Server。

#### `HeaderNameLookup::Date`（枚举值）

```cpp
Date
```

Date。

#### `HeaderNameLookup::HeaderNameLookup`（方法）

```cpp
HeaderNameLookup()
```

静态类，禁止实例化。

#### `HeaderNameLookup::Identify`（方法）

```cpp
static Field Identify(const char* name, SizeType length) noexcept
```

识别头字段名。

- 参数 `name`：字段名（不含冒号）。
- 参数 `length`：字节数。
- 返回：识别到的字段；未知返回 Unknown。
#### `HeaderNameLookup::Name`（方法）

```cpp
static const char* Name(Field field) noexcept
```

取字段的规范名称。

- 参数 `field`：字段标识。
- 返回：规范名（静态存储）；未知返回空串。
#### `HeaderNameLookup::PrefixSum`（方法）

```cpp
static void PrefixSum(const Int32* data, SizeType length, Int32* output) noexcept
```

前缀和扫描：output[i] 为 data[0..i] 之和。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `output`：输出数组。
- 返回：无返回值；length 为 0 时不动作。
#### `HeaderNameLookup::DiffArray`（方法）

```cpp
static void DiffArray(const Int32* data, SizeType length, Int32* output) noexcept
```

一阶差分：output[0] = data[0]，其余为 data[i] - data[i-1]。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `output`：输出数组。
- 返回：无返回值。
#### `HeaderNameLookup::RunningMax`（方法）

```cpp
static void RunningMax(const Int32* data, SizeType length, Int32* output) noexcept
```

前缀最大值扫描。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `output`：输出数组。
- 返回：无返回值。
#### `HeaderNameLookup::RunningMin`（方法）

```cpp
static void RunningMin(const Int32* data, SizeType length, Int32* output) noexcept
```

前缀最小值扫描。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `output`：输出数组。
- 返回：无返回值。
#### `HeaderNameLookup::RangeSumPrefix`（方法）

```cpp
static Int32 RangeSumPrefix(const Int32* prefix, SizeType length, SizeType from, SizeType to) noexcept
```

由前缀和数组求闭区间 [from, to] 的元素和。

- 参数 `prefix`：前缀和数组。
- 参数 `length`：数组长度。
- 参数 `from`：起始下标。
- 参数 `to`：结束下标（含）。
- 返回：区间和；参数越界返回 0。
## ASL/Net/HeaderQuality.h

#### `HeaderQuality`（类型）

```cpp
class HeaderQuality final {
```

HTTP q 值解析工具。

#### `HeaderQuality::HeaderQuality`（方法）

```cpp
HeaderQuality()
```

静态类，禁止实例化。

#### `HeaderQuality::Parse`（方法）

```cpp
static double Parse(StringView text) noexcept
```

解析 q 参数值（0 到 1，非法返回 -1）。

- 参数 `text`：输入文本。
- 返回：质量值或 -1。
#### `HeaderQuality::IsAcceptable`（方法）

```cpp
static bool IsAcceptable(StringView text, double threshold) noexcept
```

判定 q 值是否达到阈值。

- 参数 `text`：输入文本。
- 参数 `threshold`：阈值。
- 返回：达到阈值返回 true。
#### `HeaderQuality::Default`（方法）

```cpp
static double Default(StringView text) noexcept
```

无 q 参数时返回默认质量 1.0，否则返回解析值。

- 参数 `text`：输入文本。
- 返回：质量值。
#### `HeaderQuality::HasQuality`（方法）

```cpp
static bool HasQuality(StringView text) noexcept
```

判定文本是否含 q 参数。

- 参数 `text`：输入文本。
- 返回：包含 q= 前缀返回 true。
## ASL/Net/HeaderTokenSplit.h

#### `HeaderTokenSplit`（类型）

```cpp
class HeaderTokenSplit final {
```

HTTP 逗号分隔令牌统计工具。

#### `HeaderTokenSplit::HeaderTokenSplit`（方法）

```cpp
HeaderTokenSplit()
```

静态类，禁止实例化。

#### `HeaderTokenSplit::Count`（方法）

```cpp
static SizeType Count(StringView text) noexcept
```

统计逗号分隔的非空令牌数（忽略首尾空白）。

- 参数 `text`：输入头部值。
- 返回：令牌个数。
#### `HeaderTokenSplit::At`（方法）

```cpp
static StringView At(StringView text, SizeType index) noexcept
```

取第 index 个非空令牌的裁剪视图。

- 参数 `text`：输入头部值。
- 参数 `index`：零基序号。
- 返回：令牌视图；越界返回空视图。
#### `HeaderTokenSplit::ContainsToken`（方法）

```cpp
static bool ContainsToken(StringView text, StringView target) noexcept
```

判定令牌集合中是否含指定令牌（ASCII 大小写不敏感）。

- 参数 `text`：输入头部值。
- 参数 `target`：目标令牌。
- 返回：包含返回 true。
#### `HeaderTokenSplit::Join`（方法）

```cpp
static String Join(StringView first, StringView second) noexcept
```

把两个令牌用逗号连接（空白令牌跳过）。

- 参数 `first`：第一令牌。
- 参数 `second`：第二令牌。
- 返回：连接结果。
## ASL/Net/HeaderValueTrim.h

#### `HeaderValueTrim`（类型）

```cpp
class HeaderValueTrim final {
```

HTTP 头部值空白裁剪工具。

#### `HeaderValueTrim::HeaderValueTrim`（方法）

```cpp
HeaderValueTrim()
```

静态类，禁止实例化。

#### `HeaderValueTrim::Apply`（方法）

```cpp
static void Apply(String& value) noexcept
```

HTTP 头部值空白裁剪（原地修改）。

- 参数 `value`：待处理字符串。
- 返回：无返回值。
#### `HeaderValueTrim::Convert`（方法）

```cpp
static String Convert(StringView input) noexcept
```

HTTP 头部值空白裁剪并返回新串。

- 参数 `input`：输入视图。
- 返回：处理结果。
#### `HeaderValueTrim::Equivalent`（方法）

```cpp
static bool Equivalent(StringView left, StringView right) noexcept
```

判定两个字符串经处理后的结果是否一致。

- 参数 `left`：左侧文本。
- 参数 `right`：右侧文本。
- 返回：一致返回 true。
#### `HeaderValueTrim::IsEmpty`（方法）

```cpp
static bool IsEmpty(StringView input) noexcept
```

判定文本经裁剪后是否为空。

- 参数 `input`：输入视图。
- 返回：结果为空返回 true。
## ASL/Net/HostHeaderScan.h

#### `HostHeaderScan`（类型）

```cpp
class HostHeaderScan final {
```

Host 头 / authority 的主机与端口拆分。

- 说明：同时处理 IPv6 方括号形式（[::1]:8080）与普通主机名， 端口缺省时返回 0，由调用方决定默认值（http 80 / https 443）。
#### `HostHeaderScan::HostHeaderScan`（方法）

```cpp
HostHeaderScan()
```

静态类，禁止实例化。

#### `HostHeaderScan::Split`（方法）

```cpp
static bool Split(StringView value, StringView& host, UInt16& port) noexcept
```

拆分主机与端口。

- 参数 `value`：Host 头文本。
- 参数 `host`：输出主机（IPv6 不含方括号）。
- 参数 `port`：输出端口；缺省为 0。
- 返回：格式合法返回 true。
#### `HostHeaderScan::IsLoopback`（方法）

```cpp
static bool IsLoopback(StringView host) noexcept
```

判断主机名是否为回环地址文本。

- 参数 `host`：主机名。
- 返回：是回环返回 true。
#### `HostHeaderScan::FixedFromDouble`（方法）

```cpp
static Int32 FixedFromDouble(double value) noexcept
```

把浮点数转为 Q16.16 定点数（截断，损失小数精度）。

- 参数 `value`：浮点值。
- 返回：定点表示。
#### `HostHeaderScan::FixedToDouble`（方法）

```cpp
static double FixedToDouble(Int32 value) noexcept
```

把 Q16.16 定点数转为浮点数。

- 参数 `value`：定点表示。
- 返回：浮点值。
#### `HostHeaderScan::FixedMul`（方法）

```cpp
static Int32 FixedMul(Int32 left, Int32 right) noexcept
```

Q16.16 定点乘法（64 位中间量，末端四舍五入）。

- 参数 `left`：左侧定点数。
- 参数 `right`：右侧定点数。
- 返回：乘积定点数。
#### `HostHeaderScan::FixedDiv`（方法）

```cpp
static Int32 FixedDiv(Int32 left, Int32 right) noexcept
```

Q16.16 定点除法；除数为 0 返回 0。

- 参数 `left`：被除数。
- 参数 `right`：除数。
- 返回：商的定点数。
#### `HostHeaderScan::FixedSqrt`（方法）

```cpp
static Int32 FixedSqrt(Int32 value) noexcept
```

Q16.16 定点平方根近似（整数牛顿迭代，损失低位精度）。

- 参数 `value`：非负定点数。
- 返回：平方根定点数；负数返回 0。
## ASL/Net/HostLabelValidate.h

#### `HostLabelValidate`（类型）

```cpp
class HostLabelValidate final {
```

主机名标签校验工具。

#### `HostLabelValidate::HostLabelValidate`（方法）

```cpp
HostLabelValidate()
```

静态类，禁止实例化。

#### `HostLabelValidate::IsValid`（方法）

```cpp
static bool IsValid(StringView host) noexcept
```

校验点分主机名是否合法。

- 参数 `host`：主机名（总长不超过 253）。
- 返回：标签 1..63、首尾字母数字且字符集合法返回 true。
## ASL/Net/HostPortSplit.h

#### `HostPortSplit`（类型）

```cpp
class HostPortSplit final {
```

主机端口拆分工具。

#### `HostPortSplit::HostPortSplit`（方法）

```cpp
HostPortSplit()
```

静态类，禁止实例化。

#### `HostPortSplit::Split`（方法）

```cpp
static bool Split(StringView hostPort, String& host, UInt16& port)
```

拆分主机与端口，支持方括号 IPv6 形式。

- 参数 `hostPort`：主机端口文本。
- 参数 `host`：输出主机（先清空）。
- 参数 `port`：输出端口，未指定时为 0。
- 返回：成功解析端口返回 true。
## ASL/Net/HostnameMatch.h

#### `HostnameMatch`（类型）

```cpp
class HostnameMatch final {
```

主机名通配匹配工具（忽略大小写）。

#### `HostnameMatch::HostnameMatch`（方法）

```cpp
HostnameMatch()
```

静态类，禁止实例化。

#### `HostnameMatch::Match`（方法）

```cpp
static bool Match(StringView pattern, StringView host) noexcept
```

判断主机名是否匹配模式。

- 参数 `pattern`：模式：精确、*.后缀、.后缀 或 *。
- 参数 `host`：待匹配主机名。
- 返回：匹配返回 true。
## ASL/Net/Http3Frame.h

#### `Http3FrameType`（类型）

```cpp
enum class Http3FrameType : UInt64 {
```

HTTP/3 帧类型。

#### `Data`（枚举值）

```cpp
Data = 0x00
```

枚举值 `Data`。

#### `Headers`（枚举值）

```cpp
Headers = 0x01
```

枚举值 `Headers`。

#### `CancelPush`（枚举值）

```cpp
CancelPush = 0x03
```

枚举值 `CancelPush`。

#### `Settings`（枚举值）

```cpp
Settings = 0x04
```

枚举值 `Settings`。

#### `PushPromise`（枚举值）

```cpp
PushPromise = 0x05
```

枚举值 `PushPromise`。

#### `GoAway`（枚举值）

```cpp
GoAway = 0x07
```

枚举值 `GoAway`。

#### `MaxPushId`（枚举值）

```cpp
MaxPushId = 0x0D
```

枚举值 `MaxPushId`。

#### `Http3Frame`（类型）

```cpp
struct Http3Frame final {
```

一帧。

#### `Http3Frame::Type`（字段）

```cpp
UInt64 Type
```

帧类型（使用 UInt64 以保留未知类型）。

#### `Http3Frame::Payload`（字段）

```cpp
std::vector<UInt8> Payload
```

载荷。

#### `Http3Setting`（类型）

```cpp
struct Http3Setting final {
```

一个设置项。

#### `Http3Setting::Identifier`（字段）

```cpp
UInt64 Identifier
```

设置标识。

#### `Http3Setting::Value`（字段）

```cpp
UInt64 Value
```

设置值。

#### `Http3Codec`（类型）

```cpp
class Http3Codec final {
```

HTTP/3 帧编解码器。

#### `Http3Codec::Http3Codec`（方法）

```cpp
Http3Codec()
```

构造 `Http3Codec`：按参数初始化实例。

#### `Http3Codec::EncodeFrame`（方法）

```cpp
static bool EncodeFrame(const Http3Frame& frame, std::vector<UInt8>& output)
```

追加一帧（类型 + 长度 + 载荷）。

#### `Http3Codec::DecodeFrame`（方法）

```cpp
static bool DecodeFrame(const UInt8* data, SizeType size, Http3Frame& frame, SizeType& consumed) noexcept
```

解析一帧；成功时 consumed 为本帧总字节数。

#### `Http3Codec::DecodeFrames`（方法）

```cpp
static bool DecodeFrames(const UInt8* data, SizeType size, std::vector<Http3Frame>& frames)
```

解析连续的若干帧（要求全部字节都构成帧）。

#### `Http3Codec::EncodeSettings`（方法）

```cpp
static bool EncodeSettings( const std::vector<Http3Setting>& settings, std::vector<UInt8>& payload)
```

编码 SETTINGS 载荷（重复标识返回 false）。

#### `Http3Codec::DecodeSettings`（方法）

```cpp
static bool DecodeSettings( const std::vector<UInt8>& payload, std::vector<Http3Setting>& settings) noexcept
```

解析 SETTINGS 载荷（重复标识返回 false）。

#### `Http3Codec::BuildSettingsFrame`（方法）

```cpp
static bool BuildSettingsFrame( const std::vector<Http3Setting>& settings, Http3Frame& frame)
```

构造 SETTINGS 帧。

#### `Http3Codec::BuildGoAway`（方法）

```cpp
static std::vector<UInt8> BuildGoAway(UInt64 streamId)
```

GOAWAY 载荷：流 ID。

#### `Http3Codec::ParseGoAway`（方法）

```cpp
static bool ParseGoAway(const std::vector<UInt8>& payload, UInt64& streamId) noexcept
```

解析 GOAWAY 载荷。

#### `Http3Codec::BuildMaxPushId`（方法）

```cpp
static std::vector<UInt8> BuildMaxPushId(UInt64 pushId)
```

MAX_PUSH_ID 载荷。

## ASL/Net/HttpAcceptParse.h

#### `HttpAcceptParse`（类型）

```cpp
class HttpAcceptParse final {
```

Accept 与质量值协商工具。

#### `HttpAcceptParse::HttpAcceptParse`（方法）

```cpp
HttpAcceptParse()
```

静态工具类，禁止实例化。

#### `HttpAcceptParse::ParseMediaRange`（方法）

```cpp
static bool ParseMediaRange(StringView range, String& type, String& subtype, double& quality) noexcept
```

解析单个带 q 参数的 Accept 媒体范围。

- 参数 `range`：形如 text/html;q=0.8 的范围。
- 参数 `type`：输出主类型。
- 参数 `subtype`：输出子类型。
- 参数 `quality`：输出质量值。
- 返回：解析成功返回 true。
#### `HttpAcceptParse::Matches`（方法）

```cpp
static bool Matches(StringView range, StringView mediaType) noexcept
```

判断媒体范围是否匹配具体媒体类型（支持通配符）。

- 参数 `range`：媒体范围（可含 q 参数）。
- 参数 `mediaType`：形如 text/html 的媒体类型。
- 返回：匹配返回 true。
#### `HttpAcceptParse::QualityOf`（方法）

```cpp
static double QualityOf(StringView header, StringView mediaType) noexcept
```

计算 Accept 头对指定媒体类型的最佳质量值。

- 参数 `header`：Accept 头值。
- 参数 `mediaType`：目标媒体类型。
- 返回：最高质量值；无匹配返回 0。
#### `HttpAcceptParse::BestOf`（方法）

```cpp
static StringView BestOf(const Collections::List<StringView>& candidates, StringView header) noexcept
```

在候选媒体类型中按质量值选出最优项。

- 参数 `candidates`：候选媒体类型列表。
- 参数 `header`：Accept 头值。
- 返回：质量最高的候选；全不匹配返回空视图。
#### `HttpAcceptParse::ParseQ`（方法）

```cpp
static double ParseQ(StringView text) noexcept
```

解析单个 q 参数质量值。

- 参数 `text`：形如 q=0.75 或 0.75 的文本。
- 返回：质量值 0-1；非法返回 -1。
## ASL/Net/HttpAuthChallenge.h

#### `HttpAuthChallenge`（类型）

```cpp
class HttpAuthChallenge final {
```

WWW-Authenticate 挑战头解析工具。

#### `HttpAuthChallenge::HttpAuthChallenge`（方法）

```cpp
HttpAuthChallenge()
```

静态工具类，禁止实例化。

#### `HttpAuthChallenge::Scheme`（方法）

```cpp
static StringView Scheme(StringView challenge) noexcept
```

提取认证挑战的方案名。

- 参数 `challenge`：WWW-Authenticate 头值。
- 返回：方案名视图；空输入返回空视图。
#### `HttpAuthChallenge::IsScheme`（方法）

```cpp
static bool IsScheme(StringView challenge, StringView expected) noexcept
```

判断挑战头是否使用指定认证方案。

- 参数 `challenge`：挑战头值。
- 参数 `expected`：期望方案名。
- 返回：方案匹配返回 true。
#### `HttpAuthChallenge::Param`（方法）

```cpp
static StringView Param(StringView challenge, StringView key) noexcept
```

提取挑战头中的带引号或无引号参数值。

- 参数 `challenge`：挑战头值。
- 参数 `key`：参数名。
- 返回：参数值视图；不存在返回空视图。
#### `HttpAuthChallenge::HasParam`（方法）

```cpp
static bool HasParam(StringView challenge, StringView key) noexcept
```

判断挑战头是否包含指定参数。

- 参数 `challenge`：挑战头值。
- 参数 `key`：参数名。
- 返回：包含返回 true。
#### `HttpAuthChallenge::Realm`（方法）

```cpp
static StringView Realm(StringView challenge) noexcept
```

提取挑战头中的 realm 参数。

- 参数 `challenge`：挑战头值。
- 返回：realm 文本；未指定返回空视图。
## ASL/Net/HttpBearer.h

#### `HttpBearer`（类型）

```cpp
class HttpBearer final {
```

Bearer 令牌子工具。

#### `HttpBearer::HttpBearer`（方法）

```cpp
HttpBearer()
```

静态类，禁止实例化。

#### `HttpBearer::Parse`（方法）

```cpp
static bool Parse(StringView header, String& token)
```

解析 Authorization 中的 Bearer 令牌子。

- 参数 `header`：头部值。
- 参数 `token`：输出令牌。
- 返回：格式合法返回 true。
#### `HttpBearer::Format`（方法）

```cpp
static SizeType Format(StringView token, String& output)
```

生成 Authorization 的 Bearer 头部值。

- 参数 `token`：令牌（非空、无空白与控制字符）。
- 参数 `output`：输出字符串（先清空）。
- 返回：合法返回输出长度，否则 0。
## ASL/Net/HttpCacheControl.h

#### `HttpCacheControl`（类型）

```cpp
class HttpCacheControl final {
```

Cache-Control 指令解析工具。

#### `HttpCacheControl::HttpCacheControl`（方法）

```cpp
HttpCacheControl()
```

静态类，禁止实例化。

#### `HttpCacheControl::MaxAge`（方法）

```cpp
static bool MaxAge(StringView header, UInt64& seconds)
```

提取 max-age 秒数。

- 参数 `header`：Cache-Control 字段值。
- 参数 `seconds`：输出秒数。
- 返回：存在且为合法十进制数返回 true。
#### `HttpCacheControl::HasDirective`（方法）

```cpp
static bool HasDirective(StringView header, StringView name)
```

判断是否包含指定指令（忽略参数部分）。

- 参数 `header`：Cache-Control 字段值。
- 参数 `name`：指令名（大小写不敏感）。
- 返回：存在返回 true。
## ASL/Net/HttpCacheKey.h

#### `HttpCacheKey`（类型）

```cpp
class HttpCacheKey final {
```

HTTP 缓存键构造与归一化工具。

#### `HttpCacheKey::HttpCacheKey`（方法）

```cpp
HttpCacheKey()
```

静态工具类，禁止实例化。

#### `HttpCacheKey::Build`（方法）

```cpp
static String Build(StringView method, StringView uri, StringView varyHeader) noexcept
```

由方法、URI 与 Vary 头构造规范缓存键。

- 参数 `method`：请求方法。
- 参数 `uri`：规范请求 URI。
- 参数 `varyHeader`：Vary 头值（可空）。
- 返回：缓存键文本。
#### `HttpCacheKey::NormalizeVary`（方法）

```cpp
static String NormalizeVary(StringView vary) noexcept
```

将 Vary 头字段名去重并转为小写逗号分隔。

- 参数 `vary`：Vary 头值。
- 返回：规范化后的 Vary 文本。
#### `HttpCacheKey::Hash`（方法）

```cpp
static UInt64 Hash(StringView key) noexcept
```

对缓存键计算稳定 64 位哈希。

- 参数 `key`：缓存键文本。
- 返回：64 位哈希值。
#### `HttpCacheKey::IsVaryStar`（方法）

```cpp
static bool IsVaryStar(StringView vary) noexcept
```

判断 Vary 头是否包含通配符星号。

- 参数 `vary`：Vary 头值。
- 返回：含星号返回 true。
#### `HttpCacheKey::IsCacheableMethod`（方法）

```cpp
static bool IsCacheableMethod(StringView method) noexcept
```

判断请求方法是否允许响应缓存。

- 参数 `method`：请求方法。
- 返回：GET 或 HEAD 返回 true。
## ASL/Net/HttpCookieBuild.h

#### `HttpCookieBuild`（类型）

```cpp
class HttpCookieBuild final {
```

Set-Cookie 响应头构造与解析工具。

#### `HttpCookieBuild::HttpCookieBuild`（方法）

```cpp
HttpCookieBuild()
```

静态工具类，禁止实例化。

#### `HttpCookieBuild::Build`（方法）

```cpp
static String Build(StringView name, StringView value, bool httpOnly, bool secure, StringView sameSite) noexcept
```

构造 Set-Cookie 头值。

- 参数 `name`：Cookie 名。
- 参数 `value`：Cookie 值。
- 参数 `httpOnly`：是否 HttpOnly。
- 参数 `secure`：是否 Secure。
- 参数 `sameSite`：SameSite 属性值，可空。
- 返回：Set-Cookie 头值文本。
#### `HttpCookieBuild::NameOf`（方法）

```cpp
static StringView NameOf(StringView setCookie) noexcept
```

提取 Set-Cookie 中的 Cookie 名。

- 参数 `setCookie`：Set-Cookie 头值。
- 返回：Cookie 名视图；格式非法返回空视图。
#### `HttpCookieBuild::ValueOf`（方法）

```cpp
static StringView ValueOf(StringView setCookie) noexcept
```

提取 Set-Cookie 中的 Cookie 值。

- 参数 `setCookie`：Set-Cookie 头值。
- 返回：Cookie 值视图；格式非法返回空视图。
#### `HttpCookieBuild::HasAttribute`（方法）

```cpp
static bool HasAttribute(StringView setCookie, StringView attribute) noexcept
```

判断 Set-Cookie 是否设置指定属性（大小写不敏感）。

- 参数 `setCookie`：Set-Cookie 头值。
- 参数 `attribute`：属性名，如 HttpOnly。
- 返回：包含返回 true。
#### `HttpCookieBuild::IsValidName`（方法）

```cpp
static bool IsValidName(StringView name) noexcept
```

校验 Cookie 名是否为合法 HTTP token。

- 参数 `name`：Cookie 名。
- 返回：合法返回 true。
## ASL/Net/HttpDateEpoch.h

#### `HttpDateEpoch`（类型）

```cpp
class HttpDateEpoch final {
```

HTTP 日期与 Unix 时间戳转换工具。

#### `HttpDateEpoch::HttpDateEpoch`（方法）

```cpp
HttpDateEpoch()
```

静态类，禁止实例化。

#### `HttpDateEpoch::Parse`（方法）

```cpp
static bool Parse(StringView text, Int64& epochSeconds) noexcept
```

解析 IMF-fixdate 为 Unix 秒。

- 参数 `text`：日期文本，如 Sun, 06 Nov 1994 08:49:37 GMT。
- 参数 `epochSeconds`：输出 Unix 秒。
- 返回：合法返回 true。
#### `HttpDateEpoch::Format`（方法）

```cpp
static SizeType Format(Int64 epochSeconds, String& output)
```

把 Unix 秒格式化为 IMF-fixdate。

- 参数 `epochSeconds`：Unix 秒。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数；负时间戳返回 0。
#### `HttpDateEpoch::MonthIndex`（方法）

```cpp
static UInt32 MonthIndex(StringView name) noexcept
```

月份英文缩写转序号（1-12）。

- 参数 `name`：三字母月份名。
- 返回：月份序号；非法返回 0。
#### `HttpDateEpoch::MonthName`（方法）

```cpp
static StringView MonthName(UInt32 month) noexcept
```

月份序号转英文缩写。

- 参数 `month`：月份（1-12）。
- 返回：缩写；非法返回空视图。
## ASL/Net/HttpDateParseLite.h

#### `HttpDateParseLite`（类型）

```cpp
class HttpDateParseLite final {
```

HTTP 日期解析与 IMF-fixdate 格式化工具。

#### `HttpDateParseLite::HttpDateParseLite`（方法）

```cpp
HttpDateParseLite()
```

静态工具类，禁止实例化。

#### `HttpDateParseLite::ParseImfFixdate`（方法）

```cpp
static bool ParseImfFixdate(StringView text, Int64& epoch) noexcept
```

解析 IMF-fixdate 文本为 Unix 秒时间戳。

- 参数 `text`：形如 Sun, 06 Nov 1994 08:49:37 GMT 的日期。
- 参数 `epoch`：输出 Unix 秒。
- 返回：解析成功返回 true。
#### `HttpDateParseLite::DaysFromCivil`（方法）

```cpp
static Int64 DaysFromCivil(Int32 year, Int32 month, Int32 day) noexcept
```

将公历年月日转换为自 1970-01-01 起的天数。

- 参数 `year`：年份。
- 参数 `month`：月份（1-12）。
- 参数 `day`：日期（1-31）。
- 返回：天数；可含负值。
#### `HttpDateParseLite::FormatImfFixdate`（方法）

```cpp
static String FormatImfFixdate(Int64 epoch) noexcept
```

将 Unix 秒格式化为 IMF-fixdate 文本。

- 参数 `epoch`：Unix 秒时间戳。
- 返回：形如 Sun, 06 Nov 1994 08:49:37 GMT 的文本。
#### `HttpDateParseLite::IsHttpDate`（方法）

```cpp
static bool IsHttpDate(StringView text) noexcept
```

判断文本是否为合法 IMF-fixdate。

- 参数 `text`：日期文本。
- 返回：合法返回 true。
#### `HttpDateParseLite::IsExpired`（方法）

```cpp
static bool IsExpired(Int64 epoch, Int64 nowEpoch) noexcept
```

判断日期时间戳是否已过期。

- 参数 `epoch`：目标时间戳。
- 参数 `nowEpoch`：当前时间戳。
- 返回：已过期返回 true。
## ASL/Net/HttpETag.h

#### `HttpETag`（类型）

```cpp
class HttpETag final {
```

HTTP ETag 工具。

#### `HttpETag::HttpETag`（方法）

```cpp
HttpETag()
```

静态类，禁止实例化。

#### `HttpETag::Format`（方法）

```cpp
static bool Format(StringView value, bool weak, String& output)
```

格式化强/弱 ETag。

- 参数 `value`：实体标签值（不含引号与反斜杠）。
- 参数 `weak`：是否生成弱 ETag（W/ 前缀）。
- 参数 `output`：输出字符串（先清空）。
- 返回：成功返回 true；值含非法字符时返回 false。
#### `HttpETag::Parse`（方法）

```cpp
static bool Parse(StringView header, bool& weak, String& value)
```

解析 ETag 文本。

- 参数 `header`：ETag 文本。
- 参数 `weak`：输出是否弱 ETag。
- 参数 `value`：输出标签值。
- 返回：格式合法返回 true。
#### `HttpETag::WeakEquals`（方法）

```cpp
static bool WeakEquals(StringView left, StringView right)
```

按弱比较规则比较两个 ETag（忽略 W/ 前缀）。

- 参数 `left`：左 ETag。
- 参数 `right`：右 ETag。
- 返回：标签值相同返回 true。
#### `HttpETag::StrongEquals`（方法）

```cpp
static bool StrongEquals(StringView left, StringView right)
```

按强比较规则比较两个 ETag（弱标记也须一致）。

- 参数 `left`：左 ETag。
- 参数 `right`：右 ETag。
- 返回：弱标记与标签值都相同返回 true。
## ASL/Net/HttpFieldSplit.h

#### `HttpFieldSplit`（类型）

```cpp
class HttpFieldSplit final {
```

HTTP 头字段拆分工具。

#### `HttpFieldSplit::HttpFieldSplit`（方法）

```cpp
HttpFieldSplit()
```

静态类，禁止实例化。

#### `HttpFieldSplit::Split`（方法）

```cpp
static bool Split(StringView line, StringView& name, StringView& value)
```

按首个冒号拆分 HTTP 头行并裁剪两侧空白。

- 参数 `line`：头行文本。
- 参数 `name`：输出字段名视图。
- 参数 `value`：输出字段值视图。
- 返回：存在非空字段名返回 true。
## ASL/Net/HttpForwardedFor.h

#### `HttpForwardedFor`（类型）

```cpp
class HttpForwardedFor final {
```

X-Forwarded-For 解析工具。

#### `HttpForwardedFor::HttpForwardedFor`（方法）

```cpp
HttpForwardedFor()
```

静态类，禁止实例化。

#### `HttpForwardedFor::FirstClient`（方法）

```cpp
static bool FirstClient(StringView header, String& address)
```

提取链中最左侧客户端地址（不含端口）。

- 参数 `header`：X-Forwarded-For 值。
- 参数 `address`：输出地址。
- 返回：存在有效条目返回 true。
## ASL/Net/HttpHeaderBuild.h

#### `HttpHeaderBuild`（类型）

```cpp
class HttpHeaderBuild final {
```

HTTP 头行拼装与多值管理工具。

#### `HttpHeaderBuild::HttpHeaderBuild`（方法）

```cpp
HttpHeaderBuild()
```

静态工具类，禁止实例化。

#### `HttpHeaderBuild::FieldLine`（方法）

```cpp
static String FieldLine(StringView name, StringView value) noexcept
```

拼装单条 HTTP 头行（含尾部 CRLF）。

- 参数 `name`：头字段名。
- 参数 `value`：头字段值。
- 返回：形如 Name: value 的头行。
#### `HttpHeaderBuild::JoinValues`（方法）

```cpp
static String JoinValues(const Collections::List<StringView>& values) noexcept
```

用逗号与空格连接多个同名字段值。

- 参数 `values`：字段值列表。
- 返回：合并后的单个头值。
#### `HttpHeaderBuild::IsToken`（方法）

```cpp
static bool IsToken(StringView text) noexcept
```

按 RFC7230 校验 HTTP token 字符集合。

- 参数 `text`：待校验文本。
- 返回：非空且全为 token 字符返回 true。
#### `HttpHeaderBuild::HasCRLFInjection`（方法）

```cpp
static bool HasCRLFInjection(StringView text) noexcept
```

检测头值中是否存在 CR 或 LF 注入字符。

- 参数 `text`：头字段值。
- 返回：含 CR 或 LF 返回 true。
#### `HttpHeaderBuild::CountFields`（方法）

```cpp
static SizeType CountFields(StringView block) noexcept
```

统计头部块中的头行数量。

- 参数 `block`：以 CRLFCRLF 结尾的头部文本。
- 返回：非空头行数量。
## ASL/Net/HttpHeaderKernels.h

#### `HttpHeaderKernels`（类型）

```cpp
class HttpHeaderKernels final {
```

HTTP 头文本扫描内核工具。

#### `HttpHeaderKernels::HttpHeaderKernels`（方法）

```cpp
HttpHeaderKernels()
```

静态类，禁止实例化。

#### `HttpHeaderKernels::TrimOws`（方法）

```cpp
static StringView TrimOws(StringView text) noexcept
```

裁剪首尾空格与制表符。

- 参数 `text`：输入文本。
- 返回：裁剪后的视图。
#### `HttpHeaderKernels::EqualsIgnoreCase`（方法）

```cpp
static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
```

忽略 ASCII 大小写比较文本。

- 参数 `left`：左文本。
- 参数 `right`：右文本。
- 返回：相等返回 true。
#### `HttpHeaderKernels::StartsWithIgnoreCase`（方法）

```cpp
static bool StartsWithIgnoreCase(StringView text, StringView prefix) noexcept
```

忽略大小写判断前缀。

- 参数 `text`：文本。
- 参数 `prefix`：前缀。
- 返回：匹配返回 true。
#### `HttpHeaderKernels::FindHeaderValue`（方法）

```cpp
static bool FindHeaderValue(StringView headers, StringView name, StringView& value) noexcept
```

在多行头文本中查找指定字段值。

- 参数 `headers`：CRLF/LF 分隔的头文本。
- 参数 `name`：字段名（大小写不敏感）。
- 参数 `value`：输出字段值视图。
- 返回：找到返回 true。
#### `HttpHeaderKernels::CountHeaderLines`（方法）

```cpp
static SizeType CountHeaderLines(StringView headers) noexcept
```

统计头文本中包含冒号的行数。

- 参数 `headers`：头文本。
- 返回：头字段行数。
## ASL/Net/HttpHeaderScan.h

#### `HttpHeaderView`（类型）

```cpp
struct HttpHeaderView {
```

一个头部字段的只读视图。

#### `HttpHeaderView::Name`（字段）

```cpp
StringView Name
```

字段名（去首尾 OWS，指向输入文本）。

#### `HttpHeaderView::Value`（字段）

```cpp
StringView Value
```

字段值（去首尾 OWS，指向输入文本）。

#### `HttpHeaderScan`（类型）

```cpp
class HttpHeaderScan final {
```

HTTP 头部零拷贝扫描器。

#### `HttpHeaderScan::HttpHeaderScan`（方法）

```cpp
HttpHeaderScan()
```

静态类，禁止实例化。

#### `HttpHeaderScan::FindHeaderEnd`（方法）

```cpp
static SizeType FindHeaderEnd(StringView head)
```

查找头部结束位置（含空行）。

- 参数 `head`：从第一行开始的头部文本。
- 返回：消息体起点；未找到返回 InvalidIndex。
#### `HttpHeaderScan::TryReadHeaderLine`（方法）

```cpp
static bool TryReadHeaderLine(StringView text, SizeType& position, HttpHeaderView& header)
```

读取一行头部。

- 参数 `text`：头部文本。
- 参数 `position`：游标：成功时推进到下一行。
- 参数 `header`：输出字段视图。
- 返回：读到有效字段返回 true；遇到空行/结尾/非法行返回 false。
#### `HttpHeaderScan::TryGetHeader`（方法）

```cpp
static bool TryGetHeader(StringView head, StringView name, StringView& value)
```

取指定字段的值（名字大小写不敏感，返回第一个匹配）。

- 参数 `head`：头部文本。
- 参数 `name`：字段名。
- 参数 `value`：输出值视图。
- 返回：找到返回 true。
#### `HttpHeaderScan::TryParseContentLength`（方法）

```cpp
static bool TryParseContentLength(StringView head, SizeType& length)
```

解析 Content-Length。

- 参数 `head`：头部文本。
- 参数 `length`：输出长度。
- 返回：存在且为合法无符号十进制数返回 true。
#### `HttpHeaderScan::CountHeaders`（方法）

```cpp
static SizeType CountHeaders(StringView head)
```

统计头部字段个数（不含空行）。

- 参数 `head`：头部文本。
- 返回：字段个数。
#### `HttpHeaderScan::ContainsToken`（方法）

```cpp
static bool ContainsToken(StringView value, StringView token)
```

逗号分隔列表中是否包含指定 token（大小写不敏感）。

- 参数 `value`：列表文本，如 "gzip, deflate"。
- 参数 `token`：目标 token。
- 返回：包含返回 true。
#### `HttpHeaderScan::AsciiCaseEqual`（方法）

```cpp
static bool AsciiCaseEqual(StringView left, StringView right) noexcept
```

ASCII 大小写不敏感比较。

- 参数 `left`：左值。
- 参数 `right`：右值。
- 返回：相等返回 true。
## ASL/Net/HttpLanguage.h

#### `HttpLanguage`（类型）

```cpp
class HttpLanguage final {
```

Accept-Language 语言标签协商工具。

#### `HttpLanguage::HttpLanguage`（方法）

```cpp
HttpLanguage()
```

静态类，禁止实例化。

#### `HttpLanguage::Best`（方法）

```cpp
static bool Best(StringView acceptLanguage, const StringView* supported, SizeType supportedCount, String& matched)
```

从 Accept-Language 中选出最匹配的支持语言。

- 参数 `acceptLanguage`：Accept-Language 头文本。
- 参数 `supported`：支持的语言标签数组。
- 参数 `supportedCount`：支持语言数量。
- 参数 `matched`：输出命中的支持语言标签。
- 返回：找到 q>0 的匹配返回 true。
## ASL/Net/HttpMediaTypeParse.h

#### `HttpMediaTypeParse`（类型）

```cpp
class HttpMediaTypeParse final {
```

Content-Type 媒体类型与参数解析工具。

#### `HttpMediaTypeParse::HttpMediaTypeParse`（方法）

```cpp
HttpMediaTypeParse()
```

静态工具类，禁止实例化。

#### `HttpMediaTypeParse::Split`（方法）

```cpp
static bool Split(StringView header, String& type, String& subtype) noexcept
```

拆分媒体类型主类型与子类型（忽略参数）。

- 参数 `header`：Content-Type 头值。
- 参数 `type`：输出主类型。
- 参数 `subtype`：输出子类型。
- 返回：解析成功返回 true。
#### `HttpMediaTypeParse::Parameter`（方法）

```cpp
static StringView Parameter(StringView header, StringView key) noexcept
```

提取媒体类型参数值（大小写不敏感）。

- 参数 `header`：Content-Type 头值。
- 参数 `key`：参数名，如 charset。
- 返回：参数值；未找到返回空视图。
#### `HttpMediaTypeParse::Charset`（方法）

```cpp
static StringView Charset(StringView header) noexcept
```

提取 Content-Type 的 charset 参数。

- 参数 `header`：Content-Type 头值。
- 返回：字符集名；未指定返回空视图。
#### `HttpMediaTypeParse::IsJson`（方法）

```cpp
static bool IsJson(StringView header) noexcept
```

判断是否为 application/json 类型（含 +json 后缀）。

- 参数 `header`：Content-Type 头值。
- 返回：JSON 类型返回 true。
#### `HttpMediaTypeParse::StripParameters`（方法）

```cpp
static String StripParameters(StringView header) noexcept
```

返回不含分号参数的纯媒体类型。

- 参数 `header`：Content-Type 头值。
- 返回：纯媒体类型文本。
## ASL/Net/HttpMethodClassify.h

#### `HttpMethodClassify`（类型）

```cpp
class HttpMethodClassify final {
```

HTTP 方法的静态属性分类。

- 说明：方法名长度分布在 3-7 之间，按"长度 + 首字节"分派后逐字符比较， 比查表字符串映射少了哈希与内存访问。
#### `HttpMethodClassify::Method`（类型）

```cpp
enum class Method {
```

标准方法标识。

#### `HttpMethodClassify::Unknown`（枚举值）

```cpp
Unknown = 0
```

未知方法。

#### `HttpMethodClassify::Get`（枚举值）

```cpp
Get
```

GET。

#### `HttpMethodClassify::Head`（枚举值）

```cpp
Head
```

HEAD。

#### `HttpMethodClassify::Post`（枚举值）

```cpp
Post
```

POST。

#### `HttpMethodClassify::Put`（枚举值）

```cpp
Put
```

PUT。

#### `HttpMethodClassify::Delete`（枚举值）

```cpp
Delete
```

DELETE。

#### `HttpMethodClassify::Options`（枚举值）

```cpp
Options
```

OPTIONS。

#### `HttpMethodClassify::Patch`（枚举值）

```cpp
Patch
```

PATCH。

#### `HttpMethodClassify::Connect`（枚举值）

```cpp
Connect
```

CONNECT。

#### `HttpMethodClassify::Trace`（枚举值）

```cpp
Trace
```

TRACE。

#### `HttpMethodClassify::HttpMethodClassify`（方法）

```cpp
HttpMethodClassify()
```

静态类，禁止实例化。

#### `HttpMethodClassify::Identify`（方法）

```cpp
static Method Identify(const char* name, SizeType length) noexcept
```

识别方法名（大小写敏感，按 RFC 7231 规定区分）。

- 参数 `name`：方法名。
- 参数 `length`：长度。
- 返回：方法标识。
#### `HttpMethodClassify::IsSafe`（方法）

```cpp
static bool IsSafe(Method method) noexcept
```

是否安全方法（只读，不改变服务器状态）。

- 参数 `method`：方法标识。
- 返回：安全返回 true。
#### `HttpMethodClassify::IsIdempotent`（方法）

```cpp
static bool IsIdempotent(Method method) noexcept
```

是否幂等方法。

- 参数 `method`：方法标识。
- 返回：幂等返回 true。
#### `HttpMethodClassify::HasRequestBody`（方法）

```cpp
static bool HasRequestBody(Method method) noexcept
```

是否通常带请求体。

- 参数 `method`：方法标识。
- 返回：带体返回 true。
#### `HttpMethodClassify::IsCacheable`（方法）

```cpp
static bool IsCacheable(Method method) noexcept
```

是否可缓存响应（默认语义）。

- 参数 `method`：方法标识。
- 返回：可缓存返回 true。
## ASL/Net/HttpMethodTable.h

#### `HttpMethodTable`（类型）

```cpp
class HttpMethodTable final {
```

HTTP 标准方法属性查询。

#### `HttpMethodTable::HttpMethodTable`（方法）

```cpp
HttpMethodTable()
```

静态类，禁止实例化。

#### `HttpMethodTable::Canonical`（方法）

```cpp
static bool Canonical(StringView method, String& canonical)
```

大小写不敏感归一为标准大写方法名。

- 参数 `method`：输入方法名。
- 参数 `canonical`：输出标准方法名。
- 返回：属于已知标准方法返回 true。
#### `HttpMethodTable::IsSafe`（方法）

```cpp
static bool IsSafe(StringView method) noexcept
```

判断是否为安全方法。

- 参数 `method`：方法名。
- 返回：GET/HEAD/OPTIONS/TRACE 返回 true。
#### `HttpMethodTable::IsIdempotent`（方法）

```cpp
static bool IsIdempotent(StringView method) noexcept
```

判断是否为幂等方法。

- 参数 `method`：方法名。
- 返回：安全方法或 PUT/DELETE 返回 true。
#### `HttpMethodTable::IsKnown`（方法）

```cpp
static bool IsKnown(StringView method) noexcept
```

判断是否属于标准方法表。

- 参数 `method`：方法名。
- 返回：已知标准方法返回 true。
## ASL/Net/HttpMiddleware.h

#### `HttpHeaderPair`（类型）

```cpp
struct HttpHeaderPair {
```

一个请求头（名字 + 值）。

#### `HttpHeaderPair::Name`（字段）

```cpp
String Name
```

头名。

#### `HttpHeaderPair::Value`（字段）

```cpp
String Value
```

头值。

#### `HttpPipelineRequest`（类型）

```cpp
struct HttpPipelineRequest {
```

管道请求。

#### `HttpPipelineRequest::Method`（字段）

```cpp
String Method
```

方法（大写）。

#### `HttpPipelineRequest::Path`（字段）

```cpp
String Path
```

路径。

#### `HttpPipelineRequest::Body`（字段）

```cpp
String Body
```

请求体。

#### `HttpPipelineRequest::Headers`（字段）

```cpp
Collections::List<HttpHeaderPair> Headers
```

请求头。

#### `HttpPipelineRequest::Header`（方法）

```cpp
String Header(StringView name) const
```

取请求头（名字大小写不敏感，返回最后一个匹配项）。

- 参数 `name`：头名。
- 返回：头值；不存在返回空串。
#### `HttpPipelineRequest::SetHeader`（方法）

```cpp
void SetHeader(const String& name, const String& value)
```

设置请求头（同名覆盖）。

- 参数 `name`：头名。
- 参数 `value`：头值。
#### `HttpPipelineResponse`（类型）

```cpp
struct HttpPipelineResponse {
```

管道响应。

#### `HttpPipelineResponse::StatusCode`（字段）

```cpp
Int32 StatusCode = 200
```

状态码。

#### `HttpPipelineResponse::ContentType`（字段）

```cpp
String ContentType
```

内容类型。

#### `HttpPipelineResponse::Body`（字段）

```cpp
String Body
```

响应体。

#### `HttpPipelineResponse::Headers`（字段）

```cpp
Collections::List<HttpHeaderPair> Headers
```

响应头。

#### `HttpPipelineResponse::Written`（字段）

```cpp
bool Written = false
```

是否已被某个中间件写过（用于终点判断）。

#### `HttpPipelineResponse::Header`（方法）

```cpp
String Header(StringView name) const
```

取响应头（名字大小写不敏感）。

- 参数 `name`：头名。
- 返回：头值；不存在返回空串。
#### `HttpPipelineResponse::SetHeader`（方法）

```cpp
void SetHeader(const String& name, const String& value)
```

设置响应头（同名覆盖）。

- 参数 `name`：头名。
- 参数 `value`：头值。
#### `HttpTerminalHandler`（别名）

```cpp
using HttpTerminalHandler = std::function<void(HttpPipelineRequest&, HttpPipelineResponse&)>
```

终点处理函数。

#### `HttpMiddleware`（别名）

```cpp
using HttpMiddleware = std::function<void(HttpPipelineRequest&, HttpPipelineResponse&, const std::function<void()>&)>
```

中间件函数（第三个参数是"继续"）。

#### `HttpMiddlewarePipeline`（类型）

```cpp
class HttpMiddlewarePipeline final {
```

同步 HTTP 中间件管道。

#### `HttpMiddlewarePipeline::Use`（方法）

```cpp
HttpMiddlewarePipeline& Use(HttpMiddleware middleware)
```

注册一个中间件（按注册顺序执行）。

- 参数 `middleware`：中间件。
- 返回：自身引用，便于链式注册。
#### `HttpMiddlewarePipeline::SetHandler`（方法）

```cpp
HttpMiddlewarePipeline& SetHandler(HttpTerminalHandler handler)
```

设置终点处理函数。

- 参数 `handler`：处理函数。
- 返回：自身引用。
#### `HttpMiddlewarePipeline::Count`（方法）

```cpp
SizeType Count() const noexcept
```

已注册中间件数量。

- 返回：数量。
#### `HttpMiddlewarePipeline::Clear`（方法）

```cpp
void Clear() noexcept
```

清空中间件与终点处理函数。

#### `HttpMiddlewarePipeline::Run`（方法）

```cpp
void Run(HttpPipelineRequest& request, HttpPipelineResponse& response) const
```

执行管道。

- 参数 `request`：请求。
- 参数 `response`：响应（调用前应处于初始状态）。
#### `HttpMiddlewarePipeline::MakePathPrefix`（方法）

```cpp
static HttpMiddleware MakePathPrefix(const String& prefix)
```

构造一个"仅在路径前缀匹配时继续"的中间件。

- 参数 `prefix`：路径前缀（如 /api）。
- 返回：中间件。
#### `HttpMiddlewarePipeline::MakeResponseHeader`（方法）

```cpp
static HttpMiddleware MakeResponseHeader(const String& name, const String& value)
```

构造一个"在链条返回后追加响应头"的中间件。

- 参数 `name`：头名。
- 参数 `value`：头值。
- 返回：中间件。
#### `HttpMiddlewarePipeline::MakeRequireHeader`（方法）

```cpp
static HttpMiddleware MakeRequireHeader(const String& headerName)
```

构造一个"要求请求头存在"的中间件（缺失则 401）。

- 参数 `headerName`：请求头名。
- 返回：中间件。
## ASL/Net/HttpMultipartBuild.h

#### `HttpMultipartBuild`（类型）

```cpp
class HttpMultipartBuild final {
```

multipart/form-data 报文构建工具。

#### `HttpMultipartBuild::HttpMultipartBuild`（方法）

```cpp
HttpMultipartBuild()
```

静态工具类，禁止实例化。

#### `HttpMultipartBuild::Boundary`（方法）

```cpp
static String Boundary(UInt32 seed) noexcept
```

由种子生成确定性 multipart 边界字符串。

- 参数 `seed`：种子值。
- 返回：边界文本（不含前导双横线）。
#### `HttpMultipartBuild::Part`（方法）

```cpp
static String Part(StringView name, StringView body, StringView boundary) noexcept
```

构造单个 multipart 文本部件。

- 参数 `name`：表单字段名。
- 参数 `body`：部件内容。
- 参数 `boundary`：边界文本。
- 返回：部件文本（含首尾 CRLF）。
#### `HttpMultipartBuild::FilePart`（方法）

```cpp
static String FilePart(StringView name, StringView filename, StringView contentType, StringView body, StringView boundary) noexcept
```

构造带文件名与内容类型的 multipart 文件部件。

- 参数 `name`：字段名。
- 参数 `filename`：文件名。
- 参数 `contentType`：MIME 类型。
- 参数 `body`：文件内容。
- 参数 `boundary`：边界文本。
- 返回：文件部件文本。
#### `HttpMultipartBuild::Close`（方法）

```cpp
static String Close(StringView boundary) noexcept
```

构造 multipart 结束边界行。

- 参数 `boundary`：边界文本。
- 返回：结束行文本。
#### `HttpMultipartBuild::ContentType`（方法）

```cpp
static String ContentType(StringView boundary) noexcept
```

构造 multipart/form-data 的 Content-Type 头值。

- 参数 `boundary`：边界文本。
- 返回：Content-Type 头值。
## ASL/Net/HttpQueryScan.h

#### `HttpQueryParam`（类型）

```cpp
struct HttpQueryParam {
```

一个查询参数（指向原查询串的视图）。

#### `HttpQueryParam::Name`（字段）

```cpp
StringView Name
```

参数名（未解码）。

#### `HttpQueryParam::Value`（字段）

```cpp
StringView Value
```

参数值（未解码；无等号时为空视图）。

#### `HttpQueryScan`（类型）

```cpp
class HttpQueryScan final {
```

查询串解析与组件编解码。

#### `HttpQueryScan::HttpQueryScan`（方法）

```cpp
HttpQueryScan()
```

静态类，禁止实例化。

#### `HttpQueryScan::Split`（方法）

```cpp
static void Split(StringView query, Collections::List<HttpQueryParam>& parameters, SizeType limit = InvalidIndex)
```

切分查询串。

- 参数 `query`：查询串（可带前导 '?'）。
- 参数 `parameters`：输出列表（会先清空）。
- 参数 `limit`：最多输出个数；InvalidIndex 表示不限。
#### `HttpQueryScan::TryGet`（方法）

```cpp
static bool TryGet(StringView query, StringView name, StringView& value)
```

取指定参数的值（名字区分大小写，返回第一次出现）。

- 参数 `query`：查询串。
- 参数 `name`：参数名（未解码）。
- 参数 `value`：输出值视图。
- 返回：找到返回 true。
#### `HttpQueryScan::Count`（方法）

```cpp
static SizeType Count(StringView query)
```

统计参数个数（空段不计）。

- 参数 `query`：查询串。
- 返回：参数个数。
#### `HttpQueryScan::EncodeComponent`（方法）

```cpp
static String EncodeComponent(StringView text)
```

编码一个查询组件（空格 → '+'）。

- 参数 `text`：原文。
- 返回：编码结果。
#### `HttpQueryScan::DecodeComponent`（方法）

```cpp
static String DecodeComponent(StringView text)
```

解码一个查询组件（'+' → 空格，非法 % 原样保留）。

- 参数 `text`：编码文本。
- 返回：解码结果。
#### `HttpQueryScan::HexValue`（方法）

```cpp
static int HexValue(char c) noexcept
```

十六进制字符转数值。

- 参数 `c`：字符。
- 返回：0–15；非法返回 -1。
## ASL/Net/HttpRangeHeader.h

#### `HttpRangeHeader`（类型）

```cpp
class HttpRangeHeader final {
```

HTTP Range 请求头解析工具。

#### `HttpRangeHeader::HttpRangeHeader`（方法）

```cpp
HttpRangeHeader()
```

静态类，禁止实例化。

#### `HttpRangeHeader::Range`（类型）

```cpp
struct Range {
```

Range 范围信息。

#### `HttpRangeHeader::Range::Start`（字段）

```cpp
UInt64 Start
```

起始字节。

#### `HttpRangeHeader::Range::End`（字段）

```cpp
UInt64 End
```

结束字节或后缀长度。

#### `HttpRangeHeader::Range::HasStart`（字段）

```cpp
bool HasStart = false
```

是否给出起点。

#### `HttpRangeHeader::Range::HasEnd`（字段）

```cpp
bool HasEnd = false
```

是否给出终点。

#### `HttpRangeHeader::Range::Suffix`（字段）

```cpp
bool Suffix = false
```

是否为后缀范围。

#### `HttpRangeHeader::Range::Valid`（字段）

```cpp
bool Valid = false
```

解析是否成功。

#### `HttpRangeHeader::Parse`（方法）

```cpp
static bool Parse(StringView header, Range& range) noexcept
```

解析单段 Range 头。

- 参数 `header`：Range 头值。
- 参数 `range`：输出范围。
- 返回：合法返回 true。
#### `HttpRangeHeader::IsSatisfiable`（方法）

```cpp
static bool IsSatisfiable(const Range& range, UInt64 size) noexcept
```

判断范围对给定长度是否可满足。

- 参数 `range`：已解析范围。
- 参数 `size`：资源总字节数。
- 返回：可满足返回 true。
#### `HttpRangeHeader::Resolve`（方法）

```cpp
static bool Resolve(const Range& range, UInt64 size, UInt64& first, UInt64& last) noexcept
```

把范围解析为闭区间起止字节。

- 参数 `range`：已解析范围。
- 参数 `size`：资源总字节数。
- 参数 `first`：输出起始字节。
- 参数 `last`：输出结束字节（含）。
- 返回：可满足返回 true。
#### `HttpRangeHeader::Format`（方法）

```cpp
static SizeType Format(const Range& range, String& output)
```

格式化范围为 Range 头文本。

- 参数 `range`：范围信息。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Net/HttpRangeMerge.h

#### `HttpRangeMerge`（类型）

```cpp
class HttpRangeMerge final {
```

HTTP Range 区间合并与校验工具。

#### `HttpRangeMerge::HttpRangeMerge`（方法）

```cpp
HttpRangeMerge()
```

静态工具类，禁止实例化。

#### `HttpRangeMerge::ParseRange`（方法）

```cpp
static bool ParseRange(StringView text, UInt64& start, UInt64& end) noexcept
```

解析 bytes=start-end 形式单区间。

- 参数 `text`：Range 头值。
- 参数 `start`：输出起始偏移。
- 参数 `end`：输出闭区间结束偏移。
- 返回：解析成功返回 true。
#### `HttpRangeMerge::ClampEnd`（方法）

```cpp
static UInt64 ClampEnd(UInt64 start, UInt64 end, UInt64 totalLength) noexcept
```

把范围结束偏移钳制到资源长度内。

- 参数 `start`：起始偏移。
- 参数 `end`：请求的结束偏移。
- 参数 `totalLength`：资源总长度。
- 返回：钳制后的闭区间结束偏移；起点越界返回 start-1。
#### `HttpRangeMerge::Merge`（方法）

```cpp
static bool Merge(Collections::List<std::pair<UInt64, UInt64>>& ranges) noexcept
```

就地合并重叠或相邻的闭区间并按起点排序。

- 参数 `ranges`：待合并区间列表。
- 返回：发生合并返回 true。
#### `HttpRangeMerge::TotalBytes`（方法）

```cpp
static UInt64 TotalBytes(const Collections::List<std::pair<UInt64, UInt64>>& ranges) noexcept
```

计算非重叠闭区间列表覆盖的总字节数。

- 参数 `ranges`：区间列表。
- 返回：字节总数。
#### `HttpRangeMerge::IsSatisfiable`（方法）

```cpp
static bool IsSatisfiable(UInt64 start, UInt64 end, UInt64 totalLength) noexcept
```

判断请求范围对给定资源长度是否可满足。

- 参数 `start`：起始偏移。
- 参数 `end`：请求的结束偏移。
- 参数 `totalLength`：资源总长度。
- 返回：首字节落在资源内返回 true。
## ASL/Net/HttpRequestLine.h

#### `HttpRequestLine`（类型）

```cpp
class HttpRequestLine final {
```

HTTP 请求行解析工具。

#### `HttpRequestLine::HttpRequestLine`（方法）

```cpp
HttpRequestLine()
```

静态类，禁止实例化。

#### `HttpRequestLine::Parse`（方法）

```cpp
static bool Parse(StringView line, String& method, String& target, String& version)
```

按空格拆分 HTTP 请求行为方法、目标与版本三段。

- 参数 `line`：请求行文本。
- 参数 `method`：输出请求方法。
- 参数 `target`：输出请求目标。
- 参数 `version`：输出协议版本。
- 返回：恰好三段且均非空返回 true。
## ASL/Net/HttpRetryPolicy.h

#### `HttpRetryPolicy`（类型）

```cpp
class HttpRetryPolicy final {
```

HTTP 指数退避与重试策略工具。

#### `HttpRetryPolicy::HttpRetryPolicy`（方法）

```cpp
HttpRetryPolicy()
```

静态工具类，禁止实例化。

#### `HttpRetryPolicy::BackoffMs`（方法）

```cpp
static Int64 BackoffMs(Int32 attempt, Int64 baseMs, Int64 maxMs) noexcept
```

计算指数退避毫秒数（含饱和上限）。

- 参数 `attempt`：零基重试序号。
- 参数 `baseMs`：基础等待毫秒。
- 参数 `maxMs`：最大等待毫秒。
- 返回：等待毫秒数。
#### `HttpRetryPolicy::BackoffWithJitterMs`（方法）

```cpp
static Int64 BackoffWithJitterMs(Int32 attempt, Int64 baseMs, Int64 maxMs, UInt32 token) noexcept
```

计算带确定性抖动的退避毫秒数（半开区间减小重试同步）。

- 参数 `attempt`：零基重试序号。
- 参数 `baseMs`：基础等待毫秒。
- 参数 `maxMs`：最大等待毫秒。
- 参数 `token`：抖动种子。
- 返回：等待毫秒数。
#### `HttpRetryPolicy::ShouldRetry`（方法）

```cpp
static bool ShouldRetry(Int32 statusCode, Int32 attempt, Int32 maxAttempts) noexcept
```

按状态码与剩余次数判断是否重试。

- 参数 `statusCode`：响应状态码。
- 参数 `attempt`：已尝试次数。
- 参数 `maxAttempts`：最大尝试总数。
- 返回：应重试返回 true。
#### `HttpRetryPolicy::ParseRetryAfterSeconds`（方法）

```cpp
static Int64 ParseRetryAfterSeconds(StringView text) noexcept
```

解析 Retry-After 头中的整数秒数。

- 参数 `text`：Retry-After 头值。
- 返回：秒数；非整数或非法返回 -1。
#### `HttpRetryPolicy::IsIdempotentMethod`（方法）

```cpp
static bool IsIdempotentMethod(StringView method) noexcept
```

判断请求方法是否可安全重试。

- 参数 `method`：请求方法。
- 返回：幂等方法返回 true。
## ASL/Net/HttpRouter.h

#### `HttpRouteParameter`（类型）

```cpp
struct HttpRouteParameter {
```

一个路径参数。

#### `HttpRouteParameter::Name`（字段）

```cpp
String Name
```

参数名（模式里 ':' 或 '*' 之后的部分）。

#### `HttpRouteParameter::Value`（字段）

```cpp
String Value
```

参数值。

#### `HttpRouteMatchResult`（类型）

```cpp
struct HttpRouteMatchResult {
```

路由匹配结果。

#### `HttpRouteMatchResult::Matched`（字段）

```cpp
bool Matched = false
```

是否命中。

#### `HttpRouteMatchResult::RouteIndex`（字段）

```cpp
Int32 RouteIndex = -1
```

命中的路由下标；未命中为 -1。

#### `HttpRouteMatchResult::Tag`（字段）

```cpp
Int32 Tag
```

注册时附带的标签（通常用作处理函数编号）。

#### `HttpRouteMatchResult::Parameters`（字段）

```cpp
Collections::List<HttpRouteParameter> Parameters
```

提取到的路径参数（按模式中出现顺序）。

#### `HttpRouter`（类型）

```cpp
class HttpRouter final {
```

HTTP 路由表。

#### `HttpRouter::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有路由。

#### `HttpRouter::Count`（方法）

```cpp
SizeType Count() const noexcept
```

已注册路由数。

- 返回：路由数量。
#### `HttpRouter::Add`（方法）

```cpp
bool Add(StringView method, StringView pattern, Int32 tag = 0, String* error = nullptr)
```

注册一条路由。

- 参数 `method`：方法（大写；'*' 表示任意）。
- 参数 `pattern`：路径模式。
- 参数 `tag`：调用方标签。
- 参数 `error`：可选错误说明。
- 返回：成功返回 true。
#### `HttpRouter::Match`（方法）

```cpp
bool Match(StringView method, StringView path, HttpRouteMatchResult& result) const
```

匹配一个请求。

- 参数 `method`：请求方法（大小写不敏感）。
- 参数 `path`：请求路径（可带查询串）。
- 参数 `result`：输出匹配结果。
- 返回：命中返回 true。
#### `HttpRouter::Match`（方法）

```cpp
bool Match(StringView method, StringView path, Int32& tag) const
```

只关心标签时的简化匹配。

- 参数 `method`：请求方法。
- 参数 `path`：请求路径。
- 参数 `tag`：输出标签。
- 返回：命中返回 true。
#### `HttpRouter::ToText`（方法）

```cpp
String ToText() const
```

把路由表打印成文本（每行一条，便于日志排查）。

- 返回：路由表文本。
## ASL/Net/HttpStatusClass.h

#### `HttpStatusClass`（类型）

```cpp
class HttpStatusClass final {
```

HTTP 状态码类别工具。

#### `HttpStatusClass::HttpStatusClass`（方法）

```cpp
HttpStatusClass()
```

静态类，禁止实例化。

#### `HttpStatusClass::ClassOf`（方法）

```cpp
static UInt8 ClassOf(UInt16 status)
```

返回 HTTP 状态码所属的 1xx-5xx 类别号。

- 参数 `status`：三位状态码。
- 返回：1 到 5 表示有效类别，其余返回 0。
#### `HttpStatusClass::IsSuccess`（方法）

```cpp
static bool IsSuccess(UInt16 status)
```

判断状态码是否属于 2xx 成功类别。

- 参数 `status`：三位状态码。
- 返回：2xx 返回 true。
## ASL/Net/HttpStatusReason.h

#### `HttpStatusReason`（类型）

```cpp
class HttpStatusReason final {
```

HTTP 状态码分类与原因短语工具。

#### `HttpStatusReason::HttpStatusReason`（方法）

```cpp
HttpStatusReason()
```

静态工具类，禁止实例化。

#### `HttpStatusReason::Reason`（方法）

```cpp
static StringView Reason(Int32 code) noexcept
```

返回常见状态码的标准原因短语。

- 参数 `code`：三位状态码。
- 返回：原因短语；未知返回空视图。
#### `HttpStatusReason::ClassOf`（方法）

```cpp
static Int32 ClassOf(Int32 code) noexcept
```

返回状态码所属类别（1-5）。

- 参数 `code`：状态码。
- 返回：类别编号；非法返回 0。
#### `HttpStatusReason::IsCacheable`（方法）

```cpp
static bool IsCacheable(Int32 code) noexcept
```

判断响应状态码是否默认可缓存。

- 参数 `code`：状态码。
- 返回：可缓存返回 true。
#### `HttpStatusReason::IsRetryable`（方法）

```cpp
static bool IsRetryable(Int32 code) noexcept
```

判断状态码是否适合客户端重试。

- 参数 `code`：状态码。
- 返回：可重试返回 true。
#### `HttpStatusReason::IsRedirect`（方法）

```cpp
static bool IsRedirect(Int32 code) noexcept
```

判断是否为 3xx 重定向状态码。

- 参数 `code`：状态码。
- 返回：3xx 返回 true。
## ASL/Net/HttpStatusText.h

#### `HttpStatusText`（类型）

```cpp
class HttpStatusText final {
```

HTTP 状态码分类与原因短语工具。

#### `HttpStatusText::HttpStatusText`（方法）

```cpp
HttpStatusText()
```

静态类，禁止实例化。

#### `HttpStatusText::IsSuccess`（方法）

```cpp
static bool IsSuccess(int status) noexcept
```

是否 2xx。

- 参数 `status`：状态码。
- 返回：2xx 返回 true。
#### `HttpStatusText::IsRedirect`（方法）

```cpp
static bool IsRedirect(int status) noexcept
```

是否 3xx。

- 参数 `status`：状态码。
- 返回：3xx 返回 true。
#### `HttpStatusText::IsError`（方法）

```cpp
static bool IsError(int status) noexcept
```

是否 4xx/5xx。

- 参数 `status`：状态码。
- 返回：错误返回 true。
#### `HttpStatusText::Reason`（方法）

```cpp
static StringView Reason(int status) noexcept
```

取原因短语视图。

- 参数 `status`：状态码。
- 返回：短语视图，未知返回 "Unknown"。
## ASL/Net/HttpTrailerParse.h

#### `HttpTrailerParse`（类型）

```cpp
class HttpTrailerParse final {
```

HTTP chunked 尾块与 Trailer 解析工具。

#### `HttpTrailerParse::HttpTrailerParse`（方法）

```cpp
HttpTrailerParse()
```

静态工具类，禁止实例化。

#### `HttpTrailerParse::ParseLine`（方法）

```cpp
static bool ParseLine(StringView line, String& name, String& value) noexcept
```

解析单条 Trailer 头行。

- 参数 `line`：头行文本（不含 CRLF）。
- 参数 `name`：输出字段名。
- 参数 `value`：输出字段值。
- 返回：解析成功返回 true。
#### `HttpTrailerParse::CountTrailers`（方法）

```cpp
static SizeType CountTrailers(StringView block) noexcept
```

统计尾块中的头字段数量。

- 参数 `block`：尾块文本（以空行结束）。
- 返回：字段数量。
#### `HttpTrailerParse::IsForbidden`（方法）

```cpp
static bool IsForbidden(StringView name) noexcept
```

判断字段是否禁止出现在 Trailer 中。

- 参数 `name`：头字段名。
- 返回：禁止字段返回 true。
#### `HttpTrailerParse::Find`（方法）

```cpp
static StringView Find(StringView block, StringView name) noexcept
```

在尾块中按字段名查找字段值。

- 参数 `block`：尾块文本。
- 参数 `name`：字段名。
- 返回：首个匹配值；未找到返回空视图。
#### `HttpTrailerParse::EndsWithEmptyLine`（方法）

```cpp
static bool EndsWithEmptyLine(StringView block) noexcept
```

判断尾块是否以空行（CRLFCRLF 或 CRLF）正确终止。

- 参数 `block`：尾块文本。
- 返回：以空行终止返回 true。
## ASL/Net/HttpVersionParse.h

#### `HttpVersionParse`（类型）

```cpp
class HttpVersionParse final {
```

HTTP 版本解析工具。

#### `HttpVersionParse::HttpVersionParse`（方法）

```cpp
HttpVersionParse()
```

静态类，禁止实例化。

#### `HttpVersionParse::Parse`（方法）

```cpp
static bool Parse(StringView version, UInt8& major, UInt8& minor)
```

解析形如 HTTP/1.1 的协议版本串。

- 参数 `version`：版本文本。
- 参数 `major`：输出主版本号。
- 参数 `minor`：输出次版本号。
- 返回：格式合法返回 true。
## ASL/Net/HttpViaParse.h

#### `HttpViaParse`（类型）

```cpp
class HttpViaParse final {
```

HTTP Via 代理链解析工具内核。

#### `HttpViaParse::HttpViaParse`（方法）

```cpp
HttpViaParse()
```

静态类，禁止实例化。

#### `HttpViaParse::SplitHop`（方法）

```cpp
static bool SplitHop(StringView hop, StringView& protocol, StringView& host, StringView& comment)
```

拆分单个 Via 跳字段。

- 参数 `hop`：单个 hop 文本。
- 参数 `protocol`：输出协议。
- 参数 `host`：输出主机标识。
- 参数 `comment`：输出括号注释。
- 返回：格式合法返回 true。
#### `HttpViaParse::CountHops`（方法）

```cpp
static SizeType CountHops(StringView headerValue)
```

统计逗号分隔的代理跳数。

- 参数 `headerValue`：Via 头值。
- 返回：跳数，格式非法返回 0。
## ASL/Net/Icmpv6Packet.h

#### `Icmpv6Echo`（类型）

```cpp
struct Icmpv6Echo final {
```

解析后的 ICMPv6 回显报文。

#### `Icmpv6Echo::Type`（字段）

```cpp
UInt8 Type = 128
```

128 为请求，129 为应答。

#### `Icmpv6Echo::Code`（字段）

```cpp
UInt8 Code
```

代码（必须为 0）。

#### `Icmpv6Echo::ChecksumValid`（字段）

```cpp
bool ChecksumValid = false
```

校验和是否验证通过。

#### `Icmpv6Echo::Identifier`（字段）

```cpp
UInt16 Identifier
```

标识。

#### `Icmpv6Echo::Sequence`（字段）

```cpp
UInt16 Sequence
```

序号。

#### `Icmpv6Echo::Data`（字段）

```cpp
std::vector<UInt8> Data
```

回显数据。

#### `Icmpv6Codec`（类型）

```cpp
class Icmpv6Codec final {
```

ICMPv6 回显编解码。

#### `Icmpv6Codec::HeaderSize`（字段）

```cpp
static constexpr SizeType HeaderSize = 8
```

回显固定头长度。

#### `Icmpv6Codec::MaximumSize`（字段）

```cpp
static constexpr SizeType MaximumSize = 65535
```

报文最大长度。

#### `Icmpv6Codec::Icmpv6Codec`（方法）

```cpp
Icmpv6Codec()
```

构造 `Icmpv6Codec`：按参数初始化实例。

#### `Icmpv6Codec::ComputeChecksum`（方法）

```cpp
static UInt16 ComputeChecksum(const UInt8* source, const UInt8* destination, const UInt8* packet, SizeType size) noexcept
```

计算含伪首部的 ICMPv6 校验和。

- 参数 `source`：16 字节源地址。
- 参数 `destination`：16 字节目的地址。
- 参数 `packet`：ICMPv6 报文起始地址。
- 参数 `size`：报文字节数。
- 返回：应写入校验和字段的值。
#### `Icmpv6Codec::BuildEcho`（方法）

```cpp
static bool BuildEcho( bool reply, UInt16 identifier, UInt16 sequence, const UInt8* data, SizeType dataSize, const UInt8* source, const UInt8* destination, std::vector<UInt8>& output)
```

构造一个 ICMPv6 回显报文。

- 参数 `reply`：false 为请求，true 为应答。
- 参数 `identifier`：标识。
- 参数 `sequence`：序号。
- 参数 `data`：数据起始地址（可为空，当长度为 0）。
- 参数 `dataSize`：数据字节数。
- 参数 `source`：16 字节源地址。
- 参数 `destination`：16 字节目的地址。
- 参数 `output`：输出字节（覆盖旧内容）。
- 返回：长度与地址合法时返回 true。
#### `Icmpv6Codec::ParseEcho`（方法）

```cpp
static bool ParseEcho(const UInt8* packet, SizeType size, const UInt8* source, const UInt8* destination, Icmpv6Echo& echo)
```

解析并校验一个 ICMPv6 回显报文。

- 参数 `packet`：报文起始地址。
- 参数 `size`：字节数。
- 参数 `source`：16 字节源地址。
- 参数 `destination`：16 字节目的地址。
- 参数 `echo`：输出；失败时保持原值。
- 返回：类型/代码/长度/校验和都合法时返回 true。
## ASL/Net/ImapParser.h

#### `ImapTokenType`（类型）

```cpp
enum class ImapTokenType : UInt8 {
```

IMAP token 类型。

#### `Atom`（枚举值）

```cpp
Atom = 0
```

枚举值 `Atom`。

#### `Number`（枚举值）

```cpp
Number = 1
```

枚举值 `Number`。

#### `QuotedString`（枚举值）

```cpp
QuotedString = 2
```

枚举值 `QuotedString`。

#### `LiteralString`（枚举值）

```cpp
LiteralString = 3
```

枚举值 `LiteralString`。

#### `Nil`（枚举值）

```cpp
Nil = 4
```

枚举值 `Nil`。

#### `List`（枚举值）

```cpp
List = 5
```

枚举值 `List`。

#### `BracketGroup`（枚举值）

```cpp
BracketGroup = 6
```

枚举值 `BracketGroup`。

#### `ImapToken`（类型）

```cpp
struct ImapToken final {
```

IMAP token。

#### `ImapToken::Type`（字段）

```cpp
ImapTokenType Type = ImapTokenType::Atom
```

类型。

#### `ImapToken::Text`（字段）

```cpp
std::string Text
```

文本（列表为空）。

#### `ImapToken::Children`（字段）

```cpp
std::vector<ImapToken> Children
```

子 token（列表/响应码）。

#### `ImapResponse`（类型）

```cpp
struct ImapResponse final {
```

一条解析后的响应。

#### `ImapResponse::Tag`（字段）

```cpp
std::string Tag
```

标签（`*`、`+` 或命令标签）。

#### `ImapResponse::Tokens`（字段）

```cpp
std::vector<ImapToken> Tokens
```

标签后的 token 序列。

#### `ImapParser`（类型）

```cpp
class ImapParser final {
```

IMAP 响应解析器。

#### `ImapParser::MaximumDepth`（字段）

```cpp
static constexpr SizeType MaximumDepth = 64
```

最大嵌套深度。

#### `ImapParser::ImapParser`（方法）

```cpp
ImapParser()
```

构造 `ImapParser`：按参数初始化实例。

#### `ImapParser::ParseResponse`（方法）

```cpp
static bool ParseResponse(const std::string& text, ImapResponse& response, SizeType& consumed)
```

解析一条响应；失败返回 false 且 response 不变。

## ASL/Net/IpAddressClassify.h

#### `IpAddressClassify`（类型）

```cpp
class IpAddressClassify final {
```

IPv4 地址用途分类工具。

#### `IpAddressClassify::IpAddressClassify`（方法）

```cpp
IpAddressClassify()
```

静态工具类，禁止实例化。

#### `IpAddressClassify::IsPrivate`（方法）

```cpp
static bool IsPrivate(UInt32 address) noexcept
```

判断是否为 RFC1918 私有地址。

- 参数 `address`：IPv4 地址整数。
- 返回：私有地址返回 true。
#### `IpAddressClassify::IsLoopback`（方法）

```cpp
static bool IsLoopback(UInt32 address) noexcept
```

判断是否为 127.0.0.0/8 回环地址。

- 参数 `address`：IPv4 地址整数。
- 返回：回环地址返回 true。
#### `IpAddressClassify::IsLinkLocal`（方法）

```cpp
static bool IsLinkLocal(UInt32 address) noexcept
```

判断是否为 169.254.0.0/16 链路本地地址。

- 参数 `address`：IPv4 地址整数。
- 返回：链路本地地址返回 true。
#### `IpAddressClassify::IsMulticast`（方法）

```cpp
static bool IsMulticast(UInt32 address) noexcept
```

判断是否为 224.0.0.0/4 组播地址。

- 参数 `address`：IPv4 地址整数。
- 返回：组播地址返回 true。
#### `IpAddressClassify::IsGlobalUnicast`（方法）

```cpp
static bool IsGlobalUnicast(UInt32 address) noexcept
```

判断是否可路由的全局单播地址。

- 参数 `address`：IPv4 地址整数。
- 返回：全局单播返回 true。
## ASL/Net/IpPrefixKernels.h

#### `IpPrefixKernels`（类型）

```cpp
class IpPrefixKernels final {
```

IPv4 前缀掩码与归属判定内核内核。

#### `IpPrefixKernels::IpPrefixKernels`（方法）

```cpp
IpPrefixKernels()
```

静态类，禁止实例化。

#### `IpPrefixKernels::MaskFor`（方法）

```cpp
static UInt32 MaskFor(UInt32 prefix) noexcept
```

生成前缀网络掩码。

- 参数 `prefix`：前缀长度 0..32。
- 返回：网络掩码，非法前缀返回 0。
#### `IpPrefixKernels::ParseCidr`（方法）

```cpp
static bool ParseCidr(StringView text, UInt32& network, UInt32& prefix) noexcept
```

解析 CIDR 记法为网络号与前缀长度。

- 参数 `text`：输入文本。
- 参数 `network`：输出网络号。
- 参数 `prefix`：输出前缀长度。
- 返回：解析成功返回 true。
#### `IpPrefixKernels::Contains`（方法）

```cpp
static bool Contains(UInt32 network, UInt32 prefix, UInt32 address) noexcept
```

判断地址是否属于规范网络前缀。

- 参数 `network`：网络号。
- 参数 `prefix`：前缀长度。
- 参数 `address`：待查地址。
- 返回：归属返回 true。
## ASL/Net/IpPrefixNormalize.h

#### `IpPrefixNormalize`（类型）

```cpp
class IpPrefixNormalize final {
```

IP 前缀规范化与超网计算工具。

#### `IpPrefixNormalize::IpPrefixNormalize`（方法）

```cpp
IpPrefixNormalize()
```

静态工具类，禁止实例化。

#### `IpPrefixNormalize::NormalizeIpv4`（方法）

```cpp
static String NormalizeIpv4(StringView cidr) noexcept
```

把 IPv4 CIDR 规范化为网络地址加前缀长度。

- 参数 `cidr`：CIDR 文本。
- 返回：规范文本；非法返回空串。
#### `IpPrefixNormalize::ToText`（方法）

```cpp
static String ToText(UInt32 address, Int32 prefix) noexcept
```

将地址与前缀格式化为 CIDR 文本。

- 参数 `address`：IPv4 地址。
- 参数 `prefix`：前缀长度。
- 返回：CIDR 文本。
#### `IpPrefixNormalize::SameNetwork`（方法）

```cpp
static bool SameNetwork(UInt32 a, UInt32 b, Int32 prefix) noexcept
```

判断两个地址是否位于同一前缀下。

- 参数 `a`：地址 A。
- 参数 `b`：地址 B。
- 参数 `prefix`：前缀长度。
- 返回：同网段返回 true。
#### `IpPrefixNormalize::Supernet`（方法）

```cpp
static Int32 Supernet(Int32 prefix, Int32 delta) noexcept
```

向聚合方向或更具体方向调整前缀长度。

- 参数 `prefix`：原始前缀长度。
- 参数 `delta`：变化量（负数为聚合）。
- 返回：钳制到 0-32 的新前缀长度。
#### `IpPrefixNormalize::IsDefaultRoute`（方法）

```cpp
static bool IsDefaultRoute(Int32 prefix) noexcept
```

判断是否为默认路由前缀。

- 参数 `prefix`：前缀长度。
- 返回：等于 0 返回 true。
## ASL/Net/Ipv4CidrMatch.h

#### `Ipv4CidrMatch`（类型）

```cpp
class Ipv4CidrMatch final {
```

IPv4 CIDR 匹配工具。

#### `Ipv4CidrMatch::Ipv4CidrMatch`（方法）

```cpp
Ipv4CidrMatch()
```

静态类，禁止实例化。

#### `Ipv4CidrMatch::Match`（方法）

```cpp
static bool Match(StringView address, StringView cidr)
```

判断点分十进制 IPv4 地址是否落在 CIDR 网段内。

- 参数 `address`：IPv4 地址，如 192.168.1.10。
- 参数 `cidr`：CIDR 表示，如 192.168.1.0/24。
- 返回：格式合法且地址命中网段返回 true。
## ASL/Net/Ipv4HostRange.h

#### `Ipv4HostRange`（类型）

```cpp
class Ipv4HostRange final {
```

IPv4 子网可用主机范围工具。

#### `Ipv4HostRange::Ipv4HostRange`（方法）

```cpp
Ipv4HostRange()
```

静态工具类，禁止实例化。

#### `Ipv4HostRange::FirstHost`（方法）

```cpp
static UInt32 FirstHost(UInt32 network, Int32 prefix) noexcept
```

计算子网首个可用主机地址。

- 参数 `network`：子网内任意地址。
- 参数 `prefix`：CIDR 前缀长度。
- 返回：首主机地址；前缀 31 或 32 返回网络地址本身。
#### `Ipv4HostRange::LastHost`（方法）

```cpp
static UInt32 LastHost(UInt32 network, Int32 prefix) noexcept
```

计算子网最后一个可用主机地址。

- 参数 `network`：子网内任意地址。
- 参数 `prefix`：CIDR 前缀长度。
- 返回：末主机地址；前缀 31 或 32 返回网络地址本身。
#### `Ipv4HostRange::UsableHostCount`（方法）

```cpp
static UInt64 UsableHostCount(Int32 prefix) noexcept
```

计算子网可用主机地址数（排除网络与广播地址）。

- 参数 `prefix`：CIDR 前缀长度。
- 返回：可用主机数。
#### `Ipv4HostRange::IsUsable`（方法）

```cpp
static bool IsUsable(UInt32 address, UInt32 network, Int32 prefix) noexcept
```

判断地址是否为该子网内可用主机地址。

- 参数 `address`：待判定地址。
- 参数 `network`：子网内任意地址。
- 参数 `prefix`：CIDR 前缀长度。
- 返回：可用主机地址返回 true。
#### `Ipv4HostRange::SubnetCount`（方法）

```cpp
static UInt64 SubnetCount(Int32 parentPrefix, Int32 childPrefix) noexcept
```

计算父网络可划分的子网个数。

- 参数 `parentPrefix`：父网络前缀长度。
- 参数 `childPrefix`：子网前缀长度。
- 返回：子网数量；childPrefix 小于 parentPrefix 返回 0。
## ASL/Net/Ipv4Kernels.h

#### `Ipv4Kernels`（类型）

```cpp
class Ipv4Kernels final {
```

IPv4 地址解析与分类内核工具。

#### `Ipv4Kernels::Ipv4Kernels`（方法）

```cpp
Ipv4Kernels()
```

静态类，禁止实例化。

#### `Ipv4Kernels::Parse`（方法）

```cpp
static bool Parse(StringView text, UInt32& value) noexcept
```

解析点分十进制 IPv4 地址。

- 参数 `text`：地址文本。
- 参数 `value`：输出主机序 32 位地址。
- 返回：合法返回 true。
#### `Ipv4Kernels::Format`（方法）

```cpp
static SizeType Format(UInt32 value, String& output)
```

把 IPv4 地址格式化为点分十进制。

- 参数 `value`：主机序地址。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `Ipv4Kernels::IsPrivate`（方法）

```cpp
static bool IsPrivate(UInt32 value) noexcept
```

判断是否为私有地址（10/8、172.16/12、192.168/16）。

- 参数 `value`：主机序地址。
- 返回：私有地址返回 true。
#### `Ipv4Kernels::IsLoopback`（方法）

```cpp
static bool IsLoopback(UInt32 value) noexcept
```

判断是否为环回地址（127/8）。

- 参数 `value`：主机序地址。
- 返回：环回地址返回 true。
#### `Ipv4Kernels::Mask`（方法）

```cpp
static UInt32 Mask(UInt32 value, UInt8 prefix) noexcept
```

按前缀长度屏蔽地址主机位。

- 参数 `value`：主机序地址。
- 参数 `prefix`：前缀长度（0-32）。
- 返回：网络地址。
## ASL/Net/Ipv4SubnetInfo.h

#### `Ipv4SubnetInfo`（类型）

```cpp
class Ipv4SubnetInfo final {
```

IPv4 地址与子网计算工具。

#### `Ipv4SubnetInfo::Ipv4SubnetInfo`（方法）

```cpp
Ipv4SubnetInfo()
```

静态工具类，禁止实例化。

#### `Ipv4SubnetInfo::ParseAddress`（方法）

```cpp
static bool ParseAddress(StringView text, UInt32& address) noexcept
```

解析点分十进制 IPv4 地址。

- 参数 `text`：点分十进制文本。
- 参数 `address`：输出的网络字节序主机整数值。
- 返回：解析成功返回 true，否则 false。
#### `Ipv4SubnetInfo::PrefixToMask`（方法）

```cpp
static UInt32 PrefixToMask(Int32 prefix) noexcept
```

将 CIDR 前缀长度转换为 IPv4 子网掩码。

- 参数 `prefix`：前缀长度（0-32）。
- 返回：掩码整数；前缀非法返回 0。
#### `Ipv4SubnetInfo::NetworkAddress`（方法）

```cpp
static UInt32 NetworkAddress(UInt32 address, Int32 prefix) noexcept
```

计算地址所属子网的网络地址。

- 参数 `address`：IPv4 地址整数。
- 参数 `prefix`：CIDR 前缀长度。
- 返回：网络地址整数。
#### `Ipv4SubnetInfo::BroadcastAddress`（方法）

```cpp
static UInt32 BroadcastAddress(UInt32 address, Int32 prefix) noexcept
```

计算地址所属子网的广播地址。

- 参数 `address`：IPv4 地址整数。
- 参数 `prefix`：CIDR 前缀长度。
- 返回：广播地址整数。
#### `Ipv4SubnetInfo::ToText`（方法）

```cpp
static String ToText(UInt32 address) noexcept
```

将 IPv4 整数格式化为点分十进制文本。

- 参数 `address`：IPv4 地址整数。
- 返回：点分十进制文本。
#### `Ipv4SubnetInfo::Contains`（方法）

```cpp
static bool Contains(UInt32 network, Int32 prefix, UInt32 address) noexcept
```

判断地址是否落在指定 CIDR 子网内。

- 参数 `network`：子网内任意地址。
- 参数 `prefix`：CIDR 前缀长度。
- 参数 `address`：待判定地址。
- 返回：属于该子网返回 true。
## ASL/Net/Ipv6AddressParse.h

#### `Ipv6AddressParse`（类型）

```cpp
class Ipv6AddressParse final {
```

IPv6 地址解析与规范化工具。

#### `Ipv6AddressParse::Ipv6AddressParse`（方法）

```cpp
Ipv6AddressParse()
```

静态工具类，禁止实例化。

#### `Ipv6AddressParse::ParseGroups`（方法）

```cpp
static bool ParseGroups(StringView text, UInt16 groups[8]) noexcept
```

解析标准或双冒号压缩的 IPv6 地址。

- 参数 `text`：IPv6 文本。
- 参数 `groups`：输出 8 个 16 位分组。
- 返回：解析成功返回 true。
#### `Ipv6AddressParse::IsLoopback`（方法）

```cpp
static bool IsLoopback(StringView text) noexcept
```

判断 IPv6 文本是否为回环地址。

- 参数 `text`：IPv6 文本。
- 返回：是回环地址返回 true。
#### `Ipv6AddressParse::IsIpv4Mapped`（方法）

```cpp
static bool IsIpv4Mapped(StringView text) noexcept
```

判断 IPv6 文本是否为 IPv4 映射地址。

- 参数 `text`：IPv6 文本。
- 返回：形如 ::ffff:a.b.c.d 返回 true。
#### `Ipv6AddressParse::FormatGroups`（方法）

```cpp
static String FormatGroups(const UInt16 groups[8]) noexcept
```

将 8 个 16 位分组格式化为最短压缩 IPv6 文本。

- 参数 `groups`：8 个 16 位分组。
- 返回：压缩后的 IPv6 文本。
#### `Ipv6AddressParse::PrefixToMask`（方法）

```cpp
static bool PrefixToMask(Int32 prefix, UInt16 mask[8]) noexcept
```

将 IPv6 前缀长度转换为 8 组掩码。

- 参数 `prefix`：前缀长度（0-128）。
- 参数 `mask`：输出 8 组掩码。
- 返回：前缀合法返回 true。
## ASL/Net/Ipv6BracketStrip.h

#### `Ipv6BracketStrip`（类型）

```cpp
class Ipv6BracketStrip final {
```

IPv6 方括号剥离工具。

#### `Ipv6BracketStrip::Ipv6BracketStrip`（方法）

```cpp
Ipv6BracketStrip()
```

静态类，禁止实例化。

#### `Ipv6BracketStrip::Extract`（方法）

```cpp
static bool Extract(StringView host, String& output)
```

剥离 IPv6 字面量两侧的方括号，非方括号形式原样复制。

- 参数 `host`：主机文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输入为合法方括号形式返回 true。
## ASL/Net/Ipv6CompressLite.h

#### `Ipv6CompressLite`（类型）

```cpp
class Ipv6CompressLite final {
```

IPv6 字符串压缩与解析轻量工具内核。

#### `Ipv6CompressLite::Ipv6CompressLite`（方法）

```cpp
Ipv6CompressLite()
```

静态类，禁止实例化。

#### `Ipv6CompressLite::Parse`（方法）

```cpp
static bool Parse(const char* text, UInt16* groups) noexcept
```

解析 8 组十六进制 IPv6 地址。

- 参数 `text`：输入文本。
- 参数 `groups`：输出 8 个 16 位组。
- 返回：格式合法返回 true。
#### `Ipv6CompressLite::Format`（方法）

```cpp
static SizeType Format(const UInt16* groups, String& output)
```

以小写十六进制与冒号格式化 IPv6 地址。

- 参数 `groups`：8 个 16 位组。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `Ipv6CompressLite::IsLoopback`（方法）

```cpp
static bool IsLoopback(const UInt16* groups) noexcept
```

判断是否为 ::1 回环地址。

- 参数 `groups`：8 个 16 位组。
- 返回：是回环返回 true。
## ASL/Net/IrcMessage.h

#### `IrcMessage`（类型）

```cpp
struct IrcMessage final {
```

一条 IRC 消息。

#### `IrcMessage::Prefix`（字段）

```cpp
std::string Prefix
```

前缀（不含冒号）。

#### `IrcMessage::Command`（字段）

```cpp
std::string Command
```

命令。

#### `IrcMessage::Params`（字段）

```cpp
std::vector<std::string> Params
```

中间参数（不含尾参数）。

#### `IrcMessage::HasTrailing`（字段）

```cpp
bool HasTrailing = false
```

是否带尾参数。

#### `IrcMessage::Trailing`（字段）

```cpp
std::string Trailing
```

尾参数（可为空）。

#### `IrcCodec`（类型）

```cpp
class IrcCodec final {
```

IRC 行解析与格式化。

#### `IrcCodec::MaximumSize`（字段）

```cpp
static constexpr SizeType MaximumSize = 512
```

最大行长（含 CRLF）。

#### `IrcCodec::MaximumParams`（字段）

```cpp
static constexpr SizeType MaximumParams = 15
```

参数总数上限。

#### `IrcCodec::IrcCodec`（方法）

```cpp
IrcCodec()
```

构造 `IrcCodec`：按参数初始化实例。

#### `IrcCodec::Parse`（方法）

```cpp
static bool Parse(const std::string& line, IrcMessage& message)
```

解析一行 IRC 消息。

- 参数 `line`：输入行（可带 CRLF）。
- 参数 `message`：输出；失败时保持原值。
- 返回：结构合法时返回 true。
#### `IrcCodec::Format`（方法）

```cpp
static bool Format(const IrcMessage& message, std::string& output)
```

格式化为 CRLF 结尾的行。

- 参数 `message`：消息内容。
- 参数 `output`：输出文本（覆盖旧内容）。
- 返回：字段合法且总长不超过 512 时返回 true。
## ASL/Net/JsonRpcDispatcher.h

#### `JsonRpcErrorCodes`（类型）

```cpp
struct JsonRpcErrorCodes final {
```

JSON-RPC 2.0 标准错误码。

#### `JsonRpcErrorCodes::ParseError`（字段）

```cpp
static constexpr Int32 ParseError = -32700
```

JSON 解析失败。

#### `JsonRpcErrorCodes::InvalidRequest`（字段）

```cpp
static constexpr Int32 InvalidRequest = -32600
```

请求对象不合法。

#### `JsonRpcErrorCodes::MethodNotFound`（字段）

```cpp
static constexpr Int32 MethodNotFound = -32601
```

方法不存在。

#### `JsonRpcErrorCodes::InvalidParams`（字段）

```cpp
static constexpr Int32 InvalidParams = -32602
```

参数不合法。

#### `JsonRpcDispatcher`（类型）

```cpp
class JsonRpcDispatcher final {
```

JSON-RPC 2.0 分派器。

#### `JsonRpcDispatcher::Register`（方法）

```cpp
bool Register(StringView method, Int32 tag, String* error = nullptr)
```

注册一个方法。

- 参数 `method`：方法名。
- 参数 `tag`：调用方标签（通常映射到处理函数）。
- 参数 `error`：可选错误说明。
- 返回：成功返回 true。
#### `JsonRpcDispatcher::Count`（方法）

```cpp
SizeType Count() const noexcept
```

已注册方法数。

- 返回：数量。
#### `JsonRpcDispatcher::Clear`（方法）

```cpp
void Clear() noexcept
```

清空方法表。

#### `JsonRpcDispatcher::TryFind`（方法）

```cpp
bool TryFind(StringView method, Int32& tag) const
```

查询方法标签。

- 参数 `method`：方法名。
- 参数 `tag`：输出标签。
- 返回：存在返回 true。
#### `JsonRpcDispatcher::Dispatch`（方法）

```cpp
Serialization::JsonValue Dispatch( const Serialization::JsonValue& request) const
```

分派一个已解析的请求。

- 参数 `request`：请求值（对象或数组）。
- 返回：响应值；通知或全通知批量返回 null。
#### `JsonRpcDispatcher::DispatchText`（方法）

```cpp
String DispatchText(StringView text, String* error = nullptr) const
```

分派一段请求文本。

- 参数 `text`：请求 JSON 文本。
- 参数 `error`：可选错误说明（仅解析失败时填写）。
- 返回：响应文本；通知返回空串。
#### `JsonRpcDispatcher::MakeError`（方法）

```cpp
static Serialization::JsonValue MakeError( Int32 code, const String& message, const Serialization::JsonValue& id)
```

构造一个错误响应。

- 参数 `code`：错误码。
- 参数 `message`：错误消息。
- 参数 `id`：请求 id（可为 null）。
- 返回：错误响应对象。
## ASL/Net/LineDelimiterFraming.h

#### `LineDelimiterFraming`（类型）

```cpp
class LineDelimiterFraming final {
```

行分隔协议帧提取工具。

#### `LineDelimiterFraming::LineDelimiterFraming`（方法）

```cpp
LineDelimiterFraming()
```

静态工具类，禁止实例化。

#### `LineDelimiterFraming::FindLine`（方法）

```cpp
static bool FindLine(StringView buffer, SizeType& lineEnd, SizeType& next) noexcept
```

查找以 CRLF 或 LF 终止的第一行。

- 参数 `buffer`：接收缓冲。
- 参数 `lineEnd`：输出行内容结束下标。
- 参数 `next`：输出下一行起始下标。
- 返回：存在完整行返回 true。
#### `LineDelimiterFraming::FirstLine`（方法）

```cpp
static StringView FirstLine(StringView buffer, SizeType& next) noexcept
```

返回第一行内容视图（剔除 CRLF）。

- 参数 `buffer`：接收缓冲。
- 参数 `next`：输出下一行起始下标。
- 返回：第一行视图；无完整行返回空视图。
#### `LineDelimiterFraming::CountLines`（方法）

```cpp
static SizeType CountLines(StringView buffer) noexcept
```

统计完整行数。

- 参数 `buffer`：接收缓冲。
- 返回：完整行数。
#### `LineDelimiterFraming::HasEmptyTerminator`（方法）

```cpp
static bool HasEmptyTerminator(StringView buffer, SizeType& consumed) noexcept
```

查找行分隔协议中的空行终止符。

- 参数 `buffer`：接收缓冲。
- 参数 `consumed`：输出含空行在内的消费字节数。
- 返回：存在空行终止返回 true。
#### `LineDelimiterFraming::IsBlankLine`（方法）

```cpp
static bool IsBlankLine(StringView line) noexcept
```

判断一行是否为空白行（仅含可选空白字符）。

- 参数 `line`：行文本。
- 返回：空白行返回 true。
## ASL/Net/LoadBalancerPick.h

#### `LoadBalancerPick`（类型）

```cpp
class LoadBalancerPick final {
```

负载均衡选择策略工具。

#### `LoadBalancerPick::LoadBalancerPick`（方法）

```cpp
LoadBalancerPick()
```

静态工具类，禁止实例化。

#### `LoadBalancerPick::RoundRobin`（方法）

```cpp
static SizeType RoundRobin(UInt64 counter, SizeType count) noexcept
```

按自增计数执行简单轮询选择。

- 参数 `counter`：自增请求计数。
- 参数 `count`：后端数量。
- 返回：选中的零基下标；count 为 0 返回 0。
#### `LoadBalancerPick::WeightedRoundRobin`（方法）

```cpp
static SizeType WeightedRoundRobin(const Collections::List<SizeType>& weights, UInt64 counter) noexcept
```

按权重比例选择后端（平滑加权轮询的最大权重法）。

- 参数 `weights`：各后端权重。
- 参数 `counter`：自增轮次计数。
- 返回：选中的后端下标；列表为空返回 0。
#### `LoadBalancerPick::HashKey`（方法）

```cpp
static UInt64 HashKey(StringView key) noexcept
```

计算一致性哈希环上的键哈希。

- 参数 `key`：路由键文本。
- 返回：64 位哈希值。
#### `LoadBalancerPick::ConsistentPick`（方法）

```cpp
static SizeType ConsistentPick(const Collections::List<UInt64>& ring, UInt64 keyHash) noexcept
```

在有序哈希环上顺时针查找首个不小于键哈希的节点。

- 参数 `ring`：按升序排列的节点哈希。
- 参数 `keyHash`：键哈希。
- 返回：节点下标；环为空返回 0。
#### `LoadBalancerPick::LeastConnections`（方法）

```cpp
static SizeType LeastConnections(const Collections::List<SizeType>& active) noexcept
```

选择当前活跃连接数最少的后端。

- 参数 `active`：各后端活跃连接数。
- 返回：最小负载下标；空列表返回 0。
## ASL/Net/MacAddress.h

#### `MacAddress`（类型）

```cpp
class MacAddress {
```

MAC（Media Access Control）地址：固定的 6 字节序列。

- 说明：不提供任何会改变对象的解析副作用以外的操作；Remove/修改字节请通过 重新构造或重新 TryParse 完成。所有字节序均为“书写顺序”，即 ToString 的第 1 组对应 bytes_[0]。
#### `MacAddress::ByteLength`（字段）

```cpp
static constexpr SizeType ByteLength = 6
```

MAC 地址的字节数，恒为 6。

#### `MacAddress::MacAddress`（方法）

```cpp
MacAddress() noexcept : bytes_
```

默认构造：六字节全部为 0（空地址）。

- 说明：构造后 Bytes() 指向对象自身的 6 字节缓冲，无需堆分配。
#### `MacAddress::TryParse`（方法）

```cpp
static bool TryParse(StringView text, MacAddress& out) noexcept
```

尝试解析文本为 MAC 地址，失败时保持 out 的原值不变。

- 参数 `text`：待解析文本；空视图或空指针按失败处理。
- 参数 `out`：解析成功时写入结果，失败时保持原值。
- 返回：文本是三种受支持格式之一时返回 true，否则返回 false。
- 说明：先按文本里出现的分隔符选择格式，再用“固定组数 × 固定位宽”的严格 扫描校验每一个十六进制字符与分隔位置，最后要求游标恰好走到末尾。 因此 5 段、7 段、非十六进制字符、混合分隔符、首尾空白、超长或 少字符的输入都会返回 false。字符比较大小写不敏感。
#### `MacAddress::TryParse`（方法）

```cpp
bool TryParse(StringView text) noexcept
```

就地把当前对象解析为文本表示的 MAC 地址，失败时保持原值不变。

- 参数 `text`：待解析文本，格式要求同双参数重载。
- 返回：解析成功返回 true，格式非法返回 false。
- 说明：等价于用一个临时对象调用双参数 TryParse 后写回 *this。
#### `MacAddress::ToString`（方法）

```cpp
String ToString() const
```

格式化为冒号分隔、两位一组、大写十六进制的 17 字符文本。

- 返回：形如 "AA:BB:CC:DD:EE:FF" 的字符串。
- 说明：三种输入格式解析后都产出同一字符串，可直接作为规范化键使用； 缓冲区由栈上数组提供，返回的字符串内容已拷贝，不引用本对象。
#### `MacAddress::Bytes`（方法）

```cpp
Collections::Span<const Byte> Bytes() const noexcept
```

取得 6 字节的只读视图，顺序与 ToString 的分组一致。

- 返回：覆盖 6 个字节的只读 Span。
- 说明：视图指向对象自身的缓冲，不拥有内存；对象销毁后不可再使用。 返回 const 元素类型，调用方无法借该视图修改地址。
#### `MacAddress::operator`（方法）

```cpp
bool operator==(const MacAddress& other) const noexcept
```

逐字节相等比较。

- 参数 `other`：另一个 MAC 地址。
- 返回：六个字节完全相同返回 true。
#### `MacAddress::operator`（方法）

```cpp
bool operator!=(const MacAddress& other) const noexcept
```

逐字节不等比较。

- 参数 `other`：另一个 MAC 地址。
- 返回：任一字节不同返回 true。
#### `MacAddress::IsMulticast`（方法）

```cpp
bool IsMulticast() const noexcept
```

判断是否为组播地址：首字节最低位（I/G 位，bit0）为 1。

- 返回：首字节 bit0 置位返回 true。
- 说明：I/G = Individual/Group；为 1 表示目标是一组站点。
#### `MacAddress::IsLocallyAdministered`（方法）

```cpp
bool IsLocallyAdministered() const noexcept
```

判断是否为本地管理地址：首字节次低位（U/L 位，bit1）为 1。

- 返回：首字节 bit1 置位返回 true。
- 说明：U/L = Universal/Locally Administered；为 1 表示本地分配而非 IEEE 全局唯一。
#### `MacAddress::IsBroadcast`（方法）

```cpp
bool IsBroadcast() const noexcept
```

判断是否为广播地址：六个字节全为 FF。

- 返回：全部字节等于 0xFF 返回 true。
- 说明：广播是组播的特例，因此 IsBroadcast() 为真时 IsMulticast() 也一定为真。
#### `MacAddress::IsUnicast`（方法）

```cpp
bool IsUnicast() const noexcept
```

判断是否为单播（individual）地址：既非组播也非广播。

- 返回：首字节 bit0 为 0 返回 true。
- 说明：直接以 I/G 位为准：bit0 为 0 即为单播；广播地址的 bit0 为 1， 已被 IsMulticast 排除，无需再单独判全 FF。
## ASL/Net/MacAddressParse.h

#### `MacAddressParse`（类型）

```cpp
class MacAddressParse final {
```

MAC 地址解析与格式化工具。

#### `MacAddressParse::MacAddressParse`（方法）

```cpp
MacAddressParse()
```

静态工具类，禁止实例化。

#### `MacAddressParse::Parse`（方法）

```cpp
static bool Parse(StringView text, UInt8 mac[6]) noexcept
```

解析冒号、连字符或点分格式 MAC 地址。

- 参数 `text`：MAC 地址文本。
- 参数 `mac`：输出 6 字节地址。
- 返回：解析成功返回 true。
#### `MacAddressParse::Format`（方法）

```cpp
static String Format(const UInt8 mac[6]) noexcept
```

将 6 字节 MAC 格式化为小写冒号分隔文本。

- 参数 `mac`：6 字节地址。
- 返回：格式化文本。
#### `MacAddressParse::Normalize`（方法）

```cpp
static String Normalize(StringView text) noexcept
```

规范化任意受支持格式的 MAC 文本。

- 参数 `text`：输入 MAC 文本。
- 返回：小写冒号文本；输入非法返回空串。
#### `MacAddressParse::IsMulticast`（方法）

```cpp
static bool IsMulticast(const UInt8 mac[6]) noexcept
```

判断是否为组播 MAC（首字节最低位为 1）。

- 参数 `mac`：6 字节地址。
- 返回：组播地址返回 true。
#### `MacAddressParse::IsLocallyAdministered`（方法）

```cpp
static bool IsLocallyAdministered(const UInt8 mac[6]) noexcept
```

判断是否为本地管理地址（首字节次低位为 1）。

- 参数 `mac`：6 字节地址。
- 返回：本地管理地址返回 true。
## ASL/Net/MacKernels.h

#### `MacKernels`（类型）

```cpp
class MacKernels final {
```

MAC 地址解析与分类内核工具。

#### `MacKernels::MacKernels`（方法）

```cpp
MacKernels()
```

静态类，禁止实例化。

#### `MacKernels::ParseMac`（方法）

```cpp
static bool ParseMac(StringView text, UInt8 address[6]) noexcept
```

解析冒号或连字符分隔的 MAC 地址。

- 参数 `text`：MAC 文本。
- 参数 `address`：输出 6 字节地址。
- 返回：合法返回 true。
#### `MacKernels::FormatMac`（方法）

```cpp
static SizeType FormatMac(const UInt8 address[6], String& output, bool upper = false)
```

格式化 MAC 地址为冒号分隔文本。

- 参数 `address`：6 字节地址。
- 参数 `output`：输出字符串（先清空）。
- 参数 `upper`：是否大写。
- 返回：输出字节数（固定 17）。
#### `MacKernels::IsMulticast`（方法）

```cpp
static bool IsMulticast(const UInt8 address[6]) noexcept
```

判断是否为组播 MAC（首字节最低位为 1）。

- 参数 `address`：6 字节地址。
- 返回：组播返回 true。
#### `MacKernels::IsLocallyAdministered`（方法）

```cpp
static bool IsLocallyAdministered(const UInt8 address[6]) noexcept
```

判断是否为本地管理 MAC（首字节次低位为 1）。

- 参数 `address`：6 字节地址。
- 返回：本地管理返回 true。
#### `MacKernels::ToUInt64`（方法）

```cpp
static UInt64 ToUInt64(const UInt8 address[6]) noexcept
```

把 6 字节 MAC 地址按大端组装为 48 位整数。

- 参数 `address`：6 字节地址。
- 返回：48 位整数值。
## ASL/Net/MemcachedText.h

#### `MemcachedStatus`（类型）

```cpp
enum class MemcachedStatus : UInt8 {
```

Memcached 响应种类。

#### `Stored`（枚举值）

```cpp
Stored = 0
```

STORED。

#### `NotStored`（枚举值）

```cpp
NotStored = 1
```

NOT_STORED。

#### `Exists`（枚举值）

```cpp
Exists = 2
```

EXISTS。

#### `NotFound`（枚举值）

```cpp
NotFound = 3
```

NOT_FOUND。

#### `Deleted`（枚举值）

```cpp
Deleted = 4
```

DELETED。

#### `Touched`（枚举值）

```cpp
Touched = 5
```

TOUCHED。

#### `Ok`（枚举值）

```cpp
Ok = 6
```

OK。

#### `End`（枚举值）

```cpp
End = 7
```

END。

#### `Error`（枚举值）

```cpp
Error = 8
```

ERROR。

#### `ClientError`（枚举值）

```cpp
ClientError = 9
```

CLIENT_ERROR。

#### `ServerError`（枚举值）

```cpp
ServerError = 10
```

SERVER_ERROR。

#### `Version`（枚举值）

```cpp
Version = 11
```

VERSION。

#### `Value`（枚举值）

```cpp
Value = 12
```

单个或多个 VALUE 块。

#### `Number`（枚举值）

```cpp
Number = 13
```

incr/decr 数值。

#### `Stat`（枚举值）

```cpp
Stat = 14
```

STAT 多行。

#### `MemcachedValue`（类型）

```cpp
struct MemcachedValue final {
```

一个 VALUE 块。

#### `MemcachedValue::Key`（字段）

```cpp
std::string Key
```

键。

#### `MemcachedValue::Flags`（字段）

```cpp
UInt32 Flags
```

客户端标志。

#### `MemcachedValue::HasCas`（字段）

```cpp
bool HasCas = false
```

是否带 CAS 令牌。

#### `MemcachedValue::Cas`（字段）

```cpp
UInt64 Cas
```

CAS 令牌。

#### `MemcachedValue::Data`（字段）

```cpp
std::string Data
```

数据字节。

#### `MemcachedResponse`（类型）

```cpp
struct MemcachedResponse final {
```

解析后的响应。

#### `MemcachedResponse::Status`（字段）

```cpp
MemcachedStatus Status = MemcachedStatus::Error
```

响应种类。

#### `MemcachedResponse::Error`（字段）

```cpp
std::string Error
```

错误消息（CLIENT_ERROR / SERVER_ERROR）。

#### `MemcachedResponse::Version`（字段）

```cpp
std::string Version
```

版本号（VERSION）。

#### `MemcachedResponse::Number`（字段）

```cpp
UInt64 Number
```

数值（Number）。

#### `MemcachedResponse::Values`（字段）

```cpp
std::vector<MemcachedValue> Values
```

VALUE 块列表。

#### `MemcachedResponse::Stats`（字段）

```cpp
std::vector<std::pair<std::string, std::string>> Stats
```

STAT 键值对。

#### `MemcachedResponse::Consumed`（字段）

```cpp
SizeType Consumed
```

消耗的字节数。

#### `MemcachedTextParser`（类型）

```cpp
class MemcachedTextParser final {
```

Memcached 文本协议响应解析器。

#### `MemcachedTextParser::MaximumData`（字段）

```cpp
static constexpr SizeType MaximumData = 1u << 20
```

单个数据块最大字节数。

#### `MemcachedTextParser::MemcachedTextParser`（方法）

```cpp
MemcachedTextParser()
```

构造 `MemcachedTextParser`：按参数初始化实例。

#### `MemcachedTextParser::Parse`（方法）

```cpp
static bool Parse(const char* data, SizeType size, MemcachedResponse& response)
```

解析一个响应。

- 参数 `data`：响应起始地址。
- 参数 `size`：可用字节数。
- 参数 `response`：输出；失败时保持原值。
- 返回：响应完整且合法时返回 true。
#### `MemcachedTextParser::Parse`（方法）

```cpp
static bool Parse(const std::string& text, MemcachedResponse& response)
```

解析字符串形式的响应。

- 参数 `text`：响应文本。
- 参数 `response`：输出。
- 返回：响应完整且合法时返回 true。
## ASL/Net/MimeTypeTable.h

#### `MimeTypeTable`（类型）

```cpp
class MimeTypeTable final {
```

扩展名与 MIME 类型映射工具。

#### `MimeTypeTable::MimeTypeTable`（方法）

```cpp
MimeTypeTable()
```

静态类，禁止实例化。

#### `MimeTypeTable::ForExtension`（方法）

```cpp
static StringView ForExtension(StringView ext) noexcept
```

按扩展名（不含点，忽略大小写）查 MIME。

- 参数 `ext`：扩展名。
- 返回：MIME 视图，未知返回 application/octet-stream。
#### `MimeTypeTable::IsText`（方法）

```cpp
static bool IsText(StringView mime) noexcept
```

是否 text/* 或常见文本类型。

- 参数 `mime`：MIME 类型。
- 返回：文本返回 true。
#### `MimeTypeTable::IsImage`（方法）

```cpp
static bool IsImage(StringView mime) noexcept
```

是否 image/*。

- 参数 `mime`：MIME 类型。
- 返回：图片返回 true。
## ASL/Net/MimeTypes.h

#### `MimeTypes`（类型）

```cpp
class MimeTypes final {
```

MIME 类型映射静态门面。

#### `MimeTypes::ForExtension`（方法）

```cpp
static String ForExtension(const String& pathOrExtension)
```

由文件名或扩展名查 MIME 类型。

- 参数 `pathOrExtension`：文件名 / ".ext" / "ext"。
- 返回：MIME 类型；未知返回 application/octet-stream。
#### `MimeTypes::ExtensionFor`（方法）

```cpp
static String ExtensionFor(const String& mimeType)
```

由 MIME 类型反查扩展名。

- 参数 `mimeType`：MIME 类型（可带参数）。
- 返回：形如 ".html"；未知返回空串。
#### `MimeTypes::StripParameters`（方法）

```cpp
static String StripParameters(const String& mimeType)
```

去掉参数，只留 type/subtype。

- 参数 `mimeType`：MIME 类型。
- 返回：不带参数的 MIME 类型（已去首尾空白）。
#### `MimeTypes::TryGetCharset`（方法）

```cpp
static bool TryGetCharset(const String& mimeType, String& charset)
```

取 charset 参数。

- 参数 `mimeType`：MIME 类型。
- 参数 `charset`：输出：字符集名（小写）。
- 返回：存在 charset 参数时 true。
#### `MimeTypes::WithCharset`（方法）

```cpp
static String WithCharset(const String& mimeType, const String& charset)
```

拼出带 charset 的 MIME 类型。

- 参数 `mimeType`：MIME 类型（可带参数，会被替换）。
- 参数 `charset`：字符集。
- 返回："type; charset=xxx"。
#### `MimeTypes::IsText`（方法）

```cpp
static bool IsText(const String& mimeType)
```

是否为文本型 MIME（可用文本方式处理）。

- 参数 `mimeType`：MIME 类型。
- 返回：文本型时 true。
#### `MimeTypes::AreEquivalent`（方法）

```cpp
static bool AreEquivalent(const String& left, const String& right)
```

忽略大小写与参数比较两个 MIME 类型。

- 参数 `left`：左值。
- 参数 `right`：右值。
- 返回：等价时 true。
## ASL/Net/ModbusFrame.h

#### `ModbusFunction`（类型）

```cpp
enum class ModbusFunction : UInt8 {
```

常用 Modbus 功能码。

#### `ReadCoils`（枚举值）

```cpp
ReadCoils = 0x01
```

枚举值 `ReadCoils`。

#### `ReadDiscreteInputs`（枚举值）

```cpp
ReadDiscreteInputs = 0x02
```

枚举值 `ReadDiscreteInputs`。

#### `ReadHoldingRegisters`（枚举值）

```cpp
ReadHoldingRegisters = 0x03
```

枚举值 `ReadHoldingRegisters`。

#### `ReadInputRegisters`（枚举值）

```cpp
ReadInputRegisters = 0x04
```

枚举值 `ReadInputRegisters`。

#### `WriteSingleCoil`（枚举值）

```cpp
WriteSingleCoil = 0x05
```

枚举值 `WriteSingleCoil`。

#### `WriteSingleRegister`（枚举值）

```cpp
WriteSingleRegister = 0x06
```

枚举值 `WriteSingleRegister`。

#### `WriteMultipleCoils`（枚举值）

```cpp
WriteMultipleCoils = 0x0F
```

枚举值 `WriteMultipleCoils`。

#### `WriteMultipleRegisters`（枚举值）

```cpp
WriteMultipleRegisters = 0x10
```

枚举值 `WriteMultipleRegisters`。

#### `ModbusTcpFrame`（类型）

```cpp
struct ModbusTcpFrame final {
```

Modbus TCP 报文。

#### `ModbusTcpFrame::TransactionId`（字段）

```cpp
UInt16 TransactionId
```

事务标识。

#### `ModbusTcpFrame::ProtocolId`（字段）

```cpp
UInt16 ProtocolId
```

协议标识（必须为 0）。

#### `ModbusTcpFrame::UnitId`（字段）

```cpp
UInt8 UnitId
```

单元标识。

#### `ModbusTcpFrame::Pdu`（字段）

```cpp
std::vector<UInt8> Pdu
```

协议数据单元。

#### `ModbusRtuFrame`（类型）

```cpp
struct ModbusRtuFrame final {
```

Modbus RTU 报文。

#### `ModbusRtuFrame::Address`（字段）

```cpp
UInt8 Address
```

从站地址（0..247）。

#### `ModbusRtuFrame::Pdu`（字段）

```cpp
std::vector<UInt8> Pdu
```

协议数据单元。

#### `ModbusCodec`（类型）

```cpp
class ModbusCodec final {
```

Modbus 报文与 PDU 编解码。

#### `ModbusCodec::MinimumPdu`（字段）

```cpp
static constexpr SizeType MinimumPdu = 1
```

PDU 最小长度。

#### `ModbusCodec::MaximumPdu`（字段）

```cpp
static constexpr SizeType MaximumPdu = 253
```

PDU 最大长度。

#### `ModbusCodec::MinimumTcpSize`（字段）

```cpp
static constexpr SizeType MinimumTcpSize = 8
```

TCP 报文最小长度。

#### `ModbusCodec::MaximumTcpSize`（字段）

```cpp
static constexpr SizeType MaximumTcpSize = 260
```

TCP 报文最大长度。

#### `ModbusCodec::MinimumRtuSize`（字段）

```cpp
static constexpr SizeType MinimumRtuSize = 4
```

RTU 报文最小长度。

#### `ModbusCodec::MaximumRtuSize`（字段）

```cpp
static constexpr SizeType MaximumRtuSize = 256
```

RTU 报文最大长度。

#### `ModbusCodec::ModbusCodec`（方法）

```cpp
ModbusCodec()
```

构造 `ModbusCodec`：按参数初始化实例。

#### `ModbusCodec::ReadTcp`（方法）

```cpp
static bool ReadTcp(const UInt8* data, SizeType size, ModbusTcpFrame& frame)
```

解析 Modbus TCP 报文。

- 参数 `data`：报文起始地址。
- 参数 `size`：字节数。
- 参数 `frame`：输出；失败时保持原值。
- 返回：MBAP 头与 PDU 长度都合法时返回 true。
#### `ModbusCodec::WriteTcp`（方法）

```cpp
static bool WriteTcp(const ModbusTcpFrame& frame, std::vector<UInt8>& output)
```

编码 Modbus TCP 报文。

- 参数 `frame`：报文内容。
- 参数 `output`：输出字节（覆盖旧内容）。
- 返回：协议号、PDU 长度都合法时返回 true。
#### `ModbusCodec::ReadRtu`（方法）

```cpp
static bool ReadRtu(const UInt8* data, SizeType size, ModbusRtuFrame& frame)
```

解析 Modbus RTU 报文并校验 CRC。

- 参数 `data`：报文起始地址。
- 参数 `size`：字节数。
- 参数 `frame`：输出；失败时保持原值。
- 返回：长度、地址与 CRC 都合法时返回 true。
#### `ModbusCodec::WriteRtu`（方法）

```cpp
static bool WriteRtu(const ModbusRtuFrame& frame, std::vector<UInt8>& output)
```

编码 Modbus RTU 报文并追加 CRC。

- 参数 `frame`：报文内容。
- 参数 `output`：输出字节（覆盖旧内容）。
- 返回：地址与 PDU 长度合法时返回 true。
#### `ModbusCodec::Crc16`（方法）

```cpp
static UInt16 Crc16(const UInt8* data, SizeType size) noexcept
```

Modbus CRC-16（反射多项式 0xA001）。

- 参数 `data`：数据起始地址。
- 参数 `size`：字节数。
- 返回：CRC 值。
#### `ModbusCodec::BuildReadRequest`（方法）

```cpp
static bool BuildReadRequest( UInt8 function, UInt16 start, UInt16 quantity, std::vector<UInt8>& pdu)
```

构造读线圈/寄存器请求 PDU。

#### `ModbusCodec::ParseReadRequest`（方法）

```cpp
static bool ParseReadRequest( const std::vector<UInt8>& pdu, UInt16& start, UInt16& quantity)
```

解析读线圈/寄存器请求 PDU。

#### `ModbusCodec::BuildReadResponse`（方法）

```cpp
static bool BuildReadResponse( UInt8 function, const std::vector<UInt8>& data, std::vector<UInt8>& pdu)
```

构造读线圈/寄存器响应 PDU。

- 参数 `function`：读功能码。
- 参数 `data`：数据字节（线圈已按低位优先打包）。
#### `ModbusCodec::ParseReadResponse`（方法）

```cpp
static bool ParseReadResponse( const std::vector<UInt8>& pdu, std::vector<UInt8>& data)
```

解析读线圈/寄存器响应 PDU。

#### `ModbusCodec::BuildWriteSingle`（方法）

```cpp
static bool BuildWriteSingle( UInt8 function, UInt16 address, UInt16 value, std::vector<UInt8>& pdu)
```

构造写单个线圈/寄存器请求 PDU。

#### `ModbusCodec::ParseWriteSingle`（方法）

```cpp
static bool ParseWriteSingle( const std::vector<UInt8>& pdu, UInt16& address, UInt16& value)
```

解析写单个线圈/寄存器请求或响应 PDU。

#### `ModbusCodec::BuildWriteMultiple`（方法）

```cpp
static bool BuildWriteMultiple( UInt8 function, UInt16 address, UInt16 quantity, const std::vector<UInt8>& payload, std::vector<UInt8>& pdu)
```

构造写多个线圈/寄存器请求 PDU。

- 参数 `function`：0x0F 或 0x10。
- 参数 `address`：起始地址。
- 参数 `quantity`：数量（线圈个数或寄存器个数）。
- 参数 `payload`：线圈位打包或大端寄存器字节。
#### `ModbusCodec::ParseWriteMultiple`（方法）

```cpp
static bool ParseWriteMultiple( const std::vector<UInt8>& pdu, UInt16& address, UInt16& quantity, std::vector<UInt8>& payload)
```

解析写多个线圈/寄存器请求 PDU。

#### `ModbusCodec::BuildWriteMultipleResponse`（方法）

```cpp
static bool BuildWriteMultipleResponse( UInt8 function, UInt16 address, UInt16 quantity, std::vector<UInt8>& pdu)
```

构造写多个线圈/寄存器响应 PDU。

#### `ModbusCodec::ParseWriteMultipleResponse`（方法）

```cpp
static bool ParseWriteMultipleResponse( const std::vector<UInt8>& pdu, UInt16& address, UInt16& quantity)
```

解析写多个线圈/寄存器响应 PDU。

#### `ModbusCodec::BuildException`（方法）

```cpp
static bool BuildException(UInt8 function, UInt8 code, std::vector<UInt8>& pdu)
```

构造异常响应 PDU。

#### `ModbusCodec::ParseException`（方法）

```cpp
static bool ParseException( const std::vector<UInt8>& pdu, UInt8& function, UInt8& code)
```

解析异常响应 PDU。

#### `ModbusCodec::PackCoils`（方法）

```cpp
static void PackCoils(const std::vector<bool>& coils, std::vector<UInt8>& output)
```

把线圈布尔值按低位优先打包。

#### `ModbusCodec::UnpackCoils`（方法）

```cpp
static bool UnpackCoils( const UInt8* data, SizeType size, SizeType count, std::vector<bool>& coils)
```

把低位优先的字节解包为指定数量的线圈。

#### `ModbusCodec::PackRegisters`（方法）

```cpp
static void PackRegisters(const std::vector<UInt16>& registers, std::vector<UInt8>& output)
```

把寄存器按大端追加为字节。

#### `ModbusCodec::UnpackRegisters`（方法）

```cpp
static bool UnpackRegisters( const UInt8* data, SizeType size, SizeType count, std::vector<UInt16>& registers)
```

按大端解析指定数量的寄存器。

## ASL/Net/MqttTopicMatch.h

#### `MqttTopicMatch`（类型）

```cpp
class MqttTopicMatch final {
```

MQTT 主题过滤与通配符匹配工具。

#### `MqttTopicMatch::MqttTopicMatch`（方法）

```cpp
MqttTopicMatch()
```

静态工具类，禁止实例化。

#### `MqttTopicMatch::Match`（方法）

```cpp
static bool Match(StringView filter, StringView topic) noexcept
```

按 MQTT 单级 + 与多级 # 通配符匹配主题。

- 参数 `filter`：订阅过滤器。
- 参数 `topic`：发布主题。
- 返回：匹配返回 true。
#### `MqttTopicMatch::IsValidFilter`（方法）

```cpp
static bool IsValidFilter(StringView filter) noexcept
```

校验 MQTT 订阅过滤器通配符用法。

- 参数 `filter`：过滤器文本。
- 返回：合法返回 true。
#### `MqttTopicMatch::IsValidTopic`（方法）

```cpp
static bool IsValidTopic(StringView topic) noexcept
```

校验 MQTT 发布主题（不允许通配符）。

- 参数 `topic`：主题文本。
- 返回：合法返回 true。
#### `MqttTopicMatch::LevelCount`（方法）

```cpp
static SizeType LevelCount(StringView topic) noexcept
```

统计 MQTT 主题层级数。

- 参数 `topic`：主题文本。
- 返回：层级数量。
#### `MqttTopicMatch::IsSystemTopic`（方法）

```cpp
static bool IsSystemTopic(StringView topic) noexcept
```

判断是否为系统主题（以 $SYS/ 开头）。

- 参数 `topic`：主题文本。
- 返回：系统主题返回 true。
## ASL/Net/MqttVarintCodec.h

#### `MqttVarintCodec`（类型）

```cpp
class MqttVarintCodec final {
```

MQTT 剩余长度变长整数编解码工具。

#### `MqttVarintCodec::MqttVarintCodec`（方法）

```cpp
MqttVarintCodec()
```

静态工具类，禁止实例化。

#### `MqttVarintCodec::Encode`（方法）

```cpp
static SizeType Encode(UInt32 value, UInt8 out[4]) noexcept
```

将 MQTT 剩余长度编码为 1-4 字节变长整数。

- 参数 `value`：剩余长度（0-268435455）。
- 参数 `out`：输出 4 字节缓冲。
- 返回：写入字节数；value 超限返回 0。
#### `MqttVarintCodec::Decode`（方法）

```cpp
static bool Decode(StringView data, UInt32& value, SizeType& consumed) noexcept
```

解码 MQTT 变长整数。

- 参数 `data`：输入字节。
- 参数 `value`：输出数值。
- 参数 `consumed`：输出消费字节数。
- 返回：解码成功返回 true。
#### `MqttVarintCodec::EncodedSize`（方法）

```cpp
static SizeType EncodedSize(UInt32 value) noexcept
```

计算变长整数编码所需字节数。

- 参数 `value`：剩余长度。
- 返回：字节数；超限返回 0。
#### `MqttVarintCodec::IsMaxLength`（方法）

```cpp
static bool IsMaxLength(UInt32 value) noexcept
```

判断是否为 MQTT 允许的最大剩余长度。

- 参数 `value`：剩余长度。
- 返回：等于上限返回 true。
#### `MqttVarintCodec::MaxLength`（方法）

```cpp
static UInt32 MaxLength() noexcept
```

返回 MQTT 协议规定的最大剩余长度。

- 返回：268435455。
## ASL/Net/Net.h

#### `Base64UrlOps`（类型）

```cpp
class Base64UrlOps final {
```

URL 安全无填充 Base64 编解码工具。

#### `Base64UrlOps::Base64UrlOps`（方法）

```cpp
Base64UrlOps()
```

静态类，禁止实例化。

#### `Base64UrlOps::EncodedLength`（方法）

```cpp
static SizeType EncodedLength(SizeType byteCount) noexcept
```

计算无填充编码后的字符数。

- 参数 `byteCount`：原始字节数。
- 返回：Base64Url 字符数；0 字节返回 0。
#### `Base64UrlOps::DecodedLength`（方法）

```cpp
static SizeType DecodedLength(StringView text) noexcept
```

计算合法文本解码后的精确字节数。

- 参数 `text`：Base64Url 文本。
- 返回：字节数；长度模 4 为 1 或含非法字符返回 0。
#### `Base64UrlOps::Encode`（方法）

```cpp
static SizeType Encode(const UInt8* data, SizeType length, String& output)
```

编码字节串为 URL 安全无填充 Base64。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字符数；空指针返回 0。
#### `Base64UrlOps::Decode`（方法）

```cpp
static SizeType Decode(StringView text, UInt8* output, SizeType capacity) noexcept
```

解码 URL 安全无填充 Base64。

- 参数 `text`：输入文本。
- 参数 `output`：输出字节缓冲。
- 参数 `capacity`：输出容量。
- 返回：写出字节数；非法字符、尾位非零或容量不足返回 0 且不写缓冲。
#### `BasicAuth`（类型）

```cpp
class BasicAuth final {
```

HTTP Basic 认证凭据编解码工具。

#### `BasicAuth::BasicAuth`（方法）

```cpp
BasicAuth()
```

静态类，禁止实例化。

#### `BasicAuth::Generate`（方法）

```cpp
static bool Generate(StringView user, StringView password, String& header)
```

生成 Authorization 头的 Basic 凭据值。

- 参数 `user`：用户名：非空且不含冒号与控制字符。
- 参数 `password`：口令：不含控制字符。
- 参数 `header`：输出：形如 "Basic dXNlcjpwYXNz"。
- 返回：参数合法返回 true；失败时 header 为空。
#### `BasicAuth::Parse`（方法）

```cpp
static bool Parse(StringView header, String& user, String& password)
```

解析 Authorization 头的 Basic 凭据值。

- 参数 `header`：头部值，方案名大小写不敏感。
- 参数 `user`：输出用户名。
- 参数 `password`：输出口令（允许包含冒号）。
- 返回：方案、Base64 与分隔冒号均合法返回 true。
#### `BasicAuth::IsBasicScheme`（方法）

```cpp
static bool IsBasicScheme(StringView header) noexcept
```

判断头部是否以 Basic 方案开头（大小写不敏感）。

- 参数 `header`：头部文本。
- 返回：方案为 Basic 且后接空白或结束返回 true。
#### `ChunkedFrame`（类型）

```cpp
class ChunkedFrame final {
```

HTTP chunked 单块帧编解码工具。

#### `ChunkedFrame::ChunkedFrame`（方法）

```cpp
ChunkedFrame()
```

静态类，禁止实例化。

#### `ChunkedFrame::HexSize`（方法）

```cpp
static bool HexSize(StringView line, SizeType& size) noexcept
```

解析分块长度行（可含 ';' 扩展参数）。

- 参数 `line`：长度行（不含 CRLF）。
- 参数 `size`：成功时写入块字节数。
- 返回：合法十六进制且无溢出返回 true。
#### `ChunkedFrame::EncodeChunk`（方法）

```cpp
static SizeType EncodeChunk(StringView data, String& output)
```

把一段数据编码为完整分块帧。

- 参数 `data`：块数据。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `ChunkedFrame::EncodeFinal`（方法）

```cpp
static SizeType EncodeFinal(String& output)
```

写出零长度终止块。

- 参数 `output`：输出字符串，先清空后写入。
- 返回：固定为 5（"0\r\n\r\n"）。
#### `ChunkedFrame::DecodeChunk`（方法）

```cpp
static bool DecodeChunk(StringView input, SizeType& offset, String& output)
```

从 offset 解码一个非空分块帧。

- 参数 `input`：字节流。
- 参数 `offset`：读写偏移，成功时推进到下一帧起点。
- 参数 `output`：成功时追加解码数据；失败保持不变。
- 返回：成功返回 true；长度行、数据或尾随 CRLF 非法返回 false。
#### `ChunkedFrame::IsFinal`（方法）

```cpp
static bool IsFinal(StringView input) noexcept
```

判断输入是否以零长度终止块开头。

- 参数 `input`：字节流。
- 返回：以 "0\r\n" 开头返回 true。
#### `HeaderTable`（类型）

```cpp
class HeaderTable final {
```

大小写不敏感 HTTP 头名表操作工具。

#### `HeaderTable::HeaderTable`（方法）

```cpp
HeaderTable()
```

静态类，禁止实例化。

#### `HeaderTable::LowerAscii`（方法）

```cpp
static char LowerAscii(char ch) noexcept
```

把 ASCII 大写字母折叠为小写。

- 参数 `ch`：输入字符。
- 返回：小写字符；非 ASCII 大写原样返回。
#### `HeaderTable::Hash`（方法）

```cpp
static UInt32 Hash(StringView name) noexcept
```

计算头名的大小写不敏感哈希。

- 参数 `name`：头名。
- 返回：32 位哈希。
#### `HeaderTable::EqualsIgnoreCase`（方法）

```cpp
static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
```

判断两个头名是否忽略 ASCII 大小写相等。

- 参数 `left`：左头名。
- 参数 `right`：右头名。
- 返回：相等返回 true。
#### `HeaderTable::Find`（方法）

```cpp
static SizeType Find(const StringView* names, const UInt32* hashes, SizeType count, StringView name) noexcept
```

按大小写不敏感方式查找头名下标。

- 参数 `names`：头名数组。
- 参数 `hashes`：对应哈希数组。
- 参数 `count`：表项数。
- 参数 `name`：待查找头名。
- 返回：找到返回下标；未找到返回 count。
#### `HeaderTable::Upsert`（方法）

```cpp
static SizeType Upsert(StringView* names, UInt32* hashes, UInt64* values, SizeType& count, SizeType capacity, StringView name, UInt64 value)
```

按大小写不敏感方式设置或追加头。

- 参数 `names`：头名数组。
- 参数 `hashes`：哈希数组。
- 参数 `values`：值数组。
- 参数 `count`：当前项数，追加成功时加 1。
- 参数 `capacity`：数组容量。
- 参数 `name`：头名。
- 参数 `value`：头值。
- 返回：写入下标；表满或空指针返回当前 count 且不修改。
#### `HeaderTable::RemoveAt`（方法）

```cpp
static bool RemoveAt(StringView* names, UInt32* hashes, UInt64* values, SizeType& count, SizeType index) noexcept
```

按下标删除头并前移后续元素。

- 参数 `names`：头名数组。
- 参数 `hashes`：哈希数组。
- 参数 `values`：值数组。
- 参数 `count`：当前项数，成功时减 1。
- 参数 `index`：目标下标。
- 返回：下标合法返回 true。
#### `HostPort`（类型）

```cpp
class HostPort final {
```

主机与端口文本工具（不做 DNS 解析与地址合法性校验）。

#### `HostPort::HostPort`（方法）

```cpp
HostPort()
```

静态类，禁止实例化。

#### `HostPort::Parse`（方法）

```cpp
static bool Parse(StringView text, String& host, UInt16& port, bool requirePort = false)
```

解析 host[:port] 或 [IPv6][:port]。

- 参数 `text`：输入文本；不允许空白字符。
- 参数 `host`：输出主机（IPv6 不含方括号）；失败时为空。
- 参数 `port`：输出端口；缺省为 0，失败为 0。
- 参数 `requirePort`：是否要求必须显式给出端口。
- 返回：格式合法返回 true。
#### `HostPort::Format`（方法）

```cpp
static String Format(StringView host, UInt16 port, bool includePort = true)
```

格式化主机与端口为文本。

- 参数 `host`：主机名或 IPv6 地址。
- 参数 `port`：端口（0..65535）。
- 参数 `includePort`：是否写出端口；为 false 时仅输出主机。
- 返回：格式化文本；空主机返回空串。
#### `HostPort::AppendPort`（方法）

```cpp
static void AppendPort(UInt16 port, String& output)
```

把端口追加到输出末尾（十进制）。

- 参数 `port`：端口值。
- 参数 `output`：目标字符串。
#### `HttpStatus`（类型）

```cpp
class HttpStatus final {
```

HTTP 状态码分类、原因短语与解析工具。

#### `HttpStatus::HttpStatus`（方法）

```cpp
HttpStatus()
```

静态类，禁止实例化。

#### `HttpStatus::Reason`（方法）

```cpp
static const char* Reason(UInt16 status) noexcept
```

返回状态码对应的标准原因短语。

- 参数 `status`：三位状态码。
- 返回：静态原因短语；未知状态码返回 "Unknown"。
#### `HttpStatus::Category`（方法）

```cpp
static UInt8 Category(UInt16 status) noexcept
```

返回状态码所属类别（1..5）。

- 参数 `status`：状态码。
- 返回：status/100；不在 100..599 范围返回 0。
#### `HttpStatus::IsInformational`（方法）

```cpp
static bool IsInformational(UInt16 status) noexcept
```

判断是否为 1xx 信息响应。

- 参数 `status`：状态码。
- 返回：1xx 返回 true。
#### `HttpStatus::IsSuccess`（方法）

```cpp
static bool IsSuccess(UInt16 status) noexcept
```

判断是否为 2xx 成功响应。

- 参数 `status`：状态码。
- 返回：2xx 返回 true。
#### `HttpStatus::IsRedirect`（方法）

```cpp
static bool IsRedirect(UInt16 status) noexcept
```

判断是否为 3xx 重定向响应。

- 参数 `status`：状态码。
- 返回：3xx 返回 true。
#### `HttpStatus::IsClientError`（方法）

```cpp
static bool IsClientError(UInt16 status) noexcept
```

判断是否为 4xx 客户端错误。

- 参数 `status`：状态码。
- 返回：4xx 返回 true。
#### `HttpStatus::IsServerError`（方法）

```cpp
static bool IsServerError(UInt16 status) noexcept
```

判断是否为 5xx 服务端错误。

- 参数 `status`：状态码。
- 返回：5xx 返回 true。
#### `HttpStatus::IsError`（方法）

```cpp
static bool IsError(UInt16 status) noexcept
```

判断是否为错误响应（4xx 或 5xx）。

- 参数 `status`：状态码。
- 返回：4xx 或 5xx 返回 true。
#### `HttpStatus::TryParseCode`（方法）

```cpp
static bool TryParseCode(StringView text, UInt16& status) noexcept
```

把严格三位数字文本解析为状态码。

- 参数 `text`：输入文本，必须恰好三个 ASCII 数字。
- 参数 `status`：成功时写入状态码。
- 返回：解析成功返回 true；长度不符或含非数字返回 false。
#### `Ipv4Parse`（类型）

```cpp
class Ipv4Parse final {
```

IPv4 文本地址解析与格式化工具。

#### `Ipv4Parse::Ipv4Parse`（方法）

```cpp
Ipv4Parse()
```

静态类，禁止实例化。

#### `Ipv4Parse::Parse`（方法）

```cpp
static bool Parse(StringView text, UInt32& address) noexcept
```

解析严格点分十进制 IPv4 地址。

- 参数 `text`：形如 "192.168.0.1" 的文本。
- 参数 `address`：成功时写入主机序 UInt32（高字节为第一段），失败保持不变。
- 返回：恰好 4 段且每段 0..255、无前导零（单个 0 除外）、无空白返回 true。
#### `Ipv4Parse::IsValid`（方法）

```cpp
static bool IsValid(StringView text) noexcept
```

检查文本是否为合法严格 IPv4 地址。

- 参数 `text`：待检查文本。
- 返回：合法返回 true。
#### `Ipv4Parse::Format`（方法）

```cpp
static String Format(UInt32 address)
```

把主机序 UInt32 地址格式化为点分十进制。

- 参数 `address`：高字节为第 1 段的 32 位地址。
- 返回：点分十进制文本，无多余前导零。
#### `Ipv4Parse::AppendNormalized`（方法）

```cpp
static bool AppendNormalized(StringView text, String& output)
```

把点分十进制文本追加到目标字符串（先校验，失败不改目标）。

- 参数 `text`：IPv4 文本。
- 参数 `output`：追加目标。
- 返回：合法并追加成功返回 true。
#### `Ipv6Text`（类型）

```cpp
class Ipv6Text final {
```

IPv6 文本解析与前缀比较工具。

#### `Ipv6Text::Ipv6Text`（方法）

```cpp
Ipv6Text()
```

静态类，禁止实例化。

#### `Ipv6Text::Parse`（方法）

```cpp
static bool Parse(StringView text, UInt8* output) noexcept
```

把 IPv6 文本解析为 16 字节大端地址。

- 参数 `text`：IPv6 文本，支持 :: 压缩与内嵌 IPv4 尾部。
- 参数 `output`：长度至少 16 字节的输出缓冲，失败时保持不变。
- 返回：解析成功返回 true；格式非法返回 false。
#### `Ipv6Text::IsValid`（方法）

```cpp
static bool IsValid(StringView text) noexcept
```

判断文本是否为合法 IPv6 地址。

- 参数 `text`：IPv6 文本。
- 返回：合法返回 true。
#### `Ipv6Text::PrefixEqual`（方法）

```cpp
static bool PrefixEqual(const UInt8* left, const UInt8* right, UInt32 bits) noexcept
```

比较两个 128 位地址的前 bits 位是否相同。

- 参数 `left`：左地址 16 字节。
- 参数 `right`：右地址 16 字节。
- 参数 `bits`：比较的前缀位数，超过 128 按 128 处理。
- 返回：前缀相同返回 true；空指针返回 false。
#### `MediaType`（类型）

```cpp
class MediaType final {
```

媒体类型（type/subtype; name=value）解析工具。

#### `MediaType::MediaType`（方法）

```cpp
MediaType()
```

静态类，禁止实例化。

#### `MediaType::Parse`（方法）

```cpp
static bool Parse(StringView text, String& type, String& subtype)
```

解析媒体类型主类型与子类型（小写归一）。

- 参数 `text`：Content-Type 文本。
- 参数 `type`：输出主类型（小写）；失败时为空。
- 参数 `subtype`：输出子类型（小写）；失败时为空。
- 返回：含合法 token/token 返回 true。
#### `MediaType::Parameter`（方法）

```cpp
static bool Parameter(StringView text, StringView name, String& value)
```

提取指定参数值（参数名大小写不敏感，引用值反转义）。

- 参数 `text`：Content-Type 文本。
- 参数 `name`：参数名。
- 参数 `value`：输出参数值；未找到时为空。
- 返回：找到合法参数返回 true。
#### `PortRange`（类型）

```cpp
class PortRange final {
```

端口范围列表校验与成员判定（逗号分隔，支持 a-b 区间）。

#### `PortRange::PortRange`（方法）

```cpp
PortRange()
```

静态类，禁止实例化。

#### `PortRange::Contains`（方法）

```cpp
static bool Contains(StringView spec, UInt16 port) noexcept
```

判断端口是否落在列表任一范围内。

- 参数 `spec`：端口范围列表，例如 "80,443,8000-8080"。
- 参数 `port`：待判定端口。
- 返回：规范合法且命中返回 true；规范非法返回 false。
#### `PortRange::IsValid`（方法）

```cpp
static bool IsValid(StringView spec, SizeType* rangeCount = nullptr) noexcept
```

校验端口范围列表语法。

- 参数 `spec`：端口范围列表。
- 参数 `rangeCount`：可选输出：范围段数量。
- 返回：至少一段且全部合法返回 true。
#### `PortRange::CoveredCount`（方法）

```cpp
static SizeType CoveredCount(StringView spec) noexcept
```

统计实际覆盖的端口数量（重叠区间会重复计数）。

- 参数 `spec`：端口范围列表。
- 返回：各段长度之和；非法返回 0。
#### `PortRange::ParseRange`（方法）

```cpp
static bool ParseRange(StringView token, UInt16& low, UInt16& high) noexcept
```

解析单个范围段 "a" 或 "a-b"。

- 参数 `token`：范围段（允许两侧 ASCII 空白）。
- 参数 `low`：输出下界。
- 参数 `high`：输出上界。
- 返回：格式合法且 low <= high 返回 true。
#### `QueryStringOps`（类型）

```cpp
class QueryStringOps final {
```

URL 查询串键值遍历与百分号解码工具。

#### `QueryStringOps::QueryStringOps`（方法）

```cpp
QueryStringOps()
```

静态类，禁止实例化。

#### `QueryStringOps::NextPair`（方法）

```cpp
static bool NextPair(StringView query, SizeType& offset, StringView& key, StringView& value) noexcept
```

读取下一个查询键值对。

- 参数 `query`：查询串（可含前导 ?）。
- 参数 `offset`：读写字节偏移，首次传入 0。
- 参数 `key`：输出等号前的原始键视图。
- 参数 `value`：输出等号后的原始值视图；无等号时为空。
- 返回：读到键值对返回 true；结束时返回 false。
#### `QueryStringOps::CountPairs`（方法）

```cpp
static SizeType CountPairs(StringView query) noexcept
```

统计查询串中非空键值对数量。

- 参数 `query`：查询串。
- 返回：键值对个数。
#### `QueryStringOps::Find`（方法）

```cpp
static bool Find(StringView query, StringView wantedKey, StringView& value) noexcept
```

按键查找第一个匹配的原始值视图。

- 参数 `query`：查询串。
- 参数 `wantedKey`：要查找的完整键（未解码）。
- 参数 `value`：找到时写入原始值视图。
- 返回：找到返回 true；否则返回 false 且不改 value。
#### `QueryStringOps::PercentDecode`（方法）

```cpp
static bool PercentDecode(StringView input, bool plusAsSpace, String& output)
```

对单个组件做百分号解码。

- 参数 `input`：原始组件视图。
- 参数 `plusAsSpace`：是否把 '+' 解码为空格。
- 参数 `output`：输出字符串，先清空后写入；非法输入保持不变。
- 返回：解码成功返回 true；存在不完整或非法 % 转义返回 false。
#### `StatusLine`（类型）

```cpp
class StatusLine final {
```

HTTP 状态行解析与生成工具。

#### `StatusLine::StatusLine`（方法）

```cpp
StatusLine()
```

静态类，禁止实例化。

#### `StatusLine::IsHttpVersion`（方法）

```cpp
static bool IsHttpVersion(StringView version) noexcept
```

判断文本是否符合 HTTP/主.次 版本格式。

- 参数 `version`：版本视图。
- 返回：符合返回 true。
#### `StatusLine::Parse`（方法）

```cpp
static bool Parse(StringView line, StringView& version, UInt16& status, StringView& reason) noexcept
```

解析 HTTP 状态行。

- 参数 `line`：状态行文本（不含末尾 CRLF）。
- 参数 `version`：成功时写入版本视图。
- 参数 `status`：成功时写入三位状态码。
- 参数 `reason`：成功时写入原因短语视图，可为空。
- 返回：格式合法返回 true；否则返回 false 且不改输出。
#### `StatusLine::Build`（方法）

```cpp
static SizeType Build(StringView version, UInt16 status, StringView reason, String& output)
```

生成 HTTP 状态行。

- 参数 `version`：版本文本，如 "HTTP/1.1"。
- 参数 `status`：三位状态码。
- 参数 `reason`：原因短语，可为空。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `UrlCodec`（类型）

```cpp
class UrlCodec final {
```

URL 百分号编解码器。

#### `UrlCodec::UrlCodec`（方法）

```cpp
UrlCodec()
```

静态类，禁止实例化。

#### `UrlCodec::SafeTable`（方法）

```cpp
static const UInt8* SafeTable() noexcept
```

返回 256 项安全字节位图（unreserved 字符置 1）。

- 返回：只读表指针。
#### `UrlCodec::Encode`（方法）

```cpp
static String Encode(StringView text, bool spaceAsPlus = false, bool keepSlash = false)
```

执行百分号编码。

- 参数 `text`：原始文本。
- 参数 `spaceAsPlus`：true 时空格编码为 '+'（application/x-www-form-urlencoded）。
- 参数 `keepSlash`：true 时保留 '/' 不编码（路径整体编码）。
- 返回：编码后的文本。
#### `UrlCodec::AppendEncoded`（方法）

```cpp
static void AppendEncoded(StringView text, String& output, bool spaceAsPlus = false, bool keepSlash = false)
```

把百分号编码结果追加到目标字符串。

- 参数 `text`：原始文本。
- 参数 `output`：追加目标。
- 参数 `spaceAsPlus`：空格是否编码为 '+'。
- 参数 `keepSlash`：是否保留 '/'。
#### `UrlCodec::DecodeInto`（方法）

```cpp
static bool DecodeInto(StringView text, String& output, bool plusAsSpace = false)
```

解码百分号编码文本到目标（失败时目标保持不变）。

- 参数 `text`：编码文本。
- 参数 `output`：追加目标。
- 参数 `plusAsSpace`：true 时 '+' 还原为空格。
- 返回：全部 % 后均为两个十六进制字符返回 true，否则 false 且不追加。
#### `UrlCodec::DecodeOrEmpty`（方法）

```cpp
static String DecodeOrEmpty(StringView text, bool plusAsSpace = false)
```

解码百分号编码文本；失败返回空串。

- 参数 `text`：编码文本。
- 参数 `plusAsSpace`：'+' 是否还原为空格。
- 返回：解码结果。
#### `UrlPathJoin`（类型）

```cpp
class UrlPathJoin final {
```

URL 路径拼接与点段（. / ..）消除。

#### `UrlPathJoin::UrlPathJoin`（方法）

```cpp
UrlPathJoin()
```

静态类，禁止实例化。

#### `UrlPathJoin::RemoveDotSegments`（方法）

```cpp
static SizeType RemoveDotSegments(StringView path, String& output)
```

消除路径中的 "." 与 ".." 段并规范斜杠。

- 参数 `path`：输入路径。
- 参数 `output`：输出路径（先清空）。
- 返回：输出字节数。
#### `UrlPathJoin::Resolve`（方法）

```cpp
static SizeType Resolve(StringView basePath, StringView reference, String& output)
```

按相对引用解析路径（忽略引用的查询串与片段）。

- 参数 `basePath`：基础路径（目录或文件路径）。
- 参数 `reference`：相对/绝对路径引用。
- 参数 `output`：解析结果（先清空）。
- 返回：输出字节数。
#### `HttpDateTime`（类型）

```cpp
struct HttpDateTime {
```

HTTP 日期（RFC 7231 IMF-fixdate）的定长解析。

- 说明：格式固定为 "Sun, 06 Nov 1994 08:49:37 GMT"，因此按位置取字段， 不做分词、不分配；月份走 12 项名称表，数字字段做范围校验。
#### `HttpDateTime::Year`（字段）

```cpp
Int32 Year
```

年（如 1994）。

#### `HttpDateTime::Month`（字段）

```cpp
Int32 Month
```

月（1-12）。

#### `HttpDateTime::Day`（字段）

```cpp
Int32 Day
```

日（1-31）。

#### `HttpDateTime::Hour`（字段）

```cpp
Int32 Hour
```

时（0-23）。

#### `HttpDateTime::Minute`（字段）

```cpp
Int32 Minute
```

分（0-59）。

#### `HttpDateTime::Second`（字段）

```cpp
Int32 Second
```

秒（0-60，允许闰秒）。

#### `HttpDateParse`（类型）

```cpp
class HttpDateParse final {
```

HTTP 日期解析器。

#### `HttpDateParse::HttpDateParse`（方法）

```cpp
HttpDateParse()
```

静态类，禁止实例化。

#### `HttpDateParse::Parse`（方法）

```cpp
static bool Parse(StringView text, HttpDateTime& value)
```

解析 IMF-fixdate。

- 参数 `text`：日期文本（29 字节）。
- 参数 `value`：输出时间。
- 返回：格式与取值合法返回 true。
#### `HttpDateParse::LooksLikeDate`（方法）

```cpp
static bool LooksLikeDate(StringView text) noexcept
```

判断文本是否像 HTTP 日期。

- 参数 `text`：日期文本。
- 返回：格式匹配返回 true。
## ASL/Net/NetworkAddressing.h

#### `MacAddressBits`（类型）

```cpp
class MacAddressBits final {
```

MAC 地址位级视图。

#### `MacAddressBits::MacAddressBits`（方法）

```cpp
explicit MacAddressBits(const UInt8* bytes)
```

从 6 字节构造。

- 参数 `bytes`：字节数组。
#### `MacAddressBits::MacAddressBits`（方法）

```cpp
MacAddressBits()
```

默认构造（全零）。

#### `MacAddressBits::Parse`（方法）

```cpp
bool Parse(StringView text)
```

解析字符串（忽略 : - . 分隔符）。

- 参数 `text`：文本。
- 返回：成功返回 true。
#### `MacAddressBits::ToColonString`（方法）

```cpp
String ToColonString() const
```

冒号格式（小写）。

#### `MacAddressBits::ToDashString`（方法）

```cpp
String ToDashString() const
```

连字符格式（小写）。

#### `MacAddressBits::ToUInt64`（方法）

```cpp
UInt64 ToUInt64() const noexcept
```

48 位数值。

#### `MacAddressBits::IsMulticast`（方法）

```cpp
bool IsMulticast() const noexcept
```

是否多播（首字节 bit0）。

#### `MacAddressBits::IsLocallyAdministered`（方法）

```cpp
bool IsLocallyAdministered() const noexcept
```

是否本地管理（首字节 bit1）。

#### `MacAddressBits::Valid`（方法）

```cpp
bool Valid() const noexcept
```

是否有效。

#### `CidrBlock`（类型）

```cpp
class CidrBlock final {
```

CIDR 网段。

#### `CidrBlock::CidrBlock`（方法）

```cpp
CidrBlock()
```

构造空网段。

#### `CidrBlock::Parse`（方法）

```cpp
bool Parse(StringView text)
```

解析 CIDR 文本。

- 参数 `text`：如 "192.168.1.0/24"。
- 返回：成功返回 true。
#### `CidrBlock::Valid`（方法）

```cpp
bool Valid() const noexcept
```

是否解析成功。

#### `CidrBlock::Network`（方法）

```cpp
UInt32 Network() const noexcept
```

网络地址。

#### `CidrBlock::Prefix`（方法）

```cpp
UInt32 Prefix() const noexcept
```

前缀长度。

#### `CidrBlock::Mask`（方法）

```cpp
UInt32 Mask() const noexcept
```

掩码。

#### `CidrBlock::Broadcast`（方法）

```cpp
UInt32 Broadcast() const noexcept
```

广播地址。

#### `CidrBlock::HostCount`（方法）

```cpp
Int64 HostCount() const noexcept
```

可用主机数。

#### `CidrBlock::Contains`（方法）

```cpp
bool Contains(UInt32 ip) const noexcept
```

判断 IP 是否属于本网段。

- 参数 `ip`：主机序 IP。
- 返回：属于返回 true。
## ASL/Net/NetworkByteOrder.h

#### `NetworkByteOrder`（类型）

```cpp
class NetworkByteOrder final {
```

网络字节序批量读写工具。

#### `NetworkByteOrder::NetworkByteOrder`（方法）

```cpp
NetworkByteOrder()
```

静态工具类，禁止实例化。

#### `NetworkByteOrder::Read16`（方法）

```cpp
static UInt16 Read16(const UInt8* data) noexcept
```

按大端网络字节序读取 16 位无符号整数。

- 参数 `data`：2 字节缓冲。
- 返回：主机序 16 位值。
#### `NetworkByteOrder::Read32`（方法）

```cpp
static UInt32 Read32(const UInt8* data) noexcept
```

按大端网络字节序读取 32 位无符号整数。

- 参数 `data`：4 字节缓冲。
- 返回：主机序 32 位值。
#### `NetworkByteOrder::Read64`（方法）

```cpp
static UInt64 Read64(const UInt8* data) noexcept
```

按大端网络字节序读取 64 位无符号整数。

- 参数 `data`：8 字节缓冲。
- 返回：主机序 64 位值。
#### `NetworkByteOrder::Write16`（方法）

```cpp
static void Write16(UInt8* data, UInt16 value) noexcept
```

按大端网络字节序写入 16 位整数。

- 参数 `data`：输出 2 字节缓冲。
- 参数 `value`：主机序数值。
- 返回：无返回值。
#### `NetworkByteOrder::Write32`（方法）

```cpp
static void Write32(UInt8* data, UInt32 value) noexcept
```

按大端网络字节序写入 32 位整数。

- 参数 `data`：输出 4 字节缓冲。
- 参数 `value`：主机序数值。
- 返回：无返回值。
## ASL/Net/NetworkProtocols.h

#### `RttEstimator`（类型）

```cpp
class RttEstimator final {
```

RTT 估计器。

#### `RttEstimator::RttEstimator`（方法）

```cpp
RttEstimator()
```

构造空估计器。

#### `RttEstimator::AddSample`（方法）

```cpp
void AddSample(Int64 sample)
```

输入一个 RTT 样本（毫秒）。

- 参数 `sample`：样本。
#### `RttEstimator::Srtt`（方法）

```cpp
Int64 Srtt() const noexcept
```

平滑 RTT。

#### `RttEstimator::Rttvar`（方法）

```cpp
Int64 Rttvar() const noexcept
```

RTT 偏差。

#### `RttEstimator::HasSample`（方法）

```cpp
bool HasSample() const noexcept
```

是否有样本。

#### `RttEstimator::RetransmissionTimeout`（方法）

```cpp
Int64 RetransmissionTimeout() const noexcept
```

重传超时（SRTT + 4·RTTVAR）。

- 返回：RTO 毫秒；无样本返回 0。
#### `CongestionControlAimd`（类型）

```cpp
class CongestionControlAimd final {
```

AIMD 拥塞控制器。

#### `CongestionControlAimd::CongestionControlAimd`（方法）

```cpp
CongestionControlAimd(Int64 initialWindow = 1, Int64 initialThreshold = 16) : congestionWindow_(initialWindow < 1 ? 1 : initialWindow) , slowStartThreshold_(initialThreshold < 2 ? 2 : initialThreshold)
```

构造控制器。

- 参数 `initialWindow`：初始窗口。
- 参数 `initialThreshold`：初始阈值。
#### `CongestionControlAimd::OnAck`（方法）

```cpp
Int64 OnAck()
```

收到一个 ACK。

- 返回：更新后的 cwnd。
#### `CongestionControlAimd::OnLoss`（方法）

```cpp
Int64 OnLoss()
```

检测到丢包（超时）。

- 返回：更新后的 cwnd。
#### `CongestionControlAimd::CongestionWindow`（方法）

```cpp
Int64 CongestionWindow() const noexcept
```

当前窗口。

#### `CongestionControlAimd::SlowStartThreshold`（方法）

```cpp
Int64 SlowStartThreshold() const noexcept
```

当前阈值。

#### `CongestionControlAimd::InSlowStart`（方法）

```cpp
bool InSlowStart() const noexcept
```

是否处于慢启动。

#### `TokenBucket`（类型）

```cpp
class TokenBucket final {
```

令牌桶限流器。

#### `TokenBucket::TokenBucket`（方法）

```cpp
TokenBucket(Int64 capacity, Int64 ratePerSecond) : capacity_(capacity < 1 ? 1 : capacity) , ratePerSecond_(ratePerSecond) , tokensMilli_((capacity < 1 ? 1 : capacity) * 1000)
```

构造令牌桶（初始满桶）。

- 参数 `capacity`：容量。
- 参数 `ratePerSecond`：每秒补充。
#### `TokenBucket::TryAcquire`（方法）

```cpp
bool TryAcquire(Int64 nowMilliseconds, Int64 cost = 1)
```

尝试取令牌。

- 参数 `nowMilliseconds`：当前时间。
- 参数 `cost`：消耗令牌数。
- 返回：允许返回 true。
#### `TokenBucket::Tokens`（方法）

```cpp
Int64 Tokens() const noexcept
```

当前可用令牌（向下取整）。

#### `SlidingWindowLimiter`（类型）

```cpp
class SlidingWindowLimiter final {
```

滑动窗口限流器。

#### `SlidingWindowLimiter::SlidingWindowLimiter`（方法）

```cpp
SlidingWindowLimiter(Int64 windowMilliseconds, SizeType limit) : windowMilliseconds_(windowMilliseconds < 1 ? 1 : windowMilliseconds) , limit_(limit < 1 ? 1 : limit)
```

构造限流器。

- 参数 `windowMilliseconds`：窗口长度。
- 参数 `limit`：上限。
#### `SlidingWindowLimiter::TryAcquire`（方法）

```cpp
bool TryAcquire(Int64 nowMilliseconds)
```

尝试通过。

- 参数 `nowMilliseconds`：当前时间。
- 返回：允许返回 true。
#### `SlidingWindowLimiter::Count`（方法）

```cpp
SizeType Count() const noexcept
```

窗口内事件数。

#### `ExponentialBackoff`（类型）

```cpp
class ExponentialBackoff final {
```

指数退避。

#### `ExponentialBackoff::ExponentialBackoff`（方法）

```cpp
ExponentialBackoff(Int64 baseMilliseconds, Int64 capMilliseconds) : baseMilliseconds_(baseMilliseconds < 1 ? 1 : baseMilliseconds) , capMilliseconds_(capMilliseconds < 1 ? 1 : capMilliseconds)
```

构造退避器。

- 参数 `baseMilliseconds`：基准。
- 参数 `capMilliseconds`：上限。
#### `ExponentialBackoff::DelayFor`（方法）

```cpp
Int64 DelayFor(Int32 attempt) const noexcept
```

第 attempt 次重试的延迟（attempt 从 0 起）。

- 参数 `attempt`：重试序号。
- 返回：延迟毫秒。
#### `WebSocketFrame`（类型）

```cpp
struct WebSocketFrame {
```

解码后的 WebSocket 帧。

#### `WebSocketFrame::Fin`（字段）

```cpp
bool Fin = false
```

FIN 标志。

#### `WebSocketFrame::Opcode`（字段）

```cpp
UInt8 Opcode
```

操作码。

#### `WebSocketFrame::Payload`（字段）

```cpp
std::vector<UInt8> Payload
```

载荷。

#### `WebSocketFrameCodec`（类型）

```cpp
class WebSocketFrameCodec final {
```

WebSocket 帧编解码（客户端掩码帧）。

#### `WebSocketFrameCodec::WebSocketFrameCodec`（方法）

```cpp
WebSocketFrameCodec()
```

构造 `WebSocketFrameCodec`：按参数初始化实例。

#### `WebSocketFrameCodec::Encode`（方法）

```cpp
static std::vector<UInt8> Encode(bool fin, UInt8 opcode, const std::vector<UInt8>& payload, const UInt8* mask = DefaultMask)
```

把载荷编码为带掩码的客户端帧。

- 参数 `fin`：FIN 标志。
- 参数 `opcode`：操作码。
- 参数 `payload`：载荷。
- 参数 `mask`：4 字节掩码键。
- 返回：完整帧字节。
#### `WebSocketFrameCodec::Decode`（方法）

```cpp
static bool Decode(const std::vector<UInt8>& frame, WebSocketFrame& output)
```

解析带掩码的客户端帧。

- 参数 `frame`：完整帧字节。
- 参数 `output`：解码结果。
- 返回：帧合法返回 true。
#### `IcmpEcho`（类型）

```cpp
struct IcmpEcho final {
```

ICMP 回显报文。

#### `IcmpEcho::Reply`（字段）

```cpp
bool Reply = false
```

是否应答（Type 0）。

#### `IcmpEcho::Identifier`（字段）

```cpp
UInt16 Identifier
```

标识符。

#### `IcmpEcho::Sequence`（字段）

```cpp
UInt16 Sequence
```

序号。

#### `IcmpEcho::Data`（字段）

```cpp
std::vector<UInt8> Data
```

数据部分。

#### `IcmpCodec`（类型）

```cpp
class IcmpCodec final {
```

ICMPv4 回显编解码与校验和。

#### `IcmpCodec::EchoHeaderSize`（字段）

```cpp
static constexpr SizeType EchoHeaderSize = 8
```

回显头长度。

#### `IcmpCodec::IcmpCodec`（方法）

```cpp
IcmpCodec()
```

构造 `IcmpCodec`：按参数初始化实例。

#### `IcmpCodec::ComputeChecksum`（方法）

```cpp
static UInt16 ComputeChecksum(const UInt8* data, SizeType size) noexcept
```

计算 16 位反码校验和。

- 参数 `data`：报文字节（校验和字段应为零或已填入）。
- 参数 `size`：字节数。
- 返回：网络字节序的校验和。
#### `IcmpCodec::VerifyChecksum`（方法）

```cpp
static bool VerifyChecksum(const UInt8* data, SizeType size) noexcept
```

校验报文（含校验和字段）。

- 参数 `data`：完整报文。
- 参数 `size`：字节数。
- 返回：校验和正确时返回 true。
#### `IcmpCodec::BuildEcho`（方法）

```cpp
static bool BuildEcho(bool reply, UInt16 identifier, UInt16 sequence, const std::vector<UInt8>& data, std::vector<UInt8>& output)
```

构造回显请求或应答。

- 参数 `reply`：true 生成应答（Type 0），false 生成请求。
- 参数 `identifier`：标识符。
- 参数 `sequence`：序号。
- 参数 `data`：数据部分。
- 参数 `output`：输出报文（覆盖旧内容）。
- 返回：数据长度不导致总长溢出时返回 true。
#### `IcmpCodec::ParseEcho`（方法）

```cpp
static bool ParseEcho(const UInt8* data, SizeType size, IcmpEcho& echo)
```

解析回显报文。

- 参数 `data`：报文起始地址。
- 参数 `size`：字节数。
- 参数 `echo`：输出；失败时保持原值。
- 返回：类型、长度与校验和均合法时返回 true。
#### `Pop3Response`（类型）

```cpp
struct Pop3Response final {
```

POP3 响应。

#### `Pop3Response::Ok`（字段）

```cpp
bool Ok = false
```

是否 +OK。

#### `Pop3Response::Status`（字段）

```cpp
std::string Status
```

状态行 +OK/-ERR 之后的文本。

#### `Pop3Response::Lines`（字段）

```cpp
std::vector<std::string> Lines
```

多行正文（已还原 dot-stuffing；单行响应为空）。

#### `Pop3Parser`（类型）

```cpp
class Pop3Parser final {
```

POP3 响应解析器。

#### `Pop3Parser::MaximumSize`（字段）

```cpp
static constexpr SizeType MaximumSize = 1u << 20
```

单条响应最大字节数。

#### `Pop3Parser::Pop3Parser`（方法）

```cpp
Pop3Parser()
```

构造 `Pop3Parser`：按参数初始化实例。

#### `Pop3Parser::ParseLine`（方法）

```cpp
static bool ParseLine(const UInt8* data, SizeType size, Pop3Response& response, SizeType& consumed)
```

解析单行响应。

#### `Pop3Parser::ParseMultiLine`（方法）

```cpp
static bool ParseMultiLine(const UInt8* data, SizeType size, Pop3Response& response, SizeType& consumed)
```

解析多行响应（+OK + 正文 + 单独的 .）。

#### `Pop3Parser::ParseLine`（方法）

```cpp
static bool ParseLine(const std::vector<UInt8>& bytes, Pop3Response& response, SizeType& consumed)
```

vector 版本。

#### `Pop3Parser::ParseMultiLine`（方法）

```cpp
static bool ParseMultiLine( const std::vector<UInt8>& bytes, Pop3Response& response, SizeType& consumed)
```

vector 版本。

## ASL/Net/NtpPacket.h

#### `NtpTimestamp`（类型）

```cpp
struct NtpTimestamp final {
```

NTP 短格式时间戳（32 位秒 + 32 位小数）。

#### `NtpTimestamp::Seconds`（字段）

```cpp
UInt32 Seconds
```

自 1900-01-01 起的秒数。

#### `NtpTimestamp::Fraction`（字段）

```cpp
UInt32 Fraction
```

秒的小数部分，单位 2^-32 秒。

#### `NtpTimestamp::IsZero`（方法）

```cpp
bool IsZero() const noexcept
```

是否为「未定义」时间戳（全零）。

- 返回：秒与小数均为零时返回 true。
#### `NtpPacket`（类型）

```cpp
class NtpPacket final {
```

NTP 报文。

#### `NtpPacket::Size`（字段）

```cpp
static constexpr SizeType Size = 48
```

报文固定长度（字节）。

#### `NtpPacket::UnixEpochOffset`（字段）

```cpp
static constexpr UInt32 UnixEpochOffset = 2208988800u
```

NTP 纪元与 Unix 纪元之差（秒）。

#### `NtpPacket::LeapIndicator`（字段）

```cpp
UInt8 LeapIndicator
```

闰秒指示（0..3）。

#### `NtpPacket::Version`（字段）

```cpp
UInt8 Version = 4
```

协议版本（1..4）。

#### `NtpPacket::Mode`（字段）

```cpp
UInt8 Mode = 3
```

模式（1..6，3 为客户端）。

#### `NtpPacket::Stratum`（字段）

```cpp
UInt8 Stratum
```

层级（0 未同步，1 一级源）。

#### `NtpPacket::Poll`（字段）

```cpp
Int8 Poll
```

轮询间隔指数（有符号）。

#### `NtpPacket::Precision`（字段）

```cpp
Int8 Precision
```

时钟精度指数（有符号）。

#### `NtpPacket::RootDelayRaw`（字段）

```cpp
UInt32 RootDelayRaw
```

根延迟原始值（有符号 16.16 秒）。

#### `NtpPacket::RootDispersionRaw`（字段）

```cpp
UInt32 RootDispersionRaw
```

根离散原始值（无符号 16.16 秒）。

#### `NtpPacket::ReferenceId`（字段）

```cpp
UInt32 ReferenceId
```

参考标识（stratum 0/1 为四字符码，否则为 IPv4）。

#### `NtpPacket::ReferenceTime`（字段）

```cpp
NtpTimestamp ReferenceTime
```

参考时间戳。

#### `NtpPacket::OriginTime`（字段）

```cpp
NtpTimestamp OriginTime
```

发起时间戳（请求到达客户端时）。

#### `NtpPacket::ReceiveTime`（字段）

```cpp
NtpTimestamp ReceiveTime
```

接收时间戳（服务端收到请求时）。

#### `NtpPacket::TransmitTime`（字段）

```cpp
NtpTimestamp TransmitTime
```

发送时间戳（服务端发出响应时）。

#### `NtpPacket::RootDelaySeconds`（方法）

```cpp
double RootDelaySeconds() const noexcept
```

根延迟（秒），按有符号 16.16 解释。

- 返回：可为负的秒数。
#### `NtpPacket::SetRootDelaySeconds`（方法）

```cpp
void SetRootDelaySeconds(double seconds) noexcept
```

设置根延迟（秒），四舍五入到 16.16。

- 参数 `seconds`：秒数；超出 16.16 可表示范围时饱和。
#### `NtpPacket::RootDispersionSeconds`（方法）

```cpp
double RootDispersionSeconds() const noexcept
```

根离散（秒），按无符号 16.16 解释。

- 返回：非负秒数。
#### `NtpPacket::SetRootDispersionSeconds`（方法）

```cpp
void SetRootDispersionSeconds(double seconds) noexcept
```

设置根离散（秒），四舍五入到 16.16。

- 参数 `seconds`：秒数；负数按零处理，超出上限时饱和。
#### `NtpPacket::Parse`（方法）

```cpp
static bool Parse(const UInt8* data, SizeType size, NtpPacket& packet) noexcept
```

解析一个 NTP 报文。

- 参数 `data`：报文起始地址。
- 参数 `size`：可用字节数，至少 48。
- 参数 `packet`：输出；失败时保持原值。
- 返回：版本、模式与长度均合法时返回 true。
#### `NtpPacket::Write`（方法）

```cpp
void Write(UInt8* data) const noexcept
```

写出 48 字节报文。

- 参数 `data`：输出缓冲区，至少 48 字节。
#### `NtpPacket::ToUnixSeconds`（方法）

```cpp
static double ToUnixSeconds(const NtpTimestamp& stamp) noexcept
```

NTP 时间戳转 Unix 秒（双精度）。

- 参数 `stamp`：NTP 时间戳。
- 返回：可为负的 Unix 秒数。
#### `NtpPacket::FromUnixSeconds`（方法）

```cpp
static NtpTimestamp FromUnixSeconds(double seconds) noexcept
```

Unix 秒（双精度）转 NTP 时间戳。

- 参数 `seconds`：Unix 秒数，可为负。
- 返回：按 2^-32 秒四舍五入的时间戳；秒按 32 位回绕。
#### `NtpPacket::FromUnixTime`（方法）

```cpp
static bool FromUnixTime(Int64 seconds, UInt32 nanoseconds, NtpTimestamp& stamp) noexcept
```

Unix 秒 + 纳秒转 NTP 时间戳。

- 参数 `seconds`：Unix 秒数，可为负。
- 参数 `nanoseconds`：0..999999999。
- 参数 `stamp`：输出时间戳。
- 返回：纳秒越界时返回 false。
## ASL/Net/OriginPolicyCheck.h

#### `OriginPolicyCheck`（类型）

```cpp
class OriginPolicyCheck final {
```

Origin 同源判定与 CORS 源匹配工具。

#### `OriginPolicyCheck::OriginPolicyCheck`（方法）

```cpp
OriginPolicyCheck()
```

静态工具类，禁止实例化。

#### `OriginPolicyCheck::SameOrigin`（方法）

```cpp
static bool SameOrigin(StringView a, StringView b) noexcept
```

判断两个 URI 是否同源（scheme、host、port 一致）。

- 参数 `a`：URI A。
- 参数 `b`：URI B。
- 返回：同源返回 true。
#### `OriginPolicyCheck::IsAllowedOrigin`（方法）

```cpp
static bool IsAllowedOrigin(StringView origin, const Collections::List<StringView>& allowed) noexcept
```

判断 Origin 是否命中允许列表（支持通配符星号）。

- 参数 `origin`：请求 Origin 值。
- 参数 `allowed`：允许的源列表。
- 返回：允许返回 true。
#### `OriginPolicyCheck::IsLocalhostOrigin`（方法）

```cpp
static bool IsLocalhostOrigin(StringView origin) noexcept
```

判断 Origin 是否指向本机回环主机。

- 参数 `origin`：Origin 文本。
- 返回：localhost 或 127.0.0.1 返回 true。
#### `OriginPolicyCheck::SchemeOf`（方法）

```cpp
static StringView SchemeOf(StringView origin) noexcept
```

提取 Origin 中的协议名。

- 参数 `origin`：Origin 文本。
- 返回：协议名视图；非法返回空视图。
#### `OriginPolicyCheck::NormalizeOrigin`（方法）

```cpp
static String NormalizeOrigin(StringView uri) noexcept
```

由完整 URI 归一化出 Origin（scheme://host[:port]）。

- 参数 `uri`：完整 URI。
- 返回：Origin 文本；非法返回空串。
## ASL/Net/PacketScanPerfKernels.h

#### `PacketScanPerfKernels`（类型）

```cpp
class PacketScanPerfKernels final {
```

报文头扫描与编码内核。

#### `PacketScanPerfKernels::PacketScanPerfKernels`（方法）

```cpp
PacketScanPerfKernels()
```

静态类，禁止实例化。

#### `PacketScanPerfKernels::PacketScanPerfKernelsFindFirstInSet`（方法）

```cpp
static SizeType PacketScanPerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
```

在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `candidates`：候选字节集合。
- 参数 `count`：候选个数。
- 返回：首个命中下标；未命中返回 length。
#### `PacketScanPerfKernels::PacketScanPerfKernelsCountByte`（方法）

```cpp
static SizeType PacketScanPerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `target`：目标字节。
- 返回：目标字节出现次数。
#### `PacketScanPerfKernels::PacketScanPerfKernelsHash64`（方法）

```cpp
static UInt64 PacketScanPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
## ASL/Net/PortListKernels.h

#### `PortListKernels`（类型）

```cpp
class PortListKernels final {
```

端口列表解析与匹配内核内核。

#### `PortListKernels::PortListKernels`（方法）

```cpp
PortListKernels()
```

静态类，禁止实例化。

#### `PortListKernels::Parse`（方法）

```cpp
static SizeType Parse(StringView text, UInt16* ports, SizeType capacity)
```

解析逗号分隔端口号及区间（如 80,443,8000-8010）。

- 参数 `text`：输入文本。
- 参数 `ports`：输出端口数组。
- 参数 `capacity`：输出容量。
- 返回：展开后端口数，格式或容量非法返回 0。
#### `PortListKernels::Contains`（方法）

```cpp
static bool Contains(const UInt16* ports, SizeType count, UInt16 target) noexcept
```

判断端口列表中是否包含目标端口。

- 参数 `ports`：端口数组。
- 参数 `count`：元素数。
- 参数 `target`：目标端口。
- 返回：包含返回 true。
#### `PortListKernels::Format`（方法）

```cpp
static SizeType Format(const UInt16* ports, SizeType count, String& output)
```

把端口数组格式化为逗号分隔文本。

- 参数 `ports`：端口数组。
- 参数 `count`：元素数。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Net/PortRangeParse.h

#### `PortRangeParse`（类型）

```cpp
class PortRangeParse final {
```

端口与端口范围解析工具。

#### `PortRangeParse::PortRangeParse`（方法）

```cpp
PortRangeParse()
```

静态工具类，禁止实例化。

#### `PortRangeParse::ParsePort`（方法）

```cpp
static bool ParsePort(StringView text, UInt16& port) noexcept
```

解析单个十进制端口号。

- 参数 `text`：端口文本。
- 参数 `port`：输出端口号。
- 返回：合法（0-65535）返回 true。
#### `PortRangeParse::ParseRange`（方法）

```cpp
static bool ParseRange(StringView text, UInt16& low, UInt16& high) noexcept
```

解析单端口或闭区间端口范围。

- 参数 `text`：形如 80 或 8000-8080 的文本。
- 参数 `low`：输出下界。
- 参数 `high`：输出上界。
- 返回：解析且下界不超过上界返回 true。
#### `PortRangeParse::InRange`（方法）

```cpp
static bool InRange(UInt16 port, UInt16 low, UInt16 high) noexcept
```

判断端口是否落在闭区间内。

- 参数 `port`：待判定端口。
- 参数 `low`：下界。
- 参数 `high`：上界。
- 返回：落在区间内返回 true。
#### `PortRangeParse::Overlaps`（方法）

```cpp
static bool Overlaps(UInt16 aLow, UInt16 aHigh, UInt16 bLow, UInt16 bHigh) noexcept
```

判断两个端口范围是否重叠。

- 参数 `aLow`：范围 A 下界。
- 参数 `aHigh`：范围 A 上界。
- 参数 `bLow`：范围 B 下界。
- 参数 `bHigh`：范围 B 上界。
- 返回：存在公共端口返回 true。
#### `PortRangeParse::IsWellKnown`（方法）

```cpp
static bool IsWellKnown(UInt16 port) noexcept
```

判断是否为 0-1023 范围内的知名端口。

- 参数 `port`：端口号。
- 返回：知名端口返回 true。
## ASL/Net/ProxyProtocol.h

#### `ProxyCommand`（类型）

```cpp
enum class ProxyCommand : UInt8 {
```

PROXY 命令。

#### `Local`（枚举值）

```cpp
Local = 0
```

枚举值 `Local`。

#### `Proxy`（枚举值）

```cpp
Proxy = 1
```

枚举值 `Proxy`。

#### `ProxyFamily`（类型）

```cpp
enum class ProxyFamily : UInt8 {
```

v2 地址族/协议字节。

#### `Unspec`（枚举值）

```cpp
Unspec = 0x00
```

枚举值 `Unspec`。

#### `Tcp4`（枚举值）

```cpp
Tcp4 = 0x11
```

枚举值 `Tcp4`。

#### `Udp4`（枚举值）

```cpp
Udp4 = 0x12
```

枚举值 `Udp4`。

#### `Tcp6`（枚举值）

```cpp
Tcp6 = 0x21
```

枚举值 `Tcp6`。

#### `Udp6`（枚举值）

```cpp
Udp6 = 0x22
```

枚举值 `Udp6`。

#### `Unix`（枚举值）

```cpp
Unix = 0x31
```

枚举值 `Unix`。

#### `ProxyAddress`（类型）

```cpp
struct ProxyAddress final {
```

地址块（IPv4 用前 4 字节，IPv6 用全部 16 字节）。

#### `ProxyAddress::SourcePort`（字段）

```cpp
UInt16 SourcePort
```

源端口。

#### `ProxyAddress::DestinationPort`（字段）

```cpp
UInt16 DestinationPort
```

目标端口。

#### `ProxyAddress::SourcePath`（字段）

```cpp
std::string SourcePath
```

UNIX 套接字路径（仅 Unix 族）。

#### `ProxyAddress::DestinationPath`（字段）

```cpp
std::string DestinationPath
```

UNIX 目标路径。

#### `ProxyTlv`（类型）

```cpp
struct ProxyTlv final {
```

v2 TLV。

#### `ProxyTlv::Type`（字段）

```cpp
UInt8 Type
```

类型。

#### `ProxyTlv::Value`（字段）

```cpp
std::vector<UInt8> Value
```

值。

#### `ProxyHeader`（类型）

```cpp
struct ProxyHeader final {
```

PROXY 头。

#### `ProxyHeader::Command`（字段）

```cpp
ProxyCommand Command = ProxyCommand::Proxy
```

LOCAL 表示连接来自本机（地址可忽略）。

#### `ProxyHeader::Family`（字段）

```cpp
ProxyFamily Family = ProxyFamily::Tcp4
```

地址族。

#### `ProxyHeader::Address`（字段）

```cpp
ProxyAddress Address
```

地址与端口。

#### `ProxyHeader::Tlvs`（字段）

```cpp
std::vector<ProxyTlv> Tlvs
```

v2 TLV 列表。

#### `ProxyProtocol`（类型）

```cpp
class ProxyProtocol final {
```

PROXY protocol 编解码。

#### `ProxyProtocol::V1MaximumLength`（字段）

```cpp
static constexpr SizeType V1MaximumLength = 107
```

v1 允许的最大长度。

#### `ProxyProtocol::ProxyProtocol`（方法）

```cpp
ProxyProtocol()
```

构造 `ProxyProtocol`：按参数初始化实例。

#### `ProxyProtocol::BuildV1`（方法）

```cpp
static std::vector<UInt8> BuildV1(const ProxyHeader& header)
```

构造 v1 头（含 CRLF）。非法族/地址返回空。

#### `ProxyProtocol::ParseV1`（方法）

```cpp
static bool ParseV1(const UInt8* data, SizeType size, ProxyHeader& header, SizeType& consumed) noexcept
```

解析 v1；consumed 为到 CRLF（含）的字节数。

#### `ProxyProtocol::BuildV2`（方法）

```cpp
static std::vector<UInt8> BuildV2(const ProxyHeader& header)
```

构造 v2 头（含签名）。

#### `ProxyProtocol::ParseV2`（方法）

```cpp
static bool ParseV2(const UInt8* data, SizeType size, ProxyHeader& header, SizeType& consumed) noexcept
```

解析 v2；consumed 为整条头长度。

#### `ProxyProtocol::HasV2Signature`（方法）

```cpp
static bool HasV2Signature(const UInt8* data, SizeType size) noexcept
```

输入是否以 v2 签名开头。

## ASL/Net/ProxyProtocolV2.h

#### `ProxyProtocolV2`（类型）

```cpp
class ProxyProtocolV2 final {
```

PROXY protocol v2 头解析与构造工具。

#### `ProxyProtocolV2::ProxyProtocolV2`（方法）

```cpp
ProxyProtocolV2()
```

静态工具类，禁止实例化。

#### `ProxyProtocolV2::Signature`（方法）

```cpp
static String Signature() noexcept
```

返回 PROXY protocol v2 固定 12 字节签名。

- 返回：12 字节签名文本。
#### `ProxyProtocolV2::HasSignature`（方法）

```cpp
static bool HasSignature(StringView data) noexcept
```

判断接收缓冲是否以 PROXY v2 签名开头。

- 参数 `data`：接收缓冲。
- 返回：签名匹配返回 true。
#### `ProxyProtocolV2::CommandAndFamily`（方法）

```cpp
static UInt8 CommandAndFamily(StringView data) noexcept
```

读取 v2 头的命令与地址族字节。

- 参数 `data`：至少 16 字节的 v2 头。
- 返回：第 13 字节值；数据不足返回 0。
#### `ProxyProtocolV2::AddressLength`（方法）

```cpp
static UInt16 AddressLength(StringView data) noexcept
```

读取 v2 头声明的地址区长度。

- 参数 `data`：至少 16 字节的 v2 头。
- 返回：地址区字节数；数据不足返回 0。
#### `ProxyProtocolV2::IsComplete`（方法）

```cpp
static bool IsComplete(StringView data) noexcept
```

判断 PROXY v2 头是否完整到达。

- 参数 `data`：接收缓冲。
- 返回：签名与地址区均完整返回 true。
## ASL/Net/ProxyUrlParse.h

#### `ProxyUrlParse`（类型）

```cpp
class ProxyUrlParse final {
```

代理 URL 解析与类型识别工具。

#### `ProxyUrlParse::ProxyUrlParse`（方法）

```cpp
ProxyUrlParse()
```

静态工具类，禁止实例化。

#### `ProxyUrlParse::Parse`（方法）

```cpp
static bool Parse(StringView url, String& scheme, String& host, UInt16& port, String& userinfo) noexcept
```

解析 http/https/socks5/socks5h 代理 URL。

- 参数 `url`：代理 URL。
- 参数 `scheme`：输出协议。
- 参数 `host`：输出代理主机。
- 参数 `port`：输出端口。
- 参数 `userinfo`：输出认证信息。
- 返回：解析成功返回 true。
#### `ProxyUrlParse::IsSocks`（方法）

```cpp
static bool IsSocks(StringView scheme) noexcept
```

判断协议是否为 SOCKS5 代理。

- 参数 `scheme`：协议名。
- 返回：socks5 或 socks5h 返回 true。
#### `ProxyUrlParse::IsHttpProxy`（方法）

```cpp
static bool IsHttpProxy(StringView scheme) noexcept
```

判断协议是否为 HTTP 代理。

- 参数 `scheme`：协议名。
- 返回：http 或 https 返回 true。
#### `ProxyUrlParse::NeedsAuth`（方法）

```cpp
static bool NeedsAuth(StringView userinfo) noexcept
```

判断代理 URL 是否携带认证信息。

- 参数 `userinfo`：用户信息文本。
- 返回：非空返回 true。
#### `ProxyUrlParse::Format`（方法）

```cpp
static String Format(StringView scheme, StringView host, UInt16 port, StringView userinfo) noexcept
```

由组成部分构造代理 URL。

- 参数 `scheme`：协议名。
- 参数 `host`：代理主机。
- 参数 `port`：端口。
- 参数 `userinfo`：可选认证信息。
- 返回：代理 URL 文本。
## ASL/Net/QpackStatic.h

#### `QpackField`（类型）

```cpp
struct QpackField final {
```

一个头部字段。

#### `QpackField::Name`（字段）

```cpp
std::string Name
```

字段名。

#### `QpackField::Value`（字段）

```cpp
std::string Value
```

字段值。

#### `QpackCodec`（类型）

```cpp
class QpackCodec final {
```

QPACK 静态表编解码。

#### `QpackCodec::QpackCodec`（方法）

```cpp
QpackCodec()
```

构造 `QpackCodec`：按参数初始化实例。

#### `QpackCodec::StaticTable`（方法）

```cpp
static const std::vector<QpackField>& StaticTable()
```

静态表。

#### `QpackCodec::Lookup`（方法）

```cpp
static bool Lookup(SizeType index, QpackField& field)
```

按索引取静态表项；越界返回 false。

#### `QpackCodec::Find`（方法）

```cpp
static bool Find(const std::string& name, const std::string& value, SizeType& index) noexcept
```

精确匹配 (name, value)；找到返回 0 起索引。

#### `QpackCodec::FindName`（方法）

```cpp
static bool FindName(const std::string& name, SizeType& index) noexcept
```

只按名字匹配，返回第一个索引。

#### `QpackCodec::EncodeInteger`（方法）

```cpp
static void EncodeInteger(UInt64 value, UInt8 prefixBits, UInt8 firstByteBase, std::vector<UInt8>& output)
```

编码前缀整数（RFC 7541 §5.1）。

#### `QpackCodec::DecodeInteger`（方法）

```cpp
static bool DecodeInteger(const UInt8* data, SizeType size, UInt8 prefixBits, UInt64& value, SizeType& consumed) noexcept
```

解码前缀整数。

#### `QpackCodec::EncodeString`（方法）

```cpp
static void EncodeString(const std::string& value, std::vector<UInt8>& output)
```

编码字符串字面量（H=0）。

#### `QpackCodec::DecodeString`（方法）

```cpp
static bool DecodeString(const UInt8* data, SizeType size, std::string& value, SizeType& consumed) noexcept
```

解码字符串字面量；H=1 或越界失败。

#### `QpackCodec::EncodeField`（方法）

```cpp
static bool EncodeField(const QpackField& field, std::vector<UInt8>& output)
```

编码一个字段行。

#### `QpackCodec::DecodeField`（方法）

```cpp
static bool DecodeField(const UInt8* data, SizeType size, QpackField& field, SizeType& consumed) noexcept
```

解码一个字段行；失败返回 false。

#### `QpackCodec::EncodeFields`（方法）

```cpp
static bool EncodeFields( const std::vector<QpackField>& fields, std::vector<UInt8>& output)
```

编码一组字段行。

#### `QpackCodec::DecodeFields`（方法）

```cpp
static bool DecodeFields(const UInt8* data, SizeType size, std::vector<QpackField>& fields)
```

解码一组字段行（要求全部字节消耗完）。

## ASL/Net/QueryKeyScan.h

#### `QueryKeyScan`（类型）

```cpp
class QueryKeyScan final {
```

查询串中键值的零拷贝定位。

- 说明：按 '&' 切分后逐段比较键，命中后再找 '='； 返回值只是原文偏移，调用方需要时再做百分号解码，避免无谓分配。
#### `QueryKeyScan::QueryKeyScan`（方法）

```cpp
QueryKeyScan()
```

静态类，禁止实例化。

#### `QueryKeyScan::Count`（方法）

```cpp
static SizeType Count(StringView query) noexcept
```

统计键值对个数。

- 参数 `query`：查询串（不含 '?'）。
- 返回：非空段个数。
#### `QueryKeyScan::Find`（方法）

```cpp
static bool Find(StringView query, StringView key, SizeType& valueOffset, SizeType& valueLength) noexcept
```

查找键对应的值位置。

- 参数 `query`：查询串。
- 参数 `key`：键名。
- 参数 `valueOffset`：输出值在原文中的偏移。
- 参数 `valueLength`：输出值长度。
- 返回：命中返回 true（无等号时值长度为 0）。
#### `QueryKeyScan::Contains`（方法）

```cpp
static bool Contains(StringView query, StringView key) noexcept
```

判断键是否存在（值可空）。

- 参数 `query`：查询串。
- 参数 `key`：键名。
- 返回：存在返回 true。
## ASL/Net/QueryStringBuilder.h

#### `QueryStringBuilder`（类型）

```cpp
class QueryStringBuilder final {
```

application/x-www-form-urlencoded 查询串构造器。

#### `QueryStringBuilder::QueryStringBuilder`（方法）

```cpp
QueryStringBuilder()
```

静态类，禁止实例化。

#### `QueryStringBuilder::EncodeComponent`（方法）

```cpp
static SizeType EncodeComponent(StringView input, String& output)
```

对组件执行表单编码（空格转 +，其他非 unreserved 转大写 %XX）。

- 参数 `input`：原始文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `QueryStringBuilder::Append`（方法）

```cpp
static SizeType Append(String& query, StringView key, StringView value)
```

向查询串追加一个键值对（自动补 &）。

- 参数 `query`：目标查询串（不含前导 ?）。
- 参数 `key`：键。
- 参数 `value`：值。
- 返回：追加后的总长度。
#### `QueryStringBuilder::Build`（方法）

```cpp
static SizeType Build(const StringView* keys, const StringView* values, SizeType count, String& output)
```

由键值数组构造带前导 ? 的查询串。

- 参数 `keys`：键数组。
- 参数 `values`：值数组。
- 参数 `count`：对数。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数；空输入返回 0。
## ASL/Net/QuicPacket.h

#### `QuicPacketType`（类型）

```cpp
enum class QuicPacketType : UInt8 {
```

QUIC 长头包类型。

#### `Initial`（枚举值）

```cpp
Initial = 0
```

枚举值 `Initial`。

#### `ZeroRtt`（枚举值）

```cpp
ZeroRtt = 1
```

枚举值 `ZeroRtt`。

#### `Handshake`（枚举值）

```cpp
Handshake = 2
```

枚举值 `Handshake`。

#### `Retry`（枚举值）

```cpp
Retry = 3
```

枚举值 `Retry`。

#### `QuicVarint`（类型）

```cpp
class QuicVarint final {
```

QUIC 变长整数。

#### `QuicVarint::QuicVarint`（方法）

```cpp
QuicVarint()
```

构造 `QuicVarint`：按参数初始化实例。

#### `QuicVarint::EncodedLength`（方法）

```cpp
static SizeType EncodedLength(UInt64 value) noexcept
```

编码所需字节数；超出上限返回 0。

#### `QuicVarint::Encode`（方法）

```cpp
static bool Encode(UInt64 value, std::vector<UInt8>& output)
```

追加编码；超出上限返回 false 且不修改输出。

#### `QuicVarint::Decode`（方法）

```cpp
static bool Decode(const UInt8* data, SizeType size, UInt64& value, SizeType& consumed) noexcept
```

从字节流解码；consumed 为消耗字节数。

#### `QuicVarint::Decode`（方法）

```cpp
static bool Decode(const std::vector<UInt8>& bytes, UInt64& value, SizeType& consumed) noexcept
```

vector 版本。

#### `QuicLongHeader`（类型）

```cpp
struct QuicLongHeader final {
```

QUIC 长头（公共部分）。

#### `QuicLongHeader::Type`（字段）

```cpp
QuicPacketType Type = QuicPacketType::Initial
```

包类型。

#### `QuicLongHeader::Version`（字段）

```cpp
UInt32 Version = 0x00000001
```

版本（v1 = 0x00000001）。

#### `QuicLongHeader::DestinationId`（字段）

```cpp
std::vector<UInt8> DestinationId
```

目标连接 ID（0..20 字节）。

#### `QuicLongHeader::SourceId`（字段）

```cpp
std::vector<UInt8> SourceId
```

源连接 ID（0..20 字节）。

#### `QuicLongHeader::PacketNumberLength`（字段）

```cpp
UInt8 PacketNumberLength = 1
```

包号字节数（1..4；Retry 不使用）。

#### `QuicInitialPacket`（类型）

```cpp
struct QuicInitialPacket final {
```

Initial 包。

#### `QuicInitialPacket::Header`（字段）

```cpp
QuicLongHeader Header
```

长头公共部分。

#### `QuicInitialPacket::Token`（字段）

```cpp
std::vector<UInt8> Token
```

Token。

#### `QuicInitialPacket::PacketNumber`（字段）

```cpp
UInt32 PacketNumber
```

包号。

#### `QuicInitialPacket::PacketNumberLength`（字段）

```cpp
UInt8 PacketNumberLength = 1
```

包号字节数（1..4）。

#### `QuicInitialPacket::Payload`（字段）

```cpp
std::vector<UInt8> Payload
```

载荷。

#### `QuicRetryPacket`（类型）

```cpp
struct QuicRetryPacket final {
```

Retry 包。

#### `QuicRetryPacket::Header`（字段）

```cpp
QuicLongHeader Header
```

长头公共部分（Type 应为 Retry）。

#### `QuicRetryPacket::Token`（字段）

```cpp
std::vector<UInt8> Token
```

Retry Token。

#### `QuicShortHeader`（类型）

```cpp
struct QuicShortHeader final {
```

短头（不含载荷；载荷紧随包号）。

#### `QuicShortHeader::Spin`（字段）

```cpp
bool Spin = false
```

Spin 位。

#### `QuicShortHeader::Reserved`（字段）

```cpp
UInt8 Reserved
```

保留位（2 位，发送时置 0）。

#### `QuicShortHeader::KeyPhase`（字段）

```cpp
bool KeyPhase = false
```

Key Phase 位。

#### `QuicShortHeader::PacketNumberLength`（字段）

```cpp
UInt8 PacketNumberLength = 1
```

包号字节数（1..4）。

#### `QuicShortHeader::DestinationId`（字段）

```cpp
std::vector<UInt8> DestinationId
```

目标连接 ID（长度由调用方/连接状态决定）。

#### `QuicPacketCodec`（类型）

```cpp
class QuicPacketCodec final {
```

QUIC 报文编解码器。

#### `QuicPacketCodec::QuicPacketCodec`（方法）

```cpp
QuicPacketCodec()
```

构造 `QuicPacketCodec`：按参数初始化实例。

#### `QuicPacketCodec::BuildLongHeader`（方法）

```cpp
static std::vector<UInt8> BuildLongHeader( const QuicLongHeader& header)
```

构造长头公共部分。

#### `QuicPacketCodec::ParseLongHeader`（方法）

```cpp
static bool ParseLongHeader(const UInt8* data, SizeType size, QuicLongHeader& header, SizeType& consumed) noexcept
```

解析长头公共部分。

#### `QuicPacketCodec::BuildInitial`（方法）

```cpp
static std::vector<UInt8> BuildInitial( const QuicInitialPacket& packet)
```

构造 Initial 包。

#### `QuicPacketCodec::ParseInitial`（方法）

```cpp
static bool ParseInitial(const UInt8* data, SizeType size, QuicInitialPacket& packet, SizeType& consumed) noexcept
```

解析 Initial 包（要求输入恰好一条报文）。

#### `QuicPacketCodec::BuildRetry`（方法）

```cpp
static std::vector<UInt8> BuildRetry( const QuicRetryPacket& packet)
```

构造 Retry 包。

#### `QuicPacketCodec::ParseRetry`（方法）

```cpp
static bool ParseRetry(const UInt8* data, SizeType size, QuicRetryPacket& packet, SizeType& consumed) noexcept
```

解析 Retry 包（要求输入恰好一条报文）。

#### `QuicPacketCodec::BuildShortHeader`（方法）

```cpp
static std::vector<UInt8> BuildShortHeader( const QuicShortHeader& header)
```

构造短头（不含包号与载荷）。

#### `QuicPacketCodec::ParseShortHeader`（方法）

```cpp
static bool ParseShortHeader(const UInt8* data, SizeType size, SizeType dcidLength, QuicShortHeader& header, SizeType& consumed) noexcept
```

解析短头；dcidLength 由连接状态提供。

#### `QuicPacketCodec::EncodePacketNumber`（方法）

```cpp
static std::vector<UInt8> EncodePacketNumber( UInt32 number, UInt8 length)
```

编码包号（1..4 字节，大端）；放不下返回空。

#### `QuicPacketCodec::DecodePacketNumber`（方法）

```cpp
static bool DecodePacketNumber(const UInt8* data, SizeType size, UInt8 length, UInt32& number) noexcept
```

解码包号。

## ASL/Net/RadiusPacket.h

#### `RadiusHeaderSize`（字段）

```cpp
inline constexpr SizeType RadiusHeaderSize = 20
```

RADIUS 报文头长度。

#### `RadiusMaximumSize`（字段）

```cpp
inline constexpr SizeType RadiusMaximumSize = 4096
```

RADIUS 报文最大长度。

#### `RadiusMaximumAttributeValue`（字段）

```cpp
inline constexpr SizeType RadiusMaximumAttributeValue = 253
```

单个属性值最大长度。

#### `RadiusAttribute`（类型）

```cpp
struct RadiusAttribute final {
```

一个 RADIUS 属性。

#### `RadiusAttribute::Type`（字段）

```cpp
UInt8 Type
```

属性类型（1..255）。

#### `RadiusAttribute::Value`（字段）

```cpp
std::vector<UInt8> Value
```

属性值（原样字节）。

#### `RadiusPacket`（类型）

```cpp
struct RadiusPacket final {
```

一个 RADIUS 报文。

#### `RadiusPacket::Code`（字段）

```cpp
UInt8 Code
```

报文代码（1..255）。

#### `RadiusPacket::Identifier`（字段）

```cpp
UInt8 Identifier
```

请求/响应匹配标识。

#### `RadiusPacket::Authenticator`（字段）

```cpp
std::array<UInt8, 16> Authenticator = {}
```

16 字节认证字。

#### `RadiusPacket::Attributes`（字段）

```cpp
std::vector<RadiusAttribute> Attributes
```

属性列表（保持原始顺序）。

#### `RadiusCodec`（类型）

```cpp
class RadiusCodec final {
```

RADIUS 解析与编码。

#### `RadiusCodec::RadiusCodec`（方法）

```cpp
RadiusCodec()
```

构造 `RadiusCodec`：按参数初始化实例。

#### `RadiusCodec::Parse`（方法）

```cpp
static bool Parse(const UInt8* data, SizeType size, RadiusPacket& packet)
```

解析一个 RADIUS 报文。

- 参数 `data`：报文起始地址。
- 参数 `size`：可用字节数。
- 参数 `packet`：输出；失败时保持原值。
- 返回：长度、代码与属性均合法时返回 true。
#### `RadiusCodec::Write`（方法）

```cpp
static bool Write(const RadiusPacket& packet, std::vector<UInt8>& output)
```

编码一个 RADIUS 报文。

- 参数 `packet`：报文内容。
- 参数 `output`：输出字节（覆盖旧内容）。
- 返回：长度与属性合法时返回 true。
#### `RadiusCodec::FindFirst`（方法）

```cpp
static bool FindFirst(const RadiusPacket& packet, UInt8 type, const RadiusAttribute*& attribute)
```

查找第一个指定类型的属性。

- 参数 `packet`：报文。
- 参数 `type`：属性类型。
- 参数 `attribute`：输出指针；未找到时保持原值。
- 返回：找到时返回 true。
#### `RadiusCodec::FindString`（方法）

```cpp
static bool FindString(const RadiusPacket& packet, UInt8 type, std::string& value)
```

读取第一个指定类型的字符串值。

- 参数 `packet`：报文。
- 参数 `type`：属性类型。
- 参数 `value`：输出字符串。
- 返回：找到时返回 true。
#### `RadiusCodec::FindUInt32`（方法）

```cpp
static bool FindUInt32(const RadiusPacket& packet, UInt8 type, UInt32& value)
```

读取第一个指定类型的 32 位整数（大端）。

- 参数 `packet`：报文。
- 参数 `type`：属性类型。
- 参数 `value`：输出整数。
- 返回：找到且值恰好 4 字节时返回 true。
#### `RadiusCodec::AddString`（方法）

```cpp
static bool AddString(RadiusPacket& packet, UInt8 type, const std::string& value)
```

追加一个字符串属性。

- 参数 `packet`：报文。
- 参数 `type`：属性类型（非 0）。
- 参数 `value`：原始字节。
- 返回：类型与长度合法时返回 true。
#### `RadiusCodec::AddUInt32`（方法）

```cpp
static bool AddUInt32(RadiusPacket& packet, UInt8 type, UInt32 value)
```

追加一个 32 位整数属性（大端）。

- 参数 `packet`：报文。
- 参数 `type`：属性类型（非 0）。
- 参数 `value`：整数。
- 返回：类型合法时返回 true。
## ASL/Net/RateLimiterSlidingWindow.h

#### `RateLimiterSlidingWindow`（类型）

```cpp
class RateLimiterSlidingWindow final {
```

滑动窗口计数器工具。

#### `RateLimiterSlidingWindow::RateLimiterSlidingWindow`（方法）

```cpp
RateLimiterSlidingWindow()
```

静态工具类，禁止实例化。

#### `RateLimiterSlidingWindow::ShouldAllow`（方法）

```cpp
static bool ShouldAllow(const Collections::List<Int64>& timestamps, Int64 now, Int64 windowMs, SizeType limit) noexcept
```

按时间窗口内事件数判断是否放行新请求。

- 参数 `timestamps`：窗口内历史事件时间戳（毫秒，升序或乱序）。
- 参数 `now`：当前时间戳。
- 参数 `windowMs`：窗口长度毫秒。
- 参数 `limit`：窗口内最大请求数。
- 返回：未超限返回 true。
#### `RateLimiterSlidingWindow::Prune`（方法）

```cpp
static SizeType Prune(Collections::List<Int64>& timestamps, Int64 now, Int64 windowMs) noexcept
```

移除窗口外的过期时间戳。

- 参数 `timestamps`：时间戳列表。
- 参数 `now`：当前时间戳。
- 参数 `windowMs`：窗口长度毫秒。
- 返回：被移除的条目数。
#### `RateLimiterSlidingWindow::CountActive`（方法）

```cpp
static SizeType CountActive(const Collections::List<Int64>& timestamps, Int64 now, Int64 windowMs) noexcept
```

统计窗口内活跃事件数。

- 参数 `timestamps`：时间戳列表。
- 参数 `now`：当前时间戳。
- 参数 `windowMs`：窗口长度毫秒。
- 返回：活跃事件数量。
#### `RateLimiterSlidingWindow::EarliestExpiry`（方法）

```cpp
static Int64 EarliestExpiry(const Collections::List<Int64>& timestamps, Int64 now, Int64 windowMs) noexcept
```

计算最早一个事件过期的时间戳。

- 参数 `timestamps`：时间戳列表。
- 参数 `now`：当前时间戳。
- 参数 `windowMs`：窗口长度毫秒。
- 返回：过期时间戳；无活跃事件返回 now。
#### `RateLimiterSlidingWindow::IsWindowValid`（方法）

```cpp
static bool IsWindowValid(Int64 windowMs, SizeType limit) noexcept
```

校验窗口参数是否有效。

- 参数 `windowMs`：窗口长度。
- 参数 `limit`：请求上限。
- 返回：窗口为正且上限为正返回 true。
## ASL/Net/RateLimiterTokenBucket.h

#### `RateLimiterTokenBucket`（类型）

```cpp
class RateLimiterTokenBucket final {
```

令牌桶限流器数学工具。

#### `RateLimiterTokenBucket::RateLimiterTokenBucket`（方法）

```cpp
RateLimiterTokenBucket()
```

静态工具类，禁止实例化。

#### `RateLimiterTokenBucket::Refill`（方法）

```cpp
static double Refill(double tokens, Int64 elapsedMs, double ratePerSec, double capacity) noexcept
```

按经过时间补充令牌并钳制到桶容量。

- 参数 `tokens`：当前令牌数。
- 参数 `elapsedMs`：经过毫秒数。
- 参数 `ratePerSec`：每秒补充速率。
- 参数 `capacity`：桶容量。
- 返回：补充后的令牌数。
#### `RateLimiterTokenBucket::TryConsume`（方法）

```cpp
static bool TryConsume(double& tokens, double cost, double capacity) noexcept
```

尝试从桶中扣减令牌。

- 参数 `tokens`：令牌数（充足时原地扣减）。
- 参数 `cost`：本次消耗。
- 参数 `capacity`：桶容量。
- 返回：扣减成功返回 true。
#### `RateLimiterTokenBucket::WaitMs`（方法）

```cpp
static Int64 WaitMs(double tokens, double cost, double ratePerSec) noexcept
```

计算等到可扣减指定令牌数所需毫秒。

- 参数 `tokens`：当前令牌数。
- 参数 `cost`：需要令牌数。
- 参数 `ratePerSec`：补充速率。
- 返回：等待毫秒数；无需等待返回 0。
#### `RateLimiterTokenBucket::BurstAllowance`（方法）

```cpp
static double BurstAllowance(double ratePerSec, double burstSeconds) noexcept
```

按速率与突发时长计算桶容量。

- 参数 `ratePerSec`：持续速率。
- 参数 `burstSeconds`：允许突发秒数。
- 返回：桶容量。
#### `RateLimiterTokenBucket::IsLimited`（方法）

```cpp
static bool IsLimited(double tokens, double cost) noexcept
```

判断当前令牌是否不足以支付成本。

- 参数 `tokens`：当前令牌数。
- 参数 `cost`：请求成本。
- 返回：应限流返回 true。
## ASL/Net/RedisResp.h

#### `RespType`（类型）

```cpp
enum class RespType : UInt8 {
```

RESP 值类型。

#### `SimpleString`（枚举值）

```cpp
SimpleString = 0
```

枚举值 `SimpleString`。

#### `Error`（枚举值）

```cpp
Error = 1
```

枚举值 `Error`。

#### `Integer`（枚举值）

```cpp
Integer = 2
```

枚举值 `Integer`。

#### `BulkString`（枚举值）

```cpp
BulkString = 3
```

枚举值 `BulkString`。

#### `Array`（枚举值）

```cpp
Array = 4
```

枚举值 `Array`。

#### `Null`（枚举值）

```cpp
Null = 5
```

枚举值 `Null`。

#### `Double`（枚举值）

```cpp
Double = 6
```

枚举值 `Double`。

#### `Boolean`（枚举值）

```cpp
Boolean = 7
```

枚举值 `Boolean`。

#### `BigNumber`（枚举值）

```cpp
BigNumber = 8
```

枚举值 `BigNumber`。

#### `BlobError`（枚举值）

```cpp
BlobError = 9
```

枚举值 `BlobError`。

#### `VerbatimString`（枚举值）

```cpp
VerbatimString = 10
```

枚举值 `VerbatimString`。

#### `Map`（枚举值）

```cpp
Map = 11
```

枚举值 `Map`。

#### `Set`（枚举值）

```cpp
Set = 12
```

枚举值 `Set`。

#### `Push`（枚举值）

```cpp
Push = 13
```

枚举值 `Push`。

#### `Attribute`（枚举值）

```cpp
Attribute = 14
```

枚举值 `Attribute`。

#### `RespValue`（类型）

```cpp
struct RespValue final {
```

RESP 值。

#### `RespValue::Type`（字段）

```cpp
RespType Type = RespType::Null
```

类型。

#### `RespValue::Text`（字段）

```cpp
std::string Text
```

文本（简单字符串/错误/批量字符串/大数/verbatim）。

#### `RespValue::Integer`（字段）

```cpp
Int64 Integer
```

整数。

#### `RespValue::Double`（字段）

```cpp
Float64 Double = 0.0
```

浮点。

#### `RespValue::Boolean`（字段）

```cpp
bool Boolean = false
```

布尔。

#### `RespValue::Elements`（字段）

```cpp
std::vector<RespValue> Elements
```

子元素（数组/集合/push/map 扁平键值/attribute）。

#### `RespValue::Simple`（方法）

```cpp
static RespValue Simple(std::string text)
```

便捷构造：简单字符串。

#### `RespValue::Bulk`（方法）

```cpp
static RespValue Bulk(std::string text)
```

便捷构造：批量字符串。

#### `RespValue::IntegerValue`（方法）

```cpp
static RespValue IntegerValue(Int64 number)
```

便捷构造：整数。

#### `RespValue::NullValue`（方法）

```cpp
static RespValue NullValue()
```

便捷构造：Null。

#### `RespCodec`（类型）

```cpp
class RespCodec final {
```

RESP 编解码器。

#### `RespCodec::MaximumDepth`（字段）

```cpp
static constexpr SizeType MaximumDepth = 64
```

嵌套深度上限。

#### `RespCodec::RespCodec`（方法）

```cpp
RespCodec()
```

构造 `RespCodec`：按参数初始化实例。

#### `RespCodec::Parse`（方法）

```cpp
static bool Parse(const UInt8* data, SizeType size, RespValue& value, SizeType& consumed)
```

解析一个值。

#### `RespCodec::Serialize`（方法）

```cpp
static bool Serialize(const RespValue& value, std::vector<UInt8>& output)
```

序列化一个值。

#### `RespCodec::Parse`（方法）

```cpp
static bool Parse(const std::vector<UInt8>& bytes, RespValue& value, SizeType& consumed)
```

vector 版本解析。

## ASL/Net/RtcpPacket.h

#### `RtcpType`（类型）

```cpp
enum class RtcpType : UInt8 {
```

RTCP 报文类型（PT）。

#### `SenderReport`（枚举值）

```cpp
SenderReport = 200
```

枚举值 `SenderReport`。

#### `ReceiverReport`（枚举值）

```cpp
ReceiverReport = 201
```

枚举值 `ReceiverReport`。

#### `SourceDescription`（枚举值）

```cpp
SourceDescription = 202
```

枚举值 `SourceDescription`。

#### `Bye`（枚举值）

```cpp
Bye = 203
```

枚举值 `Bye`。

#### `Application`（枚举值）

```cpp
Application = 204
```

枚举值 `Application`。

#### `RtcpReportBlock`（类型）

```cpp
struct RtcpReportBlock final {
```

一个接收报告块（24 字节）。

#### `RtcpReportBlock::Ssrc`（字段）

```cpp
UInt32 Ssrc
```

被报告的源。

#### `RtcpReportBlock::FractionLost`（字段）

```cpp
UInt8 FractionLost
```

自上次报告以来丢失的比例（0..255，即 0..255/256）。

#### `RtcpReportBlock::CumulativeLost`（字段）

```cpp
Int32 CumulativeLost
```

累计丢失包数（24 位有符号）。

#### `RtcpReportBlock::ExtendedHighestSequence`（字段）

```cpp
UInt32 ExtendedHighestSequence
```

扩展最高序列号。

#### `RtcpReportBlock::Jitter`（字段）

```cpp
UInt32 Jitter
```

抖动估计（时间戳单位）。

#### `RtcpReportBlock::LastSenderReport`（字段）

```cpp
UInt32 LastSenderReport
```

最近一次发送者报告的中间 32 位 NTP 时间戳。

#### `RtcpReportBlock::DelaySinceLastSenderReport`（字段）

```cpp
UInt32 DelaySinceLastSenderReport
```

距该报告的延迟（1/65536 秒）。

#### `RtcpSenderInfo`（类型）

```cpp
struct RtcpSenderInfo final {
```

发送者信息（SR 的 24 字节固定部分）。

#### `RtcpSenderInfo::NtpTimestampHigh`（字段）

```cpp
UInt32 NtpTimestampHigh
```

NTP 时间戳高 32 位。

#### `RtcpSenderInfo::NtpTimestampLow`（字段）

```cpp
UInt32 NtpTimestampLow
```

NTP 时间戳低 32 位。

#### `RtcpSenderInfo::RtpTimestamp`（字段）

```cpp
UInt32 RtpTimestamp
```

与 NTP 时间戳对应的 RTP 时间戳。

#### `RtcpSenderInfo::PacketCount`（字段）

```cpp
UInt32 PacketCount
```

累计发送的 RTP 包数。

#### `RtcpSenderInfo::OctetCount`（字段）

```cpp
UInt32 OctetCount
```

累计发送的负载字节数。

#### `RtcpPacket`（类型）

```cpp
struct RtcpPacket final {
```

一个 RTCP 报文：头字段与正文（不含头部和填充）。

#### `RtcpPacket::Type`（字段）

```cpp
RtcpType Type = RtcpType::ReceiverReport
```

报文类型。

#### `RtcpPacket::Count`（字段）

```cpp
UInt8 Count
```

RC/SC 等计数字段（5 位）。

#### `RtcpPacket::Padding`（字段）

```cpp
bool Padding = false
```

是否有填充。

#### `RtcpPacket::PaddingCount`（字段）

```cpp
UInt8 PaddingCount
```

填充字节数（含自身）。

#### `RtcpPacket::Payload`（字段）

```cpp
std::vector<UInt8> Payload
```

正文（必须按 32 位对齐，或在填充后对齐）。

#### `RtcpSenderReport`（类型）

```cpp
struct RtcpSenderReport final {
```

发送者报告（SR）的语义视图。

#### `RtcpSenderReport::Ssrc`（字段）

```cpp
UInt32 Ssrc
```

发送者 SSRC。

#### `RtcpSenderReport::Sender`（字段）

```cpp
RtcpSenderInfo Sender
```

发送者信息。

#### `RtcpSenderReport::Reports`（字段）

```cpp
std::vector<RtcpReportBlock> Reports
```

接收报告块（最多 31 个）。

#### `RtcpReceiverReport`（类型）

```cpp
struct RtcpReceiverReport final {
```

接收者报告（RR）的语义视图。

#### `RtcpReceiverReport::Ssrc`（字段）

```cpp
UInt32 Ssrc
```

报告者 SSRC。

#### `RtcpReceiverReport::Reports`（字段）

```cpp
std::vector<RtcpReportBlock> Reports
```

接收报告块（最多 31 个）。

#### `RtcpCodec`（类型）

```cpp
class RtcpCodec final {
```

RTCP 解析与编码。

#### `RtcpCodec::HeaderSize`（字段）

```cpp
static constexpr SizeType HeaderSize = 4
```

固定头长度。

#### `RtcpCodec::MaximumSize`（字段）

```cpp
static constexpr SizeType MaximumSize = 65535
```

单个报文最大字节数。

#### `RtcpCodec::MaximumPackets`（字段）

```cpp
static constexpr SizeType MaximumPackets = 31
```

复合报文最大成员数。

#### `RtcpCodec::MaximumReports`（字段）

```cpp
static constexpr SizeType MaximumReports = 31
```

报告块最大数量。

#### `RtcpCodec::RtcpCodec`（方法）

```cpp
RtcpCodec()
```

构造 `RtcpCodec`：按参数初始化实例。

#### `RtcpCodec::Parse`（方法）

```cpp
static bool Parse(const UInt8* data, SizeType size, std::vector<RtcpPacket>& packets)
```

解析一个 RTCP 复合报文。

- 参数 `data`：报文起始地址。
- 参数 `size`：字节数。
- 参数 `packets`：输出；失败时保持原值。
- 返回：每个成员的头、长度与填充都合法时返回 true。
#### `RtcpCodec::Write`（方法）

```cpp
static bool Write(const RtcpPacket& packet, std::vector<UInt8>& output)
```

编码一个 RTCP 报文。

- 参数 `packet`：报文内容。
- 参数 `output`：输出字节（覆盖旧内容）。
- 返回：类型、计数、填充与对齐都合法时返回 true。
#### `RtcpCodec::ParseSenderReport`（方法）

```cpp
static bool ParseSenderReport(const RtcpPacket& packet, RtcpSenderReport& report)
```

从 SR 报文中取出语义字段。

- 参数 `packet`：类型必须为 SR。
- 参数 `report`：输出；失败时保持原值。
- 返回：正文长度与报告块数一致时返回 true。
#### `RtcpCodec::BuildSenderReport`（方法）

```cpp
static bool BuildSenderReport(const RtcpSenderReport& report, RtcpPacket& packet)
```

构造一个 SR 报文。

- 参数 `report`：语义字段。
- 参数 `packet`：输出；失败时保持原值。
- 返回：报告块数量与累计丢失范围合法时返回 true。
#### `RtcpCodec::ParseReceiverReport`（方法）

```cpp
static bool ParseReceiverReport(const RtcpPacket& packet, RtcpReceiverReport& report)
```

从 RR 报文中取出语义字段。

- 参数 `packet`：类型必须为 RR。
- 参数 `report`：输出；失败时保持原值。
- 返回：正文长度与报告块数一致时返回 true。
#### `RtcpCodec::BuildReceiverReport`（方法）

```cpp
static bool BuildReceiverReport( const RtcpReceiverReport& report, RtcpPacket& packet)
```

构造一个 RR 报文。

- 参数 `report`：语义字段。
- 参数 `packet`：输出；失败时保持原值。
- 返回：报告块数量与累计丢失范围合法时返回 true。
## ASL/Net/RtpHeaderParse.h

#### `RtpHeaderParse`（类型）

```cpp
class RtpHeaderParse final {
```

RTP 固定头解析工具。

#### `RtpHeaderParse::RtpHeaderParse`（方法）

```cpp
RtpHeaderParse()
```

静态工具类，禁止实例化。

#### `RtpHeaderParse::Parse`（方法）

```cpp
static bool Parse(StringView data, UInt8& version, UInt8& payloadType, UInt16& sequence, UInt32& timestamp, UInt32& ssrc, SizeType& headerSize) noexcept
```

解析 12 字节 RTP 固定头（含 CSRC 计数）。

- 参数 `data`：RTP 包起始字节。
- 参数 `version`：输出版本号。
- 参数 `payloadType`：输出负载类型。
- 参数 `sequence`：输出序列号。
- 参数 `timestamp`：输出时间戳。
- 参数 `ssrc`：输出同步源。
- 参数 `headerSize`：输出总头长。
- 返回：头完整返回 true。
#### `RtpHeaderParse::IsVersion2`（方法）

```cpp
static bool IsVersion2(UInt8 version) noexcept
```

判断 RTP 版本号是否为 2。

- 参数 `version`：版本号。
- 返回：版本 2 返回 true。
#### `RtpHeaderParse::IsMarker`（方法）

```cpp
static bool IsMarker(UInt8 b1) noexcept
```

从 RTP 固定头第二字节读取标记位。

- 参数 `b1`：固定头偏移 1 处字节。
- 返回：标记位置位返回 true。
#### `RtpHeaderParse::SequenceDelta`（方法）

```cpp
static UInt16 SequenceDelta(UInt16 next, UInt16 prev) noexcept
```

计算考虑 16 位回绕的序列号增量。

- 参数 `next`：后一个序列号。
- 参数 `prev`：前一个序列号。
- 返回：无符号增量。
#### `RtpHeaderParse::IsPayloadTypeFixed`（方法）

```cpp
static bool IsPayloadTypeFixed(UInt8 payloadType) noexcept
```

判断负载类型是否属于 0-34 静态保留范围。

- 参数 `payloadType`：7 位负载类型。
- 返回：静态负载类型返回 true。
## ASL/Net/RtpPacket.h

#### `RtpPacket`（类型）

```cpp
struct RtpPacket final {
```

一个 RTP 报文。

#### `RtpPacket::PayloadType`（字段）

```cpp
UInt8 PayloadType
```

负载类型（0..127）。

#### `RtpPacket::Marker`（字段）

```cpp
bool Marker = false
```

标记位。

#### `RtpPacket::Padding`（字段）

```cpp
bool Padding = false
```

是否带填充。

#### `RtpPacket::PaddingCount`（字段）

```cpp
UInt8 PaddingCount
```

填充字节数（1..255，含计数本身）。

#### `RtpPacket::Sequence`（字段）

```cpp
UInt16 Sequence
```

序列号。

#### `RtpPacket::Timestamp`（字段）

```cpp
UInt32 Timestamp
```

时间戳。

#### `RtpPacket::Ssrc`（字段）

```cpp
UInt32 Ssrc
```

同步源。

#### `RtpPacket::Csrc`（字段）

```cpp
std::vector<UInt32> Csrc
```

贡献源列表（最多 15 项）。

#### `RtpPacket::ExtensionProfile`（字段）

```cpp
UInt16 ExtensionProfile
```

扩展 profile。

#### `RtpPacket::ExtensionData`（字段）

```cpp
std::vector<UInt32> ExtensionData
```

扩展数据（32 位字）。

#### `RtpPacket::Payload`（字段）

```cpp
std::vector<UInt8> Payload
```

负载（不含填充）。

#### `RtpCodec`（类型）

```cpp
class RtpCodec final {
```

RTP 解析与编码。

#### `RtpCodec::HeaderSize`（字段）

```cpp
static constexpr SizeType HeaderSize = 12
```

固定头长度。

#### `RtpCodec::MaximumSize`（字段）

```cpp
static constexpr SizeType MaximumSize = 65535
```

报文最大长度。

#### `RtpCodec::MaximumCsrc`（字段）

```cpp
static constexpr SizeType MaximumCsrc = 15
```

CSRC 最大数量。

#### `RtpCodec::RtpCodec`（方法）

```cpp
RtpCodec()
```

构造 `RtpCodec`：按参数初始化实例。

#### `RtpCodec::Parse`（方法）

```cpp
static bool Parse(const UInt8* data, SizeType size, RtpPacket& packet)
```

解析一个 RTP 报文。

- 参数 `data`：报文起始地址。
- 参数 `size`：字节数。
- 参数 `packet`：输出；失败时保持原值。
- 返回：头部、扩展与填充均合法时返回 true。
#### `RtpCodec::Write`（方法）

```cpp
static bool Write(const RtpPacket& packet, std::vector<UInt8>& output)
```

编码一个 RTP 报文。

- 参数 `packet`：报文内容。
- 参数 `output`：输出字节（覆盖旧内容）。
- 返回：字段合法时返回 true。
## ASL/Net/SecurityHeaderBuild.h

#### `SecurityHeaderBuild`（类型）

```cpp
class SecurityHeaderBuild final {
```

HTTP 安全响应头构造工具。

#### `SecurityHeaderBuild::SecurityHeaderBuild`（方法）

```cpp
SecurityHeaderBuild()
```

静态工具类，禁止实例化。

#### `SecurityHeaderBuild::Hsts`（方法）

```cpp
static String Hsts(Int64 maxAge, bool includeSubDomains, bool preload) noexcept
```

构造 Strict-Transport-Security 头值。

- 参数 `maxAge`：有效秒数。
- 参数 `includeSubDomains`：是否覆盖子域。
- 参数 `preload`：是否允许预加载。
- 返回：HSTS 头值。
#### `SecurityHeaderBuild::ContentSecurityPolicy`（方法）

```cpp
static String ContentSecurityPolicy(const Collections::List<std::pair<StringView, StringView>>& directives) noexcept
```

由指令列表构造 CSP 头值。

- 参数 `directives`：指令名与值列表。
- 返回：分号分隔的 CSP 文本。
#### `SecurityHeaderBuild::FrameOptions`（方法）

```cpp
static String FrameOptions(StringView mode) noexcept
```

构造 X-Frame-Options 头值并校验模式。

- 参数 `mode`：DENY 或 SAMEORIGIN。
- 返回：合法模式返回原值，否则返回 DENY。
#### `SecurityHeaderBuild::ReferrerPolicy`（方法）

```cpp
static String ReferrerPolicy(StringView policy) noexcept
```

构造 Referrer-Policy 头值并校验常见策略。

- 参数 `policy`：策略名。
- 返回：合法策略返回原值，否则返回 no-referrer。
#### `SecurityHeaderBuild::PermissionsPolicy`（方法）

```cpp
static String PermissionsPolicy(const Collections::List<StringView>& features) noexcept
```

构造限制指定特性的 Permissions-Policy 头值。

- 参数 `features`：特性名列表。
- 返回：Permissions-Policy 头值。
## ASL/Net/SipMessage.h

#### `SipHeader`（类型）

```cpp
struct SipHeader final {
```

一个 SIP 头部字段。

#### `SipHeader::Name`（字段）

```cpp
std::string Name
```

字段名（保持原始大小写）。

#### `SipHeader::Value`（字段）

```cpp
std::string Value
```

字段值（已去掉前导空白，折行已合并）。

#### `SipMessage`（类型）

```cpp
struct SipMessage final {
```

一条 SIP 请求或响应。

#### `SipMessage::IsRequest`（字段）

```cpp
bool IsRequest = true
```

true 表示请求，false 表示响应。

#### `SipMessage::Method`（字段）

```cpp
std::string Method
```

请求方法（请求时有效）。

#### `SipMessage::RequestUri`（字段）

```cpp
std::string RequestUri
```

请求 URI（请求时有效）。

#### `SipMessage::StatusCode`（字段）

```cpp
Int32 StatusCode
```

状态码（响应时有效）。

#### `SipMessage::ReasonPhrase`（字段）

```cpp
std::string ReasonPhrase
```

原因短语（响应时有效，可为空）。

#### `SipMessage::Version`（字段）

```cpp
std::string Version = "SIP/2.0"
```

协议版本，固定为 SIP/2.0。

#### `SipMessage::Headers`（字段）

```cpp
std::vector<SipHeader> Headers
```

头部字段，保持出现顺序。

#### `SipMessage::Body`（字段）

```cpp
std::vector<UInt8> Body
```

正文（可为空，内容不做解释）。

#### `SipCodec`（类型）

```cpp
class SipCodec final {
```

SIP 报文解析与格式化。

#### `SipCodec::MaximumSize`（字段）

```cpp
static constexpr SizeType MaximumSize = 65535
```

报文最大字节数。

#### `SipCodec::MaximumHeaders`（字段）

```cpp
static constexpr SizeType MaximumHeaders = 100
```

头部最大数量。

#### `SipCodec::MaximumStartLine`（字段）

```cpp
static constexpr SizeType MaximumStartLine = 4096
```

起始行最大字节数。

#### `SipCodec::SipCodec`（方法）

```cpp
SipCodec()
```

构造 `SipCodec`：按参数初始化实例。

#### `SipCodec::Parse`（方法）

```cpp
static bool Parse(const std::string& text, SipMessage& message)
```

解析一条 SIP 报文。

- 参数 `text`：报文文本（可含 CRLF 或 LF）。
- 参数 `message`：输出；失败时保持原值。
- 返回：起始行、头部与正文长度都合法时返回 true。
#### `SipCodec::Format`（方法）

```cpp
static bool Format(const SipMessage& message, std::string& output)
```

格式化一条 SIP 报文。

- 参数 `message`：报文内容。
- 参数 `output`：输出文本（覆盖旧内容）。
- 返回：起始行与头部字段合法时返回 true。
#### `SipCodec::FindHeader`（方法）

```cpp
static const std::string* FindHeader( const SipMessage& message, const std::string& name)
```

按名称查找第一个头部（大小写不敏感）。

- 参数 `message`：报文。
- 参数 `name`：字段名。
- 返回：找到时返回指向值的指针，否则返回 nullptr。
#### `SipCodec::FindHeaders`（方法）

```cpp
static std::vector<std::string> FindHeaders( const SipMessage& message, const std::string& name)
```

收集同名头部的全部值（大小写不敏感）。

- 参数 `message`：报文。
- 参数 `name`：字段名。
- 返回：按出现顺序排列的值。
## ASL/Net/SmtpAddressParse.h

#### `SmtpAddressParse`（类型）

```cpp
class SmtpAddressParse final {
```

SMTP 邮件地址与尖括号解析工具。

#### `SmtpAddressParse::SmtpAddressParse`（方法）

```cpp
SmtpAddressParse()
```

静态工具类，禁止实例化。

#### `SmtpAddressParse::ParseBracketed`（方法）

```cpp
static bool ParseBracketed(StringView text, String& display, String& address) noexcept
```

解析 Display Name 加尖括号地址形式。

- 参数 `text`：地址文本。
- 参数 `display`：输出显示名。
- 参数 `address`：输出邮箱地址。
- 返回：解析成功返回 true。
#### `SmtpAddressParse::ParsePath`（方法）

```cpp
static bool ParsePath(StringView path, String& address) noexcept
```

解析 SMTP 信封路径或空尖括号路径。

- 参数 `path`：信封回拨路径。
- 参数 `address`：输出邮箱地址。
- 返回：解析成功返回 true。
#### `SmtpAddressParse::FormatAddress`（方法）

```cpp
static String FormatAddress(StringView display, StringView email) noexcept
```

格式化为引号显示名加尖括号地址。

- 参数 `display`：显示名。
- 参数 `email`：邮箱地址。
- 返回：规范化地址文本。
#### `SmtpAddressParse::IsNullReversePath`（方法）

```cpp
static bool IsNullReversePath(StringView path) noexcept
```

判断是否为 SMTP 空反路径（退信）。

- 参数 `path`：MAIL FROM 路径。
- 返回：等于空尖括号对返回 true。
#### `SmtpAddressParse::CountAddresses`（方法）

```cpp
static SizeType CountAddresses(StringView list) noexcept
```

统计逗号分隔地址列表中的地址数。

- 参数 `list`：地址列表文本。
- 返回：非空条目数量。
## ASL/Net/SmtpReplyParse.h

#### `SmtpReplyParse`（类型）

```cpp
class SmtpReplyParse final {
```

SMTP 回复码与多行文本解析工具内核。

#### `SmtpReplyParse::SmtpReplyParse`（方法）

```cpp
SmtpReplyParse()
```

静态类，禁止实例化。

#### `SmtpReplyParse::IsReplyLine`（方法）

```cpp
static bool IsReplyLine(StringView line, UInt16& code, bool& finalLine)
```

解析单行 SMTP 回复码。

- 参数 `line`：输入行（不含换行）。
- 参数 `code`：输出三位状态码。
- 参数 `finalLine`：输出是否为结束行（空格分隔）。
- 返回：格式合法返回 true。
#### `SmtpReplyParse::IsSuccess`（方法）

```cpp
static bool IsSuccess(UInt16 code) noexcept
```

判断回复码是否表示成功（2xx）。

- 参数 `code`：状态码。
- 返回：2xx 返回 true。
#### `SmtpReplyParse::CountReplies`（方法）

```cpp
static SizeType CountReplies(StringView text)
```

统计多行响应中的结束回复数。

- 参数 `text`：输入响应文本。
- 返回：结束回复数量，格式非法返回 0。
## ASL/Net/SnmpMessage.h

#### `SnmpOid`（类型）

```cpp
struct SnmpOid final {
```

SNMP 对象标识符。

#### `SnmpOid::Arcs`（字段）

```cpp
std::vector<UInt32> Arcs
```

各段编号。

#### `SnmpValueType`（类型）

```cpp
enum class SnmpValueType : UInt8 {
```

SNMP 值类型。

#### `Integer`（枚举值）

```cpp
Integer = 0
```

INTEGER。

#### `OctetString`（枚举值）

```cpp
OctetString = 1
```

OCTET STRING。

#### `Null`（枚举值）

```cpp
Null = 2
```

NULL。

#### `ObjectIdentifier`（枚举值）

```cpp
ObjectIdentifier = 3
```

OBJECT IDENTIFIER。

#### `IpAddress`（枚举值）

```cpp
IpAddress = 4
```

IpAddress。

#### `Counter32`（枚举值）

```cpp
Counter32 = 5
```

Counter32。

#### `Gauge32`（枚举值）

```cpp
Gauge32 = 6
```

Gauge32。

#### `TimeTicks`（枚举值）

```cpp
TimeTicks = 7
```

TimeTicks。

#### `Opaque`（枚举值）

```cpp
Opaque = 8
```

Opaque。

#### `Counter64`（枚举值）

```cpp
Counter64 = 9
```

Counter64。

#### `SnmpValue`（类型）

```cpp
struct SnmpValue final {
```

一个 SNMP 值。

#### `SnmpValue::Type`（字段）

```cpp
SnmpValueType Type = SnmpValueType::Null
```

类型。

#### `SnmpValue::Integer`（字段）

```cpp
Int64 Integer
```

有符号整数（Integer）。

#### `SnmpValue::Unsigned`（字段）

```cpp
UInt64 Unsigned
```

无符号整数（Counter32/Gauge32/TimeTicks/Counter64）。

#### `SnmpValue::Bytes`（字段）

```cpp
std::vector<UInt8> Bytes
```

字节串（OctetString/Opaque/IpAddress）。

#### `SnmpValue::Oid`（字段）

```cpp
SnmpOid Oid
```

对象标识符。

#### `SnmpVarBind`（类型）

```cpp
struct SnmpVarBind final {
```

一个 VarBind。

#### `SnmpVarBind::Oid`（字段）

```cpp
SnmpOid Oid
```

对象标识符。

#### `SnmpVarBind::Value`（字段）

```cpp
SnmpValue Value
```

值。

#### `SnmpPduType`（类型）

```cpp
enum class SnmpPduType : UInt8 {
```

SNMP PDU 类型。

#### `GetRequest`（枚举值）

```cpp
GetRequest = 0
```

GetRequest。

#### `GetNextRequest`（枚举值）

```cpp
GetNextRequest = 1
```

GetNextRequest。

#### `Response`（枚举值）

```cpp
Response = 2
```

Response。

#### `SetRequest`（枚举值）

```cpp
SetRequest = 3
```

SetRequest。

#### `TrapV1`（枚举值）

```cpp
TrapV1 = 4
```

TrapV1。

#### `GetBulkRequest`（枚举值）

```cpp
GetBulkRequest = 5
```

GetBulkRequest。

#### `InformRequest`（枚举值）

```cpp
InformRequest = 6
```

InformRequest。

#### `TrapV2`（枚举值）

```cpp
TrapV2 = 7
```

TrapV2。

#### `Report`（枚举值）

```cpp
Report = 8
```

Report。

#### `SnmpMessage`（类型）

```cpp
struct SnmpMessage final {
```

一个 SNMP 报文。

#### `SnmpMessage::Version`（字段）

```cpp
Int32 Version = 1
```

版本：0 为 v1，1 为 v2c。

#### `SnmpMessage::Community`（字段）

```cpp
std::string Community
```

团体名。

#### `SnmpMessage::Pdu`（字段）

```cpp
SnmpPduType Pdu = SnmpPduType::GetRequest
```

PDU 类型。

#### `SnmpMessage::RequestId`（字段）

```cpp
Int32 RequestId
```

请求标识。

#### `SnmpMessage::ErrorStatus`（字段）

```cpp
Int32 ErrorStatus
```

错误状态；GetBulk 时为 non-repeaters。

#### `SnmpMessage::ErrorIndex`（字段）

```cpp
Int32 ErrorIndex
```

错误索引；GetBulk 时为 max-repetitions。

#### `SnmpMessage::VarBinds`（字段）

```cpp
std::vector<SnmpVarBind> VarBinds
```

变量绑定列表。

#### `SnmpMessage::Enterprise`（字段）

```cpp
SnmpOid Enterprise
```

TrapV1 的企业 OID。

#### `SnmpMessage::AgentAddress`（字段）

```cpp
std::array<UInt8, 4> AgentAddress = {}
```

TrapV1 的代理地址。

#### `SnmpMessage::GenericTrap`（字段）

```cpp
Int32 GenericTrap
```

TrapV1 的 generic-trap。

#### `SnmpMessage::SpecificTrap`（字段）

```cpp
Int32 SpecificTrap
```

TrapV1 的 specific-trap。

#### `SnmpMessage::TimeStamp`（字段）

```cpp
UInt32 TimeStamp
```

TrapV1 的 timestamp。

#### `SnmpCodec`（类型）

```cpp
class SnmpCodec final {
```

SNMP 报文解析与编码。

#### `SnmpCodec::SnmpCodec`（方法）

```cpp
SnmpCodec()
```

构造 `SnmpCodec`：按参数初始化实例。

#### `SnmpCodec::Parse`（方法）

```cpp
static bool Parse(const UInt8* data, SizeType size, SnmpMessage& message)
```

解析一个 SNMP 报文。

- 参数 `data`：报文起始地址。
- 参数 `size`：字节数。
- 参数 `message`：输出；失败时保持原值。
- 返回：BER 结构与字段均合法时返回 true。
#### `SnmpCodec::Write`（方法）

```cpp
static bool Write(const SnmpMessage& message, std::vector<UInt8>& output)
```

编码一个 SNMP 报文。

- 参数 `message`：报文内容。
- 参数 `output`：输出字节（覆盖旧内容）。
- 返回：字段与值均合法时返回 true。
## ASL/Net/SntpTimestamp.h

#### `SntpTimestamp`（类型）

```cpp
class SntpTimestamp final {
```

SNTP/NTP 时间戳换算工具。

#### `SntpTimestamp::SntpTimestamp`（方法）

```cpp
SntpTimestamp()
```

静态工具类，禁止实例化。

#### `SntpTimestamp::ToNtp`（方法）

```cpp
static UInt64 ToNtp(Int64 unixSeconds, UInt32 fraction) noexcept
```

将 Unix 秒与小数部分转换为 NTP 64 位时间戳。

- 参数 `unixSeconds`：Unix 秒。
- 参数 `fraction`：小数部分（0-4294967295）。
- 返回：NTP 64 位时间戳。
#### `SntpTimestamp::ToUnixSeconds`（方法）

```cpp
static Int64 ToUnixSeconds(UInt64 ntp) noexcept
```

从 NTP 64 位时间戳提取 Unix 秒。

- 参数 `ntp`：NTP 时间戳。
- 返回：Unix 秒。
#### `SntpTimestamp::FractionOf`（方法）

```cpp
static UInt32 FractionOf(UInt64 ntp) noexcept
```

提取 NTP 时间戳的小数部分。

- 参数 `ntp`：NTP 时间戳。
- 返回：32 位小数。
#### `SntpTimestamp::ToUnixDouble`（方法）

```cpp
static double ToUnixDouble(UInt64 ntp) noexcept
```

将 NTP 时间戳转为双精度 Unix 秒。

- 参数 `ntp`：NTP 时间戳。
- 返回：Unix 秒（含小数）。
#### `SntpTimestamp::IsValidStratum`（方法）

```cpp
static bool IsValidStratum(UInt8 stratum) noexcept
```

判断 NTP stratum 是否处于合法范围。

- 参数 `stratum`：层数值。
- 返回：0-15 返回 true。
## ASL/Net/SocketAddressFormat.h

#### `SocketAddressFormat`（类型）

```cpp
class SocketAddressFormat final {
```

主机端口地址拼接与拆分工具。

#### `SocketAddressFormat::SocketAddressFormat`（方法）

```cpp
SocketAddressFormat()
```

静态工具类，禁止实例化。

#### `SocketAddressFormat::FormatIpv4`（方法）

```cpp
static String FormatIpv4(UInt32 address, UInt16 port) noexcept
```

将 IPv4 整数与端口拼为 host:port 文本。

- 参数 `address`：IPv4 地址整数。
- 参数 `port`：端口号。
- 返回：主机端口文本。
#### `SocketAddressFormat::SplitHostPort`（方法）

```cpp
static bool SplitHostPort(StringView text, String& host, UInt16& port) noexcept
```

拆分 host:port 文本，兼容带方括号的 IPv6 字面量。

- 参数 `text`：地址文本。
- 参数 `host`：输出主机文本。
- 参数 `port`：输出端口。
- 返回：拆分成功返回 true。
#### `SocketAddressFormat::BracketIpv6`（方法）

```cpp
static String BracketIpv6(StringView host) noexcept
```

为包含冒号的 IPv6 主机文本补方括号。

- 参数 `host`：主机文本。
- 返回：带方括号或原样返回的文本。
#### `SocketAddressFormat::IsBracketedIpv6`（方法）

```cpp
static bool IsBracketedIpv6(StringView text) noexcept
```

判断文本是否为方括号包裹的 IPv6 字面量。

- 参数 `text`：主机文本。
- 返回：是方括号 IPv6 返回 true。
#### `SocketAddressFormat::DefaultPort`（方法）

```cpp
static UInt16 DefaultPort(StringView scheme) noexcept
```

按常见协议名返回默认端口。

- 参数 `scheme`：协议名（大小写不敏感）。
- 返回：默认端口；未知协议返回 0。
## ASL/Net/Socks5.h

#### `Socks5AddressType`（类型）

```cpp
enum class Socks5AddressType : UInt8 {
```

SOCKS5 地址类型。

#### `IPv4`（枚举值）

```cpp
IPv4 = 1
```

枚举值 `IPv4`。

#### `Domain`（枚举值）

```cpp
Domain = 3
```

枚举值 `Domain`。

#### `IPv6`（枚举值）

```cpp
IPv6 = 4
```

枚举值 `IPv6`。

#### `Socks5Command`（类型）

```cpp
enum class Socks5Command : UInt8 {
```

SOCKS5 命令。

#### `Connect`（枚举值）

```cpp
Connect = 1
```

枚举值 `Connect`。

#### `Bind`（枚举值）

```cpp
Bind = 2
```

枚举值 `Bind`。

#### `UdpAssociate`（枚举值）

```cpp
UdpAssociate = 3
```

枚举值 `UdpAssociate`。

#### `Socks5Method`（类型）

```cpp
enum class Socks5Method : UInt8 {
```

SOCKS5 认证方法。

#### `NoAuthentication`（枚举值）

```cpp
NoAuthentication = 0
```

枚举值 `NoAuthentication`。

#### `GssApi`（枚举值）

```cpp
GssApi = 1
```

枚举值 `GssApi`。

#### `UserPassword`（枚举值）

```cpp
UserPassword = 2
```

枚举值 `UserPassword`。

#### `NoAcceptable`（枚举值）

```cpp
NoAcceptable = 0xFF
```

枚举值 `NoAcceptable`。

#### `Socks5Reply`（类型）

```cpp
enum class Socks5Reply : UInt8 {
```

SOCKS5 应答码。

#### `Succeeded`（枚举值）

```cpp
Succeeded = 0
```

枚举值 `Succeeded`。

#### `GeneralFailure`（枚举值）

```cpp
GeneralFailure = 1
```

枚举值 `GeneralFailure`。

#### `NotAllowed`（枚举值）

```cpp
NotAllowed = 2
```

枚举值 `NotAllowed`。

#### `NetworkUnreachable`（枚举值）

```cpp
NetworkUnreachable = 3
```

枚举值 `NetworkUnreachable`。

#### `HostUnreachable`（枚举值）

```cpp
HostUnreachable = 4
```

枚举值 `HostUnreachable`。

#### `ConnectionRefused`（枚举值）

```cpp
ConnectionRefused = 5
```

枚举值 `ConnectionRefused`。

#### `TtlExpired`（枚举值）

```cpp
TtlExpired = 6
```

枚举值 `TtlExpired`。

#### `CommandNotSupported`（枚举值）

```cpp
CommandNotSupported = 7
```

枚举值 `CommandNotSupported`。

#### `AddressTypeNotSupported`（枚举值）

```cpp
AddressTypeNotSupported = 8
```

枚举值 `AddressTypeNotSupported`。

#### `Socks5Address`（类型）

```cpp
struct Socks5Address final {
```

目标地址：类型决定有效字段。

#### `Socks5Address::Type`（字段）

```cpp
Socks5AddressType Type = Socks5AddressType::IPv4
```

地址类型。

#### `Socks5Address::Domain`（字段）

```cpp
std::string Domain
```

域名（仅 Type == Domain 时有效）。

#### `Socks5Request`（类型）

```cpp
struct Socks5Request final {
```

SOCKS5 请求。

#### `Socks5Request::Command`（字段）

```cpp
Socks5Command Command = Socks5Command::Connect
```

命令。

#### `Socks5Request::Address`（字段）

```cpp
Socks5Address Address
```

目标地址。

#### `Socks5Request::Port`（字段）

```cpp
UInt16 Port
```

目标端口（主机字节序）。

#### `Socks5ReplyMessage`（类型）

```cpp
struct Socks5ReplyMessage final {
```

SOCKS5 应答。

#### `Socks5ReplyMessage::Reply`（字段）

```cpp
Socks5Reply Reply = Socks5Reply::Succeeded
```

应答码。

#### `Socks5ReplyMessage::Address`（字段）

```cpp
Socks5Address Address
```

绑定地址。

#### `Socks5ReplyMessage::Port`（字段）

```cpp
UInt16 Port
```

绑定端口（主机字节序）。

#### `Socks5Codec`（类型）

```cpp
class Socks5Codec final {
```

SOCKS5 编解码器。

#### `Socks5Codec::Socks5Codec`（方法）

```cpp
Socks5Codec()
```

构造 `Socks5Codec`：按参数初始化实例。

#### `Socks5Codec::BuildGreeting`（方法）

```cpp
static std::vector<UInt8> BuildGreeting( const std::vector<Socks5Method>& methods)
```

构造问候：VER NMETHODS METHODS...。空表或超过 255 项失败。

#### `Socks5Codec::ParseGreeting`（方法）

```cpp
static bool ParseGreeting(const UInt8* data, SizeType size, std::vector<Socks5Method>& methods)
```

解析问候；要求长度精确且 NMETHODS ≥ 1。

#### `Socks5Codec::BuildMethodSelection`（方法）

```cpp
static std::vector<UInt8> BuildMethodSelection( Socks5Method method)
```

构造方法选择：VER METHOD。

#### `Socks5Codec::ParseMethodSelection`（方法）

```cpp
static bool ParseMethodSelection(const UInt8* data, SizeType size, Socks5Method& method)
```

解析方法选择。

#### `Socks5Codec::BuildUserPassword`（方法）

```cpp
static std::vector<UInt8> BuildUserPassword( const std::string& username, const std::string& password)
```

构造用户名/密码认证（RFC 1929）。

#### `Socks5Codec::ParseUserPassword`（方法）

```cpp
static bool ParseUserPassword(const UInt8* data, SizeType size, std::string& username, std::string& password)
```

解析用户名/密码认证。

#### `Socks5Codec::BuildRequest`（方法）

```cpp
static std::vector<UInt8> BuildRequest( const Socks5Request& request)
```

构造命令请求。

#### `Socks5Codec::ParseRequest`（方法）

```cpp
static bool ParseRequest(const UInt8* data, SizeType size, Socks5Request& request)
```

解析命令请求。

#### `Socks5Codec::BuildReply`（方法）

```cpp
static std::vector<UInt8> BuildReply( const Socks5ReplyMessage& reply)
```

构造应答。

#### `Socks5Codec::ParseReply`（方法）

```cpp
static bool ParseReply(const UInt8* data, SizeType size, Socks5ReplyMessage& reply)
```

解析应答。

## ASL/Net/Socks5Handshake.h

#### `Socks5Handshake`（类型）

```cpp
class Socks5Handshake final {
```

SOCKS5 握手帧编解码工具。

#### `Socks5Handshake::Socks5Handshake`（方法）

```cpp
Socks5Handshake()
```

静态工具类，禁止实例化。

#### `Socks5Handshake::Greeting`（方法）

```cpp
static String Greeting(const Collections::List<UInt8>& methods) noexcept
```

构造 SOCKS5 方法协商问候帧。

- 参数 `methods`：支持的认证方法编号列表。
- 返回：问候帧字节串。
#### `Socks5Handshake::ParseGreetingResponse`（方法）

```cpp
static bool ParseGreetingResponse(StringView frame, UInt8& method) noexcept
```

解析服务端方法选择响应。

- 参数 `frame`：响应字节。
- 参数 `method`：输出选定方法。
- 返回：响应合法返回 true。
#### `Socks5Handshake::ConnectRequest`（方法）

```cpp
static String ConnectRequest(StringView host, UInt16 port) noexcept
```

构造 SOCKS5 IPv4 或域名 CONNECT 请求帧。

- 参数 `host`：目标主机（IPv4 或域名）。
- 参数 `port`：目标端口。
- 返回：CONNECT 请求字节串。
#### `Socks5Handshake::ParseReply`（方法）

```cpp
static bool ParseReply(StringView frame, UInt8& status, UInt8& addressType) noexcept
```

解析 SOCKS5 请求回复前 4 字节。

- 参数 `frame`：回复字节。
- 参数 `status`：输出回复状态码。
- 参数 `addressType`：输出绑定地址类型。
- 返回：回复头合法返回 true。
#### `Socks5Handshake::StatusText`（方法）

```cpp
static StringView StatusText(UInt8 status) noexcept
```

返回 SOCKS5 回复状态码说明。

- 参数 `status`：状态码。
- 返回：说明文本。
## ASL/Net/SseWriter.h

#### `SseWriterEvent`（类型）

```cpp
struct SseWriterEvent {
```

一个 SSE 事件。

#### `SseWriterEvent::Id`（字段）

```cpp
String Id
```

事件 id（可空；不能含换行）。

#### `SseWriterEvent::Event`（字段）

```cpp
String Event
```

事件名（可空；不能含换行）。

#### `SseWriterEvent::Data`（字段）

```cpp
String Data
```

数据（可空；可含多行）。

#### `SseWriterEvent::RetryMilliseconds`（字段）

```cpp
Int32 RetryMilliseconds = -1
```

重连间隔毫秒；负数表示不写 retry 字段。

#### `SseWriter`（类型）

```cpp
class SseWriter final {
```

SSE 事件流写出器。

#### `SseWriter::Clear`（方法）

```cpp
void Clear() noexcept
```

清空累积内容与统计。

#### `SseWriter::Text`（方法）

```cpp
const String& Text() const noexcept
```

累积的输出文本。

- 返回：输出文本。
#### `SseWriter::EventCount`（方法）

```cpp
SizeType EventCount() const noexcept
```

已写入的事件数（注释不计）。

- 返回：事件数。
#### `SseWriter::LastEventId`（方法）

```cpp
const String& LastEventId() const noexcept
```

最近一次带 id 的事件 id。

- 返回：事件 id；从未设置时为空。
#### `SseWriter::Send`（方法）

```cpp
bool Send(const SseWriterEvent& event, String* error = nullptr)
```

把一个事件追加到流中。

- 参数 `event`：事件。
- 参数 `error`：可选错误说明（id/event 含换行时）。
- 返回：成功返回 true；失败时输出不变。
#### `SseWriter::Comment`（方法）

```cpp
bool Comment(StringView comment, String* error = nullptr)
```

写一行注释（心跳常用）。

- 参数 `comment`：注释文本（不能含换行）。
- 参数 `error`：可选错误说明。
- 返回：成功返回 true。
#### `SseWriter::Format`（方法）

```cpp
static String Format(const SseWriterEvent& event)
```

把事件渲染成文本（不写进流）。

- 参数 `event`：事件。
- 返回：渲染结果；id/event 含换行时返回空串。
#### `SseWriter::ContainsNewline`（方法）

```cpp
static bool ContainsNewline(StringView value)
```

文本是否含 CR/LF。

- 参数 `value`：文本。
- 返回：含换行返回 true。
## ASL/Net/SshHostKeyFormat.h

#### `SshHostKeyFormat`（类型）

```cpp
class SshHostKeyFormat final {
```

SSH known_hosts 条目解析工具。

#### `SshHostKeyFormat::SshHostKeyFormat`（方法）

```cpp
SshHostKeyFormat()
```

静态工具类，禁止实例化。

#### `SshHostKeyFormat::ParseLine`（方法）

```cpp
static bool ParseLine(StringView line, String& hosts, String& keyType, String& base64) noexcept
```

解析 known_hosts 单行（跳过注释与空行）。

- 参数 `line`：单行文本。
- 参数 `hosts`：输出主机字段。
- 参数 `keyType`：输出密钥类型。
- 参数 `base64`：输出 Base64 公钥。
- 返回：解析成功返回 true。
#### `SshHostKeyFormat::IsHashedHost`（方法）

```cpp
static bool IsHashedHost(StringView hosts) noexcept
```

判断 known_hosts 主机字段是否为哈希形式。

- 参数 `hosts`：主机字段。
- 返回：以竖线开头返回 true。
#### `SshHostKeyFormat::HostMatches`（方法）

```cpp
static bool HostMatches(StringView hosts, StringView host) noexcept
```

在逗号分隔的主机字段中查找精确匹配。

- 参数 `hosts`：主机字段。
- 参数 `host`：目标主机名。
- 返回：存在匹配返回 true。
#### `SshHostKeyFormat::IsKnownKeyType`（方法）

```cpp
static bool IsKnownKeyType(StringView keyType) noexcept
```

判断是否为常见 SSH 公钥算法名。

- 参数 `keyType`：算法名。
- 返回：已知算法返回 true。
#### `SshHostKeyFormat::FormatEntry`（方法）

```cpp
static String FormatEntry(StringView hosts, StringView keyType, StringView base64) noexcept
```

格式化 known_hosts 条目。

- 参数 `hosts`：主机字段。
- 参数 `keyType`：算法名。
- 参数 `base64`：公钥文本。
- 返回：单行条目。
## ASL/Net/StatusLineSplit.h

#### `HttpStatusLine`（类型）

```cpp
struct HttpStatusLine {
```

HTTP 状态行（"HTTP/1.1 200 OK"）拆分。

- 说明：固定三段结构，版本与状态码都做位置校验，原因短语允许为空； 输出全部是视图，不产生字符串分配。
#### `HttpStatusLine::MajorVersion`（字段）

```cpp
Int32 MajorVersion
```

主版本号。

#### `HttpStatusLine::MinorVersion`（字段）

```cpp
Int32 MinorVersion
```

次版本号。

#### `HttpStatusLine::StatusCode`（字段）

```cpp
Int32 StatusCode
```

状态码。

#### `HttpStatusLine::Reason`（字段）

```cpp
StringView Reason
```

原因短语视图。

#### `StatusLineSplit`（类型）

```cpp
class StatusLineSplit final {
```

状态行解析器。

#### `StatusLineSplit::StatusLineSplit`（方法）

```cpp
StatusLineSplit()
```

静态类，禁止实例化。

#### `StatusLineSplit::Parse`（方法）

```cpp
static bool Parse(StringView line, HttpStatusLine& value) noexcept
```

解析状态行。

- 参数 `line`：整行文本（不含 CRLF）。
- 参数 `value`：输出拆分结果。
- 返回：格式合法返回 true。
#### `StatusLineSplit::StatusClass`（方法）

```cpp
static Int32 StatusClass(Int32 statusCode) noexcept
```

状态码分类（1xx-5xx，其它返回 0）。

- 参数 `statusCode`：状态码。
- 返回：分类号。
## ASL/Net/Stun.h

#### `StunClass`（类型）

```cpp
enum class StunClass : UInt8 {
```

STUN 消息类别。

#### `Request`（枚举值）

```cpp
Request = 0
```

枚举值 `Request`。

#### `Indication`（枚举值）

```cpp
Indication = 1
```

枚举值 `Indication`。

#### `SuccessResponse`（枚举值）

```cpp
SuccessResponse = 2
```

枚举值 `SuccessResponse`。

#### `ErrorResponse`（枚举值）

```cpp
ErrorResponse = 3
```

枚举值 `ErrorResponse`。

#### `StunMethod`（类型）

```cpp
enum class StunMethod : UInt16 {
```

STUN 方法（常用子集）。

#### `Binding`（枚举值）

```cpp
Binding = 0x001
```

枚举值 `Binding`。

#### `Allocate`（枚举值）

```cpp
Allocate = 0x003
```

枚举值 `Allocate`。

#### `Refresh`（枚举值）

```cpp
Refresh = 0x004
```

枚举值 `Refresh`。

#### `Send`（枚举值）

```cpp
Send = 0x006
```

枚举值 `Send`。

#### `Data`（枚举值）

```cpp
Data = 0x007
```

枚举值 `Data`。

#### `CreatePermission`（枚举值）

```cpp
CreatePermission = 0x008
```

枚举值 `CreatePermission`。

#### `ChannelBind`（枚举值）

```cpp
ChannelBind = 0x009
```

枚举值 `ChannelBind`。

#### `StunAttributeType`（类型）

```cpp
enum class StunAttributeType : UInt16 {
```

常用属性类型。

#### `MappedAddress`（枚举值）

```cpp
MappedAddress = 0x0001
```

枚举值 `MappedAddress`。

#### `Username`（枚举值）

```cpp
Username = 0x0006
```

枚举值 `Username`。

#### `MessageIntegrity`（枚举值）

```cpp
MessageIntegrity = 0x0008
```

枚举值 `MessageIntegrity`。

#### `ErrorCode`（枚举值）

```cpp
ErrorCode = 0x0009
```

枚举值 `ErrorCode`。

#### `UnknownAttributes`（枚举值）

```cpp
UnknownAttributes = 0x000A
```

枚举值 `UnknownAttributes`。

#### `Realm`（枚举值）

```cpp
Realm = 0x0014
```

枚举值 `Realm`。

#### `Nonce`（枚举值）

```cpp
Nonce = 0x0015
```

枚举值 `Nonce`。

#### `XorMappedAddress`（枚举值）

```cpp
XorMappedAddress = 0x0020
```

枚举值 `XorMappedAddress`。

#### `Priority`（枚举值）

```cpp
Priority = 0x0024
```

枚举值 `Priority`。

#### `UseCandidate`（枚举值）

```cpp
UseCandidate = 0x0025
```

枚举值 `UseCandidate`。

#### `Software`（枚举值）

```cpp
Software = 0x8022
```

枚举值 `Software`。

#### `Fingerprint`（枚举值）

```cpp
Fingerprint = 0x8028
```

枚举值 `Fingerprint`。

#### `IceControlled`（枚举值）

```cpp
IceControlled = 0x8029
```

枚举值 `IceControlled`。

#### `IceControlling`（枚举值）

```cpp
IceControlling = 0x802A
```

枚举值 `IceControlling`。

#### `StunAttribute`（类型）

```cpp
struct StunAttribute final {
```

一个属性（类型 + 原始值，不含填充）。

#### `StunAttribute::Type`（字段）

```cpp
UInt16 Type
```

属性类型。

#### `StunAttribute::Value`（字段）

```cpp
std::vector<UInt8> Value
```

属性值字节。

#### `StunMessage`（类型）

```cpp
struct StunMessage final {
```

STUN 消息。

#### `StunMessage::Class`（字段）

```cpp
StunClass Class = StunClass::Request
```

类别。

#### `StunMessage::Method`（字段）

```cpp
StunMethod Method = StunMethod::Binding
```

方法。

#### `StunMessage::Attributes`（字段）

```cpp
std::vector<StunAttribute> Attributes
```

属性列表（保持编码顺序）。

#### `StunMessage::Find`（方法）

```cpp
const StunAttribute* Find(UInt16 type) const noexcept
```

按类型查找属性；不存在返回 nullptr。

#### `StunCodec`（类型）

```cpp
class StunCodec final {
```

STUN 编解码器。

#### `StunCodec::MagicCookie`（字段）

```cpp
static constexpr UInt32 MagicCookie = 0x2112A442u
```

magic cookie。

#### `StunCodec::StunCodec`（方法）

```cpp
StunCodec()
```

构造 `StunCodec`：按参数初始化实例。

#### `StunCodec::EncodeType`（方法）

```cpp
static UInt16 EncodeType(StunMethod method, StunClass messageClass) noexcept
```

把 method/class 编码为 14 位类型字段。

#### `StunCodec::DecodeType`（方法）

```cpp
static bool DecodeType(UInt16 type, StunMethod& method, StunClass& messageClass) noexcept
```

解码 14 位类型字段。

#### `StunCodec::Encode`（方法）

```cpp
static std::vector<UInt8> Encode(const StunMessage& message)
```

编码整条消息（属性自动补 4 字节填充）。

#### `StunCodec::Decode`（方法）

```cpp
static bool Decode(const UInt8* data, SizeType size, StunMessage& message)
```

解析整条消息；失败返回 false 且 output 被清空。

#### `StunCodec::Decode`（方法）

```cpp
static bool Decode(const std::vector<UInt8>& bytes, StunMessage& message)
```

解析 vector 版本。

#### `StunCodec::EncodeXorMappedAddress`（方法）

```cpp
static std::vector<UInt8> EncodeXorMappedAddress( const UInt8* address, bool ipv6, UInt16 port, const std::array<UInt8, 12>& transactionId)
```

构造 XOR-MAPPED-ADDRESS 属性值。address 指向 4 或 16 字节地址。

#### `StunCodec::DecodeXorMappedAddress`（方法）

```cpp
static bool DecodeXorMappedAddress( const std::vector<UInt8>& value, const std::array<UInt8, 12>& transactionId, bool& ipv6, std::array<UInt8, 16>& address, UInt16& port) noexcept
```

解析 XOR-MAPPED-ADDRESS 属性值。address 至少 16 字节； 返回时 ipv6 决定前 4 或前 16 字节有效。

#### `StunCodec::EncodeMappedAddress`（方法）

```cpp
static std::vector<UInt8> EncodeMappedAddress( const UInt8* address, bool ipv6, UInt16 port)
```

构造普通 MAPPED-ADDRESS 属性值（不异或）。

#### `StunCodec::DecodeMappedAddress`（方法）

```cpp
static bool DecodeMappedAddress( const std::vector<UInt8>& value, bool& ipv6, std::array<UInt8, 16>& address, UInt16& port) noexcept
```

解析普通 MAPPED-ADDRESS 属性值。

## ASL/Net/StunAttributeParse.h

#### `StunAttributeParse`（类型）

```cpp
class StunAttributeParse final {
```

STUN 属性 TLV 解析工具。

#### `StunAttributeParse::StunAttributeParse`（方法）

```cpp
StunAttributeParse()
```

静态工具类，禁止实例化。

#### `StunAttributeParse::Next`（方法）

```cpp
static bool Next(StringView data, SizeType offset, UInt16& type, UInt16& length, SizeType& valueOffset) noexcept
```

从指定偏移读取下一条 STUN 属性头。

- 参数 `data`：STUN 属性区字节。
- 参数 `offset`：当前偏移。
- 参数 `type`：输出属性类型。
- 参数 `length`：输出属性长度。
- 参数 `valueOffset`：输出属性值起始偏移。
- 返回：存在完整属性返回 true。
#### `StunAttributeParse::Value`（方法）

```cpp
static StringView Value(StringView data, SizeType valueOffset, UInt16 length) noexcept
```

按属性头给出的长度取属性值视图（不含填充）。

- 参数 `data`：STUN 属性区字节。
- 参数 `valueOffset`：属性值起始偏移。
- 参数 `length`：属性值长度。
- 返回：属性值视图；越界返回空视图。
#### `StunAttributeParse::Count`（方法）

```cpp
static SizeType Count(StringView data) noexcept
```

统计属性区内的完整属性数量。

- 参数 `data`：STUN 属性区字节。
- 返回：属性数量。
#### `StunAttributeParse::IsMappedAddress`（方法）

```cpp
static bool IsMappedAddress(UInt16 type) noexcept
```

判断属性类型是否为 XOR-MAPPED-ADDRESS 或 MAPPED-ADDRESS。

- 参数 `type`：属性类型。
- 返回：地址类属性返回 true。
#### `StunAttributeParse::PaddedLength`（方法）

```cpp
static UInt16 PaddedLength(UInt16 length) noexcept
```

计算 STUN 属性 4 字节对齐后的填充长度。

- 参数 `length`：原始属性值长度。
- 返回：对齐后长度。
## ASL/Net/SubnetMaskOps.h

#### `SubnetMaskOps`（类型）

```cpp
class SubnetMaskOps final {
```

子网掩码位运算与主机容量工具。

#### `SubnetMaskOps::SubnetMaskOps`（方法）

```cpp
SubnetMaskOps()
```

静态工具类，禁止实例化。

#### `SubnetMaskOps::BitsFromMask`（方法）

```cpp
static Int32 BitsFromMask(UInt32 mask) noexcept
```

统计连续子网掩码中的置位数。

- 参数 `mask`：子网掩码整数。
- 返回：置位数；非连续掩码返回 -1。
#### `SubnetMaskOps::MaskFromBits`（方法）

```cpp
static UInt32 MaskFromBits(Int32 bits) noexcept
```

按前缀位数构造子网掩码。

- 参数 `bits`：前缀位数（0-32）。
- 返回：掩码整数；非法返回 0。
#### `SubnetMaskOps::WildcardMask`（方法）

```cpp
static UInt32 WildcardMask(UInt32 mask) noexcept
```

计算 OSPF 等协议使用的反掩码。

- 参数 `mask`：子网掩码整数。
- 返回：按位取反后的掩码。
#### `SubnetMaskOps::IsContiguousMask`（方法）

```cpp
static bool IsContiguousMask(UInt32 mask) noexcept
```

判断掩码是否为从左到右连续的 1 后接连续的 0。

- 参数 `mask`：待判定掩码。
- 返回：连续掩码返回 true。
#### `SubnetMaskOps::HostCount`（方法）

```cpp
static UInt64 HostCount(Int32 prefix) noexcept
```

计算 CIDR 子网内 IP 总数（含网络与广播地址）。

- 参数 `prefix`：CIDR 前缀长度。
- 返回：地址总数；非法前缀返回 0。
## ASL/Net/Syslog.h

#### `SyslogParameter`（类型）

```cpp
struct SyslogParameter final {
```

结构化数据参数。

#### `SyslogParameter::Name`（字段）

```cpp
std::string Name
```

参数名（PARAM-NAME）。

#### `SyslogParameter::Value`（字段）

```cpp
std::string Value
```

参数值（已反转义）。

#### `SyslogElement`（类型）

```cpp
struct SyslogElement final {
```

结构化数据元素。

#### `SyslogElement::Id`（字段）

```cpp
std::string Id
```

元素标识（SD-ID）。

#### `SyslogElement::Parameters`（字段）

```cpp
std::vector<SyslogParameter> Parameters
```

元素内的参数。

#### `SyslogMessage`（类型）

```cpp
struct SyslogMessage final {
```

一个 Syslog 报文。

#### `SyslogMessage::Priority`（字段）

```cpp
UInt8 Priority = 13
```

原始 PRI（0..191）。

#### `SyslogMessage::Version`（字段）

```cpp
UInt16 Version = 1
```

协议版本（1..999）。

#### `SyslogMessage::Timestamp`（字段）

```cpp
std::string Timestamp = "-"
```

时间戳文本，`-` 表示未提供。

#### `SyslogMessage::HostName`（字段）

```cpp
std::string HostName = "-"
```

主机名，`-` 表示未提供。

#### `SyslogMessage::AppName`（字段）

```cpp
std::string AppName = "-"
```

应用名，`-` 表示未提供。

#### `SyslogMessage::ProcId`（字段）

```cpp
std::string ProcId = "-"
```

进程标识，`-` 表示未提供。

#### `SyslogMessage::MsgId`（字段）

```cpp
std::string MsgId = "-"
```

消息标识，`-` 表示未提供。

#### `SyslogMessage::Elements`（字段）

```cpp
std::vector<SyslogElement> Elements
```

结构化数据元素。

#### `SyslogMessage::Message`（字段）

```cpp
std::string Message
```

消息正文（BOM 已剥离）。

#### `SyslogMessage::Utf8`（字段）

```cpp
bool Utf8 = false
```

消息正文是否为带 BOM 的 UTF-8。

#### `SyslogMessage::Facility`（方法）

```cpp
UInt8 Facility() const noexcept
```

设施号（PRI / 8）。

- 返回：0..23。
#### `SyslogMessage::Severity`（方法）

```cpp
UInt8 Severity() const noexcept
```

严重度（PRI % 8）。

- 返回：0..7。
#### `SyslogCodec`（类型）

```cpp
class SyslogCodec final {
```

Syslog 报文解析与格式化。

#### `SyslogCodec::MaximumSize`（字段）

```cpp
static constexpr SizeType MaximumSize = 1u << 20
```

单报文最大字节数。

#### `SyslogCodec::SyslogCodec`（方法）

```cpp
SyslogCodec()
```

构造 `SyslogCodec`：按参数初始化实例。

#### `SyslogCodec::Parse`（方法）

```cpp
static bool Parse(const char* data, SizeType size, SyslogMessage& message)
```

解析一个 RFC 5424 报文。

- 参数 `data`：报文起始地址。
- 参数 `size`：字节数。
- 参数 `message`：输出；失败时保持原值。
- 返回：符合 RFC 5424 时返回 true。
#### `SyslogCodec::Parse`（方法）

```cpp
static bool Parse(const std::string& text, SyslogMessage& message)
```

解析字符串形式的报文。

- 参数 `text`：报文文本。
- 参数 `message`：输出。
- 返回：符合 RFC 5424 时返回 true。
#### `SyslogCodec::Format`（方法）

```cpp
static bool Format(const SyslogMessage& message, std::string& output)
```

格式化为 RFC 5424 报文。

- 参数 `message`：报文结构。
- 参数 `output`：输出文本（覆盖旧内容）。
- 返回：字段合法时返回 true。
## ASL/Net/TcpFrameFraming.h

#### `TcpFrameFraming`（类型）

```cpp
class TcpFrameFraming final {
```

长度前缀 TCP 帧编解码工具。

#### `TcpFrameFraming::TcpFrameFraming`（方法）

```cpp
TcpFrameFraming()
```

静态工具类，禁止实例化。

#### `TcpFrameFraming::Encode`（方法）

```cpp
static String Encode(StringView payload) noexcept
```

将负载编码为 4 字节大端长度前缀加负载的帧。

- 参数 `payload`：帧负载。
- 返回：完整帧字节串。
#### `TcpFrameFraming::TryDecode`（方法）

```cpp
static bool TryDecode(StringView buffer, StringView& payload, SizeType& consumed) noexcept
```

从接收缓冲尝试解析一帧。

- 参数 `buffer`：累计接收字节。
- 参数 `payload`：输出负载视图。
- 参数 `consumed`：输出已消费字节数。
- 返回：完整帧可用返回 true；数据不足返回 false。
#### `TcpFrameFraming::ReadLength`（方法）

```cpp
static UInt32 ReadLength(StringView buffer) noexcept
```

读取帧头中声明的负载长度。

- 参数 `buffer`：至少含 4 字节帧头的缓冲。
- 返回：负载长度；不足 4 字节返回 0。
#### `TcpFrameFraming::IsWithinLimit`（方法）

```cpp
static bool IsWithinLimit(UInt32 length, UInt32 maxFrameBytes) noexcept
```

判断帧长度是否低于最大帧限制。

- 参数 `length`：声明的帧负载长度。
- 参数 `maxFrameBytes`：允许的最大字节数。
- 返回：未超限返回 true。
#### `TcpFrameFraming::CountCompleteFrames`（方法）

```cpp
static SizeType CountCompleteFrames(StringView buffer) noexcept
```

统计缓冲中可立即解析的完整帧数（不越界）。

- 参数 `buffer`：接收缓冲。
- 返回：完整帧数量。
## ASL/Net/TftpPacket.h

#### `TftpOpcode`（类型）

```cpp
enum class TftpOpcode : UInt16 {
```

TFTP 操作码。

#### `ReadRequest`（枚举值）

```cpp
ReadRequest = 1
```

读请求。

#### `WriteRequest`（枚举值）

```cpp
WriteRequest = 2
```

写请求。

#### `Data`（枚举值）

```cpp
Data = 3
```

数据块。

#### `Acknowledge`（枚举值）

```cpp
Acknowledge = 4
```

确认。

#### `Error`（枚举值）

```cpp
Error = 5
```

错误。

#### `TftpPacket`（类型）

```cpp
struct TftpPacket final {
```

一个 TFTP 报文。

#### `TftpPacket::Opcode`（字段）

```cpp
TftpOpcode Opcode = TftpOpcode::ReadRequest
```

操作码。

#### `TftpPacket::FileName`（字段）

```cpp
std::string FileName
```

文件名（RRQ/WRQ）。

#### `TftpPacket::Mode`（字段）

```cpp
std::string Mode
```

传输模式（RRQ/WRQ）。

#### `TftpPacket::Options`（字段）

```cpp
std::vector<std::pair<std::string, std::string>> Options
```

选项键值对（RRQ/WRQ）。

#### `TftpPacket::Block`（字段）

```cpp
UInt16 Block
```

块号（DATA/ACK）。

#### `TftpPacket::Data`（字段）

```cpp
std::vector<UInt8> Data
```

数据（DATA）。

#### `TftpPacket::ErrorCode`（字段）

```cpp
UInt16 ErrorCode
```

错误码（ERROR）。

#### `TftpPacket::ErrorMessage`（字段）

```cpp
std::string ErrorMessage
```

错误消息（ERROR）。

#### `TftpCodec`（类型）

```cpp
class TftpCodec final {
```

TFTP 报文解析与编码。

#### `TftpCodec::MaximumData`（字段）

```cpp
static constexpr SizeType MaximumData = 65464
```

DATA 负载上限。

#### `TftpCodec::TftpCodec`（方法）

```cpp
TftpCodec()
```

构造 `TftpCodec`：按参数初始化实例。

#### `TftpCodec::Parse`（方法）

```cpp
static bool Parse(const UInt8* data, SizeType size, TftpPacket& packet)
```

解析一个 TFTP 报文。

- 参数 `data`：报文起始地址。
- 参数 `size`：字节数。
- 参数 `packet`：输出；失败时保持原值。
- 返回：操作码与字段均合法时返回 true。
#### `TftpCodec::Write`（方法）

```cpp
static bool Write(const TftpPacket& packet, std::vector<UInt8>& output)
```

编码一个 TFTP 报文。

- 参数 `packet`：报文内容。
- 参数 `output`：输出字节（覆盖旧内容）。
- 返回：字段合法时返回 true。
## ASL/Net/TlsCertFingerprint.h

#### `TlsCertFingerprint`（类型）

```cpp
class TlsCertFingerprint final {
```

TLS 证书指纹格式化与比对工具。

#### `TlsCertFingerprint::TlsCertFingerprint`（方法）

```cpp
TlsCertFingerprint()
```

静态工具类，禁止实例化。

#### `TlsCertFingerprint::FormatSha256`（方法）

```cpp
static String FormatSha256(const UInt8 digest[32]) noexcept
```

将 32 字节 SHA-256 摘要格式化为冒号分隔十六进制指纹。

- 参数 `digest`：32 字节摘要。
- 返回：大写冒号分隔指纹。
#### `TlsCertFingerprint::FormatPinned`（方法）

```cpp
static String FormatPinned(const UInt8 digest[32]) noexcept
```

将摘要格式化为 base64 证书固定值。

- 参数 `digest`：32 字节摘要。
- 返回：Base64 文本。
#### `TlsCertFingerprint::EqualsDigest`（方法）

```cpp
static bool EqualsDigest(const UInt8 a[32], const UInt8 b[32]) noexcept
```

常量时间比较两个 32 字节摘要。

- 参数 `a`：左侧摘要。
- 参数 `b`：右侧摘要。
- 返回：完全相同返回 true。
#### `TlsCertFingerprint::ParseHex`（方法）

```cpp
static bool ParseHex(StringView text, UInt8 digest[32]) noexcept
```

解析冒号分隔或无分隔的十六进制指纹。

- 参数 `text`：指纹文本。
- 参数 `digest`：输出 32 字节摘要。
- 返回：解析成功返回 true。
#### `TlsCertFingerprint::MatchesPinned`（方法）

```cpp
static bool MatchesPinned(const UInt8 digest[32], StringView pinned) noexcept
```

比对摘要与十六进制或 Base64 固定值。

- 参数 `digest`：证书摘要。
- 参数 `pinned`：固定指纹文本。
- 返回：匹配返回 true。
## ASL/Net/TlsCipherSuite.h

#### `TlsCipherSuite`（类型）

```cpp
class TlsCipherSuite final {
```

TLS 加密套件名称解析与分类工具。

#### `TlsCipherSuite::TlsCipherSuite`（方法）

```cpp
TlsCipherSuite()
```

静态工具类，禁止实例化。

#### `TlsCipherSuite::IsKnownSuite`（方法）

```cpp
static bool IsKnownSuite(StringView name) noexcept
```

判断是否为常见 TLS 加密套件名。

- 参数 `name`：套件名，如 TLS_AES_128_GCM_SHA256。
- 返回：已知套件返回 true。
#### `TlsCipherSuite::IsTls13Suite`（方法）

```cpp
static bool IsTls13Suite(StringView name) noexcept
```

判断是否为 TLS 1.3 套件。

- 参数 `name`：套件名。
- 返回：TLS 1.3 套件返回 true。
#### `TlsCipherSuite::IsAead`（方法）

```cpp
static bool IsAead(StringView name) noexcept
```

判断是否使用 AEAD 认证加密模式。

- 参数 `name`：套件名。
- 返回：含 GCM 或 CHACHA20 返回 true。
#### `TlsCipherSuite::KeyBits`（方法）

```cpp
static Int32 KeyBits(StringView name) noexcept
```

从套件名推断对称密钥位数。

- 参数 `name`：套件名。
- 返回：128 或 256；未知返回 0。
#### `TlsCipherSuite::IsWeak`（方法）

```cpp
static bool IsWeak(StringView name) noexcept
```

判断套件是否为已不推荐的弱算法。

- 参数 `name`：套件名。
- 返回：含 RC4、DES、3DES、NULL 或 MD5 返回 true。
## ASL/Net/TurnMessage.h

#### `TurnTransport`（类型）

```cpp
enum class TurnTransport : UInt8 {
```

TURN 传输协议。

#### `Udp`（枚举值）

```cpp
Udp = 17
```

枚举值 `Udp`。

#### `Tcp`（枚举值）

```cpp
Tcp = 6
```

枚举值 `Tcp`。

#### `TurnChannelData`（类型）

```cpp
struct TurnChannelData final {
```

ChannelData 数据面报文。

#### `TurnChannelData::Channel`（字段）

```cpp
UInt16 Channel
```

通道号。

#### `TurnChannelData::Payload`（字段）

```cpp
std::vector<UInt8> Payload
```

载荷。

#### `TurnCodec`（类型）

```cpp
class TurnCodec final {
```

TURN 报文助手。

#### `TurnCodec::ChannelNumberType`（字段）

```cpp
static constexpr UInt16 ChannelNumberType = 0x000C
```

TURN 属性类型。

#### `TurnCodec::LifetimeType`（字段）

```cpp
static constexpr UInt16 LifetimeType = 0x000D
```

字段 `LifetimeType`：保存所属类型的状态。

#### `TurnCodec::XorPeerAddressType`（字段）

```cpp
static constexpr UInt16 XorPeerAddressType = 0x0012
```

字段 `XorPeerAddressType`：保存所属类型的状态。

#### `TurnCodec::DataType`（字段）

```cpp
static constexpr UInt16 DataType = 0x0013
```

字段 `DataType`：保存所属类型的状态。

#### `TurnCodec::XorRelayedAddressType`（字段）

```cpp
static constexpr UInt16 XorRelayedAddressType = 0x0016
```

字段 `XorRelayedAddressType`：保存所属类型的状态。

#### `TurnCodec::EvenPortType`（字段）

```cpp
static constexpr UInt16 EvenPortType = 0x0018
```

字段 `EvenPortType`：保存所属类型的状态。

#### `TurnCodec::RequestedTransportType`（字段）

```cpp
static constexpr UInt16 RequestedTransportType = 0x0019
```

字段 `RequestedTransportType`：保存所属类型的状态。

#### `TurnCodec::RequestedAddressFamilyType`（字段）

```cpp
static constexpr UInt16 RequestedAddressFamilyType = 0x0017
```

字段 `RequestedAddressFamilyType`：保存所属类型的状态。

#### `TurnCodec::TurnCodec`（方法）

```cpp
TurnCodec()
```

构造 `TurnCodec`：按参数初始化实例。

#### `TurnCodec::IsValidChannel`（方法）

```cpp
static bool IsValidChannel(UInt16 channel) noexcept
```

通道号是否合法。

#### `TurnCodec::BuildRequestedTransport`（方法）

```cpp
static StunAttribute BuildRequestedTransport( TurnTransport transport)
```

构造 REQUESTED-TRANSPORT 属性。

#### `TurnCodec::ParseRequestedTransport`（方法）

```cpp
static bool ParseRequestedTransport( const StunAttribute& attribute, TurnTransport& transport) noexcept
```

解析 REQUESTED-TRANSPORT。

#### `TurnCodec::BuildLifetime`（方法）

```cpp
static StunAttribute BuildLifetime(UInt32 seconds)
```

构造 LIFETIME 属性（秒）。

#### `TurnCodec::ParseLifetime`（方法）

```cpp
static bool ParseLifetime(const StunAttribute& attribute, UInt32& seconds) noexcept
```

解析 LIFETIME。

#### `TurnCodec::BuildChannelNumber`（方法）

```cpp
static bool BuildChannelNumber(UInt16 channel, StunAttribute& attribute)
```

构造 CHANNEL-NUMBER 属性；通道号非法返回 false。

#### `TurnCodec::ParseChannelNumber`（方法）

```cpp
static bool ParseChannelNumber( const StunAttribute& attribute, UInt16& channel) noexcept
```

解析 CHANNEL-NUMBER。

#### `TurnCodec::BuildEvenPort`（方法）

```cpp
static StunAttribute BuildEvenPort(bool reserveNext)
```

构造 EVEN-PORT 属性。

#### `TurnCodec::BuildRequestedAddressFamily`（方法）

```cpp
static StunAttribute BuildRequestedAddressFamily(bool ipv6)
```

构造 REQUESTED-ADDRESS-FAMILY 属性。

#### `TurnCodec::BuildXorPeerAddress`（方法）

```cpp
static StunAttribute BuildXorPeerAddress( const UInt8* address, bool ipv6, UInt16 port, const std::array<UInt8, 12>& transactionId)
```

构造 XOR-PEER-ADDRESS 属性。

#### `TurnCodec::ParseXorPeerAddress`（方法）

```cpp
static bool ParseXorPeerAddress( const StunAttribute& attribute, const std::array<UInt8, 12>& transactionId, bool& ipv6, std::array<UInt8, 16>& address, UInt16& port) noexcept
```

解析 XOR-PEER-ADDRESS。

#### `TurnCodec::BuildData`（方法）

```cpp
static StunAttribute BuildData( const std::vector<UInt8>& payload)
```

构造 DATA 属性。

#### `TurnCodec::BuildAllocateRequest`（方法）

```cpp
static StunMessage BuildAllocateRequest( const std::array<UInt8, 12>& transactionId, UInt32 lifetimeSeconds, TurnTransport transport = TurnTransport::Udp)
```

构造 Allocate Request。

#### `TurnCodec::BuildRefreshRequest`（方法）

```cpp
static StunMessage BuildRefreshRequest( const std::array<UInt8, 12>& transactionId, UInt32 lifetimeSeconds)
```

构造 Refresh Request。

#### `TurnCodec::BuildSendIndication`（方法）

```cpp
static StunMessage BuildSendIndication( const std::array<UInt8, 12>& transactionId, const UInt8* peerAddress, bool ipv6, UInt16 peerPort, const std::vector<UInt8>& payload)
```

构造 Send Indication。

#### `TurnCodec::BuildChannelBindRequest`（方法）

```cpp
static bool BuildChannelBindRequest( const std::array<UInt8, 12>& transactionId, UInt16 channel, const UInt8* peerAddress, bool ipv6, UInt16 peerPort, StunMessage& message)
```

构造 ChannelBind Request。

#### `TurnCodec::ParseDataIndication`（方法）

```cpp
static bool ParseDataIndication( const StunMessage& message, const std::array<UInt8, 12>& transactionId, bool& ipv6, std::array<UInt8, 16>& peer, UInt16& port, std::vector<UInt8>& payload) noexcept
```

解析 Data Indication。

#### `TurnCodec::EncodeChannelData`（方法）

```cpp
static std::vector<UInt8> EncodeChannelData(UInt16 channel, const std::vector<UInt8>& payload)
```

构造 ChannelData（带 4 字节对齐填充）。

#### `TurnCodec::DecodeChannelData`（方法）

```cpp
static bool DecodeChannelData(const UInt8* data, SizeType size, TurnChannelData& message, SizeType& consumed) noexcept
```

解析 ChannelData（接受带/不带填充）。

## ASL/Net/Uri.h

#### `Uri`（类型）

```cpp
class Uri {
```

类型 `Uri`：职责与用法见下列公开成员。

#### `Uri::Uri`（方法）

```cpp
Uri() noexcept : port(-1) , valid(false)
```

提供 `Uri` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Uri::Uri`（方法）

```cpp
explicit Uri(const String& text) : port(-1) , valid(false)
```

提供 `Uri` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Uri::Uri`（方法）

```cpp
explicit Uri(const char* text) : Uri(String(text))
```

提供 `Uri` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Uri::TryCreate`（方法）

```cpp
static bool TryCreate(const String& text, Uri& result)
```

尝试完成 `TryCreate` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Uri::IsAbsoluteUri`（方法）

```cpp
bool IsAbsoluteUri() const noexcept
```

判断 `IsAbsoluteUri` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Uri::Scheme`（方法）

```cpp
const String& Scheme() const noexcept
```

提供 `Scheme` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Uri::Host`（方法）

```cpp
const String& Host() const noexcept
```

提供 `Host` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Uri::UserInfo`（方法）

```cpp
const String& UserInfo() const noexcept
```

提供 `UserInfo` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Uri::AbsolutePath`（方法）

```cpp
const String& AbsolutePath() const noexcept
```

提供 `AbsolutePath` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Uri::Query`（方法）

```cpp
const String& Query() const noexcept
```

提供 `Query` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Uri::Fragment`（方法）

```cpp
const String& Fragment() const noexcept
```

提供 `Fragment` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Uri::Port`（方法）

```cpp
int Port() const noexcept
```

显式端口；未写时返回 scheme 的默认端口（未知 scheme 返回 -1）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Uri::IsDefaultPort`（方法）

```cpp
bool IsDefaultPort() const noexcept
```

判断 `IsDefaultPort` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Uri::Authority`（方法）

```cpp
String Authority() const
```

提供 `Authority` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Uri::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Uri::Resolve`（方法）

```cpp
Uri Resolve(const String& relative) const
```

按 RFC 3986 §5.2 的规则合并相对引用

- 参数 `relative`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Uri::RemoveDotSegments`（方法）

```cpp
static String RemoveDotSegments(const String& path)
```

按 RFC 3986 §5.2.4 去掉 "." 与 ".." 段

- 参数 `path`：文件或路径字符串。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Uri::EscapeDataString`（方法）

```cpp
static String EscapeDataString(const String& text)
```

对查询/路径片段做百分号编码（保留 RFC 3986 的非保留字符）

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Uri::UnescapeDataString`（方法）

```cpp
static String UnescapeDataString(const String& text)
```

还原百分号编码；非法转义原样保留

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Net/UriBuilder.h

#### `UriBuilder`（类型）

```cpp
class UriBuilder {
```

类型 `UriBuilder`：职责与用法见下列公开成员。

#### `UriBuilder::UriBuilder`（方法）

```cpp
UriBuilder() : schemeValue("http") , hostValue("localhost") , portValue(-1) , pathValue("/")
```

默认构造：http://localhost/

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::UriBuilder`（方法）

```cpp
explicit UriBuilder(const String& uri) : schemeValue("http") , hostValue("localhost") , portValue(-1) , pathValue("/")
```

提供 `UriBuilder` 相关的功能；具体语义见实现。

- 参数 `uri`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::UriBuilder`（方法）

```cpp
explicit UriBuilder(const char* uri) : UriBuilder(String(uri))
```

提供 `UriBuilder` 相关的功能；具体语义见实现。

- 参数 `uri`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::UriBuilder`（方法）

```cpp
explicit UriBuilder(const Uri& uri) : schemeValue("http") , hostValue("localhost") , portValue(-1) , pathValue("/")
```

提供 `UriBuilder` 相关的功能；具体语义见实现。

- 参数 `uri`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::UriBuilder`（方法）

```cpp
UriBuilder(const String& scheme, const String& host, int port, const String& path, const String& extraValue) : schemeValue("http") , hostValue("localhost") , portValue(-1) , pathValue("/")
```

.NET 的五参数构造：extraValue 以 '#' 开头是 fragment，以 '?' 开头是 query

#### `UriBuilder::UriBuilder`（方法）

```cpp
UriBuilder(const String& scheme, const String& host, int port, const String& path) : UriBuilder(scheme, host, port, path, String())
```

提供 `UriBuilder` 相关的功能；具体语义见实现。

- 参数 `scheme`：其类型与用途由方法签名决定。
- 参数 `host`：其类型与用途由方法签名决定。
- 参数 `port`：其类型与用途由方法签名决定。
- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::UriBuilder`（方法）

```cpp
UriBuilder(const String& scheme, const String& host, int port) : UriBuilder(scheme, host, port, String("/"))
```

提供 `UriBuilder` 相关的功能；具体语义见实现。

- 参数 `scheme`：其类型与用途由方法签名决定。
- 参数 `host`：其类型与用途由方法签名决定。
- 参数 `port`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::UriBuilder`（方法）

```cpp
UriBuilder(const String& scheme, const String& host) : UriBuilder(scheme, host, -1)
```

提供 `UriBuilder` 相关的功能；具体语义见实现。

- 参数 `scheme`：其类型与用途由方法签名决定。
- 参数 `host`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::Scheme`（方法）

```cpp
const String& Scheme() const noexcept
```

提供 `Scheme` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::SetScheme`（方法）

```cpp
void SetScheme(const String& value)
```

设置 `SetScheme` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::Host`（方法）

```cpp
const String& Host() const noexcept
```

提供 `Host` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::SetHost`（方法）

```cpp
void SetHost(const String& value)
```

设置 `SetHost` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::Port`（方法）

```cpp
int Port() const noexcept
```

提供 `Port` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::SetPort`（方法）

```cpp
void SetPort(int value)
```

设置 `SetPort` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::Path`（方法）

```cpp
const String& Path() const noexcept
```

提供 `Path` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::SetPath`（方法）

```cpp
void SetPath(const String& value)
```

设置 `SetPath` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::Query`（方法）

```cpp
String Query() const
```

非空时返回带前导 '?' 的查询串

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::SetQuery`（方法）

```cpp
void SetQuery(const String& value)
```

设置 `SetQuery` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::Fragment`（方法）

```cpp
String Fragment() const
```

非空时返回带前导 '#' 的片段

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::SetFragment`（方法）

```cpp
void SetFragment(const String& value)
```

设置 `SetFragment` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::UserName`（方法）

```cpp
const String& UserName() const noexcept
```

提供 `UserName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::SetUserName`（方法）

```cpp
void SetUserName(const String& value)
```

设置 `SetUserName` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::Password`（方法）

```cpp
const String& Password() const noexcept
```

提供 `Password` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::SetPassword`（方法）

```cpp
void SetPassword(const String& value)
```

设置 `SetPassword` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriBuilder::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `UriBuilder::ToUri`（方法）

```cpp
Uri ToUri() const
```

提供 `ToUri` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `UriBuilder::GetUri`（方法）

```cpp
Uri GetUri() const
```

对应 .NET 的 .Uri 属性（C++ 里不能与类型同名，另留 ToUri 别名）

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `UriBuilder::Equals`（方法）

```cpp
bool Equals(const UriBuilder& other) const
```

提供 `Equals` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `UriBuilder::operator`（方法）

```cpp
bool operator==(const UriBuilder& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `UriBuilder::operator`（方法）

```cpp
bool operator!=(const UriBuilder& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `UriBuilder::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const noexcept
```

获取 `GetHashCode` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
## ASL/Net/UrlAuthorityParse.h

#### `UrlAuthorityParse`（类型）

```cpp
class UrlAuthorityParse final {
```

URI authority 拆分与校验工具。

#### `UrlAuthorityParse::UrlAuthorityParse`（方法）

```cpp
UrlAuthorityParse()
```

静态工具类，禁止实例化。

#### `UrlAuthorityParse::Split`（方法）

```cpp
static bool Split(StringView authority, String& userinfo, String& host, UInt16& port) noexcept
```

拆分 authority 为用户信息、主机与端口。

- 参数 `authority`：authority 文本。
- 参数 `userinfo`：输出用户信息。
- 参数 `host`：输出主机。
- 参数 `port`：输出端口。
- 返回：拆分成功返回 true。
#### `UrlAuthorityParse::HasUserInfo`（方法）

```cpp
static bool HasUserInfo(StringView authority) noexcept
```

判断 authority 是否含用户信息。

- 参数 `authority`：authority 文本。
- 返回：含 at 符号返回 true。
#### `UrlAuthorityParse::HostOnly`（方法）

```cpp
static String HostOnly(StringView authority) noexcept
```

提取不含用户信息、方括号与端口的主机名。

- 参数 `authority`：authority 文本。
- 返回：主机名；非法返回空串。
#### `UrlAuthorityParse::PortOnly`（方法）

```cpp
static UInt16 PortOnly(StringView authority) noexcept
```

提取 authority 中显式指定的端口。

- 参数 `authority`：authority 文本。
- 返回：端口号；未指定或非法返回 0。
#### `UrlAuthorityParse::IsValidPortText`（方法）

```cpp
static bool IsValidPortText(StringView text) noexcept
```

校验端口文本合法性。

- 参数 `text`：端口文本。
- 返回：合法返回 true。
## ASL/Net/UrlBaseResolve.h

#### `UrlBaseResolve`（类型）

```cpp
class UrlBaseResolve final {
```

相对 URI 解析与同源判断工具。

#### `UrlBaseResolve::UrlBaseResolve`（方法）

```cpp
UrlBaseResolve()
```

静态工具类，禁止实例化。

#### `UrlBaseResolve::IsAbsolute`（方法）

```cpp
static bool IsAbsolute(StringView uri) noexcept
```

判断 URI 是否带有合法 scheme。

- 参数 `uri`：URI 文本。
- 返回：绝对 URI 返回 true。
#### `UrlBaseResolve::StripQueryAndFragment`（方法）

```cpp
static String StripQueryAndFragment(StringView uri) noexcept
```

去除 URI 中的查询串与片段。

- 参数 `uri`：完整 URI。
- 返回：不含查询与片段的 URI。
#### `UrlBaseResolve::DirectoryOf`（方法）

```cpp
static String DirectoryOf(StringView uri) noexcept
```

返回基础 URI 的目录部分（到最后一个斜杠为止）。

- 参数 `uri`：基础 URI。
- 返回：目录 URI 文本。
#### `UrlBaseResolve::Resolve`（方法）

```cpp
static String Resolve(StringView base, StringView relative) noexcept
```

按 RFC3986 基础规则解析相对 URI 引用。

- 参数 `base`：基础绝对 URI。
- 参数 `relative`：相对引用。
- 返回：解析后的绝对 URI。
#### `UrlBaseResolve::SameOrigin`（方法）

```cpp
static bool SameOrigin(StringView a, StringView b) noexcept
```

判断两个 URI 是否同源。

- 参数 `a`：URI A。
- 参数 `b`：URI B。
- 返回：同源返回 true。
## ASL/Net/UrlDecodeKernels.h

#### `UrlDecodeKernels`（类型）

```cpp
class UrlDecodeKernels final {
```

URL 组件百分号编解码内核内核。

#### `UrlDecodeKernels::UrlDecodeKernels`（方法）

```cpp
UrlDecodeKernels()
```

静态类，禁止实例化。

#### `UrlDecodeKernels::IsUnreserved`（方法）

```cpp
static bool IsUnreserved(char ch) noexcept
```

判断 URL 非保留字符。

- 参数 `ch`：待判断字符。
- 返回：无需编码返回 true。
#### `UrlDecodeKernels::EncodeComponent`（方法）

```cpp
static bool EncodeComponent(StringView text, String& output)
```

按百分号编码非保留字符以外字节。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：始终成功，返回 true。
#### `UrlDecodeKernels::DecodeComponent`（方法）

```cpp
static bool DecodeComponent(StringView text, String& output)
```

解码 URL 百分号序列，加号保留原样。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：序列合法返回 true。
## ASL/Net/UrlEmailParse.h

#### `UrlEmailParse`（类型）

```cpp
class UrlEmailParse final {
```

mailto URI 与邮箱地址解析工具。

#### `UrlEmailParse::UrlEmailParse`（方法）

```cpp
UrlEmailParse()
```

静态工具类，禁止实例化。

#### `UrlEmailParse::ParseMailto`（方法）

```cpp
static bool ParseMailto(StringView uri, String& address, String& subject) noexcept
```

解析 mailto URI 与 subject 查询参数。

- 参数 `uri`：mailto 文本。
- 参数 `address`：输出邮箱地址。
- 参数 `subject`：输出主题。
- 返回：解析成功返回 true。
#### `UrlEmailParse::SplitAddress`（方法）

```cpp
static bool SplitAddress(StringView email, String& local, String& domain) noexcept
```

拆分邮箱地址本地部分与域名。

- 参数 `email`：邮箱地址。
- 参数 `local`：输出本地部分。
- 参数 `domain`：输出域名。
- 返回：存在唯一 at 符号且两侧非空返回 true。
#### `UrlEmailParse::IsValidAddress`（方法）

```cpp
static bool IsValidAddress(StringView email) noexcept
```

执行邮箱地址的基础语法校验。

- 参数 `email`：邮箱地址。
- 返回：本地部分与域名合法返回 true。
#### `UrlEmailParse::BuildMailto`（方法）

```cpp
static String BuildMailto(StringView address, StringView subject) noexcept
```

构造 mailto URI，必要时百分号编码主题。

- 参数 `address`：邮箱地址。
- 参数 `subject`：主题文本。
- 返回：mailto URI。
#### `UrlEmailParse::ExtractParam`（方法）

```cpp
static StringView ExtractParam(StringView query, StringView key) noexcept
```

从查询串中提取指定键的原始值。

- 参数 `query`：查询串。
- 参数 `key`：参数名。
- 返回：参数值视图；未找到返回空视图。
## ASL/Net/UrlFragmentParse.h

#### `UrlFragmentParse`（类型）

```cpp
class UrlFragmentParse final {
```

URI 片段解析与剔除工具。

#### `UrlFragmentParse::UrlFragmentParse`（方法）

```cpp
UrlFragmentParse()
```

静态工具类，禁止实例化。

#### `UrlFragmentParse::Extract`（方法）

```cpp
static StringView Extract(StringView uri) noexcept
```

提取 URI 中井号后的片段视图。

- 参数 `uri`：完整 URI。
- 返回：片段视图；无片段返回空视图。
#### `UrlFragmentParse::Strip`（方法）

```cpp
static String Strip(StringView uri) noexcept
```

返回去掉片段部分的 URI 文本。

- 参数 `uri`：完整 URI。
- 返回：不含片段的 URI。
#### `UrlFragmentParse::KeyValue`（方法）

```cpp
static StringView KeyValue(StringView fragment, StringView key) noexcept
```

在查询样式的片段中按键取值。

- 参数 `fragment`：片段文本。
- 参数 `key`：参数名。
- 返回：参数值视图；未找到返回空视图。
#### `UrlFragmentParse::ParamCount`（方法）

```cpp
static SizeType ParamCount(StringView fragment) noexcept
```

统计片段中的参数个数。

- 参数 `fragment`：片段文本。
- 返回：参数个数。
#### `UrlFragmentParse::HasFragment`（方法）

```cpp
static bool HasFragment(StringView uri) noexcept
```

判断 URI 是否含非空片段。

- 参数 `uri`：完整 URI。
- 返回：含非空片段返回 true。
## ASL/Net/UrlHostExtract.h

#### `UrlHostExtract`（类型）

```cpp
class UrlHostExtract final {
```

URL 主机提取工具。

#### `UrlHostExtract::UrlHostExtract`（方法）

```cpp
UrlHostExtract()
```

静态类，禁止实例化。

#### `UrlHostExtract::Extract`（方法）

```cpp
static bool Extract(StringView url, String& host)
```

从含 scheme:// 的 URL 提取主机名。

- 参数 `url`：绝对 URL 文本。
- 参数 `host`：输出主机（IPv6 不含方括号）。
- 返回：含合法 scheme 与主机返回 true。
## ASL/Net/UrlHostLabelCheck.h

#### `UrlHostLabelCheck`（类型）

```cpp
class UrlHostLabelCheck final {
```

DNS 主机名标签合法性校验工具。

#### `UrlHostLabelCheck::UrlHostLabelCheck`（方法）

```cpp
UrlHostLabelCheck()
```

静态工具类，禁止实例化。

#### `UrlHostLabelCheck::IsValidLabel`（方法）

```cpp
static bool IsValidLabel(StringView label) noexcept
```

按 LDH 规则校验单个主机名标签。

- 参数 `label`：标签文本。
- 返回：长度 1-63 且首尾为字母数字、中间可含连字符返回 true。
#### `UrlHostLabelCheck::IsValidHostname`（方法）

```cpp
static bool IsValidHostname(StringView host) noexcept
```

校验完整主机名（允许单个结尾根点）。

- 参数 `host`：主机名文本。
- 返回：合法返回 true。
#### `UrlHostLabelCheck::LabelCount`（方法）

```cpp
static SizeType LabelCount(StringView host) noexcept
```

统计主机名标签数量（忽略结尾根点）。

- 参数 `host`：主机名文本。
- 返回：标签数量。
#### `UrlHostLabelCheck::TotalLength`（方法）

```cpp
static SizeType TotalLength(StringView host) noexcept
```

返回主机名去除结尾根点后的长度。

- 参数 `host`：主机名文本。
- 返回：有效长度。
#### `UrlHostLabelCheck::IsIpv4Literal`（方法）

```cpp
static bool IsIpv4Literal(StringView host) noexcept
```

判断主机名是否为 IPv4 字面量。

- 参数 `host`：主机名文本。
- 返回：是 IPv4 字面量返回 true。
## ASL/Net/UrlPathCombine.h

#### `UrlPathCombine`（类型）

```cpp
class UrlPathCombine final {
```

URL 路径拼接与点段规范化工具。

#### `UrlPathCombine::UrlPathCombine`（方法）

```cpp
UrlPathCombine()
```

静态工具类，禁止实例化。

#### `UrlPathCombine::Normalize`（方法）

```cpp
static String Normalize(StringView path) noexcept
```

按 RFC3986 remove_dot_segments 规范化路径。

- 参数 `path`：路径文本。
- 返回：规范化后的路径。
#### `UrlPathCombine::Join`（方法）

```cpp
static String Join(StringView base, StringView child) noexcept
```

以 base 为基准拼接相对路径并规范化。

- 参数 `base`：基础路径。
- 参数 `child`：相对路径。
- 返回：拼接后的规范路径。
#### `UrlPathCombine::HasTraversal`（方法）

```cpp
static bool HasTraversal(StringView path) noexcept
```

检测路径中是否存在会越过根目录的上行段。

- 参数 `path`：待检测路径。
- 返回：存在越界上行段返回 true。
#### `UrlPathCombine::EndsWithSlash`（方法）

```cpp
static bool EndsWithSlash(StringView path) noexcept
```

判断路径是否以斜杠结尾。

- 参数 `path`：路径文本。
- 返回：以斜杠结尾返回 true。
#### `UrlPathCombine::SegmentCount`（方法）

```cpp
static SizeType SegmentCount(StringView path) noexcept
```

统计规范化路径中的非空路径段数。

- 参数 `path`：路径文本。
- 返回：路径段数量。
## ASL/Net/UrlPathNormalize.h

#### `UrlPathNormalize`（类型）

```cpp
class UrlPathNormalize final {
```

URL 路径点段规范化工具。

#### `UrlPathNormalize::UrlPathNormalize`（方法）

```cpp
UrlPathNormalize()
```

静态类，禁止实例化。

#### `UrlPathNormalize::Normalize`（方法）

```cpp
static SizeType Normalize(StringView path, String& output)
```

按 RFC 3986 移除点段并折叠重复斜杠。

- 参数 `path`：输入路径。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `UrlPathNormalize::IsAbsolute`（方法）

```cpp
static bool IsAbsolute(StringView path) noexcept
```

判断路径是否以斜杠开头。

- 参数 `path`：输入路径。
- 返回：绝对路径返回 true。
#### `UrlPathNormalize::SegmentCount`（方法）

```cpp
static SizeType SegmentCount(StringView path) noexcept
```

统计非空段数量。

- 参数 `path`：输入路径。
- 返回：段数量。
#### `UrlPathNormalize::HasDotSegments`（方法）

```cpp
static bool HasDotSegments(StringView path) noexcept
```

判断路径是否含 '.' 或 '..' 段。

- 参数 `path`：输入路径。
- 返回：含点段返回 true。
#### `UrlPathNormalize::FileName`（方法）

```cpp
static StringView FileName(StringView path) noexcept
```

提取路径最后一个非空段。

- 参数 `path`：输入路径。
- 返回：末段视图。
## ASL/Net/UrlPercentDecode.h

#### `UrlPercentDecode`（类型）

```cpp
class UrlPercentDecode final {
```

URL 百分号解码工具。

#### `UrlPercentDecode::UrlPercentDecode`（方法）

```cpp
UrlPercentDecode()
```

静态类，禁止实例化。

#### `UrlPercentDecode::Decode`（方法）

```cpp
static bool Decode(StringView text, String& output)
```

解码 URL 百分号编码，同时把加号转换为空格。

- 参数 `text`：编码文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：编码合法返回 true；失败时清空输出并返回 false。
## ASL/Net/UrlPercentFast.h

#### `UrlPercentFast`（类型）

```cpp
class UrlPercentFast final {
```

URL 百分号编解码工具。

#### `UrlPercentFast::UrlPercentFast`（方法）

```cpp
UrlPercentFast()
```

静态工具类，禁止实例化。

#### `UrlPercentFast::Encode`（方法）

```cpp
static String Encode(StringView text, bool plusForSpace) noexcept
```

对 URL 组件做百分号编码。

- 参数 `text`：原始文本。
- 参数 `plusForSpace`：是否将空格编码为加号。
- 返回：编码后的 ASCII 文本。
#### `UrlPercentFast::Decode`（方法）

```cpp
static String Decode(StringView text, bool plusToSpace) noexcept
```

解码百分号转义序列。

- 参数 `text`：编码文本。
- 参数 `plusToSpace`：是否将加号还原为空格。
- 返回：解码后的文本；非法转义保持原样。
#### `UrlPercentFast::NeedsEncoding`（方法）

```cpp
static bool NeedsEncoding(StringView text) noexcept
```

判断文本是否包含需要百分号编码的字节。

- 参数 `text`：原始文本。
- 返回：需要编码返回 true。
#### `UrlPercentFast::HexValue`（方法）

```cpp
static Int32 HexValue(char ch) noexcept
```

将单个十六进制字符转换为 0-15 数值。

- 参数 `ch`：十六进制字符。
- 返回：数值；非法字符返回 -1。
#### `UrlPercentFast::CountEscapes`（方法）

```cpp
static SizeType CountEscapes(StringView text) noexcept
```

统计合法的百分号转义序列数量。

- 参数 `text`：编码文本。
- 返回：合法转义数量。
## ASL/Net/UrlPortNormalize.h

#### `UrlPortNormalize`（类型）

```cpp
class UrlPortNormalize final {
```

URL 默认端口归一化工具。

#### `UrlPortNormalize::UrlPortNormalize`（方法）

```cpp
UrlPortNormalize()
```

静态类，禁止实例化。

#### `UrlPortNormalize::Normalize`（方法）

```cpp
static UInt16 Normalize(StringView scheme, UInt16 port)
```

按协议补全或保留端口号；未知协议保留原端口。

- 参数 `scheme`：协议名（大小写不敏感）。
- 参数 `port`：输入端口，0 表示未指定。
- 返回：归一化后的端口，无法确定时返回 0。
## ASL/Net/UrlQueryHasKey.h

#### `UrlQueryHasKey`（类型）

```cpp
class UrlQueryHasKey final {
```

查询串键存在检测工具。

#### `UrlQueryHasKey::UrlQueryHasKey`（方法）

```cpp
UrlQueryHasKey()
```

静态类，禁止实例化。

#### `UrlQueryHasKey::Contains`（方法）

```cpp
static bool Contains(StringView query, StringView key)
```

判断查询串中是否存在指定键，忽略开头的问号。

- 参数 `query`：查询串，可带或不带 '?' 前缀。
- 参数 `key`：待检测的键名。
- 返回：键存在返回 true。
## ASL/Net/UrlQueryMerge.h

#### `UrlQueryMerge`（类型）

```cpp
class UrlQueryMerge final {
```

URL 查询串增删改查工具。

#### `UrlQueryMerge::UrlQueryMerge`（方法）

```cpp
UrlQueryMerge()
```

静态工具类，禁止实例化。

#### `UrlQueryMerge::Append`（方法）

```cpp
static String Append(StringView query, StringView key, StringView value) noexcept
```

向查询串追加一个键值对，保留已有重复键。

- 参数 `query`：原查询串（可不含前导问号）。
- 参数 `key`：参数名。
- 参数 `value`：参数值。
- 返回：追加后的查询串。
#### `UrlQueryMerge::Set`（方法）

```cpp
static String Set(StringView query, StringView key, StringView value) noexcept
```

设置查询参数，覆盖首个同名键并移除其余同名键。

- 参数 `query`：原查询串。
- 参数 `key`：参数名。
- 参数 `value`：参数值。
- 返回：更新后的查询串。
#### `UrlQueryMerge::Remove`（方法）

```cpp
static String Remove(StringView query, StringView key) noexcept
```

移除查询串中所有同名参数。

- 参数 `query`：原查询串。
- 参数 `key`：参数名。
- 返回：移除后的查询串。
#### `UrlQueryMerge::Count`（方法）

```cpp
static SizeType Count(StringView query) noexcept
```

统计查询串中的键值对个数。

- 参数 `query`：查询串。
- 返回：非空键值对数量。
#### `UrlQueryMerge::HasKey`（方法）

```cpp
static bool HasKey(StringView query, StringView key) noexcept
```

判断查询串是否包含指定参数名。

- 参数 `query`：查询串。
- 参数 `key`：参数名。
- 返回：包含返回 true。
## ASL/Net/UrlQuerySort.h

#### `UrlQuerySort`（类型）

```cpp
class UrlQuerySort final {
```

URL 查询串排序与去重工具。

#### `UrlQuerySort::UrlQuerySort`（方法）

```cpp
UrlQuerySort()
```

静态工具类，禁止实例化。

#### `UrlQuerySort::Sort`（方法）

```cpp
static String Sort(StringView query) noexcept
```

按键名字典序稳定排序查询串。

- 参数 `query`：查询串（不含前导问号）。
- 返回：排序后的查询串。
#### `UrlQuerySort::KeysEqual`（方法）

```cpp
static bool KeysEqual(StringView a, StringView b) noexcept
```

判断两个查询串是否包含相同键集合（忽略顺序与值）。

- 参数 `a`：查询串 A。
- 参数 `b`：查询串 B。
- 返回：键集合相同返回 true。
#### `UrlQuerySort::CountUniqueKeys`（方法）

```cpp
static SizeType CountUniqueKeys(StringView query) noexcept
```

统计查询串中不同键的个数。

- 参数 `query`：查询串。
- 返回：唯一键数量。
#### `UrlQuerySort::FirstValue`（方法）

```cpp
static StringView FirstValue(StringView query, StringView key) noexcept
```

取查询串中指定键的第一个值。

- 参数 `query`：查询串。
- 参数 `key`：参数名。
- 返回：值视图；未找到返回空视图。
#### `UrlQuerySort::ToEntries`（方法）

```cpp
static void ToEntries(StringView query, Collections::List<std::pair<String, String>>& out) noexcept
```

将查询串解析为键值对列表。

- 参数 `query`：查询串。
- 参数 `out`：输出键值对列表（追加）。
- 返回：无返回值。
## ASL/Net/UrlScanKernels.h

#### `UrlScanKernels`（类型）

```cpp
class UrlScanKernels final {
```

URL 百分号编码与结构扫描内核工具。

#### `UrlScanKernels::UrlScanKernels`（方法）

```cpp
UrlScanKernels()
```

静态类，禁止实例化。

#### `UrlScanKernels::PercentEncode`（方法）

```cpp
static SizeType PercentEncode(StringView input, String& output, bool encodeSlash = false)
```

对 URL 文本做百分号编码。

- 参数 `input`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 参数 `encodeSlash`：是否编码 '/'。
- 返回：输出字节数。
#### `UrlScanKernels::PercentDecode`（方法）

```cpp
static bool PercentDecode(StringView input, String& output)
```

百分号解码（'+' 保持字面量）。

- 参数 `input`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：编码合法返回 true。
#### `UrlScanKernels::HasScheme`（方法）

```cpp
static bool HasScheme(StringView url) noexcept
```

判断 URL 是否带合法协议前缀。

- 参数 `url`：URL 文本。
- 返回：存在协议返回 true。
#### `UrlScanKernels::ExtractPath`（方法）

```cpp
static StringView ExtractPath(StringView url) noexcept
```

提取 URL 的路径部分。

- 参数 `url`：URL 文本。
- 返回：路径视图；不存在返回空视图。
#### `UrlScanKernels::ExtractQuery`（方法）

```cpp
static StringView ExtractQuery(StringView url) noexcept
```

提取 URL 的查询串（不含 '?'）。

- 参数 `url`：URL 文本。
- 返回：查询串视图。
## ASL/Net/UrlSchemeScan.h

#### `UrlSchemeScan`（类型）

```cpp
class UrlSchemeScan final {
```

URL 组成部件的零拷贝定位。

- 说明：只扫描一遍：先找 "://"，再找路径/查询/片段的起点， 输出全部是 (偏移, 长度)，调用方按需切片，不做字符串分配。
#### `UrlSchemeScan::Parts`（类型）

```cpp
struct Parts {
```

各部分在原文中的位置。

#### `UrlSchemeScan::Parts::SchemeOffset`（字段）

```cpp
SizeType SchemeOffset
```

方案（如 https）偏移。

#### `UrlSchemeScan::Parts::SchemeLength`（字段）

```cpp
SizeType SchemeLength
```

方案长度。

#### `UrlSchemeScan::Parts::AuthorityOffset`（字段）

```cpp
SizeType AuthorityOffset
```

主机（含端口）偏移。

#### `UrlSchemeScan::Parts::AuthorityLength`（字段）

```cpp
SizeType AuthorityLength
```

主机（含端口）长度。

#### `UrlSchemeScan::Parts::PathOffset`（字段）

```cpp
SizeType PathOffset
```

路径偏移（不含查询）。

#### `UrlSchemeScan::Parts::PathLength`（字段）

```cpp
SizeType PathLength
```

路径长度。

#### `UrlSchemeScan::Parts::QueryOffset`（字段）

```cpp
SizeType QueryOffset
```

查询串偏移（不含 '?'）。

#### `UrlSchemeScan::Parts::QueryLength`（字段）

```cpp
SizeType QueryLength
```

查询串长度。

#### `UrlSchemeScan::Parts::HasAuthority`（字段）

```cpp
bool HasAuthority = false
```

是否带 "://" 分隔。

#### `UrlSchemeScan::UrlSchemeScan`（方法）

```cpp
UrlSchemeScan()
```

静态类，禁止实例化。

#### `UrlSchemeScan::Scan`（方法）

```cpp
static Parts Scan(const char* url, SizeType length) noexcept
```

解析 URL 部件位置。

- 参数 `url`：URL 文本。
- 参数 `length`：长度。
- 返回：部件位置；缺少方案分隔时 HasAuthority 为 false。
#### `UrlSchemeScan::SchemeIs`（方法）

```cpp
static bool SchemeIs(const char* url, SizeType length, const char* scheme) noexcept
```

判断方案是否为给定值（大小写不敏感）。

- 参数 `url`：URL 文本。
- 参数 `length`：长度。
- 参数 `scheme`：待比较的方案。
- 返回：相同返回 true。
## ASL/Net/UrlSchemeValidate.h

#### `UrlSchemeValidate`（类型）

```cpp
class UrlSchemeValidate final {
```

URI scheme 校验与默认端口工具。

#### `UrlSchemeValidate::UrlSchemeValidate`（方法）

```cpp
UrlSchemeValidate()
```

静态工具类，禁止实例化。

#### `UrlSchemeValidate::IsValidScheme`（方法）

```cpp
static bool IsValidScheme(StringView scheme) noexcept
```

按 RFC3986 校验 scheme 语法。

- 参数 `scheme`：协议名文本。
- 返回：首字符为字母且仅含字母、数字、加号、点、连字符返回 true。
#### `UrlSchemeValidate::IsHierarchical`（方法）

```cpp
static bool IsHierarchical(StringView scheme) noexcept
```

判断是否为常见分层 URI scheme。

- 参数 `scheme`：协议名文本。
- 返回：分层 scheme 返回 true。
#### `UrlSchemeValidate::DefaultPort`（方法）

```cpp
static UInt16 DefaultPort(StringView scheme) noexcept
```

返回 scheme 对应的标准默认端口。

- 参数 `scheme`：协议名文本。
- 返回：默认端口；未知返回 0。
#### `UrlSchemeValidate::EqualsAscii`（方法）

```cpp
static bool EqualsAscii(StringView a, StringView b) noexcept
```

ASCII 大小写不敏感比较 URI 字符串。

- 参数 `a`：左侧文本。
- 参数 `b`：右侧文本。
- 返回：忽略大小写相等返回 true。
#### `UrlSchemeValidate::ExtractScheme`（方法）

```cpp
static bool ExtractScheme(StringView uri, String& scheme) noexcept
```

从完整 URI 中提取 scheme 部分。

- 参数 `uri`：完整 URI。
- 参数 `scheme`：输出小写 scheme。
- 返回：存在合法 scheme 返回 true。
## ASL/Net/UrlUserInfoSplit.h

#### `UrlUserInfoSplit`（类型）

```cpp
class UrlUserInfoSplit final {
```

URL authority 用户信息拆分工具内核。

#### `UrlUserInfoSplit::UrlUserInfoSplit`（方法）

```cpp
UrlUserInfoSplit()
```

静态类，禁止实例化。

#### `UrlUserInfoSplit::Split`（方法）

```cpp
static void Split(StringView authority, StringView& userInfo, StringView& hostPort)
```

按最后一个 @ 拆分用户信息与主机端口。

- 参数 `authority`：URL authority 部分。
- 参数 `userInfo`：输出用户信息视图。
- 参数 `hostPort`：输出 host:port 视图。
- 返回：无返回值。
#### `UrlUserInfoSplit::SplitUserInfo`（方法）

```cpp
static void SplitUserInfo(StringView userInfo, StringView& user, StringView& password)
```

按首个冒号拆分用户名与密码。

- 参数 `userInfo`：用户信息文本。
- 参数 `user`：输出用户名。
- 参数 `password`：输出密码（无冒号时为空）。
- 返回：无返回值。
#### `UrlUserInfoSplit::HasCredentials`（方法）

```cpp
static bool HasCredentials(StringView authority) noexcept
```

判断 authority 是否包含用户信息。

- 参数 `authority`：URL authority 部分。
- 返回：包含 @ 返回 true。
## ASL/Net/Web.h

#### `WebUtility`（类型）

```cpp
class WebUtility {
```

类型 `WebUtility`：职责与用法见下列公开成员。

#### `WebUtility::HtmlEncode`（方法）

```cpp
static String HtmlEncode(const String& value)
```

提供 `HtmlEncode` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WebUtility::HtmlDecode`（方法）

```cpp
static String HtmlDecode(const String& value)
```

提供 `HtmlDecode` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WebUtility::UrlEncode`（方法）

```cpp
static String UrlEncode(const String& value)
```

百分号编码：保留 RFC 3986 的 unreserved 字符，空格编码成 '+'

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WebUtility::UrlDecode`（方法）

```cpp
static String UrlDecode(const String& value)
```

百分号解码：'+' 还原为空格，%XX 按字节还原后按 UTF-8 解释

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpStatusCode`（类型）

```cpp
enum class HttpStatusCode : Int32 {
```

类型 `HttpStatusCode`：职责与用法见下列公开成员。

#### `Continue`（枚举值）

```cpp
Continue = 100
```

枚举值 `Continue`。

#### `SwitchingProtocols`（枚举值）

```cpp
SwitchingProtocols = 101
```

枚举值 `SwitchingProtocols`。

#### `Processing`（枚举值）

```cpp
Processing = 102
```

枚举值 `Processing`。

#### `EarlyHints`（枚举值）

```cpp
EarlyHints = 103
```

枚举值 `EarlyHints`。

#### `Ok`（枚举值）

```cpp
Ok = 200
```

枚举值 `Ok`。

#### `Created`（枚举值）

```cpp
Created = 201
```

枚举值 `Created`。

#### `Accepted`（枚举值）

```cpp
Accepted = 202
```

枚举值 `Accepted`。

#### `NonAuthoritativeInformation`（枚举值）

```cpp
NonAuthoritativeInformation = 203
```

枚举值 `NonAuthoritativeInformation`。

#### `NoContent`（枚举值）

```cpp
NoContent = 204
```

枚举值 `NoContent`。

#### `ResetContent`（枚举值）

```cpp
ResetContent = 205
```

枚举值 `ResetContent`。

#### `PartialContent`（枚举值）

```cpp
PartialContent = 206
```

枚举值 `PartialContent`。

#### `MultiStatus`（枚举值）

```cpp
MultiStatus = 207
```

枚举值 `MultiStatus`。

#### `AlreadyReported`（枚举值）

```cpp
AlreadyReported = 208
```

枚举值 `AlreadyReported`。

#### `ImUsed`（枚举值）

```cpp
ImUsed = 226
```

枚举值 `ImUsed`。

#### `MultipleChoices`（枚举值）

```cpp
MultipleChoices = 300
```

枚举值 `MultipleChoices`。

#### `Ambiguous`（枚举值）

```cpp
Ambiguous = 300
```

枚举值 `Ambiguous`。

#### `MovedPermanently`（枚举值）

```cpp
MovedPermanently = 301
```

枚举值 `MovedPermanently`。

#### `Moved`（枚举值）

```cpp
Moved = 301
```

枚举值 `Moved`。

#### `Found`（枚举值）

```cpp
Found = 302
```

枚举值 `Found`。

#### `Redirect`（枚举值）

```cpp
Redirect = 302
```

枚举值 `Redirect`。

#### `SeeOther`（枚举值）

```cpp
SeeOther = 303
```

枚举值 `SeeOther`。

#### `RedirectMethod`（枚举值）

```cpp
RedirectMethod = 303
```

枚举值 `RedirectMethod`。

#### `NotModified`（枚举值）

```cpp
NotModified = 304
```

枚举值 `NotModified`。

#### `UseProxy`（枚举值）

```cpp
UseProxy = 305
```

枚举值 `UseProxy`。

#### `Unused`（枚举值）

```cpp
Unused = 306
```

枚举值 `Unused`。

#### `TemporaryRedirect`（枚举值）

```cpp
TemporaryRedirect = 307
```

枚举值 `TemporaryRedirect`。

#### `RedirectKeepVerb`（枚举值）

```cpp
RedirectKeepVerb = 307
```

枚举值 `RedirectKeepVerb`。

#### `PermanentRedirect`（枚举值）

```cpp
PermanentRedirect = 308
```

枚举值 `PermanentRedirect`。

#### `BadRequest`（枚举值）

```cpp
BadRequest = 400
```

枚举值 `BadRequest`。

#### `Unauthorized`（枚举值）

```cpp
Unauthorized = 401
```

枚举值 `Unauthorized`。

#### `PaymentRequired`（枚举值）

```cpp
PaymentRequired = 402
```

枚举值 `PaymentRequired`。

#### `Forbidden`（枚举值）

```cpp
Forbidden = 403
```

枚举值 `Forbidden`。

#### `NotFound`（枚举值）

```cpp
NotFound = 404
```

枚举值 `NotFound`。

#### `MethodNotAllowed`（枚举值）

```cpp
MethodNotAllowed = 405
```

枚举值 `MethodNotAllowed`。

#### `NotAcceptable`（枚举值）

```cpp
NotAcceptable = 406
```

枚举值 `NotAcceptable`。

#### `ProxyAuthenticationRequired`（枚举值）

```cpp
ProxyAuthenticationRequired = 407
```

枚举值 `ProxyAuthenticationRequired`。

#### `RequestTimeout`（枚举值）

```cpp
RequestTimeout = 408
```

枚举值 `RequestTimeout`。

#### `Conflict`（枚举值）

```cpp
Conflict = 409
```

枚举值 `Conflict`。

#### `Gone`（枚举值）

```cpp
Gone = 410
```

枚举值 `Gone`。

#### `LengthRequired`（枚举值）

```cpp
LengthRequired = 411
```

枚举值 `LengthRequired`。

#### `PreconditionFailed`（枚举值）

```cpp
PreconditionFailed = 412
```

枚举值 `PreconditionFailed`。

#### `RequestEntityTooLarge`（枚举值）

```cpp
RequestEntityTooLarge = 413
```

枚举值 `RequestEntityTooLarge`。

#### `RequestUriTooLong`（枚举值）

```cpp
RequestUriTooLong = 414
```

枚举值 `RequestUriTooLong`。

#### `UnsupportedMediaType`（枚举值）

```cpp
UnsupportedMediaType = 415
```

枚举值 `UnsupportedMediaType`。

#### `RequestedRangeNotSatisfiable`（枚举值）

```cpp
RequestedRangeNotSatisfiable = 416
```

枚举值 `RequestedRangeNotSatisfiable`。

#### `ExpectationFailed`（枚举值）

```cpp
ExpectationFailed = 417
```

枚举值 `ExpectationFailed`。

#### `MisdirectedRequest`（枚举值）

```cpp
MisdirectedRequest = 421
```

枚举值 `MisdirectedRequest`。

#### `UnprocessableEntity`（枚举值）

```cpp
UnprocessableEntity = 422
```

枚举值 `UnprocessableEntity`。

#### `UnprocessableContent`（枚举值）

```cpp
UnprocessableContent = 422
```

枚举值 `UnprocessableContent`。

#### `Locked`（枚举值）

```cpp
Locked = 423
```

枚举值 `Locked`。

#### `FailedDependency`（枚举值）

```cpp
FailedDependency = 424
```

枚举值 `FailedDependency`。

#### `UpgradeRequired`（枚举值）

```cpp
UpgradeRequired = 426
```

枚举值 `UpgradeRequired`。

#### `PreconditionRequired`（枚举值）

```cpp
PreconditionRequired = 428
```

枚举值 `PreconditionRequired`。

#### `TooManyRequests`（枚举值）

```cpp
TooManyRequests = 429
```

枚举值 `TooManyRequests`。

#### `RequestHeaderFieldsTooLarge`（枚举值）

```cpp
RequestHeaderFieldsTooLarge = 431
```

枚举值 `RequestHeaderFieldsTooLarge`。

#### `UnavailableForLegalReasons`（枚举值）

```cpp
UnavailableForLegalReasons = 451
```

枚举值 `UnavailableForLegalReasons`。

#### `InternalServerError`（枚举值）

```cpp
InternalServerError = 500
```

枚举值 `InternalServerError`。

#### `NotImplemented`（枚举值）

```cpp
NotImplemented = 501
```

枚举值 `NotImplemented`。

#### `BadGateway`（枚举值）

```cpp
BadGateway = 502
```

枚举值 `BadGateway`。

#### `ServiceUnavailable`（枚举值）

```cpp
ServiceUnavailable = 503
```

枚举值 `ServiceUnavailable`。

#### `GatewayTimeout`（枚举值）

```cpp
GatewayTimeout = 504
```

枚举值 `GatewayTimeout`。

#### `HttpVersionNotSupported`（枚举值）

```cpp
HttpVersionNotSupported = 505
```

枚举值 `HttpVersionNotSupported`。

#### `VariantAlsoNegotiates`（枚举值）

```cpp
VariantAlsoNegotiates = 506
```

枚举值 `VariantAlsoNegotiates`。

#### `InsufficientStorage`（枚举值）

```cpp
InsufficientStorage = 507
```

枚举值 `InsufficientStorage`。

#### `LoopDetected`（枚举值）

```cpp
LoopDetected = 508
```

枚举值 `LoopDetected`。

#### `NotExtended`（枚举值）

```cpp
NotExtended = 510
```

枚举值 `NotExtended`。

#### `NetworkAuthenticationRequired`（枚举值）

```cpp
NetworkAuthenticationRequired = 511
```

枚举值 `NetworkAuthenticationRequired`。

#### `HttpStatusCategory`（类型）

```cpp
enum class HttpStatusCategory : UInt8 {
```

HTTP 状态码类别（按首位数字划分）。

#### `Unknown`（枚举值）

```cpp
Unknown
```

非标准范围。

#### `Informational`（枚举值）

```cpp
Informational
```

1xx 信息响应。

#### `Success`（枚举值）

```cpp
Success
```

2xx 成功。

#### `Redirection`（枚举值）

```cpp
Redirection
```

3xx 重定向。

#### `ClientError`（枚举值）

```cpp
ClientError
```

4xx 客户端错误。

#### `ServerError`（枚举值）

```cpp
ServerError
```

5xx 服务端错误。

#### `HttpStatusCodeExtensions`（类型）

```cpp
class HttpStatusCodeExtensions {
```

类型 `HttpStatusCodeExtensions`：职责与用法见下列公开成员。

#### `HttpStatusCodeExtensions::Name`（方法）

```cpp
static inline const char* Name(HttpStatusCode status) noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 参数 `status`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpStatusCodeExtensions::Category`（方法）

```cpp
static HttpStatusCategory Category(HttpStatusCode status) noexcept
```

按首位数字划分状态码类别。

- 参数 `status`：状态码。
- 返回：类别；不在 1xx..5xx 时为 Unknown。
#### `HttpStatusCodeExtensions::IsInformational`（方法）

```cpp
static bool IsInformational(HttpStatusCode status) noexcept
```

是否为 1xx 信息响应。

- 参数 `status`：状态码。
- 返回：是 1xx 时 true。
#### `HttpStatusCodeExtensions::IsSuccess`（方法）

```cpp
static bool IsSuccess(HttpStatusCode status) noexcept
```

是否为 2xx 成功响应。

- 参数 `status`：状态码。
- 返回：是 2xx 时 true。
#### `HttpStatusCodeExtensions::IsRedirection`（方法）

```cpp
static bool IsRedirection(HttpStatusCode status) noexcept
```

是否为 3xx 重定向。

- 参数 `status`：状态码。
- 返回：是 3xx 时 true。
#### `HttpStatusCodeExtensions::IsClientError`（方法）

```cpp
static bool IsClientError(HttpStatusCode status) noexcept
```

是否为 4xx 客户端错误。

- 参数 `status`：状态码。
- 返回：是 4xx 时 true。
#### `HttpStatusCodeExtensions::IsServerError`（方法）

```cpp
static bool IsServerError(HttpStatusCode status) noexcept
```

是否为 5xx 服务端错误。

- 参数 `status`：状态码。
- 返回：是 5xx 时 true。
#### `HttpStatusCodeExtensions::IsRetryable`（方法）

```cpp
static bool IsRetryable(HttpStatusCode status) noexcept
```

是否为「值得重试」的瞬时故障。

- 参数 `status`：状态码。
- 返回：408 / 429 / 500 / 502 / 503 / 504 时 true。
- 说明：刻意不含 501 / 505 等确定性错误，也不含其余 4xx 业务错误。
#### `HttpStatusCodeExtensions::MayHaveBody`（方法）

```cpp
static bool MayHaveBody(HttpStatusCode status) noexcept
```

响应是否允许携带消息体（1xx / 204 / 205 / 304 不允许）。

- 参数 `status`：状态码。
- 返回：允许携带时 true。
#### `HttpStatusCodeExtensions::ReasonPhrase`（方法）

```cpp
static const char* ReasonPhrase(HttpStatusCode status) noexcept
```

标准原因短语（带空格，区别于返回枚举名的 Name）。

- 参数 `status`：状态码。
- 返回：原因短语；未收录的数值返回 "Unknown Status Code"。
#### `HttpSuccess`（类型）

```cpp
class HttpSuccess{
```

2xx 视为成功（与 HttpResponseMessage.IsSuccessStatusCode 一致）

#### `HttpSuccess::IsSuccess`（方法）

```cpp
static inline bool IsSuccess(HttpStatusCode status) noexcept
```

判断 `IsSuccess` 描述的条件是否成立。

- 参数 `status`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SameSiteMode`（类型）

```cpp
enum class SameSiteMode : UInt8 {
```

类型 `SameSiteMode`：职责与用法见下列公开成员。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `Lax`（枚举值）

```cpp
Lax = 1
```

枚举值 `Lax`。

#### `Strict`（枚举值）

```cpp
Strict = 2
```

枚举值 `Strict`。

#### `Unspecified`（枚举值）

```cpp
Unspecified = 3
```

枚举值 `Unspecified`。

#### `Cookie`（类型）

```cpp
class Cookie {
```

类型 `Cookie`：职责与用法见下列公开成员。

#### `Cookie::Cookie`（方法）

```cpp
Cookie() : path("/") , hasExpires(false) , secure(false) , httpOnly(false) , sameSite(SameSiteMode::Unspecified)
```

提供 `Cookie` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Cookie::Cookie`（方法）

```cpp
Cookie(const String& cookieName, const String& cookieValue) : name(cookieName) , value(cookieValue) , path("/") , hasExpires(false) , secure(false) , httpOnly(false) , sameSite(SameSiteMode::Unspecified)
```

提供 `Cookie` 相关的功能；具体语义见实现。

- 参数 `cookieName`：其类型与用途由方法签名决定。
- 参数 `cookieValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Cookie::Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Cookie::Value`（方法）

```cpp
const String& Value() const noexcept
```

提供 `Value` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Cookie::Domain`（方法）

```cpp
const String& Domain() const noexcept
```

提供 `Domain` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Cookie::Path`（方法）

```cpp
const String& Path() const noexcept
```

提供 `Path` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Cookie::Comment`（方法）

```cpp
const String& Comment() const noexcept
```

提供 `Comment` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Cookie::Secure`（方法）

```cpp
bool Secure() const noexcept
```

提供 `Secure` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Cookie::HttpOnly`（方法）

```cpp
bool HttpOnly() const noexcept
```

提供 `HttpOnly` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Cookie::SameSite`（方法）

```cpp
SameSiteMode SameSite() const noexcept
```

提供 `SameSite` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Cookie::SetValue`（方法）

```cpp
void SetValue(const String& newValue)
```

设置 `SetValue` 对应的值；校验与副作用见实现。

- 参数 `newValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Cookie::SetDomain`（方法）

```cpp
void SetDomain(const String& newDomain)
```

设置 `SetDomain` 对应的值；校验与副作用见实现。

- 参数 `newDomain`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Cookie::SetPath`（方法）

```cpp
void SetPath(const String& newPath)
```

设置 `SetPath` 对应的值；校验与副作用见实现。

- 参数 `newPath`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Cookie::SetComment`（方法）

```cpp
void SetComment(const String& newComment)
```

设置 `SetComment` 对应的值；校验与副作用见实现。

- 参数 `newComment`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Cookie::SetSecure`（方法）

```cpp
void SetSecure(bool flag) noexcept
```

设置 `SetSecure` 对应的值；校验与副作用见实现。

- 参数 `flag`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Cookie::SetHttpOnly`（方法）

```cpp
void SetHttpOnly(bool flag) noexcept
```

设置 `SetHttpOnly` 对应的值；校验与副作用见实现。

- 参数 `flag`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Cookie::SetSameSite`（方法）

```cpp
void SetSameSite(SameSiteMode mode) noexcept
```

设置 `SetSameSite` 对应的值；校验与副作用见实现。

- 参数 `mode`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Cookie::SetExpires`（方法）

```cpp
void SetExpires(const Time::DateTime& moment)
```

设置 `SetExpires` 对应的值；校验与副作用见实现。

- 参数 `moment`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Cookie::HasExpires`（方法）

```cpp
bool HasExpires() const noexcept
```

判断当前对象是否具有 `HasExpires` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Cookie::Expires`（方法）

```cpp
Time::DateTime Expires() const noexcept
```

提供 `Expires` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Cookie::IsExpired`（方法）

```cpp
bool IsExpired(const Time::DateTime& now) const
```

判断 `IsExpired` 描述的条件是否成立。

- 参数 `now`：当前时间（毫秒）。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Cookie::DomainMatches`（方法）

```cpp
bool DomainMatches(const String& host) const
```

域匹配：精确，或以 '.' 开头的后缀匹配（RFC 6265 §5.1.3 的简化）

- 参数 `host`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Cookie::ToRequestHeaderValue`（方法）

```cpp
String ToRequestHeaderValue() const
```

生成 "name=value" 形式的请求头片段

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Cookie::ToSetCookieHeaderValue`（方法）

```cpp
String ToSetCookieHeaderValue() const
```

生成 Set-Cookie 的值（不含 "Set-Cookie: " 前缀）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CookieContainer`（类型）

```cpp
class CookieContainer {
```

类型 `CookieContainer`：职责与用法见下列公开成员。

#### `CookieContainer::CookieContainer`（方法）

```cpp
explicit CookieContainer(SizeType maxCookies = 300) : capacity(maxCookies)
```

提供 `CookieContainer` 相关的功能；具体语义见实现。

- 参数 `maxCookies`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CookieContainer::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `CookieContainer::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

返回 `Capacity` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `CookieContainer::SetCapacity`（方法）

```cpp
void SetCapacity(SizeType value) noexcept
```

设置 `SetCapacity` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CookieContainer::Add`（方法）

```cpp
void Add(const Cookie& cookie)
```

添加（同名 + 同域 + 同路径视为替换）

- 参数 `cookie`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CookieContainer::Remove`（方法）

```cpp
bool Remove(const String& name, const String& domain, const String& path)
```

移除 `Remove` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `name`：名称标识。
- 参数 `domain`：其类型与用途由方法签名决定。
- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CookieContainer::Clear`（方法）

```cpp
void Clear()
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CookieContainer::GetCookies`（方法）

```cpp
Collections::List<Cookie> GetCookies(const Uri& uri, const Time::DateTime& now) const
```

取出适用于某个 URI 的 Cookie（域匹配 + 路径前缀匹配 + 未过期）

#### `CookieContainer::GetCookieHeader`（方法）

```cpp
String GetCookieHeader(const Uri& uri, const Time::DateTime& now) const
```

生成 Cookie 请求头的值（多个 Cookie 用 "; " 连接）

- 参数 `uri`：其类型与用途由方法签名决定。
- 参数 `now`：当前时间（毫秒）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CookieContainer::SetCookies`（方法）

```cpp
void SetCookies(const Uri& uri, const String& header)
```

解析 Set-Cookie 头（只处理第一条，多值请分多次调用）

- 参数 `uri`：其类型与用途由方法签名决定。
- 参数 `header`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPNetwork`（类型）

```cpp
class IPNetwork {
```

类型 `IPNetwork`：职责与用法见下列公开成员。

#### `IPNetwork::IPNetwork`（方法）

```cpp
IPNetwork() : prefixLength(0)
```

提供 `IPNetwork` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPNetwork::IPNetwork`（方法）

```cpp
IPNetwork(const Network::IPAddress& address, Int32 prefix) : baseAddress(address) , prefixLength(prefix)
```

提供 `IPNetwork` 相关的功能；具体语义见实现。

- 参数 `address`：其类型与用途由方法签名决定。
- 参数 `prefix`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPNetwork::BaseAddress`（方法）

```cpp
const Network::IPAddress& BaseAddress() const noexcept
```

提供 `BaseAddress` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPNetwork::PrefixLength`（方法）

```cpp
Int32 PrefixLength() const noexcept
```

提供 `PrefixLength` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPNetwork::LastAddress`（方法）

```cpp
Network::IPAddress LastAddress() const
```

网段的最后一个地址

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPNetwork::Contains`（方法）

```cpp
bool Contains(const Network::IPAddress& address) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `address`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IPNetwork::TryParse`（方法）

```cpp
bool TryParse(const String& text)
```

尝试完成 `TryParse` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `IPNetwork::TryParse`（方法）

```cpp
static bool TryParse(const String& text, IPNetwork& network)
```

尝试完成 `TryParse` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `network`：其类型与用途由方法签名决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `IPNetwork::Parse`（方法）

```cpp
static IPNetwork Parse(const String& text)
```

从输入构造或解析出 `Parse` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPNetwork::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `IPNetwork::operator`（方法）

```cpp
bool operator==(const IPNetwork& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `IPNetwork::operator`（方法）

```cpp
bool operator!=(const IPNetwork& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `IPNetwork::Mask`（方法）

```cpp
Network::IPAddress Mask() const
```

子网掩码（网络位 1、主机位 0）

- 返回：掩码地址。
#### `IPNetwork::TryGetAddressCount`（方法）

```cpp
bool TryGetAddressCount(UInt64& count) const noexcept
```

地址容量（含网络地址与广播地址）

- 参数 `count`：输出：地址个数。
- 返回：能用 UInt64 表示时 true（IPv6 大前缀为 false）。
#### `IPNetwork::Contains`（方法）

```cpp
bool Contains(const IPNetwork& other) const
```

是否完全包含另一个网段

- 参数 `other`：另一个网段。
- 返回：包含时 true。
#### `IPNetwork::Overlaps`（方法）

```cpp
bool Overlaps(const IPNetwork& other) const
```

两个网段是否有交集

- 参数 `other`：另一个网段。
- 返回：有交集时 true。
#### `IPNetwork::Split`（方法）

```cpp
Collections::List<IPNetwork> Split(Int32 newPrefix) const
```

切分成指定前缀的等长网段（单次最多 65536 个）

- 参数 `newPrefix`：目标前缀（不小于当前前缀）。
- 返回：网段列表。
#### `IPNetwork::FromRange`（方法）

```cpp
static IPNetwork FromRange(const Network::IPAddress& first, const Network::IPAddress& last)
```

由地址区间反推最小覆盖网段

- 参数 `first`：起始地址。
- 参数 `last`：结束地址。
- 返回：覆盖两者的最小网段。
## ASL/Net/WebClient.h

#### `WebException`（类型）

```cpp
class WebException : public Runtime::SystemException {
```

类型 `WebException`：职责与用法见下列公开成员。

#### `WebException::WebException`（方法）

```cpp
WebException() noexcept : Runtime::SystemException(String("The remote server returned an error."))
```

提供 `WebException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WebException::WebException`（方法）

```cpp
explicit WebException(String text) noexcept : Runtime::SystemException(std::move(text))
```

提供 `WebException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WebException::WebException`（方法）

```cpp
WebException(String text, Int32 statusCode) noexcept : Runtime::SystemException(std::move(text)) , statusCodeValue(statusCode)
```

提供 `WebException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `statusCode`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WebException::StatusCode`（方法）

```cpp
Int32 StatusCode() const noexcept
```

HTTP 状态码（0 表示请求根本没走到响应阶段）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WebClient`（类型）

```cpp
class WebClient {
```

类型 `WebClient`：职责与用法见下列公开成员。

#### `WebClient::WebClient`（方法）

```cpp
WebClient()
```

提供 `WebClient` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WebClient::WebClient`（方法）

```cpp
WebClient(const WebClient&)
```

构造 `WebClient`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const WebClient&`。
#### `WebClient::operator`（方法）

```cpp
WebClient& operator=(const WebClient&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `WebClient::Headers`（方法）

```cpp
Http::HttpHeaders& Headers() noexcept
```

每次请求都会带上的头部（对应 WebClient.Headers）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WebClient::Headers`（方法）

```cpp
const Http::HttpHeaders& Headers() const noexcept
```

提供 `Headers` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WebClient::SetTimeout`（方法）

```cpp
void SetTimeout(Int32 milliseconds)
```

超时（毫秒）。.NET 的 WebClient 不直接暴露它，这里给出显式入口

- 参数 `milliseconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WebClient::TimeoutMilliseconds`（方法）

```cpp
Int32 TimeoutMilliseconds() const noexcept
```

提供 `TimeoutMilliseconds` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WebClient::DownloadString`（方法）

```cpp
String DownloadString(const String& address)
```

提供 `DownloadString` 相关的功能；具体语义见实现。

- 参数 `address`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WebClient::DownloadData`（方法）

```cpp
Collections::List<Byte> DownloadData(const String& address)
```

提供 `DownloadData` 相关的功能；具体语义见实现。

- 参数 `address`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WebClient::DownloadFile`（方法）

```cpp
void DownloadFile(const String& address, const String& fileName)
```

下载到文件；写盘失败抛 Runtime::IOException

- 参数 `address`：其类型与用途由方法签名决定。
- 参数 `fileName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WebClient::UploadString`（方法）

```cpp
String UploadString(const String& address, const String& data)
```

提供 `UploadString` 相关的功能；具体语义见实现。

- 参数 `address`：其类型与用途由方法签名决定。
- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WebClient::UploadString`（方法）

```cpp
String UploadString(const String& address, const String& method, const String& data)
```

函数 `UploadString`：按参数完成对应操作。

- 参数 `address`：输入参数 `address`。
- 参数 `method`：输入参数 `method`。
- 参数 `data`：输入参数 `data`。
- 返回：操作结果。
#### `WebClient::UploadData`（方法）

```cpp
Collections::List<Byte> UploadData(const String& address, const void* data, SizeType length)
```

函数 `UploadData`：按参数完成对应操作。

- 参数 `address`：输入参数 `address`。
- 参数 `data`：输入参数 `data`。
- 参数 `length`：输入参数 `length`。
- 返回：操作结果。
#### `WebClient::UploadFile`（方法）

```cpp
Collections::List<Byte> UploadFile(const String& address, const String& fileName)
```

上传文件内容（POST）

## ASL/Net/WebSocketFrameLite.h

#### `WebSocketFrameLite`（类型）

```cpp
class WebSocketFrameLite final {
```

WebSocket 帧编解码与掩码工具。

#### `WebSocketFrameLite::WebSocketFrameLite`（方法）

```cpp
WebSocketFrameLite()
```

静态工具类，禁止实例化。

#### `WebSocketFrameLite::EncodeHeader`（方法）

```cpp
static UInt64 EncodeHeader(bool fin, UInt8 opcode, bool masked, SizeType length) noexcept
```

编码 WebSocket 帧头为 64 位小端整数（含 2-8 字节扩展长度）。

- 参数 `fin`：是否最后一帧。
- 参数 `opcode`：4 位操作码。
- 参数 `masked`：是否带掩码。
- 参数 `length`：负载长度。
- 返回：按内存字节序排布的帧头整数。
#### `WebSocketFrameLite::ParseHeader`（方法）

```cpp
static bool ParseHeader(StringView data, bool& fin, UInt8& opcode, bool& masked, UInt64& length, SizeType& headerSize) noexcept
```

解析 WebSocket 帧头。

- 参数 `data`：帧起始字节。
- 参数 `fin`：输出 FIN 标志。
- 参数 `opcode`：输出操作码。
- 参数 `masked`：输出掩码标志。
- 参数 `length`：输出负载长度。
- 参数 `headerSize`：输出帧头字节数（不含掩码键）。
- 返回：帧头足够返回 true。
#### `WebSocketFrameLite::IsControlOpcode`（方法）

```cpp
static bool IsControlOpcode(UInt8 opcode) noexcept
```

判断是否为 WebSocket 控制帧操作码。

- 参数 `opcode`：4 位操作码。
- 返回：控制帧返回 true。
#### `WebSocketFrameLite::ApplyMask`（方法）

```cpp
static void ApplyMask(UInt8* payload, SizeType length, const UInt8 key[4]) noexcept
```

对负载原地应用或解除 WebSocket 4 字节掩码。

- 参数 `payload`：负载起始指针。
- 参数 `length`：负载字节数。
- 参数 `key`：4 字节掩码键。
- 返回：无返回值。
#### `WebSocketFrameLite::IsValidClientFrame`（方法）

```cpp
static bool IsValidClientFrame(bool fin, UInt8 opcode, bool masked, UInt64 length) noexcept
```

校验客户端发送帧的基本协议约束。

- 参数 `fin`：FIN 标志。
- 参数 `opcode`：操作码。
- 参数 `masked`：掩码标志。
- 参数 `length`：负载长度。
- 返回：合法返回 true。
## ASL/Net/Html/HtmlParser.h

#### `HtmlEntity`（类型）

```cpp
class HtmlEntity final {
```

类型 `HtmlEntity`：职责与用法见下列公开成员。

#### `HtmlEntity::HtmlEntity`（方法）

```cpp
HtmlEntity()
```

禁用实例化，实体表与解码都是静态函数。

#### `HtmlEntity::Decode`（方法）

```cpp
static String Decode(const StringView& text)
```

解码一段 HTML 文本中的所有实体（命名 + 数字）；未知实体原样保留。

- 参数 `text`：含实体的文本。
- 返回：解码后的 UTF-8 文本。
#### `HtmlEntity::TryDecodeEntityBody`（方法）

```cpp
static bool TryDecodeEntityBody(const StringView& body, String& output)
```

解码单个实体体（不含 `&` 与 `;`）。

- 参数 `body`：如 "amp" / "#65" / "#x41"。
- 参数 `output`：输出 UTF-8 文本。
- 返回：识别成功时 true。
#### `HtmlTokenType`（类型）

```cpp
enum class HtmlTokenType : UInt8 {
```

分词类型。

#### `Doctype`（枚举值）

```cpp
Doctype
```

DOCTYPE 声明。

#### `OpenTag`（枚举值）

```cpp
OpenTag
```

开始标签（含自闭合）。

#### `CloseTag`（枚举值）

```cpp
CloseTag
```

结束标签。

#### `Text`（枚举值）

```cpp
Text
```

文本（含实体，未解码）。

#### `Comment`（枚举值）

```cpp
Comment
```

注释（内容不含 -- 边界）。

#### `HtmlToken`（类型）

```cpp
struct HtmlToken {
```

单个分词。

#### `HtmlToken::Type`（字段）

```cpp
HtmlTokenType Type = HtmlTokenType::Text
```

分词类型。

#### `HtmlToken::Name`（字段）

```cpp
String Name
```

标签名（小写化）或空。

#### `HtmlToken::Attributes`（字段）

```cpp
Collections::List<ASL::Pair<String, String>> Attributes
```

属性（开始标签专用）。

#### `HtmlToken::SelfClosing`（字段）

```cpp
bool SelfClosing = false
```

是否自闭合（<br/>）。

#### `HtmlToken::Content`（字段）

```cpp
String Content
```

文本 / 注释 / DOCTYPE 的内容（未解码）。

#### `HtmlTokenizer`（类型）

```cpp
class HtmlTokenizer final {
```

流式 HTML 分词器（视图输入，边走边切）。

#### `HtmlTokenizer::HtmlTokenizer`（方法）

```cpp
explicit HtmlTokenizer(const StringView& text) noexcept : text(text) , position(0)
```

构造（text 必须在分词期间保持有效）。

- 参数 `text`：HTML 文本。
#### `HtmlTokenizer::HasMore`（方法）

```cpp
bool HasMore() const noexcept
```

是否还有更多分词（含待吐出的原始文本）。

- 返回：还有内容时 true。
#### `HtmlTokenizer::ReadToken`（方法）

```cpp
bool ReadToken(HtmlToken& output)
```

读取下一个分词。

- 参数 `output`：输出分词。
- 返回：是否成功读到（输入耗尽返回 false）。
#### `HtmlNode`（类型）

```cpp
class HtmlNode {
```

HTML 树节点。

#### `HtmlNode::HtmlNode`（方法）

```cpp
HtmlNode()
```

提供 `HtmlNode` 相关的功能；具体语义见实现。

#### `HtmlNode::Name`（字段）

```cpp
String Name
```

元素名（小写；文本节点为空）。

#### `HtmlNode::Attributes`（字段）

```cpp
Collections::List<ASL::Pair<String, String>> Attributes
```

属性（键已小写）。

#### `HtmlNode::Text`（字段）

```cpp
String Text
```

文本内容（文本节点；未解码）。

#### `HtmlNode::Children`（字段）

```cpp
Collections::List<Memory::UniquePointer<HtmlNode>> Children
```

子节点。

#### `HtmlNode::GetAttribute`（方法）

```cpp
String GetAttribute(const StringView& attributeName) const
```

取第一个同名属性值。

- 参数 `attributeName`：属性名（小写）。
- 返回：属性值；不存在返回空串。
#### `HtmlNode::HasAttribute`（方法）

```cpp
bool HasAttribute(const StringView& attributeName) const noexcept
```

是否拥有某属性。

- 参数 `attributeName`：属性名。
- 返回：存在时 true。
#### `HtmlNode::CollectText`（方法）

```cpp
static void CollectText(const HtmlNode& node, String& output)
```

递归抽取该子树的纯文本（实体已解码，标签剔除；script/style 跳过）。

- 参数 `output`：输出文本（追加）。
#### `HtmlDocument`（类型）

```cpp
class HtmlDocument final {
```

HTML 文档（树）。

#### `HtmlDocument::Root`（字段）

```cpp
HtmlNode Root
```

根节点（虚拟根，children 为顶层节点序列）。

#### `HtmlDocument::HtmlDocument`（方法）

```cpp
HtmlDocument()
```

提供 `HtmlDocument` 相关的功能；具体语义见实现。

#### `HtmlDocument::Parse`（方法）

```cpp
static HtmlDocument Parse(const StringView& html)
```

解析 HTML 文本为树。

- 参数 `html`：HTML 文本。
- 返回：文档对象；解析本身总是成功（容错）。
#### `HtmlDocument::GetTextContent`（方法）

```cpp
String GetTextContent() const
```

整篇文档的纯文本（实体解码、剔除标签与 script/style）。

- 返回：纯文本。
#### `HtmlDocument::FindAll`（方法）

```cpp
void FindAll(const StringView& name, Collections::List<const HtmlNode*>& output) const
```

按元素名深度优先查找全部元素。

- 参数 `name`：元素名（小写）。
- 参数 `output`：输出元素指针列表（树仍持有所有权）。
#### `HtmlDocument::FindFirst`（方法）

```cpp
const HtmlNode* FindFirst(const StringView& name) const
```

按元素名查找第一个元素。

- 参数 `name`：元素名（小写）。
- 返回：元素指针；不存在返回 nullptr。
## ASL/Net/Http/CachePolicy.h

#### `HttpCacheDecision`（类型）

```cpp
enum class HttpCacheDecision : UInt8 {
```

缓存决策结果。

#### `BypassCache`（枚举值）

```cpp
BypassCache
```

no-store：不使用也不写入缓存。

#### `ServeFresh`（枚举值）

```cpp
ServeFresh
```

仍在新鲜期，可直接返回缓存副本。

#### `MustRevalidate`（枚举值）

```cpp
MustRevalidate
```

需回源验证或重新获取。

#### `ReturnNotModified`（枚举值）

```cpp
ReturnNotModified
```

条件请求命中，返回 304 Not Modified。

#### `HttpCacheSnapshot`（类型）

```cpp
struct HttpCacheSnapshot {
```

一次缓存响应需要记录的元数据。

#### `HttpCacheSnapshot::ResponseTimeUtc`（字段）

```cpp
Time::DateTime ResponseTimeUtc
```

收到响应的 UTC 时刻。

#### `HttpCacheSnapshot::ExpiresUtc`（字段）

```cpp
Time::DateTime ExpiresUtc
```

Expires 头指定的过期时刻。

#### `HttpCacheSnapshot::LastModifiedUtc`（字段）

```cpp
Time::DateTime LastModifiedUtc
```

Last-Modified 头指定的最后修改时刻。

#### `HttpCacheSnapshot::HasExpires`（字段）

```cpp
bool HasExpires = false
```

是否设置了 Expires。

#### `HttpCacheSnapshot::HasLastModified`（字段）

```cpp
bool HasLastModified = false
```

是否设置了 Last-Modified。

#### `HttpCacheSnapshot::ETag`（字段）

```cpp
String ETag
```

响应里的 ETag（含引号或 W/ 前缀均可）。

#### `HttpCacheSnapshot::AgeSeconds`（字段）

```cpp
Int64 AgeSeconds
```

Age 头（秒），没有则填 0。

#### `HttpCachePolicy`（类型）

```cpp
class HttpCachePolicy final {
```

HTTP 缓存新鲜度与条件请求判定。

#### `HttpCachePolicy::FreshnessLifetime`（方法）

```cpp
static Time::TimeSpan FreshnessLifetime( const Headers::CacheControlHeaderValue& cacheControl, const HttpCacheSnapshot& snapshot, bool sharedCache = false)
```

计算响应的新鲜期长度。

- 参数 `cacheControl`：Cache-Control 头部值。
- 参数 `snapshot`：响应元数据。
- 参数 `sharedCache`：是否为共享（代理）缓存。
- 返回：新鲜期；无明确指示时为零。
#### `HttpCachePolicy::CurrentAge`（方法）

```cpp
static Time::TimeSpan CurrentAge(const HttpCacheSnapshot& snapshot, const Time::DateTime& nowUtc)
```

计算缓存副本的当前年龄。

- 参数 `snapshot`：响应元数据。
- 参数 `nowUtc`：当前 UTC 时刻。
- 返回：年龄（非负）。
#### `HttpCachePolicy::IsFresh`（方法）

```cpp
static bool IsFresh( const Headers::CacheControlHeaderValue& cacheControl, const HttpCacheSnapshot& snapshot, const Time::DateTime& nowUtc, bool sharedCache = false)
```

缓存副本是否仍然新鲜。

- 参数 `cacheControl`：Cache-Control 头部值。
- 参数 `snapshot`：响应元数据。
- 参数 `nowUtc`：当前 UTC 时刻。
- 参数 `sharedCache`：是否为共享缓存。
- 返回：可直接使用时 true。
#### `HttpCachePolicy::ETagMatches`（方法）

```cpp
static bool ETagMatches(const String& ifNoneMatch, const String& etag)
```

弱比较 If-None-Match 与响应 ETag。

- 参数 `ifNoneMatch`：If-None-Match 头部原文（可含列表 / W/ / *）。
- 参数 `etag`：响应 ETag。
- 返回：匹配时 true。
#### `HttpCachePolicy::IsNotModified`（方法）

```cpp
static bool IsNotModified(const String& ifNoneMatch, const String& ifModifiedSince, const HttpCacheSnapshot& snapshot)
```

条件请求是否应返回 304。

- 参数 `ifNoneMatch`：If-None-Match 头部原文；为空表示未带。
- 参数 `ifModifiedSince`：If-Modified-Since 头部原文；为空表示未带。
- 参数 `snapshot`：响应元数据（ETag / Last-Modified）。
- 返回：应返回 304 时 true。
#### `HttpCachePolicy::Evaluate`（方法）

```cpp
static HttpCacheDecision Evaluate( const Headers::CacheControlHeaderValue& cacheControl, const HttpCacheSnapshot& snapshot, const Time::DateTime& nowUtc, const String& ifNoneMatch = String(), const String& ifModifiedSince = String(), bool sharedCache = false)
```

综合判定一次请求应走的缓存分支。

- 参数 `cacheControl`：响应里的 Cache-Control。
- 参数 `snapshot`：缓存副本元数据。
- 参数 `nowUtc`：当前 UTC 时刻。
- 参数 `ifNoneMatch`：请求的 If-None-Match，可为空。
- 参数 `ifModifiedSince`：请求的 If-Modified-Since，可为空。
- 参数 `sharedCache`：是否为共享缓存。
- 返回：缓存决策。
## ASL/Net/Http/Chunked.h

#### `ChunkedParseError`（类型）

```cpp
enum class ChunkedParseError : UInt8 {
```

类型 `ChunkedParseError`：职责与用法见下列公开成员。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `NeedMoreData`（枚举值）

```cpp
NeedMoreData
```

枚举值 `NeedMoreData`。

#### `InvalidSize`（枚举值）

```cpp
InvalidSize
```

枚举值 `InvalidSize`。

#### `InvalidTerminator`（枚举值）

```cpp
InvalidTerminator
```

枚举值 `InvalidTerminator`。

#### `InvalidTrailer`（枚举值）

```cpp
InvalidTrailer
```

枚举值 `InvalidTrailer`。

#### `BodyTooLarge`（枚举值）

```cpp
BodyTooLarge
```

枚举值 `BodyTooLarge`。

#### `UnexpectedEnd`（枚举值）

```cpp
UnexpectedEnd
```

枚举值 `UnexpectedEnd`。

#### `ChunkedParseResult`（类型）

```cpp
struct ChunkedParseResult final {
```

类型 `ChunkedParseResult`：职责与用法见下列公开成员。

#### `ChunkedParseResult::Error`（字段）

```cpp
ChunkedParseError Error = ChunkedParseError::None
```

字段 `Error`：保存所属类型的状态。

#### `ChunkedParseResult::Consumed`（字段）

```cpp
SizeType Consumed
```

字段 `Consumed`：保存所属类型的状态。

#### `ChunkedParseResult::Complete`（字段）

```cpp
bool Complete = false
```

字段 `Complete`：保存所属类型的状态。

#### `ChunkedParseResult::Succeeded`（方法）

```cpp
bool Succeeded() const noexcept
```

函数 `Succeeded`：按参数完成对应操作。

- 返回：操作结果。
#### `ChunkedParseResult::NeedMore`（方法）

```cpp
bool NeedMore() const noexcept
```

函数 `NeedMore`：按参数完成对应操作。

- 返回：操作结果。
#### `ChunkedDecoder`（类型）

```cpp
class ChunkedDecoder final {
```

类型 `ChunkedDecoder`：职责与用法见下列公开成员。

#### `ChunkedDecoder::ChunkedDecoder`（方法）

```cpp
explicit ChunkedDecoder(SizeType maxBytes = 8 * 1024 * 1024) noexcept : maxBodyBytes(maxBytes)
```

构造 `ChunkedDecoder`：按参数初始化实例。

- 参数 `maxBytes`：输入参数 `maxBytes`。
#### `ChunkedDecoder::MaxBodyBytes`（方法）

```cpp
SizeType MaxBodyBytes() const noexcept
```

函数 `MaxBodyBytes`：按参数完成对应操作。

- 返回：操作结果。
#### `ChunkedDecoder::IsComplete`（方法）

```cpp
bool IsComplete() const noexcept
```

函数 `IsComplete`：按参数完成对应操作。

- 返回：操作结果。
#### `ChunkedDecoder::Trailers`（方法）

```cpp
const HttpHeaders& Trailers() const noexcept
```

函数 `Trailers`：按参数完成对应操作。

- 返回：操作结果。
#### `ChunkedDecoder::Reset`（方法）

```cpp
void Reset() noexcept
```

函数 `Reset`：按参数完成对应操作。

- 返回：操作结果。
#### `ChunkedDecoder::TryDecode`（方法）

```cpp
ChunkedParseResult TryDecode(Collections::Span<const Byte> input, Collections::List<Byte>& output)
```

函数 `TryDecode`：按参数完成对应操作。

- 参数 `input`：输入参数 `input`。
- 参数 `output`：输入参数 `output`。
- 返回：操作结果。
#### `ChunkedEncoder`（类型）

```cpp
class ChunkedEncoder final {
```

类型 `ChunkedEncoder`：职责与用法见下列公开成员。

#### `ChunkedEncoder::Encode`（方法）

```cpp
static bool Encode(Collections::Span<const Byte> input, Collections::List<Byte>& output, SizeType chunkSize = 8192)
```

函数 `Encode`：按参数完成对应操作。

- 参数 `input`：输入参数 `input`。
- 参数 `output`：输入参数 `output`。
- 参数 `chunkSize`：输入参数 `chunkSize`。
- 返回：操作结果。
#### `ChunkedEncoder::AppendFinalChunk`（方法）

```cpp
static void AppendFinalChunk(Collections::List<Byte>& output, const HttpHeaders* trailers = nullptr)
```

函数 `AppendFinalChunk`：按参数完成对应操作。

- 参数 `output`：输入参数 `output`。
- 参数 `trailers`：输入参数 `trailers`。
- 返回：操作结果。
## ASL/Net/Http/ConditionalRequests.h

#### `PreconditionOutcome`（类型）

```cpp
enum class PreconditionOutcome : UInt8 {
```

前置条件求值结论。

#### `Proceed`（枚举值）

```cpp
Proceed
```

条件通过，继续正常处理请求。

#### `NotModified`（枚举值）

```cpp
NotModified
```

命中缓存验证器，返回 304。

#### `PreconditionFailed`（枚举值）

```cpp
PreconditionFailed
```

前置条件失败，返回 412。

#### `ConditionalRequest`（类型）

```cpp
struct ConditionalRequest {
```

一次请求里与前置条件相关的输入（空串表示未带该头）。

#### `ConditionalRequest::Method`（字段）

```cpp
String Method
```

请求方法名。

#### `ConditionalRequest::IfMatch`（字段）

```cpp
String IfMatch
```

If-Match 头原文。

#### `ConditionalRequest::IfNoneMatch`（字段）

```cpp
String IfNoneMatch
```

If-None-Match 头原文。

#### `ConditionalRequest::IfModifiedSince`（字段）

```cpp
String IfModifiedSince
```

If-Modified-Since 头原文。

#### `ConditionalRequest::IfUnmodifiedSince`（字段）

```cpp
String IfUnmodifiedSince
```

If-Unmodified-Since 头原文。

#### `RepresentationState`（类型）

```cpp
struct RepresentationState {
```

目标资源当前表示体的状态。

#### `RepresentationState::Exists`（字段）

```cpp
bool Exists = true
```

资源是否存在（影响 "*" 的匹配）。

#### `RepresentationState::ETag`（字段）

```cpp
String ETag
```

当前 ETag，可带引号或 W/ 前缀；空串表示没有 ETag。

#### `RepresentationState::HasLastModified`（字段）

```cpp
bool HasLastModified = false
```

是否已知 Last-Modified。

#### `RepresentationState::LastModifiedUtc`（字段）

```cpp
Time::DateTime LastModifiedUtc
```

当前表示体的最后修改时刻（UTC）。

#### `PreconditionResult`（类型）

```cpp
struct PreconditionResult {
```

前置条件求值结果。

#### `PreconditionResult::Outcome`（字段）

```cpp
PreconditionOutcome Outcome = PreconditionOutcome::Proceed
```

处理结论。

#### `PreconditionResult::StatusCode`（字段）

```cpp
Int32 StatusCode = 200
```

建议的 HTTP 状态码（200 / 304 / 412）。

#### `PreconditionResult::Reason`（字段）

```cpp
String Reason
```

决策原因，便于日志与审计。

#### `PreconditionResult::EvaluatedIfMatch`（字段）

```cpp
bool EvaluatedIfMatch = false
```

是否评估了 If-Match。

#### `PreconditionResult::EvaluatedIfNoneMatch`（字段）

```cpp
bool EvaluatedIfNoneMatch = false
```

是否评估了 If-None-Match。

#### `PreconditionResult::IgnoredMalformedDate`（字段）

```cpp
bool IgnoredMalformedDate = false
```

是否因日期无法解析而忽略了某个日期条件。

#### `EntityTagValue`（类型）

```cpp
struct EntityTagValue {
```

解析后的单个实体标签。

#### `EntityTagValue::Value`（字段）

```cpp
String Value
```

去掉 W/ 与引号后的标签内容。

#### `EntityTagValue::IsWeak`（字段）

```cpp
bool IsWeak = false
```

是否为弱标签。

#### `EntityTagValue::IsWildcard`（字段）

```cpp
bool IsWildcard = false
```

是否为通配符 "*"。

#### `EntityTagValue::IsValid`（字段）

```cpp
bool IsValid = false
```

是否为可比较的合法标签。

#### `ConditionalRequests`（类型）

```cpp
class ConditionalRequests final {
```

服务端前置条件求值。

#### `ConditionalRequests::ParseETagList`（方法）

```cpp
static Collections::List<EntityTagValue> ParseETagList( const String& text)
```

解析逗号分隔的实体标签列表（引号内的逗号不切分）。

- 参数 `text`：头原文，可含 W/ 前缀、引号与 "*"。
- 返回：有效标签列表。
#### `ConditionalRequests::StrongCompare`（方法）

```cpp
static bool StrongCompare(const String& left, const String& right)
```

两个实体标签的强比较（双方均非弱标签且内容相同）。

- 参数 `left`：左侧标签。
- 参数 `right`：右侧标签。
- 返回：强相等时 true。
#### `ConditionalRequests::WeakCompare`（方法）

```cpp
static bool WeakCompare(const String& left, const String& right)
```

两个实体标签的弱比较（忽略 W/ 前缀）。

- 参数 `left`：左侧标签。
- 参数 `right`：右侧标签。
- 返回：弱相等时 true。
#### `ConditionalRequests::Evaluate`（方法）

```cpp
static PreconditionResult Evaluate(const ConditionalRequest& request, const RepresentationState& state)
```

按 RFC 9110 §13.2.2 顺序求值全部前置条件。

- 参数 `request`：请求里的条件头与方法。
- 参数 `state`：资源当前表示体状态。
- 返回：放行 / 304 / 412 决策及原因。
## ASL/Net/Http/ContentDisposition.h

#### `ContentDisposition`（类型）

```cpp
struct ContentDisposition final {
```

Content-Disposition 头值的结构化表示。

- 说明：字段全部为值语义，可直接拷贝、放进容器或作为返回值。
#### `ContentDisposition::String`（方法）

```cpp
String Type = String("attachment")
```

处置类型（disposition-type）：inline / attachment / 自定义 token。

#### `ContentDisposition::Name`（字段）

```cpp
String Name
```

name 参数（表单字段名，去引号并反转义）。

#### `ContentDisposition::FileName`（字段）

```cpp
String FileName
```

生效的文件名。若原串来自 `filename*`，此字段是解码后的结果； 否则是 `filename` 去引号、反转义后的结果。

#### `ContentDisposition::FileNameExtended`（字段）

```cpp
String FileNameExtended
```

`filename*` 的 RFC 5987 值解码后的结果；头里没有 `filename*` 时为空。若同时存在 `filename` 与 `filename*`，按 RFC 6266 §4.3 的优先级规则，两者都会填充， 但 `FileName` 取本字段的值（extended 形式优先， 与参数在头里出现的先后顺序无关）。

#### `ContentDisposition::FileNameWasExtended`（字段）

```cpp
bool FileNameWasExtended = false
```

`FileName` 的取值是否来自 `filename*`（即是否为 ext-value 解码结果）。

#### `ContentDisposition::Extensions`（字段）

```cpp
Collections::List<String> Extensions
```

未能识别的参数，按 `key=value` 原文保存（引号与反斜杠转义保持 发送方原样），用于无损往返与未知扩展（如 multipart 分段的 `form-data; name="file"; filename="a.txt"` 之外的私有参数）。

#### `ContentDispositionParser`（类型）

```cpp
class ContentDispositionParser final {
```

Content-Disposition 头值的解析器与生成器（无状态，全部静态成员）。

#### `ContentDispositionParser::TryParse`（方法）

```cpp
static bool TryParse(StringView headerValue, ContentDisposition& result, String& error)
```

解析 Content-Disposition 头值。

- 参数 `headerValue`：头值本体（不含头名与冒号，可带首尾 OWS）。
- 参数 `result`：解析成功时写入；失败时保持原样。
- 参数 `error`：失败时写入非空错误说明；成功时被清空。
- 返回：解析成功返回 true。
- 说明：处置类型大小写不敏感：`INLINE` / `Attachment` 会规范化为 小写；其他 token（如 `form-data`）原样保留，不因"不认识"而拒绝。 支持 `name=value`、`name="quoted\"value"`（`\"` 与 `\\` 转义）以及 `filename*=UTF-8''%E4%B8%AD.txt`。
#### `ContentDispositionParser::Format`（方法）

```cpp
static String Format(const ContentDisposition& disposition)
```

生成 Content-Disposition 头值。

- 参数 `disposition`：待序列化的数据。
- 返回：头值文本（不含头名与冒号）。
- 说明：文件名只含可打印 ASCII 且不含 `"` / `\` 时输出 `filename="x"`；否则输出 ASCII fallback（非 ASCII 码点替换为 `_`）加 `filename*=UTF-8''...` 双参数，确保两端都能取到名字。 生成的串可直接被 `TryParse` 还原。
#### `ContentDispositionParser::TryDecodeExtendedValue`（方法）

```cpp
static bool TryDecodeExtendedValue(StringView value, String& out)
```

按 RFC 5987 解码 ext-value：`charset'lang'percent-encoded`。

- 参数 `value`：待解码的 ext-value；外层多余的引号会被忽略。
- 参数 `out`：成功时为解码后的 UTF-8 文本；失败时被清空。
- 返回：成功返回 true；字符集不受支持或百分号转义非法时返回 false。
- 说明：支持 `UTF-8` 与 `ISO-8859-1`（后者按 Latin-1 转成 UTF-8 输出）。 语言标记被忽略；`+` 按字面量处理，不做空格替换。
#### `IsOws`（方法）

```cpp
inline bool IsOws(char value) noexcept
```

RFC 7230 的 OWS：空格或水平制表符。

- 参数 `value`：待判断的字符。
- 返回：是 OWS 时 true。
#### `IsTokenChar`（方法）

```cpp
inline bool IsTokenChar(char value) noexcept
```

RFC 7230 的 tchar：token 允许出现的字符。

- 参数 `value`：待判断的字符。
- 返回：是 token 字符时 true。
#### `ToLowerAscii`（方法）

```cpp
inline char ToLowerAscii(char value) noexcept
```

ASCII 小写化（只处理 A-Z，非 ASCII 字节原样返回）。

- 参数 `value`：字符。
- 返回：小写字符。
#### `EqualsIgnoreCase`（方法）

```cpp
inline bool EqualsIgnoreCase(StringView value, const char* ascii) noexcept
```

忽略大小写比较一个视图与 ASCII 字面量（不分配、不抛异常）。

- 参数 `value`：待比较的视图。
- 参数 `ascii`：以 '\0' 结尾的 ASCII 期望值。
- 返回：完全相等（忽略大小写）时 true。
#### `SkipOws`（方法）

```cpp
inline void SkipOws(StringView text, SizeType& pos) noexcept
```

跳过前导 OWS。

- 参数 `text`：源文本。
- 参数 `pos`：游标，就地前移。
#### `TrimOws`（方法）

```cpp
inline StringView TrimOws(StringView text) noexcept
```

去掉首尾 OWS。

- 参数 `text`：源视图。
- 返回：收窄后的视图（不拷贝）。
#### `ReadToken`（方法）

```cpp
inline StringView ReadToken(StringView text, SizeType& pos) noexcept
```

从游标处读一个 token；不前进时返回空视图。

- 参数 `text`：源文本。
- 参数 `pos`：游标，就地前移到 token 之后。
- 返回：token 视图（指向源文本）。
#### `ReadQuotedString`（方法）

```cpp
inline bool ReadQuotedString(StringView text, SizeType& pos, String& out, String& error)
```

读取带引号的字符串，并还原 `\"` 与 `\\` 转义。

- 参数 `text`：源文本。
- 参数 `pos`：游标，进入时必须指向开引号，返回时指向闭引号之后。
- 参数 `out`：解码结果。
- 参数 `error`：失败时的错误说明。
- 返回：读到闭合引号返回 true。
#### `ReadParameterValue`（方法）

```cpp
inline bool ReadParameterValue(StringView text, SizeType& pos, String& decoded, String& error)
```

读取参数值：quoted-string（解码转义）或 token（原样）。

- 参数 `text`：源文本。
- 参数 `pos`：游标，返回时指向值之后。
- 参数 `decoded`：去引号、反转义后的值。
- 参数 `error`：失败时的错误说明。
- 返回：读取成功返回 true；空值也视为成功。
#### `HexValue`（方法）

```cpp
inline int HexValue(char value) noexcept
```

十六进制数字转数值；非法字符返回 -1。

- 参数 `value`：字符。
- 返回：0-15 或 -1。
#### `AppendLatin1AsUtf8`（方法）

```cpp
inline void AppendLatin1AsUtf8(String& out, unsigned char byte)
```

把一个 Latin-1 字节按 UTF-8 语义追加（0x80 以上编成两字节）。

- 参数 `out`：目标串。
- 参数 `byte`：原始字节。
#### `DecodeExtendedValueImpl`（方法）

```cpp
inline bool DecodeExtendedValueImpl(StringView value, String& out, String& error)
```

RFC 5987 ext-value 的实际解码实现。

- 参数 `value`：ext-value 文本（外层引号应已剥掉）。
- 参数 `out`：解码结果；失败时清空。
- 参数 `error`：失败时的错误说明。
- 返回：成功返回 true。
#### `IsAttrChar`（方法）

```cpp
inline bool IsAttrChar(unsigned char value) noexcept
```

RFC 5987 的 attr-char：放在 ext-value 里无需转义的字符。

- 参数 `value`：字节。
- 返回：是 attr-char 时 true。
#### `AppendPercentEncoded`（方法）

```cpp
inline void AppendPercentEncoded(String& out, StringView value)
```

按 RFC 5987 append 百分号编码的 UTF-8 字节流（不含 charset'' 前缀）。

- 参数 `out`：目标串。
- 参数 `value`：原始 UTF-8 文本。
#### `IsPlainAsciiName`（方法）

```cpp
inline bool IsPlainAsciiName(StringView value) noexcept
```

判断名字能否安全地原样放进 quoted-string。

- 参数 `value`：候选名字。
- 返回：全部为可打印 ASCII 且不含双引号 / 反斜杠时 true。
#### `AppendQuotedValue`（方法）

```cpp
inline void AppendQuotedValue(String& out, StringView value, bool asciiFallback)
```

输出带引号的值；可选的 ASCII 降级把非 ASCII 码点替换为 `_`。

- 参数 `out`：目标串。
- 参数 `value`：原始文本。
- 参数 `asciiFallback`：true 时把非 ASCII 码点折叠成单个 `_`。
#### `FormatImpl`（方法）

```cpp
inline String FormatImpl(const ContentDisposition& disposition)
```

Format 的实际实现。

- 参数 `disposition`：待序列化的数据。
- 返回：头值文本。
#### `TryParse`（方法）

```cpp
inline bool ContentDispositionParser::TryParse(StringView headerValue, ContentDisposition& result, String& error)
```

解析头值；失败返回 false 并写 error。

- 参数 `headerValue`：头值本体。
- 参数 `result`：解析结果，成功时才写入。
- 参数 `error`：错误说明。
- 返回：成功返回 true。
#### `Format`（方法）

```cpp
inline String ContentDispositionParser::Format(const ContentDisposition& disposition)
```

生成头值。

- 参数 `disposition`：待序列化的数据。
- 返回：头值文本。
#### `TryDecodeExtendedValue`（方法）

```cpp
inline bool ContentDispositionParser::TryDecodeExtendedValue(StringView value, String& out)
```

RFC 5987 ext-value 解码。

- 参数 `value`：ext-value 文本。
- 参数 `out`：解码结果。
- 返回：成功返回 true。
## ASL/Net/Http/ContentNegotiation.h

#### `NegotiationKind`（类型）

```cpp
enum class NegotiationKind : UInt8 {
```

协商头的类别（决定 specificity 规则）。

#### `MediaType`（枚举值）

```cpp
MediaType
```

Accept：媒体类型。

#### `Encoding`（枚举值）

```cpp
Encoding
```

Accept-Encoding：内容编码。

#### `Language`（枚举值）

```cpp
Language
```

Accept-Language：语言标签。

#### `NegotiationOption`（类型）

```cpp
struct NegotiationOption {
```

解析后的单条 Accept 项。

#### `NegotiationOption::Value`（字段）

```cpp
String Value
```

规范化后的值（主值，不含参数）。

#### `NegotiationOption::Quality`（字段）

```cpp
Float64 Quality = 1.0
```

q 值（0..1）。

#### `NegotiationOption::Order`（字段）

```cpp
SizeType Order
```

在原始头部中的顺序（从 0 起）。

#### `NegotiationOption::IsWildcard`（字段）

```cpp
bool IsWildcard = false
```

是否为通配符项。

#### `ContentNegotiation`（类型）

```cpp
class ContentNegotiation final {
```

HTTP 主动内容协商。

#### `ContentNegotiation::Parse`（方法）

```cpp
static Collections::List<NegotiationOption> Parse( const String& header, NegotiationKind kind = NegotiationKind::MediaType)
```

解析整条 Accept 系列头部。

- 参数 `header`：头部值（可为空）。
- 参数 `kind`：协商类别。
- 返回：按原文顺序排列的项列表（含 q=0 项）。
#### `ContentNegotiation::QualityOf`（方法）

```cpp
static Float64 QualityOf( const String& header, const String& candidate, NegotiationKind kind = NegotiationKind::MediaType)
```

计算某候选在该 Accept 头下的最终 q 值。

- 参数 `header`：头部值（可为空）。
- 参数 `candidate`：服务器候选（可带参数，只比较主值）。
- 参数 `kind`：协商类别。
- 返回：q 值；不匹配或明确拒绝时为 0。
#### `ContentNegotiation::TrySelect`（方法）

```cpp
static bool TrySelect( const String& header, const Collections::List<String>& offers, String& selected, NegotiationKind kind = NegotiationKind::MediaType)
```

从服务器候选中选出最合适的一个。

- 参数 `header`：请求头部值（可为空）。
- 参数 `offers`：服务器支持的候选（按服务器优先级排列）。
- 参数 `selected`：输出：选中的候选原文。
- 参数 `kind`：协商类别。
- 返回：存在可接受候选时 true；否则应回 406 Not Acceptable。
## ASL/Net/Http/CookieSession.h

#### `CookieSession`（类型）

```cpp
class CookieSession final {
```

类型 `CookieSession`：职责与用法见下列公开成员。

#### `CookieSession::CookieSession`（方法）

```cpp
CookieSession() noexcept : clock(&Time::TimeProvider::System())
```

构造 `CookieSession`：按参数初始化实例。

#### `CookieSession::CookieSession`（方法）

```cpp
explicit CookieSession(Time::TimeProvider& provider) noexcept : clock(&provider)
```

构造 `CookieSession`：按参数初始化实例。

- 参数 `provider`：输入参数 `provider`。
#### `CookieSession::Client`（方法）

```cpp
HttpClient& Client() noexcept
```

函数 `Client`：按参数完成对应操作。

- 返回：操作结果。
#### `CookieSession::Client`（方法）

```cpp
const HttpClient& Client() const noexcept
```

函数 `Client`：按参数完成对应操作。

- 返回：操作结果。
#### `CookieSession::Cookies`（方法）

```cpp
Net::CookieContainer& Cookies() noexcept
```

函数 `Cookies`：按参数完成对应操作。

- 返回：操作结果。
#### `CookieSession::Cookies`（方法）

```cpp
const Net::CookieContainer& Cookies() const noexcept
```

函数 `Cookies`：按参数完成对应操作。

- 返回：操作结果。
#### `CookieSession::Clock`（方法）

```cpp
Time::TimeProvider& Clock() const noexcept
```

函数 `Clock`：按参数完成对应操作。

- 返回：操作结果。
#### `CookieSession::SetClock`（方法）

```cpp
void SetClock(Time::TimeProvider& provider) noexcept
```

函数 `SetClock`：按参数完成对应操作。

- 参数 `provider`：输入参数 `provider`。
- 返回：操作结果。
#### `CookieSession::Send`（方法）

```cpp
HttpResponseMessage Send(HttpRequestMessage request)
```

函数 `Send`：按参数完成对应操作。

- 参数 `request`：输入参数 `request`。
- 返回：操作结果。
#### `CookieSession::SendAsync`（方法）

```cpp
Threading::Task<HttpResponseMessage> SendAsync( const HttpRequestMessage& request)
```

函数 `SendAsync`：按参数完成对应操作。

- 参数 `request`：输入参数 `request`。
- 返回：操作结果。
## ASL/Net/Http/CorsPolicy.h

#### `CorsDecision`（类型）

```cpp
enum class CorsDecision : UInt8 {
```

CORS 处理结论。

#### `NoCorsHeaders`（枚举值）

```cpp
NoCorsHeaders
```

无 Origin，无需输出 CORS 头。

#### `Allow`（枚举值）

```cpp
Allow
```

允许：按结果字段输出响应头。

#### `Deny`（枚举值）

```cpp
Deny
```

拒绝：不输出任何 CORS 头。

#### `CorsRequest`（类型）

```cpp
struct CorsRequest {
```

一次请求里与 CORS 相关的输入。

#### `CorsRequest::Origin`（字段）

```cpp
String Origin
```

Origin 请求头值；为空表示非 CORS 请求。

#### `CorsRequest::Method`（字段）

```cpp
String Method
```

请求方法名（GET / POST / OPTIONS …）。

#### `CorsRequest::AccessControlRequestMethod`（字段）

```cpp
String AccessControlRequestMethod
```

Access-Control-Request-Method 头值。

#### `CorsRequest::AccessControlRequestHeaders`（字段）

```cpp
String AccessControlRequestHeaders
```

Access-Control-Request-Headers 头值（逗号分隔）。

#### `CorsRequest::IsPreflight`（字段）

```cpp
bool IsPreflight = false
```

显式标记为预检请求。

#### `CorsResult`（类型）

```cpp
struct CorsResult {
```

应输出的 CORS 响应头值（空串表示不输出该项）。

#### `CorsResult::Decision`（字段）

```cpp
CorsDecision Decision = CorsDecision::NoCorsHeaders
```

处理结论。

#### `CorsResult::AllowOrigin`（字段）

```cpp
String AllowOrigin
```

Access-Control-Allow-Origin。

#### `CorsResult::AllowMethods`（字段）

```cpp
String AllowMethods
```

Access-Control-Allow-Methods（仅预检）。

#### `CorsResult::AllowHeaders`（字段）

```cpp
String AllowHeaders
```

Access-Control-Allow-Headers（仅预检）。

#### `CorsResult::ExposeHeaders`（字段）

```cpp
String ExposeHeaders
```

Access-Control-Expose-Headers（仅简单请求）。

#### `CorsResult::MaxAge`（字段）

```cpp
String MaxAge
```

Access-Control-Max-Age（仅预检）。

#### `CorsResult::AllowCredentials`（字段）

```cpp
bool AllowCredentials = false
```

是否输出 Access-Control-Allow-Credentials: true。

#### `CorsResult::VaryOrigin`（字段）

```cpp
bool VaryOrigin = false
```

是否必须输出 Vary: Origin。

#### `CorsPolicy`（类型）

```cpp
class CorsPolicy final {
```

CORS 策略配置与决策。

#### `CorsPolicy::CorsPolicy`（方法）

```cpp
CorsPolicy()
```

构造策略（默认允许 GET / HEAD / POST 方法）。

#### `CorsPolicy::AddAllowedOrigin`（方法）

```cpp
bool AddAllowedOrigin(const String& origin)
```

增加允许的 Origin（精确、* 或 *.example.com）。

- 参数 `origin`：Origin 值。
- 返回：非空时 true；重复项不会重复添加。
#### `CorsPolicy::AddAllowedMethod`（方法）

```cpp
bool AddAllowedMethod(const String& method)
```

增加允许的 HTTP 方法。

- 参数 `method`：方法名。
- 返回：非空时 true。
#### `CorsPolicy::AddAllowedHeader`（方法）

```cpp
bool AddAllowedHeader(const String& header)
```

增加允许的请求头（预检用）。

- 参数 `header`：头名。
- 返回：非空时 true。
#### `CorsPolicy::AddExposedHeader`（方法）

```cpp
bool AddExposedHeader(const String& header)
```

增加允许前端读取的响应头。

- 参数 `header`：头名。
- 返回：非空时 true。
#### `CorsPolicy::SetAllowCredentials`（方法）

```cpp
void SetAllowCredentials(bool allow) noexcept
```

设置是否允许凭据（Cookie / Authorization）。

- 参数 `allow`：允许时 true。
#### `CorsPolicy::SetMaxAgeSeconds`（方法）

```cpp
void SetMaxAgeSeconds(Int32 seconds) noexcept
```

设置预检结果可缓存的秒数（0 表示不输出 Max-Age）。

- 参数 `seconds`：秒数，负数按 0 处理。
#### `CorsPolicy::OriginCount`（方法）

```cpp
SizeType OriginCount() const noexcept
```

白名单 Origin 数量。

- 返回：数量。
#### `CorsPolicy::MethodCount`（方法）

```cpp
SizeType MethodCount() const noexcept
```

允许的方法数量。

- 返回：数量。
#### `CorsPolicy::Evaluate`（方法）

```cpp
CorsResult Evaluate(const CorsRequest& request) const
```

对一次请求做 CORS 决策。

- 参数 `request`：请求里的 Origin / 方法 / 预检头。
- 返回：决策与应输出的响应头值。
## ASL/Net/Http/ForwardedHeaders.h

#### `ForwardedRequest`（类型）

```cpp
struct ForwardedRequest {
```

一次请求里与转发相关的输入。

#### `ForwardedRequest::Forwarded`（字段）

```cpp
String Forwarded
```

RFC 7239 Forwarded 头值，可为空。

#### `ForwardedRequest::XForwardedFor`（字段）

```cpp
String XForwardedFor
```

X-Forwarded-For 头值，可为空。

#### `ForwardedRequest::XForwardedProto`（字段）

```cpp
String XForwardedProto
```

X-Forwarded-Proto 头值，可为空。

#### `ForwardedRequest::XForwardedHost`（字段）

```cpp
String XForwardedHost
```

X-Forwarded-Host 头值，可为空。

#### `ForwardedRequest::XForwardedPort`（字段）

```cpp
String XForwardedPort
```

X-Forwarded-Port 头值，可为空。

#### `ForwardedRequest::PeerAddress`（字段）

```cpp
ASL::Network::IPAddress PeerAddress
```

TCP 直连对端地址。

#### `ForwardedRequest::HasPeerAddress`（字段）

```cpp
bool HasPeerAddress = false
```

是否提供了直连对端地址。

#### `ForwardedRequest::String`（方法）

```cpp
String FallbackScheme = String("http")
```

无可信转发头时使用的 scheme。

#### `ForwardedRequest::FallbackHost`（字段）

```cpp
String FallbackHost
```

无可信转发头时使用的 host。

#### `ForwardedElement`（类型）

```cpp
struct ForwardedElement {
```

解析 RFC 7239 Forwarded 头得到的单个元素。

#### `ForwardedElement::For`（字段）

```cpp
String For
```

for 参数原文。

#### `ForwardedElement::Proto`（字段）

```cpp
String Proto
```

proto 参数原文。

#### `ForwardedElement::Host`（字段）

```cpp
String Host
```

host 参数原文。

#### `ForwardedContext`（类型）

```cpp
struct ForwardedContext {
```

解析后的请求来源信息。

#### `ForwardedContext::ClientAddressText`（字段）

```cpp
String ClientAddressText
```

推断出的客户端地址原文。

#### `ForwardedContext::ClientAddress`（字段）

```cpp
ASL::Network::IPAddress ClientAddress
```

推断出的客户端 IP。

#### `ForwardedContext::HasClientAddress`（字段）

```cpp
bool HasClientAddress = false
```

客户端 IP 是否解析成功。

#### `ForwardedContext::Scheme`（字段）

```cpp
String Scheme
```

最终采用的 scheme。

#### `ForwardedContext::Host`（字段）

```cpp
String Host
```

最终采用的 host（不含端口）。

#### `ForwardedContext::Port`（字段）

```cpp
Int32 Port
```

最终采用的端口；0 表示未知。

#### `ForwardedContext::ProxyChain`（字段）

```cpp
Collections::List<String> ProxyChain
```

从左到右的完整跳链（含直连对端）。

#### `ForwardedContext::TrustedHops`（字段）

```cpp
SizeType TrustedHops
```

从右往左连续剥掉的可信跳数。

#### `ForwardedContext::ForwardedHeadersTrusted`（字段）

```cpp
bool ForwardedHeadersTrusted = false
```

直连对端是否为可信代理（决定能否采信 Proto / Host）。

#### `ForwardedContext::ProtoTrusted`（字段）

```cpp
bool ProtoTrusted = false
```

是否实际采信了转发的 Proto。

#### `ForwardedContext::HostTrusted`（字段）

```cpp
bool HostTrusted = false
```

是否实际采信了转发的 Host。

#### `ForwardedHeaders`（类型）

```cpp
class ForwardedHeaders final {
```

可信代理链解析器。

#### `ForwardedHeaders::ForwardedHeaders`（方法）

```cpp
ForwardedHeaders()
```

构造空的可信代理列表。

#### `ForwardedHeaders::ForwardedHeaders`（方法）

```cpp
explicit ForwardedHeaders(const Collections::List<String>& trustedCidrs)
```

按 CIDR 列表构造。

- 参数 `trustedCidrs`：可信代理网段文本（如 10.0.0.0/8）。
#### `ForwardedHeaders::AddTrustedProxy`（方法）

```cpp
bool AddTrustedProxy(const String& cidr)
```

增加一个可信代理网段。

- 参数 `cidr`：CIDR 文本，也可写单个 IP（按 /32 或 /128）。
- 返回：解析成功时 true。
#### `ForwardedHeaders::ClearTrustedProxies`（方法）

```cpp
void ClearTrustedProxies()
```

清空可信代理列表。

#### `ForwardedHeaders::TrustedProxyCount`（方法）

```cpp
SizeType TrustedProxyCount() const noexcept
```

可信代理网段数量。

- 返回：数量。
#### `ForwardedHeaders::IsTrusted`（方法）

```cpp
bool IsTrusted(const ASL::Network::IPAddress& address) const
```

地址是否落在任一可信网段内。

- 参数 `address`：IP 地址。
- 返回：可信时 true。
#### `ForwardedHeaders::ParseForwarded`（方法）

```cpp
static Collections::List<ForwardedElement> ParseForwarded( const String& text)
```

解析 RFC 7239 Forwarded 头。

- 参数 `text`：头值。
- 返回：按原文顺序的元素列表。
#### `ForwardedHeaders::Resolve`（方法）

```cpp
ForwardedContext Resolve(const ForwardedRequest& request) const
```

解析整条转发链，得到客户端来源与可信的 scheme / host。

- 参数 `request`：请求里的转发头与直连对端。
- 返回：解析结果。
## ASL/Net/Http/Headers.h

#### `IsTokenChar`（方法）

```cpp
inline bool IsTokenChar(char c) noexcept
```

按 RFC 9110 判断字符是否属于 token（头部标识符或某些参数值）。

- 参数 `c`：待判断的单字节字符。
- 返回：字母数字或 `!#$%&'*+-.^_`|~` 返回 true。
#### `IsOws`（方法）

```cpp
inline bool IsOws(char c) noexcept
```

判断是否为可选空白（OWS）：仅空格或制表符。

- 参数 `c`：待判断字符。
- 返回：空格或制表符返回 true。
#### `SkipOws`（方法）

```cpp
inline void SkipOws(const String& text, SizeType& pos) noexcept
```

原地跳过 text 中从 pos 开始的连续 OWS。

- 参数 `text`：输入字符串。
- 参数 `pos`：当前位置，被推进到第一个非空白字符。
#### `TryReadToken`（方法）

```cpp
inline bool TryReadToken(const String& text, SizeType& pos, String& out)
```

从 pos 读取一个 token，成功时把结果写入 out 并前移 pos。

- 参数 `text`：输入字符串。
- 参数 `pos`：当前位置，成功时被推进到 token 之后。
- 参数 `out`：接收读到的 token。
- 返回：读到至少一个 token 字符返回 true。
#### `TryReadQuotedStringRaw`（方法）

```cpp
inline bool TryReadQuotedStringRaw(const String& text, SizeType& pos, String& out)
```

读取 quoted-string，保留从首个 '"' 到闭合 '"' 的**原文**（含引号和转义）

- 参数 `text`：输入字符串。
- 参数 `pos`：当前位置，须指向开头引号；成功时推进到闭合引号之后。
- 参数 `out`：接收含首尾引号的原始文本。
- 返回：读到合法的闭合引号返回 true，未闭合返回 false。
#### `Unquote`（方法）

```cpp
inline String Unquote(const String& value)
```

去掉外层引号。注意：.NET 的 ContentDisposition.Name / FileName **只剥首尾引号，不还原反斜杠转义**（"a\"b" → a\"b），与此保持一致。

- 参数 `value`：待去引号的值；长度不足或首尾非引号时原样返回。
- 返回：去掉首尾引号后的文本。
#### `NeedsQuoting`（方法）

```cpp
inline bool NeedsQuoting(const String& value) noexcept
```

判断值是否必须加引号才能作为 token 参数值。

- 参数 `value`：待判断的字符串。
- 返回：空串或含非 token 字符返回 true。
#### `QuoteIfNeeded`（方法）

```cpp
inline String QuoteIfNeeded(const String& value)
```

需要时加引号，并转义内部的双引号与反斜杠

- 参数 `value`：待处理的值；本身是合法 token 时不加引号。
- 返回：必要时为带转义的 quoted-string，否则原值。
#### `EqualsIgnoreCase`（方法）

```cpp
inline bool EqualsIgnoreCase(const String& left, const char* right) noexcept
```

按 ASCII 忽略大小写比较字符串与 null 结尾的字面量。

- 参数 `left`：待比较的字符串。
- 参数 `right`：null 结尾的比较文本，通常是一个指令或参数名。
- 返回：两串忽略大小写后完全相同返回 true。
#### `TrimOws`（方法）

```cpp
inline String TrimOws(const String& text)
```

去掉字符串首尾的可选空白（OWS）。

- 参数 `text`：待处理的字符串。
- 返回：首尾空白被剥离的子串。
#### `TryParseUInt64`（方法）

```cpp
inline bool TryParseUInt64(const String& text, UInt64& value) noexcept
```

严格解析无符号十进制整数（不接受 +/- / 空）

- 参数 `text`：仅含数字的文本，可为空。
- 参数 `value`：成功时写入解析值；失败时不保证其值。
- 返回：全为数字且不溢出 UInt64 返回 true。
#### `FromUInt64`（方法）

```cpp
inline String FromUInt64(UInt64 value)
```

把无符号 64 位整数转成十进制字符串。

- 参数 `value`：要转换的非负整数。
- 返回：无前导零的十进制文本。
#### `Fnv1a`（方法）

```cpp
inline UInt64 Fnv1a(const String& text) noexcept
```

对字符串计算 FNV-1a 64 位哈希，供各头部值 GetHashCode 使用。

- 参数 `text`：输入文本，按字节逐字符处理。
- 返回：64 位哈希值。
#### `HashCombine`（方法）

```cpp
inline void HashCombine(UInt64& hash, UInt64 value) noexcept
```

把一个值混合进已有的 64 位哈希（原地更新）。

- 参数 `hash`：累积哈希，被原地更新。
- 参数 `value`：要混入的新值。
#### `HexDigit`（方法）

```cpp
inline int HexDigit(char c) noexcept
```

把十六进制字符转成 0..15 的数值。

- 参数 `c`：字符，大小写均可。
- 返回：对应数值；非十六进制字符返回 -1。
#### `DecodeExtendedValue`（方法）

```cpp
inline String DecodeExtendedValue(const String& raw)
```

RFC 5987 解码：charset'lang'pct-encoded，支持 UTF-8 与 ISO-8859-1

- 参数 `raw`：参数原始文本，不符合 charset'lang'value 形式时无法解码。
- 返回：解码后的文本；不合规返回空串。
#### `EncodeExtendedValue`（方法）

```cpp
inline String EncodeExtendedValue(const String& value)
```

RFC 5987 编码：UTF-8 字节里除 attr-char 外都转成 %XX

- 参数 `value`：要编码的原始文本。
- 返回：形如 `utf-8''...` 的编码串。
#### `NameValueHeaderValue`（类型）

```cpp
class NameValueHeaderValue {
```

类型 `NameValueHeaderValue`：职责与用法见下列公开成员。

#### `NameValueHeaderValue::NameValueHeaderValue`（方法）

```cpp
NameValueHeaderValue()
```

构造名为空、无值的项。

#### `NameValueHeaderValue::NameValueHeaderValue`（方法）

```cpp
explicit NameValueHeaderValue(const String& name) : nameValue(name)
```

构造只有名称、没有 '=' 的项。

- 参数 `name`：参数名 token。
#### `NameValueHeaderValue::NameValueHeaderValue`（方法）

```cpp
NameValueHeaderValue(const String& name, const String& value) : nameValue(name), valueValue(value)
```

构造 name=value 形式的项。

- 参数 `name`：参数名 token。
- 参数 `value`：参数值，含引号时保留原文。
#### `NameValueHeaderValue::Name`（方法）

```cpp
const String& Name() const noexcept
```

获取参数名。

- 返回：名称 token。
#### `NameValueHeaderValue::SetName`（方法）

```cpp
void SetName(const String& value)
```

设置参数名。

- 参数 `value`：新的名称。
#### `NameValueHeaderValue::Value`（方法）

```cpp
const String& Value() const noexcept
```

获取参数值原文。

- 返回：值文本；无值时为空串。
#### `NameValueHeaderValue::SetValue`（方法）

```cpp
void SetValue(const String& value)
```

设置参数值；传空串等同于移除 '='。

- 参数 `value`：新的值文本。
#### `NameValueHeaderValue::HasValue`（方法）

```cpp
bool HasValue() const noexcept
```

判断该项是否带 '=' 值。

- 返回：值非空返回 true。
#### `NameValueHeaderValue::TryParse`（方法）

```cpp
static bool TryParse(const String& text, NameValueHeaderValue& result)
```

解析 name[=value] 文本，'=' 两侧容忍空白。

- 参数 `text`：待解析文本。
- 参数 `result`：成功时写入解析结果。
- 返回：格式合法且无多余字符返回 true。
#### `NameValueHeaderValue::Parse`（方法）

```cpp
static NameValueHeaderValue Parse(const String& text)
```

解析 name[=value] 文本，失败抛 `FormatException`。

- 参数 `text`：待解析文本。
- 返回：解析出的项。
#### `NameValueHeaderValue::ToString`（方法）

```cpp
String ToString() const
```

按 .NET 规范输出 name 或 name=value。

- 返回：序列化后的字符串，无值时只有名称。
#### `NameValueHeaderValue::Equals`（方法）

```cpp
bool Equals(const NameValueHeaderValue& other) const
```

按序列化文本逐字符比较两项。

- 参数 `other`：要比较的项。
- 返回：ToString 相同返回 true。
#### `NameValueHeaderValue::operator`（方法）

```cpp
bool operator==(const NameValueHeaderValue& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `NameValueHeaderValue::operator`（方法）

```cpp
bool operator!=(const NameValueHeaderValue& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `NameValueHeaderValue::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const noexcept
```

基于序列化文本的哈希。

- 返回：与 Equals 一致的哈希值。
#### `ParameterList`（别名）

```cpp
using ParameterList = Collections::List<NameValueHeaderValue>
```

别名 `ParameterList`：等价于声明中的目标类型。

#### `TryParseParameters`（方法）

```cpp
inline bool TryParseParameters(const String& text, SizeType& pos, ParameterList& parameters)
```

解析 "; name[=value]" 序列；返回是否成功，参数追加到 parameters

- 参数 `text`：输入文本。
- 参数 `pos`：起始位置，成功时推进到参数序列之后。
- 参数 `parameters`：解析出的参数被追加到该列表，不先清空。
- 返回：全部参数合法返回 true；尾随分号或非参数内容返回 false。
#### `AppendParameters`（方法）

```cpp
inline void AppendParameters(StringBuilder& builder, const ParameterList& parameters)
```

把参数列表按 "; " 分隔追加到 builder，与 .NET 输出一致。

- 参数 `builder`：接收输出的字符串构造器。
- 参数 `parameters`：要序列化的参数，顺序不变。
#### `FindParameter`（方法）

```cpp
inline const String* FindParameter(const ParameterList& parameters, const char* name) noexcept
```

函数 `FindParameter`：按参数完成对应操作。

- 参数 `parameters`：输入参数 `parameters`。
- 参数 `name`：输入参数 `name`。
- 返回：操作结果。
#### `MediaTypeHeaderValue`（类型）

```cpp
class MediaTypeHeaderValue {
```

类型 `MediaTypeHeaderValue`：职责与用法见下列公开成员。

#### `MediaTypeHeaderValue::~MediaTypeHeaderValue`（方法）

```cpp
virtual ~MediaTypeHeaderValue()
```

虚析构：本类有虚函数（AppendExtra），派生类可能经基类指针销毁。

#### `MediaTypeHeaderValue::MediaTypeHeaderValue`（方法）

```cpp
MediaTypeHeaderValue()
```

构造无媒体类型的空值。

#### `MediaTypeHeaderValue::MediaTypeHeaderValue`（方法）

```cpp
explicit MediaTypeHeaderValue(const String& mediaType) : mediaTypeValue(mediaType)
```

由完整的 "type/subtype" 字符串构造。

- 参数 `mediaType`：媒体类型文本，通常为 type/subtype 形式。
#### `MediaTypeHeaderValue::MediaTypeHeaderValue`（方法）

```cpp
MediaTypeHeaderValue(const String& type, const String& subtype) : mediaTypeValue(type + String("/") + subtype)
```

由类型与子类型两部分构造，自动拼接斜杠。

- 参数 `type`：主类型，如 "text"。
- 参数 `subtype`：子类型，如 "plain"。
#### `MediaTypeHeaderValue::MediaType`（方法）

```cpp
const String& MediaType() const noexcept
```

获取媒体类型文本。

- 返回：形如 "type/subtype" 的字符串。
#### `MediaTypeHeaderValue::SetMediaType`（方法）

```cpp
void SetMediaType(const String& value)
```

设置媒体类型文本。

- 参数 `value`：新的 type/subtype 文本。
#### `MediaTypeHeaderValue::Parameters`（方法）

```cpp
const HeadersDetail::ParameterList& Parameters() const noexcept
```

获取参数列表（只读）。

- 返回：常量参数列表引用。
#### `MediaTypeHeaderValue::Parameters`（方法）

```cpp
HeadersDetail::ParameterList& Parameters() noexcept
```

获取参数列表（可修改）。

- 返回：参数列表的可变引用。
#### `MediaTypeHeaderValue::CharSet`（方法）

```cpp
String CharSet() const
```

获取 charset 参数值。

- 返回：charset 值；不存在时为空串。
#### `MediaTypeHeaderValue::SetCharSet`（方法）

```cpp
void SetCharSet(const String& value)
```

设置 charset 参数，已存在则覆盖。

- 参数 `value`：字符集名，如 "utf-8"。
#### `MediaTypeHeaderValue::TryParse`（方法）

```cpp
static bool TryParse(const String& text, MediaTypeHeaderValue& result)
```

解析 "type/subtype[; param=value...]"，不抛异常。

- 参数 `text`：待解析的媒体类型文本。
- 参数 `result`：成功时写入结果。
- 返回：格式合法返回 true。
#### `MediaTypeHeaderValue::Parse`（方法）

```cpp
static MediaTypeHeaderValue Parse(const String& text)
```

解析媒体类型文本，失败抛 `FormatException`。

- 参数 `text`：待解析文本。
- 返回：解析出的媒体类型。
#### `MediaTypeHeaderValue::ToString`（方法）

```cpp
String ToString() const
```

按 .NET 规范序列化：媒体类型、参数及派生类的额外部分。

- 返回：规范化后的头部值字符串。
#### `MediaTypeHeaderValue::Equals`（方法）

```cpp
bool Equals(const MediaTypeHeaderValue& other) const
```

按序列化文本比较两个媒体类型。

- 参数 `other`：要比较的值。
- 返回：ToString 相同返回 true。
#### `MediaTypeHeaderValue::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const noexcept
```

基于序列化文本与派生类额外状态的哈希。

- 返回：与 Equals 一致的哈希值。
#### `MediaTypeWithQualityHeaderValue`（类型）

```cpp
class MediaTypeWithQualityHeaderValue : public MediaTypeHeaderValue {
```

类型 `MediaTypeWithQualityHeaderValue`：职责与用法见下列公开成员。

#### `MediaTypeWithQualityHeaderValue::MediaTypeWithQualityHeaderValue`（方法）

```cpp
MediaTypeWithQualityHeaderValue()
```

构造无媒体类型的空值。

#### `MediaTypeWithQualityHeaderValue::MediaTypeWithQualityHeaderValue`（方法）

```cpp
explicit MediaTypeWithQualityHeaderValue(const String& mediaType) : MediaTypeHeaderValue(mediaType)
```

由完整媒体类型文本构造，q 值可在之后解析获得。

- 参数 `mediaType`：type/subtype 形式的文本。
#### `MediaTypeWithQualityHeaderValue::HasQuality`（方法）

```cpp
bool HasQuality() const noexcept
```

是否有可识别的 q 值（q=-1 / q=abc 会保留在参数里但返回 false）

- 返回：存在合法 q 参数返回 true。
#### `MediaTypeWithQualityHeaderValue::Quality`（方法）

```cpp
const String& Quality() const noexcept
```

获取 q 值的原始文本。

- 返回：q 文本；不存在时为空串。
#### `MediaTypeWithQualityHeaderValue::QualityValue`（方法）

```cpp
Float64 QualityValue() const noexcept
```

获取 q 值的数值形式。

- 返回：转换为浮点的质量值；无合法 q 时返回 0.0。
#### `MediaTypeWithQualityHeaderValue::TryParse`（方法）

```cpp
static bool TryParse(const String& text, MediaTypeWithQualityHeaderValue& result)
```

函数 `TryParse`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 参数 `result`：输入参数 `result`。
- 返回：操作结果。
#### `MediaTypeWithQualityHeaderValue::Parse`（方法）

```cpp
static MediaTypeWithQualityHeaderValue Parse(const String& text)
```

解析带 q 值的媒体类型，失败抛 `FormatException`。

- 参数 `text`：待解析文本。
- 返回：解析出的值。
#### `ContentDispositionHeaderValue`（类型）

```cpp
class ContentDispositionHeaderValue {
```

类型 `ContentDispositionHeaderValue`：职责与用法见下列公开成员。

#### `ContentDispositionHeaderValue::ContentDispositionHeaderValue`（方法）

```cpp
ContentDispositionHeaderValue()
```

构造处置类型为空的默认值。

#### `ContentDispositionHeaderValue::ContentDispositionHeaderValue`（方法）

```cpp
explicit ContentDispositionHeaderValue(const String& type) : dispositionType(type)
```

由处置类型构造（如 "attachment"）。

- 参数 `type`：处置类型 token。
#### `ContentDispositionHeaderValue::DispositionType`（方法）

```cpp
const String& DispositionType() const noexcept
```

获取处置类型。

- 返回：如 "attachment" 或 "form-data"。
#### `ContentDispositionHeaderValue::SetDispositionType`（方法）

```cpp
void SetDispositionType(const String& value)
```

设置处置类型。

- 参数 `value`：新的处置类型。
#### `ContentDispositionHeaderValue::Parameters`（方法）

```cpp
const HeadersDetail::ParameterList& Parameters() const noexcept
```

获取参数列表（只读）。

- 返回：常量参数列表引用。
#### `ContentDispositionHeaderValue::Parameters`（方法）

```cpp
HeadersDetail::ParameterList& Parameters() noexcept
```

获取参数列表（可修改）。

- 返回：参数列表的可变引用。
#### `ContentDispositionHeaderValue::Name`（方法）

```cpp
String Name() const
```

获取 name 参数值。

- 返回：去引号后的名称；不存在返回空串。
#### `ContentDispositionHeaderValue::SetName`（方法）

```cpp
void SetName(const String& value)
```

设置 name 参数。

- 参数 `value`：字段名称，必要时加引号。
#### `ContentDispositionHeaderValue::FileName`（方法）

```cpp
String FileName() const
```

获取 filename 参数值。

- 返回：去引号后的文件名；不存在返回空串。
#### `ContentDispositionHeaderValue::SetFileName`（方法）

```cpp
void SetFileName(const String& value)
```

设置 filename 参数。

- 参数 `value`：文件名，必要时加引号。
#### `ContentDispositionHeaderValue::FileNameStar`（方法）

```cpp
String FileNameStar() const
```

filename* 返回**解码后**的文本（.NET 语义）

- 返回：RFC 5987 解码后的文件名；参数不存在或不合规返回空串。
#### `ContentDispositionHeaderValue::SetFileNameStar`（方法）

```cpp
void SetFileNameStar(const String& value)
```

设置 filename*，按 RFC 5987 编码为 utf-8''%XX

- 参数 `value`：原始文件名文本。
#### `ContentDispositionHeaderValue::HasSize`（方法）

```cpp
bool HasSize() const
```

判断是否存在合法的非负整数 size 参数。

- 返回：size 参数存在且可解析返回 true。
#### `ContentDispositionHeaderValue::SizeValue`（方法）

```cpp
UInt64 SizeValue() const
```

获取 size 参数值。

- 返回：字节数；参数不存在或不合法返回 0。
#### `ContentDispositionHeaderValue::SetSize`（方法）

```cpp
void SetSize(UInt64 value)
```

设置 size 参数（字节数），已存在则覆盖。

- 参数 `value`：非负字节数。
#### `ContentDispositionHeaderValue::TryParse`（方法）

```cpp
static bool TryParse(const String& text, ContentDispositionHeaderValue& result)
```

函数 `TryParse`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 参数 `result`：输入参数 `result`。
- 返回：操作结果。
#### `ContentDispositionHeaderValue::Parse`（方法）

```cpp
static ContentDispositionHeaderValue Parse(const String& text)
```

解析内容处置头，失败抛 `FormatException`。

- 参数 `text`：待解析文本。
- 返回：解析出的值。
#### `ContentDispositionHeaderValue::ToString`（方法）

```cpp
String ToString() const
```

按 .NET 规范序列化处置类型与参数。

- 返回：规范化后的头部值。
#### `ContentDispositionHeaderValue::Equals`（方法）

```cpp
bool Equals(const ContentDispositionHeaderValue& other) const
```

按序列化文本比较两项。

- 参数 `other`：要比较的值。
- 返回：ToString 相同返回 true。
#### `ContentDispositionHeaderValue::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const noexcept
```

基于序列化文本的哈希。

- 返回：与 Equals 一致的哈希值。
#### `ContentRangeHeaderValue`（类型）

```cpp
class ContentRangeHeaderValue {
```

类型 `ContentRangeHeaderValue`：职责与用法见下列公开成员。

#### `ContentRangeHeaderValue::ContentRangeHeaderValue`（方法）

```cpp
ContentRangeHeaderValue()
```

构造无区间、无长度的空值。

#### `ContentRangeHeaderValue::ContentRangeHeaderValue`（方法）

```cpp
ContentRangeHeaderValue(UInt64 from, UInt64 to, UInt64 length) : fromValue(from), toValue(to), lengthValue(length), hasRange(true), hasLength(true)
```

完整区间 + 总长度

- 参数 `from`：区间起始偏移（含）。
- 参数 `to`：区间结束偏移（含），须不小于 from 且小于 length。
- 参数 `length`：资源总长度，须大于 to。
- 说明：违反约束时抛 `ArgumentOutOfRangeException`。
#### `ContentRangeHeaderValue::ContentRangeHeaderValue`（方法）

```cpp
explicit ContentRangeHeaderValue(UInt64 length) : lengthValue(length), hasLength(true)
```

只有总长度："bytes */200"

- 参数 `length`：资源总长度。
#### `ContentRangeHeaderValue::FromRange`（方法）

```cpp
static ContentRangeHeaderValue FromRange(UInt64 from, UInt64 to)
```

区间 + 未知总长度："bytes 0-99/*"

- 参数 `from`：区间起始偏移（含）。
- 参数 `to`：区间结束偏移（含），须不小于 from。
- 返回：仅含区间、无总长度的值。
#### `ContentRangeHeaderValue::Unit`（方法）

```cpp
const String& Unit() const noexcept
```

获取范围单位。

- 返回：单位文本，默认 "bytes"。
#### `ContentRangeHeaderValue::SetUnit`（方法）

```cpp
void SetUnit(const String& value)
```

设置范围单位。

- 参数 `value`：单位文本，如 "bytes"。
#### `ContentRangeHeaderValue::HasRange`（方法）

```cpp
bool HasRange() const noexcept
```

判断是否给出了具体区间。

- 返回：有区间返回 true；否则输出为 "*"。
#### `ContentRangeHeaderValue::HasLength`（方法）

```cpp
bool HasLength() const noexcept
```

判断是否给出了总长度。

- 返回：有总长度返回 true。
#### `ContentRangeHeaderValue::From`（方法）

```cpp
UInt64 From() const noexcept
```

获取区间起始偏移。

- 返回：起始偏移；无区间时无意义。
#### `ContentRangeHeaderValue::To`（方法）

```cpp
UInt64 To() const noexcept
```

获取区间结束偏移（含）。

- 返回：结束偏移；无区间时无意义。
#### `ContentRangeHeaderValue::Length`（方法）

```cpp
UInt64 Length() const noexcept
```

获取资源总长度。

- 返回：总长度；未提供时为 0。
#### `ContentRangeHeaderValue::TryParse`（方法）

```cpp
static bool TryParse(const String& text, ContentRangeHeaderValue& result)
```

解析形如 "bytes 0-99/200" 或 "bytes */200" 的内容范围。

- 参数 `text`：待解析文本。
- 参数 `result`：成功时写入结果。
- 返回：格式合法且区间落在长度内返回 true。
#### `ContentRangeHeaderValue::Parse`（方法）

```cpp
static ContentRangeHeaderValue Parse(const String& text)
```

解析内容范围文本，失败抛 `FormatException`。

- 参数 `text`：待解析文本。
- 返回：解析出的值。
#### `ContentRangeHeaderValue::ToString`（方法）

```cpp
String ToString() const
```

按 .NET 规范输出 "unit from-to/length"，缺失部分用 * 表示。

- 返回：序列化后的头部值。
#### `ContentRangeHeaderValue::Equals`（方法）

```cpp
bool Equals(const ContentRangeHeaderValue& other) const
```

按序列化文本比较两项。

- 参数 `other`：要比较的值。
- 返回：ToString 相同返回 true。
#### `ContentRangeHeaderValue::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const noexcept
```

基于序列化文本的哈希。

- 返回：与 Equals 一致的哈希值。
#### `RangeItemHeaderValue`（类型）

```cpp
class RangeItemHeaderValue {
```

类型 `RangeItemHeaderValue`：职责与用法见下列公开成员。

#### `RangeItemHeaderValue::RangeItemHeaderValue`（方法）

```cpp
RangeItemHeaderValue()
```

构造空范围项。

#### `RangeItemHeaderValue::RangeItemHeaderValue`（方法）

```cpp
RangeItemHeaderValue(UInt64 from, UInt64 to) : hasFrom(true), hasTo(true), fromValue(from), toValue(to)
```

构造闭区间 [from, to]。

- 参数 `from`：起始偏移（含）。
- 参数 `to`：结束偏移（含）。
#### `RangeItemHeaderValue::FromStart`（方法）

```cpp
static RangeItemHeaderValue FromStart(UInt64 from)
```

构造从指定偏移到末尾的开放区间（如 "500-"）。

- 参数 `from`：起始偏移。
- 返回：只有起始值的范围项。
#### `RangeItemHeaderValue::Suffix`（方法）

```cpp
static RangeItemHeaderValue Suffix(UInt64 count)
```

构造后缀范围（如 "-500"，表示最后 500 个字节）。

- 参数 `count`：从末尾起的字节数。
- 返回：只有结束值的范围项。
#### `RangeItemHeaderValue::HasFrom`（方法）

```cpp
bool HasFrom() const noexcept
```

判断是否指定了起始偏移。

- 返回：有起始值返回 true。
#### `RangeItemHeaderValue::HasTo`（方法）

```cpp
bool HasTo() const noexcept
```

判断是否指定了结束偏移或后缀长度。

- 返回：有结束值返回 true。
#### `RangeItemHeaderValue::From`（方法）

```cpp
UInt64 From() const noexcept
```

获取起始偏移。

- 返回：起始值；未指定时为 0。
#### `RangeItemHeaderValue::To`（方法）

```cpp
UInt64 To() const noexcept
```

获取结束偏移或后缀长度。

- 返回：结束值；未指定时为 0。
#### `RangeItemHeaderValue::ToString`（方法）

```cpp
String ToString() const
```

按 "from-to" 格式输出，缺失端留空。

- 返回：如 "0-99"、"500-" 或 "-500"。
#### `RangeItemHeaderValue::Equals`（方法）

```cpp
bool Equals(const RangeItemHeaderValue& other) const
```

按序列化文本比较两项。

- 参数 `other`：要比较的值。
- 返回：ToString 相同返回 true。
#### `RangeHeaderValue`（类型）

```cpp
class RangeHeaderValue {
```

类型 `RangeHeaderValue`：职责与用法见下列公开成员。

#### `RangeHeaderValue::RangeHeaderValue`（方法）

```cpp
RangeHeaderValue()
```

构造无范围项的空值。

#### `RangeHeaderValue::RangeHeaderValue`（方法）

```cpp
RangeHeaderValue(UInt64 from, UInt64 to)
```

构造含单个闭区间的 Range 头。

- 参数 `from`：起始偏移（含）。
- 参数 `to`：结束偏移（含）。
#### `RangeHeaderValue::Unit`（方法）

```cpp
const String& Unit() const noexcept
```

获取范围单位。

- 返回：单位文本，默认 "bytes"。
#### `RangeHeaderValue::SetUnit`（方法）

```cpp
void SetUnit(const String& value)
```

设置范围单位。

- 参数 `value`：单位文本。
#### `RangeHeaderValue::Ranges`（方法）

```cpp
const Collections::List<RangeItemHeaderValue>& Ranges() const noexcept
```

获取范围项列表（只读）。

- 返回：常量列表引用。
#### `RangeHeaderValue::Ranges`（方法）

```cpp
Collections::List<RangeItemHeaderValue>& Ranges() noexcept
```

获取范围项列表（可修改）。

- 返回：列表的可变引用。
#### `RangeHeaderValue::TryParse`（方法）

```cpp
static bool TryParse(const String& text, RangeHeaderValue& result)
```

解析 "bytes=0-99, 200-299" 形式的 Range 头。

- 参数 `text`：待解析文本。
- 参数 `result`：成功时写入结果。
- 返回：至少一个合法范围项且无多余字符返回 true。
#### `RangeHeaderValue::Parse`（方法）

```cpp
static RangeHeaderValue Parse(const String& text)
```

解析 Range 头文本，失败抛 `FormatException`。

- 参数 `text`：待解析文本。
- 返回：解析出的值。
#### `RangeHeaderValue::ToString`（方法）

```cpp
String ToString() const
```

按 "unit=r1, r2" 格式输出，范围项以 ", " 分隔。

- 返回：规范化后的头部值。
#### `RangeHeaderValue::Equals`（方法）

```cpp
bool Equals(const RangeHeaderValue& other) const
```

按序列化文本比较两项。

- 参数 `other`：要比较的值。
- 返回：ToString 相同返回 true。
#### `RangeHeaderValue::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const noexcept
```

基于序列化文本的哈希。

- 返回：与 Equals 一致的哈希值。
#### `AuthenticationHeaderValue`（类型）

```cpp
class AuthenticationHeaderValue {
```

类型 `AuthenticationHeaderValue`：职责与用法见下列公开成员。

#### `AuthenticationHeaderValue::AuthenticationHeaderValue`（方法）

```cpp
AuthenticationHeaderValue()
```

构造方案为空的默认项。

#### `AuthenticationHeaderValue::AuthenticationHeaderValue`（方法）

```cpp
explicit AuthenticationHeaderValue(const String& scheme) : schemeValue(scheme)
```

构造只有方案、没有参数的认证头。

- 参数 `scheme`：认证方案名 token。
#### `AuthenticationHeaderValue::AuthenticationHeaderValue`（方法）

```cpp
AuthenticationHeaderValue(const String& scheme, const String& parameter) : schemeValue(scheme), parameterValue(parameter)
```

构造带参数的认证头。

- 参数 `scheme`：认证方案名 token。
- 参数 `parameter`：参数负载，原样输出。
#### `AuthenticationHeaderValue::Scheme`（方法）

```cpp
const String& Scheme() const noexcept
```

获取认证方案名。

- 返回：方案名字符串。
#### `AuthenticationHeaderValue::SetScheme`（方法）

```cpp
void SetScheme(const String& value)
```

设置认证方案名。

- 参数 `value`：新的方案名。
#### `AuthenticationHeaderValue::Parameter`（方法）

```cpp
const String& Parameter() const noexcept
```

获取参数负载。

- 返回：参数文本；无参数时为空串。
#### `AuthenticationHeaderValue::SetParameter`（方法）

```cpp
void SetParameter(const String& value)
```

设置参数负载。

- 参数 `value`：新的参数文本。
#### `AuthenticationHeaderValue::TryParse`（方法）

```cpp
static bool TryParse(const String& text, AuthenticationHeaderValue& result)
```

解析 "scheme [parameter]" 认证头，只去掉参数首尾空白。

- 参数 `text`：待解析文本。
- 参数 `result`：成功时写入结果。
- 返回：读到合法方案 token 返回 true。
#### `AuthenticationHeaderValue::Parse`（方法）

```cpp
static AuthenticationHeaderValue Parse(const String& text)
```

解析认证头，失败抛 `FormatException`。

- 参数 `text`：待解析文本。
- 返回：解析出的值。
#### `AuthenticationHeaderValue::ToString`（方法）

```cpp
String ToString() const
```

输出 "scheme" 或 "scheme parameter"。

- 返回：序列化后的认证头。
#### `AuthenticationHeaderValue::Equals`（方法）

```cpp
bool Equals(const AuthenticationHeaderValue& other) const
```

按序列化文本比较两项。

- 参数 `other`：要比较的值。
- 返回：ToString 相同返回 true。
#### `AuthenticationHeaderValue::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const noexcept
```

基于序列化文本的哈希。

- 返回：与 Equals 一致的哈希值。
#### `EntityTagHeaderValue`（类型）

```cpp
class EntityTagHeaderValue {
```

类型 `EntityTagHeaderValue`：职责与用法见下列公开成员。

#### `EntityTagHeaderValue::EntityTagHeaderValue`（方法）

```cpp
EntityTagHeaderValue()
```

构造标签为空的默认项。

#### `EntityTagHeaderValue::EntityTagHeaderValue`（方法）

```cpp
explicit EntityTagHeaderValue(const String& tag, bool isWeak = false) : tagValue(NormalizeTag(tag)), weak(isWeak)
```

构造实体标签，自动为未加引号的 tag 补引号。

- 参数 `tag`：标签文本，可带或不带引号。
- 参数 `isWeak`：是否为弱标签；弱标签输出前缀 "W/"。
#### `EntityTagHeaderValue::NormalizeTag`（方法）

```cpp
static String NormalizeTag(const String& tag)
```

不带引号时自动补上（.NET 构造语义）

- 参数 `tag`：标签文本；已有首尾引号时原样返回。
- 返回：带首尾引号的规范标签。
#### `EntityTagHeaderValue::Tag`（方法）

```cpp
const String& Tag() const noexcept
```

获取带引号的标签文本。

- 返回：规范标签文本。
#### `EntityTagHeaderValue::SetTag`（方法）

```cpp
void SetTag(const String& value)
```

设置标签，自动补齐首尾引号。

- 参数 `value`：标签文本。
#### `EntityTagHeaderValue::IsWeak`（方法）

```cpp
bool IsWeak() const noexcept
```

判断是否为弱标签。

- 返回：弱标签返回 true。
#### `EntityTagHeaderValue::SetIsWeak`（方法）

```cpp
void SetIsWeak(bool value) noexcept
```

设置弱标签标志。

- 参数 `value`：true 输出 "W/" 前缀。
#### `EntityTagHeaderValue::TryParse`（方法）

```cpp
static bool TryParse(const String& text, EntityTagHeaderValue& result)
```

解析 "\"abc\"" 或 "W/\"abc\"" 形式的实体标签。

- 参数 `text`：待解析文本。
- 参数 `result`：成功时写入结果。
- 返回：读到合法 quoted-string 且无多余字符返回 true。
#### `EntityTagHeaderValue::Parse`（方法）

```cpp
static EntityTagHeaderValue Parse(const String& text)
```

解析实体标签，失败抛 `FormatException`。

- 参数 `text`：待解析文本。
- 返回：解析出的值。
#### `EntityTagHeaderValue::ToString`（方法）

```cpp
String ToString() const
```

弱标签输出 "W/" 加 quoted-string，强标签只输出 quoted-string。

- 返回：序列化后的实体标签。
#### `EntityTagHeaderValue::Equals`（方法）

```cpp
bool Equals(const EntityTagHeaderValue& other) const
```

按序列化文本比较两项（弱标签与强标签视为不同）。

- 参数 `other`：要比较的值。
- 返回：ToString 相同返回 true。
#### `EntityTagHeaderValue::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const noexcept
```

基于序列化文本的哈希。

- 返回：与 Equals 一致的哈希值。
#### `CacheControlHeaderValue`（类型）

```cpp
class CacheControlHeaderValue {
```

类型 `CacheControlHeaderValue`：职责与用法见下列公开成员。

#### `CacheControlHeaderValue::Unset`（字段）

```cpp
static constexpr Int64 Unset = -1
```

时间属性未设置的哨兵值，对应 .NET TimeSpan? 的 null。

#### `CacheControlHeaderValue::CacheControlHeaderValue`（方法）

```cpp
CacheControlHeaderValue()
```

构造所有指令均未设置的默认值。

#### `CacheControlHeaderValue::NoStore`（方法）

```cpp
bool NoStore() const noexcept
```

获取 no-store 指令是否启用。

- 返回：启用返回 true。
#### `CacheControlHeaderValue::SetNoStore`（方法）

```cpp
void SetNoStore(bool v) noexcept
```

设置 no-store 指令。

- 参数 `v`：true 启用。
#### `CacheControlHeaderValue::NoTransform`（方法）

```cpp
bool NoTransform() const noexcept
```

获取 no-transform 指令是否启用。

- 返回：启用返回 true。
#### `CacheControlHeaderValue::SetNoTransform`（方法）

```cpp
void SetNoTransform(bool v) noexcept
```

设置 no-transform 指令。

- 参数 `v`：true 启用。
#### `CacheControlHeaderValue::OnlyIfCached`（方法）

```cpp
bool OnlyIfCached() const noexcept
```

获取 only-if-cached 指令是否启用。

- 返回：启用返回 true。
#### `CacheControlHeaderValue::SetOnlyIfCached`（方法）

```cpp
void SetOnlyIfCached(bool v) noexcept
```

设置 only-if-cached 指令。

- 参数 `v`：true 启用。
#### `CacheControlHeaderValue::Public`（方法）

```cpp
bool Public() const noexcept
```

获取 public 指令是否启用。

- 返回：启用返回 true。
#### `CacheControlHeaderValue::SetPublic`（方法）

```cpp
void SetPublic(bool v) noexcept
```

设置 public 指令。

- 参数 `v`：true 启用。
#### `CacheControlHeaderValue::MustRevalidate`（方法）

```cpp
bool MustRevalidate() const noexcept
```

获取 must-revalidate 指令是否启用。

- 返回：启用返回 true。
#### `CacheControlHeaderValue::SetMustRevalidate`（方法）

```cpp
void SetMustRevalidate(bool v) noexcept
```

设置 must-revalidate 指令。

- 参数 `v`：true 启用。
#### `CacheControlHeaderValue::ProxyRevalidate`（方法）

```cpp
bool ProxyRevalidate() const noexcept
```

获取 proxy-revalidate 指令是否启用。

- 返回：启用返回 true。
#### `CacheControlHeaderValue::SetProxyRevalidate`（方法）

```cpp
void SetProxyRevalidate(bool v) noexcept
```

设置 proxy-revalidate 指令。

- 参数 `v`：true 启用。
#### `CacheControlHeaderValue::NoCache`（方法）

```cpp
bool NoCache() const noexcept
```

获取 no-cache 指令是否启用。

- 返回：启用返回 true。
#### `CacheControlHeaderValue::SetNoCache`（方法）

```cpp
void SetNoCache(bool v) noexcept
```

设置 no-cache 指令；具体头字段可用 `NoCacheHeaders` 指定。

- 参数 `v`：true 启用。
#### `CacheControlHeaderValue::MaxStale`（方法）

```cpp
bool MaxStale() const noexcept
```

获取 max-stale 指令是否启用。

- 返回：启用返回 true。
#### `CacheControlHeaderValue::SetMaxStale`（方法）

```cpp
void SetMaxStale(bool v) noexcept
```

设置 max-stale 指令；秒数上限可用 `SetMaxStaleLimitSeconds` 指定。

- 参数 `v`：true 启用。
#### `CacheControlHeaderValue::Private`（方法）

```cpp
bool Private() const noexcept
```

获取 private 指令是否启用。

- 返回：启用返回 true。
#### `CacheControlHeaderValue::SetPrivate`（方法）

```cpp
void SetPrivate(bool v) noexcept
```

设置 private 指令；具体头字段可用 `PrivateHeaders` 指定。

- 参数 `v`：true 启用。
#### `CacheControlHeaderValue::MaxAgeSeconds`（方法）

```cpp
Int64 MaxAgeSeconds() const noexcept
```

获取 max-age 秒数。

- 返回：秒数；未设置返回 `Unset`。
#### `CacheControlHeaderValue::SetMaxAgeSeconds`（方法）

```cpp
void SetMaxAgeSeconds(Int64 v)
```

设置 max-age 秒数。

- 参数 `v`：非负秒数；负值等价于 `Unset`（取消该指令）。
#### `CacheControlHeaderValue::SharedMaxAgeSeconds`（方法）

```cpp
Int64 SharedMaxAgeSeconds() const noexcept
```

获取 s-maxage 秒数。

- 返回：秒数；未设置返回 `Unset`。
#### `CacheControlHeaderValue::SetSharedMaxAgeSeconds`（方法）

```cpp
void SetSharedMaxAgeSeconds(Int64 v)
```

设置 s-maxage 秒数。

- 参数 `v`：非负秒数；负值取消该指令。
#### `CacheControlHeaderValue::MaxStaleLimitSeconds`（方法）

```cpp
Int64 MaxStaleLimitSeconds() const noexcept
```

获取 max-stale 的秒数上限。

- 返回：秒数；未设置返回 `Unset`。
#### `CacheControlHeaderValue::SetMaxStaleLimitSeconds`（方法）

```cpp
void SetMaxStaleLimitSeconds(Int64 v)
```

设置 max-stale 的秒数上限。

- 参数 `v`：非负秒数；负值取消秒数上限。
#### `CacheControlHeaderValue::MinFreshSeconds`（方法）

```cpp
Int64 MinFreshSeconds() const noexcept
```

获取 min-fresh 秒数。

- 返回：秒数；未设置返回 `Unset`。
#### `CacheControlHeaderValue::SetMinFreshSeconds`（方法）

```cpp
void SetMinFreshSeconds(Int64 v)
```

设置 min-fresh 秒数。

- 参数 `v`：非负秒数；负值取消该指令。
#### `CacheControlHeaderValue::NoCacheHeaders`（方法）

```cpp
const Collections::List<String>& NoCacheHeaders() const noexcept
```

获取 no-cache 指令指定的头字段列表（只读）。

- 返回：字段名列表的常量引用。
#### `CacheControlHeaderValue::PrivateHeaders`（方法）

```cpp
const Collections::List<String>& PrivateHeaders() const noexcept
```

获取 private 指令指定的头字段列表（只读）。

- 返回：字段名列表的常量引用。
#### `CacheControlHeaderValue::Extensions`（方法）

```cpp
const HeadersDetail::ParameterList& Extensions() const noexcept
```

获取未知扩展指令列表。

- 返回：扩展参数的常量引用。
#### `CacheControlHeaderValue::NoCacheHeaders`（方法）

```cpp
Collections::List<String>& NoCacheHeaders() noexcept
```

获取 no-cache 头字段列表（可修改）。

- 返回：字段名列表的可变引用。
#### `CacheControlHeaderValue::PrivateHeaders`（方法）

```cpp
Collections::List<String>& PrivateHeaders() noexcept
```

获取 private 头字段列表（可修改）。

- 返回：字段名列表的可变引用。
#### `CacheControlHeaderValue::TryParse`（方法）

```cpp
static bool TryParse(const String& text, CacheControlHeaderValue& result)
```

解析逗号分隔的 Cache-Control 指令列表，不抛异常。

- 参数 `text`：待解析文本。
- 参数 `result`：成功时写入结果。
- 返回：所有指令均合法返回 true；任一指令值非法返回 false。
#### `CacheControlHeaderValue::Parse`（方法）

```cpp
static CacheControlHeaderValue Parse(const String& text)
```

解析 Cache-Control 文本，失败抛 `FormatException`。

- 参数 `text`：待解析文本。
- 返回：解析出的值。
#### `CacheControlHeaderValue::ToString`（方法）

```cpp
String ToString() const
```

按 .NET 固定指令顺序序列化（与输入顺序无关）。

- 返回：逗号空格分隔的指令串。
#### `CacheControlHeaderValue::Equals`（方法）

```cpp
bool Equals(const CacheControlHeaderValue& other) const
```

按规范序列化文本比较两项。

- 参数 `other`：要比较的值。
- 返回：ToString 相同返回 true。
#### `CacheControlHeaderValue::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const noexcept
```

基于序列化文本的哈希。

- 返回：与 Equals 一致的哈希值。
## ASL/Net/Http/Hpack.h

#### `HuffmanCode`（类型）

```cpp
struct HuffmanCode {
```

一个 Huffman 码字：`Code` 是右对齐的码值，`BitLength` 是位长（RFC 7541 §5.2）。

#### `HuffmanCode::Code`（字段）

```cpp
UInt32 Code
```

码字，按最低位对齐（对应附录 B 的 "code as hex" 列）。

#### `HuffmanCode::BitLength`（字段）

```cpp
UInt8 BitLength
```

码字位长（对应附录 B 的 "len" 列），5..30。

#### `256`（方法）

```cpp
inline constexpr HuffmanCode HuffmanCodes[257] = { {0x00001ff8u, 13}, {0x007fffd8u, 23}, {0x0fffffe2u, 28}, {0x0fffffe3u, 28}, // 0..3 {0x0fffffe4u, 28}, {0x0fffffe5u, 28}, {0x0fffffe6u, 28}, {0x0fffffe7u, 28}, // 4..7 {0x0fffffe8u, 28}, {0x00ffffeau, 24}, {0x3ffffffcu, 30}, {0x0fffffe9u, 28}, //...
```

RFC 7541 附录 B 的完整 Huffman 码表，共 257 项（0..255 字节 + 256 = EOS）。

- 说明：来源：RFC 7541（HPACK, May 2015）附录 B "Huffman Code" 的 code as hex / len 两列，逐项录入，未做任何推导或改写。录入后做过两项机器校验： (1) 任意两项互不为前缀（前缀码合法性）； (2) Kraft 和 Σ2^-len 恰为 1.0（码树是满二叉树，因此解码时任意比特路径 都必然落到某个叶子上，不存在"死路"）。 为什么不用运行时构造的规范 Huffman 码：附录 B 的码表不是纯规范的 （RFC 明确说 "with some tweaking to ensure that no symbol has a unique code length"），必须原样使用，否则与对端不兼容。
#### `HuffmanNode`（类型）

```cpp
struct HuffmanNode {
```

Huffman 解码树的节点：两个孩子下标 + 叶子上的符号编号（-1 表示内部节点）。

#### `HuffmanNode::Child`（字段）

```cpp
Int32 Child[2]
```

按下一个比特（0 / 1）分支到的子节点下标，-1 表示不存在。

#### `HuffmanNode::Symbol`（字段）

```cpp
Int32 Symbol
```

叶子对应的符号（0..256），内部节点为 -1。

#### `GetHuffmanDecodeTree`（方法）

```cpp
inline const std::vector<HuffmanNode>& GetHuffmanDecodeTree()
```

取得（惰性构建一次的）Huffman 解码树。

- 返回：节点数组，下标 0 为根。
- 说明：为什么建树而不是逐比特比对 257 个码字：树查找是每比特一次数组索引， 与符号数无关；逐比特比对最坏 257 次/比特。树在首次调用时构建一次， C++11 起的函数内 static 初始化是线程安全的（魔法静态），因此本函数 可以安全地被多线程解码器并发调用。
#### `HuffmanEncodedLength`（方法）

```cpp
inline SizeType HuffmanEncodedLength(const String& text) noexcept
```

计算文本经 Huffman 编码后的字节数（不实际编码），用于判断是否值得压缩。

- 参数 `text`：待测量的文本。
- 返回：编码后的字节数（向上取整，含末尾填充）。
#### `HuffmanEncode`（方法）

```cpp
inline void HuffmanEncode(const String& text, TOutput& output)
```

把文本按 RFC 7541 附录 B 的码表编码为 Huffman 位流，末尾补 1（§5.2）。

- 参数 `text`：待编码文本，按无符号字节解释。
- 参数 `output`：追加写入的目标字节流。
- 说明：RFC 7541 §5.2 要求：字符串结尾若不足一个字节，用 EOS 码字（全 1）的 前缀 填充，最多 7 位。全 1 填充正好满足"填充是 EOS 的前缀且 不是 EOS 本身"，因此这里直接补 1 位即可。
#### `HuffmanDecode`（方法）

```cpp
inline bool HuffmanDecode(const Byte* data, SizeType length, String& text)
```

解码 Huffman 位流，并强制执行 RFC 7541 §5.2 的填充与 EOS 规则。

- 参数 `data`：Huffman 载荷起始位置（不含长度前缀）。
- 参数 `length`：载荷字节数。
- 参数 `text`：成功时写入解码结果。
- 返回：位流合法时为 true；出现 EOS 符号、非法码字或非法填充时返回 false。
#### `AppendInteger`（方法）

```cpp
inline void AppendInteger(TOutput& output, UInt64 value, Int32 prefixBits, Byte prefixFlags)
```

把整数按 RFC 7541 §5.1 的 N 位前缀表示追加到字节流。

- 参数 `output`：追加写入的目标字节流。
- 参数 `value`：要编码的非负整数。
- 参数 `prefixBits`：前缀位数 1..8。
- 参数 `prefixFlags`：首字节中前缀之外的高位（如 0x80 / 0x40 / 0x20）。
- 说明：§5.1 的算法：值小于 2^N-1 时直接放进前缀；否则前缀全填 1，剩余值按 7 位一组、低位在前的变长续码输出，最后一组的最高位为 0。
#### `AppendString`（方法）

```cpp
inline void AppendString(TOutput& output, const String& text, bool allowHuffman)
```

把字符串字面量按 RFC 7541 §5.2 追加到字节流（H 位 + 7 位长度 + 载荷）。

- 参数 `output`：追加写入的目标字节流。
- 参数 `text`：字符串内容。
- 参数 `allowHuffman`：允许时仅在 Huffman 更短的情况下才用 Huffman（§5.2 允许编码端自由选择）。
#### `EqualsText`（方法）

```cpp
inline bool EqualsText(const String& text, const char* literal) noexcept
```

比较 ASL 字符串与 C 字面量是否逐字节相等（不构造临时 String）。

- 参数 `text`：待比较的字符串。
- 参数 `literal`：以 '\0' 结尾的字面量。
- 返回：相等时为 true。
#### `StaticEntry`（类型）

```cpp
struct StaticEntry {
```

RFC 7541 附录 A 的静态表行：名字与值都是编译期字符串常量。

#### `StaticEntry::Name`（字段）

```cpp
const char* Name
```

头部名字（小写，HTTP/2 要求，RFC 9113 §8.2.1）。

#### `StaticEntry::Value`（字段）

```cpp
const char* Value
```

头部值，空串表示该条目只有名字。

#### `StaticTable`（字段）

```cpp
inline constexpr StaticEntry StaticTable[61] = { {":authority", ""}, {":method", "GET"}, {":method", "POST"}, {":path", "/"}, {":path", "/index.html"}, {":scheme", "http"}, {":scheme", "https"}, {":status", "200"}, {":status", "204"}, {":status", "206"}, {":status", "304"}, {":status", "400"}, {"...
```

静态表，61 项，索引 1..61 对应数组下标 0..60（RFC 7541 附录 A / §2.3.1）。

- 说明：顺序是协议的一部分，不能按字母序重排：对端用同一个索引号引用同一条目。 表内容与附录 A 的 Table 1 逐行一致，顺序即索引。
#### `Hpack`（类型）

```cpp
class Hpack {
```

HPACK（RFC 7541）编解码门面：静态原语 + 有状态的 `Decoder` / `Encoder`。

- 说明：为什么整数/字符串原语是静态的：§5.1 与 §5.2 的表示法不依赖任何表状态， 把它们做成静态函数后可以单独测试、单独复用（例如调试工具解析裸字段）， 也让解码器的状态只剩"动态表"一件事。
#### `Hpack::HeaderField`（别名）

```cpp
using HeaderField = std::pair<String, String>
```

一个头部字段（名字, 值）。用 pair 而不是自定义结构，便于与既有 HttpHeaders 互转。

#### `Hpack::HeaderList`（别名）

```cpp
using HeaderList = Collections::List<HeaderField>
```

头部字段列表类型；顺序即线上顺序，必须保持。

#### `Hpack::DefaultDynamicTableSize`（字段）

```cpp
static constexpr SizeType DefaultDynamicTableSize = 4096
```

动态表默认上限 4096 字节（RFC 7541 §4.2 的 SETTINGS_HEADER_TABLE_SIZE 默认值）。

#### `Hpack::EntryOverhead`（字段）

```cpp
static constexpr SizeType EntryOverhead = 32
```

每个动态表条目的固定开销 32 字节（RFC 7541 §4.1：name.size + value.size + 32）。

- 说明：这 32 字节不是实现开销，而是协议规定的记账开销，目的是让对端能预估 解析一条头部所需的缓冲区；算错会导致两侧表大小不一致、索引错位。
#### `Hpack::StaticTableSize`（字段）

```cpp
static constexpr SizeType StaticTableSize = 61
```

静态表条目数（RFC 7541 §2.3.1，固定 61）。

#### `Hpack::HuffmanSymbolCount`（字段）

```cpp
static constexpr SizeType HuffmanSymbolCount = 257
```

Huffman 码表符号数（256 个字节值 + EOS）。

#### `Hpack::EncodeInteger`（方法）

```cpp
static Collections::List<Byte> EncodeInteger(UInt64 value, Int32 prefixBits, Byte prefixFlags)
```

按 RFC 7541 §5.1 编码一个非负整数。

- 参数 `value`：要编码的整数。
- 参数 `prefixBits`：前缀位数 1..8。
- 参数 `prefixFlags`：首字节中前缀之外的高位（例如 0x80 表示索引表示法）。
- 返回：编码后的字节序列（至少 1 字节）。
- 说明：例：`EncodeInteger(1337, 5, 0)` 得到 `1f 9a 0a`（附录 C.1.2）。
#### `Hpack::DecodeInteger`（方法）

```cpp
static bool DecodeInteger(const Byte* data, SizeType length, Int32 prefixBits, UInt64& value, SizeType& consumed)
```

按 RFC 7541 §5.1 解码一个带 N 位前缀的整数。

- 参数 `data`：输入起始位置。
- 参数 `length`：可读字节数。
- 参数 `prefixBits`：前缀位数 1..8。
- 参数 `value`：输出：解码出的值。
- 参数 `consumed`：输出：实际消耗的字节数。
- 返回：输入完整且没有溢出时为 true。
- 说明：拒绝两类输入：续码在缓冲区结束前没有终止位；续码移位超过 64 位 （否则 `value << shift` 是未定义行为，且必然不是合法 HPACK 值）。
#### `Hpack::EncodeString`（方法）

```cpp
static Collections::List<Byte> EncodeString(const String& text, bool useHuffman = false)
```

按 RFC 7541 §5.2 编码字符串字面量（H 位 + 7 位长度 + 载荷）。

- 参数 `text`：字符串内容（按字节解释）。
- 参数 `useHuffman`：允许使用 Huffman；仅当编码后更短时才实际使用（省字节，且对端必然能解）。
- 返回：编码后的字节序列。
#### `Hpack::DecodeString`（方法）

```cpp
static bool DecodeString(const Byte* data, SizeType length, String& text, SizeType& consumed)
```

按 RFC 7541 §5.2 解码字符串字面量。

- 参数 `data`：输入起始位置（指向 H 位所在字节）。
- 参数 `length`：可读字节数。
- 参数 `text`：输出：解码出的字符串。
- 参数 `consumed`：输出：实际消耗的字节数（含长度前缀）。
- 返回：长度前缀合法、载荷完整、Huffman 位流合法时为 true。
- 说明：H 位为 1 时走附录 B 的 Huffman 解码，并强制 §5.2 的填充规则： 结尾填充必须少于 8 位、全为 1，且不得完整出现 EOS 符号。
#### `Hpack::Decoder`（类型）

```cpp
class Decoder {
```

HPACK 解码器：持有一个方向的动态表，把头部块还原成头部列表。

- 说明：为什么解码器必须持有状态：§2.3.2 的动态表是跨头部块累积的，索引 62 起指向"最近插入"的条目；一旦漏掉某次插入或逐出，后续所有块的索引都会错位。 线程模型：单个解码器实例不是线程安全的；一个 HTTP/2 连接的一个方向用 一个实例，天然串行。
#### `Hpack::Decoder::Decoder`（方法）

```cpp
explicit Decoder(SizeType maxDynamicTableSize = DefaultDynamicTableSize) : maxDynamicTableSizeValue(maxDynamicTableSize), dynamicTableSizeValue(0), tableSizeUpdatePending(false)
```

构造解码器。

- 参数 `maxDynamicTableSize`：动态表上限（默认 4096，§4.2 的默认值）。
#### `Hpack::Decoder::SetMaxDynamicTableSize`（方法）

```cpp
void SetMaxDynamicTableSize(SizeType maxDynamicTableSize)
```

调整本端允许的动态表上限，并立即按 §4.4 逐出超限条目。

- 参数 `maxDynamicTableSize`：新的上限（字节）。
- 说明：本端上限通常来自 SETTINGS_HEADER_TABLE_SIZE。调整后对端必须在下一个 头部块开头发送 §6.3 的动态表大小更新，否则它后续使用的索引会基于 一张比本端更大的表——因此这里置位 `TableSizeUpdatePending`， 供连接层判断是否需要提醒 / 校验对端。
#### `Hpack::Decoder::MaxDynamicTableSize`（方法）

```cpp
SizeType MaxDynamicTableSize() const noexcept
```

当前允许的动态表上限（字节）。

- 返回：上限值。
#### `Hpack::Decoder::DynamicTableSize`（方法）

```cpp
SizeType DynamicTableSize() const noexcept
```

当前动态表占用（按 §4.1 的记账口径，含每条 32 字节开销）。

- 返回：占用字节数。
#### `Hpack::Decoder::DynamicTableEntryCount`（方法）

```cpp
SizeType DynamicTableEntryCount() const noexcept
```

当前动态表条目数（不含静态表）。

- 返回：条目数。
#### `Hpack::Decoder::TableSizeUpdatePending`（方法）

```cpp
bool TableSizeUpdatePending() const noexcept
```

是否在上次调整上限后仍等待对端发来 §6.3 的动态表大小更新。

- 返回：等待中为 true。
#### `Hpack::Decoder::ClearTableSizeUpdatePending`（方法）

```cpp
void ClearTableSizeUpdatePending() noexcept
```

清除"等待大小更新"标志（连接层在校验对端更新后调用）。

#### `Hpack::Decoder::Decode`（方法）

```cpp
bool Decode(const Byte* block, SizeType length, HeaderList& headers)
```

解码一个完整的头部块（RFC 7541 §6）。

- 参数 `block`：头部块字节（HEADERS / CONTINUATION 拼装后的载荷）。
- 参数 `length`：字节数，可为 0（空块合法）。
- 参数 `headers`：输出：追加到该列表尾部（不清空），顺序与线上一致。
- 返回：头部块合法时为 true；任何表示法错误返回 false 且不追加任何条目。
- 说明：失败时不动 ：内部先解到临时列表，全部成功才提交。 这样调用方不会拿到"半个头部块"，也便于把它映射成 HTTP/2 的 COMPRESSION_ERROR（RFC 9113 §4.3）。 校验点：索引 0 与越界索引非法（§6.1 / §6.2.2）；§4.2 要求动态表大小 更新只能出现在块首、且在任一头部字段之前；更新值不得超过本端上限（§6.3）。
#### `Hpack::Encoder`（类型）

```cpp
class Encoder {
```

HPACK 编码器：把头部列表压成一个头部块。

- 说明：策略（有意简化，符合任务约定）：能在静态表找到"名字 + 值"全匹配就用 §6.1 索引表示法（1 字节）；否则用 §6.2.1 "字面量 + 增量索引"（0x40）， 名字能在静态表找到时复用其索引。不实现"动态表命中自动改索引"的优化， 但所有输出对任何合规解码器都可解。 编码器不维护动态表镜像：它从不引用 62 以上的索引，因此解码端如何增删 条目都不影响可解性。代价是压缩率略低，收益是两侧状态不必同步。
#### `Hpack::Encoder::Encoder`（方法）

```cpp
explicit Encoder(bool useHuffman = true) noexcept : useHuffmanValue(useHuffman), maxDynamicTableSizeValue(DefaultDynamicTableSize), tableSizeUpdatePending(false)
```

构造编码器。

- 参数 `useHuffman`：是否在更短时使用 Huffman（默认开启）。
#### `Hpack::Encoder::SetUseHuffman`（方法）

```cpp
void SetUseHuffman(bool useHuffman) noexcept
```

设置是否允许 Huffman（仅当更短时生效）。

- 参数 `useHuffman`：允许为 true。
#### `Hpack::Encoder::SetMaxDynamicTableSize`（方法）

```cpp
void SetMaxDynamicTableSize(SizeType maxDynamicTableSize) noexcept
```

设置动态表上限，并让下一个头部块以 §6.3 的动态表大小更新开头。

- 参数 `maxDynamicTableSize`：新上限（字节）。
- 说明：对端（解码器）收到更新后会立即逐出超限条目，并据此调整后续索引的 期望值。更新必须位于块首，因此这里只置标志，真正的字节在下次 `Encode` 时写出（§4.2）。
#### `Hpack::Encoder::MaxDynamicTableSize`（方法）

```cpp
SizeType MaxDynamicTableSize() const noexcept
```

当前编码器通告的动态表上限。

- 返回：上限值。
#### `Hpack::Encoder::Encode`（方法）

```cpp
void Encode(const HeaderList& headers, Collections::List<Byte>& block)
```

编码一组头部字段，把字节追加到 。

- 参数 `headers`：头部字段列表，顺序原样保留。
- 参数 `block`：输出字节流；追加写入，不清空。
## ASL/Net/Http/Http2Connection.h

#### `H2MinFrameSize`（字段）

```cpp
inline constexpr UInt32 H2MinFrameSize = 16384
```

SETTINGS_MAX_FRAME_SIZE 的下限 2^14（RFC 9113 §6.5.2）。

#### `H2MaxFrameSize`（字段）

```cpp
inline constexpr UInt32 H2MaxFrameSize = 16777215
```

SETTINGS_MAX_FRAME_SIZE 的上限 2^24-1（RFC 9113 §6.5.2）。

#### `H2MaxFlowControlWindow`（字段）

```cpp
inline constexpr UInt32 H2MaxFlowControlWindow = 0x7FFFFFFFu
```

流量控制窗口与单次增量的上限 2^31-1（RFC 9113 §6.9.2）。

#### `H2DefaultInitialWindow`（字段）

```cpp
inline constexpr UInt32 H2DefaultInitialWindow = 65535
```

SETTINGS_INITIAL_WINDOW_SIZE 的默认值 65535（RFC 9113 §6.5.2 / §6.9.2）。

#### `H2StreamRecord`（类型）

```cpp
struct H2StreamRecord final {
```

一条流的内部记录。State 存 StreamState 的原始字节值，以便本结构能在 Http2Connection 类定义之前完整定义（嵌套枚举在类外不可见）。

#### `H2StreamRecord::State`（字段）

```cpp
UInt8 State
```

流状态，按 Http2Connection::StreamState 枚举值存放。

#### `H2StreamRecord::LocalEndStream`（字段）

```cpp
bool LocalEndStream = false
```

本端是否已在某帧上设置了 END_STREAM（RFC 9113 §5.1）。

#### `H2StreamRecord::PeerEndStream`（字段）

```cpp
bool PeerEndStream = false
```

对端是否已在某帧上设置了 END_STREAM（RFC 9113 §5.1）。

#### `H2PayloadView`（类型）

```cpp
struct H2PayloadView final {
```

去掉可选填充后的载荷视图（RFC 9113 §6.1 / §6.2 的 Padded 标志）。

#### `H2PayloadView::Data`（字段）

```cpp
const Byte* Data = nullptr
```

载荷起点；Valid=false 时无意义。

#### `H2PayloadView::Length`（字段）

```cpp
SizeType Length
```

载荷有效字节数。

#### `H2PayloadView::Valid`（字段）

```cpp
bool Valid = true
```

填充字段是否合法。

#### `H2ReadUInt32BE`（方法）

```cpp
inline UInt32 H2ReadUInt32BE(const Byte* data) noexcept
```

从 4 字节大端缓冲读取 UInt32（RFC 9113 §4.1 网络字节序）。

#### `H2WriteUInt32BE`（方法）

```cpp
inline void H2WriteUInt32BE(Byte* data, UInt32 value) noexcept
```

向 4 字节缓冲写入大端 UInt32（RFC 9113 §4.1）。

#### `H2HasFlag`（方法）

```cpp
inline bool H2HasFlag(UInt8 flags, Flag flag) noexcept
```

测试原始标志字节是否含指定 Flag。

#### `H2Min`（方法）

```cpp
constexpr const T& H2Min(const T& left, const T& right) noexcept
```

两数取小；避免为了一个 std::min 引入 <algorithm>。

#### `H2StripPadding`（方法）

```cpp
inline H2PayloadView H2StripPadding(const Byte* payload, SizeType length, UInt8 flags) noexcept
```

按 Padded 标志剥掉载荷首字节表示的填充（RFC 9113 §6.1 DATA / §6.2 HEADERS）。

- 说明：填充长度若越界，返回的 Valid=false，调用方应报 PROTOCOL_ERROR。
#### `Http2Connection`（类型）

```cpp
class Http2Connection final {
```

HTTP/2 连接状态机：接收帧、维护流与窗口、产出应答帧，完全不碰网络 I/O。

- 说明：为什么用"一类一连接"：HPACK 的动态表是单向且跨头部块累积的（RFC 7541 §2.3.2）， 流表与窗口也是连接级状态，因此一条连接必须有一个独立实例；本类故意不可拷贝， 以免状态被意外复制成两份却只驱动其中一份。 输入约定：`Receive` 假定传入的缓冲包含一个或多个**完整**帧；字节流 成帧（半帧缓存）由调用方负责，这与"不做网络 I/O"的边界一致。遇到半帧时本类 停止解析且不报错，等待调用方下次把完整帧一起喂进来。
#### `Http2Connection::Role`（类型）

```cpp
enum class Role : UInt8 {
```

本端在连接中的角色，决定本地流 ID 的奇偶性（RFC 9113 §5.1.1）。

#### `Http2Connection::Client`（枚举值）

```cpp
Client
```

客户端：主动流使用奇数 ID 1,3,5…。

#### `Http2Connection::Server`（枚举值）

```cpp
Server
```

服务端：主动流（PUSH_PROMISE）使用偶数 ID 2,4,6…。

#### `Http2Connection::StreamState`（类型）

```cpp
enum class StreamState : UInt8 {
```

流状态机（RFC 9113 §5.1）。

#### `Http2Connection::Idle`（枚举值）

```cpp
Idle
```

空闲：尚未发送或接收 HEADERS；收到 PRIORITY 可停留在此态。

#### `Http2Connection::ReservedLocal`（枚举值）

```cpp
ReservedLocal
```

本地保留：已发 PUSH_PROMISE 承诺但该流尚未打开。

#### `Http2Connection::ReservedRemote`（枚举值）

```cpp
ReservedRemote
```

对端保留：收到 PUSH_PROMISE 承诺但该流尚未打开。

#### `Http2Connection::Open`（枚举值）

```cpp
Open
```

打开：两端都可发送任意帧。

#### `Http2Connection::HalfClosedLocal`（枚举值）

```cpp
HalfClosedLocal
```

本地半关闭：本端已发 END_STREAM，只能接收。

#### `Http2Connection::HalfClosedRemote`（枚举值）

```cpp
HalfClosedRemote
```

对端半关闭：对端已发 END_STREAM，只能发送。

#### `Http2Connection::Closed`（枚举值）

```cpp
Closed
```

关闭：终态，后续帧按 §5.1 忽略或报错。

#### `Http2Connection::Settings`（类型）

```cpp
struct Settings final {
```

本端首帧 SETTINGS 中要宣告的参数（RFC 9113 §6.5.2）。

- 说明：默认值即 RFC 规定的默认值；MaxHeaderListSize=0 表示不限制。
#### `Http2Connection::Settings::HeaderTableSize`（字段）

```cpp
UInt32 HeaderTableSize = 4096
```

SETTINGS_HEADER_TABLE_SIZE，默认 4096（RFC 9113 §6.5.2 / RFC 7541 §4.2）。

#### `Http2Connection::Settings::EnablePush`（字段）

```cpp
UInt32 EnablePush = 1
```

SETTINGS_ENABLE_PUSH，默认 1 表示允许服务端推送（RFC 9113 §6.5.2）。

#### `Http2Connection::Settings::MaxConcurrentStreams`（字段）

```cpp
UInt32 MaxConcurrentStreams = 100
```

SETTINGS_MAX_CONCURRENT_STREAMS，本实现默认 100（RFC 9113 §6.5.2）。

#### `Http2Connection::Settings::InitialWindowSize`（字段）

```cpp
UInt32 InitialWindowSize = 65535
```

SETTINGS_INITIAL_WINDOW_SIZE，默认 65535（RFC 9113 §6.5.2）。

#### `Http2Connection::Settings::MaxFrameSize`（字段）

```cpp
UInt32 MaxFrameSize = 16384
```

SETTINGS_MAX_FRAME_SIZE，必须在 16384..16777215（RFC 9113 §6.5.2）。

#### `Http2Connection::Settings::MaxHeaderListSize`（字段）

```cpp
UInt32 MaxHeaderListSize
```

SETTINGS_MAX_HEADER_LIST_SIZE，0 表示无限制（RFC 9113 §6.5.2）。

#### `Http2Connection::Events`（类型）

```cpp
struct Events final {
```

一次 `Receive` 的产出。

#### `Http2Connection::Events::OutputFrames`（字段）

```cpp
Collections::List<Byte> OutputFrames
```

本轮需要发出的帧字节，可串联多个完整帧（SETTINGS ACK / PING ACK 等）。

#### `Http2Connection::Events::ConnectionError`（字段）

```cpp
bool ConnectionError = false
```

是否发生连接级错误；一旦为真，后续 Receive / SendXxx 不再产出帧。

#### `Http2Connection::Events::ErrorMessage`（字段）

```cpp
String ErrorMessage
```

连接级错误的说明文本，含错误码与 RFC 9113 节号，便于定位。

#### `Http2Connection::Http2Connection`（方法）

```cpp
explicit Http2Connection(Role role) : Http2Connection(role, Settings{})
```

用默认 SETTINGS 构造一条连接（RFC 9113 §6.5）。

- 参数 `role`：本端角色，决定主动流 ID 的奇偶（RFC 9113 §5.1.1）。
- 说明：为什么拆成两个重载而不是写默认实参 `= {}`：Settings 带 NSDMI， Clang 在"类定义内、成员函数外的默认实参"这一位置求值会触发 "default member initializer needed ... outside of member functions"； 委派构造函数把 Settings{} 放到构造函数初始化列表（成员函数内）即可规避。
#### `Http2Connection::Http2Connection`（方法）

```cpp
explicit Http2Connection(Role role, const Settings& localSettings) : roleValue(role), localSettingsValue(localSettings), peerSettingsValue(), nextLocalStreamId(role == Role::Client ? 1u : 2u), lastPeerStreamIdValue(0), connectionSendWindow(static_cast<Int64>(localSettings.InitialWindowSize)), con...
```

构造一条连接，并显式指定本端 SETTINGS（RFC 9113 §6.5）。

- 参数 `role`：本端角色，决定主动流 ID 的奇偶（RFC 9113 §5.1.1）。
- 参数 `localSettings`：本端 SETTINGS；其 InitialWindowSize 用作接收窗口初值。
- 说明：为什么解码器用本端 HeaderTableSize 而编码器用对端 HeaderTableSize： 一端发布的 SETTINGS_HEADER_TABLE_SIZE 约束的是**对端编码器**的表中上限， 所以本端解码器按本端发布值建表、本端编码器按对端发布值建表（RFC 9113 §6.5.2）。
#### `Http2Connection::Http2Connection`（方法）

```cpp
Http2Connection(const Http2Connection&)
```

构造 `Http2Connection`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Http2Connection&`。
#### `Http2Connection::operator`（方法）

```cpp
Http2Connection& operator=(const Http2Connection&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const Http2Connection&`。
- 返回：操作结果。
#### `Http2Connection::Http2Connection`（方法）

```cpp
Http2Connection(Http2Connection&&)
```

构造 `Http2Connection`：按参数初始化实例。

- 参数 `arg1`：输入参数 `Http2Connection&&`。
#### `Http2Connection::operator`（方法）

```cpp
Http2Connection& operator=(Http2Connection&&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Http2Connection&&`。
- 返回：操作结果。
#### `Http2Connection::ClientConnectionPreface`（方法）

```cpp
static StringView ClientConnectionPreface() noexcept
```

转发 Http2::ClientConnectionPreface，方便调用方只 include 本头。

- 返回：24 字节客户端前言的文本视图（RFC 9113 §3.4）。
#### `Http2Connection::GetPreface`（方法）

```cpp
StringView GetPreface() const noexcept
```

按角色返回本端应在 TCP 连接上首先写出的前言。

- 返回：客户端返回 24 字节前言；服务端返回空视图（服务端不发言）。
#### `Http2Connection::Receive`（方法）

```cpp
Events Receive(const Byte* data, SizeType length)
```

喂入一段连接字节（可能含多个完整帧），返回本轮产出。

- 参数 `data`：缓冲起点；可为 nullptr（此时视为无输入）。
- 参数 `length`：可读字节数。
- 返回：需要发出的帧、以及是否发生连接级错误。
- 说明：为什么一次喂多帧也支持：TCP 是字节流，一次 read 常包含多个帧；循环解析能避免 调用方自己拆帧。半帧被留在缓冲里等下次（不缓存、不报错），见类级备注。
#### `Http2Connection::BeginStream`（方法）

```cpp
UInt32 BeginStream()
```

本地发起一条新流，返回分配到的 streamId；失败返回 0。

- 返回：客户端为 1,3,5…，服务端为 2,4,6…（RFC 9113 §5.1.1）。
- 说明：为什么在 GOAWAY 之后拒绝：收到或发出 GOAWAY 后不再建立新流（RFC 9113 §6.8）； 为什么检查对端 MAX_CONCURRENT_STREAMS：该值限制本端可同时发起的流数（§6.5.2）。 此时流仍为 Idle，要等 `SendHeaders` 才转成 Open（§5.1）。
#### `Http2Connection::SendHeaders`（方法）

```cpp
bool SendHeaders(UInt32 streamId, const Byte* block, SizeType blockLength, bool endStream, Collections::List<Byte>& output)
```

本地发送 HEADERS（调用方已用 Hpack::Encoder 编好 header block）。

- 参数 `streamId`：本端已发起的流 ID。
- 参数 `block`：HPACK 头部块字节。
- 参数 `blockLength`：头部块长度。
- 参数 `endStream`：是否同时设置 END_STREAM（RFC 9113 §4.1）。
- 参数 `output`：产出帧追加到此处（不清空原有内容）。
- 返回：流合法且已产出帧时为 true。
- 说明：为什么会自动分片：HEADERS 与 CONTINUATION 都受对端 SETTINGS_MAX_FRAME_SIZE 限制（RFC 9113 §4.2 / §6.5.2），END_HEADERS 只出现在最后一片（§6.10）。
#### `Http2Connection::SendHeaders`（方法）

```cpp
bool SendHeaders(UInt32 streamId, const Hpack::HeaderList& headers, bool endStream, Collections::List<Byte>& output)
```

用本类内部的 Hpack::Encoder 编码一组头部并发送（便捷重载）。

- 参数 `streamId`：本端已发起的流 ID。
- 参数 `headers`：头部列表，由内部编码器按当前对端表大小上限压缩。
- 参数 `endStream`：是否设置 END_STREAM。
- 参数 `output`：产出帧追加到此处。
- 返回：成功返回 true。
- 说明：为什么提供该重载：本类已经持有与对端 SETTINGS_HEADER_TABLE_SIZE 同步的编码器 （RFC 9113 §6.5.2），调用方直接用它可避免"自己建的编码器没跟随 SETTINGS"的坑。
#### `Http2Connection::SendData`（方法）

```cpp
SizeType SendData(UInt32 streamId, const Byte* data, SizeType length, bool endStream, Collections::List<Byte>& output)
```

本地发送 DATA，受连接级与流级窗口双重限制；返回实际可发送字节数。

- 参数 `streamId`：目标流 ID。
- 参数 `data`：应用数据。
- 参数 `length`：请求发送的字节数。
- 参数 `endStream`：是否在本批数据全部发出后置 END_STREAM。
- 参数 `output`：产出帧追加到此处。
- 返回：实际发出的字节数；0 表示被窗口阻塞或流非法（RFC 9113 §6.9）。
- 说明：为什么取两个窗口的较小值并同时扣减：RFC 9113 §6.9.3 规定 DATA 发送方必须同时 受连接窗口与流窗口约束，发送后两个窗口都要相应减少。为什么自动分片：每帧载荷 不得超过对端 SETTINGS_MAX_FRAME_SIZE（§4.2）。END_STREAM 只在请求的数据全部 发出时才置位，绝不因窗口截断而提前结束流。
#### `Http2Connection::SendWindowUpdate`（方法）

```cpp
bool SendWindowUpdate(UInt32 streamId, UInt32 increment, Collections::List<Byte>& output)
```

发送 WINDOW_UPDATE，告知对端扩大本端接收窗口。

- 参数 `streamId`：0 表示连接级，否则为流级（RFC 9113 §6.9）。
- 参数 `increment`：增量，合法范围 1..2^31-1。
- 参数 `output`：产出帧追加到此处。
- 返回：增量合法且帧已产出返回 true。
- 说明：为什么把 0 与 >2^31-1 都判非法：RFC 9113 §6.9 规定保留位（第 31 位）必须为 0， 且增量为 0 是错误；Http2::EncodeWindowUpdate 也会对越界值返回空载荷。
#### `Http2Connection::SendRstStream`（方法）

```cpp
bool SendRstStream(UInt32 streamId, UInt32 errorCode, Collections::List<Byte>& output)
```

发送 RST_STREAM 立即终止一条流（RFC 9113 §6.4）。

- 参数 `streamId`：目标流（不能为 0）。
- 参数 `errorCode`：错误码，按 RFC 9113 §7 的 Error Code registries。
- 参数 `output`：产出帧追加到此处。
- 返回：成功返回 true。
#### `Http2Connection::SendGoAway`（方法）

```cpp
bool SendGoAway(UInt32 lastStreamId, UInt32 errorCode, Collections::List<Byte>& output)
```

发送 GOAWAY，声明本端不再处理新流（RFC 9113 §6.8）。

- 参数 `lastStreamId`：本端成功处理的最后一个流 ID。
- 参数 `errorCode`：关闭原因的错误码。
- 参数 `output`：产出帧追加到此处。
- 返回：成功返回 true。
- 说明：之后 `BeginStream` 一律返回 0；这是 §6.8 的直接要求。
#### `Http2Connection::GetStreamState`（方法）

```cpp
StreamState GetStreamState(UInt32 streamId) const
```

查询流状态；不存在的流视为 Closed（RFC 9113 §5.1 的终态语义）。

#### `Http2Connection::LocalWindowSize`（方法）

```cpp
UInt32 LocalWindowSize(UInt32 streamId) const
```

查询当前可发送窗口；streamId=0 返回连接级窗口（RFC 9113 §6.9）。

- 说明：内部用 Int64 记账以容忍 SETTINGS 调整时的差值，对外永远钳到 0..2^31-1。
#### `Http2Connection::LocalSettings`（方法）

```cpp
const Settings& LocalSettings() const noexcept
```

返回构造时设定的本端 SETTINGS（不可变，RFC 9113 §6.5）。

#### `Http2Connection::PeerSettings`（方法）

```cpp
Settings PeerSettings() const noexcept
```

返回当前生效的对端 SETTINGS 快照（RFC 9113 §6.5）。

#### `Http2Connection::LastPeerStreamId`（方法）

```cpp
UInt32 LastPeerStreamId() const noexcept
```

返回迄今收到的最大流 ID，用于 GOAWAY 的 lastStreamId（RFC 9113 §6.8）。

#### `Http2Connection::LastDecodedHeaders`（方法）

```cpp
const Hpack::HeaderList& LastDecodedHeaders() const noexcept
```

返回本类解码器最近一次成功解出的头部列表（RFC 9113 §4.3 / RFC 7541）。

- 说明：供调用方取用收到的 HEADERS 内容；本类不解释任何具体头部字段。
## ASL/Net/Http/Http2Framing.h

#### `FrameType`（类型）

```cpp
enum class FrameType : UInt8 {
```

HTTP/2 帧类型（9 字节头中的第 4 字节，RFC 9113 §4.1）。

- 说明：Unknown=0xFF 不是 RFC 定义的值，是解码端的哨兵；RFC 9113 §4.1 要求忽略未知类型 的帧而非报错，提供该值便于上层据此分支处理。
#### `Data`（枚举值）

```cpp
Data = 0x0
```

DATA（0x0），承载应用数据。

#### `Headers`（枚举值）

```cpp
Headers = 0x1
```

HEADERS（0x1），承载 HPACK 压缩头部块（压缩/解压不在本模块）。

#### `Priority`（枚举值）

```cpp
Priority = 0x2
```

PRIORITY（0x2），表达流优先级。

#### `RstStream`（枚举值）

```cpp
RstStream = 0x3
```

RST_STREAM（0x3），立即终止一个流。

#### `Settings`（枚举值）

```cpp
Settings = 0x4
```

SETTINGS（0x4），连接级配置参数。

#### `PushPromise`（枚举值）

```cpp
PushPromise = 0x5
```

PUSH_PROMISE（0x5），服务端推送承诺。

#### `Ping`（枚举值）

```cpp
Ping = 0x6
```

PING（0x6），连接存活探测与 RTT 测量。

#### `GoAway`（枚举值）

```cpp
GoAway = 0x7
```

GOAWAY（0x7），通知对端本端不再处理新流。

#### `WindowUpdate`（枚举值）

```cpp
WindowUpdate = 0x8
```

WINDOW_UPDATE（0x8），基于窗口的流量控制。

#### `Continuation`（枚举值）

```cpp
Continuation = 0x9
```

CONTINUATION（0x9），延续一个未结束的头部块分片。

#### `Unknown`（枚举值）

```cpp
Unknown = 0xFF
```

未识别类型的哨兵值（0xFF，非 RFC 定义）。

#### `Flag`（类型）

```cpp
enum class Flag : UInt8 {
```

帧标志位（9 字节头中的第 5 字节）。

- 说明：EndStream 与 Ack 同为 0x1 是刻意的：RFC 9113 §4.1 规定 0x1 的语义随帧类型而变 （DATA/HEADERS 表示 END_STREAM；SETTINGS/PING/WINDOW_UPDATE 表示 ACK）。 因此保留两个同值别名，让调用方按场景选用语义更清晰的名字。
#### `EndStream`（枚举值）

```cpp
EndStream = 0x1
```

0x1：DATA/HEADERS 的 END_STREAM，表明这是流上的最后一帧。

#### `Ack`（枚举值）

```cpp
Ack = 0x1
```

0x1：SETTINGS/PING 的 ACK，表明确认对端配置/探测。

#### `EndHeaders`（枚举值）

```cpp
EndHeaders = 0x4
```

0x4：HEADERS/PUSH_PROMISE/CONTINUATION 的 END_HEADERS。

#### `Padded`（枚举值）

```cpp
Padded = 0x8
```

0x8：帧带填充，载荷第一个字节是填充长度（RFC 9113 §4.2）。

#### `Priority`（枚举值）

```cpp
Priority = 0x20
```

0x20：HEADERS 帧优先，载荷开头带 5 字节优先级字段。

#### `FrameHeader`（类型）

```cpp
struct FrameHeader final {
```

9 字节帧头的解码结果（RFC 9113 §4.1）。

- 说明：Length 是 24 位无符号值（0..0xFFFFFF），用 UInt32 承载，合法性由 EncodeFrame / TryDecodeHeader 保证；StreamId 的最高 1 位是保留位，RFC 9113 §4.1 要求写入为 0、 读取时忽略，故 TryDecodeHeader 掩码 & 0x7FFFFFFF 后再写入本字段。
#### `FrameHeader::StreamId`（字段）

```cpp
UInt32 StreamId
```

31 位流标识符（保留位已屏蔽）。

#### `FrameHeader::Type`（字段）

```cpp
FrameType Type = FrameType::Unknown
```

帧类型；无法识别时保留原始字节值。

#### `FrameHeader::Flags`（字段）

```cpp
UInt8 Flags
```

原始标志字节，按帧类型解释（见 Flag）。

#### `FrameHeader::Length`（字段）

```cpp
UInt32 Length
```

载荷长度，24 位（0..0xFFFFFF）。

#### `Http2`（类型）

```cpp
class Http2 final {
```

HTTP/2 帧层无状态静态门面：连接前言、通用成帧、SETTINGS / PING / WINDOW_UPDATE， 以及帧类型可读性输出。

- 说明：全部方法静态、无成员，可在任意连接 / 线程上安全复用。
#### `Http2::DefaultMaxFrameSize`（字段）

```cpp
static constexpr UInt32 DefaultMaxFrameSize = 16384
```

默认最大帧尺寸 16384 字节（2^14，RFC 9113 §4.2 / §6.5.2）。

#### `Http2::ClientConnectionPreface`（方法）

```cpp
static constexpr StringView ClientConnectionPreface() noexcept
```

RFC 9113 §3.4 规定的客户端连接前言文本（固定 24 字节）。

- 返回：指向静态字面量的只读视图，生命周期为 static，不会悬垂。
- 说明：字节序列 50 52 49 20 2a 20 48 54 54 50 2f 32 2e 30 0d 0a 0d 0a 53 4d 0d 0a 0d 0a， 即 "PRI * HTTP/2.0\r\n\r\nSM\r\n\r\n"。客户端必须先发完这 24 字节，再发任何帧。 这里用"指针 + 长度"重载而非 const char* 重载：后者要运行期计算长度，不是 constexpr； 显式传 24 才能在 constexpr 函数中构造视图并指向字面量本身。
#### `Http2::EncodeFrame`（方法）

```cpp
static Collections::List<Byte> EncodeFrame( FrameType type, UInt8 flags, UInt32 streamId, const Byte* payload, SizeType length)
```

按 RFC 9113 §4.1 组装一整帧：9 字节头 + 不透明载荷。

- 参数 `type`：帧类型。
- 参数 `flags`：原始标志字节，由调用方按帧类型组合 Flag。
- 参数 `streamId`：流 ID；最高保留位会被强制清零。
- 参数 `payload`：载荷指针；length 为 0 时允许为 nullptr。
- 参数 `length`：载荷字节数，必须不超过 0xFFFFFF（24 位上限）。
- 返回：完整帧字节；length 越界时返回**空** List，绝不静默截断。
#### `Http2::TryDecodeHeader`（方法）

```cpp
static bool TryDecodeHeader( const Byte* data, SizeType length, FrameHeader& header, SizeType& payloadOffset) noexcept
```

从缓冲起始处解析 9 字节帧头（不做载荷完整性检查）。

- 参数 `data`：缓冲起始指针，可为 nullptr（此时失败）。
- 参数 `length`：缓冲可读字节数；小于 9 即失败。
- 参数 `header`：成功时写入解析出的帧头。
- 参数 `payloadOffset`：成功时置为 9，指向载荷起点。
- 返回：是否有足够的 9 字节并成功解析。
- 说明：只检查"头是否存在"，不检查 length 与剩余字节是否匹配——流式解析中载荷可能 分批到达，是否等待更多数据应交给上层。StreamId 读时忽略保留位（& 0x7FFFFFFF）。
#### `Http2::EncodeSettings`（方法）

```cpp
static Collections::List<Byte> EncodeSettings( const std::vector<std::pair<UInt16, UInt32>>& params)
```

把 SETTINGS 参数表编码为帧载荷（每项 6 字节，RFC 9113 §6.5）。

- 参数 `params`：若干 (参数 ID, 值) 对。
- 返回：可直接交给 EncodeFrame(FrameType::Settings, ...) 的载荷字节。
- 说明：每项：2 字节 ID（大端）+ 4 字节值（大端）。常见 ID：ENABLE_PUSH=2、 MAX_CONCURRENT_STREAMS=3、INITIAL_WINDOW_SIZE=4、MAX_FRAME_SIZE=5。 本函数只管字节布局，不校验 ID 是否合法或值是否在其允许范围内（那是协商逻辑的事）。
#### `Http2::TryDecodeSettings`（方法）

```cpp
static bool TryDecodeSettings( const Byte* data, SizeType length, std::vector<std::pair<UInt16, UInt32>>& params)
```

全量解码 SETTINGS 帧载荷（RFC 9113 §6.5）。

- 参数 `data`：载荷起始指针。
- 参数 `length`：载荷字节数，必须是 6 的倍数。
- 参数 `params`：成功时清空并写入全部 (ID, 值) 对。
- 返回：长度合法且解析完成为 true；否则 false 且不修改 params。
#### `Http2::EncodePing`（方法）

```cpp
static Collections::List<Byte> EncodePing(UInt64 payload)
```

把 8 字节 PING 载荷编码为大端（RFC 9113 §6.7）。

- 参数 `payload`：opaque 的 64 位探测值。
- 返回：恰好 8 字节的载荷，供 EncodeFrame(FrameType::Ping, ...) 使用。
- 说明：ACK 帧由调用方对 EncodeFrame 传 flags=Flag::Ack 生成，本函数只编码载荷。
#### `Http2::TryDecodePing`（方法）

```cpp
static bool TryDecodePing( const Byte* data, SizeType length, UInt64& payload) noexcept
```

解码 8 字节 PING 载荷（大端，RFC 9113 §6.7）。

- 参数 `data`：载荷起始指针。
- 参数 `length`：必须恰好为 8；PING 载荷长度在 RFC 中是固定的。
- 参数 `payload`：成功时写入解码出的 64 位值。
- 返回：length 合法且解析完成为 true。
#### `Http2::EncodeWindowUpdate`（方法）

```cpp
static Collections::List<Byte> EncodeWindowUpdate( UInt32 streamId, UInt32 increment)
```

编码 WINDOW_UPDATE 载荷：4 字节大端增量（RFC 9113 §6.9）。

- 参数 `streamId`：目标流 ID；本函数只产载荷，流 ID 属于帧头，需由调用方传给 EncodeFrame。 保留此参数以贴合完整操作的调用语义，但 4 字节载荷本身不含它。
- 参数 `increment`：窗口增量，合法范围 1..2^31-1。
- 返回：4 字节大端载荷；increment 最高位为 1 时返回空（RFC 规定该位保留）。
#### `Http2::ToString`（方法）

```cpp
static String ToString(FrameType type)
```

返回帧类型的可读性名字（RFC 9113 §4.1 中的规范拼写）。

- 参数 `type`：帧类型。
- 返回：如 "DATA" / "HEADERS" / "WINDOW_UPDATE"；未知值为 "UNKNOWN"。
## ASL/Net/Http/Http2Priority.h

#### `H2PriorityMinWeight`（字段）

```cpp
inline constexpr UInt32 H2PriorityMinWeight = 1
```

PRIORITY 帧权重字段的合法下界（RFC 9113 §6.3：1..256）。

#### `H2PriorityMaxWeight`（字段）

```cpp
inline constexpr UInt32 H2PriorityMaxWeight = 256
```

PRIORITY 帧权重字段的合法上界（RFC 9113 §6.3：1..256）。

#### `PriorityTraversalFrame`（类型）

```cpp
struct PriorityTraversalFrame final {
```

Height() 迭代 DFS 使用的栈帧：显式保存深度，避免深树递归爆栈。

#### `PriorityTraversalFrame::StreamId`（字段）

```cpp
UInt32 StreamId
```

字段 `StreamId`：保存所属类型的状态。

#### `PriorityTraversalFrame::Depth`（字段）

```cpp
SizeType Depth
```

字段 `Depth`：保存所属类型的状态。

#### `Http2PriorityTree`（类型）

```cpp
class Http2PriorityTree final {
```

HTTP/2 流依赖树：维护 PRIORITY 帧表达的父子（依赖）关系与权重，并提供加权调度。

- 说明：为什么用 unordered_map 而不是连续数组：流 ID 是稀疏且无界的 31 位整数（RFC 9113 §4.1）， 按 ID 开数组会浪费巨大内存；哈希表让 Contains/TryGet/ParentOf 等查询保持平均 O(1)。 子节点列表另存一份升序 vector，既满足 ChildrenOf 的升序契约，也让 DRR 的遍历顺序固定。
#### `Http2PriorityTree::RootStreamId`（字段）

```cpp
static constexpr UInt32 RootStreamId
```

虚拟根节点 streamId；RFC 9113 §5.3.1 中连接本身用 0 表示。

#### `Http2PriorityTree::DefaultWeight`（字段）

```cpp
static constexpr UInt32 DefaultWeight = 16
```

未显式指定时的默认权重，与 RFC 9113 §5.3.2 的默认值 16 一致。

#### `Http2PriorityTree::Node`（类型）

```cpp
struct Node final {
```

一个依赖树节点的快照（对应 PRIORITY 帧的四个依赖字段，RFC 9113 §6.3）。

#### `Http2PriorityTree::Node::StreamId`（字段）

```cpp
UInt32 StreamId
```

本节点的 streamId（0 保留给虚拟根，不会出现在树存储中）。

#### `Http2PriorityTree::Node::ParentId`（字段）

```cpp
UInt32 ParentId = RootStreamId
```

父节点（依赖目标）的 streamId；0 表示直接依赖连接（RFC 9113 §5.3.1）。

#### `Http2PriorityTree::Node::Weight`（字段）

```cpp
UInt32 Weight = DefaultWeight
```

相对同父兄弟的权重，合法范围 1..256（RFC 9113 §5.3.2 / §6.3）。

#### `Http2PriorityTree::Node::Exclusive`（字段）

```cpp
bool Exclusive = false
```

是否以独占方式设置：见 SetNode 的 exclusive 语义（RFC 9113 §5.3.3 / §6.3）。

#### `Http2PriorityTree::SetNode`（方法）

```cpp
bool SetNode(UInt32 streamId, UInt32 parentId, UInt32 weight, bool exclusive)
```

插入或更新一个依赖节点；父节点不存在时按默认权重自动创建（root 除外）。

- 参数 `streamId`：目标流 ID，不能为 0（0 保留给虚拟根）。
- 参数 `parentId`：依赖目标；不存在时自动创建为 root 的直接子节点。
- 参数 `weight`：权重，必须在 1..256（RFC 9113 §6.3）。
- 参数 `exclusive`：为 true 时先执行独占重挂：parent 原先的子节点改挂到 streamId 下。
- 返回：参数合法且不形成环时返回 true；否则返回 false 且树保持原样。
- 说明：为什么先做环检测再做任何改动：RFC 9113 §5.3.1 禁止依赖成环；若"改一半才发现环"， 树会停在非法中间态且难以回滚。这里沿 parentId 的 Parent 链向上走， 遇到 streamId 即判定会成环并立即返回 false（self-parent 也在此被覆盖）。 为什么 exclusive 要"先搬孩子再挂自己"：RFC 9113 §5.3.3 / §6.3 规定 EXCLUSIVE 位表示 目标流原来的所有依赖都变成新流的依赖，新流成为目标流的唯一直接依赖； 因此在把 streamId 挂到 parentId 前，先把 parentId 的旧子节点整体迁到 streamId 下。 迁移时若某个旧子节点是 streamId 的祖先，则跳过它——RFC 要求任何情况下都不得制造环， 这种"兄弟同时是祖先"的病态输入必须被安全地降级为独占失败于该分支，而不是破坏树。
#### `Http2PriorityTree::Remove`（方法）

```cpp
bool Remove(UInt32 streamId)
```

删除一个节点；其子节点按 RFC 9113 §5.3.4 重挂到被删节点的父节点。

- 参数 `streamId`：要删除的流 ID（0 不可删）。
- 返回：节点存在并被删除时返回 true；虚拟根或未知 ID 返回 false。
- 说明：为什么子节点要重挂到父节点而不是一并删除：RFC 9113 §5.3.4 规定依赖被移除时， 其 dependents 继承被移除节点的依赖目标；否则删除一个中间节点会连带"消失"整棵子树。 按升序逐个插入新父节点，保持 ChildrenOf 的升序契约（也就是"保持顺序"）。
#### `Http2PriorityTree::Contains`（方法）

```cpp
bool Contains(UInt32 streamId) const
```

流是否已物化在树中（虚拟根恒为 true，见类注释）。

- 参数 `streamId`：流 ID。
- 返回：存在返回 true。
#### `Http2PriorityTree::TryGet`（方法）

```cpp
bool TryGet(UInt32 streamId, Node& result) const
```

取节点快照；虚拟根返回合成的 Node{0, 0, 16, false}。

- 参数 `streamId`：流 ID。
- 参数 `result`：成功时写入节点快照。
- 返回：节点存在返回 true，否则返回 false 且不改动 result。
#### `Http2PriorityTree::ParentOf`（方法）

```cpp
UInt32 ParentOf(UInt32 streamId) const
```

取父节点 ID；不存在的流按 RFC 9113 §5.3.1 视为依赖 root。

- 参数 `streamId`：流 ID。
- 返回：父节点 ID；不存在返回 RootStreamId。
#### `Http2PriorityTree::WeightOf`（方法）

```cpp
UInt32 WeightOf(UInt32 streamId) const
```

取权重；虚拟根返回 DefaultWeight(16)，未知流返回 0。

- 参数 `streamId`：流 ID。
- 返回：权重；不存在返回 0。
#### `Http2PriorityTree::ChildCount`（方法）

```cpp
SizeType ChildCount(UInt32 streamId) const
```

直接子节点个数（虚拟根返回其直接依赖的流数）。

- 参数 `streamId`：父节点 ID。
- 返回：子节点数量。
#### `Http2PriorityTree::ChildrenOf`（方法）

```cpp
Collections::List<UInt32> ChildrenOf(UInt32 streamId) const
```

按 streamId 升序列出直接子节点。

- 参数 `streamId`：父节点 ID。
- 返回：升序子节点列表；无子节点时为空。
- 说明：为什么升序：RFC 9113 §5.3.2 不规定兄弟间的先后顺序，但确定性的顺序让调度可复现， 也让测试可以直接用 [3,5] 这样的序列断言依赖结构。
#### `Http2PriorityTree::NextByWeight`（方法）

```cpp
UInt32 NextByWeight(UInt32 parentId)
```

从 parentId 的直接子节点中按权重挑出下一个应被调度的 streamId。

- 参数 `parentId`：调度组父节点；0 表示调度根的直接子节点。
- 返回：被选中的子节点 ID；无子节点返回 0。
- 说明：为什么用 credit（deficit round-robin 变体）：RFC 9113 §5.3.2 要求权重决定资源份额。 每轮对所有子节点执行 credit += weight，选 credit 最大者，再令其 credit -= 子节点总权重。 由不变量 credit_i = n*w_i - S*picked_i 可知，长期选中频率 picked_i/n → w_i/S； 因此权重 256 与 16 的两个节点被选中次数约为 16:1。 为什么结果可复现：没有随机数；子节点按 streamId 升序存储，且只有"严格大于"才更新最优， 所以相同树结构与相同调用序列必然得到相同结果。 为什么用浮点 credit：权重和为整数，但逐轮累加会产生分数级的中间优势， Float64 足以在 1e4 量级轮次内保持精度且无漂移；<cmath> 为其提供数值语义上的依据。
#### `Http2PriorityTree::Height`（方法）

```cpp
SizeType Height() const noexcept
```

返回树高：虚拟根为 0，其直接子节点为 1，依此类推；空树为 0。

- 返回：最大节点深度。
- 说明：为什么用迭代 DFS：RFC 9113 §5.3.1 允许任意深度的依赖链，递归实现在数千层深树上会爆栈； 这里显式维护 (StreamId, Depth) 栈帧。步数上限是一层防御性护栏——SetNode 已保证无环， 但若外部状态被破坏，它可避免死循环，使 Height 始终可用于"验证无环与收敛"。
#### `Http2PriorityTree::NodeCount`（方法）

```cpp
SizeType NodeCount() const noexcept
```

显式物化的节点数量（不含虚拟根，因此新树为 0）。

- 返回：节点数。
#### `Http2PriorityTree::Clear`（方法）

```cpp
void Clear() noexcept
```

清空整棵树（虚拟根仍在，等价于回到新树状态）。

## ASL/Net/Http/HttpClient.h

#### `HttpRequestException`（类型）

```cpp
class HttpRequestException : public Runtime::Exception {
```

类型 `HttpRequestException`：职责与用法见下列公开成员。

#### `HttpRequestException::HttpRequestException`（方法）

```cpp
HttpRequestException() : Runtime::Exception(String("An error occurred while sending the request"))
```

提供 `HttpRequestException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpRequestException::HttpRequestException`（方法）

```cpp
explicit HttpRequestException(String text) : Runtime::Exception(std::move(text))
```

提供 `HttpRequestException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpStatusCode`（类型）

```cpp
enum class HttpStatusCode : Int32 {
```

类型 `HttpStatusCode`：职责与用法见下列公开成员。

#### `Continue`（枚举值）

```cpp
Continue = 100
```

枚举值 `Continue`。

#### `SwitchingProtocols`（枚举值）

```cpp
SwitchingProtocols = 101
```

枚举值 `SwitchingProtocols`。

#### `Ok`（枚举值）

```cpp
Ok = 200
```

枚举值 `Ok`。

#### `Created`（枚举值）

```cpp
Created = 201
```

枚举值 `Created`。

#### `Accepted`（枚举值）

```cpp
Accepted = 202
```

枚举值 `Accepted`。

#### `NoContent`（枚举值）

```cpp
NoContent = 204
```

枚举值 `NoContent`。

#### `PartialContent`（枚举值）

```cpp
PartialContent = 206
```

枚举值 `PartialContent`。

#### `MultipleChoices`（枚举值）

```cpp
MultipleChoices = 300
```

枚举值 `MultipleChoices`。

#### `MovedPermanently`（枚举值）

```cpp
MovedPermanently = 301
```

枚举值 `MovedPermanently`。

#### `Found`（枚举值）

```cpp
Found = 302
```

枚举值 `Found`。

#### `SeeOther`（枚举值）

```cpp
SeeOther = 303
```

枚举值 `SeeOther`。

#### `NotModified`（枚举值）

```cpp
NotModified = 304
```

枚举值 `NotModified`。

#### `TemporaryRedirect`（枚举值）

```cpp
TemporaryRedirect = 307
```

枚举值 `TemporaryRedirect`。

#### `PermanentRedirect`（枚举值）

```cpp
PermanentRedirect = 308
```

枚举值 `PermanentRedirect`。

#### `BadRequest`（枚举值）

```cpp
BadRequest = 400
```

枚举值 `BadRequest`。

#### `Unauthorized`（枚举值）

```cpp
Unauthorized = 401
```

枚举值 `Unauthorized`。

#### `Forbidden`（枚举值）

```cpp
Forbidden = 403
```

枚举值 `Forbidden`。

#### `NotFound`（枚举值）

```cpp
NotFound = 404
```

枚举值 `NotFound`。

#### `MethodNotAllowed`（枚举值）

```cpp
MethodNotAllowed = 405
```

枚举值 `MethodNotAllowed`。

#### `RequestTimeout`（枚举值）

```cpp
RequestTimeout = 408
```

枚举值 `RequestTimeout`。

#### `Conflict`（枚举值）

```cpp
Conflict = 409
```

枚举值 `Conflict`。

#### `Gone`（枚举值）

```cpp
Gone = 410
```

枚举值 `Gone`。

#### `LengthRequired`（枚举值）

```cpp
LengthRequired = 411
```

枚举值 `LengthRequired`。

#### `PayloadTooLarge`（枚举值）

```cpp
PayloadTooLarge = 413
```

枚举值 `PayloadTooLarge`。

#### `UnsupportedMediaType`（枚举值）

```cpp
UnsupportedMediaType = 415
```

枚举值 `UnsupportedMediaType`。

#### `UnprocessableEntity`（枚举值）

```cpp
UnprocessableEntity = 422
```

枚举值 `UnprocessableEntity`。

#### `TooManyRequests`（枚举值）

```cpp
TooManyRequests = 429
```

枚举值 `TooManyRequests`。

#### `InternalServerError`（枚举值）

```cpp
InternalServerError = 500
```

枚举值 `InternalServerError`。

#### `NotImplemented`（枚举值）

```cpp
NotImplemented = 501
```

枚举值 `NotImplemented`。

#### `BadGateway`（枚举值）

```cpp
BadGateway = 502
```

枚举值 `BadGateway`。

#### `ServiceUnavailable`（枚举值）

```cpp
ServiceUnavailable = 503
```

枚举值 `ServiceUnavailable`。

#### `GatewayTimeout`（枚举值）

```cpp
GatewayTimeout = 504
```

枚举值 `GatewayTimeout`。

#### `HttpReasonPhrase`（类型）

```cpp
class HttpReasonPhrase {
```

HTTP 状态码 -> 原因短语（对应 HttpResponseMessage.ReasonPhrase）

#### `HttpReasonPhrase::Of`（方法）

```cpp
static const char* Of(Int32 statusCode) noexcept
```

提供 `Of` 相关的功能；具体语义见实现。

- 参数 `statusCode`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpMethod`（类型）

```cpp
struct HttpMethod {
```

类型 `HttpMethod`：职责与用法见下列公开成员。

#### `HttpMethod::Name`（字段）

```cpp
String Name
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `HttpMethod::HttpMethod`（方法）

```cpp
HttpMethod() : Name("GET")
```

提供 `HttpMethod` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpMethod::HttpMethod`（方法）

```cpp
explicit HttpMethod(String name) : Name(std::move(name))
```

提供 `HttpMethod` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpMethod::Get`（方法）

```cpp
static HttpMethod Get()
```

获取 `Get` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `HttpMethod::Post`（方法）

```cpp
static HttpMethod Post()
```

提供 `Post` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpMethod::Put`（方法）

```cpp
static HttpMethod Put()
```

提供 `Put` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpMethod::Delete`（方法）

```cpp
static HttpMethod Delete()
```

移除 `Delete` 对应的元素；元素不存在时的行为见实现说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpMethod::Head`（方法）

```cpp
static HttpMethod Head()
```

提供 `Head` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpMethod::Patch`（方法）

```cpp
static HttpMethod Patch()
```

提供 `Patch` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpMethod::operator`（方法）

```cpp
bool operator==(const HttpMethod& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `HttpHeaders`（类型）

```cpp
class HttpHeaders {
```

类型 `HttpHeaders`：职责与用法见下列公开成员。

#### `HttpHeaders::Add`（方法）

```cpp
void Add(const String& name, const String& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpHeaders::Set`（方法）

```cpp
void Set(const String& name, const String& value)
```

覆盖同名头部（保留第一个位置）

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpHeaders::TryGet`（方法）

```cpp
bool TryGet(const String& name, String& value) const
```

尝试完成 `TryGet` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `HttpHeaders::GetOrEmpty`（方法）

```cpp
String GetOrEmpty(const String& name) const
```

获取 `GetOrEmpty` 对应的值；只读，不改变对象状态。

- 参数 `name`：名称标识。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `HttpHeaders::Contains`（方法）

```cpp
bool Contains(const String& name) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `name`：名称标识。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `HttpHeaders::Remove`（方法）

```cpp
bool Remove(const String& name)
```

移除 `Remove` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpHeaders::Clear`（方法）

```cpp
void Clear() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpHeaders::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `HttpHeaders::Entries`（方法）

```cpp
const Collections::List<std::pair<String, String>>& Entries() const noexcept
```

提供 `Entries` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpHeaders::ToHeaderText`（方法）

```cpp
String ToHeaderText() const
```

序列化为头部行（每行以 CRLF 结尾）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpContent`（类型）

```cpp
class HttpContent {
```

类型 `HttpContent`：职责与用法见下列公开成员。

#### `HttpContent::~HttpContent`（方法）

```cpp
virtual ~HttpContent()
```

提供 `~HttpContent` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpContent::TryGetBytes`（方法）

```cpp
virtual bool TryGetBytes(Collections::List<Byte>& output) const
```

尝试完成 `TryGetBytes` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `output`：输出缓冲；成功时被写入结果。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `HttpContent::TryGetSpan`（方法）

```cpp
virtual bool TryGetSpan(Collections::Span<const Byte>& output) const noexcept
```

尝试取得正文的只读连续视图，不复制数据。

- 参数 `output`：正文视图；成功时仅在内容对象生命周期内有效。
- 返回：内容可直接暴露为连续内存时返回 true。
#### `HttpContent::Headers`（方法）

```cpp
HttpHeaders& Headers() noexcept
```

提供 `Headers` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpContent::Headers`（方法）

```cpp
const HttpHeaders& Headers() const noexcept
```

提供 `Headers` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpContent::ReadAsString`（方法）

```cpp
String ReadAsString() const
```

执行 `ReadAsString` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpContent::ContentLength`（方法）

```cpp
SizeType ContentLength() const
```

提供 `ContentLength` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StringContent`（类型）

```cpp
class StringContent final : public HttpContent {
```

类型 `StringContent`：职责与用法见下列公开成员。

#### `StringContent::StringContent`（方法）

```cpp
explicit StringContent(String value, const String& mediaType = String("text/plain")) : text(std::move(value))
```

提供 `StringContent` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `mediaType`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StringContent::TryGetBytes`（方法）

```cpp
bool TryGetBytes(Collections::List<Byte>& output) const override
```

尝试完成 `TryGetBytes` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `output`：输出缓冲；成功时被写入结果。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `StringContent::TryGetSpan`（方法）

```cpp
bool TryGetSpan(Collections::Span<const Byte>& output) const noexcept override
```

函数 `TryGetSpan`：按参数完成对应操作。

- 参数 `output`：输入参数 `output`。
- 返回：操作结果。
#### `ByteArrayContent`（类型）

```cpp
class ByteArrayContent final : public HttpContent {
```

类型 `ByteArrayContent`：职责与用法见下列公开成员。

#### `ByteArrayContent::ByteArrayContent`（方法）

```cpp
explicit ByteArrayContent(Collections::List<Byte> bytes) : buffer(std::move(bytes))
```

提供 `ByteArrayContent` 相关的功能；具体语义见实现。

- 参数 `bytes`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ByteArrayContent::ByteArrayContent`（方法）

```cpp
ByteArrayContent(const Byte* data, SizeType length)
```

提供 `ByteArrayContent` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ByteArrayContent::TryGetBytes`（方法）

```cpp
bool TryGetBytes(Collections::List<Byte>& output) const override
```

尝试完成 `TryGetBytes` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `output`：输出缓冲；成功时被写入结果。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ByteArrayContent::TryGetSpan`（方法）

```cpp
bool TryGetSpan(Collections::Span<const Byte>& output) const noexcept override
```

函数 `TryGetSpan`：按参数完成对应操作。

- 参数 `output`：输入参数 `output`。
- 返回：操作结果。
#### `FormUrlEncodedContent`（类型）

```cpp
class FormUrlEncodedContent final : public HttpContent {
```

类型 `FormUrlEncodedContent`：职责与用法见下列公开成员。

#### `FormUrlEncodedContent::FormUrlEncodedContent`（方法）

```cpp
explicit FormUrlEncodedContent(const Collections::List<std::pair<String, String>>& values)
```

提供 `FormUrlEncodedContent` 相关的功能；具体语义见实现。

- 参数 `values`：一组待处理的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FormUrlEncodedContent::TryGetBytes`（方法）

```cpp
bool TryGetBytes(Collections::List<Byte>& output) const override
```

尝试完成 `TryGetBytes` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `output`：输出缓冲；成功时被写入结果。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `FormUrlEncodedContent::TryGetSpan`（方法）

```cpp
bool TryGetSpan(Collections::Span<const Byte>& output) const noexcept override
```

函数 `TryGetSpan`：按参数完成对应操作。

- 参数 `output`：输入参数 `output`。
- 返回：操作结果。
#### `HttpRequestMessage`（类型）

```cpp
class HttpRequestMessage {
```

类型 `HttpRequestMessage`：职责与用法见下列公开成员。

#### `HttpRequestMessage::Method`（字段）

```cpp
HttpMethod Method
```

保存 `Method` 的状态；类型与取值范围见声明。

#### `HttpRequestMessage::RequestUri`（字段）

```cpp
Uri RequestUri
```

保存 `RequestUri` 的状态；类型与取值范围见声明。

#### `HttpRequestMessage::Headers`（字段）

```cpp
HttpHeaders Headers
```

保存 `Headers` 的状态；类型与取值范围见声明。

#### `HttpRequestMessage::Content`（字段）

```cpp
Memory::SharedPointer<HttpContent> Content
```

保存 `Content` 的状态；类型与取值范围见声明。

#### `HttpRequestMessage::HttpRequestMessage`（方法）

```cpp
HttpRequestMessage()
```

提供 `HttpRequestMessage` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpRequestMessage::HttpRequestMessage`（方法）

```cpp
HttpRequestMessage(HttpMethod method, const Uri& uri) : Method(std::move(method)) , RequestUri(uri)
```

提供 `HttpRequestMessage` 相关的功能；具体语义见实现。

- 参数 `method`：其类型与用途由方法签名决定。
- 参数 `uri`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpResponseMessage`（类型）

```cpp
class HttpResponseMessage {
```

类型 `HttpResponseMessage`：职责与用法见下列公开成员。

#### `HttpResponseMessage::StatusCode`（字段）

```cpp
Int32 StatusCode
```

保存 `StatusCode` 的状态；类型与取值范围见声明。

#### `HttpResponseMessage::ReasonPhrase`（字段）

```cpp
String ReasonPhrase
```

保存 `ReasonPhrase` 的状态；类型与取值范围见声明。

#### `HttpResponseMessage::Headers`（字段）

```cpp
HttpHeaders Headers
```

保存 `Headers` 的状态；类型与取值范围见声明。

#### `HttpResponseMessage::Content`（字段）

```cpp
Memory::SharedPointer<HttpContent> Content
```

保存 `Content` 的状态；类型与取值范围见声明。

#### `HttpResponseMessage::Version`（字段）

```cpp
String Version
```

保存 `Version` 的状态；类型与取值范围见声明。

#### `HttpResponseMessage::HttpResponseMessage`（方法）

```cpp
HttpResponseMessage() noexcept : StatusCode(0) , Version("1.1")
```

提供 `HttpResponseMessage` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpResponseMessage::IsSuccessStatusCode`（方法）

```cpp
bool IsSuccessStatusCode() const noexcept
```

判断 `IsSuccessStatusCode` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `HttpResponseMessage::EnsureSuccessStatusCode`（方法）

```cpp
void EnsureSuccessStatusCode() const
```

提供 `EnsureSuccessStatusCode` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpResponseMessage::ReadContentAsString`（方法）

```cpp
String ReadContentAsString() const
```

执行 `ReadContentAsString` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BodySink`（别名）

```cpp
using BodySink = std::function<bool(const Byte* data, SizeType length)>
```

别名 `BodySink`：等价于声明中的目标类型。

#### `HttpTransport`（类型）

```cpp
class HttpTransport {
```

类型 `HttpTransport`：职责与用法见下列公开成员。

#### `HttpTransport::HttpTransport`（方法）

```cpp
HttpTransport()
```

提供 `HttpTransport` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpTransport::pending`（字段）

```cpp
Collections::List<Byte> pending
```

keep-alive 复用时携带的预读残留（SocketReader 交接）。

#### `HttpTransport::pendingOffset`（字段）

```cpp
SizeType pendingOffset
```

pending 的读取偏移。

#### `HttpTransport::HttpTransport`（方法）

```cpp
HttpTransport(const HttpTransport&)
```

构造 `HttpTransport`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const HttpTransport&`。
#### `HttpTransport::operator`（方法）

```cpp
HttpTransport& operator=(const HttpTransport&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `HttpTransport::~HttpTransport`（方法）

```cpp
~HttpTransport()
```

提供 `~HttpTransport` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpTransport::Client`（方法）

```cpp
Network::TcpClient& Client() noexcept
```

提供 `Client` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpTransport::ConnectTcp`（方法）

```cpp
bool ConnectTcp(const Collections::List<Network::IPEndPoint>& endpoints, Int32 timeoutMilliseconds, const String& host, String& reason)
```

纯 TCP 连接（逐 endpoint 尝试）。

#### `HttpTransport::StartTls`（方法）

```cpp
bool StartTls(const String& host, String& reason)
```

在已建立的 TCP 连接上完成 TLS 握手。

#### `HttpTransport::Connect`（方法）

```cpp
bool Connect(const Collections::List<Network::IPEndPoint>& endpoints, Int32 timeoutMilliseconds, const String& host, bool secure, String& reason)
```

连接并在 secure 时完成 TLS 握手（无代理路径）。

#### `HttpTransport::SendConnectRequest`（方法）

```cpp
bool SendConnectRequest(const String& targetHost, UInt16 targetPort, String& reason)
```

通过代理建立 CONNECT 隧道（逐字节读取响应头， 避免 SocketReader 预读吞掉隧道数据）。

- 参数 `targetHost`：目标主机。
- 参数 `targetPort`：目标端口。
- 参数 `reason`：失败原因。
- 返回：隧道建立成功时 true。
#### `HttpTransport::Read`（方法）

```cpp
Int64 Read(void* buffer, SizeType capacity) noexcept
```

读；返回 0 表示对端关闭

- 参数 `buffer`：目标缓冲区。
- 参数 `capacity`：容量上限。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpTransport::Write`（方法）

```cpp
bool Write(const void* data, SizeType length) noexcept
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SocketReader`（类型）

```cpp
class SocketReader {
```

类型 `SocketReader`：职责与用法见下列公开成员。

#### `SocketReader::SocketReader`（方法）

```cpp
explicit SocketReader(HttpTransport& source) noexcept : transport(source) , offset(0)
```

提供 `SocketReader` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SocketReader::DetachLeftover`（方法）

```cpp
void DetachLeftover()
```

把未消费的预读残留交还 transport（keep-alive 复用前调用）。

#### `SocketReader::ReadLine`（方法）

```cpp
bool ReadLine(String& line)
```

读一行（去掉 CRLF）

- 参数 `line`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SocketReader::ReadExact`（方法）

```cpp
bool ReadExact(void* destination, SizeType count)
```

读满 count 字节（先取缓冲里剩余的）

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SocketReader::ReadToEnd`（方法）

```cpp
bool ReadToEnd(Collections::List<Byte>& output)
```

读到连接关闭

- 参数 `output`：输出缓冲；成功时被写入结果。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SocketReader::ReadInto`（方法）

```cpp
bool ReadInto(Collections::List<Byte>& output, SizeType count)
```

读 count 字节并追加到输出

- 参数 `output`：输出缓冲；成功时被写入结果。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
- 说明：读不满（服务器提前关闭）时**保留已读到的真实字节**、 只去掉未填满的尾巴——先 Resize(count) 再补零会留下零尾巴污染 响应体，回滚到调用前长度则会丢掉真实数据。两种历史缺陷都由 这份"边读边填、失败时收缩到实际长度"的实现消除。
#### `SocketReader::ReadSome`（方法）

```cpp
bool ReadSome(Collections::List<Byte>& output, SizeType maxBytes)
```

读至多 maxBytes 字节追加到输出（少读不算失败）。 用于连接关闭定界的流式正文：读到 EOF 返回 false。

- 参数 `output`：输出列表（追加）。
- 参数 `maxBytes`：本次最多读取的字节数（须大于 0）。
- 返回：是否读到了数据。
#### `IsRedirect`（方法）

```cpp
inline bool IsRedirect(Int32 statusCode) noexcept
```

判断 `IsRedirect` 描述的条件是否成立。

- 参数 `statusCode`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `TrimAscii`（方法）

```cpp
inline String TrimAscii(const String& text)
```

执行 `TrimAscii` 定义的操作；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ParseHexLength`（方法）

```cpp
inline bool ParseHexLength(const String& text, UInt64& value)
```

从输入构造或解析出 `ParseHexLength` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpClient`（类型）

```cpp
class HttpClient {
```

类型 `HttpClient`：职责与用法见下列公开成员。

#### `HttpClient::HttpClient`（方法）

```cpp
HttpClient() noexcept : timeout(Time::TimeSpan::FromMilliseconds(100000)) , maxAutomaticRedirections(50)
```

提供 `HttpClient` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpClient::HttpClient`（方法）

```cpp
explicit HttpClient(const Uri& address) : HttpClient()
```

提供 `HttpClient` 相关的功能；具体语义见实现。

- 参数 `address`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpClient::BaseAddress`（方法）

```cpp
Uri& BaseAddress() noexcept
```

提供 `BaseAddress` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpClient::BaseAddress`（方法）

```cpp
const Uri& BaseAddress() const noexcept
```

提供 `BaseAddress` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpClient::DefaultRequestHeaders`（方法）

```cpp
HttpHeaders& DefaultRequestHeaders() noexcept
```

提供 `DefaultRequestHeaders` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpClient::DefaultRequestHeaders`（方法）

```cpp
const HttpHeaders& DefaultRequestHeaders() const noexcept
```

提供 `DefaultRequestHeaders` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpClient::Timeout`（方法）

```cpp
Time::TimeSpan Timeout() const noexcept
```

提供 `Timeout` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpClient::SetTimeout`（方法）

```cpp
void SetTimeout(Time::TimeSpan value) noexcept
```

设置 `SetTimeout` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpClient::MaxAutomaticRedirections`（方法）

```cpp
Int32 MaxAutomaticRedirections() const noexcept
```

提供 `MaxAutomaticRedirections` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpClient::SetMaxAutomaticRedirections`（方法）

```cpp
void SetMaxAutomaticRedirections(Int32 value) noexcept
```

设置 `SetMaxAutomaticRedirections` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpClient::SetProxy`（方法）

```cpp
void SetProxy(const StringView& host, UInt16 port)
```

提供 `Send` 相关的功能；具体语义见实现。

- 参数 `request`：其类型与用途由方法签名决定。
- 参数 `host`：代理主机。
- 参数 `port`：代理端口。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpClient::ClearProxy`（方法）

```cpp
void ClearProxy() noexcept
```

清除代理设置。

#### `HttpClient::HasProxy`（方法）

```cpp
bool HasProxy() const noexcept
```

是否配置了代理。

- 返回：已配置时 true。
#### `HttpClient::SetKeepAlive`（方法）

```cpp
void SetKeepAlive(bool value) noexcept
```

启用 / 禁用 keep-alive 连接复用（默认关闭，保持旧行为）。

- 参数 `value`：true = 复用连接。
#### `HttpClient::IsKeepAlive`（方法）

```cpp
bool IsKeepAlive() const noexcept
```

是否启用 keep-alive 连接复用。

- 返回：启用时 true。
#### `HttpClient::Close`（方法）

```cpp
void Close() noexcept
```

关闭并释放 keep-alive 缓存的连接。

- 说明：keep-alive 的连接由客户端持有，直到客户端析构才真正关闭。需要立刻让 对端看到 FIN 时必须显式调用：典型场景是测试里服务端要读到 EOF，或者 想强制下一次请求重新建连。不调用也不会泄漏，只是连接会多留一会儿。
#### `HttpClient::Send`（方法）

```cpp
HttpResponseMessage Send(const HttpRequestMessage& request)
```

函数 `Send`：按参数完成对应操作。

- 参数 `request`：输入参数 `request`。
- 返回：操作结果。
#### `HttpClient::SendStreaming`（方法）

```cpp
HttpResponseMessage SendStreaming(const HttpRequestMessage& request, Implementation::BodySink onChunk)
```

流式发送：正文不经缓冲整存，逐段交给接收器。

- 参数 `request`：请求。
- 参数 `onChunk`：逐段接收器（chunked 按块、Content-Length 按 ≤16 KiB 分段、 连接关闭定界按读到的数据段）。返回 false 中止读取并关闭连接。
- 返回：最终响应（状态码与头部可用；Content 恒为空——正文已交给接收器）。
- 说明：适用于 SSE / 长下载 / 大文件：不在客户端累积整块正文。 流式路径不缓存 keep-alive 连接（响应读毕即关闭）。 重定向自动跟随；极少见的"带正文的重定向"其正文也会进接收器， 接收器实现应只在状态码为 2xx 时才消费内容（见 AiClients 的用法）。
#### `HttpClient::SendAsync`（方法）

```cpp
Threading::Task<HttpResponseMessage> SendAsync( const HttpRequestMessage& request)
```

异步发送：工作线程里执行同步发送，返回 Task 句柄

#### `HttpClient::GetAsync`（方法）

```cpp
Threading::Task<HttpResponseMessage> GetAsync(const String& requestUri)
```

获取 `GetAsync` 对应的值；只读，不改变对象状态。

- 参数 `requestUri`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `HttpClient::GetAsync`（方法）

```cpp
Threading::Task<HttpResponseMessage> GetAsync(const Uri& requestUri)
```

获取 `GetAsync` 对应的值；只读，不改变对象状态。

- 参数 `requestUri`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `HttpClient::PostAsync`（方法）

```cpp
Threading::Task<HttpResponseMessage> PostAsync( const String& requestUri, Memory::SharedPointer<HttpContent> content)
```

函数 `PostAsync`：按参数完成对应操作。

- 参数 `requestUri`：输入参数 `requestUri`。
- 参数 `content`：输入参数 `content`。
- 返回：操作结果。
#### `HttpClient::PutAsync`（方法）

```cpp
Threading::Task<HttpResponseMessage> PutAsync( const String& requestUri, Memory::SharedPointer<HttpContent> content)
```

函数 `PutAsync`：按参数完成对应操作。

- 参数 `requestUri`：输入参数 `requestUri`。
- 参数 `content`：输入参数 `content`。
- 返回：操作结果。
#### `HttpClient::DeleteAsync`（方法）

```cpp
Threading::Task<HttpResponseMessage> DeleteAsync(const String& requestUri)
```

移除 `DeleteAsync` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `requestUri`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HttpClient::GetString`（方法）

```cpp
String GetString(const String& requestUri)
```

取字符串（失败或非 2xx 时抛异常）

- 参数 `requestUri`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Net/Http/HttpDate.h

#### `HttpDate`（类型）

```cpp
class HttpDate final {
```

HTTP-date 解析与格式化。

#### `HttpDate::TryParseUnixSeconds`（方法）

```cpp
static bool TryParseUnixSeconds(StringView text, Int64& seconds)
```

解析 HTTP-date 为 Unix 秒（UTC）。

- 参数 `text`：日期文本。
- 参数 `seconds`：输出 Unix 秒。
- 返回：解析成功时 true。
#### `HttpDate::TryParseUnixSeconds`（方法）

```cpp
static bool TryParseUnixSeconds(const String& text, Int64& seconds)
```

解析 HTTP-date 为 Unix 秒（UTC）。

- 参数 `text`：日期文本。
- 参数 `seconds`：输出 Unix 秒。
- 返回：解析成功时 true。
#### `HttpDate::TryParse`（方法）

```cpp
static bool TryParse(StringView text, Time::DateTime& value)
```

解析 HTTP-date 为 DateTime。

- 参数 `text`：日期文本。
- 参数 `value`：输出 UTC 时刻。
- 返回：解析成功时 true。
#### `HttpDate::TryParse`（方法）

```cpp
static bool TryParse(const String& text, Time::DateTime& value)
```

解析 HTTP-date 为 DateTime。

- 参数 `text`：日期文本。
- 参数 `value`：输出 UTC 时刻。
- 返回：解析成功时 true。
#### `HttpDate::Parse`（方法）

```cpp
static Time::DateTime Parse(StringView text)
```

解析 HTTP-date，失败抛 ArgumentException。

- 参数 `text`：日期文本。
- 返回：UTC 时刻。
#### `HttpDate::Format`（方法）

```cpp
static String Format(const Time::DateTime& utc)
```

按 IMF-fixdate 格式化 UTC 时刻。

- 参数 `utc`：UTC 时刻。
- 返回：形如 Sun, 06 Nov 1994 08:49:37 GMT 的字符串。
#### `HttpDate::FormatUnixSeconds`（方法）

```cpp
static String FormatUnixSeconds(Int64 unixSeconds)
```

按 IMF-fixdate 格式化 Unix 秒。

- 参数 `unixSeconds`：Unix 秒。
- 返回：日期字符串。
## ASL/Net/Http/HttpServerCodec.h

#### `HttpParseError`（类型）

```cpp
enum class HttpParseError : UInt8 {
```

类型 `HttpParseError`：职责与用法见下列公开成员。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `NeedMoreData`（枚举值）

```cpp
NeedMoreData
```

枚举值 `NeedMoreData`。

#### `InvalidRequestLine`（枚举值）

```cpp
InvalidRequestLine
```

枚举值 `InvalidRequestLine`。

#### `InvalidHeader`（枚举值）

```cpp
InvalidHeader
```

枚举值 `InvalidHeader`。

#### `ConflictingContentLength`（枚举值）

```cpp
ConflictingContentLength
```

枚举值 `ConflictingContentLength`。

#### `InvalidContentLength`（枚举值）

```cpp
InvalidContentLength
```

枚举值 `InvalidContentLength`。

#### `BodyTooLarge`（枚举值）

```cpp
BodyTooLarge
```

枚举值 `BodyTooLarge`。

#### `HeaderTooLarge`（枚举值）

```cpp
HeaderTooLarge
```

枚举值 `HeaderTooLarge`。

#### `HttpParseResult`（类型）

```cpp
struct HttpParseResult final {
```

类型 `HttpParseResult`：职责与用法见下列公开成员。

#### `HttpParseResult::Error`（字段）

```cpp
HttpParseError Error = HttpParseError::None
```

字段 `Error`：保存所属类型的状态。

#### `HttpParseResult::Consumed`（字段）

```cpp
SizeType Consumed
```

字段 `Consumed`：保存所属类型的状态。

#### `HttpParseResult::Complete`（字段）

```cpp
bool Complete = false
```

字段 `Complete`：保存所属类型的状态。

#### `HttpParseResult::Succeeded`（方法）

```cpp
bool Succeeded() const noexcept
```

函数 `Succeeded`：按参数完成对应操作。

- 返回：操作结果。
#### `HttpParseResult::NeedMore`（方法）

```cpp
bool NeedMore() const noexcept
```

函数 `NeedMore`：按参数完成对应操作。

- 返回：操作结果。
#### `HttpServerRequest`（类型）

```cpp
struct HttpServerRequest final {
```

类型 `HttpServerRequest`：职责与用法见下列公开成员。

#### `HttpServerRequest::Method`（字段）

```cpp
HttpMethod Method
```

字段 `Method`：保存所属类型的状态。

#### `HttpServerRequest::Target`（字段）

```cpp
String Target
```

字段 `Target`：保存所属类型的状态。

#### `HttpServerRequest::Version`（字段）

```cpp
String Version
```

字段 `Version`：保存所属类型的状态。

#### `HttpServerRequest::Headers`（字段）

```cpp
HttpHeaders Headers
```

字段 `Headers`：保存所属类型的状态。

#### `HttpServerRequest::Body`（字段）

```cpp
Collections::List<Byte> Body
```

字段 `Body`：保存所属类型的状态。

#### `HttpServerRequest::Path`（方法）

```cpp
String Path() const
```

函数 `Path`：按参数完成对应操作。

- 返回：操作结果。
#### `HttpServerRequest::Query`（方法）

```cpp
String Query() const
```

函数 `Query`：按参数完成对应操作。

- 返回：操作结果。
#### `HttpServerRequest::HasBody`（方法）

```cpp
bool HasBody() const noexcept
```

函数 `HasBody`：按参数完成对应操作。

- 返回：操作结果。
#### `HttpServerRequest::BodyAsString`（方法）

```cpp
String BodyAsString() const
```

函数 `BodyAsString`：按参数完成对应操作。

- 返回：操作结果。
#### `HttpRequestParser`（类型）

```cpp
class HttpRequestParser final {
```

类型 `HttpRequestParser`：职责与用法见下列公开成员。

#### `HttpRequestParser::HttpRequestParser`（方法）

```cpp
explicit HttpRequestParser(SizeType headerLimit = 32 * 1024, SizeType bodyLimit = 8 * 1024 * 1024) noexcept : maxHeaderBytes(headerLimit), maxBodyBytes(bodyLimit)
```

构造 `HttpRequestParser`：按参数初始化实例。

- 参数 `headerLimit`：输入参数 `headerLimit`。
- 参数 `bodyLimit`：输入参数 `bodyLimit`。
#### `HttpRequestParser::MaxHeaderBytes`（方法）

```cpp
SizeType MaxHeaderBytes() const noexcept
```

函数 `MaxHeaderBytes`：按参数完成对应操作。

- 返回：操作结果。
#### `HttpRequestParser::MaxBodyBytes`（方法）

```cpp
SizeType MaxBodyBytes() const noexcept
```

函数 `MaxBodyBytes`：按参数完成对应操作。

- 返回：操作结果。
#### `HttpRequestParser::TryParse`（方法）

```cpp
HttpParseResult TryParse(Collections::Span<const Byte> input, HttpServerRequest& request) const
```

函数 `TryParse`：按参数完成对应操作。

- 参数 `input`：输入参数 `input`。
- 参数 `request`：输入参数 `request`。
- 返回：操作结果。
#### `HttpResponseWriter`（类型）

```cpp
class HttpResponseWriter final {
```

类型 `HttpResponseWriter`：职责与用法见下列公开成员。

#### `HttpResponseWriter::HttpResponseWriter`（方法）

```cpp
HttpResponseWriter()
```

构造 `HttpResponseWriter`：按参数初始化实例。

#### `HttpResponseWriter::TryWrite`（方法）

```cpp
static bool TryWrite(const HttpResponseMessage& response, Collections::List<Byte>& output)
```

函数 `TryWrite`：按参数完成对应操作。

- 参数 `response`：输入参数 `response`。
- 参数 `output`：输入参数 `output`。
- 返回：操作结果。
## ASL/Net/Http/Multipart.h

#### `MultipartHeader`（类型）

```cpp
struct MultipartHeader final {
```

part 的一个原始头部。

#### `MultipartHeader::Name`（字段）

```cpp
String Name
```

头名（保持原始大小写）。

#### `MultipartHeader::Value`（字段）

```cpp
String Value
```

头值（已去除首尾空白）。

#### `MultipartPart`（类型）

```cpp
struct MultipartPart final {
```

multipart 的一个部分。

#### `MultipartPart::Name`（字段）

```cpp
String Name
```

Content-Disposition 的 name 参数（表单字段名）。

#### `MultipartPart::FileName`（字段）

```cpp
String FileName
```

Content-Disposition 的 filename 参数（有值表示文件上传）。

#### `MultipartPart::ContentType`（字段）

```cpp
String ContentType
```

Content-Type 头的值（未声明时为空）。

#### `MultipartPart::Headers`（字段）

```cpp
Collections::List<MultipartHeader> Headers
```

全部原始头部，按出现顺序。

#### `MultipartPart::Body`（字段）

```cpp
Collections::List<Byte> Body
```

原始 body 字节（不含前后的 CRLF）。

#### `MultipartPart::IsFile`（方法）

```cpp
bool IsFile() const noexcept
```

是否是文件上传（有 filename）。

- 返回：有 filename 时 true。
#### `MultipartPart::BodyAsText`（方法）

```cpp
String BodyAsText() const
```

把 body 当作 UTF-8 文本返回（不做校验）。

- 返回：文本；空 body 返回空串。
#### `MultipartPart::FindHeader`（方法）

```cpp
String FindHeader(const String& name) const
```

按名字查一个原始头部（大小写不敏感）。

- 参数 `name`：头名。
- 返回：头值；不存在时返回空串。
#### `MultipartParser`（类型）

```cpp
class MultipartParser final {
```

multipart/form-data 解析器。

#### `MultipartParser::TryGetBoundary`（方法）

```cpp
static bool TryGetBoundary(const String& contentType, String& boundary)
```

从 Content-Type 头里取出 boundary。

- 参数 `contentType`：完整的 Content-Type 值。
- 参数 `boundary`：输出 boundary（不含前导 "--"）。
- 返回：找到时 true。
#### `MultipartParser::Parse`（方法）

```cpp
static bool Parse(const void* data, SizeType length, const String& boundary, Collections::List<MultipartPart>& parts)
```

解析 multipart 数据。

- 参数 `data`：数据起点。
- 参数 `length`：数据长度。
- 参数 `boundary`：boundary（不含前导 "--"）。
- 参数 `parts`：输出部分列表；失败时不修改。
- 返回：结构完整时 true。
#### `MultipartParser::ParseWithContentType`（方法）

```cpp
static bool ParseWithContentType(const void* data, SizeType length, const String& contentType, Collections::List<MultipartPart>& parts)
```

直接按 Content-Type 解析。

- 参数 `data`：数据起点。
- 参数 `length`：数据长度。
- 参数 `contentType`：Content-Type 头。
- 参数 `parts`：输出部分列表。
- 返回：boundary 缺失或结构错误时 false。
## ASL/Net/Http/PercentEncoding.h

#### `PercentEncodingMode`（类型）

```cpp
enum class PercentEncodingMode : UInt8 {
```

百分号编码的字符保留级别。

#### `Component`（枚举值）

```cpp
Component
```

最严格：除 unreserved（A-Z a-z 0-9 - _ . ~）外全部编码。

#### `PathSegment`（枚举值）

```cpp
PathSegment
```

路径片段：额外保留 pchar 中的 ':' '@' 与子分隔符 ! $ & ' ( ) * + , ; =。

#### `QueryValue`（枚举值）

```cpp
QueryValue
```

查询值：在 PathSegment 基础上再保留 '/' 与 '?'。

#### `PercentEncoding`（类型）

```cpp
class PercentEncoding final {
```

RFC 3986 百分号编码与解码工具。

- 说明：编码只依赖「保留集」，解码只依赖十六进制判定，二者都不需要缓冲区以外的状态， 因此全部为静态函数，便于在编解码器、重定向、签名拼接等路径上直接调用。
#### `PercentEncoding::Encode`（方法）

```cpp
static String Encode(StringView value, PercentEncodingMode mode = PercentEncodingMode::Component)
```

按指定模式对字节串做百分号编码。

- 参数 `value`：待编码的字节串（UTF-8 或任意二进制）。
- 参数 `mode`：保留级别，默认按组件（最严格）处理。
- 返回：编码结果，十六进制为大写。
- 说明：空输入返回空串。非 ASCII 字节不按码点处理，逐字节编码； 例如 "中" 的 UTF-8 三字节会变成 "%E4%B8%AD"。
#### `PercentEncoding::TryDecode`（方法）

```cpp
static bool TryDecode(StringView value, String& out)
```

严格解码：遇到非法 %XX 序列即失败。

- 参数 `value`：待解码的字节串。
- 参数 `out`：成功时写入解码结果。
- 返回：全部 %XX 合法时 true；否则 false。
- 说明：失败时 保持调用前的值不变（不会被清空或部分写入）， 因为结果先累积在临时缓冲里，只有整串校验通过才一次性赋值。 '%' 后不足两位十六进制（含串尾孤立的 '%'）同样视为非法。 允许 与 指向同一对象。
#### `PercentEncoding::DecodeLenient`（方法）

```cpp
static String DecodeLenient(StringView value)
```

宽松解码：非法 % 序列原样保留，其余正常解码。

- 参数 `value`：待解码的字节串。
- 返回：解码结果；无法识别的 '%' 按字面字符保留。
- 说明：适用于修复被重复编码或手工拼接过的输入，例如日志、重定向 Location。 与 `TryDecode` 一样，不把 '+' 解释为空格。
## ASL/Net/Http/ProblemDetails.h

#### `ProblemDetails`（类型）

```cpp
class ProblemDetails final {
```

RFC 7807 问题详情。

#### `ProblemDetails::ProblemDetails`（方法）

```cpp
ProblemDetails()
```

构造空问题详情。

#### `ProblemDetails::ProblemDetails`（方法）

```cpp
ProblemDetails(Int32 status, const String& title) : title_(title), status_(status)
```

以状态码与标题构造。

- 参数 `status`：HTTP 状态码。
- 参数 `title`：简短标题。
#### `ProblemDetails::MediaType`（方法）

```cpp
static String MediaType()
```

媒体类型。

- 返回：application/problem+json。
#### `ProblemDetails::ContentType`（方法）

```cpp
String ContentType() const
```

Content-Type 头值（含 UTF-8 字符集）。

- 返回：头值。
#### `ProblemDetails::SetType`（方法）

```cpp
void SetType(const String& value)
```

设置 type。

- 参数 `value`：URI 文本。
#### `ProblemDetails::Type`（方法）

```cpp
const String& Type() const noexcept
```

读取 type。

- 返回：URI 文本。
#### `ProblemDetails::SetTitle`（方法）

```cpp
void SetTitle(const String& value)
```

设置 title。

- 参数 `value`：标题。
#### `ProblemDetails::Title`（方法）

```cpp
const String& Title() const noexcept
```

读取 title。

- 返回：标题。
#### `ProblemDetails::SetDetail`（方法）

```cpp
void SetDetail(const String& value)
```

设置 detail。

- 参数 `value`：详情。
#### `ProblemDetails::Detail`（方法）

```cpp
const String& Detail() const noexcept
```

读取 detail。

- 返回：详情。
#### `ProblemDetails::SetInstance`（方法）

```cpp
void SetInstance(const String& value)
```

设置 instance。

- 参数 `value`：实例 URI。
#### `ProblemDetails::Instance`（方法）

```cpp
const String& Instance() const noexcept
```

读取 instance。

- 返回：实例 URI。
#### `ProblemDetails::SetStatus`（方法）

```cpp
bool SetStatus(Int32 value)
```

设置状态码。

- 参数 `value`：HTTP 状态码；0 表示不设置。
- 返回：在 0 或 100 到 599 之间时 true。
#### `ProblemDetails::Status`（方法）

```cpp
Int32 Status() const noexcept
```

读取状态码。

- 返回：状态码；0 表示未设置。
#### `ProblemDetails::AddExtension`（方法）

```cpp
bool AddExtension(const String& name, const String& value)
```

追加字符串扩展（自动 JSON 转义）。

- 参数 `name`：成员名，不能与标准成员重名。
- 参数 `value`：字符串值。
- 返回：名称合法时 true；同名会被覆盖。
#### `ProblemDetails::AddRawExtension`（方法）

```cpp
bool AddRawExtension(const String& name, const String& rawJson)
```

追加原始 JSON 值扩展（用于数字 / 布尔 / null）。

- 参数 `name`：成员名，不能与标准成员重名。
- 参数 `rawJson`：合法 JSON 值原文，如 42 / true / null。
- 返回：名称与值都合法时 true；同名会被覆盖。
#### `ProblemDetails::RemoveExtension`（方法）

```cpp
bool RemoveExtension(const String& name)
```

删除扩展成员。

- 参数 `name`：成员名。
- 返回：原本存在时 true。
#### `ProblemDetails::ClearExtensions`（方法）

```cpp
void ClearExtensions() noexcept
```

清空扩展成员。

#### `ProblemDetails::ExtensionCount`（方法）

```cpp
SizeType ExtensionCount() const noexcept
```

扩展成员数量。

- 返回：数量。
#### `ProblemDetails::TryGetExtension`（方法）

```cpp
bool TryGetExtension(const String& name, String& rawJson) const
```

读取扩展成员的 JSON 值原文。

- 参数 `name`：成员名。
- 参数 `rawJson`：找到时写入原文。
- 返回：存在时 true。
#### `ProblemDetails::TryGetStringExtension`（方法）

```cpp
bool TryGetStringExtension(const String& name, String& value) const
```

读取字符串扩展（去引号并反转义）。

- 参数 `name`：成员名。
- 参数 `value`：找到且为字符串时写入原文。
- 返回：存在且是 JSON 字符串时 true。
#### `ProblemDetails::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否结构有效（状态码为 0 或 100 到 599）。

- 返回：有效时 true。
#### `ProblemDetails::ToJson`（方法）

```cpp
String ToJson() const
```

序列化为 JSON（标准成员固定顺序，扩展按名称排序）。

- 返回：JSON 文本。
#### `ProblemDetails::TryParse`（方法）

```cpp
static bool TryParse(const String& json, ProblemDetails& result)
```

从 JSON 解析。

- 参数 `json`：JSON 文本。
- 参数 `result`：成功时写入结果。
- 返回：根为对象且解析成功时 true。
## ASL/Net/Http/RangeRequests.h

#### `RangeRequestDecision`（类型）

```cpp
enum class RangeRequestDecision : UInt8 {
```

Range 请求的处理结论。

#### `FullContent`（枚举值）

```cpp
FullContent
```

返回 200 与完整资源。

#### `PartialContent`（枚举值）

```cpp
PartialContent
```

返回 206 与单个区间。

#### `MultipartRanges`（枚举值）

```cpp
MultipartRanges
```

返回 206 与 multipart/byteranges。

#### `NotSatisfiable`（枚举值）

```cpp
NotSatisfiable
```

返回 416 与 Content-Range: bytes * / length。

#### `ByteRange`（类型）

```cpp
struct ByteRange {
```

规范化后的半闭区间（两端都含）。

#### `ByteRange::First`（字段）

```cpp
UInt64 First
```

起始字节下标。

#### `ByteRange::Last`（字段）

```cpp
UInt64 Last
```

结束字节下标（含）。

#### `RangeRequestResult`（类型）

```cpp
struct RangeRequestResult {
```

Range 请求的完整处理结果。

#### `RangeRequestResult::Decision`（字段）

```cpp
RangeRequestDecision Decision = RangeRequestDecision::FullContent
```

处理结论。

#### `RangeRequestResult::Ranges`（字段）

```cpp
Collections::List<ByteRange> Ranges
```

合并后要发送的区间（按起始字节升序）。

#### `RangeRequestResult::TotalLength`（字段）

```cpp
UInt64 TotalLength
```

资源总长度。

#### `RangeRequestResult::ContentRange`（字段）

```cpp
String ContentRange
```

单区间或 416 时的 Content-Range 头值；多区间时为空。

#### `RangeRequestResult::ContentLength`（字段）

```cpp
UInt64 ContentLength
```

实际发送的字节总数（不含 multipart 边界开销）。

#### `RangeRequests`（类型）

```cpp
class RangeRequests final {
```

Range 请求决策。

#### `RangeRequests::TryNormalizeItem`（方法）

```cpp
static bool TryNormalizeItem( const Headers::RangeItemHeaderValue& item, UInt64 totalLength, ByteRange& range)
```

把一条 Range 项规范化为对当前资源长度有效的区间。

- 参数 `item`：Range 项。
- 参数 `totalLength`：资源总长度。
- 参数 `range`：输出区间。
- 返回：可满足时 true。
#### `RangeRequests::FormatContentRange`（方法）

```cpp
static String FormatContentRange(const ByteRange& range, UInt64 totalLength)
```

生成单区间的 Content-Range 头值。

- 参数 `range`：区间。
- 参数 `totalLength`：资源总长度。
- 返回：形如 bytes 0-499/1234。
#### `RangeRequests::FormatUnsatisfiedRange`（方法）

```cpp
static String FormatUnsatisfiedRange(UInt64 totalLength)
```

生成 416 的 Content-Range 头值。

- 参数 `totalLength`：资源总长度。
- 返回：形如 bytes * /1234。
#### `RangeRequests::IfRangeMatches`（方法）

```cpp
static bool IfRangeMatches(const String& ifRange, const String& etag, const Time::DateTime& lastModified, bool hasLastModified)
```

判断 If-Range 是否允许使用 Range。

- 参数 `ifRange`：If-Range 头值；为空表示未带（视为允许）。
- 参数 `etag`：当前强 ETag（可带引号）。
- 参数 `lastModified`：当前 Last-Modified。
- 参数 `hasLastModified`：是否设置了 Last-Modified。
- 返回：允许使用 Range 时 true。
#### `RangeRequests::Evaluate`（方法）

```cpp
static RangeRequestResult Evaluate( const String& rangeHeader, UInt64 totalLength, const String& ifRange = String(), const String& etag = String(), const Time::DateTime& lastModified = Time::DateTime(), bool hasLastModified = false)
```

综合判定一次 Range 请求该如何响应。

- 参数 `rangeHeader`：Range 头值；为空表示未带。
- 参数 `totalLength`：资源总长度。
- 参数 `ifRange`：If-Range 头值，可为空。
- 参数 `etag`：当前强 ETag，可为空。
- 参数 `lastModified`：当前 Last-Modified。
- 参数 `hasLastModified`：是否设置了 Last-Modified。
- 返回：决策结果（含规范化区间与响应头值）。
## ASL/Net/Http/RetryAfter.h

#### `HttpRetryAfter`（类型）

```cpp
struct HttpRetryAfter {
```

解析后的 Retry-After 值。

#### `HttpRetryAfter::IsDeltaSeconds`（字段）

```cpp
bool IsDeltaSeconds = false
```

true 表示 delta-seconds，false 表示 HTTP-date。

#### `HttpRetryAfter::DeltaSeconds`（字段）

```cpp
UInt64 DeltaSeconds
```

delta-seconds 模式下的秒数。

#### `HttpRetryAfter::AtUnixSeconds`（字段）

```cpp
Int64 AtUnixSeconds
```

HTTP-date 模式下的绝对时刻（Unix 秒，UTC）。

#### `HttpRetryAfter::DelayMs`（方法）

```cpp
UInt64 DelayMs(const Time::DateTime& nowUtc) const noexcept
```

相对给定时刻还需要等待的毫秒数。

- 参数 `nowUtc`：当前 UTC 时刻（delta-seconds 模式下被忽略）。
- 返回：非负毫秒数；溢出时钳到 Int64 上限。
#### `HttpRetryAfter::Delay`（方法）

```cpp
Time::TimeSpan Delay(const Time::DateTime& nowUtc) const noexcept
```

相对给定时刻还需要等待的时间跨度。

- 参数 `nowUtc`：当前 UTC 时刻。
- 返回：非负 TimeSpan。
#### `HttpRetryAfterParser`（类型）

```cpp
class HttpRetryAfterParser final {
```

Retry-After 头部解析器。

#### `HttpRetryAfterParser::TryParse`（方法）

```cpp
static bool TryParse(StringView text, HttpRetryAfter& result)
```

解析字符串视图。

- 参数 `text`：头部值。
- 参数 `result`：输出结果（失败时不修改语义，重置为空值）。
- 返回：解析成功时 true。
#### `HttpRetryAfterParser::TryParse`（方法）

```cpp
static bool TryParse(const String& text, HttpRetryAfter& result)
```

解析 String。

- 参数 `text`：头部值。
- 参数 `result`：输出结果。
- 返回：解析成功时 true。
#### `HttpRetryAfterParser::Parse`（方法）

```cpp
static HttpRetryAfter Parse(StringView text)
```

解析字符串视图，失败抛 ArgumentException。

- 参数 `text`：头部值。
- 返回：解析结果。
## ASL/Net/Http/SecurityHeaders.h

#### `ReferrerPolicyValue`（类型）

```cpp
enum class ReferrerPolicyValue : UInt8 {
```

Referrer-Policy 取值。

#### `None`（枚举值）

```cpp
None
```

不下发该头。

#### `NoReferrer`（枚举值）

```cpp
NoReferrer
```

no-referrer。

#### `NoReferrerWhenDowngrade`（枚举值）

```cpp
NoReferrerWhenDowngrade
```

no-referrer-when-downgrade。

#### `Origin`（枚举值）

```cpp
Origin
```

origin。

#### `OriginWhenCrossOrigin`（枚举值）

```cpp
OriginWhenCrossOrigin
```

origin-when-cross-origin。

#### `SameOrigin`（枚举值）

```cpp
SameOrigin
```

same-origin。

#### `StrictOrigin`（枚举值）

```cpp
StrictOrigin
```

strict-origin。

#### `StrictOriginWhenCrossOrigin`（枚举值）

```cpp
StrictOriginWhenCrossOrigin
```

strict-origin-when-cross-origin。

#### `UnsafeUrl`（枚举值）

```cpp
UnsafeUrl
```

unsafe-url（不推荐，仅用于兼容）。

#### `FrameOptionValue`（类型）

```cpp
enum class FrameOptionValue : UInt8 {
```

X-Frame-Options 取值。

#### `None`（枚举值）

```cpp
None
```

不下发该头。

#### `Deny`（枚举值）

```cpp
Deny
```

DENY。

#### `SameOrigin`（枚举值）

```cpp
SameOrigin
```

SAMEORIGIN。

#### `CoopValue`（类型）

```cpp
enum class CoopValue : UInt8 {
```

Cross-Origin-Opener-Policy 取值。

#### `None`（枚举值）

```cpp
None
```

不下发该头。

#### `UnsafeNone`（枚举值）

```cpp
UnsafeNone
```

unsafe-none。

#### `RequireCorp`（枚举值）

```cpp
RequireCorp
```

require-corp。

#### `SameOrigin`（枚举值）

```cpp
SameOrigin
```

same-origin。

#### `CoepValue`（类型）

```cpp
enum class CoepValue : UInt8 {
```

Cross-Origin-Embedder-Policy 取值。

#### `None`（枚举值）

```cpp
None
```

不下发该头。

#### `UnsafeNone`（枚举值）

```cpp
UnsafeNone
```

unsafe-none。

#### `RequireCorp`（枚举值）

```cpp
RequireCorp
```

require-corp。

#### `CorpValue`（类型）

```cpp
enum class CorpValue : UInt8 {
```

Cross-Origin-Resource-Policy 取值。

#### `None`（枚举值）

```cpp
None
```

不下发该头。

#### `SameOrigin`（枚举值）

```cpp
SameOrigin
```

same-origin。

#### `SameSite`（枚举值）

```cpp
SameSite
```

same-site。

#### `CrossOrigin`（枚举值）

```cpp
CrossOrigin
```

cross-origin。

#### `SecurityHeader`（类型）

```cpp
struct SecurityHeader {
```

一条待下发的响应头。

#### `SecurityHeader::Name`（字段）

```cpp
String Name
```

头名。

#### `SecurityHeader::Value`（字段）

```cpp
String Value
```

头值。

#### `SecurityHeaderResult`（类型）

```cpp
struct SecurityHeaderResult {
```

安全头决策结果。

#### `SecurityHeaderResult::Headers`（字段）

```cpp
Collections::List<SecurityHeader> Headers
```

按固定顺序排列的头列表。

#### `SecurityHeaderResult::Warnings`（字段）

```cpp
Collections::List<String> Warnings
```

配置告警（不影响头值，供启动自检使用）。

#### `SecurityHeaderResult::HstsSuppressed`（字段）

```cpp
bool HstsSuppressed = false
```

因明文 HTTP 而未下发 HSTS。

#### `SecurityHeaderResult::HasContentSecurityPolicy`（字段）

```cpp
bool HasContentSecurityPolicy = false
```

是否下发了 CSP。

#### `SecurityHeaderResult::TryGet`（方法）

```cpp
bool TryGet(const String& name, String& value) const
```

按头名（大小写不敏感）查找头值。

- 参数 `name`：头名。
- 参数 `value`：找到时写入头值。
- 返回：存在时 true。
#### `SecurityHeaderResult::Count`（方法）

```cpp
SizeType Count() const noexcept
```

头数量。

- 返回：数量。
#### `ContentSecurityPolicy`（类型）

```cpp
class ContentSecurityPolicy final {
```

Content-Security-Policy 构建器。

#### `ContentSecurityPolicy::ContentSecurityPolicy`（方法）

```cpp
ContentSecurityPolicy()
```

构造空策略。

#### `ContentSecurityPolicy::AddSource`（方法）

```cpp
bool AddSource(const String& directive, const String& source)
```

追加一个源表达式（指令名大小写不敏感）。

- 参数 `directive`：指令名，如 default-src / script-src。
- 参数 `source`：源表达式，如 'self' 或 https://cdn.example.com。
- 返回：校验通过时 true；含注入字符或空值时 false。
#### `ContentSecurityPolicy::SetDirective`（方法）

```cpp
bool SetDirective(const String& directive, const Collections::List<String>& sources)
```

整体替换一个指令的源列表（全部校验通过才生效）。

- 参数 `directive`：指令名。
- 参数 `sources`：源表达式列表。
- 返回：全部合法时 true；失败时不改动现有策略。
#### `ContentSecurityPolicy::AddNonce`（方法）

```cpp
bool AddNonce(const String& directive, const String& nonce)
```

追加 nonce 源（自动包成 'nonce-...' 形式）。

- 参数 `directive`：指令名。
- 参数 `nonce`：Base64 形式的 nonce 内容。
- 返回：合法时 true。
#### `ContentSecurityPolicy::AddHash`（方法）

```cpp
bool AddHash(const String& directive, const String& algorithm, const String& digest)
```

追加哈希源（自动包成 'sha256-...' 形式）。

- 参数 `directive`：指令名。
- 参数 `algorithm`：sha256 / sha384 / sha512。
- 参数 `digest`：Base64 形式的摘要内容。
- 返回：合法时 true。
#### `ContentSecurityPolicy::AddFlag`（方法）

```cpp
bool AddFlag(const String& flag)
```

追加无值指令（如 upgrade-insecure-requests）。

- 参数 `flag`：标志名。
- 返回：合法时 true。
#### `ContentSecurityPolicy::UpgradeInsecureRequests`（方法）

```cpp
bool UpgradeInsecureRequests(bool enabled)
```

增删 upgrade-insecure-requests 标志。

- 参数 `enabled`：是否启用。
- 返回：操作成功时 true。
#### `ContentSecurityPolicy::RemoveDirective`（方法）

```cpp
bool RemoveDirective(const String& directive)
```

移除一个带值指令。

- 参数 `directive`：指令名。
- 返回：原本存在时 true。
#### `ContentSecurityPolicy::HasDirective`（方法）

```cpp
bool HasDirective(const String& directive) const
```

是否存在某带值指令。

- 参数 `directive`：指令名。
- 返回：存在时 true。
#### `ContentSecurityPolicy::SourcesOf`（方法）

```cpp
Collections::List<String> SourcesOf(const String& directive) const
```

取出某指令的源列表。

- 参数 `directive`：指令名。
- 返回：源列表（不存在时为空）。
#### `ContentSecurityPolicy::DirectiveCount`（方法）

```cpp
SizeType DirectiveCount() const noexcept
```

带值指令数量。

- 返回：数量。
#### `ContentSecurityPolicy::FlagCount`（方法）

```cpp
SizeType FlagCount() const noexcept
```

无值标志数量。

- 返回：数量。
#### `ContentSecurityPolicy::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否没有任何指令。

- 返回：为空时 true。
#### `ContentSecurityPolicy::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部指令。

#### `ContentSecurityPolicy::ToString`（方法）

```cpp
String ToString() const
```

序列化为 CSP 头值（按指令名字典序，"; " 分隔）。

- 返回：头值；空策略返回空串。
#### `SecurityHeaderPolicy`（类型）

```cpp
class SecurityHeaderPolicy final {
```

安全响应头策略配置与生成。

#### `SecurityHeaderPolicy::SecurityHeaderPolicy`（方法）

```cpp
SecurityHeaderPolicy()
```

构造空策略。

#### `SecurityHeaderPolicy::Csp`（方法）

```cpp
ContentSecurityPolicy& Csp() noexcept
```

取得 CSP 构建器（可就地追加指令）。

- 返回：可写引用。
#### `SecurityHeaderPolicy::Csp`（方法）

```cpp
const ContentSecurityPolicy& Csp() const noexcept
```

取得 CSP 构建器。

- 返回：只读引用。
#### `SecurityHeaderPolicy::SetCspReportOnly`（方法）

```cpp
void SetCspReportOnly(bool reportOnly) noexcept
```

设置是否只上报 CSP 违规（Content-Security-Policy-Report-Only）。

- 参数 `reportOnly`：只上报时 true。
#### `SecurityHeaderPolicy::IsCspReportOnly`（方法）

```cpp
bool IsCspReportOnly() const noexcept
```

是否为只上报模式。

- 返回：是时 true。
#### `SecurityHeaderPolicy::SetHsts`（方法）

```cpp
bool SetHsts(Int64 maxAgeSeconds, bool includeSubDomains = false, bool preload = false)
```

配置 HSTS；maxAgeSeconds 小于等于 0 表示关闭。

- 参数 `maxAgeSeconds`：max-age 秒数。
- 参数 `includeSubDomains`：是否包含子域。
- 参数 `preload`：是否申报预加载列表。
- 返回：配置合法时 true；preload 条件不满足时 false 且不改动配置。
#### `SecurityHeaderPolicy::HasHsts`（方法）

```cpp
bool HasHsts() const noexcept
```

是否配置了 HSTS。

- 返回：是时 true。
#### `SecurityHeaderPolicy::SetContentTypeNoSniff`（方法）

```cpp
void SetContentTypeNoSniff(bool enabled) noexcept
```

设置 X-Content-Type-Options: nosniff。

- 参数 `enabled`：是否下发。
#### `SecurityHeaderPolicy::SetFrameOptions`（方法）

```cpp
void SetFrameOptions(FrameOptionValue value) noexcept
```

设置 X-Frame-Options。

- 参数 `value`：取值。
#### `SecurityHeaderPolicy::SetReferrerPolicy`（方法）

```cpp
void SetReferrerPolicy(ReferrerPolicyValue value) noexcept
```

设置 Referrer-Policy。

- 参数 `value`：取值。
#### `SecurityHeaderPolicy::AddPermission`（方法）

```cpp
bool AddPermission(const String& feature, const String& allowlist)
```

追加一条 Permissions-Policy 特性允许列表。

- 参数 `feature`：特性名，如 geolocation / camera。
- 参数 `allowlist`：允许列表原文；空串表示 () 全拒绝。
- 返回：校验通过时 true；同名特性会被覆盖。
#### `SecurityHeaderPolicy::ClearPermissions`（方法）

```cpp
void ClearPermissions() noexcept
```

清空 Permissions-Policy 配置。

#### `SecurityHeaderPolicy::PermissionCount`（方法）

```cpp
SizeType PermissionCount() const noexcept
```

Permissions-Policy 特性数量。

- 返回：数量。
#### `SecurityHeaderPolicy::SetCoop`（方法）

```cpp
void SetCoop(CoopValue value) noexcept
```

设置 Cross-Origin-Opener-Policy。

- 参数 `value`：取值。
#### `SecurityHeaderPolicy::SetCoep`（方法）

```cpp
void SetCoep(CoepValue value) noexcept
```

设置 Cross-Origin-Embedder-Policy。

- 参数 `value`：取值。
#### `SecurityHeaderPolicy::SetCorp`（方法）

```cpp
void SetCorp(CorpValue value) noexcept
```

设置 Cross-Origin-Resource-Policy。

- 参数 `value`：取值。
#### `SecurityHeaderPolicy::UseRecommendedDefaults`（方法）

```cpp
void UseRecommendedDefaults()
```

套用一组保守的默认配置（nosniff / DENY / 严格 Referrer / CSP 'self'）。

#### `SecurityHeaderPolicy::Evaluate`（方法）

```cpp
SecurityHeaderResult Evaluate(bool isSecure) const
```

生成应下发的响应头。

- 参数 `isSecure`：当前请求是否为 HTTPS（决定 HSTS 是否下发）。
- 返回：固定顺序的头列表与配置告警。
## ASL/Net/Http/UserAgentParser.h

#### `UserAgentInfo`（类型）

```cpp
struct UserAgentInfo final {
```

一次 User-Agent 解析的结果。

#### `UserAgentInfo::Browser`（字段）

```cpp
String Browser
```

浏览器名称：Chrome / Edge / Firefox / Safari / Opera；未识别为 "Unknown"。

#### `UserAgentInfo::BrowserVersion`（字段）

```cpp
String BrowserVersion
```

浏览器版本，自 Name/x.y.z 提取且最多三段；未识别为 "Unknown"。

#### `UserAgentInfo::Os`（字段）

```cpp
String Os
```

操作系统名称：Windows 10 / Windows 11 / macOS / Android / iOS / Linux；未识别为 "Unknown"。

#### `UserAgentInfo::OsVersion`（字段）

```cpp
String OsVersion
```

操作系统版本；未识别为 "Unknown"。

#### `UserAgentInfo::Device`（字段）

```cpp
String Device
```

设备类型：空串 / "iPhone" / "Android" / "iPad"。

#### `UserAgentInfo::IsBot`（字段）

```cpp
bool IsBot = false
```

是否命中 bot / crawler / spider / slurp 关键词。

#### `UserAgentParser`（类型）

```cpp
class UserAgentParser final {
```

无状态的 User-Agent 解析器；所有方法在类内定义，天然头文件自包含。

#### `UserAgentParser::Parse`（方法）

```cpp
static UserAgentInfo Parse(StringView userAgent)
```

解析一个 User-Agent 字符串。

- 参数 `userAgent`：原始 User-Agent，允许空视图或 nullptr 构造的视图。
- 返回：解析结果。空输入或全部未识别时，Browser / BrowserVersion / Os / OsVersion 均为 "Unknown"，Device 为空串，IsBot 为 false；任何输入都不抛异常。
## ASL/Net/Mail/Mail.h

#### `ASL::Network::IoStatus`（别名）

```cpp
using ASL::Network::IoStatus
```

别名 `ASL::Network::IoStatus`：等价于声明中的目标类型。

#### `MailAddress`（类型）

```cpp
class MailAddress {
```

类型 `MailAddress`：职责与用法见下列公开成员。

#### `MailAddress::MailAddress`（方法）

```cpp
MailAddress()
```

提供 `MailAddress` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MailAddress::MailAddress`（方法）

```cpp
explicit MailAddress(const String& mailAddress) : address(mailAddress)
```

提供 `MailAddress` 相关的功能；具体语义见实现。

- 参数 `mailAddress`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MailAddress::MailAddress`（方法）

```cpp
MailAddress(const String& mailAddress, const String& name) : address(mailAddress) , displayName(name)
```

提供 `MailAddress` 相关的功能；具体语义见实现。

- 参数 `mailAddress`：其类型与用途由方法签名决定。
- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MailAddress::Address`（方法）

```cpp
const String& Address() const noexcept
```

提供 `Address` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MailAddress::DisplayName`（方法）

```cpp
const String& DisplayName() const noexcept
```

提供 `DisplayName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MailAddress::SetAddress`（方法）

```cpp
void SetAddress(const String& value)
```

设置 `SetAddress` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MailAddress::SetDisplayName`（方法）

```cpp
void SetDisplayName(const String& value)
```

设置 `SetDisplayName` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MailAddress::ToString`（方法）

```cpp
String ToString() const
```

形如 "Alice <a@example.com>"；没有显示名时就是裸地址

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MailAddress::IsValid`（方法）

```cpp
bool IsValid() const
```

粗略校验：必须有且只有一个 '@'，且两侧非空、域名含点

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MailMessage`（类型）

```cpp
class MailMessage {
```

类型 `MailMessage`：职责与用法见下列公开成员。

#### `MailMessage::MailMessage`（方法）

```cpp
MailMessage() noexcept : bodyIsHtml(false)
```

提供 `MailMessage` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MailMessage::SetFrom`（方法）

```cpp
void SetFrom(const MailAddress& value)
```

设置 `SetFrom` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MailMessage::From`（方法）

```cpp
const MailAddress& From() const noexcept
```

从输入构造或解析出 `From` 对应的值；非法输入的处理方式见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MailMessage::AddTo`（方法）

```cpp
void AddTo(const MailAddress& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MailMessage::AddCc`（方法）

```cpp
void AddCc(const MailAddress& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MailMessage::AddBcc`（方法）

```cpp
void AddBcc(const MailAddress& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MailMessage::To`（方法）

```cpp
const Collections::List<MailAddress>& To() const noexcept
```

提供 `To` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `MailMessage::Cc`（方法）

```cpp
const Collections::List<MailAddress>& Cc() const noexcept
```

提供 `Cc` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MailMessage::Bcc`（方法）

```cpp
const Collections::List<MailAddress>& Bcc() const noexcept
```

提供 `Bcc` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MailMessage::SetSubject`（方法）

```cpp
void SetSubject(const String& value)
```

设置 `SetSubject` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MailMessage::SetBody`（方法）

```cpp
void SetBody(const String& value)
```

设置 `SetBody` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MailMessage::SetIsBodyHtml`（方法）

```cpp
void SetIsBodyHtml(bool value)
```

设置 `SetIsBodyHtml` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MailMessage::Subject`（方法）

```cpp
const String& Subject() const noexcept
```

提供 `Subject` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MailMessage::Body`（方法）

```cpp
const String& Body() const noexcept
```

提供 `Body` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MailMessage::IsBodyHtml`（方法）

```cpp
bool IsBodyHtml() const noexcept
```

判断 `IsBodyHtml` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `MailMessage::AllRecipients`（方法）

```cpp
Collections::List<MailAddress> AllRecipients() const
```

所有收件人（To + Cc + Bcc），用于 RCPT TO

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `MailMessage::ToRfc5322`（方法）

```cpp
String ToRfc5322() const
```

生成 RFC 5322 消息（头部 + 空行 + 正文，CRLF 换行）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SmtpException`（类型）

```cpp
class SmtpException : public Runtime::Exception {
```

类型 `SmtpException`：职责与用法见下列公开成员。

#### `SmtpException::SmtpException`（方法）

```cpp
SmtpException(Int32 code, const String& message) : Runtime::Exception(message) , statusCode(code)
```

提供 `SmtpException` 相关的功能；具体语义见实现。

- 参数 `code`：其类型与用途由方法签名决定。
- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmtpException::StatusCode`（方法）

```cpp
Int32 StatusCode() const noexcept
```

提供 `StatusCode` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmtpClient`（类型）

```cpp
class SmtpClient {
```

类型 `SmtpClient`：职责与用法见下列公开成员。

#### `SmtpClient::SmtpClient`（方法）

```cpp
SmtpClient() : host(String("localhost")) , port(25) , enableSsl(false) , timeoutMilliseconds(10000)
```

提供 `SmtpClient` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmtpClient::SetHost`（方法）

```cpp
void SetHost(const String& value)
```

设置 `SetHost` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmtpClient::SetPort`（方法）

```cpp
void SetPort(Int32 value)
```

设置 `SetPort` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmtpClient::SetCredentials`（方法）

```cpp
void SetCredentials(const String& name, const String& password)
```

设置 `SetCredentials` 对应的值；校验与副作用见实现。

- 参数 `name`：名称标识。
- 参数 `password`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmtpClient::SetEnableSsl`（方法）

```cpp
void SetEnableSsl(bool value)
```

本实现不支持 TLS：显式调用会抛 NotSupportedException

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmtpClient::SetTimeout`（方法）

```cpp
void SetTimeout(Int32 milliseconds)
```

设置 `SetTimeout` 对应的值；校验与副作用见实现。

- 参数 `milliseconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmtpClient::Host`（方法）

```cpp
const String& Host() const noexcept
```

提供 `Host` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmtpClient::Port`（方法）

```cpp
Int32 Port() const noexcept
```

提供 `Port` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmtpClient::Send`（方法）

```cpp
void Send(const MailMessage& message)
```

执行一次完整的 SMTP 会话

- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Net/Mqtt/MqttCodec.h

#### `MqttPacketType`（类型）

```cpp
enum class MqttPacketType : UInt8 {
```

MQTT 控制报文类型（固定头高 4 位）。

#### `Reserved`（枚举值）

```cpp
Reserved = 0
```

Reserved。

#### `Connect`（枚举值）

```cpp
Connect = 1
```

连接请求。

#### `ConnAck`（枚举值）

```cpp
ConnAck = 2
```

连接确认。

#### `Publish`（枚举值）

```cpp
Publish = 3
```

发布。

#### `PubAck`（枚举值）

```cpp
PubAck = 4
```

发布确认（QoS 1）。

#### `PubRec`（枚举值）

```cpp
PubRec = 5
```

发布收到（QoS 2）。

#### `PubRel`（枚举值）

```cpp
PubRel = 6
```

发布释放（QoS 2，固定头标志必须是 0x02）。

#### `PubComp`（枚举值）

```cpp
PubComp = 7
```

发布完成（QoS 2）。

#### `Subscribe`（枚举值）

```cpp
Subscribe = 8
```

订阅请求（固定头标志必须是 0x02）。

#### `SubAck`（枚举值）

```cpp
SubAck = 9
```

订阅确认。

#### `Unsubscribe`（枚举值）

```cpp
Unsubscribe = 10
```

取消订阅（固定头标志必须是 0x02）。

#### `UnsubAck`（枚举值）

```cpp
UnsubAck = 11
```

取消订阅确认。

#### `PingReq`（枚举值）

```cpp
PingReq = 12
```

心跳请求。

#### `PingResp`（枚举值）

```cpp
PingResp = 13
```

心跳响应。

#### `Disconnect`（枚举值）

```cpp
Disconnect = 14
```

断开连接。

#### `MqttSubscribeCode`（类型）

```cpp
enum class MqttSubscribeCode : UInt8 {
```

SUBACK / 主题授权结果码。

#### `SuccessQos0`（枚举值）

```cpp
SuccessQos0 = 0
```

QoS 0。

#### `SuccessQos1`（枚举值）

```cpp
SuccessQos1 = 1
```

QoS 1。

#### `SuccessQos2`（枚举值）

```cpp
SuccessQos2 = 2
```

QoS 2。

#### `Failure`（枚举值）

```cpp
Failure = 0x80
```

失败。

#### `MqttConnectCode`（类型）

```cpp
enum class MqttConnectCode : UInt8 {
```

CONNACK 返回码。

#### `Accepted`（枚举值）

```cpp
Accepted = 0
```

接受。

#### `UnacceptableProtocol`（枚举值）

```cpp
UnacceptableProtocol = 1
```

协议版本不可接受。

#### `IdentifierRejected`（枚举值）

```cpp
IdentifierRejected = 2
```

标识符被拒绝。

#### `ServerUnavailable`（枚举值）

```cpp
ServerUnavailable = 3
```

服务端不可用。

#### `BadCredentials`（枚举值）

```cpp
BadCredentials = 4
```

用户名或密码错误。

#### `NotAuthorized`（枚举值）

```cpp
NotAuthorized = 5
```

未授权。

#### `MqttConnectOptions`（类型）

```cpp
struct MqttConnectOptions {
```

CONNECT 参数。

#### `MqttConnectOptions::ClientId`（字段）

```cpp
String ClientId
```

客户端标识（1..23 字符推荐；空串表示请求服务端分配）。

#### `MqttConnectOptions::UserName`（字段）

```cpp
String UserName
```

用户名（空串不发送）。

#### `MqttConnectOptions::Password`（字段）

```cpp
String Password
```

口令（空串不发送）。

#### `MqttConnectOptions::KeepAliveSeconds`（字段）

```cpp
UInt16 KeepAliveSeconds = 60
```

心跳间隔（秒，0 表示不要求）。

#### `MqttConnectOptions::CleanSession`（字段）

```cpp
bool CleanSession = true
```

是否清空会话。

#### `MqttConnectOptions::WillTopic`（字段）

```cpp
String WillTopic
```

遗嘱主题（空串表示不带遗嘱）。

#### `MqttConnectOptions::WillMessage`（字段）

```cpp
String WillMessage
```

遗嘱消息。

#### `MqttConnectOptions::WillQos`（字段）

```cpp
UInt8 WillQos
```

遗嘱 QoS（0..2）。

#### `MqttConnectOptions::WillRetain`（字段）

```cpp
bool WillRetain = false
```

遗嘱保留标志。

#### `MqttSubscription`（类型）

```cpp
struct MqttSubscription {
```

一条订阅（主题过滤 + 最高 QoS）。

#### `MqttSubscription::TopicFilter`（字段）

```cpp
String TopicFilter
```

主题过滤（可含 + / # 通配符）。

#### `MqttSubscription::MaximumQos`（字段）

```cpp
UInt8 MaximumQos
```

请求的最高 QoS（0..2）。

#### `MqttPacketView`（类型）

```cpp
struct MqttPacketView {
```

解码结果视图（内存由输入缓冲持有）。

#### `MqttPacketView::Type`（字段）

```cpp
MqttPacketType Type = MqttPacketType::Reserved
```

报文类型。

#### `MqttPacketView::Flags`（字段）

```cpp
UInt8 Flags
```

固定头标志位。

#### `MqttPacketView::PacketId`（字段）

```cpp
UInt16 PacketId
```

报文标识符（QoS>0 的 PUBLISH 与全部 ACK / 订阅类报文）。

#### `MqttPacketView::SessionPresent`（字段）

```cpp
bool SessionPresent = false
```

CONNACK：会话存在标志。

#### `MqttPacketView::ConnectCode`（字段）

```cpp
UInt8 ConnectCode
```

CONNACK：返回码。

#### `MqttPacketView::Topic`（字段）

```cpp
StringView Topic
```

PUBLISH / CONNECT 遗嘱：主题。

#### `MqttPacketView::Payload`（字段）

```cpp
StringView Payload
```

PUBLISH：载荷。

#### `MqttPacketView::Qos`（字段）

```cpp
UInt8 Qos
```

PUBLISH：QoS。

#### `MqttPacketView::Retain`（字段）

```cpp
bool Retain = false
```

PUBLISH：保留标志。

#### `MqttPacketView::Dup`（字段）

```cpp
bool Dup = false
```

PUBLISH：重复标志。

#### `MqttPacketView::ClientId`（字段）

```cpp
StringView ClientId
```

CONNECT 解出：客户端标识。

#### `MqttPacketView::UserName`（字段）

```cpp
StringView UserName
```

CONNECT 解出：用户名。

#### `MqttPacketView::Password`（字段）

```cpp
StringView Password
```

CONNECT 解出：口令。

#### `MqttPacketView::KeepAliveSeconds`（字段）

```cpp
UInt16 KeepAliveSeconds
```

CONNECT 解出：心跳间隔。

#### `MqttPacketView::CleanSession`（字段）

```cpp
bool CleanSession = false
```

CONNECT 解出：清空会话。

#### `MqttPacketView::WillTopic`（字段）

```cpp
StringView WillTopic
```

CONNECT 解出：遗嘱主题。

#### `MqttPacketView::WillMessage`（字段）

```cpp
StringView WillMessage
```

CONNECT 解出：遗嘱消息。

#### `MqttPacketView::WillQos`（字段）

```cpp
UInt8 WillQos
```

CONNECT 解出：遗嘱 QoS。

#### `MqttPacketView::WillRetain`（字段）

```cpp
bool WillRetain = false
```

CONNECT 解出：遗嘱保留。

#### `MqttPacketView::Subscriptions`（字段）

```cpp
Collections::List<MqttSubscription> Subscriptions
```

SUBSCRIBE 解出：订阅列表。

#### `MqttPacketView::AckCodes`（字段）

```cpp
Collections::List<UInt8> AckCodes
```

SUBACK 解出：每个过滤器的结果码。

#### `MqttPacketView::UnsubscribeFilters`（字段）

```cpp
Collections::List<StringView> UnsubscribeFilters
```

UNSUBSCRIBE 解出：过滤器列表。

#### `MqttCodec`（类型）

```cpp
class MqttCodec final {
```

类型 `MqttCodec`：职责与用法见下列公开成员。

#### `MqttCodec::MaxRemainingLengthBytes`（字段）

```cpp
static constexpr SizeType MaxRemainingLengthBytes = 4
```

剩余长度 varint 的最大字节数（规范上限）。

#### `MqttCodec::MaxRemainingLength`（字段）

```cpp
static constexpr UInt32 MaxRemainingLength = 268435455u
```

规范允许的最大剩余长度。

#### `MqttCodec::MqttCodec`（方法）

```cpp
MqttCodec()
```

构造 `MqttCodec`：按参数初始化实例。

#### `MqttCodec::EncodeConnect`（方法）

```cpp
static Collections::List<Byte> EncodeConnect(const MqttConnectOptions& options)
```

编码 CONNECT。

- 参数 `options`：连接参数。
- 返回：报文字节。
#### `MqttCodec::EncodePublish`（方法）

```cpp
static Collections::List<Byte> EncodePublish(const StringView& topic, const StringView& payload, UInt8 qos = 0, bool retain = false, bool dup = false, UInt16 packetId = 0)
```

编码 PUBLISH。

- 参数 `topic`：主题名。
- 参数 `payload`：载荷（UTF-8 文本或任意字节）。
- 参数 `qos`：QoS（0..2；2 时固定头标志为 0x04）。
- 参数 `retain`：保留标志。
- 参数 `dup`：重复标志（QoS>0 才有意义）。
- 参数 `packetId`：报文标识符（QoS>0 必须非 0）。
- 返回：报文字节。
#### `MqttCodec::EncodeSubscribe`（方法）

```cpp
static Collections::List<Byte> EncodeSubscribe( UInt16 packetId, const Collections::List<MqttSubscription>& subscriptions)
```

编码 SUBSCRIBE（固定头标志固定 0x02）。

- 参数 `packetId`：报文标识符（必须非 0）。
- 参数 `subscriptions`：订阅列表（至少一条）。
- 返回：报文字节。
#### `MqttCodec::EncodeUnsubscribe`（方法）

```cpp
static Collections::List<Byte> EncodeUnsubscribe( UInt16 packetId, const Collections::List<String>& filters)
```

编码 UNSUBSCRIBE（固定头标志固定 0x02）。

- 参数 `packetId`：报文标识符。
- 参数 `filters`：主题过滤列表。
- 返回：报文字节。
#### `MqttCodec::EncodeAck`（方法）

```cpp
static Collections::List<Byte> EncodeAck(MqttPacketType type, UInt16 packetId)
```

编码 PUBACK / PUBREC / PUBCOMP（空标志）。

- 参数 `type`：报文类型。
- 参数 `packetId`：报文标识符。
- 返回：报文字节。
#### `MqttCodec::EncodePubRel`（方法）

```cpp
static Collections::List<Byte> EncodePubRel(UInt16 packetId)
```

编码 PUBREL（固定头标志固定 0x02）。

- 参数 `packetId`：报文标识符。
- 返回：报文字节。
#### `MqttCodec::EncodeSubAck`（方法）

```cpp
static Collections::List<Byte> EncodeSubAck( UInt16 packetId, const Collections::List<UInt8>& codes)
```

编码 SUBACK。

- 参数 `packetId`：报文标识符。
- 参数 `codes`：与过滤器一一对应的结果码。
- 返回：报文字节。
#### `MqttCodec::EncodeUnsubAck`（方法）

```cpp
static Collections::List<Byte> EncodeUnsubAck(UInt16 packetId)
```

编码 UNSUBACK。

- 参数 `packetId`：报文标识符。
- 返回：报文字节。
#### `MqttCodec::EncodePingReq`（方法）

```cpp
static Collections::List<Byte> EncodePingReq()
```

编码 PINGREQ。

- 返回：报文字节（C0 00）。
#### `MqttCodec::EncodePingResp`（方法）

```cpp
static Collections::List<Byte> EncodePingResp()
```

编码 PINGRESP。

- 返回：报文字节（D0 00）。
#### `MqttCodec::EncodeDisconnect`（方法）

```cpp
static Collections::List<Byte> EncodeDisconnect()
```

编码 DISCONNECT。

- 返回：报文字节（E0 00）。
#### `MqttCodec::TryReadFixedHeader`（方法）

```cpp
static bool TryReadFixedHeader(const Byte* data, SizeType length, MqttPacketType& type, UInt8& flags, UInt32& remainingLength, SizeType& headerSize)
```

读固定头：类型 / 标志 / 剩余长度 / 头部大小。

- 参数 `data`：数据起点。
- 参数 `length`：数据字节数。
- 参数 `type`：输出报文类型。
- 参数 `flags`：输出标志位。
- 参数 `remainingLength`：输出剩余长度。
- 参数 `headerSize`：输出固定头字节数（2..5）。
- 返回：头部是否完整合法。
#### `MqttCodec::TryDecode`（方法）

```cpp
static bool TryDecode(const Byte* data, SizeType length, MqttPacketView& output)
```

解码一个完整报文（数据必须恰好包含一个报文）。

- 参数 `data`：数据起点。
- 参数 `length`：数据字节数。
- 参数 `output`：输出视图（字符串与载荷指向输入缓冲）。
- 返回：格式非法 / 固定头标志不符时 false。
## ASL/Net/NetworkInformation/NetworkInformation.h

#### `ASL::Network::AddressFamily`（别名）

```cpp
using ASL::Network::AddressFamily
```

别名 `ASL::Network::AddressFamily`：等价于声明中的目标类型。

#### `ASL::Network::IPAddress`（别名）

```cpp
using ASL::Network::IPAddress
```

别名 `ASL::Network::IPAddress`：等价于声明中的目标类型。

#### `OperationalStatus`（类型）

```cpp
enum class OperationalStatus : UInt8 {
```

类型 `OperationalStatus`：职责与用法见下列公开成员。

#### `Up`（枚举值）

```cpp
Up = 1
```

枚举值 `Up`。

#### `Down`（枚举值）

```cpp
Down = 2
```

枚举值 `Down`。

#### `Testing`（枚举值）

```cpp
Testing = 3
```

枚举值 `Testing`。

#### `Unknown`（枚举值）

```cpp
Unknown = 4
```

枚举值 `Unknown`。

#### `Dormant`（枚举值）

```cpp
Dormant = 5
```

枚举值 `Dormant`。

#### `NotPresent`（枚举值）

```cpp
NotPresent = 6
```

枚举值 `NotPresent`。

#### `LowerLayerDown`（枚举值）

```cpp
LowerLayerDown = 7
```

枚举值 `LowerLayerDown`。

#### `NetworkInterfaceType`（类型）

```cpp
enum class NetworkInterfaceType : UInt16 {
```

类型 `NetworkInterfaceType`：职责与用法见下列公开成员。

#### `Unknown`（枚举值）

```cpp
Unknown = 1
```

枚举值 `Unknown`。

#### `Ethernet`（枚举值）

```cpp
Ethernet = 6
```

枚举值 `Ethernet`。

#### `TokenRing`（枚举值）

```cpp
TokenRing = 9
```

枚举值 `TokenRing`。

#### `Fddi`（枚举值）

```cpp
Fddi = 15
```

枚举值 `Fddi`。

#### `BasicIsdn`（枚举值）

```cpp
BasicIsdn = 20
```

枚举值 `BasicIsdn`。

#### `PrimaryIsdn`（枚举值）

```cpp
PrimaryIsdn = 21
```

枚举值 `PrimaryIsdn`。

#### `Ppp`（枚举值）

```cpp
Ppp = 23
```

枚举值 `Ppp`。

#### `Loopback`（枚举值）

```cpp
Loopback = 24
```

枚举值 `Loopback`。

#### `Ethernet3Megabit`（枚举值）

```cpp
Ethernet3Megabit = 26
```

枚举值 `Ethernet3Megabit`。

#### `Slip`（枚举值）

```cpp
Slip = 28
```

枚举值 `Slip`。

#### `Atm`（枚举值）

```cpp
Atm = 37
```

枚举值 `Atm`。

#### `GenericModem`（枚举值）

```cpp
GenericModem = 48
```

枚举值 `GenericModem`。

#### `FastEthernetT`（枚举值）

```cpp
FastEthernetT = 62
```

枚举值 `FastEthernetT`。

#### `Isdn`（枚举值）

```cpp
Isdn = 63
```

枚举值 `Isdn`。

#### `FastEthernetFx`（枚举值）

```cpp
FastEthernetFx = 69
```

枚举值 `FastEthernetFx`。

#### `Wireless80211`（枚举值）

```cpp
Wireless80211 = 71
```

枚举值 `Wireless80211`。

#### `AsymmetricDsl`（枚举值）

```cpp
AsymmetricDsl = 94
```

枚举值 `AsymmetricDsl`。

#### `RateAdaptDsl`（枚举值）

```cpp
RateAdaptDsl = 95
```

枚举值 `RateAdaptDsl`。

#### `SymmetricDsl`（枚举值）

```cpp
SymmetricDsl = 96
```

枚举值 `SymmetricDsl`。

#### `VeryHighSpeedDsl`（枚举值）

```cpp
VeryHighSpeedDsl = 97
```

枚举值 `VeryHighSpeedDsl`。

#### `IPOverAtm`（枚举值）

```cpp
IPOverAtm = 114
```

枚举值 `IPOverAtm`。

#### `GigabitEthernet`（枚举值）

```cpp
GigabitEthernet = 117
```

枚举值 `GigabitEthernet`。

#### `Tunnel`（枚举值）

```cpp
Tunnel = 131
```

枚举值 `Tunnel`。

#### `MultiRateSymmetricDsl`（枚举值）

```cpp
MultiRateSymmetricDsl = 143
```

枚举值 `MultiRateSymmetricDsl`。

#### `HighPerformanceSerialBus`（枚举值）

```cpp
HighPerformanceSerialBus = 144
```

枚举值 `HighPerformanceSerialBus`。

#### `Wman`（枚举值）

```cpp
Wman = 237
```

枚举值 `Wman`。

#### `Wwanpp`（枚举值）

```cpp
Wwanpp = 243
```

枚举值 `Wwanpp`。

#### `Wwanpp2`（枚举值）

```cpp
Wwanpp2 = 244
```

枚举值 `Wwanpp2`。

#### `NetworkInterfaceTypeExtensions`（类型）

```cpp
class NetworkInterfaceTypeExtensions {
```

枚举名称（日志 / 诊断输出用）

#### `NetworkInterfaceTypeExtensions::Name`（方法）

```cpp
static const char* Name(NetworkInterfaceType type) noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 参数 `type`：类型标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NetworkInterfaceTypeExtensions::Name`（方法）

```cpp
static const char* Name(OperationalStatus status) noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 参数 `status`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UnicastIPAddressInformation`（类型）

```cpp
class UnicastIPAddressInformation {
```

类型 `UnicastIPAddressInformation`：职责与用法见下列公开成员。

#### `UnicastIPAddressInformation::Address`（字段）

```cpp
IPAddress Address
```

保存 `Address` 的状态；类型与取值范围见声明。

#### `UnicastIPAddressInformation::PrefixLength`（字段）

```cpp
UInt8 PrefixLength
```

保存 `PrefixLength` 的状态；类型与取值范围见声明。

#### `UnicastIPAddressInformation::UnicastIPAddressInformation`（方法）

```cpp
UnicastIPAddressInformation() noexcept : PrefixLength(0)
```

提供 `UnicastIPAddressInformation` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UnicastIPAddressInformation::UnicastIPAddressInformation`（方法）

```cpp
UnicastIPAddressInformation(const IPAddress& address, UInt8 prefixLength) noexcept : Address(address) , PrefixLength(prefixLength)
```

提供 `UnicastIPAddressInformation` 相关的功能；具体语义见实现。

- 参数 `address`：其类型与用途由方法签名决定。
- 参数 `prefixLength`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPInterfaceProperties`（类型）

```cpp
class IPInterfaceProperties {
```

类型 `IPInterfaceProperties`：职责与用法见下列公开成员。

#### `IPInterfaceProperties::UnicastAddresses`（字段）

```cpp
Collections::List<UnicastIPAddressInformation> UnicastAddresses
```

保存 `UnicastAddresses` 的状态；类型与取值范围见声明。

#### `IPInterfaceProperties::DnsAddresses`（字段）

```cpp
Collections::List<IPAddress> DnsAddresses
```

保存 `DnsAddresses` 的状态；类型与取值范围见声明。

#### `IPInterfaceProperties::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `NetworkInterface`（类型）

```cpp
class NetworkInterface {
```

类型 `NetworkInterface`：职责与用法见下列公开成员。

#### `NetworkInterface::NetworkInterface`（方法）

```cpp
NetworkInterface() : interfaceType(NetworkInterfaceType::Unknown) , status(OperationalStatus::Unknown) , linkSpeed(0) , multicast(false)
```

提供 `NetworkInterface` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NetworkInterface::Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NetworkInterface::Description`（方法）

```cpp
const String& Description() const noexcept
```

提供 `Description` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NetworkInterface::Id`（方法）

```cpp
const String& Id() const noexcept
```

提供 `Id` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NetworkInterface::InterfaceType`（方法）

```cpp
NetworkInterfaceType InterfaceType() const noexcept
```

提供 `InterfaceType` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NetworkInterface::Status`（方法）

```cpp
OperationalStatus Status() const noexcept
```

提供 `Status` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NetworkInterface::Speed`（方法）

```cpp
Int64 Speed() const noexcept
```

链路速率（bit/s）；未知时为 0

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NetworkInterface::SupportsMulticast`（方法）

```cpp
bool SupportsMulticast() const noexcept
```

提供 `SupportsMulticast` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NetworkInterface::GetIPProperties`（方法）

```cpp
const IPInterfaceProperties& GetIPProperties() const noexcept
```

获取 `GetIPProperties` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `NetworkInterface::IsUp`（方法）

```cpp
bool IsUp() const noexcept
```

判断 `IsUp` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `NetworkInterface::IsLoopback`（方法）

```cpp
bool IsLoopback() const noexcept
```

判断 `IsLoopback` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `NetworkInterface::GetFirstIPv4Address`（方法）

```cpp
IPAddress GetFirstIPv4Address() const
```

便捷：该接口上的第一个 IPv4 地址（没有则返回 IPv4 的 0.0.0.0）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `NetworkInterface::GetAllNetworkInterfaces`（方法）

```cpp
static Collections::List<NetworkInterface> GetAllNetworkInterfaces()
```

枚举本机所有接口；失败时返回空列表

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `NetworkInterface::GetIsNetworkAvailable`（方法）

```cpp
static bool GetIsNetworkAvailable()
```

是否存在处于 Up 状态、非环回、且带单播地址的接口

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `WideToUtf8`（方法）

```cpp
inline String WideToUtf8(const wchar_t* text)
```

函数 `WideToUtf8`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 返回：操作结果。
#### `FromIfType`（方法）

```cpp
inline NetworkInterfaceType FromIfType(ULONG ifType) noexcept
```

从输入构造或解析出 `FromIfType` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `ifType`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FromOperStatus`（方法）

```cpp
inline OperationalStatus FromOperStatus(IF_OPER_STATUS value) noexcept
```

从输入构造或解析出 `FromOperStatus` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FromSockaddr`（方法）

```cpp
inline IPAddress FromSockaddr(const SOCKET_ADDRESS& address)
```

从输入构造或解析出 `FromSockaddr` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `address`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FromSockaddr`（方法）

```cpp
inline IPAddress FromSockaddr(const struct sockaddr* address)
```

函数 `FromSockaddr`：按参数完成对应操作。

- 参数 `address`：输入参数 `address`。
- 返回：操作结果。
#### `GetAllNetworkInterfaces`（方法）

```cpp
inline Collections::List<NetworkInterface> NetworkInterface::GetAllNetworkInterfaces()
```

函数 `GetAllNetworkInterfaces`：按参数完成对应操作。

- 返回：操作结果。
#### `GetAllNetworkInterfaces`（方法）

```cpp
inline Collections::List<NetworkInterface> NetworkInterface::GetAllNetworkInterfaces()
```

函数 `GetAllNetworkInterfaces`：按参数完成对应操作。

- 返回：操作结果。
## ASL/Net/Security/Jwt.h

#### `JwtAlgorithm`（类型）

```cpp
enum class JwtAlgorithm : UInt8 {
```

JWS 签名算法。

#### `Hs256`（枚举值）

```cpp
Hs256
```

HMAC-SHA-256。

#### `Hs384`（枚举值）

```cpp
Hs384
```

HMAC-SHA-384（需要 Cryptography::Sha384）。

#### `Hs512`（枚举值）

```cpp
Hs512
```

HMAC-SHA-512。

#### `Rs256`（枚举值）

```cpp
Rs256
```

RSASSA-PKCS1-v1_5 + SHA-256。

#### `Ps256`（枚举值）

```cpp
Ps256
```

RSASSA-PSS + SHA-256。

#### `Es256`（枚举值）

```cpp
Es256
```

ECDSA P-256（P1363 r||s）+ SHA-256。

#### `JwtAlgorithmName`（方法）

```cpp
inline const char* JwtAlgorithmName(JwtAlgorithm algorithm) noexcept
```

JwtAlgorithm 的 JOSE 名称。

- 参数 `algorithm`：算法。
- 返回："HS256" 等。
#### `TryParseJwtAlgorithm`（方法）

```cpp
inline bool TryParseJwtAlgorithm(const StringView& name, JwtAlgorithm& algorithm)
```

从 JOSE 名称解析算法。

- 参数 `name`：名称（大小写敏感，规范要求精确匹配）。
- 参数 `algorithm`：输出算法。
- 返回：是否识别。
#### `JwtHeaderInfo`（类型）

```cpp
struct JwtHeaderInfo {
```

解码出的头部。

#### `JwtHeaderInfo::Algorithm`（字段）

```cpp
String Algorithm
```

算法名称（JOSE "alg"）。

#### `JwtHeaderInfo::Type`（字段）

```cpp
String Type
```

类型（"typ"，通常 "JWT"）。

#### `JwtHeaderInfo::KeyId`（字段）

```cpp
String KeyId
```

密钥标识（"kid"，可为空）。

#### `JwtClaimsView`（类型）

```cpp
struct JwtClaimsView {
```

解码出的标准声明 + 完整负载对象。

#### `JwtClaimsView::Issuer`（字段）

```cpp
String Issuer
```

签发方（"iss"）。

#### `JwtClaimsView::Subject`（字段）

```cpp
String Subject
```

主题（"sub"）。

#### `JwtClaimsView::Audience`（字段）

```cpp
String Audience
```

受众（"aud"，单值或数组的第一个值）。

#### `JwtClaimsView::JwtId`（字段）

```cpp
String JwtId
```

JWT ID（"jti"）。

#### `JwtClaimsView::ExpiresAt`（字段）

```cpp
Int64 ExpiresAt
```

过期时间（"exp"，Unix 秒；缺失为 0）。

#### `JwtClaimsView::NotBefore`（字段）

```cpp
Int64 NotBefore
```

生效时间（"nbf"；缺失为 0）。

#### `JwtClaimsView::IssuedAt`（字段）

```cpp
Int64 IssuedAt
```

签发时间（"iat"；缺失为 0）。

#### `JwtClaimsView::Claims`（字段）

```cpp
Serialization::JsonValue Claims
```

完整负载 JSON 对象（含所有自定义声明）。

#### `JwtValidationOptions`（类型）

```cpp
struct JwtValidationOptions {
```

验证选项。

#### `JwtValidationOptions::Issuer`（字段）

```cpp
String Issuer
```

期望签发方（空 = 不校验）。

#### `JwtValidationOptions::Audience`（字段）

```cpp
String Audience
```

期望受众（空 = 不校验；负载 aud 为数组时任一匹配即通过）。

#### `JwtValidationOptions::ClockSkewSeconds`（字段）

```cpp
Int64 ClockSkewSeconds = 30
```

钟差容忍（秒）。

#### `JwtValidationOptions::ValidateExpiry`（字段）

```cpp
bool ValidateExpiry = true
```

是否校验 exp。

#### `JwtValidationOptions::ValidateNotBefore`（字段）

```cpp
bool ValidateNotBefore = true
```

是否校验 nbf。

#### `JwtValidationOptions::CurrentUnixTime`（字段）

```cpp
Int64 CurrentUnixTime
```

当前 Unix 时间（秒）；0 表示用系统时间。

#### `Jwt`（类型）

```cpp
class Jwt final {
```

类型 `Jwt`：职责与用法见下列公开成员。

#### `Jwt::Jwt`（方法）

```cpp
Jwt()
```

禁用实例化，编解码与校验都是静态函数。

#### `Jwt::EncodeHs`（方法）

```cpp
static String EncodeHs(const StringView& claimsJson, const Byte* key, SizeType keyLength, JwtAlgorithm algorithm = JwtAlgorithm::Hs256, const StringView& keyId = StringView())
```

用 HMAC 签发 JWT（HS256 / HS512）。

- 参数 `claimsJson`：负载 JSON 文本（对象）。
- 参数 `key`：对称密钥。
- 参数 `keyLength`：密钥字节数。
- 参数 `algorithm`：HS256 或 HS512。
- 参数 `keyId`：可选 kid。
- 返回：紧凑 JWT 文本。
#### `Jwt::TryVerifyHs`（方法）

```cpp
static bool TryVerifyHs(const StringView& token, const Byte* key, SizeType keyLength, JwtClaimsView& output, const JwtValidationOptions& options = JwtValidationOptions())
```

验证 HMAC 签名的 JWT。

- 参数 `token`：紧凑 JWT 文本。
- 参数 `key`：对称密钥。
- 参数 `keyLength`：密钥字节数。
- 参数 `output`：输出解析结果；失败时不修改。
- 参数 `options`：验证选项。
- 返回：签名与声明校验全部通过时 true。
#### `Jwt::EncodeRsa`（方法）

```cpp
static String EncodeRsa(const StringView& claimsJson, const Cryptography::RsaPrivateKey& privateKey, JwtAlgorithm algorithm, const StringView& keyId = StringView())
```

用 RSA 私钥签发 JWT（RS256 = PKCS#1 v1.5，PS256 = PSS）。

- 参数 `claimsJson`：负载 JSON 文本。
- 参数 `privateKey`：RSA 私钥。
- 参数 `algorithm`：Rs256 或 Ps256。
- 参数 `keyId`：可选 kid。
- 返回：紧凑 JWT 文本。
#### `Jwt::TryVerifyRsa`（方法）

```cpp
static bool TryVerifyRsa(const StringView& token, const Cryptography::RsaPublicKey& publicKey, JwtAlgorithm algorithm, JwtClaimsView& output, const JwtValidationOptions& options = JwtValidationOptions())
```

验证 RSA 签名的 JWT。

- 参数 `token`：紧凑 JWT 文本。
- 参数 `publicKey`：RSA 公钥。
- 参数 `algorithm`：期望算法（Rs256 / Ps256）。
- 参数 `output`：输出解析结果。
- 参数 `options`：验证选项。
- 返回：全部通过时 true。
#### `Jwt::EncodeEs`（方法）

```cpp
static String EncodeEs(const StringView& claimsJson, const Mathematics::BigInt& privateScalar, const StringView& keyId = StringView())
```

用 P-256 私钥签发 JWT（ES256，P1363 r||s）。

- 参数 `claimsJson`：负载 JSON 文本。
- 参数 `privateScalar`：私钥标量 d。
- 参数 `keyId`：可选 kid。
- 返回：紧凑 JWT 文本。
#### `Jwt::TryVerifyEs`（方法）

```cpp
static bool TryVerifyEs(const StringView& token, const Mathematics::BigInt& publicX, const Mathematics::BigInt& publicY, JwtClaimsView& output, const JwtValidationOptions& options = JwtValidationOptions())
```

验证 ES256 签名的 JWT。

- 参数 `token`：紧凑 JWT 文本。
- 参数 `publicX`：公钥点 X 坐标。
- 参数 `publicY`：公钥点 Y 坐标。
- 参数 `output`：输出解析结果。
- 参数 `options`：验证选项。
- 返回：全部通过时 true。
#### `Jwt::TryParse`（方法）

```cpp
static bool TryParse(const StringView& token, String& headerJson, String& payloadJson, Collections::List<Byte>& signature)
```

把紧凑 JWT 拆段并 base64url 解码（不校验签名）。

- 参数 `token`：JWT 文本。
- 参数 `headerJson`：输出头部 JSON。
- 参数 `payloadJson`：输出负载 JSON。
- 参数 `signature`：输出签名字节。
- 返回：段数 / 解码 / JSON 合法时 true。
#### `Jwt::BuildSigningInput`（方法）

```cpp
static String BuildSigningInput(const StringView& headerJson, const StringView& payloadJson)
```

把 header/payload JSON 组装成（未签名的）两段文本。

- 参数 `headerJson`：头部 JSON。
- 参数 `payloadJson`：负载 JSON。
- 返回："header64.payload64"。
## ASL/Net/Security/SslStream.h

#### `TlsException`（类型）

```cpp
class TlsException : public Runtime::SystemException {
```

类型 `TlsException`：职责与用法见下列公开成员。

#### `TlsException::TlsException`（方法）

```cpp
TlsException() noexcept : Runtime::SystemException(String("TLS error"))
```

提供 `TlsException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TlsException::TlsException`（方法）

```cpp
explicit TlsException(String text) noexcept : Runtime::SystemException(std::move(text))
```

提供 `TlsException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AppendUInt16`（方法）

```cpp
inline void AppendUInt16(Collections::List<Byte>& output, UInt32 value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `output`：输出缓冲；成功时被写入结果。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AppendUInt24`（方法）

```cpp
inline void AppendUInt24(Collections::List<Byte>& output, UInt32 value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `output`：输出缓冲；成功时被写入结果。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AppendUInt32`（方法）

```cpp
inline void AppendUInt32(Collections::List<Byte>& output, UInt32 value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `output`：输出缓冲；成功时被写入结果。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadUInt16`（方法）

```cpp
inline UInt32 ReadUInt16(const Byte* data) noexcept
```

执行 `ReadUInt16` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadUInt24`（方法）

```cpp
inline UInt32 ReadUInt24(const Byte* data) noexcept
```

执行 `ReadUInt24` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadUInt32`（方法）

```cpp
inline UInt32 ReadUInt32(const Byte* data) noexcept
```

执行 `ReadUInt32` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HmacSha256`（方法）

```cpp
inline Collections::List<Byte> HmacSha256(const Collections::List<Byte>& key, const Collections::List<Byte>& data)
```

函数 `HmacSha256`：按参数完成对应操作。

- 参数 `key`：输入参数 `key`。
- 参数 `data`：输入参数 `data`。
- 返回：操作结果。
#### `Prf`（方法）

```cpp
inline Collections::List<Byte> Prf(const Collections::List<Byte>& secret, const char* label, const Collections::List<Byte>& seed, SizeType length)
```

TLS 1.2 PRF（P_SHA256）

#### `Sha256Of`（方法）

```cpp
inline Collections::List<Byte> Sha256Of(const Collections::List<Byte>& data)
```

执行 `Sha256Of` 定义的操作；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RandomBytes`（方法）

```cpp
inline Collections::List<Byte> RandomBytes(SizeType count)
```

执行 `RandomBytes` 定义的操作；具体语义见实现。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SslStream`（类型）

```cpp
class SslStream {
```

类型 `SslStream`：职责与用法见下列公开成员。

#### `SslStream::SslStream`（方法）

```cpp
explicit SslStream(IO::Stream& innerStream, bool leaveOpen = false) : inner(innerStream) , leaveOpenStream(leaveOpen)
```

提供 `SslStream` 相关的功能；具体语义见实现。

- 参数 `innerStream`：其类型与用途由方法签名决定。
- 参数 `leaveOpen`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SslStream::~SslStream`（方法）

```cpp
~SslStream()
```

提供 `~SslStream` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SslStream::SslStream`（方法）

```cpp
SslStream(const SslStream&)
```

构造 `SslStream`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const SslStream&`。
#### `SslStream::operator`（方法）

```cpp
SslStream& operator=(const SslStream&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `SslStream::AuthenticateAsClient`（方法）

```cpp
void AuthenticateAsClient(const String& targetHost)
```

提供 `AuthenticateAsClient` 相关的功能；具体语义见实现。

- 参数 `targetHost`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SslStream::AuthenticateAsServer`（方法）

```cpp
void AuthenticateAsServer( const ASL::Security::Cryptography::X509Certificates::X509Certificate2& certificate, const ASL::Cryptography::RsaPrivateKey& privateKey)
```

函数 `AuthenticateAsServer`：按参数完成对应操作。

- 参数 `certificate`：输入参数 `certificate`。
- 参数 `privateKey`：输入参数 `privateKey`。
- 返回：操作结果。
#### `SslStream::IsAuthenticated`（方法）

```cpp
bool IsAuthenticated() const noexcept
```

判断 `IsAuthenticated` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SslStream::IsEncrypted`（方法）

```cpp
bool IsEncrypted() const noexcept
```

判断 `IsEncrypted` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SslStream::NegotiatedProtocol`（方法）

```cpp
String NegotiatedProtocol() const
```

提供 `NegotiatedProtocol` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SslStream::NegotiatedCipherSuite`（方法）

```cpp
String NegotiatedCipherSuite() const
```

提供 `NegotiatedCipherSuite` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SslStream::RemoteCertificate`（方法）

```cpp
const ASL::Security::Cryptography::X509Certificates::X509Certificate2& RemoteCertificate() const noexcept
```

提供 `RemoteCertificate` 相关的功能；具体语义见实现。

#### `SslStream::Write`（方法）

```cpp
Int64 Write(const void* buffer, SizeType length)
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `buffer`：目标缓冲区。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SslStream::Read`（方法）

```cpp
Int64 Read(void* buffer, SizeType capacity)
```

执行 `Read` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `buffer`：目标缓冲区。
- 参数 `capacity`：容量上限。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SslStream::ReadAtLeast`（方法）

```cpp
SizeType ReadAtLeast(void* buffer, SizeType minimum, SizeType capacity)
```

执行 `ReadAtLeast` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `buffer`：目标缓冲区。
- 参数 `minimum`：其类型与用途由方法签名决定。
- 参数 `capacity`：容量上限。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SslStream::Flush`（方法）

```cpp
void Flush()
```

提供 `Flush` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SslStream::Close`（方法）

```cpp
void Close()
```

执行 `Close` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Net/Security/Tls13Client.h

#### `Tls13Exception`（类型）

```cpp
class Tls13Exception : public Runtime::SystemException {
```

类型 `Tls13Exception`：职责与用法见下列公开成员。

#### `Tls13Exception::Tls13Exception`（方法）

```cpp
Tls13Exception() noexcept : Runtime::SystemException(String("TLS 1.3 error"))
```

提供 `Tls13Exception` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tls13Exception::Tls13Exception`（方法）

```cpp
explicit Tls13Exception(String text) noexcept : Runtime::SystemException(std::move(text))
```

提供 `Tls13Exception` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tls13Exception::Tls13Exception`（方法）

```cpp
Tls13Exception(String text, Int32 alertCode) noexcept : Runtime::SystemException(std::move(text)) , alert(alertCode)
```

提供 `Tls13Exception` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `alertCode`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tls13Exception::AlertCode`（方法）

```cpp
Int32 AlertCode() const noexcept
```

收到的告警码（0 表示不是由对端告警触发的）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tls13Exception::SetAlertCode`（方法）

```cpp
void SetAlertCode(Int32 value) noexcept
```

设置 `SetAlertCode` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tls13Client`（类型）

```cpp
class Tls13Client {
```

类型 `Tls13Client`：职责与用法见下列公开成员。

#### `Tls13Client::CipherAes128GcmSha256`（字段）

```cpp
static constexpr UInt16 CipherAes128GcmSha256 = 0x1301
```

保存 `CipherAes128GcmSha256` 的状态；类型与取值范围见声明。

#### `Tls13Client::GroupX25519`（字段）

```cpp
static constexpr UInt16 GroupX25519 = 0x001D
```

保存 `GroupX25519` 的状态；类型与取值范围见声明。

#### `Tls13Client::SchemeRsaPssRsaeSha256`（字段）

```cpp
static constexpr UInt16 SchemeRsaPssRsaeSha256 = 0x0804
```

保存 `SchemeRsaPssRsaeSha256` 的状态；类型与取值范围见声明。

#### `Tls13Client::ContentChangeCipherSpec`（字段）

```cpp
static constexpr Byte ContentChangeCipherSpec = 20
```

保存 `ContentChangeCipherSpec` 的状态；类型与取值范围见声明。

#### `Tls13Client::ContentAlert`（字段）

```cpp
static constexpr Byte ContentAlert = 21
```

保存 `ContentAlert` 的状态；类型与取值范围见声明。

#### `Tls13Client::ContentHandshake`（字段）

```cpp
static constexpr Byte ContentHandshake = 22
```

保存 `ContentHandshake` 的状态；类型与取值范围见声明。

#### `Tls13Client::ContentApplicationData`（字段）

```cpp
static constexpr Byte ContentApplicationData = 23
```

保存 `ContentApplicationData` 的状态；类型与取值范围见声明。

#### `Tls13Client::HandshakeClientHello`（字段）

```cpp
static constexpr Byte HandshakeClientHello = 1
```

保存 `HandshakeClientHello` 的状态；类型与取值范围见声明。

#### `Tls13Client::HandshakeServerHello`（字段）

```cpp
static constexpr Byte HandshakeServerHello = 2
```

保存 `HandshakeServerHello` 的状态；类型与取值范围见声明。

#### `Tls13Client::HandshakeNewSessionTicket`（字段）

```cpp
static constexpr Byte HandshakeNewSessionTicket = 4
```

保存 `HandshakeNewSessionTicket` 的状态；类型与取值范围见声明。

#### `Tls13Client::HandshakeEncryptedExtensions`（字段）

```cpp
static constexpr Byte HandshakeEncryptedExtensions = 8
```

保存 `HandshakeEncryptedExtensions` 的状态；类型与取值范围见声明。

#### `Tls13Client::HandshakeCertificate`（字段）

```cpp
static constexpr Byte HandshakeCertificate = 11
```

保存 `HandshakeCertificate` 的状态；类型与取值范围见声明。

#### `Tls13Client::HandshakeCertificateVerify`（字段）

```cpp
static constexpr Byte HandshakeCertificateVerify = 15
```

保存 `HandshakeCertificateVerify` 的状态；类型与取值范围见声明。

#### `Tls13Client::HandshakeFinished`（字段）

```cpp
static constexpr Byte HandshakeFinished = 20
```

保存 `HandshakeFinished` 的状态；类型与取值范围见声明。

#### `Tls13Client::HandshakeKeyUpdate`（字段）

```cpp
static constexpr Byte HandshakeKeyUpdate = 24
```

保存 `HandshakeKeyUpdate` 的状态；类型与取值范围见声明。

#### `Tls13Client::TagSize`（字段）

```cpp
static constexpr SizeType TagSize = 16
```

保存 `TagSize` 的状态；类型与取值范围见声明。

#### `Tls13Client::Tls13Client`（方法）

```cpp
explicit Tls13Client(IO::Stream& transportStream, bool leaveOpenTransport = false) : transport(transportStream) , leaveOpen(leaveOpenTransport) , tlsVersionText(String("TLS 1.3"))
```

提供 `Tls13Client` 相关的功能；具体语义见实现。

- 参数 `transportStream`：其类型与用途由方法签名决定。
- 参数 `leaveOpenTransport`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tls13Client::~Tls13Client`（方法）

```cpp
~Tls13Client()
```

提供 `~Tls13Client` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tls13Client::Tls13Client`（方法）

```cpp
Tls13Client(const Tls13Client&)
```

构造 `Tls13Client`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Tls13Client&`。
#### `Tls13Client::operator`（方法）

```cpp
Tls13Client& operator=(const Tls13Client&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Tls13Client::IsAuthenticated`（方法）

```cpp
bool IsAuthenticated() const noexcept
```

判断 `IsAuthenticated` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Tls13Client::NegotiatedTlsVersion`（方法）

```cpp
const String& NegotiatedTlsVersion() const noexcept
```

提供 `NegotiatedTlsVersion` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tls13Client::NegotiatedCipherSuite`（方法）

```cpp
UInt16 NegotiatedCipherSuite() const noexcept
```

提供 `NegotiatedCipherSuite` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tls13Client::ApplicationProtocol`（方法）

```cpp
const String& ApplicationProtocol() const noexcept
```

提供 `ApplicationProtocol` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tls13Client::ServerCertificateDer`（方法）

```cpp
const Collections::List<Byte>& ServerCertificateDer() const noexcept
```

提供 `ServerCertificateDer` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tls13Client::ServerCertificate`（方法）

```cpp
const ASL::Security::Cryptography::X509Certificates::X509Certificate2& ServerCertificate() const noexcept
```

提供 `ServerCertificate` 相关的功能；具体语义见实现。

#### `Tls13Client::AuthenticateAsClient`（方法）

```cpp
void AuthenticateAsClient(const String& targetHost)
```

提供 `AuthenticateAsClient` 相关的功能；具体语义见实现。

- 参数 `targetHost`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tls13Client::Read`（方法）

```cpp
Int64 Read(void* buffer, SizeType capacity)
```

执行 `Read` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `buffer`：目标缓冲区。
- 参数 `capacity`：容量上限。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tls13Client::Write`（方法）

```cpp
void Write(const void* data, SizeType length)
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tls13Client::Flush`（方法）

```cpp
void Flush()
```

提供 `Flush` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tls13Client::Shutdown`（方法）

```cpp
void Shutdown()
```

提供 `Shutdown` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Net/Sockets/Sockets.h

#### `ASL::Network::IPAddress`（别名）

```cpp
using ASL::Network::IPAddress
```

别名 `ASL::Network::IPAddress`：等价于声明中的目标类型。

#### `ASL::Network::IPEndPoint`（别名）

```cpp
using ASL::Network::IPEndPoint
```

别名 `ASL::Network::IPEndPoint`：等价于声明中的目标类型。

#### `ASL::Network::AddressFamily`（别名）

```cpp
using ASL::Network::AddressFamily
```

别名 `ASL::Network::AddressFamily`：等价于声明中的目标类型。

#### `ASL::Network::IoStatus`（别名）

```cpp
using ASL::Network::IoStatus
```

别名 `ASL::Network::IoStatus`：等价于声明中的目标类型。

#### `ASL::Network::IPEndPoint`（别名）

```cpp
using ASL::Network::IPEndPoint
```

别名 `ASL::Network::IPEndPoint`：等价于声明中的目标类型。

#### `ASL::Network::Socket`（别名）

```cpp
using ASL::Network::Socket
```

别名 `ASL::Network::Socket`：等价于声明中的目标类型。

#### `ASL::Network::SocketError`（别名）

```cpp
using ASL::Network::SocketError
```

别名 `ASL::Network::SocketError`：等价于声明中的目标类型。

#### `ASL::Network::SocketShutdown`（别名）

```cpp
using ASL::Network::SocketShutdown
```

别名 `ASL::Network::SocketShutdown`：等价于声明中的目标类型。

#### `ASL::Network::SocketType`（别名）

```cpp
using ASL::Network::SocketType
```

别名 `ASL::Network::SocketType`：等价于声明中的目标类型。

#### `ASL::Network::TcpClient`（别名）

```cpp
using ASL::Network::TcpClient
```

别名 `ASL::Network::TcpClient`：等价于声明中的目标类型。

#### `ASL::Network::TcpListener`（别名）

```cpp
using ASL::Network::TcpListener
```

别名 `ASL::Network::TcpListener`：等价于声明中的目标类型。

#### `ASL::Network::UdpSocket`（别名）

```cpp
using ASL::Network::UdpSocket
```

别名 `ASL::Network::UdpSocket`：等价于声明中的目标类型。

#### `SocketException`（类型）

```cpp
class SocketException : public Runtime::Exception {
```

类型 `SocketException`：职责与用法见下列公开成员。

#### `SocketException::SocketException`（方法）

```cpp
explicit SocketException(SocketError code) : Runtime::Exception(BuildMessage(code)) , errorCode(code)
```

提供 `SocketException` 相关的功能；具体语义见实现。

- 参数 `code`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SocketException::ErrorCode`（方法）

```cpp
SocketError ErrorCode() const noexcept
```

输出 `ErrorCode` 对应的日志级别消息。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NetworkStream`（类型）

```cpp
class NetworkStream final : public IO::Stream {
```

类型 `NetworkStream`：职责与用法见下列公开成员。

#### `NetworkStream::NetworkStream`（方法）

```cpp
explicit NetworkStream(Socket& connectedSocket, bool owns = false) noexcept : socket(&connectedSocket) , ownsSocket(owns)
```

传入一个已连接（或已绑定）的 Socket；ownsSocket 为 true 时析构会关闭它

- 参数 `connectedSocket`：其类型与用途由方法签名决定。
- 参数 `owns`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NetworkStream::~NetworkStream`（方法）

```cpp
~NetworkStream() override
```

提供 `~NetworkStream` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NetworkStream::NetworkStream`（方法）

```cpp
NetworkStream(const NetworkStream&)
```

构造 `NetworkStream`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const NetworkStream&`。
#### `NetworkStream::operator`（方法）

```cpp
NetworkStream& operator=(const NetworkStream&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `NetworkStream::CanRead`（方法）

```cpp
bool CanRead() const noexcept override
```

判断当前对象能否执行 `CanRead` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `NetworkStream::CanWrite`（方法）

```cpp
bool CanWrite() const noexcept override
```

判断当前对象能否执行 `CanWrite` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `NetworkStream::CanSeek`（方法）

```cpp
bool CanSeek() const noexcept override
```

判断当前对象能否执行 `CanSeek` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `NetworkStream::CanTimeout`（方法）

```cpp
bool CanTimeout() const noexcept override
```

判断当前对象能否执行 `CanTimeout` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `NetworkStream::Position`（方法）

```cpp
Int64 Position() const override
```

提供 `Position` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NetworkStream::SetPosition`（方法）

```cpp
bool SetPosition(Int64 /*position*/) override
```

函数 `SetPosition`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Int64 position`。
- 返回：操作结果。
#### `NetworkStream::Length`（方法）

```cpp
Int64 Length() const override
```

返回 `Length` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `NetworkStream::Read`（方法）

```cpp
Int64 Read(void* buffer, SizeType capacity) override
```

执行 `Read` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `buffer`：目标缓冲区。
- 参数 `capacity`：容量上限。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NetworkStream::Write`（方法）

```cpp
Int64 Write(const void* buffer, SizeType length) override
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `buffer`：目标缓冲区。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NetworkStream::Flush`（方法）

```cpp
bool Flush() override
```

提供 `Flush` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NetworkStream::Seek`（方法）

```cpp
Int64 Seek(Int64 /*offset*/, int /*origin*/) override
```

函数 `Seek`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Int64 offset`。
- 参数 `arg2`：输入参数 `int origin`。
- 返回：操作结果。
#### `NetworkStream::GetSocket`（方法）

```cpp
Socket& GetSocket() noexcept
```

获取 `GetSocket` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `NetworkStream::GetSocket`（方法）

```cpp
const Socket& GetSocket() const noexcept
```

获取 `GetSocket` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `NetworkStream::SetReadTimeout`（方法）

```cpp
void SetReadTimeout(Int32 milliseconds) noexcept
```

设置 `SetReadTimeout` 对应的值；校验与副作用见实现。

- 参数 `milliseconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NetworkStream::SetWriteTimeout`（方法）

```cpp
void SetWriteTimeout(Int32 milliseconds) noexcept
```

设置 `SetWriteTimeout` 对应的值；校验与副作用见实现。

- 参数 `milliseconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NetworkStream::ShutdownSend`（方法）

```cpp
void ShutdownSend() noexcept
```

关闭写端（对端会读到 EOF），继续读仍然可用

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NetworkStream::ReadExact`（方法）

```cpp
bool ReadExact(void* buffer, SizeType length)
```

直接读满 length 字节（解析定长协议头时更方便）

- 参数 `buffer`：目标缓冲区。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UdpClient`（类型）

```cpp
class UdpClient {
```

类型 `UdpClient`：职责与用法见下列公开成员。

#### `UdpClient::UdpClient`（方法）

```cpp
UdpClient() noexcept
```

提供 `UdpClient` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UdpClient::UdpClient`（方法）

```cpp
explicit UdpClient(Int32 localPort)
```

绑定本地端口（0 表示由系统分配）

- 参数 `localPort`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UdpClient::UdpClient`（方法）

```cpp
UdpClient(const UdpClient&)
```

构造 `UdpClient`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const UdpClient&`。
#### `UdpClient::operator`（方法）

```cpp
UdpClient& operator=(const UdpClient&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `UdpClient::Bind`（方法）

```cpp
SocketError Bind(Int32 localPort)
```

提供 `Bind` 相关的功能；具体语义见实现。

- 参数 `localPort`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UdpClient::Bind`（方法）

```cpp
SocketError Bind(const IPEndPoint& localEndPoint)
```

提供 `Bind` 相关的功能；具体语义见实现。

- 参数 `localEndPoint`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UdpClient::IsOpen`（方法）

```cpp
bool IsOpen() const noexcept
```

判断 `IsOpen` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `UdpClient::Close`（方法）

```cpp
void Close() noexcept
```

执行 `Close` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UdpClient::Send`（方法）

```cpp
IoStatus Send(const void* data, SizeType length, const IPEndPoint& destination) const noexcept
```

发送一个数据报

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `destination`：目标对象或目标缓冲区。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UdpClient::Receive`（方法）

```cpp
IoStatus Receive(void* buffer, SizeType capacity, IPEndPoint& sender) const noexcept
```

接收一个数据报；sender 回填来源地址

- 参数 `buffer`：目标缓冲区。
- 参数 `capacity`：容量上限。
- 参数 `sender`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UdpClient::LocalEndPoint`（方法）

```cpp
IPEndPoint LocalEndPoint() const noexcept
```

提供 `LocalEndPoint` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UdpClient::SetReceiveTimeout`（方法）

```cpp
void SetReceiveTimeout(Int32 milliseconds) noexcept
```

设置 `SetReceiveTimeout` 对应的值；校验与副作用见实现。

- 参数 `milliseconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UdpClient::GetSocket`（方法）

```cpp
UdpSocket& GetSocket() noexcept
```

获取 `GetSocket` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `UdpClient::GetSocket`（方法）

```cpp
const UdpSocket& GetSocket() const noexcept
```

获取 `GetSocket` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
## ASL/Net/WebSockets/WebSockets.h

#### `WebSocketMessageType`（类型）

```cpp
enum class WebSocketMessageType : UInt8 {
```

与 System.Net.WebSockets.WebSocketMessageType 对应

#### `Text`（枚举值）

```cpp
Text = 0
```

枚举值 `Text`。

#### `Binary`（枚举值）

```cpp
Binary = 1
```

枚举值 `Binary`。

#### `Close`（枚举值）

```cpp
Close = 2
```

枚举值 `Close`。

#### `WebSocketState`（类型）

```cpp
enum class WebSocketState : UInt8 {
```

与 System.Net.WebSockets.WebSocketState 对应

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `Connecting`（枚举值）

```cpp
Connecting = 1
```

枚举值 `Connecting`。

#### `Open`（枚举值）

```cpp
Open = 2
```

枚举值 `Open`。

#### `CloseSent`（枚举值）

```cpp
CloseSent = 3
```

枚举值 `CloseSent`。

#### `CloseReceived`（枚举值）

```cpp
CloseReceived = 4
```

枚举值 `CloseReceived`。

#### `Closed`（枚举值）

```cpp
Closed = 5
```

枚举值 `Closed`。

#### `Aborted`（枚举值）

```cpp
Aborted = 6
```

枚举值 `Aborted`。

#### `WebSocketCloseStatus`（类型）

```cpp
enum class WebSocketCloseStatus : UInt16 {
```

与 System.Net.WebSockets.WebSocketCloseStatus 对应（数值即 RFC 6455 状态码）

#### `NormalClosure`（枚举值）

```cpp
NormalClosure = 1000
```

枚举值 `NormalClosure`。

#### `EndpointUnavailable`（枚举值）

```cpp
EndpointUnavailable = 1001
```

枚举值 `EndpointUnavailable`。

#### `ProtocolError`（枚举值）

```cpp
ProtocolError = 1002
```

枚举值 `ProtocolError`。

#### `InvalidMessageType`（枚举值）

```cpp
InvalidMessageType = 1003
```

枚举值 `InvalidMessageType`。

#### `InvalidPayloadData`（枚举值）

```cpp
InvalidPayloadData = 1007
```

枚举值 `InvalidPayloadData`。

#### `PolicyViolation`（枚举值）

```cpp
PolicyViolation = 1008
```

枚举值 `PolicyViolation`。

#### `MessageTooBig`（枚举值）

```cpp
MessageTooBig = 1009
```

枚举值 `MessageTooBig`。

#### `MandatoryExtension`（枚举值）

```cpp
MandatoryExtension = 1010
```

枚举值 `MandatoryExtension`。

#### `InternalServerError`（枚举值）

```cpp
InternalServerError = 1011
```

枚举值 `InternalServerError`。

#### `WebSocketReceiveResult`（类型）

```cpp
struct WebSocketReceiveResult {
```

与 System.Net.WebSockets.WebSocketReceiveResult 对应

#### `WebSocketReceiveResult::MessageType`（字段）

```cpp
WebSocketMessageType MessageType
```

保存 `MessageType` 的状态；类型与取值范围见声明。

#### `WebSocketReceiveResult::Count`（字段）

```cpp
SizeType Count
```

保存 `Count` 的状态；类型与取值范围见声明。

#### `WebSocketReceiveResult::EndOfMessage`（字段）

```cpp
bool EndOfMessage
```

保存 `EndOfMessage` 的状态；类型与取值范围见声明。

#### `WebSocketReceiveResult::WebSocketReceiveResult`（方法）

```cpp
WebSocketReceiveResult() noexcept : MessageType(WebSocketMessageType::Text) , Count(0) , EndOfMessage(false)
```

提供 `WebSocketReceiveResult` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WebSocketReceiveResult::WebSocketReceiveResult`（方法）

```cpp
WebSocketReceiveResult(WebSocketMessageType type, SizeType count, bool endOfMessage) noexcept : MessageType(type) , Count(count) , EndOfMessage(endOfMessage)
```

提供 `WebSocketReceiveResult` 相关的功能；具体语义见实现。

- 参数 `type`：类型标识。
- 参数 `count`：元素个数。
- 参数 `endOfMessage`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClientWebSocket`（类型）

```cpp
class ClientWebSocket {
```

类型 `ClientWebSocket`：职责与用法见下列公开成员。

#### `ClientWebSocket::ClientWebSocket`（方法）

```cpp
ClientWebSocket() : state(WebSocketState::None) , closeStatus(WebSocketCloseStatus::NormalClosure) , hasCloseStatus(false) , fragmentType(WebSocketMessageType::Text)
```

提供 `ClientWebSocket` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClientWebSocket::~ClientWebSocket`（方法）

```cpp
~ClientWebSocket()
```

提供 `~ClientWebSocket` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClientWebSocket::ClientWebSocket`（方法）

```cpp
ClientWebSocket(const ClientWebSocket&)
```

构造 `ClientWebSocket`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ClientWebSocket&`。
#### `ClientWebSocket::operator`（方法）

```cpp
ClientWebSocket& operator=(const ClientWebSocket&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ClientWebSocket::State`（方法）

```cpp
WebSocketState State() const noexcept
```

提供 `State` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClientWebSocket::SubProtocol`（方法）

```cpp
const String& SubProtocol() const noexcept
```

提供 `SubProtocol` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClientWebSocket::CloseStatusDescription`（方法）

```cpp
const String& CloseStatusDescription() const noexcept
```

执行 `CloseStatusDescription` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClientWebSocket::HasCloseStatus`（方法）

```cpp
bool HasCloseStatus() const noexcept
```

判断当前对象是否具有 `HasCloseStatus` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ClientWebSocket::CloseStatus`（方法）

```cpp
WebSocketCloseStatus CloseStatus() const noexcept
```

执行 `CloseStatus` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClientWebSocket::Connect`（方法）

```cpp
bool Connect(const String& url)
```

连接 ws://host[:port][/path]（对应 ClientWebSocket.ConnectAsync(Uri, ...)）

- 参数 `url`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClientWebSocket::Connect`（方法）

```cpp
bool Connect(const String& host, UInt16 port, const String& path)
```

提供 `Connect` 相关的功能；具体语义见实现。

- 参数 `host`：其类型与用途由方法签名决定。
- 参数 `port`：其类型与用途由方法签名决定。
- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClientWebSocket::Send`（方法）

```cpp
bool Send(const void* data, SizeType length, WebSocketMessageType type, bool endOfMessage = true)
```

函数 `Send`：按参数完成对应操作。

- 参数 `data`：输入参数 `data`。
- 参数 `length`：输入参数 `length`。
- 参数 `type`：输入参数 `type`。
- 参数 `endOfMessage`：输入参数 `endOfMessage`。
- 返回：操作结果。
#### `ClientWebSocket::SendText`（方法）

```cpp
bool SendText(const String& text)
```

提供 `SendText` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClientWebSocket::SendBinary`（方法）

```cpp
bool SendBinary(const Collections::List<Byte>& payload)
```

提供 `SendBinary` 相关的功能；具体语义见实现。

- 参数 `payload`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClientWebSocket::Receive`（方法）

```cpp
bool Receive(Collections::List<Byte>& message, WebSocketMessageType& type)
```

收一条完整逻辑消息（内部自动拼接分片、自动回 pong）

- 参数 `message`：其类型与用途由方法签名决定。
- 参数 `type`：类型标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClientWebSocket::ReceiveText`（方法）

```cpp
bool ReceiveText(String& text)
```

收一条文本消息

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClientWebSocket::Close`（方法）

```cpp
void Close(WebSocketCloseStatus status = WebSocketCloseStatus::NormalClosure, const String& description = String())
```

函数 `Close`：按参数完成对应操作。

- 参数 `status`：输入参数 `status`。
- 参数 `description`：输入参数 `description`。
- 返回：操作结果。
#### `ClientWebSocket::Abort`（方法）

```cpp
void Abort()
```

对应 ClientWebSocket.Abort：立刻断开，不发关闭帧

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClientWebSocket::UnderlyingSocket`（方法）

```cpp
Network::Socket& UnderlyingSocket() noexcept
```

提供 `UnderlyingSocket` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## Extension/Net/HttpRouteTable.h

#### `HttpRouteStatus`（类型）

```cpp
enum class HttpRouteStatus : UInt8 {
```

HTTP 路由匹配状态。

#### `Ok`（枚举值）

```cpp
Ok
```

命中路由。

#### `NotFound`（枚举值）

```cpp
NotFound
```

路径没有任何方法注册。

#### `MethodNotAllowed`（枚举值）

```cpp
MethodNotAllowed
```

路径存在但请求方法不允许（应回 405 并带 Allow 头）。

#### `HttpRouteTable`（类型）

```cpp
class HttpRouteTable final {
```

按方法分表的 HTTP 路由表。

- 类型参数 `TValue`：路由绑定的值类型（需可默认构造与拷贝）。
#### `HttpRouteTable::HttpRouteTable`（方法）

```cpp
HttpRouteTable()
```

构造空路由表。

#### `HttpRouteTable::Add`（方法）

```cpp
bool Add(const HttpMethod& method, const String& pattern, const TValue& value)
```

注册一条指定方法的路由。

- 参数 `method`：HTTP 方法。
- 参数 `pattern`：glob 模式或路径模板。
- 参数 `value`：绑定的值。
- 返回：成功时 true；重复模式或非法模板返回 false。
#### `HttpRouteTable::AddAny`（方法）

```cpp
bool AddAny(const String& pattern, const TValue& value)
```

注册一条匹配任意方法的路由。

- 参数 `pattern`：glob 模式或路径模板。
- 参数 `value`：绑定的值。
- 返回：成功时 true。
#### `HttpRouteTable::Remove`（方法）

```cpp
bool Remove(const HttpMethod& method, const String& pattern)
```

删除一条路由。

- 参数 `method`：HTTP 方法。
- 参数 `pattern`：模式串。
- 返回：存在并删除时 true。
#### `HttpRouteTable::Clear`（方法）

```cpp
void Clear()
```

清空全部路由。

#### `HttpRouteTable::Count`（方法）

```cpp
SizeType Count() const
```

所有方法表的路由总数。

- 返回：路由数。
#### `HttpRouteTable::MethodCount`（方法）

```cpp
SizeType MethodCount() const noexcept
```

已注册的方法表数量（含 "*"）。

- 返回：方法数。
#### `HttpRouteTable::TryMatch`（方法）

```cpp
bool TryMatch( const HttpMethod& method, const String& path, TValue& value, String& matchedPattern, Collections::List<String>& allowedMethods, HttpRouteStatus& status, Collections::Dictionary<String, String>* parameters = nullptr) const
```

按方法与路径匹配路由。

- 参数 `method`：请求方法。
- 参数 `path`：请求路径（可带 query）。
- 参数 `value`：输出：命中路由绑定的值。
- 参数 `matchedPattern`：输出：命中的模式串。
- 参数 `allowedMethods`：输出：405 时该路径允许的方法名。
- 参数 `status`：输出：匹配状态。
- 参数 `parameters`：可选输出：模板路由抽出的参数。
- 返回：命中时 true。
#### `HttpRouteTable::TryMatch`（方法）

```cpp
bool TryMatch(const HttpMethod& method, const String& path, TValue& value, HttpRouteStatus& status) const
```

简化版匹配（不取参数与 Allow 列表）。

- 参数 `method`：请求方法。
- 参数 `path`：请求路径。
- 参数 `value`：输出：命中路由绑定的值。
- 参数 `status`：输出：匹配状态。
- 返回：命中时 true。
## Extension/Net/PathRouteTable.h

#### `PathRouteMatch`（类型）

```cpp
struct PathRouteMatch {
```

一条路由命中结果。

- 类型参数 `TValue`：路由绑定的值类型。
#### `PathRouteMatch::Pattern`（字段）

```cpp
String Pattern
```

命中的模式串。

#### `PathRouteTable`（类型）

```cpp
class PathRouteTable final {
```

按 specificity 排序的多模式路径路由表。

- 类型参数 `TValue`：路由绑定的值类型（需可拷贝）。
#### `PathRouteTable::PathRouteTable`（方法）

```cpp
explicit PathRouteTable(bool ignoreCase = false) : ignoreCase_(ignoreCase)
```

构造路由表。

- 参数 `ignoreCase`：glob 匹配是否忽略 ASCII 大小写。
#### `PathRouteTable::Add`（方法）

```cpp
bool Add(const String& pattern, const TValue& value)
```

注册一条路由。

- 参数 `pattern`：glob 模式或路径模板。
- 参数 `value`：绑定的值。
- 返回：成功时 true；重复模式或非法模板返回 false。
#### `PathRouteTable::Remove`（方法）

```cpp
bool Remove(const String& pattern)
```

删除一条路由。

- 参数 `pattern`：模式串。
- 返回：存在并删除时 true。
#### `PathRouteTable::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部路由。

#### `PathRouteTable::SetIndexEnabled`（方法）

```cpp
void SetIndexEnabled(bool enabled)
```

开关字面首段索引（关闭后退化为全表扫描）。

- 参数 `enabled`：是否启用。
#### `PathRouteTable::IsIndexEnabled`（方法）

```cpp
bool IsIndexEnabled() const noexcept
```

索引是否启用。

- 返回：启用时 true。
#### `PathRouteTable::IndexSize`（方法）

```cpp
SizeType IndexSize() const noexcept
```

索引中的字面首段桶数。

- 返回：桶数。
#### `PathRouteTable::Count`（方法）

```cpp
SizeType Count() const noexcept
```

已注册路由数。

- 返回：路由数。
#### `PathRouteTable::Patterns`（方法）

```cpp
Collections::List<String> Patterns() const
```

按优先级列出全部模式。

- 返回：模式列表。
#### `PathRouteTable::SpecificityOf`（方法）

```cpp
static Int32 SpecificityOf(const String& pattern)
```

查询模式的优先级分数（不注册）。

- 参数 `pattern`：模式串。
- 返回：分数。
#### `PathRouteTable::TryMatch`（方法）

```cpp
bool TryMatch(const String& path, TValue& value, String& matchedPattern, Collections::Dictionary<String, String>* parameters = nullptr) const
```

按优先级返回首个命中的路由。

- 参数 `path`：待匹配路径（可带 query）。
- 参数 `value`：输出：命中路由绑定的值。
- 参数 `matchedPattern`：输出：命中的模式串。
- 参数 `parameters`：可选输出：模板路由抽出的参数；失败时不清空。
- 返回：有命中时 true。
#### `PathRouteTable::MatchAll`（方法）

```cpp
Collections::List<PathRouteMatch<TValue>> MatchAll(const String& path) const
```

返回全部命中路由（按优先级）。

- 参数 `path`：待匹配路径（可带 query）。
- 返回：命中列表。
## Extension/Net/QueryString.h

#### `QueryString`（类型）

```cpp
class QueryString final {
```

URI 查询串（保序、允许重复键）。

#### `QueryString::QueryString`（方法）

```cpp
QueryString()
```

构造空查询串。

#### `QueryString::Parse`（方法）

```cpp
static QueryString Parse(const String& query)
```

由查询串文本构造。

- 参数 `query`：查询串（可带前导 ?）。
- 返回：解析结果。
#### `QueryString::Decode`（方法）

```cpp
static String Decode(const String& text)
```

百分号解码（+ 视作空格，残缺转义按字面保留）。

- 参数 `text`：输入文本。
- 返回：解码结果。
#### `QueryString::Encode`（方法）

```cpp
static String Encode(const String& text)
```

百分号编码（RFC 3986 unreserved 集）。

- 参数 `text`：输入文本。
- 返回：编码结果。
#### `QueryString::Add`（方法）

```cpp
void Add(const String& key, const String& value)
```

追加一个键值对（不覆盖已有同名键）。

- 参数 `key`：键。
- 参数 `value`：值。
#### `QueryString::Set`（方法）

```cpp
void Set(const String& key, const String& value)
```

设置键：删除所有同名项后追加一项。

- 参数 `key`：键。
- 参数 `value`：值。
#### `QueryString::Remove`（方法）

```cpp
SizeType Remove(const String& key)
```

删除所有同名键。

- 参数 `key`：键。
- 返回：删除的条目数。
#### `QueryString::Count`（方法）

```cpp
SizeType Count() const noexcept
```

条目数（含重复键）。

- 返回：数量。
#### `QueryString::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：为空时 true。
#### `QueryString::Contains`（方法）

```cpp
bool Contains(const String& key) const
```

是否含有某键。

- 参数 `key`：键。
- 返回：存在时 true。
#### `QueryString::TryGet`（方法）

```cpp
bool TryGet(const String& key, String& value) const
```

取某键的第一个值。

- 参数 `key`：键。
- 参数 `value`：值输出。
- 返回：存在时 true。
#### `QueryString::GetAll`（方法）

```cpp
Collections::List<String> GetAll(const String& key) const
```

取某键的全部值。

- 参数 `key`：键。
- 返回：值列表。
#### `QueryString::Keys`（方法）

```cpp
Collections::List<String> Keys() const
```

按键首次出现顺序返回去重键列表。

- 返回：键列表。
#### `QueryString::ToString`（方法）

```cpp
String ToString() const
```

序列化为查询串（不含前导 ?）。

- 返回：编码后的查询串。
#### `QueryString::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有条目。

## Extension/Net/UriTemplate.h

#### `UriTemplate`（类型）

```cpp
class UriTemplate final {
```

URI 模板展开器（RFC 6570 Level 1/2 子集）。

#### `UriTemplate::UriTemplate`（方法）

```cpp
explicit UriTemplate(StringView templateText) : source_(templateText.Data(), templateText.Length())
```

保存模板原文。

- 参数 `templateText`：URI 模板。
#### `UriTemplate::Source`（方法）

```cpp
const String& Source() const noexcept
```

查询模板原文。

- 返回：模板文本。
#### `UriTemplate::TryExpand`（方法）

```cpp
bool TryExpand(const Collections::Dictionary<String, String>& variables, String& result, String& error) const
```

展开模板。

- 参数 `variables`：变量表。
- 参数 `result`：展开结果。
- 参数 `error`：语法错误描述。
- 返回：成功时 true。
#### `UriTemplate::TryExpand`（方法）

```cpp
static bool TryExpand(StringView templateText, const Collections::Dictionary<String, String>& variables, String& result, String& error)
```

直接展开一段模板文本（不需要构造对象）。

- 参数 `templateText`：URI 模板。
- 参数 `variables`：变量表。
- 参数 `result`：展开结果。
- 参数 `error`：语法错误描述。
- 返回：成功时 true。
## Extension/Net/Http/AuthenticationChallenges.h

#### `EqualsIgnoreCase`（方法）

```cpp
inline bool EqualsIgnoreCase(const String& left, const String& right) noexcept
```

忽略大小写比较两个字符串。

#### `AuthenticationChallenge`（类型）

```cpp
struct AuthenticationChallenge final {
```

一个 HTTP 认证挑战。

#### `AuthenticationChallenge::Scheme`（字段）

```cpp
String Scheme
```

认证方案，例如 Basic、Bearer 或 Digest。

#### `AuthenticationChallenge::Token68`（字段）

```cpp
String Token68
```

token68 内容；参数式挑战为空。

#### `AuthenticationChallenge::Parameters`（字段）

```cpp
Collections::List<Headers::NameValueHeaderValue> Parameters
```

auth-param 列表；值保留头部原始引号。

#### `AuthenticationChallenge::HasToken68`（方法）

```cpp
bool HasToken68() const noexcept
```

是否为 token68 形式。

#### `AuthenticationChallenge::HasParameters`（方法）

```cpp
bool HasParameters() const noexcept
```

是否包含认证参数。

#### `AuthenticationChallenge::Parameter`（方法）

```cpp
String Parameter(const String& name) const
```

按名称查找参数并去除外层引号。

- 参数 `name`：参数名（大小写不敏感）。
- 返回：找到时返回值，否则返回空串。
#### `AuthenticationChallenge::TryGetParameterRaw`（方法）

```cpp
bool TryGetParameterRaw(const String& name, String& value) const
```

按名称查找参数的原始值（保留引号与转义）。

- 参数 `name`：参数名（大小写不敏感）。
- 参数 `value`：找到时写入原始值。
- 返回：找到时为 true。
#### `EqualsIgnoreCase`（方法）

```cpp
inline bool EqualsIgnoreCase(const String& left, const String& right) noexcept
```

忽略大小写比较两个字符串（内部重载）。

#### `IsControl`（方法）

```cpp
inline bool IsControl(char value) noexcept
```

判断字符是否为 HTTP 控制字符。

#### `IsToken68Char`（方法）

```cpp
inline bool IsToken68Char(char value) noexcept
```

判断字符是否可用于 token68。

#### `IsOnlyTrailingPadding`（方法）

```cpp
inline bool IsOnlyTrailingPadding(const String& value) noexcept
```

判断字符串是否只有尾随填充（=）。

#### `ReadAuthParam`（方法）

```cpp
inline bool ReadAuthParam(const String& text, SizeType& pos, Headers::NameValueHeaderValue& result)
```

从认证参数文本中读取一个 name=value 片段。

#### `AuthenticationChallengeParser`（类型）

```cpp
class AuthenticationChallengeParser final {
```

认证挑战解析器。

#### `AuthenticationChallengeParser::TryParse`（方法）

```cpp
static bool TryParse( const String& value, Collections::List<AuthenticationChallenge>& result)
```

解析一个 WWW-Authenticate 或 Proxy-Authenticate 头值。

- 参数 `value`：完整头值，可包含多个 challenge。
- 参数 `result`：成功时替换为解析结果；失败时保持不变。
- 返回：语法有效时为 true。
#### `AuthenticationChallengeParser::TryParseHeaders`（方法）

```cpp
static bool TryParseHeaders( const HttpHeaders& headers, const String& headerName, Collections::List<AuthenticationChallenge>& result)
```

从头部集合中合并解析同名头部的全部值。

- 参数 `headers`：HTTP 头部集合。
- 参数 `headerName`：头名（大小写不敏感）。
- 参数 `result`：成功时替换为解析结果。
- 返回：找到且全部解析成功时为 true。
#### `AuthenticationChallengeParser::TryFindScheme`（方法）

```cpp
static bool TryFindScheme( const Collections::List<AuthenticationChallenge>& challenges, const String& scheme, AuthenticationChallenge& result)
```

按方案名称查找第一个 challenge。

- 参数 `challenges`：挑战列表。
- 参数 `scheme`：方案名（大小写不敏感）。
- 参数 `result`：找到时写入挑战。
- 返回：找到时为 true。
## Extension/Net/Http/LinkHeader.h

#### `LinkParameter`（类型）

```cpp
struct LinkParameter final {
```

Link 的一个参数（name=value）。

#### `LinkParameter::Name`（字段）

```cpp
String Name
```

参数名。

#### `LinkParameter::Value`（字段）

```cpp
String Value
```

参数值（引号已去掉）。

#### `LinkValue`（类型）

```cpp
struct LinkValue final {
```

一个 Link 值。

#### `LinkValue::Target`（字段）

```cpp
String Target
```

目标 URI（尖括号内的原文）。

#### `LinkValue::Parameters`（字段）

```cpp
Collections::List<LinkParameter> Parameters
```

参数列表（保留原始顺序，允许重名）。

#### `LinkValue::TryGetParameter`（方法）

```cpp
bool TryGetParameter(StringView name, String& value) const
```

按名字取第一个参数值（大小写不敏感）。

- 参数 `name`：参数名。
- 参数 `value`：输出值。
- 返回：存在时 true。
#### `LinkValue::HasRelation`（方法）

```cpp
bool HasRelation(StringView relation) const
```

判断 rel 参数是否包含某个关系（空格分隔的多个值都算）。

- 参数 `relation`：关系名，如 next。
- 返回：包含时 true。
#### `LinkHeader`（类型）

```cpp
class LinkHeader final {
```

Link 头解析与构建。

#### `LinkHeader::LinkHeader`（方法）

```cpp
LinkHeader()
```

构造空的 Link 头。

#### `LinkHeader::TryParse`（方法）

```cpp
static bool TryParse(StringView text, Collections::List<LinkValue>& links, String& error)
```

解析 Link 头（可含多个逗号分隔的值）。

- 参数 `text`：头部值。
- 参数 `links`：输出列表（解析前清空）。
- 参数 `error`：失败原因。
- 返回：成功时 true。
#### `LinkHeader::Build`（方法）

```cpp
static String Build(const Collections::List<LinkValue>& links)
```

构建 Link 头文本。

- 参数 `links`：Link 列表。
- 返回：头部值；多个 link 用 ", " 分隔。