// ASL/Algorithms/UpperBoundBranchless.h
// 无分支二分上界
#ifndef ASL_ALGORITHMS_UPPERBOUNDBRANCHLESS_H
#define ASL_ALGORITHMS_UPPERBOUNDBRANCHLESS_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>无分支的二分上界查找。</summary>
    /// <remarks>
    /// 与下界只差一处比较方向（&lt; 改为 &lt;=）：上界给出"第一个大于目标"的位置，
    /// 与下界配对即可得到等值区间 [lower, upper)。循环体的其余部分完全一致，
    /// 因此两者的分支预测行为也相同。
    /// </remarks>
    class UpperBoundBranchless final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UpperBoundBranchless() = delete;
        /// <summary>在升序数组中查找第一个大于目标值的下标。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>下标；全部不大于目标时返回 count。</returns>
        [[nodiscard]] static SizeType UpperBound(const Int32* values, SizeType count,
                                                 Int32 target) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType first = 0;
            SizeType remaining = count;
            while (remaining > 0)
            {
                const SizeType half = remaining >> 1;
                const SizeType middle = first + half;
                const bool goRight = values[middle] <= target;
                first = goRight ? middle + 1 : first;
                remaining = goRight ? remaining - half - 1 : half;
            }
            return first;
        }
        /// <summary>在升序数组中查找第一个大于目标值的下标（64 位）。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>下标；全部不大于目标时返回 count。</returns>
        [[nodiscard]] static SizeType UpperBoundUInt64(const UInt64* values, SizeType count,
                                                       UInt64 target) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType first = 0;
            SizeType remaining = count;
            while (remaining > 0)
            {
                const SizeType half = remaining >> 1;
                const SizeType middle = first + half;
                const bool goRight = values[middle] <= target;
                first = goRight ? middle + 1 : first;
                remaining = goRight ? remaining - half - 1 : half;
            }
            return first;
        }
        /// <summary>统计严格小于目标值的元素个数。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>元素个数。</returns>
        [[nodiscard]] static SizeType CountLess(const Int32* values, SizeType count,
                                                Int32 target) noexcept
        {
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] >= target) { break; }
                ++total;
            }
            return total;
        }
        /// <summary>取等值区间的宽度（等于目标值的元素个数）。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>宽度。</returns>
        [[nodiscard]] static SizeType EqualRangeWidth(const Int32* values, SizeType count,
                                                      Int32 target) noexcept
        {
            SizeType low = 0;
            SizeType remaining = count;
            while (remaining > 0)
            {
                const SizeType half = remaining >> 1;
                const SizeType middle = low + half;
                const bool goRight = values[middle] < target;
                low = goRight ? middle + 1 : low;
                remaining = goRight ? remaining - half - 1 : half;
            }
            return UpperBound(values + low, count - low, target);
        }
    };
}
#endif  // ASL_ALGORITHMS_UPPERBOUNDBRANCHLESS_H
