// ASL/Data/BucketStatsKernels.h
// 等宽分箱直方图与桶统计内核
#ifndef ASL_DATA_BUCKETSTATSKERNELS_H
#define ASL_DATA_BUCKETSTATSKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>等宽分箱直方图与桶统计内核内核。</summary>
    class BucketStatsKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BucketStatsKernels() = delete;
        /// <summary>按 [low,high) 等宽分箱统计。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="low">下界（含）。</param>
        /// <param name="high">上界（不含）。</param>
        /// <param name="counts">输出计数数组。</param>
        /// <param name="bins">桶数。</param>
        /// <returns>参数合法返回 true，越界值被忽略。</returns>
        static bool Histogram(const Int32* data, SizeType length, Int32 low, Int32 high, SizeType* counts, SizeType bins)
        {
            if (bins == 0 || high <= low) { return false; }
            for (SizeType i = 0; i < bins; ++i) { counts[i] = 0; }
            const Int64 span = static_cast<Int64>(high) - static_cast<Int64>(low);
            for (SizeType i = 0; i < length; ++i)
            {
                const Int64 offset = static_cast<Int64>(data[i]) - static_cast<Int64>(low);
                if (offset < 0 || offset >= span) { continue; }
                const SizeType bin = static_cast<SizeType>(offset * static_cast<Int64>(bins) / span);
                ++counts[bin];
            }
            return true;
        }
        /// <summary>返回计数最大的桶下标（并列取靠前）。</summary>
        /// <param name="counts">计数数组。</param>
        /// <param name="bins">桶数。</param>
        /// <returns>桶下标，空数组返回 0。</returns>
        [[nodiscard]] static SizeType TopBucket(const SizeType* counts, SizeType bins) noexcept
        {
            if (bins == 0) { return 0; }
            SizeType best = 0;
            for (SizeType i = 1; i < bins; ++i)
            {
                if (counts[i] > counts[best]) { best = i; }
            }
            return best;
        }
        /// <summary>计算指定桶计数占全部样本的比例。</summary>
        /// <param name="counts">计数数组。</param>
        /// <param name="bins">桶数。</param>
        /// <param name="bin">目标桶。</param>
        /// <returns>占比，总数或下标非法返回 0。</returns>
        [[nodiscard]] static double BucketMean(const SizeType* counts, SizeType bins, SizeType bin) noexcept
        {
            if (bin >= bins) { return 0.0; }
            SizeType total = 0;
            for (SizeType i = 0; i < bins; ++i) { total += counts[i]; }
            return (total == 0) ? 0.0 : static_cast<double>(counts[bin]) / static_cast<double>(total);
        }
    };
}
#endif  // ASL_DATA_BUCKETSTATSKERNELS_H
