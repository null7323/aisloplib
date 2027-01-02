#pragma once

// ============================================================================
//  ASL/Net/Web.h
//  System.Net 下的常用类型
//
//  提供
//  --------------------------------------------------------------------------
//    WebUtility       —— HtmlEncode / HtmlDecode / UrlEncode / UrlDecode
//    HttpStatusCode   —— 全部标准状态码（含 418、425、451 等）
//    Cookie           —— 单个 Cookie（名称、值、域、路径、过期、SameSite）
//    CookieContainer  —— 按域存取 Cookie，并生成 / 解析 Cookie 请求头
//    IPNetwork        —— CIDR 网段（.NET 8 引入），判断地址是否落在网段内
//
//  实现范围
//  --------------------------------------------------------------------------
//  * Cookie 的域匹配采用 RFC 6265 的简化规则：精确匹配，或以 '.' 开头的
//    后缀匹配；不实现 Public Suffix List（那需要一张几十万行的表）；
//  * 不实现 Cookie 的加密、签名与浏览器隔离策略。
// ============================================================================

#include "../Collections/Dictionary.h"
#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Network/IPAddress.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "../Text/Encoding.h"
#include "../Time/DateTime.h"
#include "Http/HttpDate.h"
#include "Uri.h"

#include <cstdio>
#include <cstring>
#include <string>

namespace ASL::Net
{
    // ========================================================================
    //  WebUtility
    // ========================================================================
    /// <summary>类型 <c>WebUtility</c>：职责与用法见下列公开成员。</summary>
    class WebUtility
    {
    private:
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void AppendHex(StringBuilder& builder, UInt32 value)
        {
            static constexpr char Digits[] = "0123456789ABCDEF";
            builder.Append(Digits[(value >> 4) & 0xF]);
            builder.Append(Digits[value & 0xF]);
        }

        /// <summary>读取 &amp;#NNN; 或 &amp;#xHHHH; 形式的数字实体；成功返回 true 并推进 index</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool TryParseNumericEntity(const String& text, SizeType& index, UInt32& codePoint)
        {
            SizeType cursor = index + 2;   // 跳过 "&#"
            bool hexadecimal = false;
            if (cursor < text.Length() && (text[cursor] == 'x' || text[cursor] == 'X'))
            {
                hexadecimal = true;
                ++cursor;
            }
            UInt32 value = 0;
            SizeType digits = 0;
            while (cursor < text.Length() && text[cursor] != ';')
            {
                char character = text[cursor];
                UInt32 digit = 0;
                if (character >= '0' && character <= '9')
                {
                    digit = static_cast<UInt32>(character - '0');
                }
                else if (hexadecimal && character >= 'a' && character <= 'f')
                {
                    digit = static_cast<UInt32>(character - 'a') + 10;
                }
                else if (hexadecimal && character >= 'A' && character <= 'F')
                {
                    digit = static_cast<UInt32>(character - 'A') + 10;
                }
                else
                {
                    return false;
                }
                value = value * (hexadecimal ? 16 : 10) + digit;
                ++cursor;
                ++digits;
                if (digits > 7)
                {
                    return false;
                }
            }
            if (cursor >= text.Length() || digits == 0)
            {
                return false;
            }
            codePoint = value;
            index = cursor + 1;   // 跳过 ';'
            return true;
        }

