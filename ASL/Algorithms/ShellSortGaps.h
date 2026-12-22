// ASL/Algorithms/ShellSortGaps.h
// 希尔排序（Knuth 增量）
#ifndef ASL_ALGORITHMS_SHELLSORTGAPS_H
#define ASL_ALGORITHMS_SHELLSORTGAPS_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>希尔排序与增量序列。</summary>
    /// <remarks>
    /// 先用大步长把元素搬到大致位置，最后一步步长为 1 时数组已接近有序，
    /// 插入排序只需少量搬移。Knuth 序列 1,4,13,40,…（3h+1）的最坏复杂度
    /// 约为 O(n^1.5)，只需要一次加法与一次乘法就能从上一个增量推出下一个。
    /// </remarks>
    class ShellSortGaps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ShellSortGaps() = delete;
        /// <summary>升序排序 32 位整数数组。</summary>
        /// <param name="values">待排序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Sort(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            if (count < 2) { return count; }
            SizeType gap = 1;
            while (gap < count / 3) { gap = gap * 3 + 1; }
            while (gap > 0)
            {
                for (SizeType index = gap; index < count; ++index)
                {
                    const Int32 value = values[index];
                    SizeType position = index;
                    while (position >= gap && values[position - gap] > value)
                    {
                        values[position] = values[position - gap];
                        position -= gap;
                    }
                    values[position] = value;
                }
                gap /= 3;
            }
            return count;
        }
        /// <summary>升序排序 64 位无符号数组。</summary>
        /// <param name="values">待排序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType SortUInt64(UInt64* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            if (count < 2) { return count; }
            SizeType gap = 1;
            while (gap < count / 3) { gap = gap * 3 + 1; }
            while (gap > 0)
            {
                for (SizeType index = gap; index < count; ++index)
                {
                    const UInt64 value = values[index];
                    SizeType position = index;
                    while (position >= gap && values[position - gap] > value)
                    {
                        values[position] = values[position - gap];
                        position -= gap;
                    }
                    values[position] = value;
                }
                gap /= 3;
            }
            return count;
        }
        /// <summary>给出不超过 count 的首个 Knuth 增量。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>初始增量；count 小于 2 返回 0。</returns>
        [[nodiscard]] static SizeType InitialGap(SizeType count) noexcept
        {
            if (count < 2) { return 0; }
            SizeType gap = 1;
            while (gap < count / 3) { gap = gap * 3 + 1; }
            return gap;
        }
    };
}
#endif  // ASL_ALGORITHMS_SHELLSORTGAPS_H
