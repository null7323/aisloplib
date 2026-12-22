// ASL/Algorithms/SlidingMaxDeque.h
// 单调队列滑动窗口最大值
#ifndef ASL_ALGORITHMS_SLIDINGMAXDEQUE_H
#define ASL_ALGORITHMS_SLIDINGMAXDEQUE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>滑动窗口最大值（单调下标队列）。</summary>
    /// <remarks>
    /// 队列里保存下标并保持对应值单调递减，队首即窗口最大值；
    /// 每个元素最多进出队一次，整体 O(n)，且队列缓冲由调用方提供。
    /// </remarks>
    class SlidingMaxDeque final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SlidingMaxDeque() = delete;
        /// <summary>计算每个窗口的最大值。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口大小。</param>
        /// <param name="output">输出数组，长度 count-window+1。</param>
        /// <param name="deque">队列缓冲，长度不小于 count。</param>
        /// <returns>写入的窗口个数。</returns>
        static SizeType Compute(const Int32* values, SizeType count, SizeType window, Int32* output,
                                SizeType* deque) noexcept
        {
            if (values == nullptr || output == nullptr || deque == nullptr) { return 0; }
            if (window == 0 || window > count) { return 0; }
            SizeType head = 0;
            SizeType tail = 0;
            SizeType written = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                while (tail > head && values[deque[tail - 1]] <= values[i]) { --tail; }
                deque[tail++] = i;
                if (deque[head] + window <= i) { ++head; }
                if (i + 1 >= window)
                {
                    output[written++] = values[deque[head]];
                }
            }
            return written;
        }
        /// <summary>计算滑动窗口最小值（值取反复用最大值算法）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口大小。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="deque">队列缓冲。</param>
        /// <returns>写入的窗口个数。</returns>
        static SizeType ComputeMin(const Int32* values, SizeType count, SizeType window,
                                   Int32* output, SizeType* deque) noexcept
        {
            if (values == nullptr || output == nullptr || deque == nullptr) { return 0; }
            if (window == 0 || window > count) { return 0; }
            SizeType head = 0;
            SizeType tail = 0;
            SizeType written = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                while (tail > head && values[deque[tail - 1]] >= values[i]) { --tail; }
                deque[tail++] = i;
                if (deque[head] + window <= i) { ++head; }
                if (i + 1 >= window)
                {
                    output[written++] = values[deque[head]];
                }
            }
            return written;
        }
        /// <summary>窗口最大值的和（用于快速统计）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口大小。</param>
        /// <param name="deque">队列缓冲。</param>
        /// <returns>所有窗口最大值之和。</returns>
        static Int64 SumOfMax(const Int32* values, SizeType count, SizeType window,
                              SizeType* deque) noexcept
        {
            if (values == nullptr || deque == nullptr || window == 0 || window > count) { return 0; }
            SizeType head = 0;
            SizeType tail = 0;
            Int64 total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                while (tail > head && values[deque[tail - 1]] <= values[i]) { --tail; }
                deque[tail++] = i;
                if (deque[head] + window <= i) { ++head; }
                if (i + 1 >= window) { total += values[deque[head]]; }
            }
            return total;
        }
    };
}
#endif  // ASL_ALGORITHMS_SLIDINGMAXDEQUE_H
