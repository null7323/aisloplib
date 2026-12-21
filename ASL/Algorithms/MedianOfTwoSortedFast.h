// ============================================================================
//  ASL/Algorithms/MedianOfTwoSortedFast.h
//  两个有序数组中位数与第 k 小元素：O(log(m+n)) 分割二分
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  合并两个有序序列再取中位数需要 O(m+n) 时间与等长额外空间。对分割点
//  做二分只需 O(log(m+n)) 且零分配；本文件在 Int32 极值处使用哨兵边界，
//  用 Int64 计算偶数中位数的平均值以避免溢出。
// ============================================================================
#ifndef ASL_ALGORITHMS_MEDIANOFTWOSORTEDFAST_H
#define ASL_ALGORITHMS_MEDIANOFTWOSORTEDFAST_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>两条升序 Int32 数组的中位数与顺序统计工具。</summary>
    class MedianOfTwoSortedFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MedianOfTwoSortedFast() = delete;

        /// <summary>计算两个升序数组中位数。</summary>
        /// <param name="left">第一条升序数组。</param>
        /// <param name="leftCount">左数组长度。</param>
        /// <param name="right">第二条升序数组。</param>
        /// <param name="rightCount">右数组长度。</param>
        /// <param name="result">成功时写入中位数。</param>
        /// <returns>至少有一个元素且指针有效返回 true。</returns>
        [[nodiscard]] static bool FindMedian(const Int32* left, SizeType leftCount,
                                               const Int32* right,
                                               SizeType rightCount,
                                               double& result) noexcept
        {
            if (leftCount + rightCount == 0) { return false; }
            if ((leftCount > 0 && left == nullptr) ||
                (rightCount > 0 && right == nullptr))
            {
                return false;
            }
            const SizeType total = leftCount + rightCount;
            const SizeType half = (total + 1) / 2;
            SizeType low = 0;
            SizeType high = leftCount;
            const Int32 minSentinel = static_cast<Int32>(0x80000000u);
            const Int32 maxSentinel = 0x7FFFFFFF;
            while (low <= high)
            {
                const SizeType i = low + (high - low) / 2;
                const SizeType j = half - i;
                if (j > rightCount)
                {
                    low = i + 1;
                    continue;
                }
                const Int32 leftMax = (i == 0) ? minSentinel : left[i - 1];
                const Int32 leftMin = (i == leftCount) ? maxSentinel : left[i];
                const Int32 rightMax = (j == 0) ? minSentinel : right[j - 1];
                const Int32 rightMin = (j == rightCount) ? maxSentinel : right[j];
                if (leftMax <= rightMin && rightMax <= leftMin)
                {
                    const Int32 hiSide = leftMax > rightMax ? leftMax : rightMax;
                    if ((total & 1u) != 0)
                    {
                        result = static_cast<double>(hiSide);
                    }
                    else
                    {
                        const Int32 loSide = leftMin < rightMin ? leftMin : rightMin;
                        result = (static_cast<Int64>(hiSide) +
                                  static_cast<Int64>(loSide)) * 0.5;
                    }
                    return true;
                }
                if (leftMax > rightMin) { high = i - 1; }
                else { low = i + 1; }
            }
            return false;
        }

        /// <summary>查找合并后第 k 小元素（0 基）。</summary>
        /// <param name="left">第一条升序数组。</param>
        /// <param name="leftCount">左数组长度。</param>
        /// <param name="right">第二条升序数组。</param>
        /// <param name="rightCount">右数组长度。</param>
        /// <param name="k">0 基序号，必须小于两数组长度之和。</param>
        /// <param name="result">成功时写入第 k 小元素。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] static bool Kth(const Int32* left, SizeType leftCount,
                                        const Int32* right, SizeType rightCount,
                                        SizeType k, Int32& result) noexcept
        {
            if (k >= leftCount + rightCount) { return false; }
            if ((leftCount > 0 && left == nullptr) ||
                (rightCount > 0 && right == nullptr))
            {
                return false;
            }
            const SizeType needed = k + 1;
            SizeType low = leftCount < needed ? needed - rightCount : 0;
            SizeType high = leftCount < needed ? leftCount : needed;
            const Int32 minSentinel = static_cast<Int32>(0x80000000u);
            const Int32 maxSentinel = 0x7FFFFFFF;
            while (low <= high)
            {
                const SizeType i = low + (high - low) / 2;
                const SizeType j = needed - i;
                if (j > rightCount)
                {
                    low = i + 1;
                    continue;
                }
                const Int32 leftMax = (i == 0) ? minSentinel : left[i - 1];
                const Int32 leftMin = (i == leftCount) ? maxSentinel : left[i];
                const Int32 rightMax = (j == 0) ? minSentinel : right[j - 1];
                const Int32 rightMin = (j == rightCount) ? maxSentinel : right[j];
                if (leftMax <= rightMin && rightMax <= leftMin)
                {
                    result = leftMax > rightMax ? leftMax : rightMax;
                    return true;
                }
                if (leftMax > rightMin) { high = i - 1; }
                else { low = i + 1; }
            }
            return false;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_MEDIANOFTWOSORTEDFAST_H
