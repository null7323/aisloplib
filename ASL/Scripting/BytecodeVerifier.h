#pragma once

// ============================================================================
//  ASL/Scripting/BytecodeVerifier.h
//  编译产物的只读结构校验：在 VM 执行前拒绝畸形索引和跳转。
// ============================================================================

#include "Bytecode.h"

#include <string>

namespace ASL::Scripting
{
    /// <summary>类型 <c>BytecodeVerifier</c>：职责与用法见下列公开成员。</summary>
    class BytecodeVerifier final
    {
    public:
        /// <summary>构造 <c>BytecodeVerifier</c>：按参数初始化实例。</summary>
        BytecodeVerifier() = delete;

        /// <summary>函数 <c>Verify</c>：按参数完成对应操作。</summary>
        /// <param name="module">输入参数 <c>module</c>。</param>
        /// <param name="error">输入参数 <c>error</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool Verify(const ScriptModule& module, std::string& error)
        {
            if (!module.Success || module.Chunks.empty())
            {
                error = "empty or unsuccessful script module";
                return false;
            }
            for (SizeType chunkIndex = 0; chunkIndex < module.Chunks.size(); ++chunkIndex)
            {
                const ScriptChunk& chunk = module.Chunks[chunkIndex];
                if (chunk.Code.empty())
                {
                    error = "script chunk has no code";
                    return false;
                }
                for (SizeType instructionIndex = 0;
                     instructionIndex < chunk.Code.size(); ++instructionIndex)
                {
                    const Instruction& instruction = chunk.Code[instructionIndex];
                    if (static_cast<UInt8>(instruction.Op) >
                        static_cast<UInt8>(OpCode::Halt))
                    {
                        error = "unknown opcode in script chunk";
                        return false;
                    }
                    if (!VerifyInstruction(module, chunk, instruction, error))
                    {
                        return false;
                    }
                }
            }
            return true;
        }

    private:
        [[nodiscard]] static bool NameIndexValid(const ScriptModule& module, Int32 index) noexcept
        {
            return index >= 0 && static_cast<SizeType>(index) < module.Names.Count();
        }

        [[nodiscard]] static bool LocalIndexValid(const ScriptChunk& chunk, Int32 index) noexcept
        {
            return index >= 0 && static_cast<UInt32>(index) < chunk.LocalCount;
        }

        [[nodiscard]] static bool JumpTargetValid(const ScriptChunk& chunk, Int32 target) noexcept
        {
            return target >= 0 && static_cast<SizeType>(target) <= chunk.Code.size();
        }

