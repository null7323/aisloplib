#pragma once

// ============================================================================
//  ASL/WebUi/WebApp.h
//  用 ASL 编写 WebUI 程序的瘦应用层：
//    * WebResponse —— 值语义响应（HTML/JSON/文本/文件/重定向/错误页/自定义头）
//    * WebCookie / WebJson —— Cookie 与 JSON 文本辅助
//    * WebApp —— 哈希表 O(1) 精确路由 + 参数路径 + 通配符 + 中间件 + 静态文件
//    * ToHttpResponse() —— 桥接到 Net::Http::HttpResponseMessage
//
//  网络监听与线程模型留给调用方；本模块只负责“请求 → 页面/接口响应”。
// ============================================================================

#include "../Core/Delegate.h"
#include "../Core/PerfKernelCommon.h"
#include "../Collections/Dictionary.h"
#include "../IO/File.h"
#include "../Runtime/Convert.h"
#include "../Net/Http/HttpClient.h"
#include "../Net/Http/HttpServerCodec.h"
#include "../Net/Http/PercentEncoding.h"
#include "Controls.h"

#include <utility>

namespace ASL::WebUi
{
    /// <summary>HTTP Cookie 描述，可写入 Set-Cookie 响应头。</summary>
    struct WebCookie final
    {
        /// <summary>Cookie 名称。</summary>
        String Name;
        /// <summary>Cookie 值（写出时做百分号编码）。</summary>
        String Value;
        /// <summary>作用路径；为空时不写 Path 属性。</summary>
        String Path;
        /// <summary>作用域名；为空时不写 Domain 属性。</summary>
        String Domain;
        /// <summary>SameSite 属性（Lax / Strict / None）；为空时不写。</summary>
        String SameSite = String("Lax");
        /// <summary>有效期（秒）；负数表示会话 Cookie。</summary>
        Int32 MaxAge = -1;
        /// <summary>是否禁止脚本读取。</summary>
        bool HttpOnly = true;
        /// <summary>是否仅通过 HTTPS 发送。</summary>
        bool Secure = false;

