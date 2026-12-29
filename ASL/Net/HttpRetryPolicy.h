// ASL/Net/HttpRetryPolicy.h
// HTTP 指数退避与重试策略工具
#ifndef ASL_NET_HTTPRETRYPOLICY_H
#define ASL_NET_HTTPRETRYPOLICY_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
#include "HttpStatusReason.h"
namespace ASL::Net
{
    /// <summary>HTTP 指数退避与重试策略工具。</summary>
    class HttpRetryPolicy final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        HttpRetryPolicy() = delete;

        /// <summary>计算指数退避毫秒数（含饱和上限）。</summary>
        /// <param name="attempt">零基重试序号。</param>
        /// <param name="baseMs">基础等待毫秒。</param>
        /// <param name="maxMs">最大等待毫秒。</param>
        /// <returns>等待毫秒数。</returns>
        [[nodiscard]] static Int64 BackoffMs(Int32 attempt, Int64 baseMs, Int64 maxMs) noexcept
        {
            if (attempt <= 0 || baseMs <= 0) { return 0; }
            Int64 result = baseMs;
            for (Int32 i = 1; i < attempt; ++i)
            {
                if (result >= maxMs / 2) { return maxMs; }
                result *= 2;
            }
            return result > maxMs ? maxMs : result;
        }

        /// <summary>计算带确定性抖动的退避毫秒数（半开区间减小重试同步）。</summary>
        /// <param name="attempt">零基重试序号。</param>
        /// <param name="baseMs">基础等待毫秒。</param>
        /// <param name="maxMs">最大等待毫秒。</param>
        /// <param name="token">抖动种子。</param>
        /// <returns>等待毫秒数。</returns>
        [[nodiscard]] static Int64 BackoffWithJitterMs(Int32 attempt, Int64 baseMs, Int64 maxMs, UInt32 token) noexcept
        {
            const Int64 full = BackoffMs(attempt, baseMs, maxMs);
            if (full <= 0) { return 0; }
            UInt32 x = token ^ 0x9E3779B9u;
            x ^= x >> 16; x *= 0x7FEB352Du; x ^= x >> 15; x *= 0x846CA68Bu; x ^= x >> 16;
            const Int64 half = full / 2;
            return half + static_cast<Int64>(x % static_cast<UInt32>(full - half));
        }

        /// <summary>按状态码与剩余次数判断是否重试。</summary>
        /// <param name="statusCode">响应状态码。</param>
        /// <param name="attempt">已尝试次数。</param>
        /// <param name="maxAttempts">最大尝试总数。</param>
        /// <returns>应重试返回 true。</returns>
        [[nodiscard]] static bool ShouldRetry(Int32 statusCode, Int32 attempt, Int32 maxAttempts) noexcept
        {
            if (attempt >= maxAttempts) { return false; }
            return HttpStatusReason::IsRetryable(statusCode);
        }

        /// <summary>解析 Retry-After 头中的整数秒数。</summary>
        /// <param name="text">Retry-After 头值。</param>
        /// <returns>秒数；非整数或非法返回 -1。</returns>
        [[nodiscard]] static Int64 ParseRetryAfterSeconds(StringView text) noexcept
        {
            if (text.IsEmpty() || text.Length() > 10) { return -1; }
            Int64 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return -1; }
                value = value * 10 + (text[i] - '0');
                if (value > 86400000) { return -1; }
            }
            return value;
        }

        /// <summary>判断请求方法是否可安全重试。</summary>
        /// <param name="method">请求方法。</param>
        /// <returns>幂等方法返回 true。</returns>
        [[nodiscard]] static bool IsIdempotentMethod(StringView method) noexcept
        {
            return method == StringView("GET") || method == StringView("HEAD") ||
                   method == StringView("PUT") || method == StringView("DELETE") ||
                   method == StringView("OPTIONS") || method == StringView("TRACE");
        }

    };
}
#endif  // ASL_NET_HTTPRETRYPOLICY_H
