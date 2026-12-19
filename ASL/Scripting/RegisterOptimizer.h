#pragma once

// ============================================================================
//  ASL/Scripting/RegisterOptimizer.h
//  寄存器 VM 程序分析、窥孔优化与带地址反汇编格式化
//
//  分析（Analyze）
//  --------------------------------------------------------------------------
//  * 校验寄存器编号（< 32）与跳转目标范围（0..指令数，允许跳到末尾表示退出）；
//  * 从 0 号指令出发按控制流计算可达指令数与不可达指令数；
//  * 以跳转目标与跳转后继指令为界统计基本块数量与跳转指令数量。
//
//  优化（Optimize）
//  --------------------------------------------------------------------------
//  * 删除 Nop、自拷贝 Move rX, rX 与“跳转到下一条指令”的跳转（含条件跳转）；
//  * 无条件 Jump 链式跳转穿透（带循环保护，自环与环路保持原样）；
//  * 每轮删除后重映射所有跳转目标，迭代至不动点（上限 16 轮）。
//  * 全为语义保持变换；优化后可直接用 Format 输出再交给 RegisterMachine 汇编。
// ============================================================================

#include "RegisterMachine.h"

namespace ASL::Scripting
{
    /// <summary>寄存器程序分析与窥孔优化工具。</summary>
    class RegisterOptimizer final
    {
    public:
        /// <summary>优化前后的变换计数。</summary>
        struct Stats final
        {
            /// <summary>删除的 Nop 条数。</summary>
            SizeType RemovedNops = 0;
            /// <summary>删除的自拷贝 Move 条数。</summary>
            SizeType RemovedMoves = 0;
            /// <summary>删除的跳转到下一条指令的跳转条数。</summary>
            SizeType RemovedJumps = 0;
            /// <summary>发生目标重定向的 Jump 条数。</summary>
            SizeType ThreadedJumps = 0;
            /// <summary>执行的不动点迭代轮数（至少 1）。</summary>
            SizeType Passes = 0;

            /// <summary>是否没有发生任何变换。</summary>
            /// <returns>全部删除与穿透计数为 0 时返回 true。</returns>
            [[nodiscard]] bool Unchanged() const noexcept
            {
                return RemovedNops == 0 && RemovedMoves == 0 &&
                       RemovedJumps == 0 && ThreadedJumps == 0;
            }
        };

        /// <summary>寄存器程序静态分析结果。</summary>
        struct Analysis final
        {
            /// <summary>程序是否通过合法性校验。</summary>
            bool Valid = true;
            /// <summary>非法项错误消息。</summary>
            Collections::List<String> Errors;
            /// <summary>非致命提示（空程序、不可达指令等）。</summary>
            Collections::List<String> Warnings;
            /// <summary>指令总数。</summary>
            SizeType InstructionCount = 0;
            /// <summary>从入口可达的指令数。</summary>
            SizeType ReachableCount = 0;
            /// <summary>不可达指令数。</summary>
            SizeType UnreachableCount = 0;
            /// <summary>跳转类指令数（含条件跳转）。</summary>
            SizeType JumpCount = 0;
            /// <summary>基本块数量。</summary>
            SizeType BasicBlockCount = 0;
            /// <summary>使用到的最大寄存器编号；未使用任何寄存器时为 0。</summary>
            SizeType MaxRegister = 0;
        };

