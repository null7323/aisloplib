#pragma once

// ============================================================================
//  Extension/Algorithms/HeapProblemClassics.h
//  堆与贪心六件套：数据流第 K 大 / 最近 K 点 / 数据流中位数 / 任务调度 /
//  重构字符串 / 最少会议室
//
//  为什么放在 Extension
//  --------------------------------------------------------------------------
//  这些是"具体问题求解"（面试与工程排程题），依赖核心的 PriorityQueue 但本身
//  带明确业务语义，按项目约定物理分组到 Extension，命名空间仍为 ASL::*。
//
//  实现要点
//  * KthLargestStream：定长 k 的小顶堆，堆顶即第 k 大；
//  * KClosestPoints：定长 k 的大顶堆（按距离平方），最后倒序输出；
//  * MedianFinder：小顶/大顶双堆，保持两者大小差 <= 1；
//  * TaskScheduler：按最大频次与并列数算 (max-1)*(n+1)+cnt，与任务总数取大；
//  * CanReorganizeString：必要条件 maxFreq <= (len+1)/2，同时也是充分条件；
//  * MinMeetingRooms：区间端点事件排序，同刻先结束后开始。
//
//  边界
//  --------------------------------------------------------------------------
//  空输入返回 0 / true；k 大于元素数时按实际堆顶返回。
// ============================================================================

