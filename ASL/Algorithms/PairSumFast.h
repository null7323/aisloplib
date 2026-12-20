// ============================================================================
//  ASL/Algorithms/PairSumFast.h
//  有序数组双指针配对求和：判定、计数与小于阈值对数
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  两数之和、预算组合与阈值计数若对每个元素二分查找，复杂度为 O(n log n)
//  或 O(n²)。在升序数组上使用左右指针，每步至少移动一端，O(n) 即可判定
//  是否存在目标和、统计相等对数量（正确处理重复值）以及统计和小于阈值的
//  对数，额外空间 O(1)。
// ============================================================================
#ifndef ASL_ALGORITHMS_PAIRSUMFAST_H
#define ASL_ALGORITHMS_PAIRSUMFAST_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>升序数组双指针配对求和工具。</summary>
    class PairSumFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PairSumFast() = delete;

        /// <summary>判断是否存在两个不同下标元素之和等于目标值。</summary>
        /// <typeparam name="T">支持加法与小于比较的类型。</typeparam>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标和。</param>
        /// <returns>存在返回 true；数组为空或不足两个元素返回 false。</returns>
        template <typename T>
        [[nodiscard]] static bool HasPairWithSum(const T* data, SizeType count,
                                                   const T& target)
        {
            if (data == nullptr || count < 2) { return false; }
            SizeType left = 0;
            SizeType right = count - 1;
            while (left < right)
            {
                const T sum = data[left] + data[right];
                if (sum < target) { ++left; }
                else if (target < sum) { --right; }
                else { return true; }
            }
            return false;
        }

        /// <summary>统计和等于目标值的不同下标对数。</summary>
        /// <typeparam name="T">支持加法、小于与相等比较的类型。</typeparam>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标和。</param>
        /// <returns>满足 i&lt;j 且 data[i]+data[j]==target 的对数。</returns>
        template <typename T>
        [[nodiscard]] static SizeType CountPairsWithSum(const T* data,
                                                          SizeType count,
                                                          const T& target)
        {
            if (data == nullptr || count < 2) { return 0; }
            SizeType left = 0;
            SizeType right = count - 1;
            SizeType pairs = 0;
            while (left < right)
            {
                const T sum = data[left] + data[right];
                if (sum < target)
                {
                    ++left;
                }
                else if (target < sum)
                {
                    --right;
                }
                else if (data[left] == data[right])
                {
                    const SizeType group = right - left + 1;
                    pairs += group * (group - 1) / 2;
                    break;
                }
                else
                {
                    const T leftValue = data[left];
                    const T rightValue = data[right];
                    SizeType leftCount = 1;
                    while (left + leftCount < right &&
                           data[left + leftCount] == leftValue)
                    {
                        ++leftCount;
                    }
                    SizeType rightCount = 1;
                    while (right >= rightCount + left &&
                           data[right - rightCount] == rightValue)
                    {
                        ++rightCount;
                    }
                    pairs += leftCount * rightCount;
                    left += leftCount;
                    right -= rightCount;
                }
            }
            return pairs;
        }

        /// <summary>统计和严格小于上界的下标对数。</summary>
        /// <typeparam name="T">支持加法与小于比较的类型。</typeparam>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="limit">严格上界。</param>
        /// <returns>满足 i&lt;j 且 data[i]+data[j]&lt;limit 的对数。</returns>
        template <typename T>
        [[nodiscard]] static SizeType CountPairsLessThan(const T* data,
                                                           SizeType count,
                                                           const T& limit)
        {
            if (data == nullptr || count < 2) { return 0; }
            SizeType left = 0;
            SizeType right = count - 1;
            SizeType pairs = 0;
            while (left < right)
            {
                if (data[left] + data[right] < limit)
                {
                    pairs += right - left;
                    ++left;
                }
                else
                {
                    --right;
                }
            }
            return pairs;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_PAIRSUMFAST_H
