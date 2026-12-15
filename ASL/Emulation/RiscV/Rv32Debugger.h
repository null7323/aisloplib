#pragma once

// ============================================================================
//  ASL/Emulation/RiscV/Rv32Debugger.h
//  RV32 断点调试控制层
//
//  定位
//  --------------------------------------------------------------------------
//  `Rv32Cpu` 的 `Step`/`Run` 只有"跑到底"与"跑 N 步"两种粒度；调试器需要的
//  是"跑到下一个断点、遇陷阱就停、能单步"。本文件把这层控制逻辑独立出来，
//  不改动 CPU 的热路径：`Step` 仍然是一条指令一次分派，断点检查只在
//  `Continue` / `RunTo` 的循环里发生。
//
//  断点语义（刻意写清楚，避免"为什么没停"）
//  --------------------------------------------------------------------------
//  * `Continue` 在**执行完一条指令后**检查新 Pc 是否命中断点。因此：
//      - 从断点处继续会先执行该处指令，不会原地反复停住；
//      - 若该指令跳回同一条断点（自旋），会停在新 Pc，步数为 1。
//  * `RunTo(address)` 在**执行前**检查 Pc 是否等于目标：若一开始就在目标，
//    立即返回 0 步；同时它也会尊重已登记断点（执行后检查）。
//  * 陷阱优先于断点：执行失败时返回 `Trap`，不会因为 Pc 恰好命中断点而
//    被改写成 `Breakpoint`。
//  * `maxSteps == 0` 表示不设上限（与 `Rv32Cpu::Run` 一致）。
//
//  性能
//  --------------------------------------------------------------------------
//  断点表为固定 32 项的地址数组，查找是对 32 个 32 位整数的线性比较；
//  调试器本身只用于交互/跟踪，不进入模拟器热路径。
// ============================================================================

#include "../../Core/Types.h"
#include "Rv32Cpu.h"

namespace ASL::Emulation::RiscV
{
    /// <summary>调试停止原因。</summary>
    enum class Rv32DebugStopReason : UInt8
    {
        /// <summary>未停止（单步成功）。</summary>
        None = 0,
        /// <summary>CPU 遇到陷阱（ECALL/EBREAK/非法指令/取指未对齐）。</summary>
        Trap,
        /// <summary>命中断点。</summary>
        Breakpoint,
        /// <summary>达到本次调用的步数上限。</summary>
        StepLimit
    };

    /// <summary>一次调试运行的结果。</summary>
    struct Rv32DebugStop final
    {
        /// <summary>停止原因。</summary>
        Rv32DebugStopReason Reason = Rv32DebugStopReason::None;
        /// <summary>陷阱现场（Reason 为 Trap 时有效；其它原因时 Pc 为当前地址）。</summary>
        Rv32Trap Trap = {};
        /// <summary>本次调用实际执行的指令条数（陷阱指令不计入）。</summary>
        UInt64 Steps = 0;
    };

    /// <summary>RV32 断点调试器。</summary>
    class Rv32Debugger final
    {
    public:
        /// <summary>断点表容量。</summary>
        static constexpr UInt32 MaxBreakpoints = 32;

        /// <summary>绑定 CPU。</summary>
        /// <param name="cpu">外部持有的解释器，生命周期必须覆盖调试器。</param>
        explicit Rv32Debugger(Rv32Cpu& cpu) noexcept : cpu_(&cpu) {}

        /// <summary>添加断点。</summary>
        /// <param name="address">指令地址。</param>
        /// <returns>添加成功返回 true；重复或表满返回 false。</returns>
        [[nodiscard]] bool AddBreakpoint(UInt32 address) noexcept
        {
            if (breakpointCount_ >= MaxBreakpoints || HasBreakpoint(address))
            {
                return false;
            }
            breakpoints_[breakpointCount_] = address;
            ++breakpointCount_;
            return true;
        }

        /// <summary>删除断点。</summary>
        /// <param name="address">指令地址。</param>
        /// <returns>删除成功返回 true；不存在返回 false。</returns>
        [[nodiscard]] bool RemoveBreakpoint(UInt32 address) noexcept
        {
            for (UInt32 i = 0; i < breakpointCount_; ++i)
            {
                if (breakpoints_[i] == address)
                {
                    breakpoints_[i] = breakpoints_[breakpointCount_ - 1u];
                    --breakpointCount_;
                    return true;
                }
            }
            return false;
        }

        /// <summary>清空全部断点。</summary>
        void ClearBreakpoints() noexcept { breakpointCount_ = 0; }