        /// <summary>生成 Set-Cookie 头的值。</summary>
        /// <returns>可直接作为 Set-Cookie 头写入的文本文本；非法名称或属性返回空串。</returns>
        [[nodiscard]] String ToHeader() const
        {
            auto isToken = [](StringView text) -> bool
            {
                if (text.IsEmpty()) { return false; }
                for (SizeType i = 0; i < text.Length(); ++i)
                {
                    const char ch = text[i];
                    const bool ok = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                                    (ch >= '0' && ch <= '9') || ch == '!' || ch == '#' ||
                                    ch == '$' || ch == '%' || ch == '&' || ch == '\'' ||
                                    ch == '*' || ch == '+' || ch == '-' || ch == '.' ||
                                    ch == '^' || ch == '_' || ch == '`' || ch == '|' || ch == '~';
                    if (!ok) { return false; }
                }
                return true;
            };
            auto isAttrSafe = [](StringView text, bool allowLettersOnly) -> bool
            {
                if (text.IsEmpty()) { return false; }
                for (SizeType i = 0; i < text.Length(); ++i)
                {
                    const char ch = text[i];
                    if (static_cast<unsigned char>(ch) < 0x20 || ch == 0x7F || ch == ';' || ch == ',') { return false; }
                    if (allowLettersOnly && !((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z'))) { return false; }
                }
                return true;
            };
            // 属性注入防护：名称必须是 token；Path/Domain/SameSite 禁止分号、
            // 控制字符与逗号（分号会被浏览器当成新属性）。
            if (!isToken(StringView(Name))) { return String(); }
            StringBuilder out;
            out.Append(StringView(Name));
            out.Append('=');
            out.Append(Net::Http::PercentEncoding::Encode(StringView(Value)));
            if (!Path.IsEmpty() && isAttrSafe(StringView(Path), false))
            {
                out.Append("; Path=");
                out.Append(StringView(Path));
            }
            if (!Domain.IsEmpty() && isAttrSafe(StringView(Domain), false))
            {
                out.Append("; Domain=");
                out.Append(StringView(Domain));
            }
            if (MaxAge >= 0)
            {
                out.Append("; Max-Age=");
                out.Append(MaxAge);
            }
            if (HttpOnly)
            {
                out.Append("; HttpOnly");
            }
            if (Secure)
            {
                out.Append("; Secure");
            }
            if (!SameSite.IsEmpty() && SameSite.Length() <= 10 && isAttrSafe(StringView(SameSite), true))
            {
                out.Append("; SameSite=");
                out.Append(StringView(SameSite));
            }
            return out.ToStringMove();
        }
    };

    /// <summary>应用层 HTTP 响应（值语义）。</summary>
    struct WebResponse final
    {
    private:
        /// <summary>响应头名合法性：必须是 RFC7230 token，禁止空白与分隔符。</summary>
        [[nodiscard]] static bool IsSafeHeaderName(StringView name) noexcept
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

        /// <summary>响应头值合法性：禁止 CR、LF 与 NUL，防止响应拆分注入。</summary>
        [[nodiscard]] static bool IsSafeHeaderValue(StringView value) noexcept
        {
            for (SizeType i = 0; i < value.Length(); ++i)
            {
                const char ch = value[i];
                if (ch == '\r' || ch == '\n' || ch == '\0') { return false; }
            }
            return true;
        }

    public:
        /// <summary>状态码。</summary>
        Int32 StatusCode = 200;
        /// <summary>Content-Type。</summary>
        String ContentType = String("text/html; charset=utf-8");
        /// <summary>响应正文。</summary>
        String Body;
        /// <summary>重定向目标（非空时写入 Location 头）。</summary>
        String Location;
        /// <summary>附加响应头（不含 Content-Type 与 Location）。</summary>
        Collections::List<std::pair<String, String>> Headers;

        /// <summary>判断是否存在指定响应头（忽略大小写）。</summary>
        /// <param name="name">响应头名称。</param>
        /// <returns>存在时返回 true。</returns>
        [[nodiscard]] bool HasHeader(StringView name) const noexcept
        {
            return FindHeader(name) != InvalidIndex;
        }

        /// <summary>读取指定响应头的值（忽略大小写）。</summary>
        /// <param name="name">响应头名称。</param>
        /// <returns>找到时返回其值，否则返回空串。</returns>
        [[nodiscard]] String GetHeader(StringView name) const
        {
            const SizeType index = FindHeader(name);
            return index == InvalidIndex ? String() : Headers[static_cast<SizeType>(index)].second;
        }

        /// <summary>覆盖或追加响应头（忽略大小写）。</summary>
        /// <param name="name">响应头名称。</param>
        /// <param name="value">响应头值。</param>
        /// <returns>自身引用，便于链式设置。</returns>
        WebResponse& SetHeader(StringView name, StringView value)
        {
            if (!IsSafeHeaderName(name) || !IsSafeHeaderValue(value)) { return *this; }
            const SizeType index = FindHeader(name);
            if (index == InvalidIndex)
            {
                Headers.Add(std::make_pair(String(name), String(value)));
            }
            else
            {
                Headers[static_cast<SizeType>(index)].second = String(value);
            }
            return *this;
        }

        /// <summary>追加同名响应头（允许重复头）。</summary>
        /// <param name="name">响应头名称。</param>
        /// <param name="value">响应头值。</param>
        /// <returns>自身引用。</returns>
        WebResponse& AddHeader(StringView name, StringView value)
        {
            if (!IsSafeHeaderName(name) || !IsSafeHeaderValue(value)) { return *this; }
            Headers.Add(std::make_pair(String(name), String(value)));
            return *this;
        }

        /// <summary>写入 Set-Cookie 头。</summary>
        /// <param name="cookie">Cookie 描述。</param>
        /// <returns>自身引用。</returns>
        WebResponse& SetCookie(const WebCookie& cookie)
        {
            return AddHeader(StringView("Set-Cookie"), StringView(cookie.ToHeader()));
        }

        /// <summary>构造 HTML 响应。</summary>
        /// <param name="body">HTML 片段或完整文档。</param>
        /// <param name="status">状态码（默认 200）。</param>
        /// <returns>响应值。</returns>
        [[nodiscard]] static WebResponse Html(const String& body, Int32 status = 200)
        {
            WebResponse response;
            response.StatusCode = status;
            response.Body = body;
            return response;
        }

        /// <summary>构造 JSON 响应。</summary>
        /// <param name="json">JSON 文本。</param>
        /// <param name="status">状态码（默认 200）。</param>
        /// <returns>响应值。</returns>
        [[nodiscard]] static WebResponse Json(const String& json, Int32 status = 200)
        {
            WebResponse response;
            response.StatusCode = status;
            response.ContentType = String("application/json; charset=utf-8");
            response.Body = json;
            return response;
        }

        /// <summary>构造纯文本响应。</summary>
        /// <param name="text">纯文本内容。</param>
        /// <param name="status">状态码（默认 200）。</param>
        /// <returns>响应值。</returns>
        [[nodiscard]] static WebResponse Text(const String& text, Int32 status = 200)
        {
            WebResponse response;
            response.StatusCode = status;
            response.ContentType = String("text/plain; charset=utf-8");
            response.Body = text;
            return response;
        }

        /// <summary>构造 CSS 样式表响应。</summary>
        /// <param name="css">CSS 文本。</param>
        /// <returns>响应值。</returns>
        [[nodiscard]] static WebResponse Css(const String& css)
        {
            WebResponse response = Text(css);
            response.ContentType = String("text/css; charset=utf-8");
            return response;
        }

        /// <summary>构造 JavaScript 脚本响应。</summary>
        /// <param name="script">脚本文本。</param>
        /// <returns>响应值。</returns>
        [[nodiscard]] static WebResponse JavaScript(const String& script)
        {
            WebResponse response = Text(script);
            response.ContentType = String("application/javascript; charset=utf-8");
            return response;
        }

        /// <summary>构造二进制字节响应。</summary>
        /// <param name="bytes">原始字节。</param>
        /// <param name="contentType">MIME 类型。</param>
        /// <param name="status">状态码（默认 200）。</param>
        /// <returns>响应值。</returns>
        [[nodiscard]] static WebResponse Bytes(
            const Collections::List<Byte>& bytes,
            StringView contentType = StringView("application/octet-stream"),
            Int32 status = 200)
        {
            WebResponse response;
            response.StatusCode = status;
            response.ContentType = String(contentType);
            response.Body = String(reinterpret_cast<const char*>(bytes.Data()), bytes.Count());
            return response;
        }

        /// <summary>从磁盘读取文件并构造下载响应；文件不存在返回 404。</summary>
        /// <param name="filePath">文件路径。</param>
        /// <param name="contentType">MIME 类型；为空时按扩展名推断。</param>
        /// <returns>响应值。</returns>
        [[nodiscard]] static WebResponse File(const String& filePath,
                                              StringView contentType = StringView());

        /// <summary>构造重定向响应。</summary>
        /// <param name="target">目标路径。</param>
        /// <param name="status">状态码（默认 302）。</param>
        /// <returns>响应值。</returns>
        [[nodiscard]] static WebResponse Redirect(const String& target,
                                                  Int32 status = 302)
        {
            WebResponse response;
            response.StatusCode = status;
            response.Location = target;
            response.Body = String("redirect: ") + target;
            return response;
        }

        /// <summary>构造无内容响应（204）。</summary>
        /// <returns>响应值。</returns>
        [[nodiscard]] static WebResponse NoContent()
        {
            WebResponse response;
            response.StatusCode = 204;
            response.Body.Clear();
            return response;
        }

        /// <summary>构造常见错误页响应（HTML）。</summary>
        /// <param name="status">HTTP 状态码。</param>
        /// <param name="message">错误说明。</param>
        /// <returns>响应值。</returns>
        [[nodiscard]] static WebResponse Error(Int32 status, StringView message)
        {
            return Html(Controls::Page(
                            Runtime::Convert::ToString(status) + String(" ") + String(message),
                            Html::TextElement(StringView("h1"),
                                              Runtime::Convert::ToString(status) + String(" ") + String(message)) +
                                Controls::Paragraph(message)),
                        status);
        }

        /// <summary>构造 404 响应。</summary>
        /// <returns>响应值。</returns>
        [[nodiscard]] static WebResponse NotFound()
        {
            return Error(404, StringView("Not Found"));
        }

        /// <summary>构造 400 响应。</summary>
        /// <returns>响应值。</returns>
        [[nodiscard]] static WebResponse BadRequest()
        {
            return Error(400, StringView("Bad Request"));
        }

        /// <summary>构造 401 响应。</summary>
        /// <returns>响应值。</returns>
        [[nodiscard]] static WebResponse Unauthorized()
        {
            return Error(401, StringView("Unauthorized"));
        }

        /// <summary>构造 403 响应。</summary>
        /// <returns>响应值。</returns>
        [[nodiscard]] static WebResponse Forbidden()
        {
            return Error(403, StringView("Forbidden"));
        }

        /// <summary>构造 500 响应。</summary>
        /// <returns>响应值。</returns>
        [[nodiscard]] static WebResponse InternalServerError()
        {
            return Error(500, StringView("Internal Server Error"));
        }

        /// <summary>构造 201 Created 响应。</summary>
        /// <param name="body">响应正文。</param>
        /// <param name="location">新资源的 Location 地址。</param>
        /// <returns>响应值。</returns>
        [[nodiscard]] static WebResponse Created(const String& body,
                                                 const String& location = String())
        {
            WebResponse response = Html(body, 201);
            response.Location = location;
            return response;
        }

    private:
        [[nodiscard]] SizeType FindHeader(StringView name) const noexcept
        {
            const SizeType count = Headers.Count();
            for (SizeType i = 0; i < count; ++i)
            {
                if (EqualsIgnoreCase(StringView(Headers[static_cast<SizeType>(i)].first), name))
                {
                    return i;
                }
            }
            return InvalidIndex;
        }

        [[nodiscard]] static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            for (SizeType i = 0; i < left.Length(); ++i)
            {
                char a = left[i];
                char b = right[i];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };

    /// <summary>JSON 文本辅助：转义与最小对象/数组拼装。</summary>
    class WebJson final
    {
    public:
        /// <summary>转义 JSON 字符串内容（不含两侧引号）。</summary>
        /// <param name="text">原文。</param>
        /// <returns>可安全放在 JSON 字符串字面量中的文本。</returns>
        [[nodiscard]] static String Escape(StringView text)
        {
            StringBuilder out;
            const char* data = text.Data();
            const SizeType length = text.Length();
            SizeType cleanStart = 0;
            SizeType done = 0;
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            if (length >= 32)
            {
                auto avx2Body = [&]() ASL_AVX2_TARGET -> SizeType
                {
                    const __m256i quot = _mm256_set1_epi8('"');
                    const __m256i slash = _mm256_set1_epi8('\\');
                    const __m256i space = _mm256_set1_epi8(0x20);
                    const __m256i minusOne = _mm256_set1_epi8(-1);
                    SizeType i = 0;
                    for (; i + 32 <= length; i += 32)
                    {
                        const __m256i v =
                            _mm256_loadu_si256(reinterpret_cast<const __m256i*>(data + i));
                        const __m256i ctrl = _mm256_and_si256(
                            _mm256_cmpgt_epi8(space, v), _mm256_cmpgt_epi8(v, minusOne));
                        __m256i m = _mm256_or_si256(_mm256_cmpeq_epi8(v, quot),
                                                    _mm256_cmpeq_epi8(v, slash));
                        m = _mm256_or_si256(m, ctrl);
                        UInt32 bits = static_cast<UInt32>(_mm256_movemask_epi8(m));
                        if (bits == 0) { continue; }
                        if (i > cleanStart) { out.Append(data + cleanStart, i - cleanStart); }
                        SizeType pos = 0;
                        while (bits != 0)
                        {
                            const SizeType bit = BitOperations::CountTrailingZeros(bits);
                            out.Append(data + i + pos, bit - pos);
                            AppendJsonEntity(out, data[i + bit]);
                            pos = bit + 1;
                            bits &= bits - 1;
                        }
                        out.Append(data + i + pos, 32 - pos);
                        cleanStart = i + 32;
                    }
                    return i;
                };
#if ASL_HAS_AVX2
                done = avx2Body();
#else
                done = ::ASL::Detail::RuntimeHasAvx2() ? avx2Body() : 0;
#endif
            }
#endif
#if ASL_HAS_SSE2 && !ASL_HAS_AVX2
            if (done == 0 && length >= 16)
            {
                const __m128i quot = _mm_set1_epi8('"');
                const __m128i slash = _mm_set1_epi8('\\');
                const __m128i space = _mm_set1_epi8(0x20);
                const __m128i minusOne = _mm_set1_epi8(-1);
                while (done + 16 <= length)
                {
                    const __m128i v =
                        _mm_loadu_si128(reinterpret_cast<const __m128i*>(data + done));
                    const __m128i ctrl = _mm_and_si128(
                        _mm_cmpgt_epi8(space, v), _mm_cmpgt_epi8(v, minusOne));
                    __m128i m = _mm_or_si128(_mm_cmpeq_epi8(v, quot),
                                             _mm_cmpeq_epi8(v, slash));
                    m = _mm_or_si128(m, ctrl);
                    UInt32 bits = static_cast<UInt32>(_mm_movemask_epi8(m));
                    if (bits != 0)
                    {
                        if (done > cleanStart) { out.Append(data + cleanStart, done - cleanStart); }
                        SizeType pos = 0;
                        while (bits != 0)
                        {
                            const SizeType bit = BitOperations::CountTrailingZeros(bits);
                            out.Append(data + done + pos, bit - pos);
                            AppendJsonEntity(out, data[done + bit]);
                            pos = bit + 1;
                            bits &= bits - 1;
                        }
                        out.Append(data + done + pos, 16 - pos);
                        cleanStart = done + 16;
                    }
                    done += 16;
                }
            }
#endif
            if (done > cleanStart) { out.Append(data + cleanStart, done - cleanStart); }
            AppendEscapedScalar(out, data + done, length - done);
            return out.ToStringMove();
        }

    private:
        /// <summary>追加单个 JSON 转义序列。</summary>
        /// <param name="out">目标构建器。</param>
        /// <param name="c">需要转义的字符。</param>
        /// <returns>无。</returns>
        static void AppendJsonEntity(StringBuilder& out, char c)
        {
            switch (c)
            {
            case '"':  out.Append("\\\""); break;
            case '\\': out.Append("\\\\"); break;
            case '\n': out.Append("\\n"); break;
            case '\r': out.Append("\\r"); break;
            case '\t': out.Append("\\t"); break;
            case '\b': out.Append("\\b"); break;
            case '\f': out.Append("\\f"); break;
            default:
            {
                char escape[8];
                std::snprintf(escape, sizeof(escape), "\\u%04x",
                              static_cast<unsigned>(static_cast<unsigned char>(c)));
                out.Append(escape);
                break;
            }
            }
        }

        /// <summary>标量尾段 JSON 转义。</summary>
        /// <param name="out">目标构建器。</param>
        /// <param name="data">文本起始指针。</param>
        /// <param name="length">文本长度。</param>
        /// <returns>无。</returns>
        static void AppendEscapedScalar(StringBuilder& out, const char* data, SizeType length)
        {
            SizeType start = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                const char c = data[i];
                const unsigned char uc = static_cast<unsigned char>(c);
                if (c == '"' || c == '\\' || uc < 0x20)
                {
                    if (i > start) { out.Append(data + start, i - start); }
                    AppendJsonEntity(out, c);
                    start = i + 1;
                }
            }
            if (length > start) { out.Append(data + start, length - start); }
        }

    public:
        /// <summary>生成带引号的 JSON 字符串字面量。</summary>
        /// <param name="text">原文。</param>
        /// <returns>带首尾双引号的 JSON 字符串。</returns>
        [[nodiscard]] static String Quote(StringView text)
        {
            return String("\"") + Escape(text) + String("\"");
        }

        /// <summary>把文本拼装为 JSON 对象（值必须是已序列化的 JSON 片段）。</summary>
        /// <param name="fields">键名与原始 JSON 值对。</param>
        /// <returns>JSON 对象文本。</returns>
        [[nodiscard]] static String Object(
            const Collections::List<std::pair<String, String>>& fields)
        {
            StringBuilder out;
            out.Append('{');
            for (SizeType i = 0; i < fields.Count(); ++i)
            {
                if (i != 0) { out.Append(','); }
                out.Append(Quote(StringView(fields[static_cast<SizeType>(i)].first)));
                out.Append(':');
                out.Append(StringView(fields[static_cast<SizeType>(i)].second));
            }
            out.Append('}');
            return out.ToStringMove();
        }

        /// <summary>把已序列化的 JSON 片段拼装为数组。</summary>
        /// <param name="items">原始 JSON 值列表。</param>
        /// <returns>JSON 数组文本。</returns>
        [[nodiscard]] static String Array(const Collections::List<String>& items)
        {
            StringBuilder out;
            out.Append('[');
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                if (i != 0) { out.Append(','); }
                out.Append(StringView(items[static_cast<SizeType>(i)]));
            }
            out.Append(']');
            return out.ToStringMove();
        }
    };

    /// <summary>路径参数集合（名为花括号占位符，值为百分号解码后的文本）。</summary>
    struct RouteParams final
    {
        /// <summary>参数名值对。</summary>
        Collections::List<std::pair<String, String>> Items;

        /// <summary>按名称查找参数。</summary>
        /// <param name="name">参数名。</param>
        /// <param name="value">命中时写入参数值。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] bool TryGet(StringView name, String& value) const
        {
            for (const auto& item : Items)
            {
                if (StringView(item.first) == name)
                {
                    value = item.second;
                    return true;
                }
            }
            return false;
        }

        /// <summary>按名称读取参数，不存在时返回空串。</summary>
        /// <param name="name">参数名。</param>
        /// <returns>参数值或空串。</returns>
        [[nodiscard]] String GetOrEmpty(StringView name) const
        {
            String value;
            (void)TryGet(name, value);
            return value;
        }
    };

    /// <summary>请求到响应的路由应用。</summary>
    class WebApp final
    {
    public:
        /// <summary>普通请求处理器。</summary>
        using Handler = Delegate<WebResponse(const Net::Http::HttpServerRequest&)>;
        /// <summary>带路径参数的请求处理器。</summary>
        using ParamHandler = Delegate<WebResponse(
            const Net::Http::HttpServerRequest&, const RouteParams&)>;
        /// <summary>中间件：返回 true 时短路后续处理，响应取自 response 参数。</summary>
        using Middleware = Delegate<bool(const Net::Http::HttpServerRequest&, WebResponse&)>;

        /// <summary>注册精确路径或参数路径路由（方法+路径重复注册返回 false）。</summary>
        /// <param name="method">HTTP 方法。</param>
        /// <param name="path">请求路径（不含查询串），支持 `{name}` 与结尾 `*`。</param>
        /// <param name="handler">普通处理器。</param>
        /// <returns>注册成功返回 true。</returns>
        [[nodiscard]] bool Route(const Net::Http::HttpMethod& method,
                                 const String& path, Handler handler)
        {
            return AddBinding(method, path, std::move(handler), ParamHandler());
        }

        /// <summary>注册带路径参数的路由（用独立方法名避免 lambdas 与 Handler 重载歧义）。</summary>
        /// <param name="method">HTTP 方法。</param>
        /// <param name="path">请求路径模板。</param>
        /// <param name="handler">带路径参数的处理器。</param>
        /// <returns>注册成功返回 true。</returns>
        [[nodiscard]] bool RouteWithParams(const Net::Http::HttpMethod& method,
                                           const String& path, ParamHandler handler)
        {
            return AddBinding(method, path, Handler(), std::move(handler));
        }

        /// <summary>注册 GET 精确/参数路径路由（支持链式调用）。</summary>
        /// <param name="path">请求路径模板。</param>
        /// <param name="handler">处理器。</param>
        /// <returns>自身引用。</returns>
        WebApp& Get(const String& path, Handler handler)
        {
            (void)Route(Net::Http::HttpMethod::Get(), path, std::move(handler));
            return *this;
        }

        /// <summary>注册 GET 路由并接收路径参数（链式）。</summary>
        /// <param name="path">请求路径模板。</param>
        /// <param name="handler">带参数处理器。</param>
        /// <returns>自身引用。</returns>
        WebApp& GetWithParams(const String& path, ParamHandler handler)
        {
            (void)RouteWithParams(Net::Http::HttpMethod::Get(), path, std::move(handler));
            return *this;
        }

        /// <summary>注册 POST 路由。</summary>
        /// <param name="path">请求路径模板。</param>
        /// <param name="handler">处理器。</param>
        /// <returns>自身引用。</returns>
        WebApp& Post(const String& path, Handler handler)
        {
            (void)Route(Net::Http::HttpMethod::Post(), path, std::move(handler));
            return *this;
        }

        /// <summary>注册 PUT 路由。</summary>
        /// <param name="path">请求路径模板。</param>
        /// <param name="handler">处理器。</param>
        /// <returns>自身引用。</returns>
        WebApp& Put(const String& path, Handler handler)
        {
            (void)Route(Net::Http::HttpMethod::Put(), path, std::move(handler));
            return *this;
        }

        /// <summary>注册 DELETE 路由。</summary>
        /// <param name="path">请求路径模板。</param>
        /// <param name="handler">处理器。</param>
        /// <returns>自身引用。</returns>
        WebApp& Delete(const String& path, Handler handler)
        {
            (void)Route(Net::Http::HttpMethod::Delete(), path, std::move(handler));
            return *this;
        }

        /// <summary>注册 PATCH 路由。</summary>
        /// <param name="path">请求路径模板。</param>
        /// <param name="handler">处理器。</param>
        /// <returns>自身引用。</returns>
        WebApp& Patch(const String& path, Handler handler)
        {
            (void)Route(Net::Http::HttpMethod::Patch(), path, std::move(handler));
            return *this;
        }

        /// <summary>注册 HEAD 路由。</summary>
        /// <param name="path">请求路径模板。</param>
        /// <param name="handler">处理器。</param>
        /// <returns>自身引用。</returns>
        WebApp& Head(const String& path, Handler handler)
        {
            (void)Route(Net::Http::HttpMethod::Head(), path, std::move(handler));
            return *this;
        }

        /// <summary>注册前置中间件：可用于鉴权、限流、CORS 预检短路。</summary>
        /// <param name="middleware">中间件；返回 true 时使用 response 直接返回。</param>
        /// <returns>自身引用。</returns>
        WebApp& Use(Middleware middleware)
        {
            before_.PushBack(std::move(middleware));
            return *this;
        }

        /// <summary>注册后置中间件：可用于统一追加安全头、日志与统计。</summary>
        /// <param name="middleware">中间件；返回 true 时停止后续后置中间件。</param>
        /// <returns>自身引用。</returns>
        WebApp& UseAfter(Middleware middleware)
        {
            after_.PushBack(std::move(middleware));
            return *this;
        }

        /// <summary>设置默认响应头（若响应未显式设置同名头则自动追加）。</summary>
        /// <param name="name">响应头名称。</param>
        /// <param name="value">响应头值。</param>
        /// <returns>自身引用。</returns>
        WebApp& SetDefaultHeader(StringView name, StringView value)
        {
            for (auto& header : defaultHeaders_)
            {
                if (EqualsIgnoreCase(StringView(header.first), name))
                {
                    header.second = String(value);
                    return *this;
                }
            }
            defaultHeaders_.Add(std::make_pair(String(name), String(value)));
            return *this;
        }

        /// <summary>设置自定义 404 处理器。</summary>
        /// <param name="handler">处理器。</param>
        /// <returns>自身引用。</returns>
        WebApp& SetNotFoundHandler(Handler handler)
        {
            notFound_ = std::move(handler);
            return *this;
        }

        /// <summary>设置自定义 405 处理器。</summary>
        /// <param name="handler">处理器。</param>
        /// <returns>自身引用。</returns>
        WebApp& SetMethodNotAllowedHandler(Handler handler)
        {
            methodNotAllowed_ = std::move(handler);
            return *this;
        }

        /// <summary>挂载静态文件目录（GET/HEAD，含路径穿越防护与 MIME 推断）。</summary>
        /// <param name="urlPrefix">URL 前缀，如 `/static/`。</param>
        /// <param name="rootDir">磁盘根目录。</param>
        /// <param name="indexFile">目录默认文件，默认 index.html。</param>
        /// <returns>自身引用。</returns>
        WebApp& ServeStatic(StringView urlPrefix, StringView rootDir,
                            StringView indexFile = StringView("index.html"))
        {
            const String prefix = NormalizePrefix(urlPrefix);
            const SizeType prefixSegments = SplitSegments(StringView(prefix)).Count();
            const String root = String(rootDir);
            const String index = String(indexFile);
            auto handler = [root, index, prefixSegments](
                const Net::Http::HttpServerRequest& request) -> WebResponse
            {
                return LoadStatic(request, root, index, prefixSegments);
            };
            (void)Route(Net::Http::HttpMethod::Get(), prefix + String("/*"), Handler(handler));
            (void)Route(Net::Http::HttpMethod::Head(), prefix + String("/*"), Handler(handler));
            return *this;
        }

        /// <summary>处理请求：先前置中间件，再精确路由、参数路由，最后后置中间件。</summary>
        /// <param name="request">HTTP 服务端请求。</param>
        /// <returns>应用层响应。</returns>
        [[nodiscard]] WebResponse Handle(
            const Net::Http::HttpServerRequest& request) const
        {
            WebResponse shortCircuit;
            for (const Middleware& middleware : before_)
            {
                if (middleware(request, shortCircuit))
                {
                    return ApplyFinalizers(request, shortCircuit);
                }
            }

            const StringView target = StringView(request.Target);
            const SizeType queryPos = target.IndexOf('?');
            const StringView path = queryPos == InvalidIndex
                ? target : StringView(target.Data(), queryPos);

            bool pathExists = false;
            WebResponse result;
            if (!DispatchExact(request, path, pathExists, result))
            {
                if (!DispatchPattern(request, path, pathExists, result))
                {
                    if (!methodNotAllowed_.IsEmpty() && pathExists)
                    {
                        result = methodNotAllowed_(request);
                    }
                    else if (!notFound_.IsEmpty())
                    {
                        result = notFound_(request);
                    }
                    else if (pathExists)
                    {
                        result = WebResponse::Error(405, StringView("Method Not Allowed"));
                    }
                    else
                    {
                        result = WebResponse::Html(
                            Controls::Page(String("404 Not Found"),
                                           Html::TextElement(StringView("h1"),
                                                             String("404 Not Found")) +
                                               Controls::Paragraph(String("path: ") + String(path))),
                            404);
                    }
                }
            }
            return ApplyFinalizers(request, result);
        }

        /// <summary>解析查询串或 form-urlencoded 正文。</summary>
        /// <param name="query">不含前导 ? 的查询串。</param>
        /// <returns>百分号解码后的键值列表。</returns>
        [[nodiscard]] static Collections::List<std::pair<String, String>> ParseQuery(
            StringView query)
        {
            Collections::List<std::pair<String, String>> values;
            values.Reserve(8);
            SizeType start = 0;
            while (start <= query.Length())
            {
                const SizeType amp = query.IndexOf('&', start);
                const SizeType end = amp == InvalidIndex ? query.Length() : amp;
                if (end > start)
                {
                    SizeType split = end;
                    for (SizeType i = start; i < end; ++i)
                    {
                        if (query[i] == '=')
                        {
                            split = i;
                            break;
                        }
                    }
                    String key = Net::Http::PercentEncoding::DecodeLenient(
                        StringView(query.Data() + start, split - start));
                    String value;
                    if (split < end)
                    {
                        value = Net::Http::PercentEncoding::DecodeLenient(
                            StringView(query.Data() + split + 1, end - split - 1));
                    }
                    values.Add(std::make_pair(std::move(key), std::move(value)));
                }
                if (amp == InvalidIndex) { break; }
                start = amp + 1;
            }
            return values;
        }

        /// <summary>从查询串或表单正文中取出指定键（不构造完整键值列表）。</summary>
        /// <param name="query">查询串。</param>
        /// <param name="key">目标键名。</param>
        /// <param name="value">命中时写入解码后的值。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool QueryValue(StringView query, StringView key, String& value)
        {
            SizeType start = 0;
            while (start <= query.Length())
            {
                const SizeType amp = query.IndexOf('&', start);
                const SizeType end = amp == InvalidIndex ? query.Length() : amp;
                if (end > start)
                {
                    SizeType split = end;
                    for (SizeType i = start; i < end; ++i)
                    {
                        if (query[i] == '=') { split = i; break; }
                    }
                    const String decodedKey = Net::Http::PercentEncoding::DecodeLenient(
                        StringView(query.Data() + start, split - start));
                    if (StringView(decodedKey) == key)
                    {
                        value = split < end
                            ? Net::Http::PercentEncoding::DecodeLenient(
                                  StringView(query.Data() + split + 1, end - split - 1))
                            : String();
                        return true;
                    }
                }
                if (amp == InvalidIndex) { break; }
                start = amp + 1;
            }
            return false;
        }

        /// <summary>从 Cookie 请求头中读取指定名称的值。</summary>
        /// <param name="header">Cookie 头原文。</param>
        /// <param name="name">Cookie 名称。</param>
        /// <param name="value">命中时写入解码后的值。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool CookieValue(StringView header, StringView name, String& value)
        {
            SizeType start = 0;
            while (start < header.Length())
            {
                SizeType end = header.Length();
                for (SizeType i = start; i < header.Length(); ++i)
                {
                    if (header[i] == ';') { end = i; break; }
                }
                SizeType split = end;
                for (SizeType i = start; i < end; ++i)
                {
                    if (header[i] == '=') { split = i; break; }
                }
                while (start < split && (header[start] == ' ' || header[start] == '\t')) { ++start; }
                if (StringView(header.Data() + start, split - start) == name)
                {
                    while (split + 1 < end && (header[split + 1] == ' ' || header[split + 1] == '\t'))
                    {
                        ++split;
                    }
                    value = Net::Http::PercentEncoding::DecodeLenient(
                        StringView(header.Data() + split + 1, end - split - 1));
                    return true;
                }
                if (end >= header.Length()) { break; }
                start = end + 1;
            }
            return false;
        }

        /// <summary>按文件扩展名推断常见 MIME 类型。</summary>
        /// <param name="path">文件路径或 URL。</param>
        /// <returns>Content-Type 字符串；未知类型返回 application/octet-stream。</returns>
        [[nodiscard]] static String MimeType(StringView path)
        {
            const SizeType dot = path.LastIndexOf('.');
            if (dot == InvalidIndex || dot + 1 >= path.Length())
            {
                return String("application/octet-stream");
            }
            const StringView ext = path.SubView(dot);
            if (ext == ".html" || ext == ".htm") { return String("text/html; charset=utf-8"); }
            if (ext == ".css") { return String("text/css; charset=utf-8"); }
            if (ext == ".js" || ext == ".mjs") { return String("application/javascript; charset=utf-8"); }
            if (ext == ".json") { return String("application/json; charset=utf-8"); }
            if (ext == ".txt" || ext == ".md") { return String("text/plain; charset=utf-8"); }
            if (ext == ".svg") { return String("image/svg+xml"); }
            if (ext == ".png") { return String("image/png"); }
            if (ext == ".jpg" || ext == ".jpeg") { return String("image/jpeg"); }
            if (ext == ".gif") { return String("image/gif"); }
            if (ext == ".webp") { return String("image/webp"); }
            if (ext == ".ico") { return String("image/x-icon"); }
            if (ext == ".wasm") { return String("application/wasm"); }
            if (ext == ".xml") { return String("application/xml; charset=utf-8"); }
            return String("application/octet-stream");
        }

        /// <summary>把应用层响应转换为 HTTP 响应消息。</summary>
        /// <param name="response">应用层响应。</param>
        /// <returns>可交给 HttpResponseWriter 的消息。</returns>
        [[nodiscard]] static Net::Http::HttpResponseMessage ToHttpResponse(
            const WebResponse& response)
        {
            Net::Http::HttpResponseMessage message;
            message.StatusCode = response.StatusCode;
            message.Version = String("HTTP/1.1");
            message.ReasonPhrase = Reason(response.StatusCode);
            for (const auto& header : response.Headers)
            {
                message.Headers.Add(header.first, header.second);
            }
            if (!response.Location.IsEmpty())
            {
                message.Headers.Add(String("Location"), response.Location);
            }
            message.Content = Memory::MakeShared<Net::Http::StringContent>(
                response.Body, response.ContentType);
            return message;
        }

        /// <summary>已注册路由总数（精确 + 参数/通配）。</summary>
        /// <returns>路由数。</returns>
        [[nodiscard]] SizeType RouteCount() const noexcept
        {
            return exactRoutes_.Count() + patternRoutes_.Count();
        }

        /// <summary>列出已注册路由模板（便于调试页面展示）。</summary>
        /// <returns>形如 `GET /users/{id}` 的路由描述列表。</returns>
        [[nodiscard]] Collections::List<String> RouteList() const
        {
            Collections::List<String> lines;
            for (const auto& exact : exactRoutes_)
            {
                for (const MethodBinding& binding : exact.Second.Bindings)
                {
                    lines.Add(binding.Method + String(" ") + exact.First);
                }
            }
            for (const CompiledRoute& pattern : patternRoutes_)
            {
                for (const MethodBinding& binding : pattern.Bindings)
                {
                    lines.Add(binding.Method + String(" ") + pattern.Pattern);
                }
            }
            return lines;
        }

    private:
        struct MethodBinding final
        {
            String Method;
            Handler Plain;
            ParamHandler WithParams;
        };

        struct PathRoutes final
        {
            Collections::List<MethodBinding> Bindings;
        };

        struct CompiledRoute final
        {
            String Pattern;
            bool Wildcard = false;
            Collections::List<String> Segments;
            Collections::List<MethodBinding> Bindings;
        };

        static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            for (SizeType i = 0; i < left.Length(); ++i)
            {
                char a = left[i];
                char b = right[i];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }

        static bool HasWildcard(StringView path)
        {
            return path.IndexOf('{') != InvalidIndex || path.IndexOf('*') != InvalidIndex;
        }

        static String NormalizePrefix(StringView prefix)
        {
            String result(prefix);
            while (result.Length() > 0 && result[result.Length() - 1] == '/')
            {
                result.Resize(result.Length() - 1);
            }
            while (result.Length() > 0 && result[0] != '/')
            {
                result = String("/") + result;
            }
            return result;
        }

        static Collections::List<String> SplitSegments(StringView path)
        {
            Collections::List<String> segments;
            SizeType start = 0;
            while (start < path.Length())
            {
                while (start < path.Length() && path[start] == '/') { ++start; }
                if (start >= path.Length()) { break; }
                SizeType end = start;
                while (end < path.Length() && path[end] != '/') { ++end; }
                segments.Add(String(path.SubView(start, end - start)));
                start = end;
            }
            return segments;
        }

        static MethodBinding* FindBinding(Collections::List<MethodBinding>& bindings,
                                          const Net::Http::HttpMethod& method)
        {
            for (MethodBinding& binding : bindings)
            {
                if (binding.Method == method.Name) { return &binding; }
            }
            return nullptr;
        }

        [[nodiscard]] static const MethodBinding* FindBindingConst(
            const Collections::List<MethodBinding>& bindings,
            const Net::Http::HttpMethod& method)
        {
            for (const MethodBinding& binding : bindings)
            {
                if (binding.Method == method.Name) { return &binding; }
            }
            return nullptr;
        }

        bool AddBinding(const Net::Http::HttpMethod& method, const String& path,
                        Handler plain, ParamHandler withParams)
        {
            if (path.IsEmpty() || path[0] != '/' || HasWildcard(StringView(path)))
            {
                CompiledRoute compiled;
                compiled.Pattern = path;
                compiled.Segments = SplitSegments(StringView(path));
                compiled.Wildcard = !compiled.Segments.IsEmpty() &&
                                    compiled.Segments[compiled.Segments.Count() - 1] == "*";
                MethodBinding* existing = FindBinding(compiled.Bindings, method);
                if (existing != nullptr) { return false; }
                compiled.Bindings.PushBack(MethodBinding{method.Name, std::move(plain),
                                                         std::move(withParams)});
                patternRoutes_.PushBack(std::move(compiled));
                return true;
            }
            PathRoutes* routes = exactRoutes_.TryGetValue(StringView(path));
            if (routes == nullptr)
            {
                PathRoutes created;
                exactRoutes_.Insert(path, std::move(created));
                routes = exactRoutes_.TryGetValue(StringView(path));
            }
            if (FindBinding(routes->Bindings, method) != nullptr) { return false; }
            routes->Bindings.PushBack(MethodBinding{method.Name, std::move(plain),
                                                    std::move(withParams)});
            return true;
        }

        static WebResponse Invoke(const MethodBinding& binding,
                                  const Net::Http::HttpServerRequest& request,
                                  const RouteParams& params)
        {
            if (!binding.Plain.IsEmpty()) { return binding.Plain(request); }
            if (!binding.WithParams.IsEmpty()) { return binding.WithParams(request, params); }
            return WebResponse::InternalServerError();
        }

        bool DispatchExact(const Net::Http::HttpServerRequest& request, StringView path,
                           bool& pathExists, WebResponse& result) const
        {
            const PathRoutes* routes = exactRoutes_.TryGetValue(path);
            if (routes == nullptr) { return false; }
            pathExists = true;
            const MethodBinding* binding = FindBindingConst(routes->Bindings, request.Method);
            if (binding != nullptr)
            {
                RouteParams empty;
                result = Invoke(*binding, request, empty);
                return true;
            }
            return false;
        }

        static bool MatchPattern(const CompiledRoute& route, StringView path,
                                 RouteParams& params)
        {
            const SizeType patternCount = route.Segments.Count();
            if (route.Wildcard)
            {
                SizeType pathPos = 0;
                const SizeType staticCount = patternCount - 1;
                for (SizeType i = 0; i < staticCount; ++i)
                {
                    while (pathPos < path.Length() && path[pathPos] == '/') { ++pathPos; }
                    SizeType end = pathPos;
                    while (end < path.Length() && path[end] != '/') { ++end; }
                    const StringView segment(path.Data() + pathPos, end - pathPos);
                    const StringView expected = StringView(route.Segments[static_cast<SizeType>(i)]);
                    if (expected.Length() > 1 && expected[0] == '{' &&
                        expected[expected.Length() - 1] == '}')
                    {
                        params.Items.Add(std::make_pair(
                            String(expected.SubView(1, expected.Length() - 2)),
                            Net::Http::PercentEncoding::DecodeLenient(segment)));
                    }
                    else if (segment != expected)
                    {
                        return false;
                    }
                    pathPos = end;
                }
                while (pathPos < path.Length() && path[pathPos] == '/') { ++pathPos; }
                params.Items.Add(std::make_pair(
                    String("*"), Net::Http::PercentEncoding::DecodeLenient(
                                     StringView(path.Data() + pathPos, path.Length() - pathPos))));
                return true;
            }
            const Collections::List<String> actual = SplitSegments(path);
            if (actual.Count() != patternCount) { return false; }
            for (SizeType i = 0; i < patternCount; ++i)
            {
                const StringView expected = StringView(route.Segments[static_cast<SizeType>(i)]);
                const StringView segment = StringView(actual[static_cast<SizeType>(i)]);
                if (expected.Length() > 1 && expected[0] == '{' &&
                    expected[expected.Length() - 1] == '}')
                {
                    params.Items.Add(std::make_pair(
                        String(expected.SubView(1, expected.Length() - 2)),
                        Net::Http::PercentEncoding::DecodeLenient(segment)));
                }
                else if (segment != expected)
                {
                    return false;
                }
            }
            return true;
        }

        bool DispatchPattern(const Net::Http::HttpServerRequest& request, StringView path,
                             bool& pathExists, WebResponse& result) const
        {
            for (const CompiledRoute& route : patternRoutes_)
            {
                RouteParams params;
                if (!MatchPattern(route, path, params)) { continue; }
                pathExists = true;
                const MethodBinding* binding = FindBindingConst(route.Bindings, request.Method);
                if (binding != nullptr)
                {
                    result = Invoke(*binding, request, params);
                    return true;
                }
            }
            return false;
        }

        WebResponse ApplyFinalizers(const Net::Http::HttpServerRequest& request,
                                    WebResponse response) const
        {
            for (const auto& header : defaultHeaders_)
            {
                if (!response.HasHeader(StringView(header.first)))
                {
                    response.SetHeader(StringView(header.first), StringView(header.second));
                }
            }
            for (const Middleware& middleware : after_)
            {
                if (middleware(request, response))
                {
                    break;
                }
            }
            return response;
        }

        static WebResponse LoadStatic(const Net::Http::HttpServerRequest& request,
                                      const String& root, const String& indexFile,
                                      SizeType prefixSegments)
        {
            const StringView target = StringView(request.Target);
            const SizeType queryPos = target.IndexOf('?');
            const StringView rawPath = queryPos == InvalidIndex
                ? target : StringView(target.Data(), queryPos);
            String relative;
            const Collections::List<String> segments = SplitSegments(rawPath);
            const SizeType start = segments.Count() > prefixSegments ? prefixSegments : segments.Count();
            for (SizeType i = start; i < segments.Count(); ++i)
            {
                const String part = Net::Http::PercentEncoding::DecodeLenient(
                    StringView(segments[static_cast<SizeType>(i)]));
                if (part == String("..") || part.IsEmpty() ||
                    part.IndexOf('\\') != InvalidIndex || part.IndexOf(':') != InvalidIndex)
                {
                    return WebResponse::Forbidden();
                }
                // 路径段不得包含 NUL 或其它控制字符（%00 解码后可能截断底层路径）。
                for (SizeType k = 0; k < part.Length(); ++k)
                {
                    const unsigned char ch = static_cast<unsigned char>(part[k]);
                    if (ch < 0x20 || ch == 0x7F) { return WebResponse::Forbidden(); }
                }
                if (!relative.IsEmpty()) { relative.Append('/'); }
                relative.Append(part);
            }
            if (relative.IsEmpty() || rawPath.Length() != 0 &&
                rawPath[rawPath.Length() - 1] == '/')
            {
                if (!relative.IsEmpty()) { relative.Append('/'); }
                relative.Append(indexFile);
            }
            String fullPath = root;
            if (!fullPath.IsEmpty() && fullPath[fullPath.Length() - 1] != '/' &&
                fullPath[fullPath.Length() - 1] != '\\')
            {
                fullPath.Append('/');
            }
            fullPath.Append(relative);
            return WebResponse::File(fullPath);
        }

        [[nodiscard]] static String Reason(Int32 status)
        {
            switch (status)
            {
            case 200: return String("OK");
            case 201: return String("Created");
            case 204: return String("No Content");
            case 301: return String("Moved Permanently");
            case 302: return String("Found");
            case 307: return String("Temporary Redirect");
            case 308: return String("Permanent Redirect");
            case 400: return String("Bad Request");
            case 401: return String("Unauthorized");
            case 403: return String("Forbidden");
            case 404: return String("Not Found");
            case 405: return String("Method Not Allowed");
            case 409: return String("Conflict");
            case 413: return String("Payload Too Large");
            case 422: return String("Unprocessable Entity");
            case 429: return String("Too Many Requests");
            case 500: return String("Internal Server Error");
            case 502: return String("Bad Gateway");
            case 503: return String("Service Unavailable");
            default: return String();
            }
        }

        Collections::Dictionary<String, PathRoutes> exactRoutes_;
        Collections::List<CompiledRoute> patternRoutes_;
        Collections::List<Middleware> before_;
        Collections::List<Middleware> after_;
        Collections::List<std::pair<String, String>> defaultHeaders_;
        Handler notFound_;
        Handler methodNotAllowed_;
    };
/// <summary>从磁盘读取文件并构造下载响应；文件不存在返回 404。</summary>
/// <param name="filePath">文件路径。</param>
/// <param name="contentType">MIME 类型；为空时按扩展名推断。</param>
/// <returns>响应值。</returns>
inline WebResponse WebResponse::File(const String& filePath,
                                     StringView contentType)
{
    Collections::List<Byte> bytes;
    if (!IO::File::ReadAllBytes(filePath, bytes))
    {
        return NotFound();
    }
    return Bytes(bytes, contentType.IsEmpty()
                            ? StringView(WebApp::MimeType(StringView(filePath)))
                            : contentType);
}

}  // namespace ASL::WebUi