    public:
        // --------------------------------------------------------------------
        // HTML
        // --------------------------------------------------------------------
        /// <summary>提供 <c>HtmlEncode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String HtmlEncode(const String& value)
        {
            StringBuilder builder;
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                switch (value[i])
                {
                case '&': builder.Append("&amp;"); break;
                case '<': builder.Append("&lt;"); break;
                case '>': builder.Append("&gt;"); break;
                case '"': builder.Append("&quot;"); break;
                case '\'': builder.Append("&#39;"); break;
                default: builder.Append(value[i]); break;
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>提供 <c>HtmlDecode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String HtmlDecode(const String& value)
        {
            StringBuilder builder;
            SizeType index = 0;
            const SizeType valueLength = value.Length();
            while (index < valueLength)
            {
                if (value[index] != '&')
                {
                    builder.Append(value[index]);
                    ++index;
                    continue;
                }

                // 数字实体
                if (index + 1 < value.Length() && value[index + 1] == '#')
                {
                    UInt32 codePoint = 0;
                    SizeType next = index;
                    if (TryParseNumericEntity(value, next, codePoint))
                    {
                        char encoded[4];
                        SizeType written = ::ASL::Text::Utf8Codec::EncodeUtf8(codePoint, encoded);
                        builder.Append(encoded, written);
                        index = next;
                        continue;
                    }
                    builder.Append('&');
                    ++index;
                    continue;
                }

                // 命名实体（含结尾分号的可选性：这里要求分号，避免误伤普通文本）
                struct NamedEntity
                {
                    /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
                    const char* Name;
                    /// <summary>保存 <c>Replacement</c> 的状态；类型与取值范围见声明。</summary>
                    const char* Replacement;
                };
                static const NamedEntity entities[] = {
                    { "&amp;", "&" },   { "&lt;", "<" },    { "&gt;", ">" },   { "&quot;", "\"" },
                    { "&apos;", "'" },  { "&nbsp;", " " },  { "&copy;", "\xC2\xA9" },
                    { "&reg;", "\xC2\xAE" }, { "&hellip;", "\xE2\x80\xA6" }, { "&mdash;", "\xE2\x80\x94" },
                    { "&ndash;", "\xE2\x80\x93" }, { "&ldquo;", "\xE2\x80\x9C" },
                    { "&rdquo;", "\xE2\x80\x9D" }, { "&lsquo;", "\xE2\x80\x98" },
                    { "&rsquo;", "\xE2\x80\x99" }, { "&trade;", "\xE2\x84\xA2" },
                    { "&times;", "\xC3\x97" }, { "&divide;", "\xC3\xB7" },
                    { "&yen;", "\xC2\xA5" },  { "&euro;", "\xE2\x82\xAC" },
                    { "&pound;", "\xC2\xA3" }
                };

                bool replaced = false;
                for (const NamedEntity& entity : entities)
                {
                    SizeType nameLength = std::strlen(entity.Name);
                    if (index + nameLength <= value.Length() &&
                        std::memcmp(value.Data() + index, entity.Name, nameLength) == 0)
                    {
                        builder.Append(entity.Replacement);
                        index += nameLength;
                        replaced = true;
                        break;
                    }
                }
                if (!replaced)
                {
                    builder.Append('&');
                    ++index;
                }
            }
            return builder.ToStringMove();
        }

        // --------------------------------------------------------------------
        // URL
        // --------------------------------------------------------------------
        /// <summary>百分号编码：保留 RFC 3986 的 unreserved 字符，空格编码成 '+'</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String UrlEncode(const String& value)
        {
            StringBuilder builder;
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                Byte character = static_cast<Byte>(value[i]);
                bool unreserved = (character >= 'A' && character <= 'Z') ||
                                  (character >= 'a' && character <= 'z') ||
                                  (character >= '0' && character <= '9') ||
                                  character == '-' || character == '.' || character == '_' ||
                                  character == '~';
                if (unreserved)
                {
                    builder.Append(static_cast<char>(character));
                }
                else if (character == ' ')
                {
                    builder.Append('+');
                }
                else
                {
                    builder.Append('%');
                    AppendHex(builder, character);
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>百分号解码：'+' 还原为空格，%XX 按字节还原后按 UTF-8 解释</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String UrlDecode(const String& value)
        {
            Collections::List<char> bytes;
            SizeType index = 0;
            auto hexValue = [](char character) noexcept -> Int32
            {
                if (character >= '0' && character <= '9')
                {
                    return character - '0';
                }
                if (character >= 'a' && character <= 'f')
                {
                    return character - 'a' + 10;
                }
                if (character >= 'A' && character <= 'F')
                {
                    return character - 'A' + 10;
                }
                return -1;
            };

            const SizeType valueLength = value.Length();
            while (index < valueLength)
            {
                char character = value[index];
                if (character == '+')
                {
                    bytes.PushBack(' ');
                    ++index;
                    continue;
                }
                if (character == '%' && index + 2 < value.Length())
                {
                    Int32 high = hexValue(value[index + 1]);
                    Int32 low = hexValue(value[index + 2]);
                    if (high >= 0 && low >= 0)
                    {
                        bytes.PushBack(static_cast<char>((high << 4) | low));
                        index += 3;
                        continue;
                    }
                }
                bytes.PushBack(character);
                ++index;
            }
            return String(bytes.Data(), bytes.Count());
        }
    };

    // ========================================================================
    //  HttpStatusCode
    // ========================================================================
    /// <summary>类型 <c>HttpStatusCode</c>：职责与用法见下列公开成员。</summary>
    enum class HttpStatusCode : Int32
    {
        /// <summary>枚举值 <c>Continue</c>。</summary>
        Continue = 100,
        /// <summary>枚举值 <c>SwitchingProtocols</c>。</summary>
        SwitchingProtocols = 101,
        /// <summary>枚举值 <c>Processing</c>。</summary>
        Processing = 102,
        /// <summary>枚举值 <c>EarlyHints</c>。</summary>
        EarlyHints = 103,

        /// <summary>枚举值 <c>Ok</c>。</summary>
        Ok = 200,
        /// <summary>枚举值 <c>Created</c>。</summary>
        Created = 201,
        /// <summary>枚举值 <c>Accepted</c>。</summary>
        Accepted = 202,
        /// <summary>枚举值 <c>NonAuthoritativeInformation</c>。</summary>
        NonAuthoritativeInformation = 203,
        /// <summary>枚举值 <c>NoContent</c>。</summary>
        NoContent = 204,
        /// <summary>枚举值 <c>ResetContent</c>。</summary>
        ResetContent = 205,
        /// <summary>枚举值 <c>PartialContent</c>。</summary>
        PartialContent = 206,
        /// <summary>枚举值 <c>MultiStatus</c>。</summary>
        MultiStatus = 207,
        /// <summary>枚举值 <c>AlreadyReported</c>。</summary>
        AlreadyReported = 208,
        /// <summary>枚举值 <c>ImUsed</c>。</summary>
        ImUsed = 226,

        /// <summary>枚举值 <c>MultipleChoices</c>。</summary>
        MultipleChoices = 300,
        /// <summary>枚举值 <c>Ambiguous</c>。</summary>
        Ambiguous = 300,
        /// <summary>枚举值 <c>MovedPermanently</c>。</summary>
        MovedPermanently = 301,
        /// <summary>枚举值 <c>Moved</c>。</summary>
        Moved = 301,
        /// <summary>枚举值 <c>Found</c>。</summary>
        Found = 302,
        /// <summary>枚举值 <c>Redirect</c>。</summary>
        Redirect = 302,
        /// <summary>枚举值 <c>SeeOther</c>。</summary>
        SeeOther = 303,
        /// <summary>枚举值 <c>RedirectMethod</c>。</summary>
        RedirectMethod = 303,
        /// <summary>枚举值 <c>NotModified</c>。</summary>
        NotModified = 304,
        /// <summary>枚举值 <c>UseProxy</c>。</summary>
        UseProxy = 305,
        /// <summary>枚举值 <c>Unused</c>。</summary>
        Unused = 306,
        /// <summary>枚举值 <c>TemporaryRedirect</c>。</summary>
        TemporaryRedirect = 307,
        /// <summary>枚举值 <c>RedirectKeepVerb</c>。</summary>
        RedirectKeepVerb = 307,
        /// <summary>枚举值 <c>PermanentRedirect</c>。</summary>
        PermanentRedirect = 308,

        /// <summary>枚举值 <c>BadRequest</c>。</summary>
        BadRequest = 400,
        /// <summary>枚举值 <c>Unauthorized</c>。</summary>
        Unauthorized = 401,
        /// <summary>枚举值 <c>PaymentRequired</c>。</summary>
        PaymentRequired = 402,
        /// <summary>枚举值 <c>Forbidden</c>。</summary>
        Forbidden = 403,
        /// <summary>枚举值 <c>NotFound</c>。</summary>
        NotFound = 404,
        /// <summary>枚举值 <c>MethodNotAllowed</c>。</summary>
        MethodNotAllowed = 405,
        /// <summary>枚举值 <c>NotAcceptable</c>。</summary>
        NotAcceptable = 406,
        /// <summary>枚举值 <c>ProxyAuthenticationRequired</c>。</summary>
        ProxyAuthenticationRequired = 407,
        /// <summary>枚举值 <c>RequestTimeout</c>。</summary>
        RequestTimeout = 408,
        /// <summary>枚举值 <c>Conflict</c>。</summary>
        Conflict = 409,
        /// <summary>枚举值 <c>Gone</c>。</summary>
        Gone = 410,
        /// <summary>枚举值 <c>LengthRequired</c>。</summary>
        LengthRequired = 411,
        /// <summary>枚举值 <c>PreconditionFailed</c>。</summary>
        PreconditionFailed = 412,
        /// <summary>枚举值 <c>RequestEntityTooLarge</c>。</summary>
        RequestEntityTooLarge = 413,
        /// <summary>枚举值 <c>RequestUriTooLong</c>。</summary>
        RequestUriTooLong = 414,
        /// <summary>枚举值 <c>UnsupportedMediaType</c>。</summary>
        UnsupportedMediaType = 415,
        /// <summary>枚举值 <c>RequestedRangeNotSatisfiable</c>。</summary>
        RequestedRangeNotSatisfiable = 416,
        /// <summary>枚举值 <c>ExpectationFailed</c>。</summary>
        ExpectationFailed = 417,
        /// <summary>枚举值 <c>MisdirectedRequest</c>。</summary>
        MisdirectedRequest = 421,
        /// <summary>枚举值 <c>UnprocessableEntity</c>。</summary>
        UnprocessableEntity = 422,
        /// <summary>枚举值 <c>UnprocessableContent</c>。</summary>
        UnprocessableContent = 422,
        /// <summary>枚举值 <c>Locked</c>。</summary>
        Locked = 423,
        /// <summary>枚举值 <c>FailedDependency</c>。</summary>
        FailedDependency = 424,
        /// <summary>枚举值 <c>UpgradeRequired</c>。</summary>
        UpgradeRequired = 426,
        /// <summary>枚举值 <c>PreconditionRequired</c>。</summary>
        PreconditionRequired = 428,
        /// <summary>枚举值 <c>TooManyRequests</c>。</summary>
        TooManyRequests = 429,
        /// <summary>枚举值 <c>RequestHeaderFieldsTooLarge</c>。</summary>
        RequestHeaderFieldsTooLarge = 431,
        /// <summary>枚举值 <c>UnavailableForLegalReasons</c>。</summary>
        UnavailableForLegalReasons = 451,

        /// <summary>枚举值 <c>InternalServerError</c>。</summary>
        InternalServerError = 500,
        /// <summary>枚举值 <c>NotImplemented</c>。</summary>
        NotImplemented = 501,
        /// <summary>枚举值 <c>BadGateway</c>。</summary>
        BadGateway = 502,
        /// <summary>枚举值 <c>ServiceUnavailable</c>。</summary>
        ServiceUnavailable = 503,
        /// <summary>枚举值 <c>GatewayTimeout</c>。</summary>
        GatewayTimeout = 504,
        /// <summary>枚举值 <c>HttpVersionNotSupported</c>。</summary>
        HttpVersionNotSupported = 505,
        /// <summary>枚举值 <c>VariantAlsoNegotiates</c>。</summary>
        VariantAlsoNegotiates = 506,
        /// <summary>枚举值 <c>InsufficientStorage</c>。</summary>
        InsufficientStorage = 507,
        /// <summary>枚举值 <c>LoopDetected</c>。</summary>
        LoopDetected = 508,
        /// <summary>枚举值 <c>NotExtended</c>。</summary>
        NotExtended = 510,
        /// <summary>枚举值 <c>NetworkAuthenticationRequired</c>。</summary>
        NetworkAuthenticationRequired = 511
    };

    /// <summary>HTTP 状态码类别（按首位数字划分）。</summary>
    enum class HttpStatusCategory : UInt8
    {
        /// <summary>非标准范围。</summary>
        Unknown,
        /// <summary>1xx 信息响应。</summary>
        Informational,
        /// <summary>2xx 成功。</summary>
        Success,
        /// <summary>3xx 重定向。</summary>
        Redirection,
        /// <summary>4xx 客户端错误。</summary>
        ClientError,
        /// <summary>5xx 服务端错误。</summary>
        ServerError
    };

    // ---- HttpStatusCodeExtensions 的枚举/类型辅助 ----
    /// <summary>类型 <c>HttpStatusCodeExtensions</c>：职责与用法见下列公开成员。</summary>
    class HttpStatusCodeExtensions
    {
    public:
    /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
    /// <param name="status">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] static inline const char* Name(HttpStatusCode status) noexcept
    {
        switch (status)
        {
        case HttpStatusCode::Continue: return "Continue";
        case HttpStatusCode::SwitchingProtocols: return "SwitchingProtocols";
        case HttpStatusCode::Processing: return "Processing";
        case HttpStatusCode::EarlyHints: return "EarlyHints";
        case HttpStatusCode::Ok: return "OK";
        case HttpStatusCode::Created: return "Created";
        case HttpStatusCode::Accepted: return "Accepted";
        case HttpStatusCode::NoContent: return "NoContent";
        case HttpStatusCode::PartialContent: return "PartialContent";
        case HttpStatusCode::MovedPermanently: return "MovedPermanently";
        case HttpStatusCode::Found: return "Found";
        case HttpStatusCode::SeeOther: return "SeeOther";
        case HttpStatusCode::NotModified: return "NotModified";
        case HttpStatusCode::TemporaryRedirect: return "TemporaryRedirect";
        case HttpStatusCode::PermanentRedirect: return "PermanentRedirect";
        case HttpStatusCode::BadRequest: return "BadRequest";
        case HttpStatusCode::Unauthorized: return "Unauthorized";
        case HttpStatusCode::Forbidden: return "Forbidden";
        case HttpStatusCode::NotFound: return "NotFound";
        case HttpStatusCode::MethodNotAllowed: return "MethodNotAllowed";
        case HttpStatusCode::RequestTimeout: return "RequestTimeout";
        case HttpStatusCode::Conflict: return "Conflict";
        case HttpStatusCode::Gone: return "Gone";
        case HttpStatusCode::UnsupportedMediaType: return "UnsupportedMediaType";
        case HttpStatusCode::TooManyRequests: return "TooManyRequests";
        case HttpStatusCode::InternalServerError: return "InternalServerError";
        case HttpStatusCode::NotImplemented: return "NotImplemented";
        case HttpStatusCode::BadGateway: return "BadGateway";
        case HttpStatusCode::ServiceUnavailable: return "ServiceUnavailable";
        case HttpStatusCode::GatewayTimeout: return "GatewayTimeout";
        default: return "Unknown";
        }
    }

        /// <summary>按首位数字划分状态码类别。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>类别；不在 1xx..5xx 时为 Unknown。</returns>
        [[nodiscard]] static HttpStatusCategory Category(HttpStatusCode status) noexcept
        {
            const Int32 code = static_cast<Int32>(status);
            if (code >= 100 && code <= 199) { return HttpStatusCategory::Informational; }
            if (code >= 200 && code <= 299) { return HttpStatusCategory::Success; }
            if (code >= 300 && code <= 399) { return HttpStatusCategory::Redirection; }
            if (code >= 400 && code <= 499) { return HttpStatusCategory::ClientError; }
            if (code >= 500 && code <= 599) { return HttpStatusCategory::ServerError; }
            return HttpStatusCategory::Unknown;
        }

        /// <summary>是否为 1xx 信息响应。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>是 1xx 时 true。</returns>
        [[nodiscard]] static bool IsInformational(HttpStatusCode status) noexcept
        {
            return Category(status) == HttpStatusCategory::Informational;
        }

        /// <summary>是否为 2xx 成功响应。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>是 2xx 时 true。</returns>
        [[nodiscard]] static bool IsSuccess(HttpStatusCode status) noexcept
        {
            return Category(status) == HttpStatusCategory::Success;
        }

        /// <summary>是否为 3xx 重定向。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>是 3xx 时 true。</returns>
        [[nodiscard]] static bool IsRedirection(HttpStatusCode status) noexcept
        {
            return Category(status) == HttpStatusCategory::Redirection;
        }

        /// <summary>是否为 4xx 客户端错误。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>是 4xx 时 true。</returns>
        [[nodiscard]] static bool IsClientError(HttpStatusCode status) noexcept
        {
            return Category(status) == HttpStatusCategory::ClientError;
        }

        /// <summary>是否为 5xx 服务端错误。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>是 5xx 时 true。</returns>
        [[nodiscard]] static bool IsServerError(HttpStatusCode status) noexcept
        {
            return Category(status) == HttpStatusCategory::ServerError;
        }

        /// <summary>是否为「值得重试」的瞬时故障。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>408 / 429 / 500 / 502 / 503 / 504 时 true。</returns>
        /// <remarks>刻意不含 501 / 505 等确定性错误，也不含其余 4xx 业务错误。</remarks>
        [[nodiscard]] static bool IsRetryable(HttpStatusCode status) noexcept
        {
            switch (static_cast<Int32>(status))
            {
            case 408: case 429: case 500: case 502: case 503: case 504:
                return true;
            default:
                return false;
            }
        }

        /// <summary>响应是否允许携带消息体（1xx / 204 / 205 / 304 不允许）。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>允许携带时 true。</returns>
        [[nodiscard]] static bool MayHaveBody(HttpStatusCode status) noexcept
        {
            const Int32 code = static_cast<Int32>(status);
            return !(code < 200 || code == 204 || code == 205 || code == 304);
        }

        /// <summary>标准原因短语（带空格，区别于返回枚举名的 Name）。</summary>
        /// <param name="status">状态码。</param>
        /// <returns>原因短语；未收录的数值返回 "Unknown Status Code"。</returns>
        [[nodiscard]] static const char* ReasonPhrase(HttpStatusCode status) noexcept
        {
            switch (static_cast<Int32>(status))
            {
            case 100: return "Continue";
            case 101: return "Switching Protocols";
            case 102: return "Processing";
            case 103: return "Early Hints";
            case 200: return "OK";
            case 201: return "Created";
            case 202: return "Accepted";
            case 203: return "Non-Authoritative Information";
            case 204: return "No Content";
            case 205: return "Reset Content";
            case 206: return "Partial Content";
            case 207: return "Multi-Status";
            case 208: return "Already Reported";
            case 226: return "IM Used";
            case 300: return "Multiple Choices";
            case 301: return "Moved Permanently";
            case 302: return "Found";
            case 303: return "See Other";
            case 304: return "Not Modified";
            case 305: return "Use Proxy";
            case 307: return "Temporary Redirect";
            case 308: return "Permanent Redirect";
            case 400: return "Bad Request";
            case 401: return "Unauthorized";
            case 402: return "Payment Required";
            case 403: return "Forbidden";
            case 404: return "Not Found";
            case 405: return "Method Not Allowed";
            case 406: return "Not Acceptable";
            case 407: return "Proxy Authentication Required";
            case 408: return "Request Timeout";
            case 409: return "Conflict";
            case 410: return "Gone";
            case 411: return "Length Required";
            case 412: return "Precondition Failed";
            case 413: return "Content Too Large";
            case 414: return "URI Too Long";
            case 415: return "Unsupported Media Type";
            case 416: return "Range Not Satisfiable";
            case 417: return "Expectation Failed";
            case 421: return "Misdirected Request";
            case 422: return "Unprocessable Content";
            case 423: return "Locked";
            case 424: return "Failed Dependency";
            case 426: return "Upgrade Required";
            case 428: return "Precondition Required";
            case 429: return "Too Many Requests";
            case 431: return "Request Header Fields Too Large";
            case 451: return "Unavailable For Legal Reasons";
            case 500: return "Internal Server Error";
            case 501: return "Not Implemented";
            case 502: return "Bad Gateway";
            case 503: return "Service Unavailable";
            case 504: return "Gateway Timeout";
            case 505: return "HTTP Version Not Supported";
            case 506: return "Variant Also Negotiates";
            case 507: return "Insufficient Storage";
            case 508: return "Loop Detected";
            case 510: return "Not Extended";
            case 511: return "Network Authentication Required";
            default: return "Unknown Status Code";
            }
        }
    };

    /// <summary>2xx 视为成功（与 HttpResponseMessage.IsSuccessStatusCode 一致）</summary>
    class HttpSuccess{
    public:
        /// <summary>判断 <c>IsSuccess</c> 描述的条件是否成立。</summary>
        /// <param name="status">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static inline bool IsSuccess(HttpStatusCode status) noexcept
        {
            Int32 code = static_cast<Int32>(status);
            return code >= 200 && code <= 299;
        }
    };

    // ========================================================================
    //  Cookie
    // ========================================================================
    /// <summary>类型 <c>SameSiteMode</c>：职责与用法见下列公开成员。</summary>
    enum class SameSiteMode : UInt8
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>Lax</c>。</summary>
        Lax = 1,
        /// <summary>枚举值 <c>Strict</c>。</summary>
        Strict = 2,
        /// <summary>枚举值 <c>Unspecified</c>。</summary>
        Unspecified = 3
    };

    /// <summary>类型 <c>Cookie</c>：职责与用法见下列公开成员。</summary>
    class Cookie
    {
    private:
        /// <summary>保存 <c>name</c> 的状态；类型与取值范围见声明。</summary>
        String name;
        /// <summary>保存 <c>value</c> 的状态；类型与取值范围见声明。</summary>
        String value;
        /// <summary>保存 <c>domain</c> 的状态；类型与取值范围见声明。</summary>
        String domain;
        /// <summary>保存 <c>path</c> 的状态；类型与取值范围见声明。</summary>
        String path;
        /// <summary>保存 <c>comment</c> 的状态；类型与取值范围见声明。</summary>
        String comment;
        /// <summary>保存 <c>expires</c> 的状态；类型与取值范围见声明。</summary>
        Time::DateTime expires;
        /// <summary>保存 <c>hasExpires</c> 的状态；类型与取值范围见声明。</summary>
        bool hasExpires;
        /// <summary>保存 <c>secure</c> 的状态；类型与取值范围见声明。</summary>
        bool secure;
        /// <summary>保存 <c>httpOnly</c> 的状态；类型与取值范围见声明。</summary>
        bool httpOnly;
        /// <summary>保存 <c>sameSite</c> 的状态；类型与取值范围见声明。</summary>
        SameSiteMode sameSite;

    public:
        /// <summary>提供 <c>Cookie</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Cookie()
            : path("/")
            , hasExpires(false)
            , secure(false)
            , httpOnly(false)
            , sameSite(SameSiteMode::Unspecified)
        {}

        /// <summary>提供 <c>Cookie</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="cookieName">其类型与用途由方法签名决定。</param>
        /// <param name="cookieValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Cookie(const String& cookieName, const String& cookieValue)
            : name(cookieName)
            , value(cookieValue)
            , path("/")
            , hasExpires(false)
            , secure(false)
            , httpOnly(false)
            , sameSite(SameSiteMode::Unspecified)
        {
            if (cookieName.IsEmpty())
            {
                Runtime::ThrowHelpers::ThrowArgument("Cookie name cannot be empty", "name");
            }
        }

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const noexcept { return name; }
        /// <summary>提供 <c>Value</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Value() const noexcept { return value; }
        /// <summary>提供 <c>Domain</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Domain() const noexcept { return domain; }
        /// <summary>提供 <c>Path</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Path() const noexcept { return path; }
        /// <summary>提供 <c>Comment</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Comment() const noexcept { return comment; }
        /// <summary>提供 <c>Secure</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Secure() const noexcept { return secure; }
        /// <summary>提供 <c>HttpOnly</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool HttpOnly() const noexcept { return httpOnly; }
        /// <summary>提供 <c>SameSite</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SameSiteMode SameSite() const noexcept { return sameSite; }

        /// <summary>设置 <c>SetValue</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="newValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetValue(const String& newValue) { value = newValue; }
        /// <summary>设置 <c>SetDomain</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="newDomain">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetDomain(const String& newDomain) { domain = newDomain; }
        /// <summary>设置 <c>SetPath</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="newPath">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetPath(const String& newPath) { path = newPath; }
        /// <summary>设置 <c>SetComment</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="newComment">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetComment(const String& newComment) { comment = newComment; }
        /// <summary>设置 <c>SetSecure</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="flag">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetSecure(bool flag) noexcept { secure = flag; }
        /// <summary>设置 <c>SetHttpOnly</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="flag">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetHttpOnly(bool flag) noexcept { httpOnly = flag; }
        /// <summary>设置 <c>SetSameSite</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="mode">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetSameSite(SameSiteMode mode) noexcept { sameSite = mode; }

        /// <summary>设置 <c>SetExpires</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="moment">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetExpires(const Time::DateTime& moment)
        {
            expires = moment;
            hasExpires = true;
        }

        /// <summary>判断当前对象是否具有 <c>HasExpires</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasExpires() const noexcept { return hasExpires; }

        /// <summary>提供 <c>Expires</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Time::DateTime Expires() const noexcept { return expires; }

        /// <summary>判断 <c>IsExpired</c> 描述的条件是否成立。</summary>
        /// <param name="now">当前时间（毫秒）。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsExpired(const Time::DateTime& now) const
        {
            return hasExpires && expires <= now;
        }

        /// <summary>域匹配：精确，或以 '.' 开头的后缀匹配（RFC 6265 §5.1.3 的简化）</summary>
        /// <param name="host">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool DomainMatches(const String& host) const
        {
            if (domain.IsEmpty())
            {
                return true;
            }
            String normalizedHost = host;
            String normalizedDomain = domain;
            if (!normalizedDomain.IsEmpty() && normalizedDomain[0] == '.')
            {
                normalizedDomain = normalizedDomain.SubString(1);
            }
            if (normalizedHost == normalizedDomain)
            {
                return true;
            }
            if (normalizedHost.Length() > normalizedDomain.Length())
            {
                SizeType offset = normalizedHost.Length() - normalizedDomain.Length();
                if (normalizedHost[offset - 1] == '.' &&
                    normalizedHost.SubString(offset) == normalizedDomain)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>生成 "name=value" 形式的请求头片段</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] String ToRequestHeaderValue() const
        {
            return name + String("=") + value;
        }

        /// <summary>生成 Set-Cookie 的值（不含 "Set-Cookie: " 前缀）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] String ToSetCookieHeaderValue() const
        {
            StringBuilder builder;
            builder.Append(name.CStr(), name.Length());
            builder.Append('=');
            builder.Append(value.CStr(), value.Length());
            if (!domain.IsEmpty())
            {
                builder.Append("; Domain=");
                builder.Append(domain.CStr(), domain.Length());
            }
            if (!path.IsEmpty())
            {
                builder.Append("; Path=");
                builder.Append(path.CStr(), path.Length());
            }
            if (hasExpires)
            {
                builder.Append("; Expires=");
                String text = expires.ToString();
                builder.Append(text.CStr(), text.Length());
            }
            if (secure)
            {
                builder.Append("; Secure");
            }
            if (httpOnly)
            {
                builder.Append("; HttpOnly");
            }
            switch (sameSite)
            {
            case SameSiteMode::None: builder.Append("; SameSite=None"); break;
            case SameSiteMode::Lax: builder.Append("; SameSite=Lax"); break;
            case SameSiteMode::Strict: builder.Append("; SameSite=Strict"); break;
            default: break;
            }
            return builder.ToStringMove();
        }
    };

    // ========================================================================
    //  CookieContainer
    // ========================================================================
    /// <summary>类型 <c>CookieContainer</c>：职责与用法见下列公开成员。</summary>
    class CookieContainer
    {
    private:
        /// <summary>保存 <c>cookies</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Cookie> cookies;
        /// <summary>保存 <c>capacity</c> 的状态；类型与取值范围见声明。</summary>
        SizeType capacity;

        /// <summary>提供 <c>NormalizeHost</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="host">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static String NormalizeHost(const String& host)
        {
            StringBuilder builder;
            const SizeType hostLength = host.Length();
            for (SizeType i = 0; i < hostLength; ++i)
            {
                char character = host[i];
                builder.Append((character >= 'A' && character <= 'Z')
                                   ? static_cast<char>(character - 'A' + 'a')
                                   : character);
            }
            return builder.ToStringMove();
        }

    public:
        /// <summary>提供 <c>CookieContainer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="maxCookies">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit CookieContainer(SizeType maxCookies = 300)
            : capacity(maxCookies)
        {}

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return cookies.Count();
        }

        /// <summary>返回 <c>Capacity</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return capacity;
        }

        /// <summary>设置 <c>SetCapacity</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetCapacity(SizeType value) noexcept
        {
            capacity = value;
        }

        /// <summary>添加（同名 + 同域 + 同路径视为替换）</summary>
        /// <param name="cookie">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Add(const Cookie& cookie)
        {
            for (SizeType i = 0; i < cookies.Count(); ++i)
            {
                if (cookies[i].Name() == cookie.Name() && cookies[i].Domain() == cookie.Domain() &&
                    cookies[i].Path() == cookie.Path())
                {
                    cookies[i] = cookie;
                    return;
                }
            }
            if (capacity > 0 && cookies.Count() >= capacity)
            {
                cookies.Erase(cookies.Begin());   // 简单策略：挤掉最早的一条
            }
            cookies.PushBack(cookie);
        }

        /// <summary>移除 <c>Remove</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="domain">其类型与用途由方法签名决定。</param>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Remove(const String& name, const String& domain, const String& path)
        {
            for (SizeType i = 0; i < cookies.Count(); ++i)
            {
                if (cookies[i].Name() == name && cookies[i].Domain() == domain &&
                    cookies[i].Path() == path)
                {
                    cookies.Erase(cookies.Begin() + i);
                    return true;
                }
            }
            return false;
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear()
        {
            cookies.Clear();
        }

        /// <summary>取出适用于某个 URI 的 Cookie（域匹配 + 路径前缀匹配 + 未过期）</summary>
        [[nodiscard]] Collections::List<Cookie> GetCookies(const Uri& uri,
                                                           const Time::DateTime& now) const
        {
            Collections::List<Cookie> result;
            String host = NormalizeHost(uri.Host());
            String path = uri.AbsolutePath();
            for (const Cookie& cookie : cookies)
            {
                if (!cookie.DomainMatches(host))
                {
                    continue;
                }
                if (!cookie.Path().IsEmpty() && !path.StartsWith(cookie.Path()))
                {
                    continue;
                }
                // RFC 6265 §5.1.4 路径边界：`/admin` 的 Cookie 不得发送到
                // `/administrator`（前缀重合但无 '/' 边界）。路径相等、前缀以
                // '/' 结尾、或前缀后首字符是 '/'，三者其一成立才算匹配。
                if (cookie.Path().Length() > 1 &&
                    path.Length() > cookie.Path().Length())
                {
                    const char boundary = path[cookie.Path().Length()];
                    if (cookie.Path()[cookie.Path().Length() - 1] != '/' && boundary != '/')
                    {
                        continue;
                    }
                }
                if (cookie.Secure() && uri.Scheme() != String("https"))
                {
                    continue;
                }
                if (cookie.IsExpired(now))
                {
                    continue;
                }
                result.PushBack(cookie);
            }
            return result;
        }

        /// <summary>生成 Cookie 请求头的值（多个 Cookie 用 "; " 连接）</summary>
        /// <param name="uri">其类型与用途由方法签名决定。</param>
        /// <param name="now">当前时间（毫秒）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String GetCookieHeader(const Uri& uri, const Time::DateTime& now) const
        {
            Collections::List<Cookie> matched = GetCookies(uri, now);
            StringBuilder builder;
            for (SizeType i = 0; i < matched.Count(); ++i)
            {
                if (i > 0)
                {
                    builder.Append("; ");
                }
                String text = matched[i].ToRequestHeaderValue();
                builder.Append(text.CStr(), text.Length());
            }
            return builder.ToStringMove();
        }

        /// <summary>解析 Set-Cookie 头（只处理第一条，多值请分多次调用）</summary>
        /// <param name="uri">其类型与用途由方法签名决定。</param>
        /// <param name="header">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetCookies(const Uri& uri, const String& header)
        {
            if (header.IsEmpty())
            {
                return;
            }
            SizeType firstSemicolon = header.IndexOf(';');
            String pair = firstSemicolon == InvalidIndex ? header : header.SubString(0, firstSemicolon);
            SizeType equals = pair.IndexOf('=');
            if (equals == InvalidIndex)
            {
                return;
            }
            Cookie cookie(pair.SubString(0, equals), pair.SubString(equals + 1));
            cookie.SetDomain(uri.Host());

            SizeType index = firstSemicolon == InvalidIndex ? header.Length() : firstSemicolon;
            const SizeType headerLength = header.Length();
            while (index < headerLength)
            {
                ++index;   // 跳过 ';'
                while (index < header.Length() && header[index] == ' ')
                {
                    ++index;
                }
                SizeType end = header.IndexOf(';', index);
                if (end == InvalidIndex)
                {
                    end = header.Length();
                }
                String attribute = header.SubString(index, end - index);
                index = end;

                SizeType separator = attribute.IndexOf('=');
                String key = separator == InvalidIndex ? attribute : attribute.SubString(0, separator);
                String attributeValue = separator == InvalidIndex ? String()
                                                                  : attribute.SubString(separator + 1);
                String lowerKey = key;
                StringBuilder lowered;
                for (SizeType i = 0; i < lowerKey.Length(); ++i)
                {
                    char character = lowerKey[i];
                    lowered.Append((character >= 'A' && character <= 'Z')
                                       ? static_cast<char>(character - 'A' + 'a')
                                       : character);
                }
                String name = lowered.ToString();
                if (name == String("domain"))
                {
                    cookie.SetDomain(attributeValue);
                }
                else if (name == String("path"))
                {
                    cookie.SetPath(attributeValue);
                }
                else if (name == String("expires"))
                {
                    // RFC 6265 §5.1.1：HTTP-date 解析（初版完全未解析，
                    // Expires=1970 的标准删除语义不生效、Cookie 永不过期）
                    Int64 unixSeconds = 0;
                    if (Net::Http::HttpDate::TryParseUnixSeconds(attributeValue.View(), unixSeconds))
                    {
                        cookie.SetExpires(Time::DateTime::FromUnixTimeSeconds(unixSeconds));
                    }
                }
                else if (name == String("max-age"))
                {
                    // RFC 6265 §5.2.2：非数字忽略；负数立即过期（数值钳制防溢出）
                    Int64 maxAge = 0;
                    bool negative = false;
                    bool valid = !attributeValue.IsEmpty();
                    for (SizeType i = 0; i < attributeValue.Length(); ++i)
                    {
                        const char c = attributeValue[i];
                        if (i == 0 && c == '-')
                        {
                            negative = true;
                            continue;
                        }
                        if (c < '0' || c > '9')
                        {
                            valid = false;
                            break;
                        }
                        if (maxAge < 400000000ll)
                        {
                            maxAge = maxAge * 10 + (c - '0');
                        }
                    }
                    if (valid)
                    {
                        const Time::DateTime now = Time::DateTime::UtcNow();
                        const Int64 signedAge = negative ? -maxAge : maxAge;
                        cookie.SetExpires(now.AddSeconds(signedAge));
                    }
                }
                else if (name == String("secure"))
                {
                    cookie.SetSecure(true);
                }
                else if (name == String("httponly"))
                {
                    cookie.SetHttpOnly(true);
                }
                else if (name == String("samesite"))
                {
                    if (attributeValue == String("None"))
                    {
                        cookie.SetSameSite(SameSiteMode::None);
                    }
                    else if (attributeValue == String("Lax"))
                    {
                        cookie.SetSameSite(SameSiteMode::Lax);
                    }
                    else if (attributeValue == String("Strict"))
                    {
                        cookie.SetSameSite(SameSiteMode::Strict);
                    }
                }
            }
            // RFC 6265 §5.3 第 6 步：Domain 属性与请求主机不 domain-match 时
            // 必须丢弃该 Cookie——否则 evil.com 可通过 Domain=victim.com
            // 向受害站点注入 Cookie（跨域罐注入）
            if (!cookie.Domain().IsEmpty() && !cookie.DomainMatches(uri.Host()))
            {
                return;
            }
            // 已过期的 Cookie（Expires=1970 删除语义 / Max-Age=0）不入容器：
            // 同名旧条目仍被替换（等价于删除语义），新条目不再存活
            if (cookie.IsExpired(Time::DateTime::UtcNow()))
            {
                const Time::DateTime now = Time::DateTime::UtcNow();
                for (SizeType i = 0; i < cookies.Count(); ++i)
                {
                    if (cookies[i].Name() == cookie.Name() &&
                        cookies[i].Domain() == cookie.Domain() &&
                        cookies[i].Path() == cookie.Path())
                    {
                        cookies.Erase(cookies.Begin() + static_cast<ptrdiff_t>(i));
                        break;
                    }
                }
                return;
            }
            Add(cookie);
        }
    };

    // ========================================================================
    //  IPNetwork —— CIDR 网段
    // ========================================================================
    /// <summary>类型 <c>IPNetwork</c>：职责与用法见下列公开成员。</summary>
    class IPNetwork
    {
    private:
        /// <summary>保存 <c>baseAddress</c> 的状态；类型与取值范围见声明。</summary>
        Network::IPAddress baseAddress;
        /// <summary>保存 <c>prefixLength</c> 的状态；类型与取值范围见声明。</summary>
        Int32 prefixLength;

    public:
        /// <summary>提供 <c>IPNetwork</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        IPNetwork()
            : prefixLength(0)
        {}

        /// <summary>提供 <c>IPNetwork</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <param name="prefix">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        IPNetwork(const Network::IPAddress& address, Int32 prefix)
            : baseAddress(address)
            , prefixLength(prefix)
        {
            Int32 maximum = address.IsIPv4() ? 32 : 128;
            if (prefix < 0 || prefix > maximum)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("prefixLength");
            }
            MaskAddress();
        }

        /// <summary>提供 <c>BaseAddress</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Network::IPAddress& BaseAddress() const noexcept
        {
            return baseAddress;
        }

        /// <summary>提供 <c>PrefixLength</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 PrefixLength() const noexcept
        {
            return prefixLength;
        }

        /// <summary>网段的最后一个地址</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Network::IPAddress LastAddress() const
        {
            Byte bytes[16] = {};
            SizeType count = baseAddress.ByteCount();
            for (SizeType i = 0; i < count; ++i)
            {
                bytes[i] = baseAddress.GetBytes()[i];
            }
            for (Int32 bit = prefixLength; bit < static_cast<Int32>(count * 8); ++bit)
            {
                bytes[bit / 8] = static_cast<Byte>(bytes[bit / 8] | (0x80 >> (bit % 8)));
            }
            if (count == 4)
            {
                return Network::IPAddress::FromIPv4(bytes[0], bytes[1], bytes[2], bytes[3]);
            }
            return Network::IPAddress::FromIPv6(bytes);
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="address">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Contains(const Network::IPAddress& address) const
        {
            if (address.IsIPv4() != baseAddress.IsIPv4())
            {
                return false;
            }
            SizeType byteCount = baseAddress.ByteCount();
            const Byte* left = baseAddress.GetBytes();
            const Byte* right = address.GetBytes();
            SizeType fullBytes = static_cast<SizeType>(prefixLength / 8);
            for (SizeType i = 0; i < fullBytes && i < byteCount; ++i)
            {
                if (left[i] != right[i])
                {
                    return false;
                }
            }
            Int32 remainingBits = prefixLength % 8;
            if (remainingBits != 0 && fullBytes < byteCount)
            {
                Byte mask = static_cast<Byte>(0xFF << (8 - remainingBits));
                if ((left[fullBytes] & mask) != (right[fullBytes] & mask))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>尝试完成 <c>TryParse</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryParse(const String& text)
        {
            SizeType slash = text.IndexOf('/');
            String addressText = slash == InvalidIndex ? text : text.SubString(0, slash);
            Network::IPAddress address;
            std::string addressStd(addressText.Data(), addressText.Length());
            if (!Network::IPAddress::TryParse(addressStd.c_str(), address))
            {
                return false;
            }
            Int32 prefix = address.IsIPv4() ? 32 : 128;
            if (slash != InvalidIndex)
            {
                String prefixText = text.SubString(slash + 1);
                if (prefixText.IsEmpty())
                {
                    return false;
                }
                Int32 parsed = 0;
                for (SizeType i = 0; i < prefixText.Length(); ++i)
                {
                    char character = prefixText[i];
                    if (character < '0' || character > '9')
                    {
                        return false;
                    }
                    parsed = parsed * 10 + (character - '0');
                    if (parsed > 128)
                    {
                        return false;
                    }
                }
                prefix = parsed;
            }
            Int32 maximum = address.IsIPv4() ? 32 : 128;
            if (prefix < 0 || prefix > maximum)
            {
                return false;
            }
            baseAddress = address;
            prefixLength = prefix;
            MaskAddress();
            return true;
        }

        /// <summary>尝试完成 <c>TryParse</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="network">其类型与用途由方法签名决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] static bool TryParse(const String& text, IPNetwork& network)
        {
            IPNetwork parsed;
            if (!parsed.TryParse(text))
            {
                return false;
            }
            network = parsed;
            return true;
        }

        /// <summary>从输入构造或解析出 <c>Parse</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static IPNetwork Parse(const String& text)
        {
            IPNetwork network;
            if (!network.TryParse(text))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return network;
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            String address = baseAddress.ToString();
            builder.Append(address.CStr(), address.Length());
            builder.Append('/');
            builder.Append(static_cast<Int64>(prefixLength));
            return builder.ToStringMove();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const IPNetwork& other) const noexcept
        {
            return prefixLength == other.prefixLength && baseAddress == other.baseAddress;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const IPNetwork& other) const noexcept
        {
            return !(*this == other);
        }

        /// <summary>子网掩码（网络位 1、主机位 0）</summary>
        /// <returns>掩码地址。</returns>
        [[nodiscard]] Network::IPAddress Mask() const
        {
            Byte bytes[16] = {};
            SizeType count = baseAddress.ByteCount();
            for (SizeType i = 0; i < count; ++i)
            {
                SizeType bitStart = i * 8;
                if (prefixLength >= static_cast<Int32>(bitStart + 8))
                {
                    bytes[i] = 0xFF;
                }
                else if (prefixLength <= static_cast<Int32>(bitStart))
                {
                    bytes[i] = 0x00;
                }
                else
                {
                    Int32 keep = prefixLength - static_cast<Int32>(bitStart);
                    bytes[i] = static_cast<Byte>(static_cast<UInt32>(0xFF) << (8 - keep));
                }
            }
            if (count == 4)
            {
                return Network::IPAddress::FromIPv4(bytes[0], bytes[1], bytes[2], bytes[3]);
            }
            return Network::IPAddress::FromIPv6(bytes, baseAddress.ScopeId());
        }

        /// <summary>地址容量（含网络地址与广播地址）</summary>
        /// <param name="count">输出：地址个数。</param>
        /// <returns>能用 UInt64 表示时 true（IPv6 大前缀为 false）。</returns>
        [[nodiscard]] bool TryGetAddressCount(UInt64& count) const noexcept
        {
            Int32 maximum = baseAddress.IsIPv4() ? 32 : 128;
            Int32 hostBits = maximum - prefixLength;
            if (hostBits < 0 || hostBits >= 64)
            {
                return false;
            }
            count = 1ull << hostBits;
            return true;
        }

        /// <summary>是否完全包含另一个网段</summary>
        /// <param name="other">另一个网段。</param>
        /// <returns>包含时 true。</returns>
        [[nodiscard]] bool Contains(const IPNetwork& other) const
        {
            if (other.prefixLength < prefixLength)
            {
                return false;
            }
            return Contains(other.baseAddress);
        }

        /// <summary>两个网段是否有交集</summary>
        /// <param name="other">另一个网段。</param>
        /// <returns>有交集时 true。</returns>
        [[nodiscard]] bool Overlaps(const IPNetwork& other) const
        {
            return Contains(other) || other.Contains(*this);
        }

        /// <summary>切分成指定前缀的等长网段（单次最多 65536 个）</summary>
        /// <param name="newPrefix">目标前缀（不小于当前前缀）。</param>
        /// <returns>网段列表。</returns>
        [[nodiscard]] Collections::List<IPNetwork> Split(Int32 newPrefix) const
        {
            Int32 maximum = baseAddress.IsIPv4() ? 32 : 128;
            if (newPrefix < prefixLength || newPrefix > maximum)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("newPrefix");
            }
            Int32 extraBits = newPrefix - prefixLength;
            if (extraBits >= 17)
            {
                Runtime::ThrowHelpers::ThrowArgument(
                    "splitting would produce more than 65536 networks", "newPrefix");
            }
            SizeType pieces = static_cast<SizeType>(1) << extraBits;
            SizeType byteCount = baseAddress.ByteCount();
            Collections::List<IPNetwork> result;
            for (SizeType index = 0; index < pieces; ++index)
            {
                Byte bytes[16] = {};
                for (SizeType i = 0; i < byteCount; ++i)
                {
                    bytes[i] = baseAddress.GetBytes()[i];
                }
                for (Int32 bit = 0; bit < extraBits; ++bit)
                {
                    if (((index >> (extraBits - 1 - bit)) & 1U) == 0)
                    {
                        continue;
                    }
                    SizeType absoluteBit = static_cast<SizeType>(prefixLength) +
                                           static_cast<SizeType>(bit);
                    SizeType byteIndex = absoluteBit / 8;
                    if (byteIndex >= byteCount)
                    {
                        break;
                    }
                    bytes[byteIndex] = static_cast<Byte>(bytes[byteIndex] |
                                                        (0x80 >> (absoluteBit % 8)));
                }
                const Network::IPAddress candidate(baseAddress.Family(), bytes, byteCount,
                                                   baseAddress.ScopeId());
                result.Add(IPNetwork(candidate, newPrefix));
            }
            return result;
        }

        /// <summary>由地址区间反推最小覆盖网段</summary>
        /// <param name="first">起始地址。</param>
        /// <param name="last">结束地址。</param>
        /// <returns>覆盖两者的最小网段。</returns>
        [[nodiscard]] static IPNetwork FromRange(const Network::IPAddress& first,
                                                 const Network::IPAddress& last)
        {
            if (first.IsIPv4() != last.IsIPv4())
            {
                Runtime::ThrowHelpers::ThrowArgument("address family mismatch", "first/last");
            }
            SizeType byteCount = first.ByteCount();
            Int32 prefix = 0;
            for (SizeType i = 0; i < byteCount; ++i)
            {
                Byte difference = static_cast<Byte>(first.GetBytes()[i] ^ last.GetBytes()[i]);
                if (difference == 0)
                {
                    prefix += 8;
                    continue;
                }
                Int32 bit = 0;
                while (((difference >> (7 - bit)) & 1U) == 0)
                {
                    ++bit;
                }
                prefix += bit;
                break;
            }
            return IPNetwork(first, prefix);
        }

    private:
        /// <summary>把主机位清零，得到网段基址（192.168.1.77/24 → 192.168.1.0/24）</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        void MaskAddress()
        {
            Byte bytes[16] = {};
            SizeType count = baseAddress.ByteCount();
            for (SizeType i = 0; i < count; ++i)
            {
                bytes[i] = baseAddress.GetBytes()[i];
            }
            for (Int32 bit = prefixLength; bit < static_cast<Int32>(count * 8); ++bit)
            {
                bytes[bit / 8] = static_cast<Byte>(bytes[bit / 8] & ~(0x80 >> (bit % 8)));
            }
            if (count == 4)
            {
                baseAddress = Network::IPAddress::FromIPv4(bytes[0], bytes[1], bytes[2], bytes[3]);
            }
            else
            {
                baseAddress = Network::IPAddress::FromIPv6(bytes);
            }
        }
    };
}  // namespace ASL::Net
