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
    };
}
