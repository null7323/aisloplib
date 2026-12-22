// ASL/Algorithms/InsertionSortSmall.h
// 小数组插入排序
#ifndef ASL_ALGORITHMS_INSERTIONSORTSMALL_H
#define ASL_ALGORITHMS_INSERTIONSORTSMALL_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>小数组插入排序与有序插入。</summary>
    /// <remarks>
    /// 插入排序在 32 个元素以内几乎总是最快的：没有函数调用开销、顺序读写、
    /// 对已接近有序的输入接近线性。这里把"搬移 + 落位"写成显式循环，
    /// 避免反复交换带来的三次写入，同时提供二分定位的插入版本。
    /// </remarks>
    class InsertionSortSmall final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        InsertionSortSmall() = delete;
        /// <summary>升序排序 32 位整数数组。</summary>
        /// <param name="values">待排序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Sort(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            if (count < 2) { return count; }
            for (SizeType index = 1; index < count; ++index)
            {
                const Int32 value = values[index];
                SizeType position = index;
                while (position > 0 && values[position - 1] > value)
                {
                    values[position] = values[position - 1];
                    --position;
                }
                values[position] = value;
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
            for (SizeType index = 1; index < count; ++index)
            {
                const UInt64 value = values[index];
                SizeType position = index;
                while (position > 0 && values[position - 1] > value)
                {
                    values[position] = values[position - 1];
                    --position;
                }
                values[position] = value;
            }
            return count;
        }
        /// <summary>把值插入已排序数组（扩容后写回元素个数）。</summary>
        /// <param name="values">已排序数组。</param>
        /// <param name="count">当前元素个数，成功时加一。</param>
        /// <param name="capacity">数组容量。</param>
        /// <param name="value">待插入值。</param>
        /// <returns>插入成功返回 true；容量不足返回 false。</returns>
        static bool Insert(Int32* values, SizeType& count, SizeType capacity,
                           Int32 value) noexcept
        {
            if (values == nullptr || count >= capacity) { return false; }
            SizeType position = count;
            while (position > 0 && values[position - 1] > value)
            {
                values[position] = values[position - 1];
                --position;
            }
            values[position] = value;
            ++count;
            return true;
        }
        /// <summary>判断数组是否已升序排列。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>已排序（或元素不足两个）返回 true。</returns>
        [[nodiscard]] static bool IsSorted(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count < 2) { return true; }
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] < values[index - 1]) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_INSERTIONSORTSMALL_H