        /// <summary>静态分析寄存器程序。</summary>
        /// <param name="code">指令序列。</param>
        /// <returns>分析结果。</returns>
        [[nodiscard]] static Analysis Analyze(
            const Collections::List<RegisterInstruction>& code)
        {
            Analysis analysis;
            const SizeType count = code.Count();
            analysis.InstructionCount = count;
            if (count == 0)
            {
                analysis.Warnings.PushBack(String("empty program"));
                return analysis;
            }
            std::vector<UInt8> isLeader(count, 0);
            isLeader[0] = 1;
            for (SizeType i = 0; i < count; ++i)
            {
                const RegisterInstruction& instruction = code[i];
                const UInt8 highest = static_cast<UInt8>(
                    (std::max)((std::max)(instruction.Destination, instruction.SourceA),
                               instruction.SourceB));
                if (highest >= RegisterMachine::RegisterCount)
                {
                    analysis.Valid = false;
                    String message("register out of range at ");
                    AppendSize(message, i);
                    analysis.Errors.PushBack(std::move(message));
                }
                else if (instruction.Destination > analysis.MaxRegister ||
                         instruction.SourceA > analysis.MaxRegister ||
                         instruction.SourceB > analysis.MaxRegister)
                {
                    SizeType highestUsed = instruction.Destination;
                    if (instruction.SourceA > highestUsed) { highestUsed = instruction.SourceA; }
                    if (instruction.SourceB > highestUsed) { highestUsed = instruction.SourceB; }
                    if (highestUsed > analysis.MaxRegister)
                    {
                        analysis.MaxRegister = highestUsed;
                    }
                }
                if (!IsJump(instruction.Op)) { continue; }
                ++analysis.JumpCount;
                const Int64 target = instruction.Immediate;
                if (target < 0 || target > static_cast<Int64>(count))
                {
                    analysis.Valid = false;
                    String message("jump target out of range at ");
                    AppendSize(message, i);
                    analysis.Errors.PushBack(std::move(message));
                }
                else if (target < static_cast<Int64>(count))
                {
                    isLeader[static_cast<SizeType>(target)] = 1;
                }
                if (i + 1 < count) { isLeader[i + 1] = 1; }
            }
            for (SizeType i = 0; i < count; ++i)
            {
                if (isLeader[i] != 0) { ++analysis.BasicBlockCount; }
            }

            // 控制流可达性（在合法跳转范围内 BFS）。
            std::vector<UInt8> visited(count, 0);
            std::vector<SizeType> worklist;
            worklist.push_back(0);
            visited[0] = 1;
            while (!worklist.empty())
            {
                const SizeType index = worklist.back();
                worklist.pop_back();
                const RegisterInstruction& instruction = code[index];
                const bool jump = IsJump(instruction.Op);
                if (instruction.Op == RegisterOpcode::Halt) { continue; }
                if (jump && instruction.Immediate >= 0 &&
                    instruction.Immediate <= static_cast<Int64>(count))
                {
                    const SizeType target = static_cast<SizeType>(instruction.Immediate);
                    if (target < count && visited[target] == 0)
                    {
                        visited[target] = 1;
                        worklist.push_back(target);
                    }
                }
                if ((!jump || instruction.Op != RegisterOpcode::Jump) &&
                    index + 1 < count && visited[index + 1] == 0)
                {
                    visited[index + 1] = 1;
                    worklist.push_back(index + 1);
                }
            }
            for (SizeType i = 0; i < count; ++i)
            {
                if (visited[i] != 0) { ++analysis.ReachableCount; }
                else { ++analysis.UnreachableCount; }
            }
            if (analysis.UnreachableCount > 0)
            {
                String message("unreachable instructions: ");
                AppendSize(message, analysis.UnreachableCount);
                analysis.Warnings.PushBack(std::move(message));
            }
            return analysis;
        }

        /// <summary>对寄存器程序执行语义保持的窥孔优化。</summary>
        /// <param name="code">输入输出：指令序列，原地更新。</param>
        /// <returns>变换统计。</returns>
        static Stats Optimize(Collections::List<RegisterInstruction>& code)
        {
            Stats stats;
            for (SizeType pass = 0; pass < 16; ++pass)
            {
                ++stats.Passes;
                bool threaded = false;
                const SizeType count = code.Count();
                for (SizeType i = 0; i < count; ++i)
                {
                    RegisterInstruction& instruction = code[i];
                    if (instruction.Op != RegisterOpcode::Jump) { continue; }
                    const Int64 original = instruction.Immediate;
                    Int64 target = original;
                    SizeType hops = 0;
                    while (target >= 0 && target < static_cast<Int64>(count) &&
                           code[static_cast<SizeType>(target)].Op == RegisterOpcode::Jump &&
                           hops <= count)
                    {
                        const Int64 next = code[static_cast<SizeType>(target)].Immediate;
                        if (next == target) { break; }   // 自环：保持原样
                        if (next < 0 || next >= static_cast<Int64>(count)) { break; }
                        target = next;
                        ++hops;
                    }
                    if (target != original && hops > 0)
                    {
                        instruction.Immediate = target;
                        ++stats.ThreadedJumps;
                        threaded = true;
                    }
                }
                if (threaded) { continue; }   // 穿透后再进入下一轮做删除与重映射

                std::vector<UInt8> removed(count, 0);
                SizeType removedCount = 0;
                for (SizeType i = 0; i < count; ++i)
                {
                    const RegisterInstruction& instruction = code[i];
                    bool drop = false;
                    if (instruction.Op == RegisterOpcode::Nop)
                    {
                        drop = true;
                        ++stats.RemovedNops;
                    }
                    else if (instruction.Op == RegisterOpcode::Move &&
                             instruction.Destination == instruction.SourceA)
                    {
                        drop = true;
                        ++stats.RemovedMoves;
                    }
                    else if (IsJump(instruction.Op) &&
                             instruction.Immediate == static_cast<Int64>(i + 1))
                    {
                        drop = true;   // 跳转目标即下一条（含条件跳转）
                        ++stats.RemovedJumps;
                    }
                    if (drop)
                    {
                        removed[i] = 1;
                        ++removedCount;
                    }
                }
                if (removedCount == 0) { break; }
                std::vector<SizeType> map(count + 1, 0);
                SizeType kept = 0;
                for (SizeType i = 0; i < count; ++i)
                {
                    map[i] = kept;
                    if (removed[i] == 0) { ++kept; }
                }
                map[count] = kept;
                Collections::List<RegisterInstruction> next;
                for (SizeType i = 0; i < count; ++i)
                {
                    if (removed[i] != 0) { continue; }
                    RegisterInstruction instruction = code[i];
                    if (IsJump(instruction.Op))
                    {
                        const Int64 target = instruction.Immediate;
                        if (target >= 0 && target <= static_cast<Int64>(count))
                        {
                            instruction.Immediate =
                                static_cast<Int64>(map[static_cast<SizeType>(target)]);
                        }
                    }
                    next.PushBack(instruction);
                }
                code = std::move(next);
            }
            if (stats.Passes == 0) { stats.Passes = 1; }
            return stats;
        }

