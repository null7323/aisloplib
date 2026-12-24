// ASL/Diagnostics/LatencyHistogram.h
// 延迟分桶与分位数估算工具
#ifndef ASL_DIAGNOSTICS_LATENCYHISTOGRAM_H
#define ASL_DIAGNOSTICS_LATENCYHISTOGRAM_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>延迟分桶与分位数估算工具内核。</summary>
    class LatencyHistogram final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LatencyHistogram() = delete;
        /// <summary>把微秒延迟映射到对数分桶编号。</summary>
        /// <param name="micros">延迟微秒数。</param>
        /// <param name="bucket">输出桶编号。</param>
        /// <returns>总能映射返回 true。</returns>
        [[nodiscard]] static bool BucketOf(UInt64 micros, SizeType& bucket) noexcept
        {
            bucket = 0;
            UInt64 v = micros;
            while (v >= 10ull && bucket < 15)
            {
                v = (v + 9ull) / 10ull;
                ++bucket;
            }
            return true;
        }
        /// <summary>记录一次延迟样本到对应分桶。</summary>
        /// <param name="micros">延迟微秒数。</param>
        /// <param name="counts">分桶计数数组。</param>
        /// <param name="count">桶数。</param>
        /// <returns>无返回值。</returns>
        static void Record(UInt64 micros, SizeType* counts, SizeType count)
        {
            SizeType bucket = 0;
            BucketOf(micros, bucket);
            if (bucket < count) { ++counts[bucket]; }
        }
        /// <summary>按累计分布求指定百分位所在桶。</summary>
        /// <param name="counts">分桶计数。</param>
        /// <param name="count">桶数。</param>
        /// <param name="percent">百分位 0..100。</param>
        /// <returns>桶编号。</returns>
        [[nodiscard]] static SizeType PercentileBucket(const SizeType* counts, SizeType count, UInt32 percent) noexcept
        {
            if (count == 0) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i) { total += counts[i]; }
            if (total == 0) { return 0; }
            const UInt64 target = static_cast<UInt64>(total) * percent / 100ull;
            UInt64 acc = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                acc += counts[i];
                if (acc >= target && counts[i] > 0) { return i; }
            }
            return count - 1;
        }
    };
}
#endif  // ASL_DIAGNOSTICS_LATENCYHISTOGRAM_H
