#pragma once

// ============================================================================
//  ASL/Emulation/Risc/DependencyScheduler.h
//  顺序发射调度器：给定依赖与延迟，计算每条指令的发射周期与总周期
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Hardware/PipelineSimulator.h 用"停顿累加"模型统计冒险；但编译器调度与
//  静态分析更常问："给定 RAW 依赖和延迟，每条指令最早何时发射？"本文件提供
//  直接的前向递推模型（发射周期 = max(前一条+1, 依赖者就绪)），与 Python
//  独立递推对拍。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 第 i 条的最早发射 = max(issue[i-1]+1, issue[dep]+latency[dep])；
//  * 无依赖时只受前一条限制；
//  * 总周期 = 最后一条发射 + 4（走完 5 级流水线）。
//
//  边界
//  --------------------------------------------------------------------------
//  依赖下标必须 < i，否则忽略；空序列返回 0。
// ============================================================================

#include "../../Core/Types.h"

#include <vector>

namespace ASL::Emulation::Risc
{
    /// <summary>一条待发射指令。</summary>
    struct DependencyInstruction
    {
        /// <summary>依赖的指令下标（-1 无依赖）。</summary>
        Int32 Dependency = -1;
        /// <summary>该指令的结果延迟（周期）。</summary>
        Int32 Latency = 1;
    };

    /// <summary>顺序发射调度结果。</summary>
    struct DependencySchedule
    {
        /// <summary>各指令发射周期（1 起）。</summary>
        std::vector<SizeType> IssueCycles;
        /// <summary>总周期数。</summary>
        SizeType TotalCycles = 0;
    };

    /// <summary>依赖调度器。</summary>
    class DependencyScheduler final
    {
    public:
        /// <summary>构造 <c>DependencyScheduler</c>：按参数初始化实例。</summary>
        DependencyScheduler() = delete;

        /// <summary>计算最早发射调度。</summary>
        /// <param name="instructions">指令序列。</param>
        /// <returns>发射周期与总周期。</returns>
        [[nodiscard]] static DependencySchedule Schedule(
            const std::vector<DependencyInstruction>& instructions)
        {
            DependencySchedule result;
            if (instructions.empty())
            {
                return result;
            }
            const SizeType n = instructions.size();
            result.IssueCycles.assign(n, 0);
            for (SizeType i = 0; i < n; ++i)
            {
                SizeType earliest = (i == 0) ? 1 : result.IssueCycles[i - 1] + 1;
                const Int32 dep = instructions[i].Dependency;
                if (dep >= 0 && static_cast<SizeType>(dep) < i)
                {
                    const SizeType source = static_cast<SizeType>(dep);
                    const Int32 latency = instructions[source].Latency;
                    const SizeType ready = result.IssueCycles[source]
                        + static_cast<SizeType>(latency < 0 ? 0 : latency);
                    if (ready > earliest)
                    {
                        earliest = ready;
                    }
                }
                result.IssueCycles[i] = earliest;
            }
            result.TotalCycles = result.IssueCycles[n - 1] + 4;
            return result;
        }
    };
}  // namespace ASL::Emulation::Risc
