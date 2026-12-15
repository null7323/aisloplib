#pragma once

// ============================================================================
//  Extension/Algorithms/IntervalSweepClassics.h
//  区间扫描经典题：会议室 / 被覆盖区间 / 区间交集 / 视频拼接
//
//  为什么放在 Extension
//  --------------------------------------------------------------------------
//  四题都以「区间对」为输入、以扫描线或双指针为核心，属于明确的题面求解；
//  核心 `Algorithms/` 只保留通用区间结构与合并/插入（MatrixAndIntervalClassics）。
//  实现统一把区间展平成 `[start, end]` 相邻两个 Int32，不分配节点对象。
//
//  区间约定
//  --------------------------------------------------------------------------
//  * 端点相接不算重叠：`[1,2]` 与 `[2,3]` 可共用一间会议室；
//  * `MinMeetingRooms`：返回同时占用会议室的最大数量；
//  * `RemoveCoveredIntervals`：一个区间被另一个区间完整包含即视为被覆盖，
//    返回剩余区间数（相等区间只保留一个）；
//  * `IntervalIntersections`：两个已按起点排序的区间列表求交，结果按序写入
//    output（每两个 Int32 一个区间），容量不足时截断并返回实际写入数；
//  * `VideoStitching`：用最少的片段覆盖 `[0, time]`，无法覆盖返回 -1；
//    time <= 0 返回 0。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <algorithm>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>区间扫描经典问题求解器。</summary>
    class IntervalSweepClassics final
    {
    private:
        /// <summary>扫描事件。</summary>
        struct Event final
        {
            Int32 Time = 0;
            /// <summary>-1 表示结束，+1 表示开始。</summary>
            Int32 Delta = 0;
        };

    public:
        /// <summary>静态工具类：禁止构造。</summary>
        IntervalSweepClassics() = delete;

        /// <summary>最少会议室数量。</summary>
        /// <param name="intervals">扁平区间数组，每两个 Int32 一个区间。</param>
        /// <param name="count">区间个数。</param>
        /// <returns>同时占用的最大会议室数；输入非法返回 0。</returns>
        [[nodiscard]] static SizeType MinMeetingRooms(const Int32* intervals, SizeType count)
        {
            if (intervals == nullptr || count == 0)
            {
                return 0;
            }
            std::vector<Event> events;
            events.reserve(count * 2);
            for (SizeType i = 0; i < count; ++i)
            {
                const Int32 start = intervals[i * 2];
                const Int32 end = intervals[i * 2 + 1];
                if (start > end)
                {
                    continue;
                }
                events.push_back(Event{start, 1});
                events.push_back(Event{end, -1});
            }
            std::sort(events.begin(), events.end(), [](const Event& left, const Event& right)
            {
                if (left.Time != right.Time)
                {
                    return left.Time < right.Time;
                }
                // 同一时刻先结束后开始：端点相接不重叠。
                return left.Delta < right.Delta;
            });
            SizeType active = 0;
            SizeType peak = 0;
            for (const Event& event : events)
            {
                if (event.Delta > 0)
                {
                    ++active;
                    if (active > peak)
                    {
                        peak = active;
                    }
                }
                else if (active > 0)
                {
                    --active;
                }
            }
            return peak;
        }

        /// <summary>移除被其他区间完整覆盖的区间后的数量。</summary>
        /// <param name="intervals">扁平区间数组。</param>
        /// <param name="count">区间个数。</param>
        /// <returns>剩余区间数；输入非法返回 0。</returns>
        [[nodiscard]] static SizeType RemoveCoveredIntervals(const Int32* intervals, SizeType count)
        {
            if (intervals == nullptr || count == 0)
            {
                return 0;
            }
            std::vector<SizeType> order;
            order.reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                if (intervals[i * 2] <= intervals[i * 2 + 1])
                {
                    order.push_back(i);
                }
            }
            std::sort(order.begin(), order.end(), [intervals](SizeType left, SizeType right)
            {
                const Int32 leftStart = intervals[left * 2];
                const Int32 rightStart = intervals[right * 2];
                if (leftStart != rightStart)
                {
                    return leftStart < rightStart;
                }
                // 起点相同，终点大的在前，相等时下标小的在前保证确定性。
                const Int32 leftEnd = intervals[left * 2 + 1];
                const Int32 rightEnd = intervals[right * 2 + 1];
                if (leftEnd != rightEnd)
                {
                    return leftEnd > rightEnd;
                }
                return left < right;
            });
            SizeType remaining = 0;
            Int32 maxEnd = 0;
            bool hasEnd = false;
            for (SizeType index : order)
            {
                const Int32 end = intervals[index * 2 + 1];
                if (!hasEnd || end > maxEnd)
                {
                    ++remaining;
                    maxEnd = end;
                    hasEnd = true;
                }
            }
            return remaining;
        }

        /// <summary>两个有序区间列表的交集。</summary>
        /// <param name="first">第一个区间列表（已按起点升序，扁平存储）。</param>
        /// <param name="firstCount">第一个列表的区间数。</param>
        /// <param name="second">第二个区间列表（已按起点升序，扁平存储）。</param>
        /// <param name="secondCount">第二个列表的区间数。</param>
        /// <param name="output">输出缓冲，每两个 Int32 一个区间；可为空。</param>
        /// <param name="capacity">输出缓冲可容纳的 Int32 个数。</param>
        /// <returns>实际写入的区间数。</returns>
        [[nodiscard]] static SizeType IntervalIntersections(const Int32* first, SizeType firstCount,
                                                           const Int32* second, SizeType secondCount,
                                                           Int32* output, SizeType capacity)
        {
            if (first == nullptr || second == nullptr || output == nullptr || capacity < 2)
            {
                return 0;
            }
            SizeType i = 0;
            SizeType j = 0;
            SizeType written = 0;
            while (i < firstCount && j < secondCount)
            {
                if (first[i * 2] > first[i * 2 + 1])
                {
                    ++i;
                    continue;
                }
                if (second[j * 2] > second[j * 2 + 1])
                {
                    ++j;
                    continue;
                }
                const Int32 start = (first[i * 2] > second[j * 2]) ? first[i * 2] : second[j * 2];
                const Int32 end = (first[i * 2 + 1] < second[j * 2 + 1])
                    ? first[i * 2 + 1]
                    : second[j * 2 + 1];
                if (start <= end)
                {
                    if ((written + 1) * 2 > capacity)
                    {
                        break;
                    }
                    output[written * 2] = start;
                    output[written * 2 + 1] = end;
                    ++written;
                }
                if (first[i * 2 + 1] < second[j * 2 + 1])
                {
                    ++i;
                }
                else if (first[i * 2 + 1] > second[j * 2 + 1])
                {
                    ++j;
                }
                else
                {
                    ++i;
                    ++j;
                }
            }
            return written;
        }

        /// <summary>覆盖 [0, time] 所需的最少片段数。</summary>
        /// <param name="clips">扁平片段数组，每两个 Int32 一个 [start, end]。</param>
        /// <param name="count">片段个数。</param>
        /// <param name="time">目标终点。</param>
        /// <returns>最少片段数；无法覆盖返回 -1；time 小于等于 0 返回 0。</returns>
        [[nodiscard]] static Int64 VideoStitching(const Int32* clips, SizeType count, Int32 time)
        {
            if (time <= 0)
            {
                return 0;
            }
            if (clips == nullptr || count == 0)
            {
                return -1;
            }
            std::vector<SizeType> order;
            order.reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                if (clips[i * 2] <= clips[i * 2 + 1])
                {
                    order.push_back(i);
                }
            }
            std::sort(order.begin(), order.end(), [clips](SizeType left, SizeType right)
            {
                if (clips[left * 2] != clips[right * 2])
                {
                    return clips[left * 2] < clips[right * 2];
                }
                if (clips[left * 2 + 1] != clips[right * 2 + 1])
                {
                    return clips[left * 2 + 1] > clips[right * 2 + 1];
                }
                return left < right;
            });
            Int64 current = 0;
            const Int64 target = time;
            SizeType index = 0;
            Int64 used = 0;
            while (current < target)
            {
                Int64 farthest = current;
                while (index < order.size() && clips[order[index] * 2] <= current)
                {
                    const Int64 end = clips[order[index] * 2 + 1];
                    if (end > farthest)
                    {
                        farthest = end;
                    }
                    ++index;
                }
                if (farthest == current)
                {
                    return -1;
                }
                current = farthest;
                ++used;
            }
            return used;
        }
    };
}  // namespace ASL::Algorithms
