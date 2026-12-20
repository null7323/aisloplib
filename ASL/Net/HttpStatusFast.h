// ============================================================================
//  ASL/Net/HttpStatusFast.h
//   HTTP 状态码分类、原因短语与三位码解析：区间判断 + 常量映射
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  HTTP 客户端、反向代理与访问日志渲染状态码时常需要原因短语和类别
//  判断（1xx 信息、2xx 成功、3xx 重定向、4xx 客户端错误、5xx 服务端
//  错误）。本文件用区间除法做 O(1) 分类，常见标准码直接查 switch 返回
//  静态短语，避免构造字符串，并提供严格三位数字解析。
// ============================================================================
#ifndef ASL_NET_HTTPSTATUSFAST_H
#define ASL_NET_HTTPSTATUSFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>HTTP 状态码分类、原因短语与解析工具。</summary>
    class HttpStatusFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpStatusFast() = delete;

        /// <summary>返回状态码对应的标准原因短语。</summary>
        /// <param name="status">三位状态码。</param>
        /// <returns>静态原因短语；未知状态码返回 "Unknown"。</returns>
        [[nodiscard]] static const char* Reason(UInt16 status) noexcept
        {
            switch (status)
            {
            case 100: return "Continue";
            case 101: return "Switching Protocols";
            case 200: return "OK";
            case 201: return "Created";
            case 202: return "Accepted";
            case 204: return "No Content";
            case 206: return "Partial Content";
            case 301: return "Moved Permanently";
            case 302: return "Found";
            case 303: return "See Other";
            case 304: return "Not Modified";
            case 307: return "Temporary Redirect";
            case 308: return "Permanent Redirect";
            case 400: return "Bad Request";
            case 401: return "Unauthorized";
            case 403: return "Forbidden";
            case 404: return "Not Found";
            case 405: return "Method Not Allowed";
            case 408: return "Request Timeout";
            case 409: return "Conflict";
            case 413: return "Payload Too Large";
            case 414: return "URI Too Long";
            case 415: return "Unsupported Media Type";
            case 416: return "Range Not Satisfiable";
            case 418: return "I'm a teapot";
            case 422: return "Unprocessable Entity";
            case 429: return "Too Many Requests";
            case 500: return "Internal Server Error";
            case 501: return "Not Implemented";
            case 502: return "Bad Gateway";
            case 503: return "Service Unavailable";
            case 504: return "Gateway Timeout";
            default: return "Unknown";
            }
        }

        /// <summary>返回状态码所属类别（1..5）。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>status/100；不在 100..599 范围返回 0。</returns>
        [[nodiscard]] static UInt8 Category(UInt16 status) noexcept
        {
            if (status < 100u || status > 599u) { return 0; }
            return static_cast<UInt8>(status / 100u);
        }

        /// <summary>判断是否为 1xx 信息响应。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>1xx 返回 true。</returns>
        [[nodiscard]] static bool IsInformational(UInt16 status) noexcept
        {
            return Category(status) == 1;
        }

        /// <summary>判断是否为 2xx 成功响应。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>2xx 返回 true。</returns>
        [[nodiscard]] static bool IsSuccess(UInt16 status) noexcept
        {
            return Category(status) == 2;
        }

        /// <summary>判断是否为 3xx 重定向响应。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>3xx 返回 true。</returns>
        [[nodiscard]] static bool IsRedirect(UInt16 status) noexcept
        {
            return Category(status) == 3;
        }

        /// <summary>判断是否为 4xx 客户端错误。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>4xx 返回 true。</returns>
        [[nodiscard]] static bool IsClientError(UInt16 status) noexcept
        {
            return Category(status) == 4;
        }

        /// <summary>判断是否为 5xx 服务端错误。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>5xx 返回 true。</returns>
        [[nodiscard]] static bool IsServerError(UInt16 status) noexcept
        {
            return Category(status) == 5;
        }

        /// <summary>判断是否为错误响应（4xx 或 5xx）。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>4xx 或 5xx 返回 true。</returns>
        [[nodiscard]] static bool IsError(UInt16 status) noexcept
        {
            return IsClientError(status) || IsServerError(status);
        }

        /// <summary>把严格三位数字文本解析为状态码。</summary>
        /// <param name="text">输入文本，必须恰好三个 ASCII 数字。</param>
        /// <param name="status">成功时写入状态码。</param>
        /// <returns>解析成功返回 true；长度不符或含非数字返回 false。</returns>
        [[nodiscard]] static bool TryParseCode(StringView text,
                                                 UInt16& status) noexcept
        {
            if (text.Length() != 3) { return false; }
            for (SizeType i = 0; i < 3; ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return false; }
            }
            status = static_cast<UInt16>((text[0] - '0') * 100 +
                                          (text[1] - '0') * 10 +
                                          (text[2] - '0'));
            return true;
        }
    };
}  // namespace ASL::Net

#endif  // ASL_NET_HTTPSTATUSFAST_H
