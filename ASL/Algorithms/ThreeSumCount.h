// ============================================================================
//  ASL/Algorithms/ThreeSumCount.h
//  有序数组三数之和小于阈值的组合计数（双指针 O(n^2)）
// ============================================================================
#ifndef ASL_ALGORITHMS_THREESUMCOUNT_H
#define ASL_ALGORITHMS_THREESUMCOUNT_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>有序数组三数组合计数。</summary>
    class ThreeSumCount final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ThreeSumCount() = delete;

        /// <summary>统计 i&lt;j&lt;k 且三者之和小于阈值的组合数。</summary>
        /// <param name="sorted">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="limit">严格上界（和须小于该值）。</param>
        /// <returns>组合数量。</returns>
        [[nodiscard]] static SizeType CountLess(const Int64* sorted, SizeType count,
                                                 Int64 limit) noexcept
        {
            if (sorted == nullptr || count < 3) { return 0; }
            SizeType total = 0;
            for (SizeType first = 0; first + 2 < count; ++first)
            {
                SizeType left = first + 1;
                SizeType right = count - 1;
                while (left < right)
                {
                    const Int64 sum = sorted[first] + sorted[left] + sorted[right];
                    if (sum < limit)
                    {
                        total += right - left;
                        ++left;
                    }
                    else
                    {
                        --right;
                    }
                }
            }
            return total;
        }

        /// <summary>统计三数之和恰好等于目标的组合数。</summary>
        /// <param name="sorted">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标和。</param>
        /// <returns>组合数量。</returns>
        [[nodiscard]] static SizeType CountEqual(const Int64* sorted, SizeType count,
                                                  Int64 target) noexcept
        {
            if (sorted == nullptr || count < 3) { return 0; }
            SizeType total = 0;
            for (SizeType first = 0; first + 2 < count; ++first)
            {
                SizeType left = first + 1;
                SizeType right = count - 1;
                while (left < right)
                {
                    const Int64 sum = sorted[first] + sorted[left] + sorted[right];
                    if (sum == target)
                    {
                        if (sorted[left] == sorted[right])
                        {
                            const SizeType width = right - left + 1;
                            total += width * (width - 1) / 2;
                            break;
                        }
                        SizeType leftCount = 1;
                        while (left + 1 < right && sorted[left] == sorted[left + 1])
                        {
                            ++left;
                            ++leftCount;
                        }
                        SizeType rightCount = 1;
                        while (right - 1 > left && sorted[right] == sorted[right - 1])
                        {
                            --right;
                            ++rightCount;
                        }
                        total += leftCount * rightCount;
                        ++left;
                        --right;
                    }
                    else if (sum < target)
                    {
                        ++left;
                    }
                    else
                    {
                        --right;
                    }
                }
            }
            return total;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_THREESUMCOUNT_H
