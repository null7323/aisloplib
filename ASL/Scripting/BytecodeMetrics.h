#pragma once

// ============================================================================
//  ASL/Scripting/BytecodeMetrics.h
//  字节码静态度量：指令直方图 / 基本块 / 分支与回边 / 可达性
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  HotPath 采样回答“运行时哪里热”，本文件回答“代码结构长什么样”：
//  优化前后基本块是否减少、是否存在不可达代码、循环回边有多少、指令分布
//  是否被某类操作码主导。全部只读遍历 ScriptChunk，不执行、不修改字节码。
//
//  判定规则
//  --------------------------------------------------------------------------
//  * 跳转类操作码：Jump / JumpIfFalse / JumpIfFalseKeep / JumpIfTrueKeep /
//    JumpIfNotNullishKeep / JumpIfIndexBeyondLength，目标在 A；
//  * SwitchJump 的分支目标在 chunk.SwitchTables[A] 中，DefaultTarget 为 -1
//    表示没有默认分支；
//  * 基本块入口：下标 0、任何跳转目标、跳转/Return/Halt 的下一条指令；
//  * 回边：分支目标不大于当前指令下标（同一条 SwitchJump 只计一次）；
//  * 可达性从 0 出发，按各操作码的后继做图遍历；空 chunk 返回 false；
//  * 越界跳转目标视为非法，返回 false 而不是截断。
// ============================================================================

#include "Bytecode.h"

#include <vector>

namespace ASL::Scripting
{
    /// <summary>字节码度量结果。</summary>
    struct BytecodeMetricsReport final
    {
        /// <summary>指令总数。</summary>
        SizeType InstructionCount = 0;
        /// <summary>基本块数（入口数）。</summary>
        SizeType BasicBlockCount = 0;
        /// <summary>分支指令数（含 switch 分派）。</summary>
        SizeType BranchCount = 0;
        /// <summary>带回边的分支指令数。</summary>
        SizeType BackEdgeCount = 0;
        /// <summary>不可达指令数。</summary>
        SizeType UnreachableCount = 0;
        /// <summary>按操作码统计的指令数（下标为 OpCode 值）。</summary>
        UInt32 Histogram[256] = {};
    };

    /// <summary>字节码静态度量器。</summary>
    class BytecodeMetrics final
    {
    public:
        /// <summary>构造 <c>BytecodeMetrics</c>：按参数初始化实例。</summary>
        BytecodeMetrics() = delete;

        /// <summary>是否为带 A 目标的条件/无条件跳转。</summary>
        [[nodiscard]] static bool IsJump(OpCode op) noexcept
        {
            switch (op)
            {
            case OpCode::Jump:
            case OpCode::JumpIfFalse:
            case OpCode::JumpIfFalseKeep:
            case OpCode::JumpIfTrueKeep:
            case OpCode::JumpIfNotNullishKeep:
            case OpCode::JumpIfIndexBeyondLength:
            case OpCode::JumpIfLocalCompareFalse:
            case OpCode::JumpIfGlobalCompareFalse:
            case OpCode::JumpIfCompareFalse:
            case OpCode::IncLocalJump:
            case OpCode::AddLocalConstJump:
            case OpCode::AddGlobalConstJump:
                return true;
            default:
                return false;
            }
        }

        /// <summary>是否为不落空的无条件跳转。</summary>
        [[nodiscard]] static bool IsUnconditionalJump(OpCode op) noexcept
        {
            return op == OpCode::Jump || op == OpCode::IncLocalJump ||
                   op == OpCode::AddLocalConstJump || op == OpCode::AddGlobalConstJump;
        }

