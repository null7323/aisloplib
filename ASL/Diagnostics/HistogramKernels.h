// ASL/Diagnostics/HistogramKernels.h
// 样本分桶与滑动统计内核
#ifndef ASL_DIAGNOSTICS_HISTOGRAMKERNELS_H
#define ASL_DIAGNOSTICS_HISTOGRAMKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>样本分桶与滑动统计内核工具。</summary>
    class HistogramKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HistogramKernels() = delete;
        /// <summary>把 64 位有符号值分桶统计（忽略越界值）。</summary>
        /// <param name="values">样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="minimum">区间下界。</param>
        /// <param name="maximum">区间上界。</param>
        /// <param name="buckets">桶数量。</param>
        /// <param name="output">输出桶计数（先清零）。</param>
        /// <returns>落入区间内的样本数。</returns>
        static SizeType Bucketize(const Int64* values, SizeType count, Int64 minimum, Int64 maximum,
                                  SizeType buckets, UInt32* output) noexcept
        {
            if (output == nullptr || buckets == 0 || maximum < minimum) { return 0; }
            for (SizeType i = 0; i < buckets; ++i) { output[i] = 0; }
            if (values == nullptr) { return 0; }
            const UInt64 span = static_cast<UInt64>(maximum) - static_cast<UInt64>(minimum) + 1u;
            SizeType inside = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 value = values[i];
                if (value < minimum || value > maximum) { continue; }
                const UInt64 offset = static_cast<UInt64>(value) - static_cast<UInt64>(minimum);
                SizeType bucket = static_cast<SizeType>(offset / span * buckets +
                    (offset % span) * buckets / span);
                if (bucket >= buckets) { bucket = buckets - 1; }
                ++output[bucket];
                ++inside;
            }
            return inside;
        }
        /// <summary>计算无符号样本滑动窗口均值。</summary>
        /// <param name="samples">样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="window">窗口宽度。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>输出个数；参数非法返回 0。</returns>
        static SizeType MovingAverage(const UInt64* samples, SizeType count, SizeType window,
                                      UInt64* output) noexcept
        {
            if (samples == nullptr || output == nullptr || window == 0 || window > count) { return 0; }
            UInt64 sum = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                sum += samples[i];
                if (i >= window) { sum -= samples[i - window]; }
                if (i + 1 >= window)
                {
                    output[i + 1 - window] = sum / static_cast<UInt64>(window);
                }
            }
            return count - window + 1;
        }
        /// <summary>计算最大回撤。</summary>
        /// <param name="samples">样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="drawdown">输出最大回撤值。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] static bool MaxDrawdown(const UInt64* samples, SizeType count,
                                               UInt64& drawdown) noexcept
        {
            if (samples == nullptr || count == 0) { return false; }
            UInt64 peak = samples[0], best = 0;
            for (SizeType i = 1; i < count; ++i)
            {
                if (samples[i] > peak) { peak = samples[i]; }
                else
                {
                    const UInt64 drop = peak - samples[i];
                    if (drop > best) { best = drop; }
                }
            }
            drawdown = best;
            return true;
        }
        /// <summary>计算累计和。</summary>
        /// <param name="samples">样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>输出个数。</returns>
        static SizeType CumulativeSum(const UInt64* samples, SizeType count, UInt64* output) noexcept
        {
            if (samples == nullptr || output == nullptr) { return 0; }
            UInt64 running = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                running += samples[i];
                output[i] = running;
            }
            return count;
        }
        /// <summary>统计严格大于阈值的样本个数。</summary>
        /// <param name="samples">样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="threshold">阈值。</param>
        /// <returns>个数。</returns>
        [[nodiscard]] static SizeType CountAbove(const UInt64* samples, SizeType count,
                                                   UInt64 threshold) noexcept
        {
            if (samples == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i) { if (samples[i] > threshold) { ++total; } }
            return total;
        }
    };
}
#endif  // ASL_DIAGNOSTICS_HISTOGRAMKERNELS_H
