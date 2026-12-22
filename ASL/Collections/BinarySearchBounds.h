// ASL/Collections/BinarySearchBounds.h
// 二分查找边界（lower/upper bound）
#ifndef ASL_COLLECTIONS_BINARYSEARCHBOUNDS_H
#define ASL_COLLECTIONS_BINARYSEARCHBOUNDS_H
#include "../Core/Types.h"
namespace ASL::Collections
{
    /// <summary>有序数组的边界二分查找。</summary>
    /// <remarks>
    /// 用"半开区间 + 无分支三目"的经典写法，循环内只有一次比较，
    /// 比"命中即返回"的版本更适合有大量重复键的数组。
    /// </remarks>
    class BinarySearchBounds final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BinarySearchBounds() = delete;
        /// <summary>第一个不小于 value 的下标（下界）。</summary>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <returns>下标（可能等于 count）。</returns>
        [[nodiscard]] static SizeType LowerBound(const Int32* data, SizeType count, Int32 value) noexcept
        {
            if (data == nullptr) { return 0; }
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
        /// <summary>第一个大于 value 的下标（上界）。</summary>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <returns>下标（可能等于 count）。</returns>
        [[nodiscard]] static SizeType UpperBound(const Int32* data, SizeType count, Int32 value) noexcept
        {
            if (data == nullptr) { return 0; }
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
        /// <summary>统计 value 的出现次数。</summary>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <returns>出现次数。</returns>
        [[nodiscard]] static SizeType CountEqual(const Int32* data, SizeType count,
                                                 Int32 value) noexcept
        {
            return UpperBound(data, count, value) - LowerBound(data, count, value);
        }
        /// <summary>判断 value 是否存在。</summary>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] static bool Contains(const Int32* data, SizeType count, Int32 value) noexcept
        {
            const SizeType index = LowerBound(data, count, value);
            return index < count && data[index] == value;
        }
    };
}
#endif  // ASL_COLLECTIONS_BINARYSEARCHBOUNDS_H
