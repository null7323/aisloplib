// ASL/Algorithms/SlidingStatsKernels.h
// 滑动窗口统计内核
#ifndef ASL_ALGORITHMS_SLIDINGSTATSKERNELS_H
#define ASL_ALGORITHMS_SLIDINGSTATSKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>滑动窗口统计内核工具。</summary>
    class SlidingStatsKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SlidingStatsKernels() = delete;
        /// <summary>计算每个定长窗口的整数和。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度。</param>
        /// <param name="output">输出缓冲区，长度至少为 count - window + 1。</param>
        /// <returns>输出元素个数；参数非法返回 0。</returns>
        static SizeType WindowSum(const Int32* data, SizeType count, SizeType window, Int64* output) noexcept
        {
            if (data == nullptr || output == nullptr || window == 0 || window > count) { return 0; }
            Int64 sum = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                sum += data[i];
                if (i >= window) { sum -= data[i - window]; }
                if (i + 1 >= window) { output[i + 1 - window] = sum; }
            }
            return count - window + 1;
        }
        /// <summary>用单调队列计算每个窗口的最小值。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <returns>输出元素个数；参数非法返回 0。</returns>
        static SizeType WindowMin(const Int32* data, SizeType count, SizeType window, Int32* output)
        {
            if (data == nullptr || output == nullptr || window == 0 || window > count) { return 0; }
            SizeType* deque = new SizeType[count];
            SizeType head = 0, tail = 0, produced = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                while (tail > head && data[deque[tail - 1]] >= data[i]) { --tail; }
                deque[tail++] = i;
                if (i >= window && deque[head] <= i - window) { ++head; }
                if (i + 1 >= window) { output[produced++] = data[deque[head]]; }
            }
            delete[] deque;
            return produced;
        }
        /// <summary>用单调队列计算每个窗口的最大值。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <returns>输出元素个数；参数非法返回 0。</returns>
        static SizeType WindowMax(const Int32* data, SizeType count, SizeType window, Int32* output)
        {
            if (data == nullptr || output == nullptr || window == 0 || window > count) { return 0; }
            SizeType* deque = new SizeType[count];
            SizeType head = 0, tail = 0, produced = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                while (tail > head && data[deque[tail - 1]] <= data[i]) { --tail; }
                deque[tail++] = i;
                if (i >= window && deque[head] <= i - window) { ++head; }
                if (i + 1 >= window) { output[produced++] = data[deque[head]]; }
            }
            delete[] deque;
            return produced;
        }
        /// <summary>计算每个窗口的整数均值。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <returns>输出元素个数；参数非法返回 0。</returns>
        static SizeType WindowAverage(const Int32* data, SizeType count, SizeType window, Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr || window == 0 || window > count) { return 0; }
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
        /// <summary>求非空连续子数组最大和。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="best">输出最大和。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] static bool MaxSubarray(const Int32* data, SizeType count, Int32& best) noexcept
        {
            if (data == nullptr || count == 0) { return false; }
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
#endif  // ASL_ALGORITHMS_SLIDINGSTATSKERNELS_H
