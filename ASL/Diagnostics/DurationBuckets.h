// ASL/Diagnostics/DurationBuckets.h
// 耗时对数量化直方图
#ifndef ASL_DIAGNOSTICS_DURATIONBUCKETS_H
#define ASL_DIAGNOSTICS_DURATIONBUCKETS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>耗时对数量化直方图工具。</summary>
    class DurationBuckets final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DurationBuckets() = delete;
        /// <summary>32 桶耗时直方图。</summary>
        struct Histogram
        {
            /// <summary>各桶计数（下标 0 为零耗时，1-31 为二进制量级，32 归入 31）。</summary>
            UInt32 Buckets[32] = {};
        };
        /// <summary>计算耗时所属的对数量级桶。</summary>
        /// <param name="durationMicros">耗时微秒。</param>
        /// <returns>桶下标（0-31）。</returns>
        [[nodiscard]] static UInt32 BucketOf(UInt64 durationMicros) noexcept
        {
            if (durationMicros == 0) { return 0; }
            UInt32 bucket = 1;
            UInt64 value = durationMicros;
            while (value > 1)
            {
                value >>= 1;
                ++bucket;
                if (bucket >= 31) { return 31; }
            }
            return bucket;
        }
        /// <summary>累计耗时样本到直方图。</summary>
        /// <param name="durations">耗时数组。</param>
        /// <param name="count">样本数量。</param>
        /// <param name="histogram">输出直方图（先清零）。</param>
        /// <returns>输出样本数。</returns>
        static SizeType Build(const UInt64* durations, SizeType count, Histogram& histogram) noexcept
        {
            for (SizeType i = 0; i < 32; ++i) { histogram.Buckets[i] = 0; }
            if (durations == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                ++histogram.Buckets[BucketOf(durations[i])];
            }
            return count;
        }
        /// <summary>返回桶上界（含）。</summary>
        /// <param name="bucket">桶下标。</param>
        /// <returns>上界微秒；桶 31 返回最大值。</returns>
        [[nodiscard]] static UInt64 UpperBound(UInt32 bucket) noexcept
        {
            if (bucket == 0) { return 0; }
            if (bucket >= 31) { return 0xFFFFFFFFFFFFFFFFull; }
            return (1ull << bucket) - 1ull;
        }
        /// <summary>返回桶下界（含）。</summary>
        /// <param name="bucket">桶下标。</param>
        /// <returns>下界微秒；桶 0 返回 0。</returns>
        [[nodiscard]] static UInt64 LowerBound(UInt32 bucket) noexcept
        {
            if (bucket == 0) { return 0; }
            return 1ull << (bucket - 1);
        }
        /// <summary>统计直方图样本总数。</summary>
        /// <param name="histogram">直方图。</param>
        /// <returns>样本总数。</returns>
        [[nodiscard]] static SizeType TotalCount(const Histogram& histogram) noexcept
        {
            SizeType total = 0;
            for (SizeType i = 0; i < 32; ++i) { total += histogram.Buckets[i]; }
            return total;
        }
    };
}
#endif  // ASL_DIAGNOSTICS_DURATIONBUCKETS_H
