// ASL/Diagnostics/HistogramBucketIndex.h
// 直方图分桶索引
#ifndef ASL_DIAGNOSTICS_HISTOGRAMBUCKETINDEX_H
#define ASL_DIAGNOSTICS_HISTOGRAMBUCKETINDEX_H
#include "../Core/Types.h"
namespace ASL::Diagnostics
{
    /// <summary>按 2 的幂分桶的直方图索引。</summary>
    /// <remarks>
    /// 延迟/尺寸分布通常跨越多个数量级，按最高有效位分桶即可得到
    /// 直观的对数刻度；索引只需一次位宽度计算，无需浮点对数。
    /// </remarks>
    class HistogramBucketIndex final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HistogramBucketIndex() = delete;
        /// <summary>取分桶下标。</summary>
        /// <param name="value">样本值。</param>
        /// <param name="bucketCount">桶数量上限。</param>
        /// <returns>桶下标；0 归入 0 号桶，超出上限钳制到最后一个桶。</returns>
        [[nodiscard]] static SizeType Index(UInt64 value, SizeType bucketCount) noexcept
        {
            if (bucketCount == 0) { return 0; }
            if (value == 0) { return 0; }
            SizeType bucket = 1;
            UInt64 limit = 2;
            while (value >= limit && bucket + 1 < bucketCount)
            {
                ++bucket;
                limit <<= 1;
                if (limit == 0) { break; }
            }
            return bucket;
        }
        /// <summary>桶的代表值（该桶下界）。</summary>
        /// <param name="bucket">桶下标。</param>
        /// <returns>下界值。</returns>
        [[nodiscard]] static UInt64 BucketLowerBound(SizeType bucket) noexcept
        {
            if (bucket == 0) { return 0; }
            if (bucket >= 64) { return 1ull << 63; }
            return static_cast<UInt64>(1) << (bucket - 1);
        }
        /// <summary>批量统计到计数数组。</summary>
        /// <param name="values">样本数组。</param>
        /// <param name="count">样本数。</param>
        /// <param name="buckets">计数数组。</param>
        /// <param name="bucketCount">桶数量。</param>
        /// <returns>参与统计的样本数。</returns>
        static SizeType Accumulate(const UInt64* values, SizeType count, SizeType* buckets,
                                   SizeType bucketCount)
        {
            if (values == nullptr || buckets == nullptr || bucketCount == 0) { return 0; }
            for (SizeType i = 0; i < bucketCount; ++i) { buckets[i] = 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                ++buckets[Index(values[i], bucketCount)];
            }
            return count;
        }
        /// <summary>求累计样本数达到目标的桶（分位数定位）。</summary>
        /// <param name="buckets">计数数组。</param>
        /// <param name="bucketCount">桶数量。</param>
        /// <param name="targetRank">目标累计数。</param>
        /// <returns>桶下标；未达到返回 bucketCount。</returns>
        [[nodiscard]] static SizeType Locate(const SizeType* buckets, SizeType bucketCount,
                                             SizeType targetRank) noexcept
        {
            if (buckets == nullptr) { return bucketCount; }
            SizeType running = 0;
            for (SizeType i = 0; i < bucketCount; ++i)
            {
                running += buckets[i];
                if (running >= targetRank) { return i; }
            }
            return bucketCount;
        }
    };
}
#endif  // ASL_DIAGNOSTICS_HISTOGRAMBUCKETINDEX_H