        [[nodiscard]] static bool VerifyInstruction(const ScriptModule& module,
                                                    const ScriptChunk& chunk,
                                                    const Instruction& instruction,
                                                    std::string& error)
        {
            const Int32 a = instruction.A;
            switch (instruction.Op)
            {
            case OpCode::Constant:
                if (a < 0 || static_cast<SizeType>(a) >= chunk.Constants.size())
                {
                    error = "constant index out of range";
                    return false;
                }
                break;
            case OpCode::GetGlobal:
            case OpCode::SetGlobal:
            case OpCode::SetGlobalDiscard:
            case OpCode::GetField:
            case OpCode::GetFieldKeep:
            case OpCode::SetField:
            case OpCode::SetFieldDiscard:
            case OpCode::DeleteField:
            case OpCode::IncField:
            case OpCode::IncFieldDiscard:
                if (!NameIndexValid(module, a))
                {
                    error = "name index out of range";
                    return false;
                }
                break;
            case OpCode::GetLocal:
            case OpCode::SetLocal:
            case OpCode::SetLocalDiscard:
            case OpCode::IncLocal:
                if (!LocalIndexValid(chunk, a))
                {
                    error = "local slot out of range";
                    return false;
                }
                break;
            case OpCode::AddLocalLocal:
            case OpCode::SubLocalLocal:
            case OpCode::MulLocalLocal:
            case OpCode::GetIndexLocalLocal:
                if (a < 0 || static_cast<UInt32>(a) >= chunk.LocalCount || instruction.B < 0 ||
                    ((static_cast<UInt32>(instruction.B) >> 16) & 0xFFFFu) >= chunk.LocalCount ||
                    (static_cast<UInt32>(instruction.B) & 0xFFFFu) >= chunk.LocalCount)
                {
                    error = "local slot out of range";
                    return false;
                }
                break;
            case OpCode::CompareLocalConst:
                if (!LocalIndexValid(chunk, a) || instruction.B < 0 ||
                    static_cast<SizeType>(static_cast<UInt32>(instruction.B) >> 4) >=
                        chunk.Constants.size() ||
                    (static_cast<UInt32>(instruction.B) & 0xFu) > 7u)
                {
                    error = "compare local/constant operand out of range";
                    return false;
                }
                break;
            case OpCode::ModLocalConst:
                if (!LocalIndexValid(chunk, a) || instruction.B < 0 ||
                    static_cast<SizeType>(instruction.B) >= chunk.Constants.size())
                {
                    error = "modulo local/constant operand out of range";
                    return false;
                }
                break;
            case OpCode::SwitchJump:
                if (a < 0 || static_cast<SizeType>(a) >= chunk.SwitchTables.size())
                {
                    error = "switch table index out of range";
                    return false;
                }
                {
                    const ScriptSwitchTable& table =
                        chunk.SwitchTables[static_cast<SizeType>(a)];
                    const SizeType codeSize = chunk.Code.size();
                    if (table.SubjectSlot >= chunk.LocalCount ||
                        table.Keys.size() != table.Targets.size() ||
                        table.DefaultTarget < 0 ||
                        static_cast<SizeType>(table.DefaultTarget) > codeSize)
                    {
                        error = "invalid switch table";
                        return false;
                    }
                    for (Int32 target : table.Targets)
                    {
                        if (target < 0 || static_cast<SizeType>(target) > codeSize)
                        {
                            error = "switch jump target out of range";
                            return false;
                        }
                    }
                }
                break;
            case OpCode::GetCapture:
            case OpCode::SetCapture:
            case OpCode::SetCaptureDiscard:
                if (a < 0 || static_cast<UInt32>(a) >= chunk.CaptureCount)
                {
                    error = "capture slot out of range";
                    return false;
                }
                break;
            case OpCode::GetLocalCapture:
            case OpCode::SetLocalCapture:
            case OpCode::SetLocalCaptureDiscard:
                if (a < 0 || static_cast<UInt32>(a) >= chunk.LocalEnvironmentCount)
                {
                    error = "local capture slot out of range";
                    return false;
                }
                break;
            case OpCode::Jump:
            case OpCode::JumpIfFalse:
            case OpCode::JumpIfFalseKeep:
            case OpCode::JumpIfTrueKeep:
            case OpCode::JumpIfNotNullishKeep:
            case OpCode::PushHandler:
                if (!JumpTargetValid(chunk, a))
                {
                    error = "jump target out of range";
                    return false;
                }
                break;
            case OpCode::JumpIfIndexBeyondLength:
                if (!JumpTargetValid(chunk, a) || instruction.B < 0 ||
                    (static_cast<UInt32>(instruction.B) >> 16) >= chunk.LocalCount ||
                    (static_cast<UInt32>(instruction.B) & 0xFFFFu) >= chunk.LocalCount)
                {
                    error = "for-of slot or jump target out of range";
                    return false;
                }
                break;
            case OpCode::AddLocalConst:
                if (!LocalIndexValid(chunk, a) || instruction.B < 0 ||
                    static_cast<SizeType>(instruction.B) >= chunk.Constants.size())
                {
                    error = "local/constant operand out of range";
                    return false;
                }
                break;
            case OpCode::AddGlobalLocal:
                if (!NameIndexValid(module, a) || !LocalIndexValid(chunk, instruction.B))
                {
                    error = "global/local operand out of range";
                    return false;
                }
                break;
            case OpCode::AddGlobalGlobal:
                if (!NameIndexValid(module, a) || !NameIndexValid(module, instruction.B))
                {
                    error = "global operand out of range";
                    return false;
                }
                break;
            case OpCode::AddGlobalConst:
                if (!NameIndexValid(module, a) || instruction.B < 0 ||
                    static_cast<SizeType>(instruction.B) >= chunk.Constants.size())
                {
                    error = "global/constant operand out of range";
                    return false;
                }
                break;
            case OpCode::GetIndexLocalToGlobal:
                if (!NameIndexValid(module, a) || instruction.B < 0 ||
                    (static_cast<UInt32>(instruction.B) >> 16) >= chunk.LocalCount ||
                    (static_cast<UInt32>(instruction.B) & 0xFFFFu) >= chunk.LocalCount)
                {
                    error = "indexed global assignment operand out of range";
                    return false;
                }
                break;
            case OpCode::ModLocalToLocal:
                if (!LocalIndexValid(chunk, a) || !LocalIndexValid(chunk, instruction.B) ||
                    instruction.C < 0 ||
                    static_cast<SizeType>(instruction.C) >= chunk.Constants.size())
                {
                    error = "modulo local/constant operand out of range";
                    return false;
                }
                break;
            case OpCode::AddFieldGlobalConst:
                if (!NameIndexValid(module, a) || !NameIndexValid(module, instruction.B) ||
                    instruction.C < 0 ||
                    static_cast<SizeType>(instruction.C) >= chunk.Constants.size())
                {
                    error = "field/constant operand out of range";
                    return false;
                }
                break;
            case OpCode::JumpIfLocalCompareFalse:
                if (!JumpTargetValid(chunk, a) || !LocalIndexValid(chunk, instruction.B) ||
                    instruction.C < 0 ||
                    static_cast<SizeType>(static_cast<UInt32>(instruction.C) >> 4) >=
                        chunk.Constants.size() ||
                    (static_cast<UInt32>(instruction.C) & 0xFu) > 7u)
                {
                    error = "fused compare jump operand out of range";
                    return false;
                }
                break;
            case OpCode::JumpIfGlobalCompareFalse:
                if (!JumpTargetValid(chunk, a) || !NameIndexValid(module, instruction.B) ||
                    instruction.C < 0 ||
                    static_cast<SizeType>(static_cast<UInt32>(instruction.C) >> 4) >=
                        chunk.Constants.size() ||
                    (static_cast<UInt32>(instruction.C) & 0xFu) > 7u)
                {
                    error = "fused global compare jump operand out of range";
                    return false;
                }
                break;
            case OpCode::JumpIfCompareFalse:
            {
                if (!JumpTargetValid(chunk, a))
                {
                    error = "jump target out of range";
                    return false;
                }
                const OpCode compare = static_cast<OpCode>(instruction.B);
                const bool validCompare =
                    compare == OpCode::Less || compare == OpCode::LessEqual ||
                    compare == OpCode::Greater || compare == OpCode::GreaterEqual ||
                    compare == OpCode::Equal || compare == OpCode::NotEqual ||
                    compare == OpCode::StrictEqual || compare == OpCode::StrictNotEqual;
                if (!validCompare)
                {
                    error = "fused compare opcode out of range";
                    return false;
                }
                break;
            }
            case OpCode::IncLocalJump:
                if (!JumpTargetValid(chunk, a) || !LocalIndexValid(chunk, instruction.B))
                {
                    error = "increment jump operand out of range";
                    return false;
                }
                break;
            case OpCode::CalcLocalConst:
                if (!LocalIndexValid(chunk, a) || instruction.B < 0 ||
                    static_cast<SizeType>(instruction.B) >= chunk.Constants.size())
                {
                    error = "calc local/constant operand out of range";
                    return false;
                }
                {
                    const OpCode arithmetic = static_cast<OpCode>(instruction.C);
                    const bool valid = arithmetic == OpCode::Add ||
                        arithmetic == OpCode::Sub || arithmetic == OpCode::Mul ||
                        arithmetic == OpCode::Div;
                    if (!valid)
                    {
                        error = "calc local/constant opcode out of range";
                        return false;
                    }
                }
                break;
            case OpCode::Dup2:
                break;
            case OpCode::AddIndexConst:
                if (a < 0 || static_cast<SizeType>(a) >= chunk.Constants.size())
                {
                    error = "index add constant out of range";
                    return false;
                }
                break;
            case OpCode::AddLocalConstJump:
                if (!JumpTargetValid(chunk, a) || !LocalIndexValid(chunk, instruction.B) ||
                    instruction.C < 0 ||
                    static_cast<SizeType>(instruction.C) >= chunk.Constants.size())
                {
                    error = "local add constant jump operand out of range";
                    return false;
                }
                break;
            case OpCode::AddGlobalConstJump:
                if (!JumpTargetValid(chunk, a) || !NameIndexValid(module, instruction.B) ||
                    instruction.C < 0 ||
                    static_cast<SizeType>(instruction.C) >= chunk.Constants.size())
                {
                    error = "global add constant jump operand out of range";
                    return false;
                }
                break;
            case OpCode::CallGlobalZero:
                if (!NameIndexValid(module, a) || !NameIndexValid(module, instruction.B))
                {
                    error = "zero-arg global call slot out of range";
                    return false;
                }
                break;
            case OpCode::CallLocalZero:
                if (!LocalIndexValid(chunk, a) || instruction.B < 0 ||
                    static_cast<UInt32>(instruction.B) >= chunk.LocalCount)
                {
                    error = "zero-arg local call slot out of range";
                    return false;
                }
                break;
            case OpCode::CalcLocalLocal:
                if (!LocalIndexValid(chunk, a) || !LocalIndexValid(chunk, instruction.B))
                {
                    error = "local slot out of range";
                    return false;
                }
                {
                    const OpCode arithmetic = static_cast<OpCode>(instruction.C);
                    const bool valid = arithmetic == OpCode::Add ||
                        arithmetic == OpCode::Sub || arithmetic == OpCode::Mul ||
                        arithmetic == OpCode::Div;
                    if (!valid)
                    {
                        error = "calc local/local opcode out of range";
                        return false;
                    }
                }
                break;
            case OpCode::LocalBinaryStore:
            case OpCode::GlobalBinaryStore:
            {
                if (instruction.Op == OpCode::LocalBinaryStore)
                {
                    if (!LocalIndexValid(chunk, a))
                    {
                        error = "local slot out of range";
                        return false;
                    }
                }
                else if (!NameIndexValid(module, a))
                {
                    error = "global slot out of range";
                    return false;
                }
                const OpCode arithmetic = static_cast<OpCode>(instruction.B);
                const bool valid = arithmetic == OpCode::Add ||
                    arithmetic == OpCode::Sub || arithmetic == OpCode::Mul ||
                    arithmetic == OpCode::Div;
                if (!valid)
                {
                    error = "binary store opcode out of range";
                    return false;
                }
                break;
            }
            case OpCode::IndexUpdateAdd:
                if (a < 0 || static_cast<SizeType>(a) >= chunk.Constants.size())
                {
                    error = "index update constant out of range";
                    return false;
                }
                break;
            case OpCode::MakeArray:
            case OpCode::MakeObject:
            case OpCode::Call:
            case OpCode::CallMethod:
                if (a < 0)
                {
                    error = "negative instruction count";
                    return false;
                }
                break;
            case OpCode::MakeObjectNamed:
                if (a < 0 || instruction.B < 0 ||
                    static_cast<SizeType>(instruction.B) > chunk.ObjectKeys.size() ||
                    static_cast<SizeType>(a) > chunk.ObjectKeys.size() -
                                               static_cast<SizeType>(instruction.B))
                {
                    error = "object key table out of range";
                    return false;
                }
                break;
            case OpCode::MakeFunction:
                if (a < 0 || static_cast<SizeType>(a) >= module.Chunks.size())
                {
                    error = "function chunk index out of range";
                    return false;
                }
                break;
            default:
                break;
            }
            return true;
        }

