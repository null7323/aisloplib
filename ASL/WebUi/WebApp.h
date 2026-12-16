#pragma once

// ============================================================================
//  ASL/WebUi/WebApp.h
//  用 ASL 编写 WebUI 程序的瘦应用层：
//    * WebResponse —— 不依赖共享指针的响应值（HTML/JSON/Redirect）
//    * WebApp      —— 方法 + 精确路径路由，输出 WebResponse
//    * ToHttpResponse() —— 桥接到 Net::Http::HttpResponseMessage，供
//      HttpRequestParser / HttpResponseWriter 的调用方发送
//
//  网络监听与线程模型留给调用方；本模块只负责“请求 → 页面/接口响应”。
// ============================================================================

#include "../Core/Delegate.h"
#include "../Net/Http/HttpClient.h"
#include "../Net/Http/HttpServerCodec.h"
#include "../Net/Http/PercentEncoding.h"
#include "Controls.h"

#include <utility>

namespace ASL::WebUi
{
    /// <summary>应用层 HTTP 响应（值语义）。</summary>
    struct WebResponse final
    {
        /// <summary>状态码。</summary>
        Int32 StatusCode = 200;
        /// <summary>Content-Type。</summary>
        String ContentType = String("text/html; charset=utf-8");
        /// <summary>响应正文。</summary>
        String Body;
        /// <summary>重定向目标（非空时写入 Location 头）。</summary>
        String Location;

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
    };

    /// <summary>请求到响应的路由应用。</summary>
    class WebApp final
    {
    public:
        /// <summary>请求处理器。</summary>
        using Handler = Delegate<WebResponse(const Net::Http::HttpServerRequest&)>;

        /// <summary>注册精确路径路由（同名同方法重复注册返回 false）。</summary>
        /// <param name="method">HTTP 方法。</param>
        /// <param name="path">请求路径（不含查询串）。</param>
        /// <param name="handler">处理器。</param>
        /// <returns>注册成功返回 true。</returns>
        [[nodiscard]] bool Route(const Net::Http::HttpMethod& method,
                                 const String& path, Handler handler)
        {
            for (const RouteEntry& entry : routes_)
            {
                if (entry.Method == method && entry.Path == path) { return false; }
            }
            routes_.PushBack(RouteEntry{method, path, std::move(handler)});
            return true;
        }

        /// <summary>处理请求：优先精确匹配，路径存在但方法不符时返回 405。</summary>
        /// <param name="request">HTTP 服务端请求。</param>
        /// <returns>应用层响应。</returns>
        [[nodiscard]] WebResponse Handle(
            const Net::Http::HttpServerRequest& request) const
        {
            const String path = request.Path();
            bool pathExists = false;
            for (const RouteEntry& entry : routes_)
            {
                if (entry.Path != path) { continue; }
                pathExists = true;
                if (entry.Method == request.Method && !entry.Handler.IsEmpty())
                {
                    return entry.Handler(request);
                }
            }
            if (pathExists)
            {
                return WebResponse::Html(
                    Controls::Page(String("405 Method Not Allowed"),
                                   Html::Element(StringView("h1"),
                                                 String("405 Method Not Allowed"))),
                    405);
            }
            return WebResponse::Html(
                Controls::Page(String("404 Not Found"),
                               Html::Element(StringView("h1"), String("404 Not Found")) +
                                   Html::Element(StringView("p"), String("path: ") + path)),
                404);
        }

        /// <summary>解析查询串或 form-urlencoded 正文。</summary>
        /// <param name="query">不含前导 ? 的查询串。</param>
        /// <returns>百分号解码后的键值列表。</returns>
        [[nodiscard]] static Collections::List<std::pair<String, String>> ParseQuery(
            StringView query)
        {
            Collections::List<std::pair<String, String>> values;
            SizeType start = 0;
            while (start <= query.Length())
            {
                const SizeType amp = query.IndexOf('&', start);
                const SizeType end = amp == InvalidIndex ? query.Length() : amp;
                if (end > start)
                {
                    const SizeType equals = query.IndexOf('=', start);
                    const SizeType split = (equals != InvalidIndex && equals < end)
                                               ? equals
                                               : end;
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
            if (!response.Location.IsEmpty())
            {
                message.Headers.Add(String("Location"), response.Location);
            }
            message.Content = Memory::MakeShared<Net::Http::StringContent>(
                response.Body, response.ContentType);
            return message;
        }

        /// <summary>已注册路由数。</summary>
        /// <returns>路由数。</returns>
        [[nodiscard]] SizeType RouteCount() const noexcept { return routes_.Count(); }

    private:
        struct RouteEntry final
        {
            Net::Http::HttpMethod Method;
            String Path;
            Handler Handler;
        };

        [[nodiscard]] static String Reason(Int32 status)
        {
            switch (status)
            {
            case 200: return String("OK");
            case 201: return String("Created");
            case 302: return String("Found");
            case 400: return String("Bad Request");
            case 404: return String("Not Found");
            case 405: return String("Method Not Allowed");
            case 500: return String("Internal Server Error");
            default: return String();
            }
        }

        Collections::List<RouteEntry> routes_;
    };
}  // namespace ASL::WebUi
