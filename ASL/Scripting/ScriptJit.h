#pragma once

// ============================================================================
//  ASL/Scripting/ScriptJit.h
//  热点循环的插装、类型特化与 x86-64 机器码 JIT
//
//  两种执行模式
//  --------------------------------------------------------------------------
//  * ScriptExecutionMode::General   —— 一般脚本：纯解释执行 + 静态优化，
//    不做运行期插装、不申请可执行页、不缓存 JIT 代码。
//  * ScriptExecutionMode::Optimized —— 优化脚本：在一般执行的基础上启用
//    回边插装（热点计数 / 预算记账）、热点循环分析与类型特化，达到阈值后
//    用 X64Assembler 生成原生机器码（JitCode）并缓存复用；入口守卫失败时
//    自动回退解释执行并累计 deopt，超过上限则禁用该循环的 JIT。
//
//  JIT 编译对象
//  --------------------------------------------------------------------------
//  只编译「数值型简单循环」：循环区域内的指令全部是受支持的数值/布尔
//  指令（局部槽与全局槽按 Number 快照、常量必须为数值），不含函数调用、
//  属性/下标访问、字符串、异常或取模。局部/全局槽在每次进入循环时做
//  数值类型守卫并快照到 double 数组，循环内全部用 SSE2 标量双精度运算
//  （XMM0..XMM2），退出时一次性写回 ScriptValue::Number。
//
//  语义与预算
//  --------------------------------------------------------------------------
//  * 生成代码遵循本机 x64 ABI（Windows x64 / System V AMD64），只使用易失
//    寄存器并正确恢复 RSP；
//  * 每条字节码指令在原生路径上累加一步计数，回边处检查是否临近
//    SetMaxSteps 预算：临近时返回「让出」状态，由解释器精确记账继续执行，
//    因此无限循环仍会被预算终止；
//  * 入口守卫发现某个槽不是 Number 时不执行原生代码，直接回退解释器，
//    保证字符串拼接等动态语义不被静态假设改变。
// ============================================================================

#include "../Core/Types.h"
#include "Bytecode.h"
#include "JitCode.h"
#include "ScriptValue.h"
#include "X64Assembler.h"

#include <algorithm>
#include <cstring>
#include <memory>
#include <utility>
#include <vector>

namespace ASL::Scripting
{
    /// <summary>脚本执行模式。</summary>
    enum class ScriptExecutionMode : UInt8
    {
        /// <summary>一般脚本：只做静态优化与解释执行，无运行期插装与 JIT。</summary>
        General = 0,
        /// <summary>优化脚本：回边插装 + 热点循环机器码 JIT + 类型守卫与回退。</summary>
        Optimized = 1,
    };

    /// <summary>优化模式的 JIT / 插装运行统计。</summary>
    struct ScriptJitStatistics final
    {
        /// <summary>解释器在回边处记录的插装命中次数（每条回边一次）。</summary>
        UInt64 InstrumentedBackEdges = 0;
        /// <summary>成功编译并加入缓存的循环数量。</summary>
        UInt64 CompiledLoops = 0;
        /// <summary>因超出受支持指令集而放弃编译的循环尝试次数。</summary>
        UInt64 UnsupportedLoops = 0;
        /// <summary>成功进入原生机器码执行的次数。</summary>
        UInt64 NativeInvocations = 0;
        /// <summary>原生循环正常退出（条件不满足、break 等）的次数。</summary>
        UInt64 NativeExits = 0;
        /// <summary>原生循环因接近步数预算而让出回解释器的次数。</summary>
        UInt64 NativeYields = 0;
        /// <summary>入口数值守卫失败而回退解释器的次数。</summary>
        UInt64 NativeDeopts = 0;
        /// <summary>已缓存的原生代码总字节数。</summary>
        UInt64 CompiledBytes = 0;

        /// <summary>把全部统计清零。</summary>
        void Reset() noexcept
        {
            *this = ScriptJitStatistics{};
        }
    };

    /// <summary>
    /// 生成代码与运行时之间的调用帧：槽快照、常量池、退出位置与预算。
    /// </summary>
    struct ScriptJitCallFrame final
    {
        /// <summary>数值槽快照数组（局部槽在前、全局槽在后）。</summary>
        Float64* Slots = nullptr;
        /// <summary>常量池（双精度数组；索引 0/1/2 固定为 0.0 / 1.0 / 符号位掩码）。</summary>
        const Float64* Constants = nullptr;
        /// <summary>输出：退出到的字节码 IP；-1 表示因预算临近而让出。</summary>
        Int64 ExitIp = 0;
        /// <summary>输出：本次原生执行消耗的字节码指令步数。</summary>
        UInt64 StepsConsumed = 0;
        /// <summary>输入：本次原生执行允许消耗的步数上限（不超过剩余预算）。</summary>
        UInt64 StepLimit = 0;
    };

    /// <summary>原生循环函数指针签名（参数为调用帧，返回值为退出 IP，-1 表示因预算临近让出）。</summary>
    using ScriptJitLoopFunction = Int64 (*)(ScriptJitCallFrame*);