        public:
        /// <summary>把单字节广播到 64 位字（SWAR 乘法，无循环）。</summary>
        /// <param name="value">源字节。</param>
        /// <returns>8 个相同字节组成的 64 位字。</returns>
        [[nodiscard]] static UInt64 SwrBroadcastByte(UInt8 value) noexcept
        {
            return 0x0101010101010101ull * static_cast<UInt64>(value);
        }

        /// <summary>SWAR 并行位计数（无 popcnt 指令依赖，可移植）。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>置位个数（0 到 64）。</returns>
        [[nodiscard]] static SizeType SwrPopCount(UInt64 value) noexcept
        {
            value = value - ((value >> 1) & 0x5555555555555555ull);
            value = (value & 0x3333333333333333ull) + ((value >> 2) & 0x3333333333333333ull);
            value = (value + (value >> 4)) & 0x0F0F0F0F0F0F0F0Full;
            return static_cast<SizeType>((value * 0x0101010101010101ull) >> 56);
        }

        /// <summary>统计最低位连续零的个数；输入为 0 时返回 64。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>尾部零位个数。</returns>
        [[nodiscard]] static SizeType SwrTrailingZeros(UInt64 value) noexcept
        {
            if (value == 0) { return 64; }
            SizeType count = 0;
            while ((value & 1ull) == 0) { value >>= 1; ++count; }
            return count;
        }

        /// <summary>SWAR 三阶段字节序反转（无内置 bswap 依赖）。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>字节序反转后的字。</returns>
        [[nodiscard]] static UInt64 SwrSwapBytes(UInt64 value) noexcept
        {
            value = ((value & 0x00FF00FF00FF00FFull) << 8) | ((value >> 8) & 0x00FF00FF00FF00FFull);
            value = ((value & 0x0000FFFF0000FFFFull) << 16) | ((value >> 16) & 0x0000FFFF0000FFFFull);
            return (value << 32) | (value >> 32);
        }

        /// <summary>无分支生成低 bits 位全 1 掩码（bits 不小于 64 时返回全 1）。</summary>
        /// <param name="bits">掩码位数。</param>
        /// <returns>低位连续置位掩码。</returns>
        [[nodiscard]] static UInt64 SwrMaskLowBits(UInt32 bits) noexcept
        {
            if (bits == 0) { return 0; }
            if (bits >= 64) { return ~0ull; }
            return (1ull << bits) - 1ull;
        }

    };
}
