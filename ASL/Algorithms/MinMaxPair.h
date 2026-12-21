// ASL/Algorithms/MinMaxPair.h
// 一次遍历极值
#ifndef ASL_ALGORITHMS_MINMAXPAIR_H
#define ASL_ALGORITHMS_MINMAXPAIR_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>一次遍历极值工具。</summary>
    class MinMaxPair final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MinMaxPair() = delete;
        /// <summary>一次遍历同时求出整数数组的最小值与最大值。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="minVal">输出最小值。</param>
        /// <param name="maxVal">输出最大值。</param>
        /// <returns>数组非空返回 true。</returns>
        [[nodiscard]] static bool Compute(const Int32* data, SizeType count,
                                          Int32& minVal, Int32& maxVal)
        {
            if (count == 0) { return false; }
            Int32 lo = data[0], hi = data[0];
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i] < lo) { lo = data[i]; }
                if (data[i] > hi) { hi = data[i]; }
            }
            minVal = lo;
            maxVal = hi;
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_MINMAXPAIR_H
