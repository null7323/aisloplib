// ASL/Algorithms/SortKernels.h
// 排序与选择内核
#ifndef ASL_ALGORITHMS_SORTKERNELS_H
#define ASL_ALGORITHMS_SORTKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>排序与选择内核工具。</summary>
    class SortKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SortKernels() = delete;
        /// <summary>判断数组是否升序。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>升序返回 true。</returns>
        [[nodiscard]] static bool IsSorted(const Int32* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return true; }
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i] < data[i - 1]) { return false; }
            }
            return true;
        }
        /// <summary>原地插入排序（小数组与近乎有序数据高效）。</summary>
        /// <param name="data">待排序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType InsertionSort(Int32* data, SizeType count) noexcept
        {
            if (data == nullptr) { return 0; }
            for (SizeType i = 1; i < count; ++i)
            {
                const Int32 value = data[i];
                SizeType j = i;
                while (j > 0 && data[j - 1] > value) { data[j] = data[j - 1]; --j; }
                data[j] = value;
            }
            return count;
        }
        /// <summary>快速选择，把第 k 小元素放到下标 k。</summary>
        /// <param name="data">数组，允许被重排。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="k">目标下标（0 起算）。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] static bool QuickSelect(Int32* data, SizeType count, SizeType k) noexcept
        {
            if (data == nullptr || k >= count) { return false; }
            SizeType left = 0, right = count - 1;
            while (left < right)
            {
                const Int32 pivot = data[left + (right - left) / 2];
                SizeType i = left, j = right;
                while (i <= j)
                {
                    while (data[i] < pivot) { ++i; }
                    while (data[j] > pivot) { --j; }
                    if (i <= j)
                    {
                        const Int32 temporary = data[i];
                        data[i] = data[j];
                        data[j] = temporary;
                        ++i;
                        if (j == 0) { break; }
                        --j;
                    }
                }
                if (k <= j) { right = j; }
                else if (k >= i) { left = i; }
                else { break; }
            }
            return true;
        }
        /// <summary>求三个数的中位数。</summary>
        /// <param name="a">第一个数。</param>
        /// <param name="b">第二个数。</param>
        /// <param name="c">第三个数。</param>
        /// <returns>中位数。</returns>
        [[nodiscard]] static Int32 MedianOf3(Int32 a, Int32 b, Int32 c) noexcept
        {
            if (a > b) { const Int32 t = a; a = b; b = t; }
            if (b > c) { b = c; if (a > b) { b = a; } }
            return b;
        }
        /// <summary>把偶数稳定移到奇数前面。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>偶数个数。</returns>
        static SizeType PartitionEven(Int32* data, SizeType count)
        {
            if (data == nullptr || count == 0) { return 0; }
            Int32* temporary = new Int32[count];
            SizeType evens = 0;
            for (SizeType i = 0; i < count; ++i) { if ((data[i] & 1) == 0) { ++evens; } }
            SizeType evenPos = 0, oddPos = evens;
            for (SizeType i = 0; i < count; ++i)
            {
                if ((data[i] & 1) == 0) { temporary[evenPos++] = data[i]; }
                else { temporary[oddPos++] = data[i]; }
            }
            for (SizeType i = 0; i < count; ++i) { data[i] = temporary[i]; }
            delete[] temporary;
            return evens;
        }
    };
}
#endif  // ASL_ALGORITHMS_SORTKERNELS_H
