#pragma once

// ============================================================================
//  ASL/Emulation/ProcessScheduler.h
//  进程调度模拟器：FCFS / SJF / 时间片轮转 / 多级反馈队列（MLFQ）
//
//  背景
//  --------------------------------------------------------------------------
//  Emulation/ 下已有 CPU 流水线与依赖调度，但没有操作系统级的进程调度。
//  本模块是一个确定性的离散事件模拟器：输入 (到达时间, 运行时长) 列表，
//  输出时间轴分段与平均等待/周转/响应时间，用于对比策略或作为教学示例。
//
//  策略
//  --------------------------------------------------------------------------
//  * FCFS：非抢占，先到先服务（到达时间相同按 Id）；
//  * SJF ：非抢占，在已到达进程中选运行时长最短者（并列按到达时间、Id）；
//  * RR  ：单队列时间片轮转，片长 Quantum，未完成者回到队尾；
//  * MLFQ：Levels 个优先级队列（0 最高），新进程进入 0 级；
//          第 l 级片长 = Quantum << l；用完整个片长降一级（最低级不再降）；
//          BoostInterval > 0 时，在恰好落在该周期整数倍的调度点把所有
//          就绪进程提升回 0 级（片内不抢占，因此不保证每个周期都触发）。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 时间单位为整数；到达时间相同、Burst 相同都可重复，但 Id 应唯一；
//  * Burst == 0 按 1 处理（避免零时长切片与除零式指标歧义）；
//  * 时间片/优先级只在调度点生效：一个片内不会因新进程到达而抢占；
//  * IdleTime 统计没有任何就绪进程、等待下一次到达的空转时间；
//  * ContextSwitches = 时间轴分段数 − 1（首次派发不计）。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <cstddef>
#include <deque>
#include <limits>
#include <vector>

namespace ASL::Emulation
{
    /// <summary>待调度进程。</summary>
    struct ScheduledProcess final
    {
        /// <summary>进程标识（建议唯一）。</summary>
        UInt32 Id = 0;
        /// <summary>到达时间（≥0）。</summary>
        SizeType Arrival = 0;
        /// <summary>需要运行的总时长（≥1）。</summary>
        SizeType Burst = 1;
    };

    /// <summary>时间轴上的一段连续执行。</summary>
    struct ScheduleSlice final
    {
        /// <summary>进程 Id。</summary>
        UInt32 Id = 0;
        /// <summary>开始时间（包含）。</summary>
        SizeType Start = 0;
        /// <summary>结束时间（不包含）。</summary>
        SizeType End = 0;
    };

    /// <summary>调度结果与指标。</summary>
    struct ScheduleMetrics final
    {
        /// <summary>按时间排序的执行分段。</summary>
        std::vector<ScheduleSlice> Timeline;
        /// <summary>平均等待时间（周转 − 运行）。</summary>
        Float64 AverageWaiting = 0.0;
        /// <summary>平均周转时间（完成 − 到达）。</summary>
        Float64 AverageTurnaround = 0.0;
        /// <summary>平均响应时间（首次开始 − 到达）。</summary>
        Float64 AverageResponse = 0.0;
        /// <summary>上下文切换次数。</summary>
        SizeType ContextSwitches = 0;
        /// <summary>最后一个进程的完成时间。</summary>
        SizeType TotalTime = 0;
        /// <summary>空闲时间总和。</summary>
        SizeType IdleTime = 0;
        /// <summary>完成的进程数。</summary>
        SizeType Completed = 0;
    };

    /// <summary>调度策略。</summary>
    enum class SchedulingPolicy : UInt8
    {
        /// <summary>枚举值 <c>FirstComeFirstServed</c>。</summary>
        FirstComeFirstServed = 0,
        /// <summary>枚举值 <c>ShortestJobFirst</c>。</summary>
        ShortestJobFirst = 1,
        /// <summary>枚举值 <c>RoundRobin</c>。</summary>
        RoundRobin = 2,
        /// <summary>枚举值 <c>MultiLevelFeedbackQueue</c>。</summary>
        MultiLevelFeedbackQueue = 3
    };

    /// <summary>调度参数。</summary>
    struct SchedulerOptions final
    {
        /// <summary>基础时间片（≥1）。</summary>
        SizeType Quantum = 2;
        /// <summary>MLFQ 级数（1..8）。</summary>
        SizeType Levels = 3;
        /// <summary>提升周期；0 表示不提升。</summary>
        SizeType BoostInterval = 0;
    };

