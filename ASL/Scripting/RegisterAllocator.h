#pragma once

// ============================================================================
//  ASL/Scripting/RegisterAllocator.h
//  寄存器分配：活跃区间 → 线性扫描 / 冲突图着色
//
//  背景
//  --------------------------------------------------------------------------
//  VM / 字节码编译器把无限多的虚拟寄存器映射到有限物理寄存器时，需要三步：
//    1) 由指令流得到每个虚拟寄存器的活跃区间 [Start, End]（闭区间）；
//    2) 区间重叠的虚拟寄存器不能共用同一个物理寄存器；
//    3) 寄存器不够时把整个区间溢出到栈槽（spill），并尽量少溢出。
//
//  本模块负责第 2、3 步：输入活跃区间，输出「虚拟寄存器 → 物理寄存器」
//  映射与溢出集合。区间图是弦图：按开始点贪心的线性扫描在寄存器不足时
//  每次溢出「结束最晚」的区间，等价于容量为 R 的区间调度最大保留问题，
//  因此 LinearScan 的溢出数在区间图上是最优的。GraphColoring 提供通用的
//  化简-着色路径，输入不必来自区间图，适合与活跃性分析的其他结果共用。
//
//  规则
//  --------------------------------------------------------------------------
//  * 区间为闭区间：[Start, End] 覆盖 End 这条指令；End < Start 视为非法输入；
//  * 两个区间重叠当且仅当 a.Start <= b.End 且 b.Start <= a.End；
//  * 虚拟寄存器编号必须唯一；重复编号时分配函数返回 false；
//  * registerCount == 0 时全部溢出，仍返回 true（合法但无寄存器可用）；
//  * 溢出区间的寄存器记为 -1，并出现在 Spilled 列表中。
//
//  复杂度
//  --------------------------------------------------------------------------
//  BuildInterference O(n²)（n 为区间数；活跃寄存器通常只有几十个，扫描线
//  的排序与临时容器反而更贵）；
//  LinearScan O(n log n + n·R)（活动表规模不超过 R）；
//  GraphColoring O(n² + n·R)。
//
//  取舍
//  --------------------------------------------------------------------------
//  图着色在一般图上不能保证溢出数最少，需要最优溢出时请用 LinearScan。
//  两条路径都只分配整数编号、不做真实的栈槽布局（栈槽由编译器按 Spilled
//  顺序分配即可）。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <vector>

namespace ASL::Scripting
{
    /// <summary>一个虚拟寄存器的活跃区间（闭区间，单位：指令下标）。</summary>
    struct LiveInterval final
    {
        /// <summary>虚拟寄存器编号。</summary>
        SizeType VirtualRegister = 0;
        /// <summary>区间起点（包含）。</summary>
        SizeType Start = 0;
        /// <summary>区间终点（包含）。</summary>
        SizeType End = 0;
    };

    /// <summary>冲突图（邻接表，按虚拟寄存器编号索引）。</summary>
    struct InterferenceGraph final
    {
        /// <summary>节点数（= 最大虚拟寄存器编号 + 1）。</summary>
        SizeType NodeCount = 0;
        /// <summary>每个节点的邻居列表（升序、无重复）。</summary>
        std::vector<std::vector<SizeType>> Neighbors;
        /// <summary>无向边数。</summary>
        SizeType EdgeCount = 0;

        /// <summary>两个节点之间是否存在冲突边。</summary>
        [[nodiscard]] bool Adjacent(SizeType left, SizeType right) const noexcept
        {
            if (left >= Neighbors.size() || right >= Neighbors.size())
            {
                return false;
            }
            return std::binary_search(Neighbors[left].begin(), Neighbors[left].end(), right);
        }

        /// <summary>节点的度数；越界返回 0。</summary>
        [[nodiscard]] SizeType Degree(SizeType node) const noexcept
        {
            return (node < Neighbors.size()) ? Neighbors[node].size() : 0;
        }
    };

