// ASL/Net/RateLimiterSlidingWindow.h
// 滑动窗口计数器工具
#ifndef ASL_NET_RATELIMITERSLIDINGWINDOW_H
#define ASL_NET_RATELIMITERSLIDINGWINDOW_H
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
    /// <summary>滑动窗口计数器工具。</summary>
    class RateLimiterSlidingWindow final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        RateLimiterSlidingWindow() = delete;

        /// <summary>按时间窗口内事件数判断是否放行新请求。</summary>
        /// <param name="timestamps">窗口内历史事件时间戳（毫秒，升序或乱序）。</param>
        /// <param name="now">当前时间戳。</param>
        /// <param name="windowMs">窗口长度毫秒。</param>
        /// <param name="limit">窗口内最大请求数。</param>
        /// <returns>未超限返回 true。</returns>
        [[nodiscard]] static bool ShouldAllow(const Collections::List<Int64>& timestamps, Int64 now, Int64 windowMs, SizeType limit) noexcept
        {
            if (limit == 0) { return false; }
            SizeType active = 0;
            for (SizeType i = 0; i < timestamps.Count(); ++i)
            {
                if (timestamps[i] > now - windowMs && timestamps[i] <= now) { ++active; }
            }
            return active < limit;
        }

        /// <summary>移除窗口外的过期时间戳。</summary>
        /// <param name="timestamps">时间戳列表。</param>
        /// <param name="now">当前时间戳。</param>
        /// <param name="windowMs">窗口长度毫秒。</param>
        /// <returns>被移除的条目数。</returns>
        [[nodiscard]] static SizeType Prune(Collections::List<Int64>& timestamps, Int64 now, Int64 windowMs) noexcept
        {
            SizeType removed = 0;
            for (SizeType i = 0; i < timestamps.Count();)
            {
                if (timestamps[i] <= now - windowMs) { timestamps.RemoveAt(static_cast<Int32>(i)); ++removed; }
                else { ++i; }
            }
            return removed;
        }

        /// <summary>统计窗口内活跃事件数。</summary>
        /// <param name="timestamps">时间戳列表。</param>
        /// <param name="now">当前时间戳。</param>
        /// <param name="windowMs">窗口长度毫秒。</param>
        /// <returns>活跃事件数量。</returns>
        [[nodiscard]] static SizeType CountActive(const Collections::List<Int64>& timestamps, Int64 now, Int64 windowMs) noexcept
        {
            SizeType count = 0;
            for (SizeType i = 0; i < timestamps.Count(); ++i)
            {
                if (timestamps[i] > now - windowMs && timestamps[i] <= now) { ++count; }
            }
            return count;
        }

        /// <summary>计算最早一个事件过期的时间戳。</summary>
        /// <param name="timestamps">时间戳列表。</param>
        /// <param name="now">当前时间戳。</param>
        /// <param name="windowMs">窗口长度毫秒。</param>
        /// <returns>过期时间戳；无活跃事件返回 now。</returns>
        [[nodiscard]] static Int64 EarliestExpiry(const Collections::List<Int64>& timestamps, Int64 now, Int64 windowMs) noexcept
        {
            Int64 earliest = -1;
            for (SizeType i = 0; i < timestamps.Count(); ++i)
            {
                const Int64 e = timestamps[i] + windowMs;
                if (timestamps[i] > now - windowMs && (earliest < 0 || e < earliest)) { earliest = e; }
            }
            return earliest < 0 ? now : earliest;
        }

        /// <summary>校验窗口参数是否有效。</summary>
        /// <param name="windowMs">窗口长度。</param>
        /// <param name="limit">请求上限。</param>
        /// <returns>窗口为正且上限为正返回 true。</returns>
        [[nodiscard]] static bool IsWindowValid(Int64 windowMs, SizeType limit) noexcept
        {
            return windowMs > 0 && limit > 0;
        }

    };
}
#endif  // ASL_NET_RATELIMITERSLIDINGWINDOW_H
