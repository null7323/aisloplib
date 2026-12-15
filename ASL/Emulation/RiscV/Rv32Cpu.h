#pragma once

// ============================================================================
//  ASL/Emulation/RiscV/Rv32Cpu.h
//  RV32IM 指令集解释器
//
//  覆盖范围
//  --------------------------------------------------------------------------
//  RV32I 基础整数指令集 + M 扩展（乘除取余）。不包含：
//    * C 扩展（压缩指令）—— 取指固定 4 字节对齐；
//    * A/F/D 扩展 —— 无原子与浮点；
//    * CSR / 特权级 / 中断 —— ECALL 与 EBREAK 作为停机陷阱交给宿主处理。
//
//  停机模型
//  --------------------------------------------------------------------------
//  `Run` 在以下情况返回陷阱，而不是抛异常：
//    * ECALL     —— a7（x17）里是宿主约定的调用号，Pc 停在 ECALL 本身；
//    * EBREAK    —— 断点；
//    * 非法指令  —— 未定义编码（含全 0 字）；
//    * 取指未对齐—— Pc 不是 4 的倍数（RISC-V 规范要求 IALIGN=32）；
//    * 步数上限  —— 防止死循环挂住宿主。
//  陷阱发生后寄存器与内存保持"该指令执行前"的状态，宿主可以修正 Pc 后
//  再次 `Run`，实现系统调用续跑。
//
//  性能设计
//  --------------------------------------------------------------------------
//  1. 寄存器堆、Pc、步数全是成员变量，指令循环里不传递任何参数对象；
//  2. 解码用一次 `switch (opcode)`，热点路径上不建表、不分配；
//  3. 访存直接走 `Rv32Memory` 的页表快路径（两次指针解引用 + memcpy）；
//  4. `Step` 与 `Run` 都不做异常，错误通过返回值 + 陷阱结构上报。
//
//  与 `Scripting/VirtualMachine` 的区别
//  --------------------------------------------------------------------------
//  后者是给 JavaScript/Lua 子集用的**栈式**字节码机，指令是库内部定义的
//  高层操作；本文件模拟的是**真实硬件指令集**，指令编码由 RISC-V 规范
//  固定，因此可以运行外部工具链产出的机器码，也适合做体系结构实验。
// ============================================================================

#include "../../Core/Types.h"
#include "Rv32Memory.h"

namespace ASL::Emulation::RiscV
{
    /// <summary>RV32 停机/陷阱原因。</summary>
    enum class Rv32TrapReason : UInt8
    {
        /// <summary>没有陷阱（尚未运行或仍在运行）。</summary>
        None = 0,
        /// <summary>执行了 ECALL。</summary>
        Ecall = 1,
        /// <summary>执行了 EBREAK。</summary>
        Breakpoint = 2,
        /// <summary>达到单次 Run 的步数上限。</summary>
        StepLimit = 3,
        /// <summary>遇到未定义指令编码。</summary>
        IllegalInstruction = 4,
        /// <summary>取指地址不是 4 的倍数。</summary>
        InstructionAddressMisaligned = 5
    };

    /// <summary>一次停机/陷阱的现场信息。</summary>
    struct Rv32Trap final
    {
        /// <summary>陷阱原因；None 表示未停机。</summary>
        Rv32TrapReason Reason = Rv32TrapReason::None;
        /// <summary>触发陷阱的指令地址（StepLimit 时为下一条待执行指令）。</summary>
        UInt32 Pc = 0;
        /// <summary>触发陷阱的指令字（仅非法指令有意义）。</summary>
        UInt32 Instruction = 0;
        /// <summary>ECALL 时 a7（x17）的值，供宿主分派系统调用。</summary>
        UInt32 EcallNumber = 0;
        /// <summary>本次 Run 实际执行的指令条数。</summary>
        UInt64 Steps = 0;
    };

