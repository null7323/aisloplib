#pragma once

// ============================================================================
//  ASL/Net/Http/HttpServerCodec.h
//  无状态 HTTP/1.1 请求解析与响应序列化；不负责 socket 和连接调度。
// ============================================================================

#include "HttpClient.h"
#include "../../Collections/Span.h"
#include <cstring>
#include <cstdlib>
#include <limits>

namespace ASL::Net::Http
{
    /// <summary>类型 <c>HttpParseError</c>：职责与用法见下列公开成员。</summary>
    enum class HttpParseError : UInt8
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>NeedMoreData</c>。</summary>
        NeedMoreData,
        /// <summary>枚举值 <c>InvalidRequestLine</c>。</summary>
        InvalidRequestLine,
        /// <summary>枚举值 <c>InvalidHeader</c>。</summary>
        InvalidHeader,
        /// <summary>枚举值 <c>ConflictingContentLength</c>。</summary>
        ConflictingContentLength,
        /// <summary>枚举值 <c>InvalidContentLength</c>。</summary>
        InvalidContentLength,
        /// <summary>枚举值 <c>BodyTooLarge</c>。</summary>
        BodyTooLarge,
        /// <summary>枚举值 <c>HeaderTooLarge</c>。</summary>
        HeaderTooLarge
    };

    /// <summary>类型 <c>HttpParseResult</c>：职责与用法见下列公开成员。</summary>
    struct HttpParseResult final
    {
        /// <summary>字段 <c>Error</c>：保存所属类型的状态。</summary>
        HttpParseError Error = HttpParseError::None;
        /// <summary>字段 <c>Consumed</c>：保存所属类型的状态。</summary>
        SizeType Consumed = 0;
        /// <summary>字段 <c>Complete</c>：保存所属类型的状态。</summary>
        bool Complete = false;

        /// <summary>函数 <c>Succeeded</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool Succeeded() const noexcept
        {
            return Error == HttpParseError::None && Complete;
        }
        /// <summary>函数 <c>NeedMore</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool NeedMore() const noexcept
        {
            return Error == HttpParseError::NeedMoreData;
        }
    };

    /// <summary>类型 <c>HttpServerRequest</c>：职责与用法见下列公开成员。</summary>
    struct HttpServerRequest final
    {
        /// <summary>字段 <c>Method</c>：保存所属类型的状态。</summary>
        HttpMethod Method;
        /// <summary>字段 <c>Target</c>：保存所属类型的状态。</summary>
        String Target;
        /// <summary>字段 <c>Version</c>：保存所属类型的状态。</summary>
        String Version;
        /// <summary>字段 <c>Headers</c>：保存所属类型的状态。</summary>
        HttpHeaders Headers;
        /// <summary>字段 <c>Body</c>：保存所属类型的状态。</summary>
        Collections::List<Byte> Body;

        /// <summary>函数 <c>Path</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] String Path() const
        {
            const SizeType query = Target.IndexOf('?');
            return query == InvalidIndex ? Target : Target.SubString(0, query);
        }
        /// <summary>函数 <c>Query</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] String Query() const
        {
            const SizeType query = Target.IndexOf('?');
            return query == InvalidIndex ? String() : Target.SubString(query + 1);
        }
        /// <summary>函数 <c>HasBody</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool HasBody() const noexcept { return !Body.IsEmpty(); }
        /// <summary>函数 <c>BodyAsString</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] String BodyAsString() const
        {
            return String(reinterpret_cast<const char*>(Body.Data()), Body.Count());
        }
    };

    /// <summary>类型 <c>HttpRequestParser</c>：职责与用法见下列公开成员。</summary>
    class HttpRequestParser final
    {
    private:
        SizeType maxHeaderBytes;

        [[nodiscard]] static bool EqualsIgnoreCase(const String& left,
                                                   const char* right) noexcept
        {
            const SizeType length = std::strlen(right);
            if (left.Length() != length) { return false; }
            for (SizeType i = 0; i < length; ++i)
            {
                char a = left[i];
                char b = right[i];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }

        SizeType maxBodyBytes;

        [[nodiscard]] static SizeType FindCrlf(const Byte* data, SizeType length,
                                                SizeType start) noexcept
        {
            for (SizeType i = start; i + 1 < length; ++i)
            {
                if (data[i] == static_cast<Byte>('\r') &&
                    data[i + 1] == static_cast<Byte>('\n')) { return i; }
            }
            return InvalidIndex;
        }

        [[nodiscard]] static String AsString(const Byte* data, SizeType length)
        {
            return String(reinterpret_cast<const char*>(data), length);
        }

        [[nodiscard]] static String Trim(const String& text)
        {
            SizeType first = 0;
            while (first < text.Length() && (text[first] == ' ' || text[first] == '\t')) { ++first; }
            SizeType last = text.Length();
            while (last > first && (text[last - 1] == ' ' || text[last - 1] == '\t')) { --last; }
            return text.SubString(first, last - first);
        }

        /// <summary>校验 RFC7230 token 字符（方法名与头字段名）。</summary>
        [[nodiscard]] static bool IsTokenChar(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                   (ch >= '0' && ch <= '9') || ch == '!' || ch == '#' || ch == '$' ||
                   ch == '%' || ch == '&' || ch == '\'' || ch == '*' || ch == '+' ||
                   ch == '-' || ch == '.' || ch == '^' || ch == '_' || ch == '`' ||
                   ch == '|' || ch == '~';
        }

        /// <summary>校验整段文本是否为非空 token。</summary>
        [[nodiscard]] static bool IsToken(const String& text) noexcept
        {
            if (text.IsEmpty()) { return false; }
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (!IsTokenChar(text[i])) { return false; }
            }
            return true;
        }

        /// <summary>校验头值中无控制字符（允许 HTAB）。</summary>
        [[nodiscard]] static bool IsSafeFieldValue(const String& value) noexcept
        {
            for (SizeType i = 0; i < value.Length(); ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(value[i]);
                if ((ch < 0x20 && ch != '\t') || ch == 0x7F) { return false; }
            }
            return true;
        }

        /// <summary>校验 HTTP 版本格式（HTTP/数字.数字）。</summary>
        [[nodiscard]] static bool IsHttpVersion(const String& version) noexcept
        {
            if (version.Length() < 8 || !version.StartsWith(String("HTTP/"))) { return false; }
            SizeType i = 5;
            const SizeType digitStart = i;
            while (i < version.Length() && version[i] >= '0' && version[i] <= '9') { ++i; }
            if (i == digitStart || i >= version.Length() || version[i] != '.') { return false; }
            ++i;
            const SizeType minorStart = i;
            while (i < version.Length() && version[i] >= '0' && version[i] <= '9') { ++i; }
            return i == version.Length() && i > minorStart;
        }

    public:
        /// <summary>构造 <c>HttpRequestParser</c>：按参数初始化实例。</summary>
        /// <param name="headerLimit">输入参数 <c>headerLimit</c>。</param>
        /// <param name="bodyLimit">输入参数 <c>bodyLimit</c>。</param>
        explicit HttpRequestParser(SizeType headerLimit = 32 * 1024,
                                   SizeType bodyLimit = 8 * 1024 * 1024) noexcept
            : maxHeaderBytes(headerLimit), maxBodyBytes(bodyLimit)
        {}

        /// <summary>函数 <c>MaxHeaderBytes</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType MaxHeaderBytes() const noexcept { return maxHeaderBytes; }
        /// <summary>函数 <c>MaxBodyBytes</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType MaxBodyBytes() const noexcept { return maxBodyBytes; }

        /// <summary>函数 <c>TryParse</c>：按参数完成对应操作。</summary>
        /// <param name="input">输入参数 <c>input</c>。</param>
        /// <param name="request">输入参数 <c>request</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] HttpParseResult TryParse(Collections::Span<const Byte> input,
                                                HttpServerRequest& request) const
        {
            HttpParseResult result;
            const Byte* data = input.Data();
            const SizeType length = input.Count();
            if (data == nullptr && length != 0)
            {
                result.Error = HttpParseError::InvalidRequestLine;
                return result;
            }
            const SizeType requestLineEnd = FindCrlf(data, length, 0);
            if (requestLineEnd == InvalidIndex)
            {
                result.Error = length > maxHeaderBytes ? HttpParseError::HeaderTooLarge
                                                        : HttpParseError::NeedMoreData;
                return result;
            }
            if (requestLineEnd > maxHeaderBytes)
            {
                result.Error = HttpParseError::HeaderTooLarge;
                return result;
            }
            const String line = AsString(data, requestLineEnd);
            const SizeType firstSpace = line.IndexOf(' ');
            const SizeType secondSpace = firstSpace == InvalidIndex
                                             ? InvalidIndex : line.IndexOf(' ', firstSpace + 1);
            if (firstSpace == InvalidIndex || secondSpace == InvalidIndex || firstSpace == 0 ||
                secondSpace <= firstSpace + 1)
            {
                result.Error = HttpParseError::InvalidRequestLine;
                return result;
            }
            const String method = line.SubString(0, firstSpace);
            const String target = line.SubString(firstSpace + 1, secondSpace - firstSpace - 1);
            const String version = line.SubString(secondSpace + 1);
            if (!IsHttpVersion(version) || target.IsEmpty() || !IsToken(method))
            {
                result.Error = HttpParseError::InvalidRequestLine;
                return result;
            }
            for (SizeType i = 0; i < target.Length(); ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(target[i]);
                if (ch <= 0x20 || ch == 0x7F)
                {
                    result.Error = HttpParseError::InvalidRequestLine;
                    return result;
                }
            }

            SizeType cursor = requestLineEnd + 2;
            SizeType contentLength = 0;
            bool hasContentLength = false;
            bool hasTransferEncoding = false;
            HttpHeaders headers;
            while (true)
            {
                const SizeType lineEnd = FindCrlf(data, length, cursor);
                if (lineEnd == InvalidIndex)
                {
                    result.Error = length > maxHeaderBytes ? HttpParseError::HeaderTooLarge
                                                            : HttpParseError::NeedMoreData;
                    return result;
                }
                if (lineEnd - requestLineEnd > maxHeaderBytes)
                {
                    result.Error = HttpParseError::HeaderTooLarge;
                    return result;
                }
                if (lineEnd == cursor)
                {
                    cursor += 2;
                    break;
                }
                const String header = AsString(data + cursor, lineEnd - cursor);
                const SizeType colon = header.IndexOf(':');
                if (colon == InvalidIndex || colon == 0)
                {
                    result.Error = HttpParseError::InvalidHeader;
                    return result;
                }
                const String name = header.SubString(0, colon);
                if (!IsToken(name))
                {
                    result.Error = HttpParseError::InvalidHeader;
                    return result;
                }
                const String value = Trim(header.SubString(colon + 1));
                if (!IsSafeFieldValue(value))
                {
                    result.Error = HttpParseError::InvalidHeader;
                    return result;
                }
                headers.Add(name, value);
                if (EqualsIgnoreCase(name, "Transfer-Encoding"))
                {
                    hasTransferEncoding = true;
                }
                else if (EqualsIgnoreCase(name, "Content-Length"))
                {
                    bool digitsOnly = !value.IsEmpty() && value.Length() <= 19;
                    unsigned long long parsed = 0;
                    for (SizeType i = 0; digitsOnly && i < value.Length(); ++i)
                    {
                        if (value[i] < '0' || value[i] > '9') { digitsOnly = false; break; }
                        parsed = parsed * 10ull + static_cast<unsigned long long>(value[i] - '0');
                        if (parsed > static_cast<unsigned long long>((std::numeric_limits<SizeType>::max)()))
                        {
                            digitsOnly = false;
                        }
                    }
                    if (!digitsOnly)
                    {
                        result.Error = HttpParseError::InvalidContentLength;
                        return result;
                    }
                    const SizeType valueLength = static_cast<SizeType>(parsed);
                    if (hasContentLength && valueLength != contentLength)
                    {
                        result.Error = HttpParseError::ConflictingContentLength;
                        return result;
                    }
                    contentLength = valueLength;
                    hasContentLength = true;
                }
                cursor = lineEnd + 2;
            }
            // 请求走私防护：HTTP/1.1 同时出现 Transfer-Encoding 与 Content-Length，
            // 或使用尚未支持解码的 Transfer-Encoding，均直接拒绝而不是猜测边界。
            if (hasTransferEncoding)
            {
                result.Error = hasContentLength ? HttpParseError::ConflictingContentLength
                                                : HttpParseError::InvalidHeader;
                return result;
            }
            if (contentLength > maxBodyBytes)
            {
                result.Error = HttpParseError::BodyTooLarge;
                return result;
            }
            if (length - cursor < contentLength)
            {
                result.Error = HttpParseError::NeedMoreData;
                return result;
            }

            HttpServerRequest parsed;
            parsed.Method = HttpMethod(method);
            parsed.Target = target;
            parsed.Version = version;
            parsed.Headers = std::move(headers);
            if (contentLength != 0)
            {
                parsed.Body.PushRange(data + cursor, contentLength);
            }
            request = std::move(parsed);
            result.Consumed = cursor + contentLength;
            result.Complete = true;
            return result;
        }
    };

    /// <summary>类型 <c>HttpResponseWriter</c>：职责与用法见下列公开成员。</summary>
    class HttpResponseWriter final
    {
    public:
        /// <summary>构造 <c>HttpResponseWriter</c>：按参数初始化实例。</summary>
        HttpResponseWriter() = delete;

        /// <summary>校验响应头名是否为合法 token。</summary>
        [[nodiscard]] static bool IsHeaderToken(const String& name) noexcept
        {
            if (name.IsEmpty()) { return false; }
            for (SizeType i = 0; i < name.Length(); ++i)
            {
                const char ch = name[i];
                const bool ok = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                                (ch >= '0' && ch <= '9') || ch == '!' || ch == '#' ||
                                ch == '$' || ch == '%' || ch == '&' || ch == '\'' ||
                                ch == '*' || ch == '+' || ch == '-' || ch == '.' ||
                                ch == '^' || ch == '_' || ch == '`' || ch == '|' || ch == '~';
                if (!ok) { return false; }
            }
            return true;
        }

        /// <summary>校验响应头值/原因短语中无 CR、LF 与 NUL。</summary>
        [[nodiscard]] static bool IsSafeValue(const String& value) noexcept
        {
            for (SizeType i = 0; i < value.Length(); ++i)
            {
                const char ch = value[i];
                if (ch == '\r' || ch == '\n' || ch == '\0') { return false; }
            }
            return true;
        }

        /// <summary>序列化并写出 HTTP 响应，拒绝头注入与响应拆分。</summary>
        /// <param name="response">待写出的响应。</param>
        /// <param name="output">输出字节缓冲。</param>
        /// <returns>写出成功返回 true；状态行或响应头含非法字符返回 false。</returns>
        [[nodiscard]] static bool TryWrite(const HttpResponseMessage& response,
                                           Collections::List<Byte>& output)
        {
            const String version = response.Version.IsEmpty() ? String("1.1") : response.Version;
            const String reason = response.ReasonPhrase.IsEmpty()
                                      ? String(HttpReasonPhrase::Of(response.StatusCode))
                                      : response.ReasonPhrase;
            // 响应拆分防护：版本、原因短语与每个响应头都必须不含 CR/LF/NUL。
            if (!IsSafeValue(version) || !IsSafeValue(reason)) { return false; }
            for (const auto& entry : response.Headers.Entries())
            {
                if (!IsHeaderToken(entry.first) || !IsSafeValue(entry.second)) { return false; }
            }
            StringBuilder head;
            head.Append("HTTP/");
            head.Append(version);
            head.Append(' ');
            head.Append(static_cast<Int64>(response.StatusCode));
            head.Append(' ');
            head.Append(reason);
            head.Append("\r\n");

            Collections::List<Byte> body;
            if (response.Content != nullptr && response.StatusCode != 204 && response.StatusCode != 304)
            {
                (void)response.Content->TryGetBytes(body);
            }
            for (const auto& entry : response.Headers.Entries())
            {
                head.Append(entry.first);
                head.Append(": ");
                head.Append(entry.second);
                head.Append("\r\n");
            }
            if (!response.Headers.Contains(String("Content-Length")))
            {
                head.Append("Content-Length: ");
                head.Append(static_cast<Int64>(body.Count()));
                head.Append("\r\n");
            }
            head.Append("\r\n");
            output.PushRange(reinterpret_cast<const Byte*>(head.Data()), head.Length());
            if (!body.IsEmpty()) { output.PushRange(body.Data(), body.Count()); }
            return true;
        }
    };
}
