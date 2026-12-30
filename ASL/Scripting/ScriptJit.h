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
        /// <summary>其中使用 AVX2/VEX 路径编译的循环数量。</summary>
        UInt64 Avx2CompiledLoops = 0;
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
        /// <summary>该循环是否使用 AVX2/VEX 指令路径生成（否则为 SSE2 路径）。</summary>
        bool UsesAvx2 = false;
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

        /// <summary>当前进程是否检测到 AVX2（决定生成 VEX 还是 SSE2 指令路径）。</summary>
        /// <returns>支持 AVX2 时为 true。</returns>
        [[nodiscard]] static bool Avx2Available() noexcept
        {
            return ASL::Detail::RuntimeHasAvx2();
        }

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
                 lastInstruction.Op == OpCode::JumpIfTrueKeep ||
                 lastInstruction.Op == OpCode::IncLocalJump ||
                 lastInstruction.Op == OpCode::AddLocalConstJump ||
                 lastInstruction.Op == OpCode::AddGlobalConstJump) &&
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
                case OpCode::AddLocalConst:
                    if (!recordLocal(in.A) || in.B < 0 ||
                        static_cast<SizeType>(in.B) >= chunk.Constants.Count() ||
                        chunk.Constants[static_cast<SizeType>(in.B)].Type() != ScriptType::Number)
                    {
                        return nullptr;
                    }
                    break;
                case OpCode::AddGlobalLocal:
                    if (!recordGlobal(in.A) || !recordLocal(in.B))
                    {
                        return nullptr;
                    }
                    break;
                case OpCode::AddGlobalGlobal:
                    if (!recordGlobal(in.A) || !recordGlobal(in.B))
                    {
                        return nullptr;
                    }
                    break;
                case OpCode::AddGlobalConst:
                    if (!recordGlobal(in.A) || in.B < 0 ||
                        static_cast<SizeType>(in.B) >= chunk.Constants.Count() ||
                        chunk.Constants[static_cast<SizeType>(in.B)].Type() != ScriptType::Number)
                    {
                        return nullptr;
                    }
                    break;
                case OpCode::CalcLocalConst:
                {
                    const OpCode arithmetic = static_cast<OpCode>(in.C);
                    const bool validArithmetic = arithmetic == OpCode::Add ||
                        arithmetic == OpCode::Sub || arithmetic == OpCode::Mul ||
                        arithmetic == OpCode::Div;
                    if (!recordLocal(in.A) || !validArithmetic || in.B < 0 ||
                        static_cast<SizeType>(in.B) >= chunk.Constants.Count() ||
                        chunk.Constants[static_cast<SizeType>(in.B)].Type() != ScriptType::Number)
                    {
                        return nullptr;
                    }
                    stackState.push_back(ValueNumber);
                    break;
                }
                case OpCode::Dup2:
                {
                    if (stackState.size() < 2) { return nullptr; }
                    const UInt8 second = stackState[stackState.size() - 1];
                    const UInt8 first = stackState[stackState.size() - 2];
                    stackState.push_back(first);
                    stackState.push_back(second);
                    break;
                }
                case OpCode::AddLocalConstJump:
                    if (!stackState.empty() || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size() ||
                        !recordLocal(in.B) || in.C < 0 ||
                        static_cast<SizeType>(in.C) >= chunk.Constants.Count() ||
                        chunk.Constants[static_cast<SizeType>(in.C)].Type() != ScriptType::Number)
                    {
                        return nullptr;
                    }
                    {
                        const std::vector<UInt8> emptyState;
                        if (!pushState(static_cast<SizeType>(in.A), emptyState))
                        {
                            return nullptr;
                        }
                    }
                    continue;
                case OpCode::AddGlobalConstJump:
                    if (!stackState.empty() || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size() ||
                        !recordGlobal(in.B) || in.C < 0 ||
                        static_cast<SizeType>(in.C) >= chunk.Constants.Count() ||
                        chunk.Constants[static_cast<SizeType>(in.C)].Type() != ScriptType::Number)
                    {
                        return nullptr;
                    }
                    {
                        const std::vector<UInt8> emptyState;
                        if (!pushState(static_cast<SizeType>(in.A), emptyState))
                        {
                            return nullptr;
                        }
                    }
                    continue;
                case OpCode::AddIndexConst:
                case OpCode::CallGlobalZero:
                case OpCode::CallLocalZero:
                case OpCode::IndexUpdateAdd:
                    return nullptr;
                case OpCode::CalcLocalLocal:
                {
                    const OpCode arithmetic = static_cast<OpCode>(in.C);
                    const bool validArithmetic = arithmetic == OpCode::Add ||
                        arithmetic == OpCode::Sub || arithmetic == OpCode::Mul ||
                        arithmetic == OpCode::Div;
                    if (!recordLocal(in.A) || !recordLocal(in.B) || !validArithmetic)
                    {
                        return nullptr;
                    }
                    stackState.push_back(ValueNumber);
                    break;
                }
                case OpCode::LocalBinaryStore:
                case OpCode::GlobalBinaryStore:
                {
                    const OpCode arithmetic = static_cast<OpCode>(in.B);
                    const bool validArithmetic = arithmetic == OpCode::Add ||
                        arithmetic == OpCode::Sub || arithmetic == OpCode::Mul ||
                        arithmetic == OpCode::Div;
                    if (!validArithmetic || stackState.size() < 2 ||
                        stackState[stackState.size() - 2] != ValueNumber ||
                        stackState[stackState.size() - 1] != ValueNumber)
                    {
                        return nullptr;
                    }
                    if (in.Op == OpCode::LocalBinaryStore)
                    {
                        if (!recordLocal(in.A)) { return nullptr; }
                    }
                    else if (!recordGlobal(in.A))
                    {
                        return nullptr;
                    }
                    stackState.pop_back();
                    stackState.pop_back();
                    break;
                }
                case OpCode::JumpIfLocalCompareFalse:
                case OpCode::JumpIfGlobalCompareFalse:
                {
                    if (!stackState.empty() || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size() || in.C < 0 ||
                        static_cast<SizeType>(static_cast<UInt32>(in.C) >> 4) >=
                            chunk.Constants.Count() ||
                        (static_cast<UInt32>(in.C) & 0xFu) > 7u)
                    {
                        return nullptr;
                    }
                    if (in.Op == OpCode::JumpIfLocalCompareFalse)
                    {
                        if (!recordLocal(in.B)) { return nullptr; }
                    }
                    else if (!recordGlobal(in.B))
                    {
                        return nullptr;
                    }
                    const SizeType constantIndex =
                        static_cast<SizeType>(static_cast<UInt32>(in.C) >> 4);
                    if (chunk.Constants[constantIndex].Type() != ScriptType::Number)
                    {
                        return nullptr;
                    }
                    const std::vector<UInt8> emptyState;
                    if (!pushState(static_cast<SizeType>(in.A), emptyState))
                    {
                        return nullptr;
                    }
                    if (ip != backEdgeIp && !pushState(ip + 1, emptyState))
                    {
                        return nullptr;
                    }
                    continue;
                }
                case OpCode::JumpIfCompareFalse:
                {
                    if (stackState.size() != 2 || stackState[0] != ValueNumber ||
                        stackState[1] != ValueNumber || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size())
                    {
                        return nullptr;
                    }
                    const OpCode compare = static_cast<OpCode>(in.B);
                    const bool validCompare =
                        compare == OpCode::Less || compare == OpCode::LessEqual ||
                        compare == OpCode::Greater || compare == OpCode::GreaterEqual ||
                        compare == OpCode::Equal || compare == OpCode::NotEqual ||
                        compare == OpCode::StrictEqual || compare == OpCode::StrictNotEqual;
                    if (!validCompare) { return nullptr; }
                    const std::vector<UInt8> emptyState;
                    if (!pushState(static_cast<SizeType>(in.A), emptyState))
                    {
                        return nullptr;
                    }
                    if (ip != backEdgeIp && !pushState(ip + 1, emptyState))
                    {
                        return nullptr;
                    }
                    continue;
                }
                case OpCode::IncLocalJump:
                    if (!stackState.empty() || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size() ||
                        !recordLocal(in.B))
                    {
                        return nullptr;
                    }
                    {
                        const std::vector<UInt8> emptyState;
                        if (!pushState(static_cast<SizeType>(in.A), emptyState))
                        {
                            return nullptr;
                        }
                    }
                    continue;
                case OpCode::Jump:
                    if (!stackState.empty() || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size())
                    {
                        return nullptr;
                    }
                    if (!pushState(static_cast<SizeType>(in.A), stackState))
                    {
                        return nullptr;
                    }
                    continue;
                case OpCode::JumpIfFalse:
                {
                    if (stackState.size() != 1 || stackState[0] != ValueBoolean ||
                        in.A < 0 || static_cast<SizeType>(in.A) > chunk.Code.size())
                    {
                        return nullptr;
                    }
                    const std::vector<UInt8> emptyState;
                    if (!pushState(static_cast<SizeType>(in.A), emptyState))
                    {
                        return nullptr;
                    }
                    if (ip != backEdgeIp && !pushState(ip + 1, emptyState))
                    {
                        return nullptr;
                    }
                    continue;
                }
                case OpCode::JumpIfFalseKeep:
                case OpCode::JumpIfTrueKeep:
                    return nullptr;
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

            // ---------------- 原生代码生成（寄存器虚拟栈 + AVX2 / SSE2 双路径） ----------------
            const bool useAvx2 = ASL::Detail::RuntimeHasAvx2();
            X64Assembler assembler;
            assembler.Reserve(regionLength * 20 + 128);

            // 常量池：0=0.0，1=1.0，2=符号位掩码（-0.0；后随 padding 供 128 位内存操作），
            // 之后是循环引用的数值常量。
            std::vector<Float64> constantPool;
            constantPool.reserve(16);
            constantPool.push_back(0.0);
            constantPool.push_back(1.0);
            {
                const UInt64 signBits = 0x8000000000000000ULL;
                Float64 signMask = 0.0;
                std::memcpy(&signMask, &signBits, sizeof(signMask));
                constantPool.push_back(signMask);
            }
            constantPool.push_back(0.0);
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

            const Int32 totalSlots = localSlotBase + globalSlotCount;
            // 统计槽访问频度，最多把 3 个最热槽固定到 XMM3..XMM5；其余槽保持内存位置。
            std::vector<Int32> slotScore(static_cast<SizeType>(totalSlots), 0);
            auto addScore = [&](Int32 slot, Int32 weight)
            {
                if (slot >= 0 && slot < totalSlots)
                {
                    slotScore[static_cast<SizeType>(slot)] += weight;
                }
            };
            for (SizeType i = 0; i < regionLength; ++i)
            {
                const Instruction& in = chunk.Code[headerIp + i];
                switch (in.Op)
                {
                case OpCode::GetLocal:
                case OpCode::SetLocal:
                case OpCode::SetLocalDiscard:
                case OpCode::CompareLocalConst:
                    addScore(in.A, 2);
                    break;
                case OpCode::IncLocal:
                    addScore(in.A, 3);
                    break;
                case OpCode::IncLocalJump:
                case OpCode::AddLocalConstJump:
                    addScore(in.B, 3);
                    break;
                case OpCode::AddGlobalConstJump:
                    addScore(localSlotBase + in.B, 3);
                    break;
                case OpCode::CalcLocalConst:
                case OpCode::CalcLocalLocal:
                    addScore(in.A, 2);
                    if (in.Op == OpCode::CalcLocalLocal) { addScore(in.B, 1); }
                    break;
                case OpCode::LocalBinaryStore:
                    addScore(in.A, 3);
                    break;
                case OpCode::GlobalBinaryStore:
                    addScore(localSlotBase + in.A, 3);
                    break;
                case OpCode::AddLocalConst:
                    addScore(in.A, 3);
                    break;
                case OpCode::AddGlobalLocal:
                    addScore(localSlotBase + in.A, 3);
                    addScore(in.B, 1);
                    break;
                case OpCode::AddGlobalGlobal:
                    addScore(localSlotBase + in.A, 3);
                    addScore(localSlotBase + in.B, 1);
                    break;
                case OpCode::AddGlobalConst:
                    addScore(localSlotBase + in.A, 3);
                    break;
                case OpCode::JumpIfLocalCompareFalse:
                    addScore(in.B, 2);
                    break;
                case OpCode::JumpIfGlobalCompareFalse:
                    addScore(localSlotBase + in.B, 2);
                    break;
                case OpCode::AddLocalLocal:
                case OpCode::SubLocalLocal:
                case OpCode::MulLocalLocal:
                {
                    const UInt32 packed = static_cast<UInt32>(in.B);
                    addScore(in.A, 3);
                    addScore(static_cast<Int32>((packed >> 16) & 0xFFFFu), 1);
                    addScore(static_cast<Int32>(packed & 0xFFFFu), 1);
                    break;
                }
                case OpCode::GetGlobal:
                case OpCode::SetGlobal:
                case OpCode::SetGlobalDiscard:
                    addScore(localSlotBase + in.A, 2);
                    break;
                default:
                    break;
                }
            }
            std::vector<Int32> slotOrder;
            for (Int32 slot = 0; slot < totalSlots; ++slot)
            {
                if (slotScore[static_cast<SizeType>(slot)] > 0)
                {
                    slotOrder.push_back(slot);
                }
            }
            std::sort(slotOrder.begin(), slotOrder.end(),
                      [&](Int32 a, Int32 b)
                      { return slotScore[static_cast<SizeType>(a)] >
                               slotScore[static_cast<SizeType>(b)]; });
            std::vector<Int32> slotXmm(static_cast<SizeType>(totalSlots), -1);
            std::vector<Int32> registerSlots;
            bool reservedRegister[6] = {false, false, false, false, false, false};
            for (Int32 slot : slotOrder)
            {
                if (registerSlots.size() >= 3)
                {
                    break;
                }
                const Int32 xmmIndex = 5 - static_cast<Int32>(registerSlots.size());
                slotXmm[static_cast<SizeType>(slot)] = xmmIndex;
                reservedRegister[xmmIndex] = true;
                registerSlots.push_back(slot);
            }
            bool tempUsed[6] = {false, false, false, false, false, false};
            bool encodeFailed = false;
            auto XmmOf = [](Int32 index) noexcept
            { return static_cast<X64XmmRegister>(index); };
            auto acquireTemp = [&]() -> Int32
            {
                for (Int32 index = 0; index < 6; ++index)
                {
                    if (!reservedRegister[index] && !tempUsed[index])
                    {
                        tempUsed[index] = true;
                        return index;
                    }
                }
                encodeFailed = true;
                return 0;
            };
            auto releaseTemp = [&](Int32 index)
            {
                if (index >= 0 && index < 6 && !reservedRegister[index])
                {
                    tempUsed[index] = false;
                }
            };

            enum class LocKind : UInt8
            {
                SlotReg,
                SlotMem,
                Temp,
                ConstMem,
            };
            struct ValueLoc final
            {
                LocKind Kind = LocKind::Temp;
                Int32 Slot = 0;
                Int32 Reg = 0;
                Int32 ConstIndex = 0;
            };
            auto MakeSlotLoc = [&](Int32 slot) -> ValueLoc
            {
                const Int32 xmmIndex = slotXmm[static_cast<SizeType>(slot)];
                if (xmmIndex >= 0)
                {
                    return ValueLoc{LocKind::SlotReg, slot, xmmIndex, 0};
                }
                return ValueLoc{LocKind::SlotMem, slot, 0, 0};
            };
            auto MakeTempLoc = [](Int32 reg) -> ValueLoc
            { return ValueLoc{LocKind::Temp, 0, reg, 0}; };
            auto MakeConstLoc = [](Int32 index) -> ValueLoc
            { return ValueLoc{LocKind::ConstMem, 0, 0, index}; };
            auto LocMemory = [&](const ValueLoc& loc) -> X64Memory
            {
                if (loc.Kind == LocKind::SlotMem)
                {
                    return X64Memory::At(X64Register::R10, loc.Slot * 8);
                }
                return X64Memory::At(X64Register::R11, loc.ConstIndex * 8);
            };
            auto SlotMemory = [](Int32 slot) -> X64Memory
            { return X64Memory::At(X64Register::R10, slot * 8); };
            auto ConstantMemory = [](Int32 index) -> X64Memory
            { return X64Memory::At(X64Register::R11, index * 8); };

            auto emitMoveReg = [&](Int32 destination, Int32 source)
            {
                if (destination == source)
                {
                    return;
                }
                if (useAvx2)
                {
                    assembler.Vmovapd(XmmOf(destination), XmmOf(source));
                }
                else
                {
                    assembler.Movsd(XmmOf(destination), XmmOf(source));
                }
            };
            auto emitLoadReg = [&](Int32 destination, const ValueLoc& loc)
            {
                if (loc.Kind == LocKind::Temp || loc.Kind == LocKind::SlotReg)
                {
                    emitMoveReg(destination, loc.Reg);
                    return;
                }
                if (useAvx2)
                {
                    assembler.Vmovsd(XmmOf(destination), LocMemory(loc));
                }
                else
                {
                    assembler.Movsd(XmmOf(destination), LocMemory(loc));
                }
            };
            auto emitLoadConstant = [&](Int32 destination, Int32 constantIndex)
            {
                if (useAvx2)
                {
                    assembler.Vmovsd(XmmOf(destination), ConstantMemory(constantIndex));
                }
                else
                {
                    assembler.Movsd(XmmOf(destination), ConstantMemory(constantIndex));
                }
            };
            auto releaseLoc = [&](const ValueLoc& loc)
            {
                if (loc.Kind == LocKind::Temp)
                {
                    releaseTemp(loc.Reg);
                }
            };
            std::vector<ValueLoc> vstack;
            auto materializeSlotRefs = [&](Int32 slot)
            {
                for (ValueLoc& loc : vstack)
                {
                    if ((loc.Kind == LocKind::SlotReg || loc.Kind == LocKind::SlotMem) &&
                        loc.Slot == slot)
                    {
                        const Int32 temp = acquireTemp();
                        if (encodeFailed)
                        {
                            return;
                        }
                        emitLoadReg(temp, loc);
                        loc = MakeTempLoc(temp);
                    }
                }
            };
            auto emitStoreSlotValue = [&](Int32 slot, const ValueLoc& value)
            {
                const bool sameSlotLoc =
                    (value.Kind == LocKind::SlotReg || value.Kind == LocKind::SlotMem) &&
                    value.Slot == slot;
                if (sameSlotLoc)
                {
                    return;
                }
                const Int32 slotReg = slotXmm[static_cast<SizeType>(slot)];
                const X64Memory slotMem = SlotMemory(slot);
                if (slotReg >= 0)
                {
                    if (value.Kind == LocKind::SlotReg || value.Kind == LocKind::Temp)
                    {
                        emitMoveReg(slotReg, value.Reg);
                    }
                    else if (useAvx2)
                    {
                        assembler.Vmovsd(XmmOf(slotReg), LocMemory(value));
                    }
                    else
                    {
                        assembler.Movsd(XmmOf(slotReg), LocMemory(value));
                    }
                    return;
                }
                if (value.Kind == LocKind::SlotReg || value.Kind == LocKind::Temp)
                {
                    if (useAvx2)
                    {
                        assembler.Vmovsd(slotMem, XmmOf(value.Reg));
                    }
                    else
                    {
                        assembler.Movsd(slotMem, XmmOf(value.Reg));
                    }
                    return;
                }
                const Int32 temp = acquireTemp();
                if (encodeFailed)
                {
                    return;
                }
                emitLoadReg(temp, value);
                if (useAvx2)
                {
                    assembler.Vmovsd(slotMem, XmmOf(temp));
                }
                else
                {
                    assembler.Movsd(slotMem, XmmOf(temp));
                }
                releaseTemp(temp);
            };

            auto emitArithmetic = [&](OpCode op, ValueLoc lhs, ValueLoc rhs) -> ValueLoc
            {
                Int32 lhsReg = 0;
                bool lhsOwnedTemp = false;
                if (lhs.Kind == LocKind::Temp || lhs.Kind == LocKind::SlotReg)
                {
                    lhsReg = lhs.Reg;
                    lhsOwnedTemp = (lhs.Kind == LocKind::Temp);
                }
                else
                {
                    lhsReg = acquireTemp();
                    if (encodeFailed)
                    {
                        return MakeTempLoc(0);
                    }
                    emitLoadReg(lhsReg, lhs);
                    lhsOwnedTemp = true;
                }
                Int32 dest = 0;
                bool transferredRhsTemp = false;
                if (lhsOwnedTemp)
                {
                    dest = lhsReg;
                }
                else if (useAvx2 && rhs.Kind == LocKind::Temp)
                {
                    dest = rhs.Reg;
                    transferredRhsTemp = true;
                }
                else
                {
                    dest = acquireTemp();
                    if (encodeFailed)
                    {
                        return MakeTempLoc(0);
                    }
                    if (!useAvx2)
                    {
                        emitMoveReg(dest, lhsReg);
                        lhsReg = dest;
                    }
                }
                const bool rhsIsMemory =
                    rhs.Kind == LocKind::SlotMem || rhs.Kind == LocKind::ConstMem;
                switch (op)
                {
                case OpCode::Add:
                    if (useAvx2)
                    {
                        if (rhsIsMemory)
                        {
                            assembler.Vaddsd(XmmOf(dest), XmmOf(lhsReg), LocMemory(rhs));
                        }
                        else
                        {
                            assembler.Vaddsd(XmmOf(dest), XmmOf(lhsReg), XmmOf(rhs.Reg));
                        }
                    }
                    else if (rhsIsMemory)
                    {
                        assembler.Addsd(XmmOf(dest), LocMemory(rhs));
                    }
                    else
                    {
                        assembler.Addsd(XmmOf(dest), XmmOf(rhs.Reg));
                    }
                    break;
                case OpCode::Sub:
                    if (useAvx2)
                    {
                        if (rhsIsMemory)
                        {
                            assembler.Vsubsd(XmmOf(dest), XmmOf(lhsReg), LocMemory(rhs));
                        }
                        else
                        {
                            assembler.Vsubsd(XmmOf(dest), XmmOf(lhsReg), XmmOf(rhs.Reg));
                        }
                    }
                    else if (rhsIsMemory)
                    {
                        assembler.Subsd(XmmOf(dest), LocMemory(rhs));
                    }
                    else
                    {
                        assembler.Subsd(XmmOf(dest), XmmOf(rhs.Reg));
                    }
                    break;
                case OpCode::Mul:
                    if (useAvx2)
                    {
                        if (rhsIsMemory)
                        {
                            assembler.Vmulsd(XmmOf(dest), XmmOf(lhsReg), LocMemory(rhs));
                        }
                        else
                        {
                            assembler.Vmulsd(XmmOf(dest), XmmOf(lhsReg), XmmOf(rhs.Reg));
                        }
                    }
                    else if (rhsIsMemory)
                    {
                        assembler.Mulsd(XmmOf(dest), LocMemory(rhs));
                    }
                    else
                    {
                        assembler.Mulsd(XmmOf(dest), XmmOf(rhs.Reg));
                    }
                    break;
                default:
                    if (useAvx2)
                    {
                        if (rhsIsMemory)
                        {
                            assembler.Vdivsd(XmmOf(dest), XmmOf(lhsReg), LocMemory(rhs));
                        }
                        else
                        {
                            assembler.Vdivsd(XmmOf(dest), XmmOf(lhsReg), XmmOf(rhs.Reg));
                        }
                    }
                    else if (rhsIsMemory)
                    {
                        assembler.Divsd(XmmOf(dest), LocMemory(rhs));
                    }
                    else
                    {
                        assembler.Divsd(XmmOf(dest), XmmOf(rhs.Reg));
                    }
                    break;
                }
                if (rhs.Kind == LocKind::Temp && !transferredRhsTemp)
                {
                    releaseTemp(rhs.Reg);
                }
                return MakeTempLoc(dest);
            };

            auto emitUnaryNeg = [&](ValueLoc value) -> ValueLoc
            {
                Int32 dest = 0;
                if (value.Kind == LocKind::Temp)
                {
                    dest = value.Reg;
                }
                else
                {
                    dest = acquireTemp();
                    if (encodeFailed)
                    {
                        return MakeTempLoc(0);
                    }
                    emitLoadReg(dest, value);
                }
                const X64Memory maskMemory = ConstantMemory(2);
                if (useAvx2)
                {
                    assembler.Vxorpd(XmmOf(dest), XmmOf(dest), maskMemory);
                }
                else
                {
                    assembler.Xorpd(XmmOf(dest), maskMemory);
                }
                return MakeTempLoc(dest);
            };

            auto emitConditionalJump = [&](UInt32 kind, ValueLoc lhs, ValueLoc rhs,
                                           bool jumpWhenTrue, SizeType targetLabel)
            {
                Int32 leftReg = 0;
                Int32 acquired = -1;
                if (lhs.Kind == LocKind::Temp || lhs.Kind == LocKind::SlotReg)
                {
                    leftReg = lhs.Reg;
                }
                else
                {
                    acquired = acquireTemp();
                    if (encodeFailed)
                    {
                        return;
                    }
                    leftReg = acquired;
                    emitLoadReg(acquired, lhs);
                }
                const bool rhsIsMemory =
                    rhs.Kind == LocKind::SlotMem || rhs.Kind == LocKind::ConstMem;
                if (useAvx2)
                {
                    if (rhsIsMemory)
                    {
                        assembler.Vucomisd(XmmOf(leftReg), LocMemory(rhs));
                    }
                    else
                    {
                        assembler.Vucomisd(XmmOf(leftReg), XmmOf(rhs.Reg));
                    }
                }
                else if (rhsIsMemory)
                {
                    assembler.Ucomisd(XmmOf(leftReg), LocMemory(rhs));
                }
                else
                {
                    assembler.Ucomisd(XmmOf(leftReg), XmmOf(rhs.Reg));
                }
                auto jumpTarget = [&](X64Condition condition)
                { assembler.JumpIf(condition, targetLabel); };
                auto jumpIf = [&](X64Condition condition, SizeType label)
                { assembler.JumpIf(condition, label); };
                switch (kind)
                {
                case 0:  // <
                    if (jumpWhenTrue)
                    {
                        const SizeType skip = assembler.CreateLabel();
                        jumpIf(X64Condition::Parity, skip);
                        jumpTarget(X64Condition::Below);
                        (void)assembler.BindLabel(skip);
                    }
                    else
                    {
                        jumpTarget(X64Condition::Parity);
                        jumpTarget(X64Condition::AboveOrEqual);
                    }
                    break;
                case 1:  // <=
                    if (jumpWhenTrue)
                    {
                        const SizeType skip = assembler.CreateLabel();
                        jumpIf(X64Condition::Parity, skip);
                        jumpTarget(X64Condition::BelowOrEqual);
                        (void)assembler.BindLabel(skip);
                    }
                    else
                    {
                        jumpTarget(X64Condition::Parity);
                        jumpTarget(X64Condition::Above);
                    }
                    break;
                case 2:  // >
                    if (jumpWhenTrue)
                    {
                        jumpTarget(X64Condition::Above);
                    }
                    else
                    {
                        jumpTarget(X64Condition::Parity);
                        jumpTarget(X64Condition::BelowOrEqual);
                    }
                    break;
                case 3:  // >=
                    if (jumpWhenTrue)
                    {
                        jumpTarget(X64Condition::AboveOrEqual);
                    }
                    else
                    {
                        jumpTarget(X64Condition::Below);
                    }
                    break;
                case 4:
                case 6:  // == / ===
                    if (jumpWhenTrue)
                    {
                        const SizeType skip = assembler.CreateLabel();
                        jumpIf(X64Condition::Parity, skip);
                        jumpTarget(X64Condition::Equal);
                        (void)assembler.BindLabel(skip);
                    }
                    else
                    {
                        jumpTarget(X64Condition::Parity);
                        jumpTarget(X64Condition::NotEqual);
                    }
                    break;
                default:  // != / !==
                    if (jumpWhenTrue)
                    {
                        jumpTarget(X64Condition::Parity);
                        jumpTarget(X64Condition::NotEqual);
                    }
                    else
                    {
                        const SizeType skip = assembler.CreateLabel();
                        jumpIf(X64Condition::NotEqual, skip);
                        jumpIf(X64Condition::Parity, skip);
                        assembler.Jump(targetLabel);
                        (void)assembler.BindLabel(skip);
                    }
                    break;
                }
                if (acquired >= 0)
                {
                    releaseTemp(acquired);
                }
            };

            auto emitCompareResult = [&](UInt32 kind, ValueLoc lhs, ValueLoc rhs) -> ValueLoc
            {
                const Int32 dest = acquireTemp();
                if (encodeFailed)
                {
                    return MakeTempLoc(0);
                }
                emitLoadConstant(dest, 0);
                const SizeType trueLabel = assembler.CreateLabel();
                const SizeType endLabel = assembler.CreateLabel();
                emitConditionalJump(kind, lhs, rhs, true, trueLabel);
                assembler.Jump(endLabel);
                (void)assembler.BindLabel(trueLabel);
                emitLoadConstant(dest, 1);
                (void)assembler.BindLabel(endLabel);
                return MakeTempLoc(dest);
            };

            auto emitBoolJump = [&](ValueLoc condition, bool jumpWhenTrue, SizeType targetLabel)
            {
                Int32 reg = 0;
                Int32 acquired = -1;
                if (condition.Kind == LocKind::Temp || condition.Kind == LocKind::SlotReg)
                {
                    reg = condition.Reg;
                }
                else
                {
                    acquired = acquireTemp();
                    if (encodeFailed)
                    {
                        return;
                    }
                    reg = acquired;
                    emitLoadReg(acquired, condition);
                }
                if (useAvx2)
                {
                    assembler.Vucomisd(XmmOf(reg), ConstantMemory(0));
                }
                else
                {
                    assembler.Ucomisd(XmmOf(reg), ConstantMemory(0));
                }
                assembler.JumpIf(jumpWhenTrue ? X64Condition::NotEqual
                                              : X64Condition::Equal,
                                 targetLabel);
                if (acquired >= 0)
                {
                    releaseTemp(acquired);
                }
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
            auto isCompareOp = [](OpCode op) -> bool
            {
                switch (op)
                {
                case OpCode::Less:
                case OpCode::LessEqual:
                case OpCode::Greater:
                case OpCode::GreaterEqual:
                case OpCode::Equal:
                case OpCode::NotEqual:
                case OpCode::StrictEqual:
                case OpCode::StrictNotEqual:
                    return true;
                default:
                    return false;
                }
            };

            const X64Register argRegister = X64Abi::ArgumentRegister(0);
            std::vector<SizeType> ipLabels(regionLength);
            for (SizeType i = 0; i < regionLength; ++i)
            {
                ipLabels[i] = assembler.CreateLabel();
            }
            const SizeType epilogueLabel = assembler.CreateLabel();
            const SizeType yieldLabel = assembler.CreateLabel();
            const SizeType noLabel = static_cast<SizeType>(-1);
            SizeType headerLanderLabel = noLabel;
            std::vector<std::pair<Int64, SizeType>> exitStubs;
            auto exitStubLabel = [&](Int64 targetIp) -> SizeType
            {
                for (const std::pair<Int64, SizeType>& stub : exitStubs)
                {
                    if (stub.first == targetIp)
                    {
                        return stub.second;
                    }
                }
                const SizeType label = assembler.CreateLabel();
                exitStubs.emplace_back(targetIp, label);
                return label;
            };
            auto branchTargetLabel = [&](Int64 targetIp) -> SizeType
            {
                if (targetIp >= static_cast<Int64>(headerIp) &&
                    targetIp <= static_cast<Int64>(backEdgeIp))
                {
                    if (static_cast<SizeType>(targetIp) == headerIp)
                    {
                        if (headerLanderLabel == noLabel)
                        {
                            headerLanderLabel = assembler.CreateLabel();
                        }
                        return headerLanderLabel;
                    }
                    return ipLabels[static_cast<SizeType>(targetIp) - headerIp];
                }
                return exitStubLabel(targetIp);
            };

            // 序言：R10 = 槽数组，R11 = 常量池，R8 = 步数上限阈值，R9 = 已执行步数；
            // 已分配的槽寄存器从槽数组装载。
            assembler.Mov(X64Register::R10, X64Memory::At(argRegister, 0));
            assembler.Mov(X64Register::R11, X64Memory::At(argRegister, 8));
            assembler.Mov(X64Register::R8, X64Memory::At(argRegister, 32));
            assembler.Xor(X64Register::R9, X64Register::R9);
            for (Int32 slot : registerSlots)
            {
                const Int32 xmmIndex = slotXmm[static_cast<SizeType>(slot)];
                if (useAvx2)
                {
                    assembler.Vmovsd(XmmOf(xmmIndex), SlotMemory(slot));
                }
                else
                {
                    assembler.Movsd(XmmOf(xmmIndex), SlotMemory(slot));
                }
            }

            SizeType i = 0;
            while (i < regionLength)
            {
                const SizeType ip = headerIp + i;
                const Instruction& in = chunk.Code[ip];
                (void)assembler.BindLabel(ipLabels[i]);
                if (vstack.size() != states[i].size())
                {
                    return nullptr;
                }

                // ---- 融合：比较 + JumpIfFalse 直接条件分支，不物化布尔值 ----
                if (i + 1 < regionLength &&
                    chunk.Code[headerIp + i + 1].Op == OpCode::JumpIfFalse &&
                    (in.Op == OpCode::CompareLocalConst || isCompareOp(in.Op)))
                {
                    (void)assembler.BindLabel(ipLabels[i + 1]);
                    assembler.AddImm(X64Register::R9, 2);
                    const Instruction& branch = chunk.Code[headerIp + i + 1];
                    if (branch.A < 0 ||
                        static_cast<SizeType>(branch.A) > chunk.Code.size())
                    {
                        return nullptr;
                    }
                    const SizeType targetLabel =
                        branchTargetLabel(static_cast<Int64>(branch.A));
                    if (in.Op == OpCode::CompareLocalConst)
                    {
                        const UInt32 packed = static_cast<UInt32>(in.B);
                        const Int32 constantIndex =
                            mapChunkConstant(static_cast<Int32>(packed >> 4));
                        if (constantIndex < 0)
                        {
                            return nullptr;
                        }
                        emitConditionalJump(packed & 0xFu, MakeSlotLoc(in.A),
                                            MakeConstLoc(constantIndex), false, targetLabel);
                    }
                    else
                    {
                        if (vstack.size() < 2)
                        {
                            return nullptr;
                        }
                        const ValueLoc rhs = vstack.back();
                        vstack.pop_back();
                        const ValueLoc lhs = vstack.back();
                        vstack.pop_back();
                        emitConditionalJump(compareKindOf(in.Op), lhs, rhs, false,
                                            targetLabel);
                        releaseLoc(lhs);
                        releaseLoc(rhs);
                    }
                    if (encodeFailed || assembler.Failed())
                    {
                        return nullptr;
                    }
                    if (!vstack.empty())
                    {
                        return nullptr;
                    }
                    i += 2;
                    continue;
                }

                assembler.AddImm(X64Register::R9, 1);
                switch (in.Op)
                {
                case OpCode::Constant:
                {
                    const Int32 index = mapChunkConstant(in.A);
                    if (index < 0)
                    {
                        return nullptr;
                    }
                    vstack.push_back(MakeConstLoc(index));
                    break;
                }
                case OpCode::True:
                    vstack.push_back(MakeConstLoc(1));
                    break;
                case OpCode::False:
                    vstack.push_back(MakeConstLoc(0));
                    break;
                case OpCode::GetLocal:
                    vstack.push_back(MakeSlotLoc(in.A));
                    break;
                case OpCode::GetGlobal:
                    vstack.push_back(MakeSlotLoc(localSlotBase + in.A));
                    break;
                case OpCode::Dup:
                {
                    if (vstack.empty())
                    {
                        return nullptr;
                    }
                    const ValueLoc top = vstack.back();
                    if (top.Kind == LocKind::ConstMem)
                    {
                        vstack.push_back(top);
                    }
                    else
                    {
                        const Int32 temp = acquireTemp();
                        if (encodeFailed)
                        {
                            return nullptr;
                        }
                        emitLoadReg(temp, top);
                        vstack.push_back(MakeTempLoc(temp));
                    }
                    break;
                }
                case OpCode::Pop:
                {
                    if (vstack.empty())
                    {
                        return nullptr;
                    }
                    const ValueLoc top = vstack.back();
                    vstack.pop_back();
                    releaseLoc(top);
                    break;
                }
                case OpCode::SetLocal:
                case OpCode::SetLocalDiscard:
                case OpCode::SetGlobal:
                case OpCode::SetGlobalDiscard:
                {
                    const bool discard = in.Op == OpCode::SetLocalDiscard ||
                                         in.Op == OpCode::SetGlobalDiscard;
                    const bool global = in.Op == OpCode::SetGlobal ||
                                        in.Op == OpCode::SetGlobalDiscard;
                    const Int32 targetSlot = global ? localSlotBase + in.A : in.A;
                    if (targetSlot < 0 || targetSlot >= totalSlots || vstack.empty())
                    {
                        return nullptr;
                    }
                    const ValueLoc value = vstack.back();
                    const bool sameSlotRef =
                        (value.Kind == LocKind::SlotReg || value.Kind == LocKind::SlotMem) &&
                        value.Slot == targetSlot;
                    if (discard)
                    {
                        vstack.pop_back();
                    }
                    if (!sameSlotRef)
                    {
                        materializeSlotRefs(targetSlot);
                        if (encodeFailed)
                        {
                            return nullptr;
                        }
                        emitStoreSlotValue(targetSlot, value);
                    }
                    if (discard)
                    {
                        releaseLoc(value);
                    }
                    break;
                }
                case OpCode::IncLocal:
                {
                    if (in.A < 0 || in.A >= localSlotBase)
                    {
                        return nullptr;
                    }
                    const Int32 deltaIndex = internConstant(static_cast<Float64>(in.B));
                    materializeSlotRefs(in.A);
                    if (encodeFailed)
                    {
                        return nullptr;
                    }
                    const Int32 slotReg = slotXmm[static_cast<SizeType>(in.A)];
                    if (slotReg >= 0)
                    {
                        if (useAvx2)
                        {
                            assembler.Vaddsd(XmmOf(slotReg), XmmOf(slotReg),
                                             ConstantMemory(deltaIndex));
                        }
                        else
                        {
                            assembler.Addsd(XmmOf(slotReg), ConstantMemory(deltaIndex));
                        }
                    }
                    else
                    {
                        const Int32 temp = acquireTemp();
                        if (encodeFailed)
                        {
                            return nullptr;
                        }
                        if (useAvx2)
                        {
                            assembler.Vmovsd(XmmOf(temp), SlotMemory(in.A));
                        }
                        else
                        {
                            assembler.Movsd(XmmOf(temp), SlotMemory(in.A));
                        }
                        if (useAvx2)
                        {
                            assembler.Vaddsd(XmmOf(temp), XmmOf(temp),
                                             ConstantMemory(deltaIndex));
                        }
                        else
                        {
                            assembler.Addsd(XmmOf(temp), ConstantMemory(deltaIndex));
                        }
                        if (useAvx2)
                        {
                            assembler.Vmovsd(SlotMemory(in.A), XmmOf(temp));
                        }
                        else
                        {
                            assembler.Movsd(SlotMemory(in.A), XmmOf(temp));
                        }
                        releaseTemp(temp);
                    }
                    break;
                }
                case OpCode::AddLocalLocal:
                case OpCode::SubLocalLocal:
                case OpCode::MulLocalLocal:
                {
                    const UInt32 packed = static_cast<UInt32>(in.B);
                    const Int32 lhsSlot = static_cast<Int32>((packed >> 16) & 0xFFFFu);
                    const Int32 rhsSlot = static_cast<Int32>(packed & 0xFFFFu);
                    if (in.A < 0 || in.A >= localSlotBase || lhsSlot >= localSlotBase ||
                        rhsSlot >= localSlotBase)
                    {
                        return nullptr;
                    }
                    materializeSlotRefs(in.A);
                    if (encodeFailed)
                    {
                        return nullptr;
                    }
                    const OpCode arith = in.Op == OpCode::AddLocalLocal ? OpCode::Add
                                       : in.Op == OpCode::SubLocalLocal ? OpCode::Sub
                                                                        : OpCode::Mul;
                    const ValueLoc result =
                        emitArithmetic(arith, MakeSlotLoc(lhsSlot), MakeSlotLoc(rhsSlot));
                    emitStoreSlotValue(in.A, result);
                    releaseLoc(result);
                    break;
                }
                case OpCode::CompareLocalConst:
                {
                    const UInt32 packed = static_cast<UInt32>(in.B);
                    const Int32 constantIndex =
                        mapChunkConstant(static_cast<Int32>(packed >> 4));
                    if (constantIndex < 0)
                    {
                        return nullptr;
                    }
                    vstack.push_back(emitCompareResult(packed & 0xFu, MakeSlotLoc(in.A),
                                                        MakeConstLoc(constantIndex)));
                    break;
                }
                case OpCode::Add:
                case OpCode::Sub:
                case OpCode::Mul:
                case OpCode::Div:
                {
                    if (vstack.size() < 2)
                    {
                        return nullptr;
                    }
                    const ValueLoc rhs = vstack.back();
                    vstack.pop_back();
                    const ValueLoc lhs = vstack.back();
                    vstack.pop_back();
                    const ValueLoc result = emitArithmetic(in.Op, lhs, rhs);
                    vstack.push_back(result);
                    break;
                }
                case OpCode::Less:
                case OpCode::LessEqual:
                case OpCode::Greater:
                case OpCode::GreaterEqual:
                case OpCode::Equal:
                case OpCode::NotEqual:
                case OpCode::StrictEqual:
                case OpCode::StrictNotEqual:
                {
                    if (vstack.size() < 2)
                    {
                        return nullptr;
                    }
                    const ValueLoc rhs = vstack.back();
                    vstack.pop_back();
                    const ValueLoc lhs = vstack.back();
                    vstack.pop_back();
                    const ValueLoc result =
                        emitCompareResult(compareKindOf(in.Op), lhs, rhs);
                    releaseLoc(lhs);
                    releaseLoc(rhs);
                    vstack.push_back(result);
                    break;
                }
                case OpCode::Neg:
                {
                    if (vstack.empty())
                    {
                        return nullptr;
                    }
                    const ValueLoc value = vstack.back();
                    vstack.pop_back();
                    vstack.push_back(emitUnaryNeg(value));
                    break;
                }
                case OpCode::Jump:
                {
                    if (!vstack.empty() || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size())
                    {
                        return nullptr;
                    }
                    assembler.Jump(branchTargetLabel(static_cast<Int64>(in.A)));
                    break;
                }
                case OpCode::AddLocalConst:
                {
                    if (in.A < 0 || in.A >= localSlotBase) { return nullptr; }
                    const Int32 constantIndex = mapChunkConstant(in.B);
                    if (constantIndex < 0) { return nullptr; }
                    materializeSlotRefs(in.A);
                    if (encodeFailed) { return nullptr; }
                    const ValueLoc result =
                        emitArithmetic(OpCode::Add, MakeSlotLoc(in.A),
                                       MakeConstLoc(constantIndex));
                    emitStoreSlotValue(in.A, result);
                    releaseLoc(result);
                    break;
                }
                case OpCode::AddGlobalLocal:
                {
                    const Int32 targetSlot = localSlotBase + in.A;
                    if (in.A < 0 || in.B < 0 || in.B >= localSlotBase ||
                        targetSlot >= totalSlots)
                    {
                        return nullptr;
                    }
                    materializeSlotRefs(targetSlot);
                    if (encodeFailed) { return nullptr; }
                    const ValueLoc result =
                        emitArithmetic(OpCode::Add, MakeSlotLoc(targetSlot),
                                       MakeSlotLoc(in.B));
                    emitStoreSlotValue(targetSlot, result);
                    releaseLoc(result);
                    break;
                }
                case OpCode::AddGlobalGlobal:
                {
                    const Int32 targetSlot = localSlotBase + in.A;
                    const Int32 rhsSlot = localSlotBase + in.B;
                    if (in.A < 0 || in.B < 0 || targetSlot >= totalSlots ||
                        rhsSlot >= totalSlots)
                    {
                        return nullptr;
                    }
                    materializeSlotRefs(targetSlot);
                    if (encodeFailed) { return nullptr; }
                    const ValueLoc result =
                        emitArithmetic(OpCode::Add, MakeSlotLoc(targetSlot),
                                       MakeSlotLoc(rhsSlot));
                    emitStoreSlotValue(targetSlot, result);
                    releaseLoc(result);
                    break;
                }
                case OpCode::AddGlobalConst:
                {
                    const Int32 targetSlot = localSlotBase + in.A;
                    if (in.A < 0 || targetSlot >= totalSlots) { return nullptr; }
                    const Int32 constantIndex = mapChunkConstant(in.B);
                    if (constantIndex < 0) { return nullptr; }
                    materializeSlotRefs(targetSlot);
                    if (encodeFailed) { return nullptr; }
                    const ValueLoc result =
                        emitArithmetic(OpCode::Add, MakeSlotLoc(targetSlot),
                                       MakeConstLoc(constantIndex));
                    emitStoreSlotValue(targetSlot, result);
                    releaseLoc(result);
                    break;
                }
                case OpCode::JumpIfLocalCompareFalse:
                case OpCode::JumpIfGlobalCompareFalse:
                {
                    if (!vstack.empty() || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size())
                    {
                        return nullptr;
                    }
                    const Int32 slot = in.Op == OpCode::JumpIfLocalCompareFalse
                                           ? in.B : localSlotBase + in.B;
                    if (slot < 0 || slot >= totalSlots) { return nullptr; }
                    const UInt32 packed = static_cast<UInt32>(in.C);
                    const Int32 constantIndex =
                        mapChunkConstant(static_cast<Int32>(packed >> 4));
                    if (constantIndex < 0) { return nullptr; }
                    emitConditionalJump(packed & 0xFu, MakeSlotLoc(slot),
                                        MakeConstLoc(constantIndex), false,
                                        branchTargetLabel(static_cast<Int64>(in.A)));
                    break;
                }
                case OpCode::JumpIfCompareFalse:
                {
                    if (vstack.size() < 2 || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size())
                    {
                        return nullptr;
                    }
                    const OpCode compare = static_cast<OpCode>(in.B);
                    const ValueLoc rhs = vstack.back();
                    vstack.pop_back();
                    const ValueLoc lhs = vstack.back();
                    vstack.pop_back();
                    emitConditionalJump(compareKindOf(compare), lhs, rhs, false,
                                        branchTargetLabel(static_cast<Int64>(in.A)));
                    releaseLoc(lhs);
                    releaseLoc(rhs);
                    break;
                }
                case OpCode::IncLocalJump:
                {
                    if (!vstack.empty() || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size() ||
                        in.B < 0 || in.B >= localSlotBase)
                    {
                        return nullptr;
                    }
                    const Int32 deltaIndex = internConstant(static_cast<Float64>(in.C));
                    materializeSlotRefs(in.B);
                    if (encodeFailed) { return nullptr; }
                    const Int32 slotReg = slotXmm[static_cast<SizeType>(in.B)];
                    if (slotReg >= 0)
                    {
                        if (useAvx2)
                        {
                            assembler.Vaddsd(XmmOf(slotReg), XmmOf(slotReg),
                                             ConstantMemory(deltaIndex));
                        }
                        else
                        {
                            assembler.Addsd(XmmOf(slotReg), ConstantMemory(deltaIndex));
                        }
                    }
                    else
                    {
                        const Int32 temp = acquireTemp();
                        if (encodeFailed) { return nullptr; }
                        if (useAvx2)
                        {
                            assembler.Vmovsd(XmmOf(temp), SlotMemory(in.B));
                            assembler.Vaddsd(XmmOf(temp), XmmOf(temp),
                                             ConstantMemory(deltaIndex));
                            assembler.Vmovsd(SlotMemory(in.B), XmmOf(temp));
                        }
                        else
                        {
                            assembler.Movsd(XmmOf(temp), SlotMemory(in.B));
                            assembler.Addsd(XmmOf(temp), ConstantMemory(deltaIndex));
                            assembler.Movsd(SlotMemory(in.B), XmmOf(temp));
                        }
                        releaseTemp(temp);
                    }
                    assembler.Jump(branchTargetLabel(static_cast<Int64>(in.A)));
                    break;
                }
                case OpCode::JumpIfFalse:
                {
                    if (vstack.size() != 1 || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size())
                    {
                        return nullptr;
                    }
                    const ValueLoc condition = vstack.back();
                    vstack.pop_back();
                    emitBoolJump(condition, false,
                                 branchTargetLabel(static_cast<Int64>(in.A)));
                    releaseLoc(condition);
                    break;
                }
                case OpCode::CalcLocalConst:
                {
                    if (in.A < 0 || in.A >= localSlotBase) { return nullptr; }
                    const Int32 constantIndex = mapChunkConstant(in.B);
                    if (constantIndex < 0) { return nullptr; }
                    const OpCode arithmetic = static_cast<OpCode>(in.C);
                    if (arithmetic != OpCode::Add && arithmetic != OpCode::Sub &&
                        arithmetic != OpCode::Mul && arithmetic != OpCode::Div)
                    {
                        return nullptr;
                    }
                    const ValueLoc result =
                        emitArithmetic(arithmetic, MakeSlotLoc(in.A),
                                       MakeConstLoc(constantIndex));
                    vstack.push_back(result);
                    break;
                }
                case OpCode::Dup2:
                {
                    if (vstack.size() < 2) { return nullptr; }
                    const ValueLoc first = vstack[vstack.size() - 2];
                    const ValueLoc second = vstack[vstack.size() - 1];
                    auto duplicate = [&](const ValueLoc& loc) -> bool
                    {
                        if (loc.Kind == LocKind::ConstMem)
                        {
                            vstack.push_back(loc);
                            return true;
                        }
                        const Int32 temp = acquireTemp();
                        if (encodeFailed) { return false; }
                        emitLoadReg(temp, loc);
                        vstack.push_back(MakeTempLoc(temp));
                        return true;
                    };
                    if (!duplicate(first) || !duplicate(second)) { return nullptr; }
                    break;
                }
                case OpCode::CalcLocalLocal:
                {
                    if (in.A < 0 || in.A >= localSlotBase || in.B < 0 ||
                        in.B >= localSlotBase)
                    {
                        return nullptr;
                    }
                    const OpCode arithmetic = static_cast<OpCode>(in.C);
                    if (arithmetic != OpCode::Add && arithmetic != OpCode::Sub &&
                        arithmetic != OpCode::Mul && arithmetic != OpCode::Div)
                    {
                        return nullptr;
                    }
                    const ValueLoc result =
                        emitArithmetic(arithmetic, MakeSlotLoc(in.A), MakeSlotLoc(in.B));
                    vstack.push_back(result);
                    break;
                }
                case OpCode::LocalBinaryStore:
                case OpCode::GlobalBinaryStore:
                {
                    if (vstack.size() < 2)
                    {
                        return nullptr;
                    }
                    const OpCode arithmetic = static_cast<OpCode>(in.B);
                    if (arithmetic != OpCode::Add && arithmetic != OpCode::Sub &&
                        arithmetic != OpCode::Mul && arithmetic != OpCode::Div)
                    {
                        return nullptr;
                    }
                    const bool global = in.Op == OpCode::GlobalBinaryStore;
                    const Int32 targetSlot = global ? localSlotBase + in.A : in.A;
                    if (in.A < 0 || targetSlot < 0 || targetSlot >= totalSlots ||
                        (!global && in.A >= localSlotBase))
                    {
                        return nullptr;
                    }
                    const ValueLoc rhs = vstack.back();
                    vstack.pop_back();
                    const ValueLoc lhs = vstack.back();
                    vstack.pop_back();
                    const ValueLoc result = emitArithmetic(arithmetic, lhs, rhs);
                    materializeSlotRefs(targetSlot);
                    if (encodeFailed) { return nullptr; }
                    emitStoreSlotValue(targetSlot, result);
                    releaseLoc(result);
                    break;
                }
                case OpCode::AddLocalConstJump:
                case OpCode::AddGlobalConstJump:
                {
                    if (!vstack.empty() || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size())
                    {
                        return nullptr;
                    }
                    const bool global = in.Op == OpCode::AddGlobalConstJump;
                    const Int32 targetSlot = global ? localSlotBase + in.B : in.B;
                    if (in.B < 0 || targetSlot < 0 || targetSlot >= totalSlots ||
                        (!global && in.B >= localSlotBase))
                    {
                        return nullptr;
                    }
                    const Int32 constantIndex = mapChunkConstant(in.C);
                    if (constantIndex < 0) { return nullptr; }
                    materializeSlotRefs(targetSlot);
                    if (encodeFailed) { return nullptr; }
                    const ValueLoc result =
                        emitArithmetic(OpCode::Add, MakeSlotLoc(targetSlot),
                                       MakeConstLoc(constantIndex));
                    emitStoreSlotValue(targetSlot, result);
                    releaseLoc(result);
                    assembler.Jump(branchTargetLabel(static_cast<Int64>(in.A)));
                    break;
                }
                default:
                    return nullptr;
                }
                if (encodeFailed || assembler.Failed())
                {
                    return nullptr;
                }
                ++i;
            }

            // 区域末尾的自然落下（正常情况下是回边跳转后的不可达路径）。
            assembler.Jump(exitStubLabel(static_cast<Int64>(backEdgeIp + 1)));

            if (headerLanderLabel != noLabel)
            {
                (void)assembler.BindLabel(headerLanderLabel);
                assembler.Cmp(X64Register::R9, X64Register::R8);
                assembler.JumpIf(X64Condition::Above, yieldLabel);
                assembler.Jump(ipLabels[0]);
            }
            for (const std::pair<Int64, SizeType>& stub : exitStubs)
            {
                (void)assembler.BindLabel(stub.second);
                assembler.MovImm(X64Register::Rax, stub.first);
                assembler.Mov(X64Memory::At(argRegister, 16), X64Register::Rax);
                assembler.Jump(epilogueLabel);
            }
            (void)assembler.BindLabel(yieldLabel);
            assembler.MovImm(X64Register::Rax, -1);
            assembler.Mov(X64Memory::At(argRegister, 16), X64Register::Rax);

            (void)assembler.BindLabel(epilogueLabel);
            for (Int32 slot : registerSlots)
            {
                const Int32 xmmIndex = slotXmm[static_cast<SizeType>(slot)];
                if (useAvx2)
                {
                    assembler.Vmovsd(SlotMemory(slot), XmmOf(xmmIndex));
                }
                else
                {
                    assembler.Movsd(SlotMemory(slot), XmmOf(xmmIndex));
                }
            }
            assembler.Mov(X64Memory::At(argRegister, 24), X64Register::R9);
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
            block->UsesAvx2 = useAvx2;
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
            if (compiled->UsesAvx2)
            {
                statistics_.Avx2CompiledLoops++;
            }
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
                if (live.Op != cached.Op || live.A != cached.A ||
                    live.B != cached.B || live.C != cached.C)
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
