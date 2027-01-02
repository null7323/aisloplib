# ASL 网络库指南

`ASL/Net` 是 header-only 网络工具库，现有 **101 个头文件**（含子目录 `Http`、`Html`、`Mail`、`Mqtt`、`Security`、`Sockets`、`WebSockets`、`NetworkInformation`）。
本页重点介绍第 2288–2347 批（2026-12-29）新增的 **60 个静态工具类、301 个方法**。它们全部位于 `ASL::Net` 命名空间，均为纯解析/构造/计算内核，不直接发起系统调用；可单独包含 `ASL/Net/<Name>.h`，也可通过 `ASL/Net/Net.h` 或 `ASL/ASL.h` 一次引入。

## 分组头一览（2026-12-30 合并）

原 91 个单类小头已合并为 6 个分组头，类名与 API 保持不变：

| 分组头 | 类数 | 内容 |
|---|---:|---|
| `ASL/Net/NetAddressTools.h` | 19 | IPv4/IPv6、CIDR/前缀、端口、MAC、主机/端口拆分、字节序与地址内核 |
| `ASL/Net/NetUrlTools.h` | 18 | URI scheme/path/query/fragment、百分号编解码、主机标签、authority、邮箱、同源策略与 URL 内核 |
| `ASL/Net/NetHttpTools.h` | 26 | HTTP 头/状态/协商/缓存/重试/Range/Multipart/Cookie/Trailer/日期/认证/媒体类型与头扫描内核 |
| `ASL/Net/NetSecurityTools.h` | 7 | Basic/Bearer/TLS 套件/证书指纹/安全响应头/HttpBearer 与 `NetSecurityAudit` |
| `ASL/Net/NetTransportTools.h` | 8 | TCP 帧/行帧/WebSocket、连接池、令牌桶/滑动窗口限流、熔断、负载均衡 |
| `ASL/Net/NetAppProtocolTools.h` | 14 | DNS、MQTT、STUN、RTP、SNTP、SMTP、SSH known_hosts、Git Smart HTTP、SOCKS5、PROXY v2 |

## 1. 地址、前缀与端口（10 类，`NetAddressTools.h`）

| 类型 | 主要内容 |
|---|---|
| `Ipv4SubnetInfo` | `ParseAddress`/`ToText`、前缀掩码、网络与广播地址、子网包含判定 |
| `Ipv6AddressParse` | 标准/压缩/内嵌 IPv4 解析、回环与 IPv4 映射判定、最短压缩格式化、前缀掩码 |
| `IpAddressClassify` | RFC1918 私有、回环、链路本地、组播、全局单播分类 |
| `CidrListMatch` | CIDR 解析、规范化、列表匹配与最长前缀查找 |
| `PortRangeParse` | 单端口/闭区间解析、区间包含与重叠、知名端口判定 |
| `MacAddressParse` | 冒号/连字符/点分 MAC 解析、格式化、组播与本地管理位 |
| `SocketAddressFormat` | `host:port` 拼接与拆分、IPv6 方括号、协议默认端口 |
| `SubnetMaskOps` | 连续掩码校验、位数互转、反掩码、地址容量 |
| `IpPrefixNormalize` | CIDR 规范化、超网前缀调整、同网段与默认路由判定 |
| `Ipv4HostRange` | 首/末可用主机、可用主机数、可划分子网数 |
| `NetworkByteOrder` | 大端 16/32/64 位读写 |

## 2. URI / URL 与查询串（10 类，`NetUrlTools.h`）

| 类型 | 主要内容 |
|---|---|
| `UrlSchemeValidate` | RFC3986 scheme 校验、分层判定、默认端口、大小写不敏感比较 |
| `UrlPathCombine` | `remove_dot_segments` 规范化、相对路径拼接、越界上行检测、段数统计 |
| `UrlQueryMerge` | 查询串追加/覆盖/删除、计数与按键查找 |
| `UrlFragmentParse` | 片段提取/剔除、片段内键值与参数统计 |
| `UrlPercentFast` | 百分号编解码、安全字符判定、十六进制值、转义计数 |
| `UrlHostLabelCheck` | LDH 标签、完整主机名、标签数与 IPv4 字面量判定 |
| `UrlAuthorityParse` | userinfo/host/port 拆分、去方括号主机名与端口校验 |
| `UrlEmailParse` | `mailto:` 解析、邮箱本地部分与域名拆分、构建与语法校验 |
| `UrlBaseResolve` | RFC3986 相对引用解析、绝对判定、目录与同源判定 |
| `UrlQuerySort` | 查询串稳定排序、键集合比较、唯一键计数、键值对输出 |

其中 `UrlSchemeValidate::EqualsAscii` 与 `UrlPercentFast::HexValue` 被 HTTP、认证、MAC、IPv6、证书指纹等新工具类复用，保持一致的 ASCII 大小写与十六进制语义。

## 3. HTTP 协议与缓存/重试（12 类，`NetHttpTools.h`）

| 类型 | 主要内容 |
|---|---|
| `HttpHeaderBuild` | 头行拼装、多值合并、token 校验、CRLF 注入检测、字段计数 |
| `HttpStatusReason` | 原因短语、状态码分类、可缓存/可重试/重定向判定 |
| `HttpAcceptParse` | `Accept` 质量值解析、通配符匹配、最佳媒体类型协商 |
| `HttpCacheKey` | 规范缓存键、`Vary` 去重归一化、稳定哈希、可缓存方法 |
| `HttpRetryPolicy` | 指数退避、确定性抖动、重试判定、`Retry-After` 解析、幂等方法 |
| `HttpRangeMerge` | `bytes=` 区间解析、钳制、合并、总字节数与可满足性 |
| `HttpMultipartBuild` | 确定性边界、文本/文件部件、结束行与 Content-Type |
| `HttpCookieBuild` | `Set-Cookie` 构造、名值提取、属性检测、Cookie 名校验 |
| `HttpTrailerParse` | chunked 尾块行解析、计数、禁用字段与查找 |
| `HttpDateParseLite` | IMF-fixdate 解析/格式化、公历天数换算、过期判定 |
| `HttpAuthChallenge` | `WWW-Authenticate` 方案与引号/无引号参数提取 |
| `HttpMediaTypeParse` | `Content-Type` 主子类型拆分、参数与 charset、`+json` 判定 |

