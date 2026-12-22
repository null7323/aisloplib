// ASL/Net/HttpMethodClassify.h
// HTTP 方法分类
#ifndef ASL_NET_HTTPMETHODCLASSIFY_H
#define ASL_NET_HTTPMETHODCLASSIFY_H
#include "../Core/Types.h"
namespace ASL::Net
{
    /// <summary>HTTP 方法的静态属性分类。</summary>
    /// <remarks>
    /// 方法名长度分布在 3-7 之间，按"长度 + 首字节"分派后逐字符比较，
    /// 比查表字符串映射少了哈希与内存访问。
    /// </remarks>
    class HttpMethodClassify final
    {
    public:
        /// <summary>标准方法标识。</summary>
        enum class Method
        {
            /// <summary>未知方法。</summary>
            Unknown = 0,
            /// <summary>GET。</summary>
            Get,
            /// <summary>HEAD。</summary>
            Head,
            /// <summary>POST。</summary>
            Post,
            /// <summary>PUT。</summary>
            Put,
            /// <summary>DELETE。</summary>
            Delete,
            /// <summary>OPTIONS。</summary>
            Options,
            /// <summary>PATCH。</summary>
            Patch,
            /// <summary>CONNECT。</summary>
            Connect,
            /// <summary>TRACE。</summary>
            Trace,
        };
        /// <summary>静态类，禁止实例化。</summary>
        HttpMethodClassify() = delete;
        /// <summary>识别方法名（大小写敏感，按 RFC 7231 规定区分）。</summary>
        /// <param name="name">方法名。</param>
        /// <param name="length">长度。</param>
        /// <returns>方法标识。</returns>
        [[nodiscard]] static Method Identify(const char* name, SizeType length) noexcept
        {
            if (name == nullptr || length == 0) { return Method::Unknown; }
            switch (length)
            {
            case 3:
                if (Equals(name, "GET")) { return Method::Get; }
                if (Equals(name, "PUT")) { return Method::Put; }
                break;
            case 4:
                if (Equals(name, "HEAD")) { return Method::Head; }
                if (Equals(name, "POST")) { return Method::Post; }
                break;
            case 5:
                if (Equals(name, "PATCH")) { return Method::Patch; }
                if (Equals(name, "TRACE")) { return Method::Trace; }
                break;
            case 6:
                if (Equals(name, "DELETE")) { return Method::Delete; }
                break;
            case 7:
                if (Equals(name, "OPTIONS")) { return Method::Options; }
                if (Equals(name, "CONNECT")) { return Method::Connect; }
                break;
            default:
                break;
            }
            return Method::Unknown;
        }
        /// <summary>是否安全方法（只读，不改变服务器状态）。</summary>
        /// <param name="method">方法标识。</param>
        /// <returns>安全返回 true。</returns>
        [[nodiscard]] static bool IsSafe(Method method) noexcept
        {
            return method == Method::Get || method == Method::Head || method == Method::Options
                || method == Method::Trace;
        }
        /// <summary>是否幂等方法。</summary>
        /// <param name="method">方法标识。</param>
        /// <returns>幂等返回 true。</returns>
        [[nodiscard]] static bool IsIdempotent(Method method) noexcept
        {
            return IsSafe(method) || method == Method::Put || method == Method::Delete;
        }
        /// <summary>是否通常带请求体。</summary>
        /// <param name="method">方法标识。</param>
        /// <returns>带体返回 true。</returns>
        [[nodiscard]] static bool HasRequestBody(Method method) noexcept
        {
            return method == Method::Post || method == Method::Put || method == Method::Patch;
        }
        /// <summary>是否可缓存响应（默认语义）。</summary>
        /// <param name="method">方法标识。</param>
        /// <returns>可缓存返回 true。</returns>
        [[nodiscard]] static bool IsCacheable(Method method) noexcept
        {
            return method == Method::Get || method == Method::Head;
        }
    private:
        /// <summary>定长字符串比较。</summary>
        /// <param name="name">输入。</param>
        /// <param name="literal">字面量。</param>
        /// <returns>相同返回 true。</returns>
        [[nodiscard]] static bool Equals(const char* name, const char* literal) noexcept
        {
            for (SizeType i = 0; literal[i] != '\0'; ++i)
            {
                if (name[i] != literal[i]) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_NET_HTTPMETHODCLASSIFY_H
