// ASL/Net/HttpStatusReason.h
// HTTP 状态码分类与原因短语工具
#ifndef ASL_NET_HTTPSTATUSREASON_H
#define ASL_NET_HTTPSTATUSREASON_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
namespace ASL::Net
{
    /// <summary>HTTP 状态码分类与原因短语工具。</summary>
    class HttpStatusReason final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        HttpStatusReason() = delete;

        /// <summary>返回常见状态码的标准原因短语。</summary>
        /// <param name="code">三位状态码。</param>
        /// <returns>原因短语；未知返回空视图。</returns>
        [[nodiscard]] static StringView Reason(Int32 code) noexcept
        {
            switch (code)
            {
            case 100: return StringView("Continue");
            case 101: return StringView("Switching Protocols");
            case 200: return StringView("OK");
            case 201: return StringView("Created");
            case 202: return StringView("Accepted");
            case 204: return StringView("No Content");
            case 206: return StringView("Partial Content");
            case 301: return StringView("Moved Permanently");
            case 302: return StringView("Found");
            case 304: return StringView("Not Modified");
            case 307: return StringView("Temporary Redirect");
            case 308: return StringView("Permanent Redirect");
            case 400: return StringView("Bad Request");
            case 401: return StringView("Unauthorized");
            case 403: return StringView("Forbidden");
            case 404: return StringView("Not Found");
            case 405: return StringView("Method Not Allowed");
            case 408: return StringView("Request Timeout");
            case 409: return StringView("Conflict");
            case 413: return StringView("Payload Too Large");
            case 415: return StringView("Unsupported Media Type");
            case 426: return StringView("Upgrade Required");
            case 429: return StringView("Too Many Requests");
            case 500: return StringView("Internal Server Error");
            case 502: return StringView("Bad Gateway");
            case 503: return StringView("Service Unavailable");
            case 504: return StringView("Gateway Timeout");
            default: return StringView();
            }
        }

        /// <summary>返回状态码所属类别（1-5）。</summary>
        /// <param name="code">状态码。</param>
        /// <returns>类别编号；非法返回 0。</returns>
        [[nodiscard]] static Int32 ClassOf(Int32 code) noexcept
        {
            return code >= 100 && code <= 599 ? code / 100 : 0;
        }

        /// <summary>判断响应状态码是否默认可缓存。</summary>
        /// <param name="code">状态码。</param>
        /// <returns>可缓存返回 true。</returns>
        [[nodiscard]] static bool IsCacheable(Int32 code) noexcept
        {
            return code == 200 || code == 203 || code == 204 || code == 206 ||
                   code == 300 || code == 301 || code == 404 || code == 405 ||
                   code == 410 || code == 414 || code == 501;
        }

        /// <summary>判断状态码是否适合客户端重试。</summary>
        /// <param name="code">状态码。</param>
        /// <returns>可重试返回 true。</returns>
        [[nodiscard]] static bool IsRetryable(Int32 code) noexcept
        {
            return code == 408 || code == 429 || code == 500 || code == 502 ||
                   code == 503 || code == 504;
        }

        /// <summary>判断是否为 3xx 重定向状态码。</summary>
        /// <param name="code">状态码。</param>
        /// <returns>3xx 返回 true。</returns>
        [[nodiscard]] static bool IsRedirect(Int32 code) noexcept
        {
            return code >= 300 && code <= 399;
        }

    };
}
#endif  // ASL_NET_HTTPSTATUSREASON_H