        /// <summary>查询某地址是否已登记断点。</summary>
        /// <param name="address">指令地址。</param>
        /// <returns>已登记返回 true。</returns>
        [[nodiscard]] bool HasBreakpoint(UInt32 address) const noexcept
        {
            for (UInt32 i = 0; i < breakpointCount_; ++i)
            {
                if (breakpoints_[i] == address)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>当前断点数量。</summary>
        [[nodiscard]] UInt32 BreakpointCount() const noexcept { return breakpointCount_; }

        /// <summary>取第 index 个断点地址（顺序不保证）。</summary>
        /// <param name="index">下标；越界返回 0。</param>
        /// <returns>断点地址。</returns>
        [[nodiscard]] UInt32 BreakpointAt(UInt32 index) const noexcept
        {
            return index < breakpointCount_ ? breakpoints_[index] : 0u;
        }

        /// <summary>执行一条指令。</summary>
        /// <returns>单步结果：成功时 Reason 为 None、Steps 为 1。</returns>
        [[nodiscard]] Rv32DebugStop Step() noexcept
        {
            Rv32DebugStop stop;
            Rv32Trap trap;
            if (cpu_->Step(trap))
            {
                stop.Reason = Rv32DebugStopReason::None;
                stop.Steps = 1;
                return stop;
            }
            stop.Reason = Rv32DebugStopReason::Trap;
            stop.Trap = trap;
            return stop;
        }

        /// <summary>连续执行直到陷阱、断点或步数上限。</summary>
        /// <param name="maxSteps">本次最多执行多少条指令；0 表示不设上限。</param>
        /// <returns>停止现场。</returns>
        [[nodiscard]] Rv32DebugStop Continue(UInt64 maxSteps = 0) noexcept
        {
            Rv32DebugStop stop;
            UInt64 executed = 0;
            Rv32Trap trap;

            while (true)
            {
                if (maxSteps != 0 && executed >= maxSteps)
                {
                    stop.Reason = Rv32DebugStopReason::StepLimit;
                    stop.Trap.Pc = cpu_->Pc();
                    break;
                }
                if (!cpu_->Step(trap))
                {
                    stop.Reason = Rv32DebugStopReason::Trap;
                    stop.Trap = trap;
                    break;
                }
                ++executed;
                if (HasBreakpoint(cpu_->Pc()))
                {
                    stop.Reason = Rv32DebugStopReason::Breakpoint;
                    stop.Trap.Pc = cpu_->Pc();
                    break;
                }
            }

            stop.Steps = executed;
            return stop;
        }

        /// <summary>运行到指定地址（执行前检查），同时尊重已登记断点。</summary>
        /// <param name="address">目标指令地址。</param>
        /// <param name="maxSteps">本次最多执行多少条指令；0 表示不设上限。</param>
        /// <returns>停止现场。</returns>
        [[nodiscard]] Rv32DebugStop RunTo(UInt32 address, UInt64 maxSteps = 0) noexcept
        {
            Rv32DebugStop stop;
            UInt64 executed = 0;
            Rv32Trap trap;

            while (true)
            {
                if (cpu_->Pc() == address)
                {
                    stop.Reason = Rv32DebugStopReason::Breakpoint;
                    stop.Trap.Pc = address;
                    break;
                }
                if (maxSteps != 0 && executed >= maxSteps)
                {
                    stop.Reason = Rv32DebugStopReason::StepLimit;
                    stop.Trap.Pc = cpu_->Pc();
                    break;
                }
                if (!cpu_->Step(trap))
                {
                    stop.Reason = Rv32DebugStopReason::Trap;
                    stop.Trap = trap;
                    break;
                }
                ++executed;
                if (HasBreakpoint(cpu_->Pc()))
                {
                    stop.Reason = Rv32DebugStopReason::Breakpoint;
                    stop.Trap.Pc = cpu_->Pc();
                    break;
                }
            }

            stop.Steps = executed;
            return stop;
        }

    private:
        /// <summary>绑定的解释器。</summary>
        Rv32Cpu* cpu_ = nullptr;
        /// <summary>断点地址表（前 breakpointCount_ 项有效）。</summary>
        UInt32 breakpoints_[MaxBreakpoints] = {};
        /// <summary>已登记断点数。</summary>
        UInt32 breakpointCount_ = 0;
    };

    /// <summary>取调试停止原因的稳定名称。</summary>
    /// <param name="reason">停止原因。</param>
    /// <returns>静态字符串。</returns>
    [[nodiscard]] inline const char* Rv32DebugStopReasonName(Rv32DebugStopReason reason) noexcept
    {
        switch (reason)
        {
        case Rv32DebugStopReason::None: return "None";
        case Rv32DebugStopReason::Trap: return "Trap";
        case Rv32DebugStopReason::Breakpoint: return "Breakpoint";
        default: return "StepLimit";
        }
    }
}  // namespace ASL::Emulation::RiscV
