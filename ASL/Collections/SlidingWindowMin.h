// ASL/Collections/SlidingWindowMin.h
// 滑动窗口最小值
#ifndef ASL_COLLECTIONS_SLIDINGWINDOWMIN_H
#define ASL_COLLECTIONS_SLIDINGWINDOWMIN_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>滑动窗口最小值工具。</summary>
    class SlidingWindowMin final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SlidingWindowMin() = delete;
        /// <summary>用单调队列计算每个定长窗口的最小值。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，需大于 0。</param>
        /// <param name="output">输出缓冲区，长度为 count - window + 1。</param>
        /// <returns>输出窗口最小值个数；参数非法返回 0。</returns>
        static SizeType Compute(const Int32* data, SizeType count, SizeType window, Int32* output)
        {
            if (window == 0 || window > count) { return 0; }
            SizeType* deque = new SizeType[count];
            SizeType head = 0, tail = 0, outCount = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                while (head < tail && data[deque[tail - 1]] >= data[i]) { --tail; }
                deque[tail++] = i;
                if (i >= window && deque[head] <= i - window) { ++head; }
                if (i + 1 >= window) { output[outCount++] = data[deque[head]]; }
            }
            delete[] deque;
            return outCount;
        }
    };
}
#endif  // ASL_COLLECTIONS_SLIDINGWINDOWMIN_H
