#pragma once

// ============================================================================
//  Extension/Algorithms/IntervalScheduling.h
//  区间调度四件套：最多不重叠区间 / 加权区间调度 / 最少会议室 / 覆盖点计数
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Collections/ 有 IntervalMap（区间到值的映射）与 Algorithms/IntervalUnion
//  （区间并集），它们回答"区间集合长什么样"；本文件回答"怎么在区间集合上
//  做取舍"：选出最多互不重叠的区间、在权重下取最大收益、求同时并发的峰值、
//  统计某个时刻被多少区间覆盖。这三类问题在排班、会议室分配、广告投放与
//  时间轴查询里反复出现，算法都是经典的贪心 / 动态规划 / 扫描线。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * 区间是**半开区间** `[Start, End)`：端点相接（前一个 End == 后一个
//    Start）不算重叠；
//  * `End <= Start` 的区间视为空区间，调度与会议室统计都直接忽略；
//    `StabCount` 对空区间自然不计数；
//  * 权重允许为负：加权调度会跳过负收益区间，而不是强制选取；
//  * 所有函数只读输入、不修改输入数组，结果确定（排序时用 Start、原始下标
//    打破平局，保证同一输入的输出可复现）。
//
//  复杂度
//  --------------------------------------------------------------------------
//  最多不重叠：O(n log n) 排序 + O(n) 贪心；
//  加权调度：O(n log n) 排序 + 每次二分前驱，总 O(n log n)；
//  最少会议室：O(n log n) 双数组排序 + 双指针；
//  覆盖点计数：O(n) 单趟。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <algorithm>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>半开区间 `[Start, End)`。</summary>
    struct Interval final
    {
        /// <summary>起点（含）。</summary>
        Int64 Start = 0;
        /// <summary>终点（不含）。</summary>
        Int64 End = 0;
    };

    /// <summary>区间调度算法集。</summary>
    class IntervalScheduling final
    {
    public:
        /// <summary>选出最多互不重叠的区间（按结束时间贪心）。</summary>
        /// <param name="intervals">区间数组。</param>
        /// <param name="count">区间个数。</param>
        /// <param name="selected">输出被选中的原始下标；可为空。</param>
        /// <param name="capacity">`selected` 可写入的个数。</param>
        /// <returns>最多可选区间数；空区间不参与。</returns>
        [[nodiscard]] static SizeType MaxNonOverlapping(const Interval* intervals, SizeType count,
                                                        SizeType* selected, SizeType capacity)
        {
            if (intervals == nullptr || count == 0)
            {
                return 0;
            }
            std::vector<SizeType> order;
            order.reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                if (intervals[i].End > intervals[i].Start)
                {
                    order.push_back(i);
                }
            }
            std::sort(order.begin(), order.end(), [intervals](SizeType left, SizeType right)
            {
                if (intervals[left].End != intervals[right].End)
                {
                    return intervals[left].End < intervals[right].End;
                }
                if (intervals[left].Start != intervals[right].Start)
                {
                    return intervals[left].Start < intervals[right].Start;
                }
                return left < right;
            });

            SizeType chosen = 0;
            bool hasLast = false;
            Int64 lastEnd = 0;
            for (SizeType index : order)
            {
                if (hasLast && intervals[index].Start < lastEnd)
                {
                    continue;
                }
                if (selected != nullptr && chosen < capacity)
                {
                    selected[chosen] = index;
                }
                ++chosen;
                lastEnd = intervals[index].End;
                hasLast = true;
            }
            return chosen;
        }

        /// <summary>加权区间调度的最大总收益（可选区间互不重叠）。</summary>
        /// <param name="intervals">区间数组。</param>
        /// <param name="weights">与区间一一对应的权重（可为负）。</param>
        /// <param name="count">区间个数。</param>
        /// <returns>最大总收益；空区间被忽略，全空时返回 0。</returns>
        [[nodiscard]] static Int64 WeightedMaxValue(const Interval* intervals, const Int64* weights,
                                                    SizeType count)
        {
            if (intervals == nullptr || weights == nullptr || count == 0)
            {
                return 0;
            }
            std::vector<SizeType> order;
            order.reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                if (intervals[i].End > intervals[i].Start)
                {
                    order.push_back(i);
                }
            }
            std::sort(order.begin(), order.end(), [intervals](SizeType left, SizeType right)
            {
                if (intervals[left].End != intervals[right].End)
                {
                    return intervals[left].End < intervals[right].End;
                }
                if (intervals[left].Start != intervals[right].Start)
                {
                    return intervals[left].Start < intervals[right].Start;
                }
                return left < right;
            });

            const SizeType total = order.size();
            std::vector<Int64> best(total + 1, 0);
            for (SizeType position = 0; position < total; ++position)
            {
                const Interval& current = intervals[order[position]];
                // 二分最后一个 End <= Start 的已排序前缀。
                SizeType low = 0;
                SizeType high = position;
                while (low < high)
                {
                    const SizeType middle = low + (high - low) / 2;
                    if (intervals[order[middle]].End <= current.Start)
                    {
                        low = middle + 1;
                    }
                    else
                    {
                        high = middle;
                    }
                }
                const SizeType predecessor = low;  // best[low] 对应前 low 个区间。
                const Int64 take = weights[order[position]] + best[predecessor];
                best[position + 1] = std::max(best[position], take);
            }
            return best[total];
        }

        /// <summary>求同时进行的最多区间数（会议室数量）。</summary>
        /// <param name="intervals">区间数组。</param>
        /// <param name="count">区间个数。</param>
        /// <returns>最大并发数；空区间不参与。</returns>
        [[nodiscard]] static UInt32 MinMeetingRooms(const Interval* intervals, SizeType count)
        {
            if (intervals == nullptr || count == 0)
            {
                return 0;
            }
            std::vector<Int64> starts;
            std::vector<Int64> ends;
            starts.reserve(count);
            ends.reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                if (intervals[i].End > intervals[i].Start)
                {
                    starts.push_back(intervals[i].Start);
                    ends.push_back(intervals[i].End);
                }
            }
            std::sort(starts.begin(), starts.end());
            std::sort(ends.begin(), ends.end());

            UInt32 rooms = 0;
            UInt32 best = 0;
            SizeType endIndex = 0;
            for (SizeType startIndex = 0; startIndex < starts.size(); ++startIndex)
            {
                // 半开区间：结束时刻等于开始时刻时先释放房间。
                while (endIndex < ends.size() && ends[endIndex] <= starts[startIndex])
                {
                    --rooms;
                    ++endIndex;
                }
                ++rooms;
                if (rooms > best)
                {
                    best = rooms;
                }
            }
            return best;
        }

        /// <summary>统计某个时刻被多少区间覆盖（半开区间）。</summary>
        /// <param name="intervals">区间数组。</param>
        /// <param name="count">区间个数。</param>
        /// <param name="point">被查询的时刻。</param>
        /// <returns>满足 `Start &lt;= point &lt; End` 的区间数。</returns>
        [[nodiscard]] static UInt32 StabCount(const Interval* intervals, SizeType count,
                                              Int64 point) noexcept
        {
            if (intervals == nullptr)
            {
                return 0;
            }
            UInt32 covered = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (intervals[i].Start <= point && point < intervals[i].End)
                {
                    ++covered;
                }
            }
            return covered;
        }
    };
}  // namespace ASL::Algorithms