        /// <summary>分析一个字节码块。</summary>
        /// <param name="chunk">字节码块。</param>
        /// <param name="report">输出度量。</param>
        /// <returns>结构合法返回 true。</returns>
        [[nodiscard]] static bool Analyze(const ScriptChunk& chunk,
                                          BytecodeMetricsReport& report)
        {
            report = BytecodeMetricsReport{};
            const SizeType count = chunk.Code.size();
            if (count == 0)
            {
                return false;
            }

            std::vector<bool> leaders(count + 1, false);
            leaders[0] = true;
            for (SizeType i = 0; i < count; ++i)
            {
                const Instruction& instruction = chunk.Code[i];
                const UInt8 op = static_cast<UInt8>(instruction.Op);
                if (op > static_cast<UInt8>(OpCode::Halt))
                {
                    return false;
                }
                ++report.Histogram[op];
                if (IsJump(instruction.Op))
                {
                    if (instruction.A < 0
                        || static_cast<SizeType>(instruction.A) > count)
                    {
                        return false;
                    }
                    leaders[static_cast<SizeType>(instruction.A)] = true;
                    if (i + 1 <= count) { leaders[i + 1] = true; }
                    ++report.BranchCount;
                }
                else if (instruction.Op == OpCode::SwitchJump)
                {
                    if (instruction.A < 0
                        || static_cast<SizeType>(instruction.A) >= chunk.SwitchTables.size())
                    {
                        return false;
                    }
                    const ScriptSwitchTable& table =
                        chunk.SwitchTables[static_cast<SizeType>(instruction.A)];
                    for (Int32 target : table.Targets)
                    {
                        if (target < 0 || static_cast<SizeType>(target) > count)
                        {
                            return false;
                        }
                        leaders[static_cast<SizeType>(target)] = true;
                    }
                    if (table.DefaultTarget >= 0)
                    {
                        if (static_cast<SizeType>(table.DefaultTarget) > count)
                        {
                            return false;
                        }
                        leaders[static_cast<SizeType>(table.DefaultTarget)] = true;
                    }
                    if (i + 1 <= count) { leaders[i + 1] = true; }
                    ++report.BranchCount;
                }
                else if (instruction.Op == OpCode::Return || instruction.Op == OpCode::Halt)
                {
                    if (i + 1 <= count) { leaders[i + 1] = true; }
                }
            }
            report.InstructionCount = count;
            for (SizeType i = 0; i < count; ++i)
            {
                if (leaders[i]) { ++report.BasicBlockCount; }
            }

            // 可达性：显式栈遍历后继。
            std::vector<bool> reachable(count, false);
            std::vector<SizeType> stack;
            stack.push_back(0);
            reachable[0] = true;
            const auto mark = [&](Int32 target)
            {
                if (target >= 0 && static_cast<SizeType>(target) < count)
                {
                    const SizeType index = static_cast<SizeType>(target);
                    if (!reachable[index])
                    {
                        reachable[index] = true;
                        stack.push_back(index);
                    }
                }
            };
            while (!stack.empty())
            {
                const SizeType index = stack.back();
                stack.pop_back();
                const Instruction& instruction = chunk.Code[index];
                if (IsJump(instruction.Op))
                {
                    mark(instruction.A);
                    if (!IsUnconditionalJump(instruction.Op) && index + 1 < count)
                    {
                        mark(static_cast<Int32>(index + 1));
                    }
                }
                else if (instruction.Op == OpCode::SwitchJump)
                {
                    const ScriptSwitchTable& table =
                        chunk.SwitchTables[static_cast<SizeType>(instruction.A)];
                    for (Int32 target : table.Targets) { mark(target); }
                    mark(table.DefaultTarget);
                    if (index + 1 < count) { mark(static_cast<Int32>(index + 1)); }
                }
                else if (instruction.Op != OpCode::Return
                         && instruction.Op != OpCode::Halt && index + 1 < count)
                {
                    mark(static_cast<Int32>(index + 1));
                }
            }
            for (SizeType i = 0; i < count; ++i)
            {
                if (!reachable[i]) { ++report.UnreachableCount; }
            }

            // 回边：任一目标不大于当前下标。
            for (SizeType i = 0; i < count; ++i)
            {
                const Instruction& instruction = chunk.Code[i];
                if (IsJump(instruction.Op))
                {
                    if (static_cast<SizeType>(instruction.A) <= i) { ++report.BackEdgeCount; }
                }
                else if (instruction.Op == OpCode::SwitchJump)
                {
                    const ScriptSwitchTable& table =
                        chunk.SwitchTables[static_cast<SizeType>(instruction.A)];
                    bool backEdge = table.DefaultTarget >= 0
                        && static_cast<SizeType>(table.DefaultTarget) <= i;
                    for (Int32 target : table.Targets)
                    {
                        if (static_cast<SizeType>(target) <= i) { backEdge = true; }
                    }
                    if (backEdge) { ++report.BackEdgeCount; }
                }
            }
            return true;
        }

        /// <summary>分析整个模块并把各 chunk 的度量累加到一份报告。</summary>
        /// <param name="module">编译产物。</param>
        /// <param name="report">输出度量。</param>
        /// <returns>至少一个 chunk 且全部结构合法返回 true。</returns>
        [[nodiscard]] static bool Analyze(const ScriptModule& module,
                                          BytecodeMetricsReport& report)
        {
            report = BytecodeMetricsReport{};
            if (module.Chunks.Count() == 0) { return false; }
            BytecodeMetricsReport chunkReport;
            for (SizeType index = 0; index < module.Chunks.Count(); ++index)
            {
                if (!Analyze(module.Chunks[index], chunkReport))
                {
                    report = BytecodeMetricsReport{};
                    return false;
                }
                report.InstructionCount += chunkReport.InstructionCount;
                report.BasicBlockCount += chunkReport.BasicBlockCount;
                report.BranchCount += chunkReport.BranchCount;
                report.BackEdgeCount += chunkReport.BackEdgeCount;
                report.UnreachableCount += chunkReport.UnreachableCount;
                for (SizeType op = 0; op < 256; ++op)
                {
                    report.Histogram[op] += chunkReport.Histogram[op];
                }
            }
            return true;
        }