    /// <summary>RV32IM 解释器。</summary>
    class Rv32Cpu final
    {
    public:
        /// <summary>整数寄存器个数（x0..x31）。</summary>
        static constexpr UInt32 RegisterCount = 32;
        /// <summary>零寄存器编号。</summary>
        static constexpr UInt32 ZeroRegister = 0;
        /// <summary>返回地址寄存器（ra）编号。</summary>
        static constexpr UInt32 ReturnAddressRegister = 1;
        /// <summary>栈指针寄存器（sp）编号。</summary>
        static constexpr UInt32 StackPointerRegister = 2;
        /// <summary>系统调用号寄存器（a7）编号。</summary>
        static constexpr UInt32 SyscallNumberRegister = 17;
        /// <summary>无步数上限。</summary>
        static constexpr UInt64 UnlimitedSteps = 0;

        /// <summary>绑定内存并构造 CPU（寄存器初值为 0，Pc 为 0）。</summary>
        /// <param name="memory">外部持有的内存模型，生命周期必须覆盖 CPU。</param>
        explicit Rv32Cpu(Rv32Memory& memory) noexcept : memory_(&memory) {}

        /// <summary>复位：清空全部寄存器、设置 Pc、步数归零。</summary>
        /// <param name="pc">新的程序计数器。</param>
        void Reset(UInt32 pc) noexcept
        {
            for (UInt32 i = 0; i < RegisterCount; ++i)
            {
                /// <summary>字段 <c>registers_</c>：保存所属类型的状态。</summary>
                registers_[i] = 0;
            }
            /// <summary>字段 <c>pc_</c>：保存所属类型的状态。</summary>
            pc_ = pc;
            /// <summary>字段 <c>steps_</c>：保存所属类型的状态。</summary>
            steps_ = 0;
        }

        /// <summary>只复位 Pc（保留寄存器与步数），用于从陷阱处续跑。</summary>
        /// <param name="pc">新的程序计数器。</param>
        void SetPc(UInt32 pc) noexcept { pc_ = pc; }

        /// <summary>当前程序计数器。</summary>
        [[nodiscard]] UInt32 Pc() const noexcept { return pc_; }

        /// <summary>自 Reset 以来执行的指令总数。</summary>
        [[nodiscard]] UInt64 Steps() const noexcept { return steps_; }

        /// <summary>读寄存器；x0 恒为 0，越界编号按 5 位截断。</summary>
        /// <param name="index">寄存器编号。</param>
        /// <returns>寄存器值。</returns>
        [[nodiscard]] UInt32 Reg(UInt32 index) const noexcept { return registers_[index & 31u]; }

        /// <summary>写寄存器；对 x0 的写入被忽略。</summary>
        /// <param name="index">寄存器编号。</param>
        /// <param name="value">要写入的值。</param>
        void SetReg(UInt32 index, UInt32 value) noexcept
        {
            const UInt32 target = index & 31u;
            if (target != ZeroRegister)
            {
                registers_[target] = value;
            }
        }

        /// <summary>绑定内存的引用。</summary>
        [[nodiscard]] Rv32Memory& Memory() noexcept { return *memory_; }
        /// <summary>绑定内存的只读引用。</summary>
        [[nodiscard]] const Rv32Memory& Memory() const noexcept { return *memory_; }

