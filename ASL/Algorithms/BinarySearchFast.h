// ASL/Algorithms/BinarySearchFast.h
// 三路二分查找
#ifndef ASL_ALGORITHMS_BINARYSEARCHFAST_H
#define ASL_ALGORITHMS_BINARYSEARCHFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>三路比较的二分查找。</summary>
    /// <remarks>
    /// 命中即返回，未命中时同时给出插入位置（第一个大于目标的下标）。
    /// 与只返回插入位置的上下界版本互补：查找成功比冷二分少一次边界回查，
    /// 失败时调用方还能直接把它当有序表的插入点使用。
    /// </remarks>
    class BinarySearchLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BinarySearchLite() = delete;
        /// <summary>查找目标值所在下标。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>命中返回下标，否则返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType Find(const Int32* values, SizeType count,
                                           Int32 target) noexcept
        {
            SizeType position = 0;
            if (TryFind(values, count, target, position)) { return position; }
            return InvalidIndex;
        }
        /// <summary>查找目标值，并输出下标或插入位置。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <param name="position">命中时为下标，未命中时为插入位置。</param>
        /// <returns>命中返回 true。</returns>
        static bool TryFind(const Int32* values, SizeType count, Int32 target,
                            SizeType& position) noexcept
        {
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + ((high - low) >> 1);
                const Int32 value = values[middle];
                if (value < target) { low = middle + 1; }
                else if (value > target) { high = middle; }
                else
                {
                    position = middle;
                    return true;
                }
            }
            position = low;
            return false;
        }
        /// <summary>查找升序数组中最后一个等于目标值的下标。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>命中返回下标，否则返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FindLast(const Int32* values, SizeType count,
                                               Int32 target) noexcept
        {
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + ((high - low) >> 1);
                if (values[middle] <= target) { low = middle + 1; }
                else { high = middle; }
            }
            if (low == 0 || values[low - 1] != target) { return InvalidIndex; }
            return low - 1;
        }
        /// <summary>取目标值的插入位置。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>保持有序的最小插入下标。</returns>
        [[nodiscard]] static SizeType InsertionPoint(const Int32* values, SizeType count,
                                                     Int32 target) noexcept
        {
            SizeType position = 0;
            (void)TryFind(values, count, target, position);
            return position;
        }
    };
}
#endif  // ASL_ALGORITHMS_BINARYSEARCHFAST_H
