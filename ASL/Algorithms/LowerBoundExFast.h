// ASL/Algorithms/LowerBoundExFast.h
// 首个不小于目标的位置
#ifndef ASL_ALGORITHMS_LOWERBOUNDEXFAST_H
#define ASL_ALGORITHMS_LOWERBOUNDEXFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>非降序数组上的下界查找。</summary>
    /// <remarks>
    /// 下界结果是"第一个大于等于目标"的下标，因此它同时就是小于目标的
    /// 元素个数，CountLess 直接复用同一套收敛过程。
    /// 带提示版本先用 hint 剪掉一半搜索区间，适合上一次查找位置的续查。
    /// </remarks>
    class LowerBoundExFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LowerBoundExFast() = delete;
        /// <summary>找首个不小于目标的下标。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">查找值。</param>
        /// <returns>下标；全部小于目标时返回 count。</returns>
        [[nodiscard]] static SizeType Apply(const Int32* data, SizeType count,
                                            Int32 target) noexcept
        {
            return WithHint(data, count, target, 0);
        }
        /// <summary>带提示位置的下界查找。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">查找值。</param>
        /// <param name="start">提示下标，超出范围时被夹到 count。</param>
        /// <returns>下标；全部小于目标时返回 count。</returns>
        [[nodiscard]] static SizeType WithHint(const Int32* data, SizeType count, Int32 target,
                                               SizeType start) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            const SizeType hint = start < count ? start : count;
            SizeType low = 0;
            SizeType high = count;
            if (hint > 0 && !(data[hint - 1] < target)) { high = hint; }
            else { low = hint; }
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] < target) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
        }
        /// <summary>统计严格小于目标的元素个数。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">比较值。</param>
        /// <returns>元素个数。</returns>
        [[nodiscard]] static SizeType CountLess(const Int32* data, SizeType count,
                                                Int32 target) noexcept
        {
            return Apply(data, count, target);
        }
    };
}
#endif  // ASL_ALGORITHMS_LOWERBOUNDEXFAST_H