        /// <summary>执行一条指令。</summary>
        /// <param name="trap">输出：遇到陷阱时填写现场。</param>
        /// <returns>成功执行返回 true；遇到陷阱返回 false。</returns>
        [[nodiscard]] bool Step(Rv32Trap& trap) noexcept
        {
            trap = Rv32Trap{};
            if ((pc_ & 3u) != 0u)
            {
                trap.Reason = Rv32TrapReason::InstructionAddressMisaligned;
                trap.Pc = pc_;
                return false;
            }

            const UInt32 instruction = memory_->Read32(pc_);
            const UInt32 pc = pc_;
            const UInt32 opcode = instruction & 0x7Fu;
            const UInt32 rd = (instruction >> 7) & 0x1Fu;
            const UInt32 funct3 = (instruction >> 12) & 0x7u;
            const UInt32 rs1 = (instruction >> 15) & 0x1Fu;
            const UInt32 rs2 = (instruction >> 20) & 0x1Fu;
            const UInt32 funct7 = instruction >> 25u;

            UInt32 nextPc = pc + 4u;
            UInt32 result = 0;
            bool writeBack = false;

            switch (opcode)
            {
            case 0x37u:  // LUI
                result = instruction & 0xFFFFF000u;
                writeBack = true;
                break;

            case 0x17u:  // AUIPC
                result = pc + (instruction & 0xFFFFF000u);
                writeBack = true;
                break;

            case 0x6Fu:  // JAL
                result = pc + 4u;
                writeBack = true;
                nextPc = pc + ImmediateJ(instruction);
                break;

            case 0x67u:  // JALR
                if (funct3 != 0u)
                {
                    return Illegal(trap, pc, instruction);
                }
                result = pc + 4u;
                writeBack = true;
                nextPc = (registers_[rs1] + ImmediateI(instruction)) & ~1u;
                break;

            case 0x63u:  // BRANCH
                if (funct3 == 2u || funct3 == 3u)
                {
                    return Illegal(trap, pc, instruction);
                }
                if (BranchTaken(funct3, registers_[rs1], registers_[rs2]))
                {
                    nextPc = pc + ImmediateB(instruction);
                }
                break;

            case 0x03u:  // LOAD
            {
                if (funct3 > 5u || funct3 == 3u)
                {
                    return Illegal(trap, pc, instruction);
                }
                const UInt32 address = registers_[rs1] + ImmediateI(instruction);
                switch (funct3)
                {
                case 0u: result = SignExtend(memory_->Read8(address), 8u); break;
                case 1u: result = SignExtend(memory_->Read16(address), 16u); break;
                case 2u: result = memory_->Read32(address); break;
                case 4u: result = memory_->Read8(address); break;
                default: result = memory_->Read16(address); break;  // 5: LHU
                }
                writeBack = true;
                break;
            }

            case 0x23u:  // STORE
            {
                if (funct3 > 2u)
                {
                    return Illegal(trap, pc, instruction);
                }
                const UInt32 address = registers_[rs1] + ImmediateS(instruction);
                if (funct3 == 0u)
                {
                    memory_->Write8(address, static_cast<UInt8>(registers_[rs2] & 0xFFu));
                }
                else if (funct3 == 1u)
                {
                    memory_->Write16(address, static_cast<UInt16>(registers_[rs2] & 0xFFFFu));
                }
                else
                {
                    memory_->Write32(address, registers_[rs2]);
                }
                break;
            }

            case 0x13u:  // OP-IMM
            {
                const UInt32 immediate = ImmediateI(instruction);
                const UInt32 shift = rs2;
                switch (funct3)
                {
                case 0u: result = registers_[rs1] + immediate; break;
                case 1u:
                    if (funct7 != 0x00u)
                    {
                        return Illegal(trap, pc, instruction);
                    }
                    result = registers_[rs1] << shift;  // SLLI
                    break;
                case 2u: result = (static_cast<Int32>(registers_[rs1]) < static_cast<Int32>(immediate)) ? 1u : 0u; break;
                case 3u: result = (registers_[rs1] < immediate) ? 1u : 0u; break;
                case 4u: result = registers_[rs1] ^ immediate; break;
                case 5u:
                    if (funct7 != 0x00u && funct7 != 0x20u)
                    {
                        return Illegal(trap, pc, instruction);
                    }
                    result = (funct7 == 0x20u) ? ShiftRightArithmetic(registers_[rs1], shift)
                                               : (registers_[rs1] >> shift);
                    break;
                case 6u: result = registers_[rs1] | immediate; break;
                default:  // 7: ANDI
                    result = registers_[rs1] & immediate;
                    break;
                }
                writeBack = true;
                break;
            }

            case 0x33u:  // OP
            {
                const UInt32 left = registers_[rs1];
                const UInt32 right = registers_[rs2];
                const UInt32 shift = right & 0x1Fu;
                if (funct7 == 0x01u)
                {
                    switch (funct3)
                    {
                    case 0u: result = static_cast<UInt32>(static_cast<UInt64>(left) * static_cast<UInt64>(right)); break;
                    case 1u:
                        result = static_cast<UInt32>(static_cast<UInt64>(
                            static_cast<Int64>(static_cast<Int32>(left)) * static_cast<Int64>(static_cast<Int32>(right))) >> 32u);
                        break;
                    case 2u:
                        result = static_cast<UInt32>(static_cast<UInt64>(
                            static_cast<Int64>(static_cast<Int32>(left)) * static_cast<Int64>(right)) >> 32u);
                        break;
                    case 3u:
                        result = static_cast<UInt32>((static_cast<UInt64>(left) * static_cast<UInt64>(right)) >> 32u);
                        break;
                    case 4u: result = DivideSigned(left, right); break;
                    case 5u: result = (right == 0u) ? 0xFFFFFFFFu : (left / right); break;
                    case 6u: result = RemainderSigned(left, right); break;
                    default: result = (right == 0u) ? left : (left % right); break;
                    }
                }
                else if (funct7 == 0x00u)
                {
                    switch (funct3)
                    {
                    case 0u: result = left + right; break;
                    case 1u: result = left << shift; break;
                    case 2u: result = (static_cast<Int32>(left) < static_cast<Int32>(right)) ? 1u : 0u; break;
                    case 3u: result = (left < right) ? 1u : 0u; break;
                    case 4u: result = left ^ right; break;
                    case 5u: result = left >> shift; break;
                    case 6u: result = left | right; break;
                    default: result = left & right; break;
                    }
                }
                else if (funct7 == 0x20u)
                {
                    if (funct3 == 0u)
                    {
                        result = left - right;
                    }
                    else if (funct3 == 5u)
                    {
                        result = ShiftRightArithmetic(left, shift);
                    }
                    else
                    {
                        return Illegal(trap, pc, instruction);
                    }
                }
                else
                {
                    return Illegal(trap, pc, instruction);
                }
                writeBack = true;
                break;
            }

            case 0x0Fu:  // FENCE / FENCE.I：单线程模拟器里是空操作
                if (funct3 > 1u)
                {
                    return Illegal(trap, pc, instruction);
                }
                break;

            case 0x73u:  // SYSTEM
                if (instruction == 0x00000073u)
                {
                    trap.Reason = Rv32TrapReason::Ecall;
                    trap.Pc = pc;
                    trap.EcallNumber = registers_[SyscallNumberRegister];
                    return false;
                }
                if (instruction == 0x00100073u)
                {
                    trap.Reason = Rv32TrapReason::Breakpoint;
                    trap.Pc = pc;
                    return false;
                }
                return Illegal(trap, pc, instruction);

            default:
                return Illegal(trap, pc, instruction);
            }

            if (writeBack && rd != ZeroRegister)
            {
                registers_[rd] = result;
            }
            pc_ = nextPc;
            ++steps_;
            return true;
        }

