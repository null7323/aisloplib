// ============================================================================
//  ASL/Net/HttpMiddleware.h
//  HTTP 中间件管道：请求 → 中间件链 → 终点处理
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  HttpRouter 只解决"分派到哪个处理函数"，而日志、鉴权、压缩、CORS、错误兜底
//  这些**横切逻辑**需要一个可组合的管道：每个中间件可以选择继续调用 next()，
//  也可以在 next() 返回后追加响应头/统计耗时。Express/Koa 的洋葱模型就是它。
//
//  执行模型
//  --------------------------------------------------------------------------
//    * 中间件按注册顺序进入，next() 递归调用剩余链条，因此退出顺序相反；
//    * 不调用 next() 即短路（例如鉴权失败直接写 401）；
//    * 未设置终点处理或终点未写内容时，管道补一个 404 响应；
//    * 每个中间件应只调用一次 next()；重复调用会重复执行后续链条（不做拦截）。
//
//  边界
//  --------------------------------------------------------------------------
//  这是**纯同步**管道，不涉及 IO 与并发：适合单测与嵌入式 HTTP 服务框架的
//  组合层；请求/响应结构只保留最小字段（方法、路径、头、体、状态码）。
// ============================================================================
#ifndef ASL_NET_HTTPMIDDLEWARE_H
#define ASL_NET_HTTPMIDDLEWARE_H

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <functional>
#include <utility>

namespace ASL::Net
{
    /// <summary>一个请求头（名字 + 值）。</summary>
    struct HttpHeaderPair
    {
        /// <summary>头名。</summary>
        String Name;
        /// <summary>头值。</summary>
        String Value;
    };

    /// <summary>管道请求。</summary>
    struct HttpPipelineRequest
    {
        /// <summary>方法（大写）。</summary>
        String Method;
        /// <summary>路径。</summary>
        String Path;
        /// <summary>请求体。</summary>
        String Body;
        /// <summary>请求头。</summary>
        Collections::List<HttpHeaderPair> Headers;

        /// <summary>取请求头（名字大小写不敏感，返回最后一个匹配项）。</summary>
        /// <param name="name">头名。</param>
        /// <returns>头值；不存在返回空串。</returns>
        [[nodiscard]] String Header(StringView name) const
        {
            const String upper = String(name).ToUpper();
            for (SizeType index = Headers.Count(); index > 0; --index)
            {
                if (Headers[index - 1].Name.ToUpper() == upper)
                {
                    return Headers[index - 1].Value;
                }
            }
            return String();
        }

        /// <summary>设置请求头（同名覆盖）。</summary>
        /// <param name="name">头名。</param>
        /// <param name="value">头值。</param>
        void SetHeader(const String& name, const String& value)
        {
            const String upper = name.ToUpper();
            for (SizeType index = 0; index < Headers.Count(); ++index)
            {
                if (Headers[index].Name.ToUpper() == upper)
                {
                    Headers[index].Value = value;
                    return;
                }
            }
            HttpHeaderPair pair;
            pair.Name = name;
            pair.Value = value;
            Headers.PushBack(std::move(pair));
        }
    };

    /// <summary>管道响应。</summary>
    struct HttpPipelineResponse
    {
        /// <summary>状态码。</summary>
        Int32 StatusCode = 200;
        /// <summary>内容类型。</summary>
        String ContentType;
        /// <summary>响应体。</summary>
        String Body;
        /// <summary>响应头。</summary>
        Collections::List<HttpHeaderPair> Headers;
        /// <summary>是否已被某个中间件写过（用于终点判断）。</summary>
        bool Written = false;

        /// <summary>取响应头（名字大小写不敏感）。</summary>
        /// <param name="name">头名。</param>
        /// <returns>头值；不存在返回空串。</returns>
        [[nodiscard]] String Header(StringView name) const
        {
            const String upper = String(name).ToUpper();
            for (SizeType index = Headers.Count(); index > 0; --index)
            {
                if (Headers[index - 1].Name.ToUpper() == upper)
                {
                    return Headers[index - 1].Value;
                }
            }
            return String();
        }

        /// <summary>设置响应头（同名覆盖）。</summary>
        /// <param name="name">头名。</param>
        /// <param name="value">头值。</param>
        void SetHeader(const String& name, const String& value)
        {
            const String upper = name.ToUpper();
            for (SizeType index = 0; index < Headers.Count(); ++index)
            {
                if (Headers[index].Name.ToUpper() == upper)
                {
                    Headers[index].Value = value;
                    return;
                }
            }
            HttpHeaderPair pair;
            pair.Name = name;
            pair.Value = value;
            Headers.PushBack(std::move(pair));
        }
    };