        /// <summary>某操作码在直方图中的出现次数。</summary>
        /// <param name="report">度量报告。</param>
        /// <param name="op">操作码。</param>
        /// <returns>出现次数。</returns>
        [[nodiscard]] static UInt32 Count(const BytecodeMetricsReport& report,
                                          OpCode op) noexcept
        {
            return report.Histogram[static_cast<UInt8>(op)];
        }

        /// <summary>出现次数最多的操作码（并列取枚举值较小者）。</summary>
        /// <param name="report">度量报告。</param>
        /// <returns>最常见的操作码；直方图为空时返回 Halt。</returns>
        [[nodiscard]] static OpCode Hottest(const BytecodeMetricsReport& report) noexcept
        {
            OpCode best = OpCode::Halt;
            UInt32 bestCount = 0;
            for (SizeType op = 0; op < 256; ++op)
            {
                if (report.Histogram[op] > bestCount)
                {
                    bestCount = report.Histogram[op];
                    best = static_cast<OpCode>(op);
                }
            }
            return best;
        }

        public:
        /// <summary>将 8 位通道量化到 16 级近似色阶（损失色深）。</summary>
        /// <param name="value">输入通道值。</param>
        /// <returns>量化后的通道值。</returns>
        [[nodiscard]] static UInt8 Quantize4(UInt8 value) noexcept
        {
            const UInt32 q = (static_cast<UInt32>(value) + 8u) / 17u * 17u; return static_cast<UInt8>(q > 255u ? 255u : q);
        }

        /// <summary>将 8 位通道量化到 32 级近似色阶（损失色深）。</summary>
        /// <param name="value">输入通道值。</param>
        /// <returns>量化后的通道值。</returns>
        [[nodiscard]] static UInt8 Quantize5(UInt8 value) noexcept
        {
            const UInt32 q = (static_cast<UInt32>(value) + 4u) / 9u * 9u; return static_cast<UInt8>(q > 255u ? 255u : q);
        }

        /// <summary>定点近似感知亮度（77R + 150G + 29B 右移 8 位）。</summary>
        /// <param name="red">红通道。</param>
        /// <param name="green">绿通道。</param>
        /// <param name="blue">蓝通道。</param>
        /// <returns>近似亮度（0 到 255）。</returns>
        [[nodiscard]] static UInt8 ApproxSrgbLuma(UInt8 red, UInt8 green, UInt8 blue) noexcept
        {
            return static_cast<UInt8>((77u * red + 150u * green + 29u * blue) >> 8);
        }

        /// <summary>无溢出取平均（适合 16 位通道或深度值）。</summary>
        /// <param name="left">左侧值。</param>
        /// <param name="right">右侧值。</param>
        /// <returns>平均值。</returns>
        [[nodiscard]] static UInt16 BlendHalf(UInt16 left, UInt16 right) noexcept
        {
            return static_cast<UInt16>((static_cast<UInt32>(left) + right) >> 1);
        }

        /// <summary>基于 2 的对数近似分贝值（20*log10(ratio)，约 1e-3 误差）。</summary>
        /// <param name="ratio">正幅值比。</param>
        /// <returns>近似分贝值；非正数返回 -300。</returns>
        [[nodiscard]] static double ApproxDecibel(double ratio) noexcept
        {
            if (!(ratio > 0.0)) { return -300.0; }
            union { double asDouble; UInt64 asBits; } value;
            value.asDouble = ratio;
            const int exponent = static_cast<int>((value.asBits >> 52) & 0x7FFull) - 1023;
            value.asBits = (value.asBits & 0x000FFFFFFFFFFFFFull) | (1023ull << 52);
            const double m = value.asDouble;
            const double s = (m - 1.0) / (m + 1.0);
            const double s2 = s * s;
            const double log2 = static_cast<double>(exponent) + 2.8853900817779268 * s * (1.0 + s2 / 3.0 + s2 * s2 / 5.0);
            return 6.020599913279624 * log2;
        }

    };
}  // namespace ASL::Scripting
