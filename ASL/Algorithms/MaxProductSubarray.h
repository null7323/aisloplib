// ============================================================================
//  ASL/Algorithms/MaxProductSubarray.h
//  最大连续子数组乘积（同时维护当前最大与最小乘积）
// ============================================================================
#ifndef ASL_ALGORITHMS_MAXPRODUCTSUBARRAY_H
#define ASL_ALGORITHMS_MAXPRODUCTSUBARRAY_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>最大连续子数组乘积计算。</summary>
    class MaxProductSubarray final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MaxProductSubarray() = delete;

        /// <summary>返回非空数组的最大连续子数组乘积。</summary>
        /// <param name="data">整数数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最大乘积；空输入返回 0。</returns>
        [[nodiscard]] static Int64 MaxProduct(const Int64* data, SizeType count) noexcept
        {
            if (data == nullptr || count == 0) { return 0; }
            Int64 best = data[0];
            Int64 currentMax = data[0];
            Int64 currentMin = data[0];
            for (SizeType index = 1; index < count; ++index)
            {
                const Int64 value = data[index];
                if (value == 0)
                {
                    currentMax = 0;
                    currentMin = 0;
                }
                else if (value > 0)
                {
                    const Int64 a = currentMax * value;
                    const Int64 b = currentMin * value;
                    currentMax = value > a ? value : a;
                    currentMin = value < b ? value : b;
                }
                else
                {
                    const Int64 nextMax = currentMin * value;
                    const Int64 nextMin = currentMax * value;
                    currentMax = value > nextMax ? value : nextMax;
                    currentMin = value < nextMin ? value : nextMin;
                }
                if (currentMax > best) { best = currentMax; }
            }
            return best;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_MAXPRODUCTSUBARRAY_H
