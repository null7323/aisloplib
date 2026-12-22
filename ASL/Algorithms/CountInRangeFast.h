// ASL/Algorithms/CountInRangeFast.h
// 有序数组中落在闭区间的元素个数
#ifndef ASL_ALGORITHMS_COUNTINRANGEFAST_H
#define ASL_ALGORITHMS_COUNTINRANGEFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>用两次二分统计非降序数组落在 [lower, upper] 内的元素个数。</summary>
    /// <remarks>
    /// 直接扫描是 O(n)，这里把它拆成"不大于上界"减去"小于下界"两次二分，
    /// 复杂度降到 O(log n)，长数组上做区间计数非常划算。
    /// 下界大于上界时返回 0，调用方不必自己判空区间。
    /// </remarks>
    class CountInRangeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CountInRangeFast() = delete;
        /// <summary>统计落在 [lower, upper] 内的元素个数。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="lower">区间下界（含）。</param>
        /// <param name="upper">区间上界（含）。</param>
        /// <returns>元素个数；下界大于上界或参数非法时返回 0。</returns>
        [[nodiscard]] static SizeType Apply(const Int32* data, SizeType count, Int32 lower,
                                           Int32 upper) noexcept
        {
            if (data == nullptr || count == 0 || lower > upper) { return 0; }
            const SizeType below = CountLess(data, count, lower);
            const SizeType atMost = CountLessOrEqual(data, count, upper);
            return atMost > below ? atMost - below : 0;
        }
        /// <summary>统计严格小于给定值的元素个数。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">比较值。</param>
        /// <returns>元素个数。</returns>
        [[nodiscard]] static SizeType CountLess(const Int32* data, SizeType count,
                                                Int32 value) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] < value) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
        }
        /// <summary>统计不大于给定值的元素个数。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">比较值。</param>
        /// <returns>元素个数。</returns>
        [[nodiscard]] static SizeType CountLessOrEqual(const Int32* data, SizeType count,
                                                      Int32 value) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] <= value) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
        }
    };
}
#endif  // ASL_ALGORITHMS_COUNTINRANGEFAST_H
