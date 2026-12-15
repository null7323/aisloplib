#pragma once

// ============================================================================
//  ASL/Net/Net.h
//  Net 门类汇总头 —— URI、HTTP、邮件与网络协议
//
//  为什么单独提供
//  --------------------------------------------------------------------------
//  ASL/ASL.h 一次包含全部模块（编译期开销较大）。生产代码若只用某个门类，
//  直接包含本头即可，预处理规模与前端解析时间都显著下降。实测（clang -O2）：
//      两个全量汇总头   556078 行 / 约 12.3 秒前端
//      按需 7 个具体头  139717 行 / 约 1.9 秒前端   （约 6.6x）
//  本头只覆盖下列模块，不包含平台绑定、Drawing / Media 等可选模块。
//
//  内容
//  --------------------------------------------------------------------------
//  Uri / UriBuilder、Http 头与缓存/协商/范围/Cookie/CORS、MimeTypes、
//  JWT / TLS / MQTT / WebSocket / Html 解析。含子目录汇总头。
//
//  自包含：本头先引入所需的最小基础头，可单独包含，不依赖 ASL/ASL.h。
// ============================================================================

#include "../String.h"
#include "../Core/Types.h"
#include "../Collections/List.h"

#include "MimeTypes.h"
#include "Uri.h"
#include "UriBuilder.h"
#include "Web.h"
#include "WebClient.h"

// ---- 子目录 ----
#include "Html/HtmlParser.h"
#include "Http/CachePolicy.h"
#include "Http/Chunked.h"
#include "Http/ConditionalRequests.h"
#include "Http/Hpack.h"
#include "Http/Http2Connection.h"
#include "Http/Http2Priority.h"
#include "Http/ContentNegotiation.h"
#include "Http/CookieSession.h"
#include "Http/CorsPolicy.h"
#include "Http/ForwardedHeaders.h"
#include "Http/Headers.h"
#include "Http/Http.h"
#include "Http/Http2Framing.h"
#include "Http/HttpClient.h"
#include "Http/HttpDate.h"
#include "Http/HttpServerCodec.h"
#include "Http/Multipart.h"
#include "Http/ProblemDetails.h"
#include "Http/RangeRequests.h"
#include "Http/RetryAfter.h"
#include "Http/SecurityHeaders.h"
#include "Mail/Mail.h"
#include "Mqtt/MqttCodec.h"
#include "NetworkInformation/NetworkInformation.h"
#include "Security/Jwt.h"
#include "Security/SslStream.h"
#include "Security/Tls13Client.h"
#include "Sockets/Sockets.h"
#include "WebSockets/WebSockets.h"
#include "DnsCache.h"
#include "MacAddress.h"
#include "WebSocketFrame.h"
#include "Socks5.h"
#include "Stun.h"
#include "QuicPacket.h"
#include "Http3Frame.h"
#include "QpackStatic.h"
#include "TurnMessage.h"
#include "ProxyProtocol.h"
#include "RedisResp.h"
#include "DigestAuth.h"
#include "ImapParser.h"
#include "Pop3Parser.h"
#include "NtpPacket.h"
#include "Syslog.h"
#include "MemcachedText.h"
#include "RadiusPacket.h"
#include "DhcpPacket.h"
#include "IcmpPacket.h"
#include "TftpPacket.h"
#include "SnmpMessage.h"
#include "RtpPacket.h"
#include "RtcpPacket.h"
#include "CoapMessage.h"
#include "IrcMessage.h"
#include "SipMessage.h"
#include "ModbusFrame.h"
#include "Icmpv6Packet.h"
