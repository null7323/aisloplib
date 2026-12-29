// ASL/Net/RateLimiterTokenBucket.h
// 令牌桶限流器数学工具
#ifndef ASL_NET_RATELIMITERTOKENBUCKET_H
#define ASL_NET_RATELIMITERTOKENBUCKET_H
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
    /// <summary>令牌桶限流器数学工具。</summary>
    class RateLimiterTokenBucket final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        RateLimiterTokenBucket() = delete;

        /// <summary>按经过时间补充令牌并钳制到桶容量。</summary>
        /// <param name="tokens">当前令牌数。</param>
        /// <param name="elapsedMs">经过毫秒数。</param>
        /// <param name="ratePerSec">每秒补充速率。</param>
        /// <param name="capacity">桶容量。</param>
        /// <returns>补充后的令牌数。</returns>
        [[nodiscard]] static double Refill(double tokens, Int64 elapsedMs, double ratePerSec, double capacity) noexcept
        {
            if (elapsedMs <= 0 || ratePerSec <= 0) { return tokens > capacity ? capacity : tokens; }
            const double added = static_cast<double>(elapsedMs) / 1000.0 * ratePerSec;
            const double result = tokens + added;
            return result > capacity ? capacity : result;
        }

        /// <summary>尝试从桶中扣减令牌。</summary>
        /// <param name="tokens">令牌数（充足时原地扣减）。</param>
        /// <param name="cost">本次消耗。</param>
        /// <param name="capacity">桶容量。</param>
        /// <returns>扣减成功返回 true。</returns>
        [[nodiscard]] static bool TryConsume(double& tokens, double cost, double capacity) noexcept
        {
            if (cost < 0 || tokens < cost || cost > capacity) { return false; }
            tokens -= cost;
            return true;
        }

        /// <summary>计算等到可扣减指定令牌数所需毫秒。</summary>
        /// <param name="tokens">当前令牌数。</param>
        /// <param name="cost">需要令牌数。</param>
        /// <param name="ratePerSec">补充速率。</param>
        /// <returns>等待毫秒数；无需等待返回 0。</returns>
        [[nodiscard]] static Int64 WaitMs(double tokens, double cost, double ratePerSec) noexcept
        {
            if (tokens >= cost || ratePerSec <= 0) { return 0; }
            return static_cast<Int64>(std::ceil((cost - tokens) * 1000.0 / ratePerSec));
        }

        /// <summary>按速率与突发时长计算桶容量。</summary>
        /// <param name="ratePerSec">持续速率。</param>
        /// <param name="burstSeconds">允许突发秒数。</param>
        /// <returns>桶容量。</returns>
        [[nodiscard]] static double BurstAllowance(double ratePerSec, double burstSeconds) noexcept
        {
            return ratePerSec > 0 && burstSeconds > 0 ? ratePerSec * burstSeconds : 0.0;
        }

        /// <summary>判断当前令牌是否不足以支付成本。</summary>
        /// <param name="tokens">当前令牌数。</param>
        /// <param name="cost">请求成本。</param>
        /// <returns>应限流返回 true。</returns>
        [[nodiscard]] static bool IsLimited(double tokens, double cost) noexcept
        {
            return tokens < cost;
        }

    };
}
#endif  // ASL_NET_RATELIMITERTOKENBUCKET_H
