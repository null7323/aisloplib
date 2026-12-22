// ASL/Algorithms/InsertionSortRange.h
// 任意区间的插入排序与移动次数统计
#ifndef ASL_ALGORITHMS_INSERTIONSORTRANGE_H
#define ASL_ALGORITHMS_INSERTIONSORTRANGE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>对数组的任意下标区间做稳定的插入排序。</summary>
    /// <remarks>
    /// 只在 [first, last) 内比较和移动，区间之外的元素不会被触碰，
    /// 因此可以先把几乎有序的长数组切成若干段分别排序。
    /// 元素移动次数恰好等于区间内的逆序对数，两个统计方法用同一口径。
    /// </remarks>
    class InsertionSortRange final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        InsertionSortRange() = delete;
        /// <summary>对 [first, last) 区间做插入排序。</summary>
        /// <param name="data">数组。</param>
        /// <param name="first">区间起始下标（含）。</param>
        /// <param name="last">区间结束下标（不含）。</param>
        /// <returns>元素移动次数；参数非法或区间不足两个元素时返回 0。</returns>
        static SizeType Apply(Int32* data, SizeType first, SizeType last) noexcept
        {
            if (data == nullptr || first >= last) { return 0; }
            SizeType moves = 0;
            for (SizeType index = first + 1; index < last; ++index)
            {
                const Int32 value = data[index];
                SizeType hole = index;
                while (hole > first && data[hole - 1] > value)
                {
                    data[hole] = data[hole - 1];
                    --hole;
                    ++moves;
                }
                if (hole != index) { data[hole] = value; }
            }
            return moves;
        }
        /// <summary>判断区间是否已按非降序排列。</summary>
        /// <param name="data">数组。</param>
        /// <param name="first">区间起始下标（含）。</param>
        /// <param name="last">区间结束下标（不含）。</param>
        /// <returns>已有序或区间元素不足两个时返回 true。</returns>
        [[nodiscard]] static bool Sorted(const Int32* data, SizeType first,
                                         SizeType last) noexcept
        {
            if (data == nullptr || first >= last) { return true; }
            for (SizeType index = first + 1; index < last; ++index)
            {
                if (data[index - 1] > data[index]) { return false; }
            }
            return true;
        }
        /// <summary>统计区间内的元素移动次数（逆序对数）。</summary>
        /// <param name="data">数组，不会被改写。</param>
        /// <param name="first">区间起始下标（含）。</param>
        /// <param name="last">区间结束下标（不含）。</param>
        /// <returns>把区间排好序所需的移动次数；参数非法返回 0。</returns>
        [[nodiscard]] static SizeType Shifts(const Int32* data, SizeType first,
                                            SizeType last) noexcept
        {
            if (data == nullptr || first >= last) { return 0; }
            SizeType total = 0;
            for (SizeType index = first + 1; index < last; ++index)
            {
                for (SizeType scan = first; scan < index; ++scan)
                {
                    if (data[scan] > data[index]) { ++total; }
                }
            }
            return total;
        }
    };
}
#endif  // ASL_ALGORITHMS_INSERTIONSORTRANGE_H