        /// <summary>连续执行直到陷阱或步数耗尽。</summary>
        /// <param name="maxSteps">本次最多执行多少条指令；0 表示不设上限。</param>
        /// <returns>停机现场。</returns>
        [[nodiscard]] Rv32Trap Run(UInt64 maxSteps = UnlimitedSteps) noexcept
        {
            Rv32Trap trap;
            UInt64 executed = 0;
            while (true)
            {
                if (maxSteps != UnlimitedSteps && executed >= maxSteps)
                {
                    trap.Reason = Rv32TrapReason::StepLimit;
                    trap.Pc = pc_;
                    break;
                }
                if (!Step(trap))
                {
                    break;
                }
                ++executed;
            }
            trap.Steps = executed;
            return trap;
        }

    private:
        /// <summary>填写非法指令陷阱并返回 false。</summary>
        [[nodiscard]] static bool Illegal(Rv32Trap& trap, UInt32 pc, UInt32 instruction) noexcept
        {
            trap.Reason = Rv32TrapReason::IllegalInstruction;
            trap.Pc = pc;
            trap.Instruction = instruction;
            return false;
        }

        /// <summary>有符号算术右移（移位量 0..31，避免依赖有符号右移的实现细节）。</summary>
        [[nodiscard]] static UInt32 ShiftRightArithmetic(UInt32 value, UInt32 amount) noexcept
        {
            if (amount == 0u)
            {
                return value;
            }
            const UInt32 fill = ((value & 0x80000000u) != 0u) ? (~0u << (32u - amount)) : 0u;
            return (value >> amount) | fill;
        }

