// ASL/Collections/InsertionSortLite.h
// 二分定位插入排序
#ifndef ASL_COLLECTIONS_INSERTIONSORTLITE_H
#define ASL_COLLECTIONS_INSERTIONSORTLITE_H
#include "../Core/Types.h"
namespace ASL::Collections
{
    /// <summary>小数组插入排序（二分定位 + 整体后移）。</summary>
    /// <remarks>
    /// 元素较少（约 32 以内）时插入排序比通用排序更快；
    /// 定位插入点用二分而不是线性回扫，移动阶段内层只是一个赋值循环。
    /// </remarks>
    class InsertionSortLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        InsertionSortLite() = delete;
        /// <summary>升序排序。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>执行的移动次数。</returns>
        static SizeType Sort(Int32* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return 0; }
            SizeType moves = 0;
            for (SizeType i = 1; i < count; ++i)
            {
                const Int32 value = data[i];
                SizeType low = 0;
                SizeType high = i;
                while (low < high)
                {
                    const SizeType middle = low + (high - low) / 2;
                    if (data[middle] <= value) { low = middle + 1; }
                    else { high = middle; }
                }
                for (SizeType j = i; j > low; --j)
                {
                    data[j] = data[j - 1];
                    ++moves;
                }
                data[low] = value;
            }
            return moves;
        }
        /// <summary>判断数组是否已升序。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>已排序返回 true。</returns>
        [[nodiscard]] static bool IsSorted(const Int32* data, SizeType count) noexcept
        {
            if (data == nullptr) { return true; }
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i - 1] > data[i]) { return false; }
            }
            return true;
        }
        /// <summary>把单个元素插入已排序数组（保持有序）。</summary>
        /// <param name="data">数组，前 count 个元素已升序。</param>
        /// <param name="count">当前元素个数。</param>
        /// <param name="capacity">数组容量。</param>
        /// <param name="value">待插入值。</param>
        /// <returns>插入后的元素个数；容量不足返回原个数。</returns>
        static SizeType Insert(Int32* data, SizeType count, SizeType capacity, Int32 value) noexcept
        {
            if (data == nullptr || count >= capacity) { return count; }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] <= value) { low = middle + 1; }
                else { high = middle; }
            }
            for (SizeType j = count; j > low; --j)
            {
                data[j] = data[j - 1];
            }
            data[low] = value;
            return count + 1;
        }
    };
}
#endif  // ASL_COLLECTIONS_INSERTIONSORTLITE_H
