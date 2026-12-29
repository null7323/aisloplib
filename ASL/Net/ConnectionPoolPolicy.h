// ASL/Net/ConnectionPoolPolicy.h
// 连接池容量与空闲回收策略工具
#ifndef ASL_NET_CONNECTIONPOOLPOLICY_H
#define ASL_NET_CONNECTIONPOOLPOLICY_H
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
    /// <summary>连接池容量与空闲回收策略工具。</summary>
    class ConnectionPoolPolicy final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        ConnectionPoolPolicy() = delete;

        /// <summary>把请求连接数钳制到池容量上下界。</summary>
        /// <param name="requested">期望容量。</param>
        /// <param name="minSize">最小容量。</param>
        /// <param name="maxSize">最大容量。</param>
        /// <returns>有效容量。</returns>
        [[nodiscard]] static SizeType EffectiveSize(SizeType requested, SizeType minSize, SizeType maxSize) noexcept
        {
            if (maxSize < minSize) { return minSize; }
            if (requested < minSize) { return minSize; }
            return requested > maxSize ? maxSize : requested;
        }

        /// <summary>判断空闲连接是否应被回收。</summary>
        /// <param name="idleMs">已空闲毫秒。</param>
        /// <param name="maxIdleMs">最大空闲毫秒。</param>
        /// <param name="current">当前连接数。</param>
        /// <param name="minSize">最小保活连接数。</param>
        /// <returns>应回收返回 true。</returns>
        [[nodiscard]] static bool ShouldEvict(Int64 idleMs, Int64 maxIdleMs, SizeType current, SizeType minSize) noexcept
        {
            return current > minSize && idleMs > maxIdleMs;
        }

        /// <summary>按等待请求数计算需要扩容的连接数。</summary>
        /// <param name="current">当前连接数。</param>
        /// <param name="pending">等待请求数。</param>
        /// <param name="maxSize">最大容量。</param>
        /// <returns>目标连接数。</returns>
        [[nodiscard]] static SizeType ScaleUp(SizeType current, SizeType pending, SizeType maxSize) noexcept
        {
            if (current >= maxSize) { return maxSize; }
            const SizeType target = current + pending;
            return target > maxSize ? maxSize : target;
        }

        /// <summary>计算连接池使用率。</summary>
        /// <param name="active">活跃连接数。</param>
        /// <param name="capacity">总容量。</param>
        /// <returns>0 到 1 的使用率；容量为 0 返回 0。</returns>
        [[nodiscard]] static double Utilization(SizeType active, SizeType capacity) noexcept
        {
            return capacity == 0 ? 0.0 : static_cast<double>(active) / static_cast<double>(capacity);
        }

        /// <summary>判断连接池是否已满载。</summary>
        /// <param name="active">活跃连接数。</param>
        /// <param name="capacity">总容量。</param>
        /// <returns>满载返回 true。</returns>
        [[nodiscard]] static bool IsSaturated(SizeType active, SizeType capacity) noexcept
        {
            return capacity > 0 && active >= capacity;
        }

    };
}
#endif  // ASL_NET_CONNECTIONPOOLPOLICY_H
