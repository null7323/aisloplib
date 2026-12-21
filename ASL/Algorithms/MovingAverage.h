// ASL/Algorithms/MovingAverage.h
// 定长滑动窗口均值
#ifndef ASL_ALGORITHMS_MOVINGAVERAGE_H
#define ASL_ALGORITHMS_MOVINGAVERAGE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>定长滑动窗口均值工具。</summary>
    class MovingAverage final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MovingAverage() = delete;
        /// <summary>计算整数数组每个定长窗口的整数均值（向零截断）。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度。</param>
        /// <param name="output">输出数组，长度至少为 count - window + 1。</param>
        /// <returns>输出元素个数；参数非法返回 0。</returns>
        static SizeType Apply(const Int32* data, SizeType count, SizeType window, Int32* output)
        {
            if (window == 0 || window > count) { return 0; }
            Int64 sum = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                sum += data[i];
                if (i >= window) { sum -= data[i - window]; }
                if (i + 1 >= window)
                {
                    output[i + 1 - window] = static_cast<Int32>(sum / static_cast<Int64>(window));
                }
            }
            return count - window + 1;
        }
    };
}
#endif  // ASL_ALGORITHMS_MOVINGAVERAGE_H
