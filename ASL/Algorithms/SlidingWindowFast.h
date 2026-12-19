// ============================================================================
//  ASL/Algorithms/SlidingWindowFast.h
//  定长滑动窗口统计：单调队列 O(n) 求极值 + 增量法求和
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  信号平滑、限流统计与指标聚合需要每个长度为 k 的窗口的最大/最小/总和。
//  朴素实现每个窗口重新扫描是 O(n*k)。本文件对极值用单调双端队列记录
//  候选下标（每个元素至多入队出队一次），对总和用"加入新元素、减去
//  离开元素"的增量更新，整体 O(n) 且输出长度固定为 n-k+1。
// ============================================================================
#ifndef ASL_ALGORITHMS_SLIDINGWINDOWFAST_H
#define ASL_ALGORITHMS_SLIDINGWINDOWFAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"

namespace ASL::Algorithms
{
    /// <summary>定长滑动窗口最大/最小/总和计算。</summary>
    class SlidingWindowFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SlidingWindowFast() = delete;

        /// <summary>计算每个窗口的最大值。</summary>
        /// <param name="data">输入数据数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口长度；0 或大于 count 时返回空列表。</param>
        /// <returns>长度 count-window+1 的最大值列表。</returns>
        [[nodiscard]] static Collections::List<Int64> Max(const Int64* data,
                                                           SizeType count,
                                                           SizeType window)
        {
            Collections::List<Int64> result;
            if (data == nullptr || window == 0 || window > count) { return result; }
            Collections::List<SizeType> deque;
            deque.Reserve(count);
            SizeType head = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                while (deque.Count() > head && data[deque.Back()] <= data[i])
                {
                    deque.RemoveAt(static_cast<Int32>(deque.Count() - 1));
                }
                deque.PushBack(i);
                if (deque[head] + window <= i) { ++head; }
                if (i + 1 >= window)
                {
                    result.PushBack(data[deque[head]]);
                }
            }
            return result;
        }

        /// <summary>计算每个窗口的最小值。</summary>
        /// <param name="data">输入数据数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口长度；0 或大于 count 时返回空列表。</param>
        /// <returns>长度 count-window+1 的最小值列表。</returns>
        [[nodiscard]] static Collections::List<Int64> Min(const Int64* data,
                                                           SizeType count,
                                                           SizeType window)
        {
            Collections::List<Int64> result;
            if (data == nullptr || window == 0 || window > count) { return result; }
            Collections::List<SizeType> deque;
            deque.Reserve(count);
            SizeType head = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                while (deque.Count() > head && data[deque.Back()] >= data[i])
                {
                    deque.RemoveAt(static_cast<Int32>(deque.Count() - 1));
                }
                deque.PushBack(i);
                if (deque[head] + window <= i) { ++head; }
                if (i + 1 >= window)
                {
                    result.PushBack(data[deque[head]]);
                }
            }
            return result;
        }

        /// <summary>计算每个窗口的元素总和。</summary>
        /// <param name="data">输入数据数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="window">窗口长度；0 或大于 count 时返回空列表。</param>
        /// <returns>长度 count-window+1 的窗口和列表。</returns>
        [[nodiscard]] static Collections::List<Int64> Sum(const Int64* data,
                                                           SizeType count,
                                                           SizeType window)
        {
            Collections::List<Int64> result;
            if (data == nullptr || window == 0 || window > count) { return result; }
            result.Reserve(count - window + 1);
            Int64 running = 0;
            for (SizeType i = 0; i < window; ++i) { running += data[i]; }
            result.PushBack(running);
            for (SizeType i = window; i < count; ++i)
            {
                running += data[i];
                running -= data[i - window];
                result.PushBack(running);
            }
            return result;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_SLIDINGWINDOWFAST_H
