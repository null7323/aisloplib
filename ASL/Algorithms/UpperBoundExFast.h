// ASL/Algorithms/UpperBoundExFast.h
// 首个大于目标的位置
#ifndef ASL_ALGORITHMS_UPPERBOUNDEXFAST_H
#define ASL_ALGORITHMS_UPPERBOUNDEXFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>非降序数组上的上界查找。</summary>
    /// <remarks>
    /// 上界结果是"第一个大于目标"的下标，也就是不大于目标的元素个数，
    /// CountLessOrEqual 直接复用同一套收敛过程。
    /// 与下界配合就能得到一个值在数组里的完整出现区间。
    /// </remarks>
    class UpperBoundExFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UpperBoundExFast() = delete;
        /// <summary>找首个大于目标的下标。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">查找值。</param>
        /// <returns>下标；全部不大于目标时返回 count。</returns>
        [[nodiscard]] static SizeType Apply(const Int32* data, SizeType count,
                                            Int32 target) noexcept
        {
            return WithHint(data, count, target, 0);
        }
        /// <summary>带提示位置的上界查找。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">查找值。</param>
        /// <param name="start">提示下标，超出范围时被夹到 count。</param>
        /// <returns>下标；全部不大于目标时返回 count。</returns>
        [[nodiscard]] static SizeType WithHint(const Int32* data, SizeType count, Int32 target,
                                               SizeType start) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            const SizeType hint = start < count ? start : count;
            SizeType low = 0;
            SizeType high = count;
            if (hint > 0 && data[hint - 1] > target) { high = hint; }
            else { low = hint; }
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] <= target) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
        }
        /// <summary>统计不大于目标的元素个数。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">比较值。</param>
        /// <returns>元素个数。</returns>
        [[nodiscard]] static SizeType CountLessOrEqual(const Int32* data, SizeType count,
                                                      Int32 target) noexcept
        {
            return Apply(data, count, target);
        }
    };
}
#endif  // ASL_ALGORITHMS_UPPERBOUNDEXFAST_H
