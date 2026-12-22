// ASL/Algorithms/BinarySearchLastFast.h
// 有序数组中最后一个匹配位置
#ifndef ASL_ALGORITHMS_BINARYSEARCHLASTFAST_H
#define ASL_ALGORITHMS_BINARYSEARCHLASTFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>在非降序数组中定位最后一个等于（或小于）目标的元素。</summary>
    /// <remarks>
    /// 一律用"上界减一"的写法收敛，重复元素再多也只是多走几次循环，
    /// 不会退化成线性扫描。找不到时统一返回 count，
    /// 调用方可以据此判断是否存在，不必再引入哨兵值。
    /// </remarks>
    class BinarySearchLastFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BinarySearchLastFast() = delete;
        /// <summary>找最后一个等于目标的元素。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">查找值。</param>
        /// <returns>下标；不存在时返回 count。</returns>
        [[nodiscard]] static SizeType Apply(const Int32* data, SizeType count,
                                           Int32 target) noexcept
        {
            if (data == nullptr || count == 0) { return count; }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] <= target) { low = middle + 1; }
                else { high = middle; }
            }
            if (low == 0 || data[low - 1] != target) { return count; }
            return low - 1;
        }
        /// <summary>找最后一个小于目标的元素。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">比较值。</param>
        /// <returns>下标；不存在时返回 count。</returns>
        [[nodiscard]] static SizeType LastLess(const Int32* data, SizeType count,
                                               Int32 target) noexcept
        {
            if (data == nullptr || count == 0) { return count; }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] < target) { low = middle + 1; }
                else { high = middle; }
            }
            if (low == 0) { return count; }
            return low - 1;
        }
        /// <summary>找最后一个不大于目标的元素。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">比较值。</param>
        /// <returns>下标；不存在时返回 count。</returns>
        [[nodiscard]] static SizeType LastLessOrEqual(const Int32* data, SizeType count,
                                                     Int32 target) noexcept
        {
            if (data == nullptr || count == 0) { return count; }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] <= target) { low = middle + 1; }
                else { high = middle; }
            }
            if (low == 0) { return count; }
            return low - 1;
        }
    };
}
#endif  // ASL_ALGORITHMS_BINARYSEARCHLASTFAST_H