#include "../../ASL/Collections/PriorityQueue.h"
#include "../../ASL/Core/Hash.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>堆与贪心类问题。</summary>
    class HeapProblemClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        HeapProblemClassics() = delete;

        /// <summary>数据流第 k 大：每次追加后输出当前第 k 大。</summary>
        /// <param name="k">名次（1 起）。</param>
        /// <param name="initial">初始数组。</param>
        /// <param name="initialCount">初始长度。</param>
        /// <param name="adds">追加序列。</param>
        /// <param name="addCount">追加个数。</param>
        /// <param name="output">输出（容量 >= addCount）。</param>
        /// <returns>输出个数。</returns>
        [[nodiscard]] static SizeType KthLargestStream(SizeType k, const Int32* initial,
                                                       SizeType initialCount, const Int32* adds,
                                                       SizeType addCount, Int32* output)
        {
            if (k == 0 || output == nullptr) { return 0; }
            Collections::PriorityQueue<Int64, Less<Int64>> heap;   // 小顶堆，保留最大的 k 个
            auto take = [&](Int32 value)
            {
                heap.Push(value);
                if (heap.Count() > k) { heap.Pop(); }
            };
            for (SizeType i = 0; i < initialCount; ++i) { take(initial[i]); }
            SizeType produced = 0;
            for (SizeType i = 0; i < addCount; ++i)
            {
                take(adds[i]);
                output[produced++] = (heap.Count() == k)
                    ? static_cast<Int32>(heap.Top()) : 0;
            }
            return produced;
        }

        /// <summary>距离原点最近的 k 个点的距离平方（升序）。</summary>
        /// <param name="points">扁平 (x, y) 数组。</param>
        /// <param name="count">点数。</param>
        /// <param name="k">取几个。</param>
        /// <param name="output">输出（容量 >= min(k,count)）。</param>
        /// <returns>输出个数。</returns>
        [[nodiscard]] static SizeType KClosestPoints(const Int32* points, SizeType count,
                                                     SizeType k, Int64* output)
        {
            if (points == nullptr || output == nullptr || count == 0 || k == 0) { return 0; }
            Collections::PriorityQueue<Int64> heap;   // 大顶堆，堆顶是最远的，便于淘汰
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 x = points[i * 2];
                const Int64 y = points[i * 2 + 1];
                heap.Push(x * x + y * y);
                if (heap.Count() > k) { heap.Pop(); }
            }
            const SizeType produced = heap.Count();
            for (SizeType i = produced; i-- > 0; )
            {
                output[i] = heap.Top();   // 大顶堆弹出为降序，倒着填即升序
                heap.Pop();
            }
            return produced;
        }

        /// <summary>任务调度最短时间（同种任务间隔至少 cooldown）。</summary>
        /// <param name="tasks">任务标识数组。</param>
        /// <param name="count">任务数。</param>
        /// <param name="cooldown">冷却间隔。</param>
        /// <returns>最短时间。</returns>
        [[nodiscard]] static SizeType TaskSchedulerMinIntervals(const char* tasks, SizeType count,
                                                                SizeType cooldown) noexcept
        {
            if (tasks == nullptr || count == 0) { return 0; }
            SizeType frequency[256] = {0};
            for (SizeType i = 0; i < count; ++i)
            {
                ++frequency[static_cast<unsigned char>(tasks[i])];
            }
            SizeType maximum = 0;
            SizeType tied = 0;
            for (SizeType i = 0; i < 256; ++i)
            {
                if (frequency[i] > maximum)
                {
                    maximum = frequency[i];
                    tied = 1;
                }
                else if (frequency[i] == maximum && maximum != 0)
                {
                    ++tied;
                }
            }
            const SizeType framed = (maximum - 1) * (cooldown + 1) + tied;
            return (framed > count) ? framed : count;
        }

        /// <summary>能否重排使相邻字符不同。</summary>
        [[nodiscard]] static bool CanReorganizeString(const char* text, SizeType count) noexcept
        {
            if (text == nullptr || count == 0) { return true; }
            SizeType frequency[256] = {0};
            SizeType maximum = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const SizeType code = static_cast<unsigned char>(text[i]);
                ++frequency[code];
                if (frequency[code] > maximum) { maximum = frequency[code]; }
            }
            // 必要且充分条件：出现最多的字符不超过 ceil(n/2)
            return maximum <= (count + 1) / 2;
        }

        /// <summary>最少会议室数量（区间重叠的最大层数）。</summary>
        /// <param name="intervals">扁平 [start, end] 对。</param>
        /// <param name="count">区间数。</param>
        /// <returns>会议室数。</returns>
        [[nodiscard]] static SizeType MinMeetingRooms(const Int32* intervals, SizeType count)
        {
            if (intervals == nullptr || count == 0) { return 0; }
            std::vector<std::pair<Int32, Int32>> events;
            events.reserve(count * 2);
            for (SizeType i = 0; i < count; ++i)
            {
                events.push_back(std::make_pair(intervals[i * 2], 1));    // 开始
                events.push_back(std::make_pair(intervals[i * 2 + 1], -1));// 结束
            }
            // 同一时刻先结束后开始（[1,5] 与 [5,10] 可共用一间）
            std::sort(events.begin(), events.end(), [](const auto& a, const auto& b)
            {
                if (a.first != b.first) { return a.first < b.first; }
                return a.second < b.second;
            });
            SizeType current = 0;
            SizeType best = 0;
            for (const auto& event : events)
            {
                if (event.second > 0)
                {
                    ++current;
                    if (current > best) { best = current; }
                }
                else if (current > 0)
                {
                    --current;
                }
            }
            return best;
        }
    };

    /// <summary>数据流中位数（双堆，返回 2 倍中位数以避免浮点）。</summary>
    class MedianFinder final
    {
    private:
        /// <summary>较小的一半（大顶堆，堆顶为中位候选）。</summary>
        Collections::PriorityQueue<Int64> lower_{};
        /// <summary>较大的一半（小顶堆）。</summary>
        Collections::PriorityQueue<Int64, Less<Int64>> upper_{};

        /// <summary>平衡两个堆的大小差不超过 1。</summary>
        void Rebalance()
        {
            if (lower_.Count() > upper_.Count() + 1)
            {
                upper_.Push(lower_.Top());
                lower_.Pop();
            }
            else if (upper_.Count() > lower_.Count())
            {
                lower_.Push(upper_.Top());
                upper_.Pop();
            }
            if (!lower_.IsEmpty() && !upper_.IsEmpty() && lower_.Top() > upper_.Top())
            {
                const Int64 a = lower_.Top();
                lower_.Pop();
                const Int64 b = upper_.Top();
                upper_.Pop();
                lower_.Push(b);
                upper_.Push(a);
            }
        }

    public:
        /// <summary>加入一个数。</summary>
        void Add(Int32 value)
        {
            if (lower_.IsEmpty() || static_cast<Int64>(value) <= lower_.Top())
            {
                lower_.Push(value);
            }
            else
            {
                upper_.Push(value);
            }
            Rebalance();
        }

        /// <summary>2 倍中位数（偶数个时为中间两数之和）。</summary>
        [[nodiscard]] Int64 DoubledMedian() const noexcept
        {
            if (lower_.IsEmpty() && upper_.IsEmpty()) { return 0; }
            if (lower_.Count() > upper_.Count()) { return lower_.Top() * 2; }
            if (upper_.Count() > lower_.Count()) { return upper_.Top() * 2; }
            return lower_.Top() + upper_.Top();
        }

        /// <summary>元素数。</summary>
        [[nodiscard]] SizeType Size() const noexcept
        {
            return lower_.Count() + upper_.Count();
        }
    };
}  // namespace ASL::Algorithms