    /// <summary>一次寄存器分配的结果。</summary>
    struct RegisterAllocation final
    {
        /// <summary>按虚拟寄存器编号索引的物理寄存器编号；-1 表示溢出。</summary>
        std::vector<Int32> Registers;
        /// <summary>被溢出的虚拟寄存器（升序）。</summary>
        std::vector<SizeType> Spilled;
        /// <summary>实际使用的物理寄存器个数（编号恒为 0..RegisterCount-1）。</summary>
        SizeType RegisterCount = 0;

        /// <summary>取虚拟寄存器对应的物理寄存器；未出现或溢出返回 -1。</summary>
        [[nodiscard]] Int32 RegisterOf(SizeType virtualRegister) const noexcept
        {
            return (virtualRegister < Registers.size()) ? Registers[virtualRegister] : -1;
        }

        /// <summary>虚拟寄存器是否被溢出。</summary>
        [[nodiscard]] bool IsSpilled(SizeType virtualRegister) const noexcept
        {
            return std::binary_search(Spilled.begin(), Spilled.end(), virtualRegister);
        }
    };

    /// <summary>寄存器分配器。</summary>
    class RegisterAllocator final
    {
    public:
        /// <summary>构造 <c>RegisterAllocator</c>：按参数初始化实例。</summary>
        RegisterAllocator() = delete;

        /// <summary>由活跃区间建立冲突图。</summary>
        [[nodiscard]] static InterferenceGraph BuildInterference(
            const std::vector<LiveInterval>& intervals)
        {
            InterferenceGraph graph;
            graph.NodeCount = NodeCount(intervals);
            graph.Neighbors.resize(graph.NodeCount);
            const SizeType intervalsSize = intervals.size();
            for (SizeType left = 0; left < intervalsSize; ++left)
            {
                for (SizeType right = left + 1; right < intervals.size(); ++right)
                {
                    if (!Overlaps(intervals[left], intervals[right]))
                    {
                        continue;
                    }
                    const SizeType leftRegister = intervals[left].VirtualRegister;
                    const SizeType rightRegister = intervals[right].VirtualRegister;
                    if (leftRegister == rightRegister)
                    {
                        continue;
                    }
                    graph.Neighbors[leftRegister].push_back(rightRegister);
                    graph.Neighbors[rightRegister].push_back(leftRegister);
                }
            }
            for (auto& neighbors : graph.Neighbors)
            {
                std::sort(neighbors.begin(), neighbors.end());
                neighbors.erase(std::unique(neighbors.begin(), neighbors.end()),
                                neighbors.end());
                graph.EdgeCount += neighbors.size();
            }
            graph.EdgeCount /= 2;
            return graph;
        }