    /// <summary>终点处理函数。</summary>
    using HttpTerminalHandler = std::function<void(HttpPipelineRequest&, HttpPipelineResponse&)>;

    /// <summary>中间件函数（第三个参数是"继续"）。</summary>
    using HttpMiddleware = std::function<void(HttpPipelineRequest&, HttpPipelineResponse&,
                                              const std::function<void()>&)>;

    /// <summary>同步 HTTP 中间件管道。</summary>
    class HttpMiddlewarePipeline final
    {
    public:
        /// <summary>注册一个中间件（按注册顺序执行）。</summary>
        /// <param name="middleware">中间件。</param>
        /// <returns>自身引用，便于链式注册。</returns>
        HttpMiddlewarePipeline& Use(HttpMiddleware middleware)
        {
            if (middleware) { middlewares.PushBack(std::move(middleware)); }
            return *this;
        }

        /// <summary>设置终点处理函数。</summary>
        /// <param name="handler">处理函数。</param>
        /// <returns>自身引用。</returns>
        HttpMiddlewarePipeline& SetHandler(HttpTerminalHandler handler)
        {
            terminal = std::move(handler);
            return *this;
        }

        /// <summary>已注册中间件数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return middlewares.Count(); }

        /// <summary>清空中间件与终点处理函数。</summary>
        void Clear() noexcept
        {
            middlewares.Clear();
            terminal = nullptr;
        }

        /// <summary>执行管道。</summary>
        /// <param name="request">请求。</param>
        /// <param name="response">响应（调用前应处于初始状态）。</param>
        void Run(HttpPipelineRequest& request, HttpPipelineResponse& response) const
        {
            RunFrom(0, request, response);
            if (!response.Written)
            {
                response.StatusCode = 404;
                response.ContentType = String("text/plain");
                response.Body = String("Not Found");
                response.Written = true;
            }
        }

        /// <summary>构造一个"仅在路径前缀匹配时继续"的中间件。</summary>
        /// <param name="prefix">路径前缀（如 /api）。</param>
        /// <returns>中间件。</returns>
        [[nodiscard]] static HttpMiddleware MakePathPrefix(const String& prefix)
        {
            return [prefix](HttpPipelineRequest& request, HttpPipelineResponse& response,
                            const std::function<void()>& next)
            {
                if (!request.Path.StartsWith(prefix))
                {
                    response.StatusCode = 404;
                    response.ContentType = String("text/plain");
                    response.Body = String("Not Found");
                    response.Written = true;
                    return;
                }
                next();
            };
        }

        /// <summary>构造一个"在链条返回后追加响应头"的中间件。</summary>
        /// <param name="name">头名。</param>
        /// <param name="value">头值。</param>
        /// <returns>中间件。</returns>
        [[nodiscard]] static HttpMiddleware MakeResponseHeader(const String& name,
                                                               const String& value)
        {
            return [name, value](HttpPipelineRequest&, HttpPipelineResponse& response,
                                 const std::function<void()>& next)
            {
                next();
                response.SetHeader(name, value);
            };
        }

        /// <summary>构造一个"要求请求头存在"的中间件（缺失则 401）。</summary>
        /// <param name="headerName">请求头名。</param>
        /// <returns>中间件。</returns>
        [[nodiscard]] static HttpMiddleware MakeRequireHeader(const String& headerName)
        {
            return [headerName](HttpPipelineRequest& request, HttpPipelineResponse& response,
                                const std::function<void()>& next)
            {
                if (request.Header(StringView(headerName)).IsEmpty())
                {
                    response.StatusCode = 401;
                    response.ContentType = String("text/plain");
                    response.Body = String("Unauthorized");
                    response.Written = true;
                    return;
                }
                next();
            };
        }

    private:
        /// <summary>从指定下标开始执行链条。</summary>
        /// <param name="index">当前中间件下标。</param>
        /// <param name="request">请求。</param>
        /// <param name="response">响应。</param>
        void RunFrom(SizeType index, HttpPipelineRequest& request,
                     HttpPipelineResponse& response) const
        {
            if (index >= middlewares.Count())
            {
                if (terminal)
                {
                    terminal(request, response);
                }
                return;
            }
            const HttpMiddleware& middleware = middlewares[index];
            middleware(request, response,
                       [this, index, &request, &response]
                       {
                           RunFrom(index + 1, request, response);
                       });
        }

        /// <summary>中间件链。</summary>
        Collections::List<HttpMiddleware> middlewares;
        /// <summary>终点处理函数。</summary>
        HttpTerminalHandler terminal;
    };
}  // namespace ASL::Net

#endif  // ASL_NET_HTTPMIDDLEWARE_H
