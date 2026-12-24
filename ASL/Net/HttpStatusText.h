// ASL/Net/HttpStatusText.h
// HTTP 状态码分类与原因短语工具
#ifndef ASL_NET_HTTPSTATUSTEXT_H
#define ASL_NET_HTTPSTATUSTEXT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>HTTP 状态码分类与原因短语工具。</summary>
    class HttpStatusText final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpStatusText() = delete;
        /// <summary>是否 2xx。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>2xx 返回 true。</returns>
        [[nodiscard]] static bool IsSuccess(int status) noexcept
        {
            return status >= 200 && status < 300;
        }
        /// <summary>是否 3xx。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>3xx 返回 true。</returns>
        [[nodiscard]] static bool IsRedirect(int status) noexcept
        {
            return status >= 300 && status < 400;
        }
        /// <summary>是否 4xx/5xx。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>错误返回 true。</returns>
        [[nodiscard]] static bool IsError(int status) noexcept
        {
            return status >= 400 && status < 600;
        }
        /// <summary>取原因短语视图。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>短语视图，未知返回 "Unknown"。</returns>
        [[nodiscard]] static StringView Reason(int status) noexcept
        {
            switch (status)
            {
            case 200: return StringView("OK");
            case 201: return StringView("Created");
            case 204: return StringView("No Content");
            case 301: return StringView("Moved Permanently");
            case 302: return StringView("Found");
            case 304: return StringView("Not Modified");
            case 400: return StringView("Bad Request");
            case 401: return StringView("Unauthorized");
            case 403: return StringView("Forbidden");
            case 404: return StringView("Not Found");
            case 429: return StringView("Too Many Requests");
            case 500: return StringView("Internal Server Error");
            case 502: return StringView("Bad Gateway");
            case 503: return StringView("Service Unavailable");
            default: return StringView("Unknown");
            }
        }
    };
}
#endif  // ASL_NET_HTTPSTATUSTEXT_H
