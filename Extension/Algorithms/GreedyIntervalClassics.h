#pragma once

// ============================================================================
//  Extension/Algorithms/GreedyIntervalClassics.h
//  贪心四件套：队列重建 / 最少移除重叠区间 / 气球最少箭数 / 船救人
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  这四个题覆盖了贪心的三种典型套路：按身高降序插入（构造满足局部约束的
//  全局解）、按右端点排序选区间（活动选择）、双指针配对（资源最省）。
//  排班、会议室分配、任务打包都直接对应这些模型。
//
//  实现要点
//  * ReconstructQueue：按 (h 降序, k 升序) 排序后插入第 k 位；
//  * EraseOverlapIntervals：按右端点升序，保留不重叠者；
//  * MinArrowsToBurstBalloons：同样按右端点排序，箭落在右端点；
//  * BoatsToSavePeople：最轻与最重配对，能同船则同船。
//
//  边界
//  --------------------------------------------------------------------------
//  空输入返回 0；区间用 [start, end] 闭区间。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <algorithm>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>贪心区间算法。</summary>
    class GreedyIntervalClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        GreedyIntervalClassics() = delete;

        /// <summary>重建队列 (h,k)。</summary>
        /// <param name="people">输入 (h,k) 对，扁平存储。</param>
        /// <param name="count">人数。</param>
        /// <param name="output">输出 (h,k) 对。</param>
        static void ReconstructQueue(const Int32* people, SizeType count, Int32* output)
        {
            if (people == nullptr || output == nullptr || count == 0) { return; }
            std::vector<std::pair<Int32, Int32>> items;
            items.reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                items.push_back(std::make_pair(people[i * 2], people[i * 2 + 1]));
            }
            std::sort(items.begin(), items.end(), [](const auto& a, const auto& b)
            {
                if (a.first != b.first) { return a.first > b.first; }
                return a.second < b.second;
            });
            std::vector<std::pair<Int32, Int32>> result;
            for (const auto& person : items)
            {
                const SizeType index = (person.second < static_cast<Int32>(result.size()))
                    ? static_cast<SizeType>(person.second) : result.size();
                result.insert(result.begin() + static_cast<Int64>(index), person);
            }
            for (SizeType i = 0; i < result.size(); ++i)
            {
                output[i * 2] = result[i].first;
                output[i * 2 + 1] = result[i].second;
            }
        }

        /// <summary>为消除重叠需移除的最少区间数。</summary>
        /// <param name="intervals">扁平 [start,end] 对。</param>
        /// <param name="count">区间数。</param>
        /// <returns>最少移除数。</returns>
        [[nodiscard]] static SizeType EraseOverlapIntervals(const Int32* intervals, SizeType count) noexcept
        {
            if (intervals == nullptr || count == 0) { return 0; }
            std::vector<std::pair<Int32, Int32>> items;
            items.reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                items.push_back(std::make_pair(intervals[i * 2], intervals[i * 2 + 1]));
            }
            std::sort(items.begin(), items.end(), [](const auto& a, const auto& b)
            {
                if (a.second != b.second) { return a.second < b.second; }
                return a.first < b.first;
            });
            SizeType removed = 0;
            Int32 lastEnd = items[0].second;
            for (SizeType i = 1; i < count; ++i)
            {
                if (items[i].first < lastEnd)
                {
                    ++removed;
                }
                else
                {
                    lastEnd = items[i].second;
                }
            }
            return removed;
        }

        /// <summary>戳破所有气球所需的最少箭数。</summary>
        /// <param name="points">扁平 [start,end] 对。</param>
        /// <param name="count">气球数。</param>
        /// <returns>最少箭数。</returns>
        [[nodiscard]] static SizeType MinArrowsToBurstBalloons(const Int32* points, SizeType count) noexcept
        {
            if (points == nullptr || count == 0) { return 0; }
            std::vector<std::pair<Int32, Int32>> items;
            items.reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                items.push_back(std::make_pair(points[i * 2], points[i * 2 + 1]));
            }
            std::sort(items.begin(), items.end(), [](const auto& a, const auto& b)
            {
                if (a.second != b.second) { return a.second < b.second; }
                return a.first < b.first;
            });
            SizeType arrows = 1;
            Int32 arrowPosition = items[0].second;
            for (SizeType i = 1; i < count; ++i)
            {
                if (items[i].first > arrowPosition)
                {
                    ++arrows;
                    arrowPosition = items[i].second;
                }
            }
            return arrows;
        }

        /// <summary>所需最少船数（每船最多两人）。</summary>
        /// <param name="people">人体重数组。</param>
        /// <param name="count">人数。</param>
        /// <param name="limit">每船重量上限。</param>
        /// <returns>船数。</returns>
        [[nodiscard]] static SizeType BoatsToSavePeople(const Int32* people, SizeType count,
                                                        Int32 limit) noexcept
        {
            if (people == nullptr || count == 0) { return 0; }
            std::vector<Int32> weights(people, people + count);
            std::sort(weights.begin(), weights.end());
            // 必须用有符号索引：SizeType 的 right 在 0 处 -- 会下溢到 SIZE_MAX，
            // while (left <= right) 将永远为真并越界读（单人用例必崩）。
            Int64 left = 0;
            Int64 right = static_cast<Int64>(count) - 1;
            SizeType boats = 0;
            while (left <= right)
            {
                if (weights[static_cast<SizeType>(left)]
                    + weights[static_cast<SizeType>(right)] <= limit)
                {
                    ++left;
                }
                --right;
                ++boats;
            }
            return boats;
        }
    };
}  // namespace ASL::Algorithms
