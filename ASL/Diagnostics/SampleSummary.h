// ASL/Diagnostics/SampleSummary.h
// 样本概要统计工具
#ifndef ASL_DIAGNOSTICS_SAMPLESUMMARY_H
#define ASL_DIAGNOSTICS_SAMPLESUMMARY_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>样本概要统计工具工具。</summary>
    class SampleSummary final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SampleSummary() = delete;
        /// <summary>样本概要统计结果。</summary>
        struct Stats
        {
            /// <summary>最小值。</summary>
            UInt64 Min = 0;
            /// <summary>最大值。</summary>
            UInt64 Max = 0;
            /// <summary>整数均值。</summary>
            UInt64 Mean = 0;
            /// <summary>末样本值。</summary>
            UInt64 Last = 0;
            /// <summary>末值减首值（回落时 0）。</summary>
            UInt64 Delta = 0;
            /// <summary>样本个数。</summary>
            SizeType Count = 0;
        };
        /// <summary>计算无符号样本概要。</summary>
        /// <param name="samples">样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="stats">输出统计。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] static bool Compute(const UInt64* samples, SizeType count, Stats& stats) noexcept
        {
            stats = Stats();
            if (samples == nullptr || count == 0) { return false; }
            UInt64 minimum = samples[0], maximum = samples[0], sum = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const UInt64 value = samples[i];
                if (value < minimum) { minimum = value; }
                if (value > maximum) { maximum = value; }
                sum += value;
            }
            stats.Min = minimum;
            stats.Max = maximum;
            stats.Mean = sum / static_cast<UInt64>(count);
            stats.Last = samples[count - 1];
            stats.Delta = samples[count - 1] >= samples[0] ? samples[count - 1] - samples[0] : 0;
            stats.Count = count;
            return true;
        }
        /// <summary>返回极差。</summary>
        /// <param name="stats">统计数据。</param>
        /// <returns>最大值减最小值。</returns>
        [[nodiscard]] static UInt64 Range(const Stats& stats) noexcept
        {
            return stats.Max >= stats.Min ? stats.Max - stats.Min : 0;
        }
        /// <summary>把样本线性归一化到 [0, scale]。</summary>
        /// <param name="samples">样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="scale">目标上界。</param>
        /// <returns>输出个数；参数非法返回 0。</returns>
        static SizeType Normalize(const UInt64* samples, SizeType count, UInt32* output,
                                  UInt32 scale = 1000) noexcept
        {
            Stats stats;
            if (output == nullptr || !Compute(samples, count, stats)) { return 0; }
            const UInt64 span = Range(stats);
            if (span == 0)
            {
                for (SizeType i = 0; i < count; ++i) { output[i] = 0; }
                return count;
            }
            for (SizeType i = 0; i < count; ++i)
            {
                const UInt64 offset = samples[i] - stats.Min;
                output[i] = static_cast<UInt32>(offset / span * scale + (offset % span) * scale / span);
            }
            return count;
        }
        /// <summary>统计严格大于阈值的样本个数。</summary>
        /// <param name="samples">样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="threshold">阈值。</param>
        /// <returns>个数。</returns>
        [[nodiscard]] static SizeType CountGreater(const UInt64* samples, SizeType count,
                                                     UInt64 threshold) noexcept
        {
            if (samples == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i) { if (samples[i] > threshold) { ++total; } }
            return total;
        }
    };
}
#endif  // ASL_DIAGNOSTICS_SAMPLESUMMARY_H
