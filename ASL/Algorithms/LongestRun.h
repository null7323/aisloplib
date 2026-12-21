// ASL/Algorithms/LongestRun.h
// 最长连续等值段
#ifndef ASL_ALGORITHMS_LONGESTRUN_H
#define ASL_ALGORITHMS_LONGESTRUN_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>最长连续等值段工具。</summary>
    class LongestRun final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LongestRun() = delete;
        /// <summary>计算数组中相邻元素值相同的最长连续段长度。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最长等值段长度；空数组返回 0。</returns>
        [[nodiscard]] static SizeType Length(const Int32* data, SizeType count)
        {
            SizeType best = 0, current = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (i > 0 && data[i] == data[i - 1]) { ++current; }
                else { current = 1; }
                if (current > best) { best = current; }
            }
            return best;
        }
    };
}
#endif  // ASL_ALGORITHMS_LONGESTRUN_H
