#pragma once

// ============================================================================
//  ASL/Net/Http/Http.h
//  HTTP 汇总头：客户端 + 服务端决策模块
//
//  客户端（对应 System.Net.Http 的常用子集）
//  --------------------------------------------------------------------------
//    * Headers.h    —— System.Net.Http.Headers 强类型头部值
//                      （MediaType / ContentDisposition / ContentRange /
//                       Range / Authentication / EntityTag / CacheControl）
//    * HttpClient.h —— HttpMethod / HttpStatusCode / HttpHeaders / HttpContent
//                      （StringContent / ByteArrayContent / FormUrlEncodedContent）
//                      / HttpRequestMessage / HttpResponseMessage / HttpClient，
//                      支持 http 与 https（https 走 Tls13Client）
//
//  服务端决策模块（只生成 / 判定，不碰传输）
//  --------------------------------------------------------------------------
//    HttpDate / RetryAfter / CachePolicy / ContentNegotiation / RangeRequests /
//    ForwardedHeaders / CorsPolicy /
//    SecurityHeaders（CSP / HSTS / Permissions-Policy / COOP-COEP-CORP）/
//    ConditionalRequests（If-Match 强比较、If-None-Match 弱比较、304 / 412）
//    ProblemDetails（RFC 7807 / 9457 application/problem+json）
//    MultipartParser（RFC 7578 multipart/form-data 解析）
// ============================================================================

#include "Headers.h"
#include "HttpClient.h"
#include "CookieSession.h"
#include "Chunked.h"
#include "HttpServerCodec.h"
#include "HttpDate.h"
#include "RetryAfter.h"
#include "CachePolicy.h"
#include "ContentNegotiation.h"
#include "RangeRequests.h"
#include "ForwardedHeaders.h"
#include "CorsPolicy.h"
#include "SecurityHeaders.h"
#include "ConditionalRequests.h"
#include "Multipart.h"
#include "ProblemDetails.h"
#include "UserAgentParser.h"
#include "ContentDisposition.h"
#include "PercentEncoding.h"
