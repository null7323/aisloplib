// ASL/Collections/FlatSetKernels.h
// 有序扁平集合二分操作内核
#ifndef ASL_COLLECTIONS_FLATSETKERNELS_H
#define ASL_COLLECTIONS_FLATSETKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>有序扁平集合二分操作内核内核。</summary>
    class FlatSetKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FlatSetKernels() = delete;
        /// <summary>二分查找有序数组。</summary>
        /// <param name="data">升序数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] static bool Contains(const Int32* data, SizeType length, Int32 value) noexcept
        {
            SizeType lo = 0, hi = length;
            while (lo < hi)
            {
                const SizeType mid = lo + (hi - lo) / 2;
                if (data[mid] == value) { return true; }
                if (data[mid] < value) { lo = mid + 1; } else { hi = mid; }
            }
            return false;
        }
        /// <summary>向有序唯一数组插入元素。</summary>
        /// <param name="data">升序数组。</param>
        /// <param name="length">输入输出元素数。</param>
        /// <param name="capacity">数组容量。</param>
        /// <param name="value">待插入值。</param>
        /// <returns>插入成功返回 true，重复或满返回 false。</returns>
        static bool Insert(Int32* data, SizeType& length, SizeType capacity, Int32 value) noexcept
        {
            SizeType lo = 0, hi = length;
            while (lo < hi)
            {
                const SizeType mid = lo + (hi - lo) / 2;
                if (data[mid] == value) { return false; }
                if (data[mid] < value) { lo = mid + 1; } else { hi = mid; }
            }
            if (length >= capacity) { return false; }
            for (SizeType i = length; i > lo; --i) { data[i] = data[i - 1]; }
            data[lo] = value;
            ++length;
            return true;
        }
        /// <summary>从有序数组删除元素。</summary>
        /// <param name="data">升序数组。</param>
        /// <param name="length">输入输出元素数。</param>
        /// <param name="value">待删除值。</param>
        /// <returns>删除成功返回 true。</returns>
        static bool Erase(Int32* data, SizeType& length, Int32 value) noexcept
        {
            SizeType lo = 0, hi = length;
            while (lo < hi)
            {
                const SizeType mid = lo + (hi - lo) / 2;
                if (data[mid] == value)
                {
                    for (SizeType i = mid + 1; i < length; ++i) { data[i - 1] = data[i]; }
                    --length;
                    return true;
                }
                if (data[mid] < value) { lo = mid + 1; } else { hi = mid; }
            }
            return false;
        }
        /// <summary>双指针统计两个有序集合交集大小。</summary>
        /// <param name="a">第一组升序数组。</param>
        /// <param name="na">第一组长度。</param>
        /// <param name="b">第二组升序数组。</param>
        /// <param name="nb">第二组长度。</param>
        /// <returns>交集元素个数。</returns>
        [[nodiscard]] static SizeType IntersectCount(const Int32* a, SizeType na, const Int32* b, SizeType nb) noexcept
        {
            SizeType i = 0, j = 0, count = 0;
            while (i < na && j < nb)
            {
                if (a[i] == b[j]) { ++count; ++i; ++j; }
                else if (a[i] < b[j]) { ++i; }
                else { ++j; }
            }
            return count;
        }
    };
}
#endif  // ASL_COLLECTIONS_FLATSETKERNELS_H
