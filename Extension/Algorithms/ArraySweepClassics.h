#pragma once

// ============================================================================
//  Extension/Algorithms/ArraySweepClassics.h
//  数组扫描经典题：最短无序子数组 / 最多分块 / 拼车 / 最少加油
//
//  为什么放在 Extension
//  --------------------------------------------------------------------------
//  四题都以“一次扫描 + 排序/堆/差分”为核心，属于明确的题面求解；核心
//  `Algorithms/` 只保留通用排序与堆结构。实现使用 std::vector 做临时存储，
//  输入一律为扁平 Int32 数组，不依赖任何外部状态。
//
//  约定
//  --------------------------------------------------------------------------
//  * `ShortestUnsortedSubarray`：返回需要升序排序的最短连续子数组长度；
//    已有序返回 0；
//  * `MaxChunksToSorted`：输入是 0..n-1 的排列，返回最多可分块数，
//    使每块内部排序后整体有序；
//  * `CarPooling`：trips 每 3 个 Int32 一组 [人数, 上车站, 下车站]，
//    同一位置先下后上，任何区间载客数不得超过 capacity；
//  * `MinRefuelStops`：stations 每 2 个 Int32 一组 [位置, 油量]，按位置升序
//    （实现内部会排序），返回到达 target 的最少加油次数，无法到达返回 -1。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <algorithm>
#include <queue>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>数组扫描经典问题求解器。</summary>
    class ArraySweepClassics final
    {
    private:
        /// <summary>拼车事件。</summary>
        struct RideEvent final
        {
            Int32 Position = 0;
            Int32 Passengers = 0;   // 正数上车，负数下车
        };

        /// <summary>加油站。</summary>
        struct Station final
        {
            Int32 Position = 0;
            Int32 Fuel = 0;
        };

    public:
        /// <summary>静态工具类：禁止构造。</summary>
        ArraySweepClassics() = delete;

        /// <summary>最短无序连续子数组长度。</summary>
        [[nodiscard]] static SizeType ShortestUnsortedSubarray(const Int32* values,
                                                               SizeType count)
        {
            if (values == nullptr || count == 0)
            {
                return 0;
            }
            std::vector<Int32> sorted(values, values + count);
            std::sort(sorted.begin(), sorted.end());
            SizeType begin = 0;
            while (begin < count && values[begin] == sorted[begin])
            {
                ++begin;
            }
            if (begin == count)
            {
                return 0;
            }
            SizeType end = count;
            while (end > begin && values[end - 1] == sorted[end - 1])
            {
                --end;
            }
            return end - begin;
        }

        /// <summary>0..n-1 排列最多可分块数。</summary>
        [[nodiscard]] static SizeType MaxChunksToSorted(const Int32* permutation,
                                                        SizeType count)
        {
            if (permutation == nullptr || count == 0)
            {
                return 0;
            }
            SizeType chunks = 0;
            Int32 maximum = -1;
            for (SizeType i = 0; i < count; ++i)
            {
                if (permutation[i] > maximum)
                {
                    maximum = permutation[i];
                }
                if (maximum == static_cast<Int32>(i))
                {
                    ++chunks;
                }
            }
            return chunks;
        }

        /// <summary>拼车容量校验。</summary>
        /// <returns>任何时刻不超载返回 true。</returns>
        [[nodiscard]] static bool CarPooling(const Int32* trips, SizeType count, Int32 capacity)
        {
            if (trips == nullptr || count == 0)
            {
                return capacity >= 0;
            }
            if (capacity < 0)
            {
                return false;
            }
            std::vector<RideEvent> events;
            events.reserve(count * 2);
            for (SizeType i = 0; i < count; ++i)
            {
                const Int32 passengers = trips[i * 3];
                const Int32 from = trips[i * 3 + 1];
                const Int32 to = trips[i * 3 + 2];
                if (passengers <= 0 || from >= to)
                {
                    continue;
                }
                events.push_back(RideEvent{from, passengers});
                events.push_back(RideEvent{to, -passengers});
            }
            std::sort(events.begin(), events.end(),
                      [](const RideEvent& left, const RideEvent& right)
                      {
                          if (left.Position != right.Position)
                          {
                              return left.Position < right.Position;
                          }
                          // 同一位置先下后上，避免瞬时误判超载。
                          return left.Passengers < right.Passengers;
                      });
            Int64 current = 0;
            for (const RideEvent& event : events)
            {
                current += event.Passengers;
                if (current > capacity)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>最少加油次数。</summary>
        /// <returns>最少次数；无法到达返回 -1。</returns>
        [[nodiscard]] static Int64 MinRefuelStops(const Int32* stations, SizeType count,
                                                  Int32 startFuel, Int32 target)
        {
            if (target <= 0)
            {
                return 0;
            }
            if (startFuel < 0)
            {
                return -1;
            }
            std::vector<Station> available;
            if (stations != nullptr)
            {
                available.reserve(count);
                for (SizeType i = 0; i < count; ++i)
                {
                    const Int32 position = stations[i * 2];
                    const Int32 fuel = stations[i * 2 + 1];
                    if (position >= 0 && position <= target && fuel > 0)
                    {
                        available.push_back(Station{position, fuel});
                    }
                }
            }
            std::sort(available.begin(), available.end(),
                      [](const Station& left, const Station& right)
                      {
                          if (left.Position != right.Position)
                          {
                              return left.Position < right.Position;
                          }
                          return left.Fuel > right.Fuel;
                      });
            std::priority_queue<Int32> reachable;
            Int64 fuel = startFuel;
            SizeType index = 0;
            Int64 stops = 0;
            while (fuel < target)
            {
                while (index < available.size()
                       && static_cast<Int64>(available[index].Position) <= fuel)
                {
                    reachable.push(available[index].Fuel);
                    ++index;
                }
                if (reachable.empty())
                {
                    return -1;
                }
                fuel += reachable.top();
                reachable.pop();
                ++stops;
            }
            return stops;
        }
    };
}  // namespace ASL::Algorithms
