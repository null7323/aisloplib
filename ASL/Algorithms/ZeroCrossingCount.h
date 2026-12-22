// ASL/Algorithms/ZeroCrossingCount.h
// 过零计数
#ifndef ASL_ALGORITHMS_ZEROCROSSINGCOUNT_H
#define ASL_ALGORITHMS_ZEROCROSSINGCOUNT_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>浮点序列的过零次数与过零率。</summary>
    /// <remarks>
    /// 只看符号位：相邻两个样本符号不同即记一次过零，0 归入非负一侧，
    /// 因此直流偏移为零的静音段不会产生虚假计数。
    /// 过零率用"次数 / 时长"计算，时长按 (个数 - 1) / 采样率 折算。
    /// </remarks>
    class ZeroCrossingCount final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ZeroCrossingCount() = delete;
        /// <summary>统计整段样本的过零次数。</summary>
        /// <param name="values">样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <returns>过零次数；不足两个样本返回 0。</returns>
        [[nodiscard]] static SizeType Count(const Float32* values, SizeType count) noexcept
        {
            if (values == nullptr || count < 2) { return 0; }
            SizeType crossings = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                if ((values[index - 1] < 0.0f) != (values[index] < 0.0f)) { ++crossings; }
            }
            return crossings;
        }
        /// <summary>计算过零率（每秒过零次数）。</summary>
        /// <param name="values">样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="sampleRate">采样率（赫兹），须为正数。</param>
        /// <returns>过零率；样本不足或采样率非正返回 0。</returns>
        [[nodiscard]] static Float64 Rate(const Float32* values, SizeType count, Float64 sampleRate) noexcept
        {
            if (sampleRate <= 0.0 || count < 2) { return 0.0; }
            return static_cast<Float64>(Count(values, count)) * sampleRate / static_cast<Float64>(count - 1);
        }
        /// <summary>统计窗口内的过零次数。</summary>
        /// <param name="values">样本数组。</param>
        /// <param name="count">样本总个数。</param>
        /// <param name="begin">窗口起始下标（含）。</param>
        /// <param name="end">窗口结束下标（不含）。</param>
        /// <returns>窗口内的过零次数；窗口非法返回 0。</returns>
        [[nodiscard]] static SizeType InWindow(const Float32* values, SizeType count,
                                               SizeType begin, SizeType end) noexcept
        {
            if (values == nullptr || begin >= end || end > count) { return 0; }
            SizeType crossings = 0;
            for (SizeType index = begin + 1; index < end; ++index)
            {
                if ((values[index - 1] < 0.0f) != (values[index] < 0.0f)) { ++crossings; }
            }
            return crossings;
        }
    };
}
#endif  // ASL_ALGORITHMS_ZEROCROSSINGCOUNT_H