    /// <summary>进程调度模拟器。</summary>
    class ProcessScheduler final
    {
    public:
        /// <summary>构造 <c>ProcessScheduler</c>：按参数初始化实例。</summary>
        ProcessScheduler() = delete;

        /// <summary>运行模拟并返回指标。</summary>
        [[nodiscard]] static ScheduleMetrics Run(
            const std::vector<ScheduledProcess>& processes,
            SchedulingPolicy policy,
            const SchedulerOptions& options = SchedulerOptions{})
        {
            ScheduleMetrics metrics;
            if (processes.empty())
            {
                return metrics;
            }

            std::vector<ScheduledProcess> jobs = processes;
            for (ScheduledProcess& job : jobs)
            {
                if (job.Burst == 0)
                {
                    job.Burst = 1;
                }
            }
            std::sort(jobs.begin(), jobs.end(),
                      [](const ScheduledProcess& left,
                         const ScheduledProcess& right)
                      {
                          if (left.Arrival != right.Arrival)
                          {
                              return left.Arrival < right.Arrival;
                          }
                          return left.Id < right.Id;
                      });

            const SizeType quantum = (options.Quantum == 0) ? 1 : options.Quantum;
            const SizeType levels = std::clamp<SizeType>(options.Levels, 1, 8);

            std::vector<SizeType> remaining(jobs.size(), 0);
            std::vector<SizeType> firstStart(jobs.size(), InvalidTime);
            std::vector<SizeType> completion(jobs.size(), InvalidTime);
            for (SizeType index = 0; index < jobs.size(); ++index)
            {
                remaining[index] = jobs[index].Burst;
            }

            SizeType time = jobs.front().Arrival;
            const SizeType firstArrival = time;
            SizeType idle = 0;
            SizeType finished = 0;

            if (policy == SchedulingPolicy::FirstComeFirstServed
                || policy == SchedulingPolicy::ShortestJobFirst)
            {
                std::vector<SizeType> ready;
                SizeType nextArrival = 0;
                while (finished < jobs.size())
                {
                    if (ready.empty())
                    {
                        while (nextArrival < jobs.size()
                               && jobs[nextArrival].Arrival <= time)
                        {
                            ready.push_back(nextArrival++);
                        }
                        if (ready.empty())
                        {
                            const SizeType arrival = jobs[nextArrival].Arrival;
                            idle += arrival - time;
                            time = arrival;
                            continue;
                        }
                    }
                    while (nextArrival < jobs.size()
                           && jobs[nextArrival].Arrival <= time)
                    {
                        ready.push_back(nextArrival++);
                    }

                    SizeType chosen = 0;
                    for (SizeType slot = 1; slot < ready.size(); ++slot)
                    {
                        const SizeType candidate = ready[slot];
                        const SizeType current = ready[chosen];
                        if (policy == SchedulingPolicy::ShortestJobFirst)
                        {
                            if (jobs[candidate].Burst < jobs[current].Burst
                                || (jobs[candidate].Burst == jobs[current].Burst
                                    && jobs[candidate].Arrival
                                           < jobs[current].Arrival))
                            {
                                chosen = slot;
                            }
                        }
                        else if (jobs[candidate].Arrival < jobs[current].Arrival
                                 || (jobs[candidate].Arrival
                                         == jobs[current].Arrival
                                     && jobs[candidate].Id < jobs[current].Id))
                        {
                            chosen = slot;
                        }
                    }

                    const SizeType index = ready[chosen];
                    ready.erase(ready.begin() + static_cast<std::ptrdiff_t>(chosen));
                    const SizeType begin = time;
                    const SizeType end = time + jobs[index].Burst;
                    if (firstStart[index] == InvalidTime)
                    {
                        firstStart[index] = begin;
                    }
                    completion[index] = end;
                    metrics.Timeline.push_back(ScheduleSlice{jobs[index].Id, begin, end});
                    time = end;
                    ++finished;
                }
            }
            else if (policy == SchedulingPolicy::RoundRobin)
            {
                std::deque<SizeType> ready;
                SizeType nextArrival = 0;
                while (finished < jobs.size())
                {
                    while (nextArrival < jobs.size()
                           && jobs[nextArrival].Arrival <= time)
                    {
                        ready.push_back(nextArrival++);
                    }
                    if (ready.empty())
                    {
                        const SizeType arrival = jobs[nextArrival].Arrival;
                        idle += arrival - time;
                        time = arrival;
                        continue;
                    }
                    const SizeType index = ready.front();
                    ready.pop_front();
                    const SizeType slice = std::min(quantum, remaining[index]);
                    const SizeType begin = time;
                    const SizeType end = time + slice;
                    if (firstStart[index] == InvalidTime)
                    {
                        firstStart[index] = begin;
                    }
                    metrics.Timeline.push_back(ScheduleSlice{jobs[index].Id, begin, end});
                    time = end;
                    remaining[index] -= slice;
                    if (remaining[index] == 0)
                    {
                        completion[index] = time;
                        ++finished;
                    }
                    else
                    {
                        ready.push_back(index);
                    }
                }
            }
            else
            {
                std::vector<std::deque<SizeType>> queues(levels);
                SizeType nextArrival = 0;
                SizeType lastBoost = 0;
                while (finished < jobs.size())
                {
                    while (nextArrival < jobs.size()
                           && jobs[nextArrival].Arrival <= time)
                    {
                        queues[0].push_back(nextArrival);
                        ++nextArrival;
                    }
                    if (options.BoostInterval != 0 && time != 0
                        && time % options.BoostInterval == 0
                        && time != lastBoost)
                    {
                        lastBoost = time;
                        for (SizeType level = 1; level < levels; ++level)
                        {
                            for (const SizeType index : queues[level])
                            {
                                queues[0].push_back(index);
                            }
                            queues[level].clear();
                        }
                    }

                    SizeType level = levels;
                    for (SizeType candidate = 0; candidate < levels; ++candidate)
                    {
                        if (!queues[candidate].empty())
                        {
                            level = candidate;
                            break;
                        }
                    }
                    if (level == levels)
                    {
                        const SizeType arrival = jobs[nextArrival].Arrival;
                        idle += arrival - time;
                        time = arrival;
                        continue;
                    }

                    const SizeType index = queues[level].front();
                    queues[level].pop_front();
                    SizeType levelQuantum = quantum;
                    for (SizeType step = 0; step < level; ++step)
                    {
                        if (levelQuantum > std::numeric_limits<SizeType>::max() / 2)
                        {
                            levelQuantum = std::numeric_limits<SizeType>::max();
                            break;
                        }
                        levelQuantum <<= 1;
                    }
                    const SizeType slice = std::min(levelQuantum, remaining[index]);
                    const SizeType begin = time;
                    const SizeType end = time + slice;
                    if (firstStart[index] == InvalidTime)
                    {
                        firstStart[index] = begin;
                    }
                    metrics.Timeline.push_back(ScheduleSlice{jobs[index].Id, begin, end});
                    time = end;
                    remaining[index] -= slice;
                    if (remaining[index] == 0)
                    {
                        completion[index] = time;
                        ++finished;
                        continue;
                    }
                    if (level + 1 < levels)
                    {
                        ++level;
                    }
                    queues[level].push_back(index);
                }
            }

            Float64 waitingSum = 0.0;
            Float64 turnaroundSum = 0.0;
            Float64 responseSum = 0.0;
            SizeType totalTime = firstArrival;
            for (SizeType index = 0; index < jobs.size(); ++index)
            {
                const SizeType done = completion[index];
                const SizeType arrival = jobs[index].Arrival;
                const SizeType burst = jobs[index].Burst;
                waitingSum += static_cast<Float64>(done - arrival - burst);
                turnaroundSum += static_cast<Float64>(done - arrival);
                responseSum += static_cast<Float64>(firstStart[index] - arrival);
                totalTime = std::max(totalTime, done);
            }
            const Float64 count = static_cast<Float64>(jobs.size());
            metrics.AverageWaiting = waitingSum / count;
            metrics.AverageTurnaround = turnaroundSum / count;
            metrics.AverageResponse = responseSum / count;
            metrics.ContextSwitches = metrics.Timeline.empty()
                                          ? 0
                                          : metrics.Timeline.size() - 1;
            metrics.TotalTime = totalTime;
            metrics.IdleTime = idle;
            metrics.Completed = finished;
            return metrics;
        }

    private:
        /// <summary>尚未赋值的时间标记。</summary>
        static constexpr SizeType InvalidTime = static_cast<SizeType>(-1);
    };
}  // namespace ASL::Emulation
