// ASL/Algorithms/BinaryInsertionSort.h
// 二分插入排序
#ifndef ASL_ALGORITHMS_BINARYINSERTIONSORT_H
#define ASL_ALGORITHMS_BINARYINSERTIONSORT_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>二分定位的插入排序（稳定）。</summary>
    /// <remarks>
    /// 线性插入排序把一半时间花在"往前找位置"的比较上；这里改为在有序前缀里
    /// 二分定位，比较次数从 O(n²) 降到 O(n log n)，搬移次数不变。
    /// 定位用"第一个大于 value 的位置"，相等元素因此不会被跨过，排序是稳定的。
    /// </remarks>
    class BinaryInsertionSort final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BinaryInsertionSort() = delete;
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
                const SizeType position = UpperBound(values, index, value);
                SizeType cursor = index;
                while (cursor > position)
                {
                    values[cursor] = values[cursor - 1];
                    --cursor;
                }
                values[position] = value;
            }
            return count;
        }
        /// <summary>在前 count 个有序元素中定位 value 的插入点。</summary>
        /// <param name="values">有序数组。</param>
        /// <param name="count">已排序前缀长度。</param>
        /// <param name="value">待插入值。</param>
        /// <returns>第一个大于 value 的下标。</returns>
        [[nodiscard]] static SizeType UpperBound(const Int32* values, SizeType count,
                                                 Int32 value) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + ((high - low) >> 1);
                if (values[middle] <= value) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
        }
        /// <summary>判断数组是否已升序排列。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>已排序返回 true。</returns>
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
#endif  // ASL_ALGORITHMS_BINARYINSERTIONSORT_H