        /// <summary>RISC-V 有符号除法语义（除零 -1，溢出返回被除数）。</summary>
        [[nodiscard]] static UInt32 DivideSigned(UInt32 left, UInt32 right) noexcept
        {
            if (right == 0u)
            {
                return 0xFFFFFFFFu;
            }
            if (left == 0x80000000u && right == 0xFFFFFFFFu)
            {
                return 0x80000000u;
            }
            return static_cast<UInt32>(static_cast<Int32>(left) / static_cast<Int32>(right));
        }

        /// <summary>RISC-V 有符号取余语义（除零返回被除数，溢出返回 0）。</summary>
        [[nodiscard]] static UInt32 RemainderSigned(UInt32 left, UInt32 right) noexcept
        {
            if (right == 0u)
            {
                return left;
            }
            if (left == 0x80000000u && right == 0xFFFFFFFFu)
            {
                return 0u;
            }
            return static_cast<UInt32>(static_cast<Int32>(left) % static_cast<Int32>(right));
        }

        /// <summary>分支条件判定（funct3 编码）。</summary>
        [[nodiscard]] static bool BranchTaken(UInt32 funct3, UInt32 left, UInt32 right) noexcept
        {
            switch (funct3)
            {
            case 0u: return left == right;
            case 1u: return left != right;
            case 4u: return static_cast<Int32>(left) < static_cast<Int32>(right);
            case 5u: return static_cast<Int32>(left) >= static_cast<Int32>(right);
            case 6u: return left < right;
            case 7u: return left >= right;
            default: return false;
            }
        }

        /// <summary>无符号位段符号扩展（width 为原始位宽，1..31）。</summary>
        [[nodiscard]] static UInt32 SignExtend(UInt32 bits, UInt32 width) noexcept
        {
            const UInt32 signMask = 1u << (width - 1u);
            if ((bits & signMask) != 0u)
            {
                return bits | (~0u << width);
            }
            return bits & ((1u << width) - 1u);
        }

        /// <summary>I 型立即数（符号扩展 12 位）。</summary>
        [[nodiscard]] static UInt32 ImmediateI(UInt32 instruction) noexcept
        {
            return SignExtend((instruction >> 20) & 0xFFFu, 12u);
        }

        /// <summary>S 型立即数（符号扩展 12 位）。</summary>
        [[nodiscard]] static UInt32 ImmediateS(UInt32 instruction) noexcept
        {
            const UInt32 bits = ((instruction >> 25) << 5) | ((instruction >> 7) & 0x1Fu);
            return SignExtend(bits, 12u);
        }

        /// <summary>B 型立即数（符号扩展 13 位，最低位恒 0）。</summary>
        [[nodiscard]] static UInt32 ImmediateB(UInt32 instruction) noexcept
        {
            const UInt32 bits = (((instruction >> 31) & 0x1u) << 12) | (((instruction >> 7) & 0x1u) << 11) |
                                (((instruction >> 25) & 0x3Fu) << 5) | (((instruction >> 8) & 0xFu) << 1);
            return SignExtend(bits, 13u);
        }

        /// <summary>J 型立即数（符号扩展 21 位，最低位恒 0）。</summary>
        [[nodiscard]] static UInt32 ImmediateJ(UInt32 instruction) noexcept
        {
            const UInt32 bits = (((instruction >> 31) & 0x1u) << 20) | (((instruction >> 12) & 0xFFu) << 12) |
                                (((instruction >> 20) & 0x1u) << 11) | (((instruction >> 21) & 0x3FFu) << 1);
            return SignExtend(bits, 21u);
        }

        /// <summary>绑定的内存模型。</summary>
        Rv32Memory* memory_ = nullptr;
        /// <summary>整数寄存器堆（x0 恒为 0，写入被忽略）。</summary>
        UInt32 registers_[RegisterCount] = {};
        /// <summary>程序计数器。</summary>
        UInt32 pc_ = 0;
        /// <summary>自 Reset 以来执行的指令条数。</summary>
        UInt64 steps_ = 0;
    };
}  // namespace ASL::Emulation::RiscV
