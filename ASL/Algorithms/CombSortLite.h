// ASL/Algorithms/CombSortLite.h
// 梳排序
#ifndef ASL_ALGORITHMS_COMBSORTLITE_H
#define ASL_ALGORITHMS_COMBSORTLITE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>梳排序（带 1.3 收缩因子的间隔交换）。</summary>
    /// <remarks>
    /// 冒泡排序的"小值在尾部"要挪很多轮，梳排序用较大间隔先消除远距离逆序，
    /// 再逐步缩小间隔。间隔按 10/13 收缩（整数运算等价于除以 1.3），
    /// 缩到 1 后退化成冒泡，但此时数组已接近有序，只需很少几轮。
    /// </remarks>
    class CombSortLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CombSortLite() = delete;
        /// <summary>升序排序 32 位整数数组。</summary>
        /// <param name="values">待排序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Sort(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            if (count < 2) { return count; }
            SizeType gap = count;
            bool swapped = true;
            while (gap > 1 || swapped)
            {
                gap = gap * 10 / 13;
                if (gap == 0) { gap = 1; }
                swapped = false;
                for (SizeType index = 0; index + gap < count; ++index)
                {
                    if (values[index] > values[index + gap])
                    {
                        const Int32 swap = values[index];
                        values[index] = values[index + gap];
                        values[index + gap] = swap;
                        swapped = true;
                    }
                }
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
            SizeType gap = count;
            bool swapped = true;
            while (gap > 1 || swapped)
            {
                gap = gap * 10 / 13;
                if (gap == 0) { gap = 1; }
                swapped = false;
                for (SizeType index = 0; index + gap < count; ++index)
                {
                    if (values[index] > values[index + gap])
                    {
                        const UInt64 swap = values[index];
                        values[index] = values[index + gap];
                        values[index + gap] = swap;
                        swapped = true;
                    }
                }
            }
            return count;
        }
        /// <summary>统计相邻逆序对个数（用于衡量有序度）。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>逆序对个数。</returns>
        [[nodiscard]] static SizeType CountInversions(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count < 2) { return 0; }
            SizeType total = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                total += values[index] < values[index - 1] ? 1u : 0u;
            }
            return total;
        }
    };
}
#endif  // ASL_ALGORITHMS_COMBSORTLITE_H