## 4. 安全、认证与 TLS（6 类 + `NetSecurityAudit`，`NetSecurityTools.h`）

`AuthBasicCodec`（Basic 凭据 Base64 编解码）、`AuthBearerToken`（Bearer/JWT 结构与数值声明检查）、`TlsCipherSuite`（套件识别、TLS1.3/AEAD/密钥位数/弱算法）、`TlsCertFingerprint`（SHA-256 指纹格式化、常量时间比对、Base64 固定值）、`SecurityHeaderBuild`（HSTS/CSP/X-Frame-Options/Referrer-Policy/Permissions-Policy）、`OriginPolicyCheck`（同源判定、CORS 允许源、Origin 归一化）。

**`NetSecurityAudit`**：`IsToken`、`HasHeaderInjection`、`DetectRequestSmuggling`（CL+TE、重复 CL、非法头名、非 chunked TE、obs-fold 位掩码）、`IsOpenRedirectTarget`、`IsSsrfAddress`、`IsSuspiciousIpLiteral`、`IsDangerousUrlScheme`、`HasPathTraversal`、`IsSafeFilename`、`ConstantTimeEquals`、`AuditSetCookie`。同时 `HttpRequestParser`/`HttpResponseWriter`、`WebResponse`、`WebCookie`、`ServeStatic` 已加入请求走私、响应拆分、头/属性注入与 `%00` 路径截断防护。
## 5. 传输、限流与负载均衡（7 类，`NetTransportTools.h`）

`TcpFrameFraming`（4 字节大端长度前缀帧）、`LineDelimiterFraming`（CRLF/LF 行帧与空行终止）、`WebSocketFrameLite`（帧头编解码、控制帧、4 字节掩码）、`ConnectionPoolPolicy`（容量钳制、空闲回收、扩容与使用率）、`RateLimiterTokenBucket`（令牌补充、扣减、等待时长）、`RateLimiterSlidingWindow`（滑动窗口计数、过期裁剪、最早过期时间）、`CircuitBreakerState`（熔断/半开/闭合状态机）、`LoadBalancerPick`（轮询、平滑加权轮询、一致性哈希、最小连接）。

## 6. 应用协议与代理（13 类，`NetAppProtocolTools.h`）

`DnsNameValidate`、`DnsRecordFormat`（A/AAAA/CNAME/TXT/MX 文本）、`MqttTopicMatch`（`+`/`#` 通配符）、`MqttVarintCodec`（剩余长度变长整数）、`StunAttributeParse`（TLV 遍历）、`RtpHeaderParse`（固定头与序列号回绕）、`SntpTimestamp`（NTP 时间戳与 Unix 换算）、`SmtpAddressParse`（显示名与信封路径）、`SshHostKeyFormat`（known_hosts 行解析）、`GitSmartHttpParse`（Smart HTTP 路径识别）、`ProxyUrlParse`（代理 URL）、`Socks5Handshake`（问候/CONNECT/回复帧）、`ProxyProtocolV2`（签名与头完整性）。

## 7. 弹性治理运行时组件（2 类，`Net/Resilience/`）

`HealthMonitor`（端点连续失败摘除、连续成功恢复、健康列表导出）、`ConnectionPool<T>`（按键 LIFO 借还、每键上限丢弃回调、空闲过期清理）。
与既有实现的分工：`Timers::RetryPolicy` / `Timers::CircuitBreaker` / `Threading::CircuitBreaker` 覆盖重试与熔断、`NetTransportTools.h` 的 `RateLimiter*` / `LoadBalancerPick` / `ConnectionPoolPolicy` 覆盖限流与负载均衡策略，本目录只收录上述两者这类尚缺的运行时组件。

## 8. 分布式追踪与协议解析（3 类，`Net/Tracing/` + 顶层）

`TracingContext`（W3C traceparent 解析/生成、子区间派生、tracestate 透传）、`CorrelationId`（X-Request-Id 生成、提取回填、复用校验）、`GrpcFrame`（gRPC 长度前缀帧编解码、残缺尾帧处理、17 个状态码短语）。SSE 解析复用既有 `Agent::SseEventStream`。

## 快速示例

```cpp
#include "ASL/Net/Net.h"
using namespace ASL;
using namespace ASL::Net;

UInt32 addr = 0;
if (Ipv4SubnetInfo::ParseAddress(StringView("192.168.1.7"), addr))
{
    const String cidr = IpPrefixNormalize::ToText(addr, 24);  // "192.168.1.0/24"
    const UInt32 first = Ipv4HostRange::FirstHost(addr, 24);  // 192.168.1.1
    const UInt64 hosts = Ipv4HostRange::UsableHostCount(24);  // 254
}

const String auth = AuthBasicCodec::Header(StringView("user"), StringView("pass"));
const bool ok = MqttTopicMatch::Match(StringView("sensors/+/temp"), StringView("sensors/room1/temp"));
```

## 验证

- 6 个分组头全部自包含；60 批网络测试 398 项与安全加固测试 103 项在 debug 与 release 下全过。
- 四项文档门禁全过：XML 注释非法 0、占位注释 0、全部符号 100% 已文档化、逐符号网页无缺失。
