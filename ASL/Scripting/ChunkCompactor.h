#pragma once

// ============================================================================
//  ASL/Scripting/ChunkCompactor.h
//  字节码压缩：删除不可达指令并重映射所有跳转目标
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  优化器融合指令、调试构建残留分支后，`ScriptChunk` 里常出现不可达指令。
//  它们不影响执行，却会让后续的指令缓存、预解码和逐条分析做无用功。
//  本文件做一次纯粹的**结构压缩**：从 0 出发按控制流标记可达指令，按原顺序
//  保留可达部分，并把 Jump 系列与 switch 表里的目标统一重映射。
//
//  语义保证
//  --------------------------------------------------------------------------
//  * 只处理指令下标（Jump 的 A、SwitchTable 的 Targets/DefaultTarget）；
//    常量、名字表、MakeFunction 的 chunk 下标一律不动；
//  * 目标等于旧指令数的跳转（“跳到末尾”）映射到新的指令数；
//  * 被多个 SwitchJump 共用的跳转表只重映射一次；
//  * 入口 0 始终可达；非法跳转目标、非法 SwitchJump 表号直接失败，不修改 chunk；
//  * 压缩是幂等的：第二次调用移除 0 条指令。
// ============================================================================

#include "Bytecode.h"

#include <vector>

namespace ASL::Scripting
{
    /// <summary>单次压缩报告。</summary>
    struct ChunkCompactionReport final
    {
        /// <summary>压缩前指令数。</summary>
        SizeType Before = 0;
        /// <summary>压缩后指令数。</summary>
        SizeType After = 0;
        /// <summary>移除的不可达指令数。</summary>
        SizeType Removed = 0;
    };

    /// <summary>字节码压缩器。</summary>
    class ChunkCompactor final
    {
    private:
        /// <summary>是否为带指令目标的跳转。</summary>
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

    public:
        /// <summary>构造 <c>ChunkCompactor</c>：按参数初始化实例。</summary>
        ChunkCompactor() = delete;

        /// <summary>压缩一个字节码块。</summary>
        /// <param name="chunk">目标字节码块。</param>
        /// <param name="report">输出报告。</param>
        /// <returns>结构合法返回 true；失败时 chunk 不被修改。</returns>
        [[nodiscard]] static bool Compact(ScriptChunk& chunk, ChunkCompactionReport& report)
        {
            report = ChunkCompactionReport{};
            report.Before = chunk.Code.size();
            const SizeType count = chunk.Code.size();
            if (count == 0)
            {
                return true;
            }

            // 控制流可达性。
            std::vector<bool> reachable(count, false);
            std::vector<SizeType> stack;
            stack.push_back(0);
            reachable[0] = true;
            const auto mark = [&](Int32 target) -> bool
            {
                if (target < 0 || static_cast<SizeType>(target) > count)
                {
                    return false;
                }
                if (static_cast<SizeType>(target) < count)
                {
                    const SizeType index = static_cast<SizeType>(target);
                    if (!reachable[index])
                    {
                        reachable[index] = true;
                        stack.push_back(index);
                    }
                }
                return true;
            };
            while (!stack.empty())
            {
                const SizeType index = stack.back();
                stack.pop_back();
                const Instruction& instruction = chunk.Code[index];
                if (IsJump(instruction.Op) || instruction.Op == OpCode::PushHandler)
                {
                    if (!mark(instruction.A))
                    {
                        return false;
                    }
                    if (!IsUnconditionalJump(instruction.Op) && index + 1 < count)
                    {
                        if (!mark(static_cast<Int32>(index + 1))) { return false; }
                    }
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
                        if (!mark(target)) { return false; }
                    }
                    // -1 表示没有默认分支，不是非法目标。
                    if (table.DefaultTarget >= 0 && !mark(table.DefaultTarget))
                    {
                        return false;
                    }
                    if (index + 1 < count)
                    {
                        if (!mark(static_cast<Int32>(index + 1))) { return false; }
                    }
                }
                else if (instruction.Op != OpCode::Return && instruction.Op != OpCode::Halt
                         && index + 1 < count)
                {
                    if (!mark(static_cast<Int32>(index + 1))) { return false; }
                }
            }

            // 旧下标 → 新下标；旧末尾映射到新末尾。
            std::vector<Int32> remap(count + 1, -1);
            std::vector<SizeType> oldIndices;
            oldIndices.reserve(count);
            SizeType next = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (reachable[i])
                {
                    remap[i] = static_cast<Int32>(next);
                    oldIndices.push_back(i);
                    ++next;
                }
            }
            remap[count] = static_cast<Int32>(next);

            std::vector<Instruction> compacted;
            compacted.reserve(next);
            std::vector<UInt32> usedTables;
            for (SizeType i = 0; i < count; ++i)
            {
                if (!reachable[i]) { continue; }
                Instruction instruction = chunk.Code[i];
                if (IsJump(instruction.Op) || instruction.Op == OpCode::PushHandler)
                {
                    const Int32 target = chunk.Code[i].A;
                    if (target < 0 || static_cast<SizeType>(target) > count
                        || remap[static_cast<SizeType>(target)] < 0)
                    {
                        return false;
                    }
                    instruction.A = remap[static_cast<SizeType>(target)];
                }
                else if (instruction.Op == OpCode::SwitchJump)
                {
                    const UInt32 tableIndex = static_cast<UInt32>(instruction.A);
                    bool known = false;
                    for (UInt32 used : usedTables)
                    {
                        if (used == tableIndex) { known = true; break; }
                    }
                    if (!known) { usedTables.push_back(tableIndex); }
                }
                compacted.push_back(instruction);
            }

            // 重映射被保留的 switch 表（共享表只做一次）。
            for (UInt32 tableIndex : usedTables)
            {
                ScriptSwitchTable& table = chunk.SwitchTables[tableIndex];
                for (Int32& target : table.Targets)
                {
                    if (target < 0 || static_cast<SizeType>(target) > count
                        || remap[static_cast<SizeType>(target)] < 0)
                    {
                        return false;
                    }
                    target = remap[static_cast<SizeType>(target)];
                }
                if (table.DefaultTarget >= 0)
                {
                    if (static_cast<SizeType>(table.DefaultTarget) > count
                        || remap[static_cast<SizeType>(table.DefaultTarget)] < 0)
                    {
                        return false;
                    }
                    table.DefaultTarget = remap[static_cast<SizeType>(table.DefaultTarget)];
                }
            }

            chunk.Code.clear();
            for (const Instruction& instruction : compacted)
            {
                chunk.Code.push_back(instruction);
            }
            report.After = next;
            report.Removed = count - next;
            return true;
        }

        /// <summary>压缩模块内所有字节码块。</summary>
        /// <param name="module">编译产物。</param>
        /// <param name="removedTotal">输出总移除数。</param>
        /// <returns>全部 chunk 合法返回 true。</returns>
        [[nodiscard]] static bool CompactModule(ScriptModule& module, SizeType& removedTotal)
        {
            removedTotal = 0;
            for (SizeType i = 0; i < module.Chunks.size(); ++i)
            {
                ChunkCompactionReport report;
                if (!Compact(module.Chunks[i], report))
                {
                    return false;
                }
                removedTotal += report.Removed;
            }
            return true;
        }
    };
}  // namespace ASL::Scripting
