// ASL/Algorithms/PeakDetectFast.h
// 峰值检测
#ifndef ASL_ALGORITHMS_PEAKDETECTFAST_H
#define ASL_ALGORITHMS_PEAKDETECTFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>一维浮点序列的局部极值统计。</summary>
    /// <remarks>
    /// 局部峰要求严格大于左右邻点，因此平台（连续相等）不会重复计数；
    /// 首尾样本没有一側邻点，一律不参与极值判定。
    /// 下标查询在空序列时返回 InvalidIndex，调用方可据此判断失败。
    /// </remarks>
    class PeakDetectFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PeakDetectFast() = delete;
        /// <summary>统计局部峰的个数。</summary>
        /// <param name="values">样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <returns>严格局部峰的数量。</returns>
        [[nodiscard]] static SizeType CountPeaks(const Float32* values, SizeType count) noexcept
        {
            if (values == nullptr || count < 3) { return 0; }
            SizeType peaks = 0;
            for (SizeType index = 1; index + 1 < count; ++index)
            {
                if (values[index] > values[index - 1] && values[index] > values[index + 1]) { ++peaks; }
            }
            return peaks;
        }
        /// <summary>查找最大样本的下标。</summary>
        /// <param name="values">样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <returns>首个最大值的下标；空指针或个数为 0 返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType MaxIndex(const Float32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            SizeType best = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] > values[best]) { best = index; }
            }
            return best;
        }
        /// <summary>查找最小样本的下标。</summary>
        /// <param name="values">样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <returns>首个最小值的下标；空指针或个数为 0 返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType MinIndex(const Float32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            SizeType best = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] < values[best]) { best = index; }
            }
            return best;
        }
    };
}
#endif  // ASL_ALGORITHMS_PEAKDETECTFAST_H
