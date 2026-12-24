// ASL/Runtime/SpinBackoffKernels.h
// 指数退避与抖动调度内核
#ifndef ASL_RUNTIME_SPINBACKOFFKERNELS_H
#define ASL_RUNTIME_SPINBACKOFFKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>指数退避与抖动调度内核内核。</summary>
    class SpinBackoffKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SpinBackoffKernels() = delete;
        /// <summary>计算指数退避延迟（2^attempt 增长并封顶）。</summary>
        /// <param name="attempt">从 0 开始的尝试次数。</param>
        /// <param name="base">基准延迟。</param>
        /// <param name="maximum">最大延迟。</param>
        /// <returns>退避毫秒数。</returns>
        [[nodiscard]] static UInt32 DelayForAttempt(UInt32 attempt, UInt32 base, UInt32 maximum) noexcept
        {
            if (base == 0 || maximum < base) { return 0; }
            UInt64 delay = base;
            for (UInt32 i = 0; i < attempt && delay < maximum; ++i)
            {
                delay *= 2ull;
                if (delay > maximum) { delay = maximum; break; }
            }
            return static_cast<UInt32>(delay > maximum ? maximum : delay);
        }
        /// <summary>基于盐值对延迟添加确定性抖动（±12.5%）。</summary>
        /// <param name="value">基础延迟。</param>
        /// <param name="salt">扰动盐值。</param>
        /// <returns>抖动后延迟。</returns>
        [[nodiscard]] static UInt32 Jitter(UInt32 value, UInt32 salt) noexcept
        {
            UInt64 x = static_cast<UInt64>(salt) + 0x9E3779B9ull;
            x = (x ^ (x >> 16)) * 0x85EBCA6Bull;
            const UInt32 delta = static_cast<UInt32>((x & 0xFFFFu) % 256u);
            const UInt32 spread = value / 8u;
            return (delta < 128u) ? (value - spread + (value * delta) / 128u)
                                  : (value + (spread * (delta - 128u)) / 128u);
        }
        /// <summary>计算达到封顶所需翻倍次数。</summary>
        /// <param name="base">基准延迟。</param>
        /// <param name="maximum">最大延迟。</param>
        /// <returns>翻倍次数。</returns>
        [[nodiscard]] static UInt32 StepsToCap(UInt32 base, UInt32 maximum) noexcept
        {
            if (base == 0 || maximum <= base) { return 0; }
            UInt64 delay = base; UInt32 steps = 0;
            while (delay < maximum && steps < 64)
            {
                delay *= 2ull; ++steps;
            }
            return steps;
        }
    };
}
#endif  // ASL_RUNTIME_SPINBACKOFFKERNELS_H
