#pragma once

// ============================================================================
//  ASL/Scripting/HotPath.h
//  可选的运行期热点统计：为后续基本块预解码 / 局部 JIT 提供数据。
//  默认 VM 不插桩；宿主显式传入配置时才启用统计。
// ============================================================================

#include "Bytecode.h"

#include <algorithm>
#include <vector>

namespace ASL::Scripting
{
    /// <summary>类型 <c>ScriptBasicBlock</c>：职责与用法见下列公开成员。</summary>
    struct ScriptBasicBlock final
    {
        /// <summary>字段 <c>Begin</c>：保存所属类型的状态。</summary>
        SizeType Begin = 0;
        /// <summary>字段 <c>End</c>：保存所属类型的状态。</summary>
        SizeType End = 0;
        /// <summary>字段 <c>HasBackEdge</c>：保存所属类型的状态。</summary>
        bool HasBackEdge = false;
    };

    /// <summary>
    /// 生成只读基本块计划，作为后续预解码/局部 JIT 的稳定输入。
    /// 不改变模块字节码，也不承担执行语义。
    /// </summary>
    class ScriptHotPathPlanner final
    {
    public:
        /// <summary>构造 <c>ScriptHotPathPlanner</c>：按参数初始化实例。</summary>
        ScriptHotPathPlanner() = delete;