        /// <summary>
        /// 线性扫描分配（Poletto–Sarkar）：按开始点排序；活动表满时溢出
        /// 结束最晚者。区间图上溢出数最优。
        /// </summary>
        [[nodiscard]] static bool LinearScan(const std::vector<LiveInterval>& intervals,
                                             SizeType registerCount,
                                             RegisterAllocation& result)
        {
            result = RegisterAllocation{};
            const SizeType nodeCount = NodeCount(intervals);
            result.Registers.assign(nodeCount, -1);
            if (!HasUniqueRegisters(intervals))
            {
                return false;
            }
            if (intervals.empty())
            {
                return true;
            }
            if (registerCount == 0)
            {
                SpillAll(intervals, result);
                return true;
            }

            std::vector<SizeType> order(intervals.size());
            for (SizeType index = 0; index < order.size(); ++index)
            {
                order[index] = index;
            }
            std::sort(order.begin(), order.end(),
                      [&intervals](SizeType left, SizeType right)
                      {
                          const LiveInterval& a = intervals[left];
                          const LiveInterval& b = intervals[right];
                          if (a.Start != b.Start) { return a.Start < b.Start; }
                          if (a.End != b.End) { return a.End < b.End; }
                          return a.VirtualRegister < b.VirtualRegister;
                      });

            std::vector<UInt8> used(registerCount, 0);
            std::vector<SizeType> active;  // 原始下标，按 End 升序
            active.reserve(registerCount);
            SizeType peak = 0;

            for (const SizeType index : order)
            {
                const LiveInterval& interval = intervals[index];

                // 过期：活动表中 End < 当前 Start 的区间让出寄存器。
                SizeType expired = 0;
                while (expired < active.size()
                       && intervals[active[expired]].End < interval.Start)
                {
                    const SizeType registerIndex = static_cast<SizeType>(
                        result.Registers[intervals[active[expired]].VirtualRegister]);
                    used[registerIndex] = 0;
                    ++expired;
                }
                if (expired > 0)
                {
                    active.erase(active.begin(),
                                 active.begin() + static_cast<std::ptrdiff_t>(expired));
                }

                if (active.size() < registerCount)
                {
                    SizeType registerIndex = 0;
                    while (registerIndex < registerCount && used[registerIndex] != 0)
                    {
                        ++registerIndex;
                    }
                    used[registerIndex] = 1;
                    result.Registers[interval.VirtualRegister] =
                        static_cast<Int32>(registerIndex);
                    peak = std::max(peak, registerIndex + 1);
                    InsertByEnd(intervals, active, index);
                    continue;
                }

                // 活动表已满：比较当前区间与结束最晚者，溢出结束更晚的那个。
                const SizeType farthest = active.back();
                if (intervals[farthest].End > interval.End)
                {
                    const SizeType registerIndex = static_cast<SizeType>(
                        result.Registers[intervals[farthest].VirtualRegister]);
                    result.Registers[intervals[farthest].VirtualRegister] = -1;
                    result.Spilled.push_back(intervals[farthest].VirtualRegister);
                    result.Registers[interval.VirtualRegister] =
                        static_cast<Int32>(registerIndex);
                    active.back() = index;
                    std::sort(active.begin(), active.end(),
                              [&intervals](SizeType left, SizeType right)
                              {
                                  return intervals[left].End < intervals[right].End;
                              });
                }
                else
                {
                    result.Registers[interval.VirtualRegister] = -1;
                    result.Spilled.push_back(interval.VirtualRegister);
                }
            }

            std::sort(result.Spilled.begin(), result.Spilled.end());
            result.RegisterCount = peak;
            return true;
        }

