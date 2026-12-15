// ============================================================================
//  Extension/Algorithms/SubarrayClassics.h
//  子数组经典问题：
//    * MaximumProduct          —— 最大乘积连续子数组
//    * LongestTurbulentLength  —— 最长湍流子数组长度
//    * MaximumSumCircular      —— 环形数组的最大子段和
// ============================================================================
#ifndef ASL_EXTENSION_SUBARRAYCLASSICS_H
#define ASL_EXTENSION_SUBARRAYCLASSICS_H

#include "../../ASL/Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>子数组经典算法集合。</summary>
    class SubarrayClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        SubarrayClassics() = delete;

        /// <summary>最大乘积连续子数组（允许负负得正）。</summary>
        /// <param name="values">元素数组。</param>
        /// <param name="count">元素个数；0 或空指针返回 0。</param>
        /// <returns>最大连续乘积；结果按 <c>Int64</c> 计算，可能溢出。</returns>
        [[nodiscard]] static Int64 MaximumProduct(const Int32* values,
                                                  SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            Int64 maximum = values[0];
            Int64 minimum = values[0];
            Int64 best = values[0];
            for (SizeType index = 1; index < count; ++index)
            {
                const Int64 value = static_cast<Int64>(values[index]);
                if (value < 0)
                {
                    const Int64 temporary = maximum;
                    maximum = minimum;
                    minimum = temporary;
                }
                maximum = maximum * value > value ? maximum * value : value;
                minimum = minimum * value < value ? minimum * value : value;
                if (maximum > best) { best = maximum; }
            }
            return best;
        }

        /// <summary>最长湍流子数组长度（相邻比较符号交替）。</summary>
        /// <param name="values">元素数组。</param>
        /// <param name="count">元素个数；0 或空指针返回 0。</param>
        /// <returns>最长湍流子数组长度。</returns>
        [[nodiscard]] static SizeType LongestTurbulentLength(const Int32* values,
                                                             SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            SizeType best = 1;
            SizeType current = 1;
            for (SizeType index = 1; index < count; ++index)
            {
                if (values[index] == values[index - 1])
                {
                    current = 1;
                    continue;
                }
                const bool rising = values[index] > values[index - 1];
                if (index >= 2)
                {
                    const bool previousRising = values[index - 1] > values[index - 2];
                    current = rising == previousRising ? 2 : current + 1;
                }
                else
                {
                    current = 2;
                }
                if (current > best) { best = current; }
            }
            return best;
        }

        /// <summary>环形数组的最大子段和（不能取空段）。</summary>
        /// <param name="values">元素数组。</param>
        /// <param name="count">元素个数；0 或空指针返回 0。</param>
        /// <returns>最大环形子段和；结果按 <c>Int64</c> 计算，可能溢出。</returns>
        [[nodiscard]] static Int64 MaximumSumCircular(const Int32* values,
                                                      SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            Int64 maximumEnding = values[0];
            Int64 minimumEnding = values[0];
            Int64 maximum = values[0];
            Int64 minimum = values[0];
            Int64 total = values[0];
            for (SizeType index = 1; index < count; ++index)
            {
                const Int64 value = static_cast<Int64>(values[index]);
                total += value;
                maximumEnding = maximumEnding + value > value
                                    ? maximumEnding + value
                                    : value;
                minimumEnding = minimumEnding + value < value
                                    ? minimumEnding + value
                                    : value;
                if (maximumEnding > maximum) { maximum = maximumEnding; }
                if (minimumEnding < minimum) { minimum = minimumEnding; }
            }
            if (maximum < 0) { return maximum; }
            const Int64 wrapped = total - minimum;
            return wrapped > maximum ? wrapped : maximum;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_EXTENSION_SUBARRAYCLASSICS_H