    /// <summary>一个已编译循环的描述：原生代码、常量池、槽清单与结构校验信息。</summary>
    struct ScriptJitBlock final
    {
        /// <summary>W^X 可执行代码对象。</summary>
        JitCode Code;
        /// <summary>原生函数入口。</summary>
        ScriptJitLoopFunction Function = nullptr;
        /// <summary>常量池（双精度值；用于原生代码的常量装载）。</summary>
        std::vector<Float64> Constants;
        /// <summary>循环内使用的局部槽下标（升序去重）。</summary>
        std::vector<Int32> LocalSlots;
        /// <summary>循环内使用的全局槽下标（升序去重）。</summary>
        std::vector<Int32> GlobalSlots;
        /// <summary>局部槽在数值槽数组中的基数（最大局部槽下标 + 1）。</summary>
        Int32 LocalSlotBase = 0;
        /// <summary>全局槽数量（最大全局槽下标 + 1；未使用全局时为 0）。</summary>
        Int32 GlobalSlotCount = 0;
        /// <summary>循环头字节码 IP。</summary>
        SizeType HeaderIp = 0;
        /// <summary>回边指令字节码 IP（循环区域最后一格）。</summary>
        SizeType BackEdgeIp = 0;
        /// <summary>循环区域长度（回边 - 循环头 + 1）。</summary>
        SizeType RegionLength = 0;
        /// <summary>编译时的指令副本，用于缓存命中时校验字节码结构一致。</summary>
        std::vector<Instruction> Region;
        /// <summary>引用的模块常量（下标与位模式），用于缓存命中时校验常量未变。</summary>
        std::vector<std::pair<Int32, UInt64>> ConstantLiterals;
    };

    /// <summary>把受支持的数值循环编译为 x86-64 机器码。</summary>
    /// <remarks>
    /// 无法编译（存在调用、属性访问、字符串、取模、栈深度不一致等）时返回
    /// 空指针，不抛异常，也不修改 chunk。编译流程：先做栈深度与类型数据流
    /// 分析校验受支持指令，再发射原生代码并封装为 ScriptJitBlock。
    /// </remarks>
    class ScriptJitCompiler final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        ScriptJitCompiler() = delete;