        /// <summary>
        /// 图着色分配（Chaitin–Briggs）：按当前度数与寄存器数的关系反复
        /// 化简（度 &lt; R 的节点先入栈），必要时选择度最大的节点作为
        /// 潜在溢出者，最后逆序着色。
        /// </summary>
        [[nodiscard]] static bool GraphColoring(
            const std::vector<LiveInterval>& intervals,
            SizeType registerCount,
            RegisterAllocation& result)
        {
            result = RegisterAllocation{};
            const InterferenceGraph graph = BuildInterference(intervals);
            const SizeType nodeCount = graph.NodeCount;
            result.Registers.assign(nodeCount, -1);
            if (!HasUniqueRegisters(intervals))
            {
                return false;
            }
            if (nodeCount == 0)
            {
                return true;
            }
            if (registerCount == 0)
            {
                SpillAll(intervals, result);
                return true;
            }

            std::vector<UInt8> removed(nodeCount, 0);
            std::vector<SizeType> degree(nodeCount, 0);
            for (SizeType node = 0; node < nodeCount; ++node)
            {
                degree[node] = graph.Neighbors[node].size();
            }

            std::vector<SizeType> stack;
            stack.reserve(nodeCount);
            SizeType remaining = nodeCount;
            while (remaining > 0)
            {
                SizeType candidate = nodeCount;
                for (SizeType node = 0; node < nodeCount; ++node)
                {
                    if (removed[node] == 0 && degree[node] < registerCount)
                    {
                        candidate = node;
                        break;
                    }
                }
                if (candidate == nodeCount)
                {
                    // 没有低度节点：选当前度最大者作为潜在溢出者。
                    SizeType bestDegree = 0;
                    for (SizeType node = 0; node < nodeCount; ++node)
                    {
                        if (removed[node] != 0)
                        {
                            continue;
                        }
                        if (candidate == nodeCount || degree[node] > bestDegree)
                        {
                            candidate = node;
                            bestDegree = degree[node];
                        }
                    }
                }
                removed[candidate] = 1;
                stack.push_back(candidate);
                --remaining;
                for (const SizeType neighbor : graph.Neighbors[candidate])
                {
                    if (removed[neighbor] == 0)
                    {
                        --degree[neighbor];
                    }
                }
            }

            std::vector<Int32> colors(nodeCount, -1);
            std::vector<UInt8> blocked(registerCount, 0);
            SizeType peak = 0;
            for (SizeType position = stack.size(); position > 0; --position)
            {
                const SizeType node = stack[position - 1];
                std::fill(blocked.begin(), blocked.end(), 0);
                for (const SizeType neighbor : graph.Neighbors[node])
                {
                    const Int32 color = colors[neighbor];
                    if (color >= 0)
                    {
                        blocked[static_cast<SizeType>(color)] = 1;
                    }
                }
                Int32 chosen = -1;
                for (SizeType color = 0; color < registerCount; ++color)
                {
                    if (blocked[color] == 0)
                    {
                        chosen = static_cast<Int32>(color);
                        break;
                    }
                }
                colors[node] = chosen;
                if (chosen >= 0)
                {
                    peak = std::max(peak, static_cast<SizeType>(chosen) + 1);
                }
            }

            for (const LiveInterval& interval : intervals)
            {
                const Int32 color = colors[interval.VirtualRegister];
                result.Registers[interval.VirtualRegister] = color;
                if (color < 0)
                {
                    result.Spilled.push_back(interval.VirtualRegister);
                }
            }
            std::sort(result.Spilled.begin(), result.Spilled.end());
            result.Spilled.erase(std::unique(result.Spilled.begin(), result.Spilled.end()),
                                 result.Spilled.end());
            result.RegisterCount = peak;
            return true;
        }

