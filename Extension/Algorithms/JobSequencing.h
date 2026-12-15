#pragma once

// ============================================================================
//  Extension/Algorithms/JobSequencing.h
//  单位时间作业调度：截止期 + 收益，最大化收益 / 最少逾期数 / 可行性判定
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  `Algorithms/IntervalScheduling.h` 处理的是**占用时间区间**的任务选择：
//  每个任务有起止时刻，目标是让区间互不重叠。本文件处理另一类经典模型：
//  每个作业加工时间都是 1 个时间单位、只需在截止期前排进某个时间槽，
//  收益与所在槽位无关。两者约束不同，不能互相替代。
//
//  问题模型
//  --------------------------------------------------------------------------
//  * 作业 `i` 占用一个整数时间槽，槽位编号 `1..k`；
//  * 作业必须安排在**不晚于** `Deadline` 的槽位，`Deadline == 0` 表示无法按时完成；
//  * 一个槽位最多放一个作业；所有作业在 0 时刻同时就绪；
//  * 收益允许为负，但负收益作业永远不会被主动排入（排入只会降低总收益）。
//
//  确定性约定
//  --------------------------------------------------------------------------
//  最大值相同的作业可能有多种排法。`MaximumProfit / BuildSchedule` 统一按
//  「收益降序 → 截止期升序 → 原始下标升序」处理，并且总是把作业放进
//  **不晚于截止期的最后一个空槽**，因此同一输入的输出完全可复现。
//
//  规模守卫
//  --------------------------------------------------------------------------
//  截止期是 `UInt64`，直接按最大截止期开槽位表会被一个 `10^18` 的截止期
//  打爆内存。关键观察：最多只有 `count` 个作业能被排入，所以截止期超过
//  `count` 的部分没有任何区别，统一截到 `count`。槽位表与并查集因此
//  始终是 O(count)。
//
//  复杂度
//  --------------------------------------------------------------------------
//  `MaximumProfit / BuildSchedule`：排序 O(n log n)，并查集定位空槽
//  O(n α(n))；`MinimumLateJobs`：排序 O(n log n) + 堆 O(n log n)；
//  `IsFeasible`：排序 O(n log n)。额外空间 O(n)。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <algorithm>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>单位时间作业：截止期（1 起）与收益。</summary>
    struct Job final
    {
        /// <summary>截止期；作业须排在不晚于该编号的槽位。0 表示不可按时完成。</summary>
        UInt64 Deadline = 0;
        /// <summary>完成后的收益，允许为负。</summary>
        Int64 Profit = 0;
    };

    /// <summary>排程中的一格：原始作业下标与所占槽位（1 起）。</summary>
    struct ScheduledJob final
    {
        /// <summary>原始作业下标。</summary>
        UInt32 Job = 0;
        /// <summary>槽位编号，从 1 开始。</summary>
        UInt32 Slot = 0;
    };

    /// <summary>单位时间作业调度求解器。</summary>
    class JobSequencing final
    {
    public:
        /// <summary>内部槽位表的空槽哨兵。</summary>
        static constexpr UInt32 InvalidJob = 0xFFFFFFFFu;

        /// <summary>按时作业的最大总收益。</summary>
        /// <param name="jobs">作业数组。</param>
        /// <param name="count">作业个数。</param>
        /// <returns>最大总收益；负收益与截止期为 0 的作业不参与。</returns>
        [[nodiscard]] static Int64 MaximumProfit(const Job* jobs, SizeType count)
        {
            Int64 total = 0;
            if (jobs == nullptr || count == 0)
            {
                return total;
            }

            std::vector<UInt32> order(count);
            for (SizeType i = 0; i < count; ++i)
            {
                order[i] = static_cast<UInt32>(i);
            }
            SortByProfit(jobs, order);

            std::vector<SizeType> parent(count + 1);
            for (SizeType i = 0; i <= count; ++i)
            {
                parent[i] = i;
            }

            for (SizeType k = 0; k < count; ++k)
            {
                const SizeType index = order[k];
                const Job& job = jobs[index];
                if (job.Profit <= 0 || job.Deadline == 0)
                {
                    continue;
                }
                const SizeType horizon = EffectiveDeadline(job.Deadline, count);
                const SizeType slot = FindSlot(parent, horizon);
                if (slot != 0)
                {
                    parent[slot] = FindSlot(parent, slot - 1);
                    total += job.Profit;
                }
            }
            return total;
        }

        /// <summary>构造最大收益排程。</summary>
        /// <param name="jobs">作业数组。</param>
        /// <param name="count">作业个数。</param>
        /// <param name="schedule">输出排程，按槽位升序排列。</param>
        /// <param name="capacity">`schedule` 可写入的格数。</param>
        /// <param name="scheduledCount">输出实际排入的作业数。</param>
        /// <param name="totalProfit">输出排程总收益。</param>
        /// <returns>成功返回 true；缓冲区不足返回 false 且计数为 0。</returns>
        [[nodiscard]] static bool BuildSchedule(const Job* jobs, SizeType count,
                                                ScheduledJob* schedule, SizeType capacity,
                                                SizeType& scheduledCount, Int64& totalProfit)
        {
            scheduledCount = 0;
            totalProfit = 0;
            if (jobs == nullptr || count == 0)
            {
                return true;
            }

            std::vector<UInt32> order(count);
            for (SizeType i = 0; i < count; ++i)
            {
                order[i] = static_cast<UInt32>(i);
            }
            SortByProfit(jobs, order);

            std::vector<SizeType> parent(count + 1);
            for (SizeType i = 0; i <= count; ++i)
            {
                parent[i] = i;
            }

            // 先按槽位落位，再压缩成「槽位升序」的紧凑输出。
            std::vector<UInt32> slotJob(count + 1, InvalidJob);
            Int64 profit = 0;
            SizeType used = 0;
            for (SizeType k = 0; k < count; ++k)
            {
                const SizeType index = order[k];
                const Job& job = jobs[index];
                if (job.Profit <= 0 || job.Deadline == 0)
                {
                    continue;
                }
                const SizeType horizon = EffectiveDeadline(job.Deadline, count);
                const SizeType slot = FindSlot(parent, horizon);
                if (slot == 0)
                {
                    continue;
                }
                parent[slot] = FindSlot(parent, slot - 1);
                slotJob[slot] = static_cast<UInt32>(index);
                profit += job.Profit;
                ++used;
            }

            if (used > capacity || (used > 0 && schedule == nullptr))
            {
                return false;
            }

            SizeType out = 0;
            for (SizeType slot = 1; slot <= count; ++slot)
            {
                if (slotJob[slot] == InvalidJob)
                {
                    continue;
                }
                schedule[out].Job = slotJob[slot];
                schedule[out].Slot = static_cast<UInt32>(slot);
                ++out;
            }
            scheduledCount = used;
            totalProfit = profit;
            return true;
        }

        /// <summary>最少逾期作业数（Moore–Hodgson，单位加工时间）。</summary>
        /// <param name="jobs">作业数组。</param>
        /// <param name="count">作业个数。</param>
        /// <returns>无论怎样排程都必然逾期的作业数下界（且可达到）。</returns>
        [[nodiscard]] static SizeType MinimumLateJobs(const Job* jobs, SizeType count)
        {
            if (jobs == nullptr || count == 0)
            {
                return 0;
            }

            std::vector<UInt32> order(count);
            for (SizeType i = 0; i < count; ++i)
            {
                order[i] = static_cast<UInt32>(i);
            }
            std::sort(order.begin(), order.end(), [jobs](UInt32 lhs, UInt32 rhs)
            {
                if (jobs[lhs].Deadline != jobs[rhs].Deadline)
                {
                    return jobs[lhs].Deadline < jobs[rhs].Deadline;
                }
                if (jobs[lhs].Profit != jobs[rhs].Profit)
                {
                    return jobs[lhs].Profit < jobs[rhs].Profit;
                }
                return lhs < rhs;
            });

            // 已选中（按时）作业的收益大顶堆；超期时弹出堆顶。
            std::vector<Int64> onTime;
            onTime.reserve(count);
            for (SizeType k = 0; k < count; ++k)
            {
                onTime.push_back(jobs[order[k]].Profit);
                std::push_heap(onTime.begin(), onTime.end());

                const UInt64 deadline = jobs[order[k]].Deadline;
                const SizeType slots = (deadline >= static_cast<UInt64>(count))
                                           ? count
                                           : static_cast<SizeType>(deadline);
                if (onTime.size() > slots)
                {
                    std::pop_heap(onTime.begin(), onTime.end());
                    onTime.pop_back();
                }
            }
            return count - onTime.size();
        }

        /// <summary>全部作业能否都按时完成（单位加工时间的 EDF 判据）。</summary>
        /// <param name="jobs">作业数组。</param>
        /// <param name="count">作业个数。</param>
        /// <returns>可行返回 true。</returns>
        [[nodiscard]] static bool IsFeasible(const Job* jobs, SizeType count)
        {
            if (count == 0)
            {
                return true;
            }
            if (jobs == nullptr)
            {
                return false;
            }

            std::vector<UInt64> deadlines(count);
            for (SizeType i = 0; i < count; ++i)
            {
                deadlines[i] = jobs[i].Deadline;
            }
            std::sort(deadlines.begin(), deadlines.end());

            // 第 k 个最早截止期必须不小于 k（k 从 1 起）。
            for (SizeType k = 0; k < count; ++k)
            {
                if (deadlines[k] < static_cast<UInt64>(k + 1))
                {
                    return false;
                }
            }
            return true;
        }

    private:
        /// <summary>把截止期截到 `count`：超过作业数的部分不影响排程。</summary>
        [[nodiscard]] static SizeType EffectiveDeadline(UInt64 deadline, SizeType count) noexcept
        {
            return (deadline >= static_cast<UInt64>(count)) ? count : static_cast<SizeType>(deadline);
        }

        /// <summary>并查集找 `node` 及以下最大的空槽；0 表示没有空槽。</summary>
        [[nodiscard]] static SizeType FindSlot(std::vector<SizeType>& parent, SizeType node) noexcept
        {
            SizeType root = node;
            while (parent[root] != root)
            {
                root = parent[root];
            }
            while (parent[node] != root)
            {
                const SizeType next = parent[node];
                parent[node] = root;
                node = next;
            }
            return root;
        }

        /// <summary>按「收益降序 → 截止期升序 → 下标升序」排序作业下标。</summary>
        static void SortByProfit(const Job* jobs, std::vector<UInt32>& order)
        {
            std::sort(order.begin(), order.end(), [jobs](UInt32 lhs, UInt32 rhs)
            {
                if (jobs[lhs].Profit != jobs[rhs].Profit)
                {
                    return jobs[lhs].Profit > jobs[rhs].Profit;
                }
                if (jobs[lhs].Deadline != jobs[rhs].Deadline)
                {
                    return jobs[lhs].Deadline < jobs[rhs].Deadline;
                }
                return lhs < rhs;
            });
        }
    };
}  // namespace ASL::Algorithms