        /// <summary>编译一个循环区域。</summary>
        /// <param name="chunk">字节码块。</param>
        /// <param name="headerIp">循环头 IP。</param>
        /// <param name="backEdgeIp">回边指令 IP。</param>
        /// <returns>编译成功时返回代码块；不支持或平台不可用时返回空指针。</returns>
        [[nodiscard]] static std::unique_ptr<ScriptJitBlock> Compile(
            const ScriptChunk& chunk, SizeType headerIp, SizeType backEdgeIp)
        {
            if (headerIp > backEdgeIp || backEdgeIp >= chunk.Code.size() ||
                headerIp > 0x7FFFFFFFu || backEdgeIp > 0x7FFFFFFFu)
            {
                return nullptr;
            }
            const SizeType regionLength = backEdgeIp - headerIp + 1;
            if (regionLength > 2048)
            {
                return nullptr;
            }
            const Instruction& lastInstruction = chunk.Code[backEdgeIp];
            const bool lastIsBackJump =
                (lastInstruction.Op == OpCode::Jump ||
                 lastInstruction.Op == OpCode::JumpIfFalse ||
                 lastInstruction.Op == OpCode::JumpIfFalseKeep ||
                 lastInstruction.Op == OpCode::JumpIfTrueKeep) &&
                lastInstruction.A == static_cast<Int32>(headerIp);
            if (!lastIsBackJump)
            {
                return nullptr;
            }

            // ---------------- 数据流分析：栈深度 / 槽类型 / 可支持性 ----------------
            enum : UInt8
            {
                ValueNumber = 1,
                ValueBoolean = 2,
            };
            constexpr SizeType MaxStackDepth = 64;
            std::vector<std::vector<UInt8>> states(regionLength);
            std::vector<bool> reached(regionLength, false);
            std::vector<SizeType> work;
            work.reserve(16);
            work.push_back(headerIp);
            reached[0] = true;
            std::vector<Int32> usedLocals;
            std::vector<Int32> usedGlobals;
            usedLocals.reserve(8);
            usedGlobals.reserve(8);

            auto pushState = [&](SizeType targetIp, const std::vector<UInt8>& state) -> bool
            {
                if (targetIp < headerIp || targetIp > backEdgeIp)
                {
                    // 离开循环：目标处 VM 操作数栈必须保持进入时状态（相对深度 0）。
                    return state.empty();
                }
                const SizeType index = targetIp - headerIp;
                if (!reached[index])
                {
                    reached[index] = true;
                    states[index] = state;
                    work.push_back(targetIp);
                    return true;
                }
                return states[index] == state;
            };
            auto recordLocal = [&](Int32 slot) -> bool
            {
                if (slot < 0 || slot > 65535)
                {
                    return false;
                }
                usedLocals.push_back(slot);
                return true;
            };
            auto recordGlobal = [&](Int32 slot) -> bool
            {
                if (slot < 0 || slot > 65535)
                {
                    return false;
                }
                usedGlobals.push_back(slot);
                return true;
            };

            while (!work.empty())
            {
                const SizeType ip = work.back();
                work.pop_back();
                const SizeType ipIndex = ip - headerIp;
                const Instruction& in = chunk.Code[ip];
                std::vector<UInt8> stackState = states[ipIndex];
                if (stackState.size() > MaxStackDepth)
                {
                    return nullptr;
                }
                switch (in.Op)
                {
                case OpCode::Constant:
                    if (in.A < 0 || static_cast<SizeType>(in.A) >= chunk.Constants.Count() ||
                        chunk.Constants[static_cast<SizeType>(in.A)].Type() != ScriptType::Number)
                    {
                        return nullptr;
                    }
                    stackState.push_back(ValueNumber);
                    break;
                case OpCode::Undefined:
                case OpCode::Null:
                case OpCode::GetCapture:
                case OpCode::GetLocalCapture:
                case OpCode::SetCapture:
                case OpCode::SetLocalCapture:
                case OpCode::SetCaptureDiscard:
                case OpCode::SetLocalCaptureDiscard:
                case OpCode::IncField:
                case OpCode::IncFieldDiscard:
                case OpCode::IncIndex:
                case OpCode::IncIndexDiscard:
                case OpCode::ModLocalConst:
                case OpCode::SwitchJump:
                case OpCode::JumpIfIndexBeyondLength:
                case OpCode::GetField:
                case OpCode::GetFieldKeep:
                case OpCode::SetField:
                case OpCode::SetFieldDiscard:
                case OpCode::GetIndex:
                case OpCode::GetIndexKeep:
                case OpCode::GetIndexLocalLocal:
                case OpCode::SetIndex:
                case OpCode::SetIndexDiscard:
                case OpCode::DeleteField:
                case OpCode::DeleteIndex:
                case OpCode::HasProperty:
                case OpCode::Mod:
                case OpCode::FloorDiv:
                case OpCode::Pow:
                case OpCode::BitAnd:
                case OpCode::BitOr:
                case OpCode::BitXor:
                case OpCode::ShiftLeft:
                case OpCode::ShiftRight:
                case OpCode::ShiftRightUnsigned:
                case OpCode::BitNot:
                case OpCode::Not:
                case OpCode::Concat:
                case OpCode::Length:
                case OpCode::Typeof:
                case OpCode::MakeArray:
                case OpCode::MakeObject:
                case OpCode::MakeObjectNamed:
                case OpCode::MakeFunction:
                case OpCode::Call:
                case OpCode::CallMethod:
                case OpCode::Return:
                case OpCode::ObjectKeys:
                case OpCode::Throw:
                case OpCode::PushHandler:
                case OpCode::PopHandler:
                case OpCode::Halt:
                case OpCode::JumpIfNotNullishKeep:
                    return nullptr;
                case OpCode::True:
                case OpCode::False:
                    stackState.push_back(ValueBoolean);
                    break;
                case OpCode::Dup:
                    if (stackState.empty())
                    {
                        return nullptr;
                    }
                    stackState.push_back(stackState.back());
                    break;
                case OpCode::Pop:
                    if (stackState.empty())
                    {
                        return nullptr;
                    }
                    stackState.pop_back();
                    break;
                case OpCode::GetLocal:
                    if (!recordLocal(in.A))
                    {
                        return nullptr;
                    }
                    stackState.push_back(ValueNumber);
                    break;
                case OpCode::GetGlobal:
                    if (!recordGlobal(in.A))
                    {
                        return nullptr;
                    }
                    stackState.push_back(ValueNumber);
                    break;
                case OpCode::SetLocal:
                case OpCode::SetLocalDiscard:
                    if (stackState.empty() || stackState.back() != ValueNumber ||
                        !recordLocal(in.A))
                    {
                        return nullptr;
                    }
                    if (in.Op == OpCode::SetLocalDiscard)
                    {
                        stackState.pop_back();
                    }
                    break;
                case OpCode::SetGlobal:
                case OpCode::SetGlobalDiscard:
                    if (stackState.empty() || stackState.back() != ValueNumber ||
                        !recordGlobal(in.A))
                    {
                        return nullptr;
                    }
                    if (in.Op == OpCode::SetGlobalDiscard)
                    {
                        stackState.pop_back();
                    }
                    break;
                case OpCode::IncLocal:
                    if (!recordLocal(in.A))
                    {
                        return nullptr;
                    }
                    break;
                case OpCode::AddLocalLocal:
                case OpCode::SubLocalLocal:
                case OpCode::MulLocalLocal:
                {
                    if (in.A < 0 || in.B < 0)
                    {
                        return nullptr;
                    }
                    const UInt32 packed = static_cast<UInt32>(in.B);
                    const Int32 lhs = static_cast<Int32>((packed >> 16) & 0xFFFFu);
                    const Int32 rhs = static_cast<Int32>(packed & 0xFFFFu);
                    if (!recordLocal(in.A) || !recordLocal(lhs) || !recordLocal(rhs))
                    {
                        return nullptr;
                    }
                    break;
                }
                case OpCode::CompareLocalConst:
                {
                    if (in.A < 0 || in.B < 0)
                    {
                        return nullptr;
                    }
                    const UInt32 packed = static_cast<UInt32>(in.B);
                    const SizeType constantIndex = static_cast<SizeType>(packed >> 4);
                    if ((packed & 0xFu) > 7u || constantIndex >= chunk.Constants.Count() ||
                        chunk.Constants[constantIndex].Type() != ScriptType::Number ||
                        !recordLocal(in.A))
                    {
                        return nullptr;
                    }
                    stackState.push_back(ValueBoolean);
                    break;
                }
                case OpCode::Add:
                case OpCode::Sub:
                case OpCode::Mul:
                case OpCode::Div:
                    if (stackState.size() < 2 ||
                        stackState[stackState.size() - 2] != ValueNumber ||
                        stackState[stackState.size() - 1] != ValueNumber)
                    {
                        return nullptr;
                    }
                    stackState.pop_back();
                    break;
                case OpCode::Neg:
                    if (stackState.empty() || stackState.back() != ValueNumber)
                    {
                        return nullptr;
                    }
                    break;
                case OpCode::Less:
                case OpCode::LessEqual:
                case OpCode::Greater:
                case OpCode::GreaterEqual:
                case OpCode::Equal:
                case OpCode::NotEqual:
                case OpCode::StrictEqual:
                case OpCode::StrictNotEqual:
                    if (stackState.size() < 2 ||
                        stackState[stackState.size() - 2] != ValueNumber ||
                        stackState[stackState.size() - 1] != ValueNumber)
                    {
                        return nullptr;
                    }
                    stackState.pop_back();
                    stackState.back() = ValueBoolean;
                    break;
                case OpCode::Jump:
                    if (in.A < 0 || static_cast<SizeType>(in.A) > chunk.Code.size() ||
                        !pushState(static_cast<SizeType>(in.A), stackState))
                    {
                        return nullptr;
                    }
                    continue;
                case OpCode::JumpIfFalse:
                case OpCode::JumpIfFalseKeep:
                case OpCode::JumpIfTrueKeep:
                {
                    if (stackState.empty() || stackState.back() != ValueBoolean)
                    {
                        return nullptr;
                    }
                    std::vector<UInt8> takenState = stackState;
                    if (in.Op == OpCode::JumpIfFalse)
                    {
                        takenState.pop_back();
                    }
                    if (in.A < 0 || static_cast<SizeType>(in.A) > chunk.Code.size() ||
                        !pushState(static_cast<SizeType>(in.A), takenState))
                    {
                        return nullptr;
                    }
                    std::vector<UInt8> fallState =
                        in.Op == OpCode::JumpIfFalse ? takenState : stackState;
                    if (ip == backEdgeIp)
                    {
                        if (!fallState.empty())
                        {
                            return nullptr;
                        }
                    }
                    else if (!pushState(ip + 1, fallState))
                    {
                        return nullptr;
                    }
                    continue;
                }
                default:
                    return nullptr;
                }
                if (stackState.size() > MaxStackDepth)
                {
                    return nullptr;
                }
                if (ip == backEdgeIp)
                {
                    if (!stackState.empty())
                    {
                        return nullptr;
                    }
                }
                else if (!pushState(ip + 1, stackState))
                {
                    return nullptr;
                }
            }
            for (SizeType i = 0; i < regionLength; ++i)
            {
                if (!reached[i])
                {
                    return nullptr;
                }
            }

            std::sort(usedLocals.begin(), usedLocals.end());
            usedLocals.erase(std::unique(usedLocals.begin(), usedLocals.end()), usedLocals.end());
            std::sort(usedGlobals.begin(), usedGlobals.end());
            usedGlobals.erase(std::unique(usedGlobals.begin(), usedGlobals.end()),
                              usedGlobals.end());
            const Int32 localSlotBase =
                usedLocals.empty() ? 0 : usedLocals.back() + 1;
            const Int32 globalSlotCount =
                usedGlobals.empty() ? 0 : usedGlobals.back() + 1;
            if (localSlotBase + globalSlotCount > 4096)
            {
                return nullptr;
            }

            // ---------------- 原生代码生成 ----------------
            X64Assembler assembler;
            assembler.Reserve(regionLength * 24 + 128);

            std::vector<Float64> constantPool;
            constantPool.reserve(8);
            constantPool.push_back(0.0);
            constantPool.push_back(1.0);
            {
                const UInt64 signBits = 0x8000000000000000ULL;
                Float64 signMask = 0.0;
                std::memcpy(&signMask, &signBits, sizeof(signMask));
                constantPool.push_back(signMask);
            }
            auto internConstant = [&](Float64 value) -> Int32
            {
                UInt64 bits = 0;
                std::memcpy(&bits, &value, sizeof(bits));
                for (SizeType i = 0; i < constantPool.size(); ++i)
                {
                    UInt64 existingBits = 0;
                    std::memcpy(&existingBits, &constantPool[i], sizeof(existingBits));
                    if (existingBits == bits)
                    {
                        return static_cast<Int32>(i);
                    }
                }
                constantPool.push_back(value);
                return static_cast<Int32>(constantPool.size() - 1);
            };
            std::vector<Int32> chunkConstantMap(chunk.Constants.Count(), -1);
            auto mapChunkConstant = [&](Int32 chunkIndex) -> Int32
            {
                if (chunkIndex < 0 ||
                    static_cast<SizeType>(chunkIndex) >= chunk.Constants.Count())
                {
                    return -1;
                }
                if (chunkConstantMap[static_cast<SizeType>(chunkIndex)] < 0)
                {
                    const ScriptValue& value = chunk.Constants[static_cast<SizeType>(chunkIndex)];
                    if (value.Type() != ScriptType::Number)
                    {
                        return -1;
                    }
                    chunkConstantMap[static_cast<SizeType>(chunkIndex)] =
                        internConstant(value.AsNumber());
                }
                return chunkConstantMap[static_cast<SizeType>(chunkIndex)];
            };

            SizeType maxStackDepth = 0;
            for (const std::vector<UInt8>& state : states)
            {
                if (state.size() > maxStackDepth)
                {
                    maxStackDepth = state.size();
                }
            }
            const SizeType frameSize = ((maxStackDepth * 8 + 15) / 16) * 16;
            const X64Register argRegister = X64Abi::ArgumentRegister(0);

            std::vector<SizeType> ipLabels(regionLength);
            for (SizeType i = 0; i < regionLength; ++i)
            {
                ipLabels[i] = assembler.CreateLabel();
            }
            const SizeType epilogueLabel = assembler.CreateLabel();
            const SizeType yieldLabel = assembler.CreateLabel();

            // 序言：R10 = 槽数组，R11 = 常量池，R8 = 步数上限阈值，R9 = 已执行步数。
            assembler.Mov(X64Register::R10, X64Memory::At(argRegister, 0));
            assembler.Mov(X64Register::R11, X64Memory::At(argRegister, 8));
            assembler.Mov(X64Register::R8, X64Memory::At(argRegister, 32));
            assembler.Xor(X64Register::R9, X64Register::R9);
            if (frameSize > 0)
            {
                assembler.SubImm(X64Register::Rsp, static_cast<Int64>(frameSize));
            }

            auto loadSlot = [&](X64XmmRegister xmm, Int32 slot)
            {
                assembler.Movsd(xmm, X64Memory::At(X64Register::R10,
                                                   static_cast<Int32>(slot * 8)));
            };
            auto storeSlot = [&](Int32 slot, X64XmmRegister xmm)
            {
                assembler.Movsd(X64Memory::At(X64Register::R10,
                                              static_cast<Int32>(slot * 8)),
                                xmm);
            };
            auto loadConstant = [&](X64XmmRegister xmm, Int32 index)
            {
                assembler.Movsd(xmm, X64Memory::At(X64Register::R11,
                                                   static_cast<Int32>(index * 8)));
            };
            auto loadStack = [&](X64XmmRegister xmm, Int32 depth)
            {
                assembler.Movsd(xmm, X64Memory::At(X64Register::Rsp,
                                                   static_cast<Int32>(depth * 8)));
            };
            auto storeStack = [&](Int32 depth, X64XmmRegister xmm)
            {
                assembler.Movsd(X64Memory::At(X64Register::Rsp,
                                              static_cast<Int32>(depth * 8)),
                                xmm);
            };
            auto emitExit = [&](Int64 targetIp)
            {
                assembler.MovImm(X64Register::Rax, targetIp);
                assembler.Mov(X64Memory::At(argRegister, 16), X64Register::Rax);
                assembler.Jump(epilogueLabel);
            };
            auto emitBranchTo = [&](Int32 targetIp)
            {
                if (targetIp >= static_cast<Int32>(headerIp) &&
                    targetIp <= static_cast<Int32>(backEdgeIp))
                {
                    if (static_cast<SizeType>(targetIp) == headerIp)
                    {
                        // 回边预算检查：R9 > StepLimit 时让出给解释器精确记账。
                        assembler.Cmp(X64Register::R9, X64Register::R8);
                        assembler.JumpIf(X64Condition::Above, yieldLabel);
                    }
                    assembler.Jump(ipLabels[static_cast<SizeType>(targetIp) - headerIp]);
                }
                else
                {
                    emitExit(static_cast<Int64>(static_cast<SizeType>(targetIp)));
                }
            };
            auto emitCompareBranch = [&](UInt32 kind, X64XmmRegister left,
                                         X64XmmRegister right, SizeType trueLabel,
                                         SizeType falseLabel)
            {
                switch (kind)
                {
                case 0:  // <
                    assembler.Ucomisd(right, left);
                    assembler.JumpIf(X64Condition::Above, trueLabel);
                    assembler.Jump(falseLabel);
                    break;
                case 1:  // <=
                    assembler.Ucomisd(right, left);
                    assembler.JumpIf(X64Condition::AboveOrEqual, trueLabel);
                    assembler.Jump(falseLabel);
                    break;
                case 2:  // >
                    assembler.Ucomisd(left, right);
                    assembler.JumpIf(X64Condition::Above, trueLabel);
                    assembler.Jump(falseLabel);
                    break;
                case 3:  // >=
                    assembler.Ucomisd(left, right);
                    assembler.JumpIf(X64Condition::AboveOrEqual, trueLabel);
                    assembler.Jump(falseLabel);
                    break;
                case 4:
                case 6:  // == / ===
                    assembler.Ucomisd(left, right);
                    assembler.JumpIf(X64Condition::Parity, falseLabel);
                    assembler.JumpIf(X64Condition::Equal, trueLabel);
                    assembler.Jump(falseLabel);
                    break;
                case 5:
                case 7:  // != / !==
                    assembler.Ucomisd(left, right);
                    assembler.JumpIf(X64Condition::Parity, trueLabel);
                    assembler.JumpIf(X64Condition::NotEqual, trueLabel);
                    assembler.Jump(falseLabel);
                    break;
                default:
                    assembler.Jump(falseLabel);
                    break;
                }
            };
            auto emitCompareBool = [&](UInt32 kind, X64XmmRegister left,
                                       X64XmmRegister right, Int32 outputDepth)
            {
                loadConstant(X64XmmRegister::Xmm2, 0);
                storeStack(outputDepth, X64XmmRegister::Xmm2);
                const SizeType trueLabel = assembler.CreateLabel();
                const SizeType endLabel = assembler.CreateLabel();
                emitCompareBranch(kind, left, right, trueLabel, endLabel);
                (void)assembler.BindLabel(trueLabel);
                loadConstant(X64XmmRegister::Xmm2, 1);
                storeStack(outputDepth, X64XmmRegister::Xmm2);
                (void)assembler.BindLabel(endLabel);
            };
            auto compareKindOf = [](OpCode op) -> UInt32
            {
                switch (op)
                {
                case OpCode::Less: return 0;
                case OpCode::LessEqual: return 1;
                case OpCode::Greater: return 2;
                case OpCode::GreaterEqual: return 3;
                case OpCode::Equal: return 4;
                case OpCode::NotEqual: return 5;
                case OpCode::StrictEqual: return 6;
                default: return 7;
                }
            };

            for (SizeType i = 0; i < regionLength; ++i)
            {
                const SizeType ip = headerIp + i;
                const Instruction& in = chunk.Code[ip];
                const Int32 depth = static_cast<Int32>(states[i].size());
                (void)assembler.BindLabel(ipLabels[i]);
                assembler.AddImm(X64Register::R9, 1);  // 插装：每条指令记一步
                switch (in.Op)
                {
                case OpCode::Constant:
                {
                    const Int32 index = mapChunkConstant(in.A);
                    if (index < 0)
                    {
                        return nullptr;
                    }
                    loadConstant(X64XmmRegister::Xmm0, index);
                    storeStack(depth, X64XmmRegister::Xmm0);
                    break;
                }
                case OpCode::True:
                case OpCode::False:
                    loadConstant(X64XmmRegister::Xmm0, in.Op == OpCode::True ? 1 : 0);
                    storeStack(depth, X64XmmRegister::Xmm0);
                    break;
                case OpCode::Dup:
                    loadStack(X64XmmRegister::Xmm0, depth - 1);
                    storeStack(depth, X64XmmRegister::Xmm0);
                    break;
                case OpCode::Pop:
                    break;
                case OpCode::GetLocal:
                    loadSlot(X64XmmRegister::Xmm0, in.A);
                    storeStack(depth, X64XmmRegister::Xmm0);
                    break;
                case OpCode::GetGlobal:
                    loadSlot(X64XmmRegister::Xmm0, localSlotBase + in.A);
                    storeStack(depth, X64XmmRegister::Xmm0);
                    break;
                case OpCode::SetLocal:
                case OpCode::SetLocalDiscard:
                    loadStack(X64XmmRegister::Xmm0, depth - 1);
                    storeSlot(in.A, X64XmmRegister::Xmm0);
                    break;
                case OpCode::SetGlobal:
                case OpCode::SetGlobalDiscard:
                    loadStack(X64XmmRegister::Xmm0, depth - 1);
                    storeSlot(localSlotBase + in.A, X64XmmRegister::Xmm0);
                    break;
                case OpCode::IncLocal:
                {
                    const Int32 deltaIndex = internConstant(static_cast<Float64>(in.B));
                    loadSlot(X64XmmRegister::Xmm0, in.A);
                    loadConstant(X64XmmRegister::Xmm1, deltaIndex);
                    assembler.Addsd(X64XmmRegister::Xmm0, X64XmmRegister::Xmm1);
                    storeSlot(in.A, X64XmmRegister::Xmm0);
                    break;
                }
                case OpCode::AddLocalLocal:
                case OpCode::SubLocalLocal:
                case OpCode::MulLocalLocal:
                {
                    const UInt32 packed = static_cast<UInt32>(in.B);
                    const Int32 lhs = static_cast<Int32>((packed >> 16) & 0xFFFFu);
                    const Int32 rhs = static_cast<Int32>(packed & 0xFFFFu);
                    loadSlot(X64XmmRegister::Xmm0, lhs);
                    loadSlot(X64XmmRegister::Xmm1, rhs);
                    if (in.Op == OpCode::AddLocalLocal)
                    {
                        assembler.Addsd(X64XmmRegister::Xmm0, X64XmmRegister::Xmm1);
                    }
                    else if (in.Op == OpCode::SubLocalLocal)
                    {
                        assembler.Subsd(X64XmmRegister::Xmm0, X64XmmRegister::Xmm1);
                    }
                    else
                    {
                        assembler.Mulsd(X64XmmRegister::Xmm0, X64XmmRegister::Xmm1);
                    }
                    storeSlot(in.A, X64XmmRegister::Xmm0);
                    break;
                }
                case OpCode::CompareLocalConst:
                {
                    const UInt32 packed = static_cast<UInt32>(in.B);
                    const Int32 constantIndex = mapChunkConstant(static_cast<Int32>(packed >> 4));
                    if (constantIndex < 0)
                    {
                        return nullptr;
                    }
                    loadSlot(X64XmmRegister::Xmm0, in.A);
                    loadConstant(X64XmmRegister::Xmm1, constantIndex);
                    emitCompareBool(packed & 0xFu, X64XmmRegister::Xmm0,
                                    X64XmmRegister::Xmm1, depth);
                    break;
                }
                case OpCode::Add:
                case OpCode::Sub:
                case OpCode::Mul:
                case OpCode::Div:
                {
                    loadStack(X64XmmRegister::Xmm0, depth - 2);
                    loadStack(X64XmmRegister::Xmm1, depth - 1);
                    if (in.Op == OpCode::Add)
                    {
                        assembler.Addsd(X64XmmRegister::Xmm0, X64XmmRegister::Xmm1);
                    }
                    else if (in.Op == OpCode::Sub)
                    {
                        assembler.Subsd(X64XmmRegister::Xmm0, X64XmmRegister::Xmm1);
                    }
                    else if (in.Op == OpCode::Mul)
                    {
                        assembler.Mulsd(X64XmmRegister::Xmm0, X64XmmRegister::Xmm1);
                    }
                    else
                    {
                        assembler.Divsd(X64XmmRegister::Xmm0, X64XmmRegister::Xmm1);
                    }
                    storeStack(depth - 2, X64XmmRegister::Xmm0);
                    break;
                }
                case OpCode::Neg:
                    loadStack(X64XmmRegister::Xmm0, depth - 1);
                    loadConstant(X64XmmRegister::Xmm1, 2);  // 符号位掩码
                    assembler.Xorpd(X64XmmRegister::Xmm0, X64XmmRegister::Xmm1);
                    storeStack(depth - 1, X64XmmRegister::Xmm0);
                    break;
                case OpCode::Less:
                case OpCode::LessEqual:
                case OpCode::Greater:
                case OpCode::GreaterEqual:
                case OpCode::Equal:
                case OpCode::NotEqual:
                case OpCode::StrictEqual:
                case OpCode::StrictNotEqual:
                    loadStack(X64XmmRegister::Xmm0, depth - 2);
                    loadStack(X64XmmRegister::Xmm1, depth - 1);
                    emitCompareBool(compareKindOf(in.Op), X64XmmRegister::Xmm0,
                                    X64XmmRegister::Xmm1, depth - 2);
                    break;
                case OpCode::Jump:
                    emitBranchTo(in.A);
                    break;
                case OpCode::JumpIfFalse:
                case OpCode::JumpIfFalseKeep:
                {
                    loadStack(X64XmmRegister::Xmm0, depth - 1);
                    loadConstant(X64XmmRegister::Xmm1, 0);
                    assembler.Ucomisd(X64XmmRegister::Xmm0, X64XmmRegister::Xmm1);
                    const SizeType skipLabel = assembler.CreateLabel();
                    assembler.JumpIf(X64Condition::NotEqual, skipLabel);
                    emitBranchTo(in.A);
                    (void)assembler.BindLabel(skipLabel);
                    break;
                }
                case OpCode::JumpIfTrueKeep:
                {
                    loadStack(X64XmmRegister::Xmm0, depth - 1);
                    loadConstant(X64XmmRegister::Xmm1, 0);
                    assembler.Ucomisd(X64XmmRegister::Xmm0, X64XmmRegister::Xmm1);
                    const SizeType skipLabel = assembler.CreateLabel();
                    assembler.JumpIf(X64Condition::Equal, skipLabel);
                    emitBranchTo(in.A);
                    (void)assembler.BindLabel(skipLabel);
                    break;
                }
                default:
                    return nullptr;
                }
            }
            emitExit(static_cast<Int64>(backEdgeIp + 1));

            (void)assembler.BindLabel(yieldLabel);
            assembler.MovImm(X64Register::Rax, -1);
            assembler.Mov(X64Memory::At(argRegister, 16), X64Register::Rax);

            (void)assembler.BindLabel(epilogueLabel);
            assembler.Mov(X64Memory::At(argRegister, 24), X64Register::R9);
            if (frameSize > 0)
            {
                assembler.AddImm(X64Register::Rsp, static_cast<Int64>(frameSize));
            }
            assembler.Ret();

            if (assembler.Failed() || assembler.HasUnboundLabels())
            {
                return nullptr;
            }
            JitCode code = JitCode::FromAssembler(assembler);
            if (!code.IsValid())
            {
                return nullptr;
            }
            ScriptJitLoopFunction function = code.Entry<ScriptJitLoopFunction>();
            if (function == nullptr)
            {
                return nullptr;
            }

            auto block = std::make_unique<ScriptJitBlock>();
            block->Function = function;
            block->Code = std::move(code);
            block->Constants = std::move(constantPool);
            block->LocalSlots = std::move(usedLocals);
            block->GlobalSlots = std::move(usedGlobals);
            block->LocalSlotBase = localSlotBase;
            block->GlobalSlotCount = globalSlotCount;
            block->HeaderIp = headerIp;
            block->BackEdgeIp = backEdgeIp;
            block->RegionLength = regionLength;
            block->Region.reserve(regionLength);
            for (SizeType i = 0; i < regionLength; ++i)
            {
                block->Region.push_back(chunk.Code[headerIp + i]);
            }
            for (SizeType index = 0; index < chunkConstantMap.size(); ++index)
            {
                if (chunkConstantMap[index] < 0)
                {
                    continue;
                }
                const Float64 number =
                    chunk.Constants[index].AsNumber();
                UInt64 bits = 0;
                std::memcpy(&bits, &number, sizeof(bits));
                block->ConstantLiterals.emplace_back(static_cast<Int32>(index), bits);
            }
            return block;
        }
    };

    /// <summary>
    /// 优化模式的循环代码缓存与统计：按「字节码区域 + 引用常量」校验复用，
    /// 不持有模块指针，模块销毁后缓存项仍可安全失效匹配。
    /// </summary>
    class ScriptJitCache final
    {
    public:
        /// <summary>构造空缓存（默认热点阈值 256、最多 4 次 deopt）。</summary>
        ScriptJitCache() = default;

        /// <summary>禁止拷贝构造。</summary>
        ScriptJitCache(const ScriptJitCache&) = delete;

        /// <summary>禁止拷贝赋值。</summary>
        ScriptJitCache& operator=(const ScriptJitCache&) = delete;

        /// <summary>移动构造。</summary>
        ScriptJitCache(ScriptJitCache&&) noexcept = default;

        /// <summary>移动赋值。</summary>
        ScriptJitCache& operator=(ScriptJitCache&&) noexcept = default;

        /// <summary>设置回边命中多少次后触发循环编译。</summary>
        /// <param name="threshold">阈值，0 按 1 处理。</param>
        void SetHotThreshold(UInt32 threshold) noexcept
        {
            hotThreshold_ = threshold == 0 ? 1u : threshold;
        }

        /// <summary>当前热点阈值。</summary>
        /// <returns>阈值。</returns>
        [[nodiscard]] UInt32 HotThreshold() const noexcept
        {
            return hotThreshold_;
        }

        /// <summary>设置入口类型守卫连续失败多少次后禁用该循环的 JIT。</summary>
        /// <param name="count">上限，0 表示首次失败即禁用。</param>
        void SetMaxDeopts(UInt32 count) noexcept
        {
            maxDeopts_ = count;
        }

        /// <summary>当前 deopt 上限。</summary>
        /// <returns>次数上限。</returns>
        [[nodiscard]] UInt32 MaxDeopts() const noexcept
        {
            return maxDeopts_;
        }

        /// <summary>清空缓存代码与统计。</summary>
        void Clear() noexcept
        {
            blocks_.clear();
            statistics_ = ScriptJitStatistics{};
        }

        /// <summary>只清零统计，保留已缓存代码。</summary>
        void ResetStatistics() noexcept
        {
            statistics_ = ScriptJitStatistics{};
        }

        /// <summary>读取统计。</summary>
        /// <returns>统计引用。</returns>
        [[nodiscard]] const ScriptJitStatistics& Statistics() const noexcept
        {
            return statistics_;
        }

        /// <summary>按字节码区域查找已编译循环。</summary>
        /// <param name="chunk">字节码块。</param>
        /// <param name="headerIp">循环头 IP。</param>
        /// <param name="backEdgeIp">回边 IP。</param>
        /// <returns>结构一致的已编译代码块；没有则返回 nullptr。</returns>
        [[nodiscard]] const ScriptJitBlock* Find(const ScriptChunk& chunk, SizeType headerIp,
                                                 SizeType backEdgeIp) const noexcept
        {
            for (const std::unique_ptr<ScriptJitBlock>& block : blocks_)
            {
                if (block->HeaderIp == headerIp && block->BackEdgeIp == backEdgeIp &&
                    Matches(*block, chunk))
                {
                    return block.get();
                }
            }
            return nullptr;
        }

        /// <summary>查找或编译一个循环区域（编译成功会写入缓存并更新统计）。</summary>
        /// <param name="chunk">字节码块。</param>
        /// <param name="headerIp">循环头 IP。</param>
        /// <param name="backEdgeIp">回边 IP。</param>
        /// <returns>编译结果；不支持时返回 nullptr。</returns>
        [[nodiscard]] const ScriptJitBlock* FindOrCompile(const ScriptChunk& chunk,
                                                          SizeType headerIp,
                                                          SizeType backEdgeIp) noexcept
        {
            if (const ScriptJitBlock* found = Find(chunk, headerIp, backEdgeIp))
            {
                return found;
            }
            std::unique_ptr<ScriptJitBlock> compiled =
                ScriptJitCompiler::Compile(chunk, headerIp, backEdgeIp);
            if (!compiled)
            {
                return nullptr;
            }
            statistics_.CompiledLoops++;
            statistics_.CompiledBytes += compiled->Code.Size();
            blocks_.push_back(std::move(compiled));
            return blocks_.back().get();
        }

    private:
        friend class VirtualMachine;

        /// <summary>检查缓存块与当前字节码结构、引用常量是否一致。</summary>
        /// <param name="block">缓存块。</param>
        /// <param name="chunk">当前字节码块。</param>
        /// <returns>一致时为 true。</returns>
        [[nodiscard]] static bool Matches(const ScriptJitBlock& block,
                                          const ScriptChunk& chunk) noexcept
        {
            if (block.Region.size() != block.RegionLength ||
                chunk.Code.size() <= block.BackEdgeIp ||
                block.HeaderIp + block.RegionLength != block.BackEdgeIp + 1)
            {
                return false;
            }
            for (SizeType i = 0; i < block.RegionLength; ++i)
            {
                const Instruction& live = chunk.Code[block.HeaderIp + i];
                const Instruction& cached = block.Region[i];
                if (live.Op != cached.Op || live.A != cached.A || live.B != cached.B)
                {
                    return false;
                }
            }
            for (const std::pair<Int32, UInt64>& literal : block.ConstantLiterals)
            {
                if (literal.first < 0 ||
                    static_cast<SizeType>(literal.first) >= chunk.Constants.Count())
                {
                    return false;
                }
                const ScriptValue& value = chunk.Constants[static_cast<SizeType>(literal.first)];
                if (value.Type() != ScriptType::Number)
                {
                    return false;
                }
                UInt64 bits = 0;
                const Float64 number = value.AsNumber();
                std::memcpy(&bits, &number, sizeof(bits));
                if (bits != literal.second)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>已编译循环代码块（持有可执行内存）。</summary>
        std::vector<std::unique_ptr<ScriptJitBlock>> blocks_;
        /// <summary>运行统计。</summary>
        ScriptJitStatistics statistics_;
        /// <summary>热点编译阈值。</summary>
        UInt32 hotThreshold_ = 256;
        /// <summary>入口守卫失败上限。</summary>
        UInt32 maxDeopts_ = 4;
    };
}  // namespace ASL::Scripting