        /// <summary>格式化指令序列为汇编文本。</summary>
        /// <param name="code">指令序列。</param>
        /// <param name="addresses">是否在每行前输出 "序号: "。</param>
        /// <returns>每行一条指令的文本（末尾换行）。</returns>
        [[nodiscard]] static String Format(
            const Collections::List<RegisterInstruction>& code, bool addresses)
        {
            String text;
            for (SizeType i = 0; i < code.Count(); ++i)
            {
                const RegisterInstruction& instruction = code[i];
                if (addresses)
                {
                    AppendSize(text, i);
                    text.Append(String(": "));
                }
                text.Append(RegisterMachine::OpcodeName(instruction.Op));
                switch (instruction.Op)
                {
                case RegisterOpcode::LoadImm:
                    text.Append(String(" r"));
                    AppendSize(text, instruction.Destination);
                    text.Append(String(", "));
                    AppendSigned(text, instruction.Immediate);
                    break;
                case RegisterOpcode::Move:
                case RegisterOpcode::Neg:
                    text.Append(String(" r"));
                    AppendSize(text, instruction.Destination);
                    text.Append(String(", r"));
                    AppendSize(text, instruction.SourceA);
                    break;
                case RegisterOpcode::Add:
                case RegisterOpcode::Sub:
                case RegisterOpcode::Mul:
                case RegisterOpcode::Div:
                case RegisterOpcode::Mod:
                    text.Append(String(" r"));
                    AppendSize(text, instruction.Destination);
                    text.Append(String(", r"));
                    AppendSize(text, instruction.SourceA);
                    text.Append(String(", r"));
                    AppendSize(text, instruction.SourceB);
                    break;
                case RegisterOpcode::Load:
                    text.Append(String(" r"));
                    AppendSize(text, instruction.Destination);
                    text.Append(String(", r"));
                    AppendSize(text, instruction.SourceA);
                    text.Append(String(", "));
                    AppendSigned(text, instruction.Immediate);
                    break;
                case RegisterOpcode::Store:
                    text.Append(String(" r"));
                    AppendSize(text, instruction.Destination);
                    text.Append(String(", "));
                    AppendSigned(text, instruction.Immediate);
                    text.Append(String(", r"));
                    AppendSize(text, instruction.SourceB);
                    break;
                case RegisterOpcode::Jump:
                    text.PushBack(' ');
                    AppendSigned(text, instruction.Immediate);
                    break;
                case RegisterOpcode::JumpIfZero:
                case RegisterOpcode::JumpIfNotZero:
                    text.Append(String(" r"));
                    AppendSize(text, instruction.SourceA);
                    text.Append(String(", "));
                    AppendSigned(text, instruction.Immediate);
                    break;
                case RegisterOpcode::JumpIfLess:
                    text.Append(String(" r"));
                    AppendSize(text, instruction.SourceA);
                    text.Append(String(", r"));
                    AppendSize(text, instruction.SourceB);
                    text.Append(String(", "));
                    AppendSigned(text, instruction.Immediate);
                    break;
                default:
                    break;
                }
                text.PushBack('\n');
            }
            return text;
        }

    private:
        /// <summary>判断操作码是否为跳转类。</summary>
        /// <param name="op">操作码。</param>
        /// <returns>无条件或条件跳转返回 true。</returns>
        [[nodiscard]] static bool IsJump(RegisterOpcode op) noexcept
        {
            return op == RegisterOpcode::Jump || op == RegisterOpcode::JumpIfZero ||
                   op == RegisterOpcode::JumpIfNotZero || op == RegisterOpcode::JumpIfLess;
        }

        /// <summary>追加无符号十进制整数。</summary>
        /// <param name="output">目标文本。</param>
        /// <param name="value">数值。</param>
        static void AppendSize(String& output, SizeType value)
        {
            char buffer[24];
            int count = 0;
            SizeType current = value;
            do
            {
                buffer[count++] = static_cast<char>('0' + current % 10);
                current /= 10;
            } while (current > 0);
            while (count > 0) { output.PushBack(buffer[--count]); }
        }

        /// <summary>追加带符号十进制整数。</summary>
        /// <param name="output">目标文本。</param>
        /// <param name="value">数值。</param>
        static void AppendSigned(String& output, Int64 value)
        {
            if (value < 0)
            {
                output.PushBack('-');
                AppendSize(output, static_cast<SizeType>(-value));
            }
            else
            {
                AppendSize(output, static_cast<SizeType>(value));
            }
        }
    };
}  // namespace ASL::Scripting
