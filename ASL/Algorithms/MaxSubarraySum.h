// ASL/Algorithms/MaxSubarraySum.h
// 最大子数组和
#ifndef ASL_ALGORITHMS_MAXSUBARRAYSUM_H
#define ASL_ALGORITHMS_MAXSUBARRAYSUM_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>最大子数组和工具。</summary>
    class MaxSubarraySum final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MaxSubarraySum() = delete;
        /// <summary>用 Kadane 算法求非空连续子数组的最大和。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="best">输出最大和。</param>
        /// <returns>数组非空返回 true。</returns>
        [[nodiscard]] static bool Compute(const Int32* data, SizeType count, Int32& best)
        {
            if (count == 0) { return false; }
            Int32 current = data[0], result = data[0];
            for (SizeType i = 1; i < count; ++i)
            {
                current = (current > 0) ? current + data[i] : data[i];
                if (current > result) { result = current; }
            }
            best = result;
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_MAXSUBARRAYSUM_H
