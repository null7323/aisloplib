// ASL/Net/CircuitBreakerState.h
// 熔断器状态转换工具
#ifndef ASL_NET_CIRCUITBREAKERSTATE_H
#define ASL_NET_CIRCUITBREAKERSTATE_H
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
    /// <summary>熔断器状态转换工具。</summary>
    class CircuitBreakerState final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        CircuitBreakerState() = delete;

        /// <summary>判断连续失败数是否达到熔断阈值。</summary>
        /// <param name="consecutiveFailures">连续失败次数。</param>
        /// <param name="threshold">熔断阈值。</param>
        /// <returns>应打开熔断返回 true。</returns>
        [[nodiscard]] static bool ShouldOpen(SizeType consecutiveFailures, SizeType threshold) noexcept
        {
            return threshold > 0 && consecutiveFailures >= threshold;
        }

        /// <summary>判断冷却期是否已结束可进入半开探测。</summary>
        /// <param name="openedAtMs">熔断打开时间戳。</param>
        /// <param name="nowMs">当前时间戳。</param>
        /// <param name="coolDownMs">冷却毫秒数。</param>
        /// <returns>允许半开返回 true。</returns>
        [[nodiscard]] static bool ShouldHalfOpen(Int64 openedAtMs, Int64 nowMs, Int64 coolDownMs) noexcept
        {
            return nowMs - openedAtMs >= coolDownMs;
        }

        /// <summary>判断半开探测成功数是否足以闭合熔断器。</summary>
        /// <param name="halfOpenSuccesses">半开成功次数。</param>
        /// <param name="requiredSuccesses">所需成功次数。</param>
        /// <returns>应闭合返回 true。</returns>
        [[nodiscard]] static bool ShouldClose(SizeType halfOpenSuccesses, SizeType requiredSuccesses) noexcept
        {
            return requiredSuccesses > 0 && halfOpenSuccesses >= requiredSuccesses;
        }

        /// <summary>按请求结果更新连续失败计数。</summary>
        /// <param name="current">当前连续失败数。</param>
        /// <param name="succeeded">本次是否成功。</param>
        /// <param name="cap">计数上限。</param>
        /// <returns>更新后的失败计数。</returns>
        [[nodiscard]] static SizeType NextFailureCount(SizeType current, bool succeeded, SizeType cap) noexcept
        {
            if (succeeded) { return 0; }
            const SizeType next = current + 1;
            return next > cap ? cap : next;
        }

        /// <summary>判断当前状态下是否允许请求通过。</summary>
        /// <param name="open">是否处于熔断打开状态。</param>
        /// <param name="openedAtMs">打开时间戳。</param>
        /// <param name="nowMs">当前时间戳。</param>
        /// <param name="coolDownMs">冷却毫秒数。</param>
        /// <returns>允许返回 true。</returns>
        [[nodiscard]] static bool AllowsRequest(bool open, Int64 openedAtMs, Int64 nowMs, Int64 coolDownMs) noexcept
        {
            return !open || ShouldHalfOpen(openedAtMs, nowMs, coolDownMs);
        }

    };
}
#endif  // ASL_NET_CIRCUITBREAKERSTATE_H
