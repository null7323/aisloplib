// ASL/Algorithms/BinarySearchKernels.h
// 有序数组二分查找内核
#ifndef ASL_ALGORITHMS_BINARYSEARCHKERNELS_H
#define ASL_ALGORITHMS_BINARYSEARCHKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>有序数组二分查找内核工具。</summary>
    class BinarySearchKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BinarySearchKernels() = delete;
        /// <summary>返回首个大于等于给定值的下标。</summary>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <returns>下标，范围 [0, count]。</returns>
        [[nodiscard]] static SizeType LowerBound(const Int32* data, SizeType count, Int32 value) noexcept
        {
            SizeType low = 0, high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] < value) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
        }
        /// <summary>返回首个大于给定值的下标。</summary>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <returns>下标，范围 [0, count]。</returns>
        [[nodiscard]] static SizeType UpperBound(const Int32* data, SizeType count, Int32 value) noexcept
        {
            SizeType low = 0, high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] <= value) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
        }
        /// <summary>判断升序数组中是否存在目标值。</summary>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] static bool Contains(const Int32* data, SizeType count, Int32 value) noexcept
        {
            const SizeType index = LowerBound(data, count, value);
            return index < count && data[index] == value;
        }
        /// <summary>统计有序数组中等于目标值的元素个数。</summary>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <returns>相等元素个数。</returns>
        [[nodiscard]] static SizeType CountEqual(const Int32* data, SizeType count, Int32 value) noexcept
        {
            return UpperBound(data, count, value) - LowerBound(data, count, value);
        }
        /// <summary>查找最接近目标值的元素下标（并列取较小下标）。</summary>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <param name="index">输出下标。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] static bool NearestIndex(const Int32* data, SizeType count, Int32 value,
                                               SizeType& index) noexcept
        {
            if (data == nullptr || count == 0) { return false; }
            const SizeType pos = LowerBound(data, count, value);
            if (pos == 0) { index = 0; return true; }
            if (pos == count) { index = count - 1; return true; }
            const Int64 leftDiff = static_cast<Int64>(value) - data[pos - 1];
            const Int64 rightDiff = static_cast<Int64>(data[pos]) - value;
            index = rightDiff < leftDiff ? pos : pos - 1;
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_BINARYSEARCHKERNELS_H
