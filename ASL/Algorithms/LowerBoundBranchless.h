// ASL/Algorithms/LowerBoundBranchless.h
// 无分支二分下界
#ifndef ASL_ALGORITHMS_LOWERBOUNDBRANCHLESS_H
#define ASL_ALGORITHMS_LOWERBOUNDBRANCHLESS_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>无分支的二分下界查找。</summary>
    /// <remarks>
    /// 经典二分的 if/else 在随机数据上几乎必定预测失败，一次失败约等于十几次算术。
    /// 这里把"是否右移"改写成条件选择，循环体只剩两次比较与一次加法，
    /// 步数固定为 ⌈log2(n+1)⌉，便于编译器做无分支展开。
    /// </remarks>
    class LowerBoundBranchless final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LowerBoundBranchless() = delete;
        /// <summary>在升序数组中查找第一个不小于目标值的下标。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>下标；全部小于目标时返回 count。</returns>
        [[nodiscard]] static SizeType LowerBound(const Int32* values, SizeType count,
                                                 Int32 target) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType first = 0;
            SizeType remaining = count;
            while (remaining > 0)
            {
                const SizeType half = remaining >> 1;
                const SizeType middle = first + half;
                const bool goRight = values[middle] < target;
                first = goRight ? middle + 1 : first;
                remaining = goRight ? remaining - half - 1 : half;
            }
            return first;
        }
        /// <summary>在升序数组中查找第一个不小于目标值的下标（64 位）。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>下标；全部小于目标时返回 count。</returns>
        [[nodiscard]] static SizeType LowerBoundUInt64(const UInt64* values, SizeType count,
                                                       UInt64 target) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType first = 0;
            SizeType remaining = count;
            while (remaining > 0)
            {
                const SizeType half = remaining >> 1;
                const SizeType middle = first + half;
                const bool goRight = values[middle] < target;
                first = goRight ? middle + 1 : first;
                remaining = goRight ? remaining - half - 1 : half;
            }
            return first;
        }
        /// <summary>判断升序数组是否含有目标值。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>含有返回 true。</returns>
        [[nodiscard]] static bool Contains(const Int32* values, SizeType count,
                                           Int32 target) noexcept
        {
            const SizeType position = LowerBound(values, count, target);
            return position < count && values[position] == target;
        }
        /// <summary>统计升序数组中等于目标值的元素个数。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>重复次数。</returns>
        [[nodiscard]] static SizeType CountEqual(const Int32* values, SizeType count,
                                                 Int32 target) noexcept
        {
            SizeType total = 0;
            for (SizeType index = LowerBound(values, count, target); index < count; ++index)
            {
                if (values[index] != target) { break; }
                ++total;
            }
            return total;
        }
    };
}
#endif  // ASL_ALGORITHMS_LOWERBOUNDBRANCHLESS_H
