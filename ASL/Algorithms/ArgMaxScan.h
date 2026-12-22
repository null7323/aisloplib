// ASL/Algorithms/ArgMaxScan.h
// 最大值下标
#ifndef ASL_ALGORITHMS_ARGMAXSCAN_H
#define ASL_ALGORITHMS_ARGMAXSCAN_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>定位最大值所在下标。</summary>
    /// <remarks>
    /// 与最小值版本对称：`First` 用严格大于保证取到最左极值，
    /// `Last` 用大于等于保证取到最右极值。稳定排序等场景通常要前者，
    /// 而"最近一次峰值"这类统计要后者。
    /// </remarks>
    class ArgMaxScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ArgMaxScan() = delete;
        /// <summary>求第一个最大值下标。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>下标；空数组返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType First(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            SizeType best = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] > values[best]) { best = index; }
            }
            return best;
        }
        /// <summary>求最后一个最大值下标。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>下标；空数组返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType Last(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            SizeType best = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] >= values[best]) { best = index; }
            }
            return best;
        }
        /// <summary>求第一个最大值下标（64 位无符号）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>下标；空数组返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FirstUInt64(const UInt64* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            SizeType best = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] > values[best]) { best = index; }
            }
            return best;
        }
        /// <summary>统计等于最大值的元素个数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>个数；空数组返回 0。</returns>
        [[nodiscard]] static SizeType CountMaximal(const Int32* values, SizeType count) noexcept
        {
            const SizeType position = First(values, count);
            if (position == InvalidIndex) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += values[index] == values[position] ? 1u : 0u;
            }
            return total;
        }
    };
}
#endif  // ASL_ALGORITHMS_ARGMAXSCAN_H
