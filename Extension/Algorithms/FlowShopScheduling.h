// ============================================================================
//  Extension/Algorithms/FlowShopScheduling.h
//  两机流水作业调度（Johnson 规则）：
//    * 每个任务先在机器 1 加工，再在机器 2 加工；
//    * JohnsonOrder 给出使总完工时间（makespan）最小的任务顺序；
//    * Makespan 按给定顺序计算两台机器的完工时间。
// ============================================================================
#ifndef ASL_EXTENSION_FLOWSHOPSCHEDULING_H
#define ASL_EXTENSION_FLOWSHOPSCHEDULING_H

#include "../../ASL/Core/Types.h"
#include "../../ASL/Collections/List.h"

#include <algorithm>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>两机流水作业任务：Id 用于回查，加工时间按非负处理。</summary>
    struct FlowShopTask final
    {
        /// <summary>机器 1 的加工时间。</summary>
        Int64 First = 0;
        /// <summary>机器 2 的加工时间。</summary>
        Int64 Second = 0;
        /// <summary>调用方标识，仅用于相同加工时间时的稳定排序。</summary>
        SizeType Id = 0;
    };

    /// <summary>流水作业计划：任务顺序与总完工时间。</summary>
    struct FlowShopPlan final
    {
        /// <summary>任务下标顺序（按 Johnson 规则）。</summary>
        Collections::List<SizeType> Order;
        /// <summary>总完工时间（makespan）。</summary>
        Int64 Makespan = 0;
    };

    /// <summary>两机流水作业调度算法。</summary>
    class FlowShopScheduling final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        FlowShopScheduling() = delete;

        /// <summary>Johnson 规则：生成最短总完工时间的任务顺序。</summary>
        /// <param name="tasks">任务数组；First/Second 为负时按 0 处理。</param>
        /// <param name="count">任务个数。</param>
        /// <param name="order">输出原始下标，长度至少为 count。</param>
        /// <param name="capacity">order 可写入的个数。</param>
        /// <returns>写入的顺序长度；输入非法或容量不足时返回 0。</returns>
        [[nodiscard]] static SizeType JohnsonOrder(const FlowShopTask* tasks,
                                                   SizeType count,
                                                   SizeType* order,
                                                   SizeType capacity) noexcept
        {
            if (tasks == nullptr || order == nullptr || count == 0 ||
                capacity < count)
            {
                return 0;
            }
            std::vector<SizeType> front;
            std::vector<SizeType> back;
            front.reserve(count);
            back.reserve(count);
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 first = tasks[index].First > 0 ? tasks[index].First : 0;
                const Int64 second = tasks[index].Second > 0 ? tasks[index].Second : 0;
                if (first <= second) { front.push_back(index); }
                else { back.push_back(index); }
            }
            std::sort(front.begin(), front.end(), [tasks](SizeType left, SizeType right)
            {
                if (tasks[left].First != tasks[right].First)
                {
                    return tasks[left].First < tasks[right].First;
                }
                return tasks[left].Id < tasks[right].Id;
            });
            std::sort(back.begin(), back.end(), [tasks](SizeType left, SizeType right)
            {
                if (tasks[left].Second != tasks[right].Second)
                {
                    return tasks[left].Second > tasks[right].Second;
                }
                return tasks[left].Id < tasks[right].Id;
            });
            SizeType written = 0;
            for (SizeType index = 0; index < front.size(); ++index)
            {
                order[written++] = front[index];
            }
            for (SizeType index = 0; index < back.size(); ++index)
            {
                order[written++] = back[index];
            }
            return written;
        }

        /// <summary>按给定顺序计算两台机器的完工时间。</summary>
        /// <param name="tasks">任务数组。</param>
        /// <param name="taskCount">任务数组长度。</param>
        /// <param name="order">任务下标顺序（0 基数组下标）。</param>
        /// <param name="count">顺序长度。</param>
        /// <param name="makespan">输出总完工时间。</param>
        /// <returns>顺序全部有效时返回 true；任一下标越界返回 false。</returns>
        [[nodiscard]] static bool Makespan(const FlowShopTask* tasks, SizeType taskCount,
                                           const SizeType* order, SizeType count,
                                           Int64& makespan) noexcept
        {
            makespan = 0;
            if (tasks == nullptr || order == nullptr || count == 0 ||
                count > taskCount)
            {
                return false;
            }
            Int64 machine1 = 0;
            Int64 machine2 = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const SizeType id = order[index];
                if (id >= taskCount) { return false; }
                const Int64 first = tasks[id].First > 0 ? tasks[id].First : 0;
                const Int64 second = tasks[id].Second > 0 ? tasks[id].Second : 0;
                machine1 += first;
                machine2 = (machine2 > machine1 ? machine2 : machine1) + second;
            }
            makespan = machine2;
            return true;
        }

        /// <summary>直接返回 Johnson 规则下的最优计划（含顺序与 makespan）。</summary>
        /// <param name="tasks">任务数组。</param>
        /// <param name="count">任务个数。</param>
        /// <returns>任务下标顺序与总完工时间；空输入返回空计划。</returns>
        [[nodiscard]] static FlowShopPlan OptimalPlan(const FlowShopTask* tasks,
                                                      SizeType count)
        {
            FlowShopPlan plan;
            if (tasks == nullptr || count == 0) { return plan; }
            std::vector<SizeType> order(count, 0);
            const SizeType written = JohnsonOrder(tasks, count, order.data(), count);
            if (written != count) { return plan; }
            for (SizeType index = 0; index < written; ++index)
            {
                plan.Order.PushBack(order[index]);
            }
            (void)Makespan(tasks, count, order.data(), written, plan.Makespan);
            return plan;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_EXTENSION_FLOWSHOPSCHEDULING_H
