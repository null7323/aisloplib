// ASL/Algorithms/BucketHistogram.h
// 分桶直方图与峰值
#ifndef ASL_ALGORITHMS_BUCKETHISTOGRAM_H
#define ASL_ALGORITHMS_BUCKETHISTOGRAM_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>分桶直方图与峰值定位。</summary>
    /// <remarks>
    /// 桶下标用"右移 shift 位后取模"得到，等价于按高比特切分，
    /// 所以相近的数值必然落进相邻的桶，峰值与分位数都能保持局部性。
    /// 调用方提供桶数组，函数只做累加，不做任何分配。
    /// </remarks>
    class BucketHistogram final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BucketHistogram() = delete;
        /// <summary>按高比特分桶统计。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="buckets">桶数组。</param>
        /// <param name="bucketCount">桶个数，必须大于 0。</param>
        /// <param name="shift">右移位数，用于取高比特。</param>
        /// <returns>写入的桶个数。</returns>
        static SizeType Build(const UInt32* values, SizeType count, SizeType* buckets,
                              SizeType bucketCount, Int32 shift = 0) noexcept
        {
            if (buckets == nullptr || bucketCount == 0) { return 0; }
            for (SizeType index = 0; index < bucketCount; ++index) { buckets[index] = 0; }
            if (values == nullptr) { return bucketCount; }
            if (shift < 0) { shift = 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                ++buckets[(values[index] >> shift) % bucketCount];
            }
            return bucketCount;
        }
        /// <summary>统计所有桶的总数。</summary>
        /// <param name="buckets">桶数组。</param>
        /// <param name="bucketCount">桶个数。</param>
        /// <returns>元素总数。</returns>
        [[nodiscard]] static SizeType Total(const SizeType* buckets, SizeType bucketCount) noexcept
        {
            if (buckets == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < bucketCount; ++index) { total += buckets[index]; }
            return total;
        }
        /// <summary>取元素最多的桶下标。</summary>
        /// <param name="buckets">桶数组。</param>
        /// <param name="bucketCount">桶个数。</param>
        /// <returns>峰值桶下标；空桶数组返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType Peak(const SizeType* buckets,
                                           SizeType bucketCount) noexcept
        {
            if (buckets == nullptr || bucketCount == 0) { return InvalidIndex; }
            SizeType best = 0;
            for (SizeType index = 1; index < bucketCount; ++index)
            {
                if (buckets[index] > buckets[best]) { best = index; }
            }
            return best;
        }
        /// <summary>按累计计数估算分位数所在的桶。</summary>
        /// <param name="buckets">桶数组。</param>
        /// <param name="bucketCount">桶个数。</param>
        /// <param name="numerator">分位数的分子（如 95）。</param>
        /// <param name="denominator">分位数的分母（如 100）。</param>
        /// <returns>桶下标；参数非法返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType QuantileBucket(const SizeType* buckets, SizeType bucketCount,
                                                     SizeType numerator,
                                                     SizeType denominator) noexcept
        {
            if (buckets == nullptr || bucketCount == 0 || denominator == 0) { return InvalidIndex; }
            const SizeType total = Total(buckets, bucketCount);
            if (total == 0) { return InvalidIndex; }
            const SizeType wanted = (total * numerator + denominator - 1) / denominator;
            SizeType running = 0;
            for (SizeType index = 0; index < bucketCount; ++index)
            {
                running += buckets[index];
                if (running >= wanted) { return index; }
            }
            return bucketCount - 1;
        }
    };
}
#endif  // ASL_ALGORITHMS_BUCKETHISTOGRAM_H