        /// <summary>
        /// 校验分配：区间不重叠或寄存器不同、溢出列表与 -1 一致、
        /// 寄存器编号落在 RegisterCount 内且首尾连续。
        /// </summary>
        [[nodiscard]] static bool Validate(const std::vector<LiveInterval>& intervals,
                                           const RegisterAllocation& allocation)
        {
            const SizeType nodeCount = NodeCount(intervals);
            if (allocation.Registers.size() < nodeCount)
            {
                return false;
            }

            std::vector<UInt8> mentioned(nodeCount, 0);
            std::vector<UInt8> spilledFlag(nodeCount, 0);
            for (const SizeType virtualRegister : allocation.Spilled)
            {
                if (virtualRegister >= nodeCount || spilledFlag[virtualRegister] != 0)
                {
                    return false;
                }
                spilledFlag[virtualRegister] = 1;
            }

            std::vector<UInt8> usedRegisters(allocation.RegisterCount, 0);
            for (const LiveInterval& interval : intervals)
            {
                if (interval.End < interval.Start)
                {
                    return false;
                }
                const SizeType virtualRegister = interval.VirtualRegister;
                if (virtualRegister >= nodeCount || mentioned[virtualRegister] != 0)
                {
                    return false;
                }
                mentioned[virtualRegister] = 1;
                const Int32 registerIndex = allocation.Registers[virtualRegister];
                if (registerIndex < 0)
                {
                    if (spilledFlag[virtualRegister] == 0)
                    {
                        return false;
                    }
                    continue;
                }
                if (spilledFlag[virtualRegister] != 0)
                {
                    return false;
                }
                if (static_cast<SizeType>(registerIndex) >= allocation.RegisterCount)
                {
                    return false;
                }
                usedRegisters[static_cast<SizeType>(registerIndex)] = 1;
            }

            // 物理寄存器编号必须是 0..RegisterCount-1 的完整前缀。
            for (const UInt8 used : usedRegisters)
            {
                if (used == 0)
                {
                    return false;
                }
            }

            const SizeType intervalsSize = intervals.size();
            for (SizeType left = 0; left < intervalsSize; ++left)
            {
                for (SizeType right = left + 1; right < intervals.size(); ++right)
                {
                    if (!Overlaps(intervals[left], intervals[right]))
                    {
                        continue;
                    }
                    const Int32 leftRegister =
                        allocation.Registers[intervals[left].VirtualRegister];
                    const Int32 rightRegister =
                        allocation.Registers[intervals[right].VirtualRegister];
                    if (leftRegister >= 0 && leftRegister == rightRegister)
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>
        /// 区间图的最少寄存器数（= 最大重叠数 = 团数）。也用作任意分配
        /// 的溢出下界：R 个寄存器对大小为 M 的团至少溢出 M-R 个区间。
        /// </summary>
        [[nodiscard]] static SizeType MinimumRegisters(
            const std::vector<LiveInterval>& intervals)
        {
            struct Event final
            {
                SizeType Position = 0;
                Int32 Delta = 0;
            };
            std::vector<Event> events;
            events.reserve(intervals.size() * 2);
            for (const LiveInterval& interval : intervals)
            {
                events.push_back(Event{interval.Start, 1});
                events.push_back(Event{interval.End, -1});
            }
            std::sort(events.begin(), events.end(),
                      [](const Event& left, const Event& right)
                      {
                          if (left.Position != right.Position)
                          {
                              return left.Position < right.Position;
                          }
                          // 同一位置先处理开始：闭区间在端点处仍然重叠。
                          return left.Delta > right.Delta;
                      });
            SizeType current = 0;
            SizeType maximum = 0;
            for (const Event& event : events)
            {
                if (event.Delta > 0)
                {
                    ++current;
                    maximum = std::max(maximum, current);
                }
                else if (current > 0)
                {
                    --current;
                }
            }
            return maximum;
        }

    private:
        /// <summary>区间是否重叠（闭区间）。</summary>
        [[nodiscard]] static bool Overlaps(const LiveInterval& left,
                                           const LiveInterval& right) noexcept
        {
            return left.Start <= right.End && right.Start <= left.End;
        }

        /// <summary>节点数 = 最大虚拟寄存器编号 + 1。</summary>
        [[nodiscard]] static SizeType NodeCount(
            const std::vector<LiveInterval>& intervals) noexcept
        {
            SizeType maximum = 0;
            bool seen = false;
            for (const LiveInterval& interval : intervals)
            {
                if (!seen || interval.VirtualRegister > maximum)
                {
                    maximum = interval.VirtualRegister;
                    seen = true;
                }
            }
            return seen ? maximum + 1 : 0;
        }

        /// <summary>虚拟寄存器编号是否唯一。</summary>
        [[nodiscard]] static bool HasUniqueRegisters(
            const std::vector<LiveInterval>& intervals)
        {
            const SizeType nodeCount = NodeCount(intervals);
            std::vector<UInt8> seen(nodeCount, 0);
            for (const LiveInterval& interval : intervals)
            {
                if (seen[interval.VirtualRegister] != 0)
                {
                    return false;
                }
                seen[interval.VirtualRegister] = 1;
            }
            return true;
        }

        /// <summary>全部溢出。</summary>
        static void SpillAll(const std::vector<LiveInterval>& intervals,
                             RegisterAllocation& result)
        {
            for (const LiveInterval& interval : intervals)
            {
                result.Registers[interval.VirtualRegister] = -1;
                result.Spilled.push_back(interval.VirtualRegister);
            }
            std::sort(result.Spilled.begin(), result.Spilled.end());
            result.RegisterCount = 0;
        }

        /// <summary>按 End 升序插入活动表。</summary>
        static void InsertByEnd(const std::vector<LiveInterval>& intervals,
                                std::vector<SizeType>& active, SizeType index)
        {
            const SizeType end = intervals[index].End;
            SizeType position = active.size();
            while (position > 0 && intervals[active[position - 1]].End > end)
            {
                --position;
            }
            active.insert(active.begin() + static_cast<std::ptrdiff_t>(position),
                          index);
        }
    };
}  // namespace ASL::Scripting
