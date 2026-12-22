// ASL/Algorithms/ArgMinScan.h
// 最小值下标
#ifndef ASL_ALGORITHMS_ARGMINSCAN_H
#define ASL_ALGORITHMS_ARGMINSCAN_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>定位最小值所在下标。</summary>
    /// <remarks>
    /// 只保存"当前最小值的下标"而不是值本身，每轮比较仍然要读内存，
    /// 但省去一次把值写回寄存器的往返；`First` 严格小于才更新，
    /// `Last` 小于等于才更新，两者分别给出最左/最右的极值位置。
    /// </remarks>
    class ArgMinScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ArgMinScan() = delete;
        /// <summary>求第一个最小值下标。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>下标；空数组返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType First(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            SizeType best = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] < values[best]) { best = index; }
            }
            return best;
        }
        /// <summary>求最后一个最小值下标。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>下标；空数组返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType Last(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            SizeType best = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] <= values[best]) { best = index; }
            }
            return best;
        }
        /// <summary>求第一个最小值下标（64 位无符号）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>下标；空数组返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FirstUInt64(const UInt64* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            SizeType best = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] < values[best]) { best = index; }
            }
            return best;
        }
        /// <summary>统计等于最小值的元素个数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>个数；空数组返回 0。</returns>
        [[nodiscard]] static SizeType CountMinimal(const Int32* values, SizeType count) noexcept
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
#endif  // ASL_ALGORITHMS_ARGMINSCAN_H