        /// <summary>函数 <c>Build</c>：按参数完成对应操作。</summary>
        /// <param name="chunk">输入参数 <c>chunk</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static std::vector<ScriptBasicBlock> Build(
            const ScriptChunk& chunk)
        {
            std::vector<SizeType> boundaries;
            boundaries.push_back(0);
            for (SizeType i = 0; i < chunk.Code.size(); ++i)
            {
                const Instruction& instruction = chunk.Code[i];
                if (instruction.Op == OpCode::Jump ||
                    instruction.Op == OpCode::JumpIfFalse ||
                    instruction.Op == OpCode::JumpIfFalseKeep ||
                    instruction.Op == OpCode::JumpIfTrueKeep ||
                    instruction.Op == OpCode::JumpIfNotNullishKeep ||
                    instruction.Op == OpCode::JumpIfIndexBeyondLength ||
                    instruction.Op == OpCode::JumpIfLocalCompareFalse ||
                    instruction.Op == OpCode::JumpIfGlobalCompareFalse ||
                    instruction.Op == OpCode::JumpIfCompareFalse ||
                    instruction.Op == OpCode::IncLocalJump ||
                    instruction.Op == OpCode::AddLocalConstJump ||
                    instruction.Op == OpCode::AddGlobalConstJump)
                {
                    if (instruction.A >= 0 &&
                        static_cast<SizeType>(instruction.A) <= chunk.Code.size())
                    {
                        boundaries.push_back(static_cast<SizeType>(instruction.A));
                    }
                    if (i + 1 < chunk.Code.size()) { boundaries.push_back(i + 1); }
                }
                if (instruction.Op == OpCode::SwitchJump && instruction.A >= 0 &&
                    static_cast<SizeType>(instruction.A) < chunk.SwitchTables.size())
                {
                    // 多路跳转：所有 case 目标都是基本块入口。
                    const ScriptSwitchTable& table =
                        chunk.SwitchTables[static_cast<SizeType>(instruction.A)];
                    for (Int32 target : table.Targets)
                    {
                        if (target >= 0 && static_cast<SizeType>(target) <= chunk.Code.size())
                        {
                            boundaries.push_back(static_cast<SizeType>(target));
                        }
                    }
                    if (table.DefaultTarget >= 0 &&
                        static_cast<SizeType>(table.DefaultTarget) <= chunk.Code.size())
                    {
                        boundaries.push_back(static_cast<SizeType>(table.DefaultTarget));
                    }
                    if (i + 1 < chunk.Code.size()) { boundaries.push_back(i + 1); }
                }
                if (instruction.Op == OpCode::Return || instruction.Op == OpCode::Halt)
                {
                    if (i + 1 < chunk.Code.size()) { boundaries.push_back(i + 1); }
                }
            }
            std::sort(boundaries.begin(), boundaries.end());
            boundaries.erase(std::unique(boundaries.begin(), boundaries.end()), boundaries.end());
            std::vector<ScriptBasicBlock> result;
            for (SizeType i = 0; i < boundaries.size(); ++i)
            {
                const SizeType begin = boundaries[i];
                if (begin >= chunk.Code.size()) { continue; }
                const SizeType end = i + 1 < boundaries.size()
                                         ? boundaries[i + 1] : chunk.Code.size();
                ScriptBasicBlock block;
                block.Begin = begin;
                block.End = end;
                for (SizeType j = begin; j < end; ++j)
                {
                    const Instruction& instruction = chunk.Code[j];
                    if ((instruction.Op == OpCode::Jump ||
                         instruction.Op == OpCode::JumpIfFalse ||
                         instruction.Op == OpCode::JumpIfFalseKeep ||
                         instruction.Op == OpCode::JumpIfTrueKeep ||
                         instruction.Op == OpCode::JumpIfLocalCompareFalse ||
                         instruction.Op == OpCode::JumpIfGlobalCompareFalse ||
                         instruction.Op == OpCode::JumpIfCompareFalse ||
                         instruction.Op == OpCode::IncLocalJump ||
                         instruction.Op == OpCode::AddLocalConstJump ||
                         instruction.Op == OpCode::AddGlobalConstJump) &&
                        instruction.A >= 0 && static_cast<SizeType>(instruction.A) <= j)
                    {
                        block.HasBackEdge = true;
                        break;
                    }
                }
                result.push_back(block);
            }
            return result;
        }
    };

    /// <summary>类型 <c>ScriptHotPathOptions</c>：职责与用法见下列公开成员。</summary>
    struct ScriptHotPathOptions final
    {
        /// <summary>字段 <c>Enabled</c>：保存所属类型的状态。</summary>
        bool Enabled = false;
        /// <summary>字段 <c>Threshold</c>：保存所属类型的状态。</summary>
        UInt32 Threshold = 1024;
    };

    /// <summary>类型 <c>ScriptHotPathReport</c>：职责与用法见下列公开成员。</summary>
    struct ScriptHotPathReport final
    {
        /// <summary>字段 <c>Executed</c>：保存所属类型的状态。</summary>
        std::vector<UInt64> Executed;
        /// <summary>字段 <c>BackEdges</c>：保存所属类型的状态。</summary>
        std::vector<UInt64> BackEdges;
        /// <summary>全局基本块描述（按 chunk 顺序拼接）。</summary>
        std::vector<ScriptBasicBlock> Blocks;
        /// <summary>基本块所属 chunk 下标。</summary>
        std::vector<UInt32> BlockChunk;

        /// <summary>函数 <c>TotalInstructions</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UInt64 TotalInstructions() const noexcept
        {
            UInt64 total = 0;
            for (UInt64 value : Executed) { total += value; }
            return total;
        }

        /// <summary>取执行次数最多的基本块下标；无数据返回 Executed.size()。</summary>
        /// <returns>全局基本块下标。</returns>
        [[nodiscard]] SizeType HottestBlock() const noexcept
        {
            SizeType best = Executed.size();
            UInt64 most = 0;
            const SizeType ExecutedSize = Executed.size();
            for (SizeType i = 0; i < ExecutedSize; ++i)
            {
                if (Executed[i] > most)
                {
                    most = Executed[i];
                    best = i;
                }
            }
            return best;
        }

        /// <summary>统计达到阈值的块数量（本地 JIT 的候选规模）。</summary>
        /// <param name="threshold">执行次数阈值。</param>
        /// <returns>达标块数。</returns>
        [[nodiscard]] SizeType HotBlockCount(UInt64 threshold) const noexcept
        {
            SizeType count = 0;
            for (UInt64 hits : Executed)
            {
                if (hits >= threshold) { ++count; }
            }
            return count;
        }
    };
}
