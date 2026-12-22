// ASL/Algorithms/MinQueueFast.h
// 单调队列滑动最值
#ifndef ASL_ALGORITHMS_MINQUEUEFAST_H
#define ASL_ALGORITHMS_MINQUEUEFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>单调队列求滑动窗口最值。</summary>
    /// <remarks>
    /// 队列里只保存"仍然可能成为最值"的下标，且对应值单调递增（求最小）：
    /// 新元素进来时从队尾弹掉所有不小于它的下标，队首则按窗口左界淘汰。
    /// 每个下标进出各一次，整体 O(n)，队列缓冲由调用方提供。
    /// </remarks>
    class MinQueueFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MinQueueFast() = delete;
        /// <summary>求每个位置结尾窗口的最小值。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，至少为 1。</param>
        /// <param name="output">输出数组，长度不小于 count。</param>
        /// <param name="queue">下标队列缓冲，长度不小于 count。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType SlidingMin(const Int32* values, SizeType count, SizeType window,
                                   Int32* output, SizeType* queue) noexcept
        {
            return Slide(values, count, window, output, queue, true);
        }
        /// <summary>求每个位置结尾窗口的最大值。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度，至少为 1。</param>
        /// <param name="output">输出数组，长度不小于 count。</param>
        /// <param name="queue">下标队列缓冲，长度不小于 count。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType SlidingMax(const Int32* values, SizeType count, SizeType window,
                                   Int32* output, SizeType* queue) noexcept
        {
            return Slide(values, count, window, output, queue, false);
        }
        /// <summary>求整个数组中单调上升段的最大长度。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最长上升段长度；空数组返回 0。</returns>
        [[nodiscard]] static SizeType LongestIncreasingRun(const Int32* values,
                                                           SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            SizeType best = 1;
            SizeType current = 1;
            for (SizeType index = 1; index < count; ++index)
            {
                current = values[index] > values[index - 1] ? current + 1 : 1;
                if (current > best) { best = current; }
            }
            return best;
        }
    private:
        /// <summary>滑动最值的共用实现。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口宽度。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="queue">下标队列缓冲。</param>
        /// <param name="wantMinimum">true 求最小，false 求最大。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Slide(const Int32* values, SizeType count, SizeType window, Int32* output,
                              SizeType* queue, bool wantMinimum) noexcept
        {
            if (values == nullptr || output == nullptr || queue == nullptr || count == 0)
            {
                return 0;
            }
            if (window == 0) { window = 1; }
            SizeType head = 0;
            SizeType tail = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                while (tail > head)
                {
                    const Int32 back = values[queue[tail - 1]];
                    const bool drop = wantMinimum ? back >= values[index] : back <= values[index];
                    if (!drop) { break; }
                    --tail;
                }
                queue[tail] = index;
                ++tail;
                if (queue[head] + window <= index) { ++head; }
                output[index] = values[queue[head]];
            }
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_MINQUEUEFAST_H
