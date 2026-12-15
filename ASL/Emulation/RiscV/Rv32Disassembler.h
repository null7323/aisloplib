#pragma once

// ============================================================================
//  ASL/Emulation/RiscV/Rv32Disassembler.h
//  RV32IM 指令反汇编器（32 位指令字 -> 结构化字段 + 助记符）
//
//  定位
//  --------------------------------------------------------------------------
//  `Rv32Cpu` 负责"执行"，本文件负责"解释"：给定一个指令字，回答
//  "这是什么指令、操作数是谁、立即数是多少"。调试器、跟踪器和代码生成器
//  都需要这层信息，但它不应该反过来依赖解释器的内部实现。
//
//  与 `Rv32Cpu` 的一致性不变量
//  --------------------------------------------------------------------------
//  两条路径使用**同一套合法性口径**：
//    * `Disassemble(word, ...)` 返回 false  <=>  CPU 执行该字必然报
//      `IllegalInstruction`；
//    * 返回 true 时，CPU 要么正常执行，要么以 ECALL/EBREAK 这类**非非法**
//      陷阱停机。
//  若两者出现分歧，调试器显示的程序清单就会与实际执行脱节，因此
//  `tests/Round148.inl` 对每个反汇编向量都额外跑一遍单步执行做交叉核对。
//
//  合法性口径（逐条对齐 `Rv32Cpu::Step`）
//  --------------------------------------------------------------------------
//    * 分支：funct3 = 2/3 非法；
//    * LOAD：funct3 = 3/6/7 非法；
//    * STORE：funct3 > 2 非法；
//    * OP-IMM：SLLI 要求 funct7 = 0；funct3 = 5 只接受 funct7 0（SRLI）或
//      0x20（SRAI）；其余立即数指令的 funct7 高位 CPU 不参与判定，这里同样
//      忽略，避免"反汇编说非法、CPU 照常执行"的裂缝；
//    * OP：funct7 0x00 / 0x01 接受全部 funct3；0x20 只接受 funct3 0（SUB）
//      与 5（SRA）；
//    * FENCE：funct3 0/1；SYSTEM：只接受 ECALL 与 EBREAK 两个精确编码。
//
//  性能
//  --------------------------------------------------------------------------
//  一次 `switch (word & 0x7F)` 分派到二级 `switch (funct3)`；不建表、
//  不分配内存、不抛异常、不拼接字符串。典型调试器逐条刷新只有几十条跳转。
// ============================================================================

#include "../../Core/Types.h"

namespace ASL::Emulation::RiscV
{
    /// <summary>RV32IM 指令种类；Illegal 表示该字不是合法指令。</summary>
    enum class Rv32Opcode : UInt8
    {
        /// <summary>未定义/非法编码。</summary>
        Illegal = 0,
        /// <summary>LUI：加载高 20 位立即数。</summary>
        Lui,
        /// <summary>AUIPC：当前 Pc 加高 20 位立即数。</summary>
        Auipc,
        /// <summary>JAL：跳转并链接。</summary>
        Jal,
        /// <summary>JALR：寄存器间接跳转并链接。</summary>
        Jalr,
        /// <summary>BEQ：相等分支。</summary>
        Beq,
        /// <summary>BNE：不等分支。</summary>
        Bne,
        /// <summary>BLT：有符号小于分支。</summary>
        Blt,
        /// <summary>BGE：有符号大于等于分支。</summary>
        Bge,
        /// <summary>BLTU：无符号小于分支。</summary>
        Bltu,
        /// <summary>BGEU：无符号大于等于分支。</summary>
        Bgeu,
        /// <summary>LB：读字节并符号扩展。</summary>
        Lb,
        /// <summary>LH：读半字并符号扩展。</summary>
        Lh,
        /// <summary>LW：读字。</summary>
        Lw,
        /// <summary>LBU：读字节并零扩展。</summary>
        Lbu,
        /// <summary>LHU：读半字并零扩展。</summary>
        Lhu,
        /// <summary>SB：写字节。</summary>
        Sb,
        /// <summary>SH：写半字。</summary>
        Sh,
        /// <summary>SW：写字。</summary>
        Sw,
        /// <summary>ADDI：加立即数。</summary>
        Addi,
        /// <summary>SLTI：有符号小于立即数置 1。</summary>
        Slti,
        /// <summary>SLTIU：无符号小于立即数置 1。</summary>
        Sltiu,
        /// <summary>XORI：与立即数异或。</summary>
        Xori,
        /// <summary>ORI：与立即数按位或。</summary>
        Ori,
        /// <summary>ANDI：与立即数按位与。</summary>
        Andi,
        /// <summary>SLLI：立即数逻辑左移。</summary>
        Slli,
        /// <summary>SRLI：立即数逻辑右移。</summary>
        Srli,
        /// <summary>SRAI：立即数算术右移。</summary>
        Srai,
        /// <summary>ADD：寄存器相加。</summary>
        Add,
        /// <summary>SUB：寄存器相减。</summary>
        Sub,
        /// <summary>SLL：寄存器逻辑左移。</summary>
        Sll,
        /// <summary>SLT：有符号比较置 1。</summary>
        Slt,
        /// <summary>SLTU：无符号比较置 1。</summary>
        Sltu,
        /// <summary>XOR：按位异或。</summary>
        Xor,
        /// <summary>SRL：逻辑右移。</summary>
        Srl,
        /// <summary>SRA：算术右移。</summary>
        Sra,
        /// <summary>OR：按位或。</summary>
        Or,
        /// <summary>AND：按位与。</summary>
        And,
        /// <summary>MUL：乘积低 32 位。</summary>
        Mul,
        /// <summary>MULH：有符号乘有符号的高 32 位。</summary>
        Mulh,
        /// <summary>MULHSU：有符号乘无符号的高 32 位。</summary>
        Mulhsu,
        /// <summary>MULHU：无符号乘无符号的高 32 位。</summary>
        Mulhu,
        /// <summary>DIV：有符号除法。</summary>
        Div,
        /// <summary>DIVU：无符号除法。</summary>
        Divu,
        /// <summary>REM：有符号取余。</summary>
        Rem,
        /// <summary>REMU：无符号取余。</summary>
        Remu,
        /// <summary>FENCE：内存访问顺序。</summary>
        Fence,
        /// <summary>FENCE.I：指令流同步。</summary>
        FenceI,
        /// <summary>ECALL：环境调用。</summary>
        Ecall,
        /// <summary>EBREAK：断点。</summary>
        Ebreak
    };

    /// <summary>一次反汇编的结果字段。</summary>
    struct Rv32DecodedInstruction final
    {
        /// <summary>指令种类；非法编码为 Illegal。</summary>
        Rv32Opcode Op = Rv32Opcode::Illegal;
        /// <summary>目的寄存器编号（原始 5 位字段，未做 x0 特判）。</summary>
        UInt32 Rd = 0;
        /// <summary>第一源寄存器编号（原始 5 位字段）。</summary>
        UInt32 Rs1 = 0;
        /// <summary>第二源寄存器编号（原始 5 位字段；移位立即数指令里是移位量）。</summary>
        UInt32 Rs2 = 0;
        /// <summary>
        /// 立即数：I/S 型为符号扩展后的 12 位值；B/J 型为符号扩展后的字节偏移；
        /// LUI/AUIPC 为已左移 12 位的 20 位值；移位立即数为 0..31 的移位量；
        /// 非法指令为 0。
        /// </summary>
        UInt32 Immediate = 0;
        /// <summary>原始 32 位指令字。</summary>
        UInt32 Word = 0;
    };

    namespace DisassemblerDetail
    {
        /// <summary>把无符号位段按给定位宽做符号扩展。</summary>
        /// <param name="bits">原始位段（低 width 位有效）。</param>
        /// <param name="width">位宽（1..32）。</param>
        /// <returns>符号扩展后的 32 位值。</returns>
        [[nodiscard]] constexpr UInt32 SignExtend(UInt32 bits, UInt32 width) noexcept
        {
            const UInt32 sign = 1u << (width - 1u);
            if ((bits & sign) != 0u)
            {
                return bits | (~0u << width);
            }
            return bits & ((1u << width) - 1u);
        }

        /// <summary>I 型立即数（符号扩展 12 位）。</summary>
        [[nodiscard]] constexpr UInt32 ImmediateI(UInt32 word) noexcept
        {
            return SignExtend((word >> 20) & 0xFFFu, 12u);
        }

        /// <summary>S 型立即数（符号扩展 12 位）。</summary>
        [[nodiscard]] constexpr UInt32 ImmediateS(UInt32 word) noexcept
        {
            return SignExtend(((word >> 25) << 5) | ((word >> 7) & 0x1Fu), 12u);
        }

        /// <summary>B 型立即数（符号扩展 13 位，最低位恒 0）。</summary>
        [[nodiscard]] constexpr UInt32 ImmediateB(UInt32 word) noexcept
        {
            const UInt32 bits = (((word >> 31) & 0x1u) << 12) | (((word >> 7) & 0x1u) << 11) |
                                (((word >> 25) & 0x3Fu) << 5) | (((word >> 8) & 0xFu) << 1);
            return SignExtend(bits, 13u);
        }

        /// <summary>J 型立即数（符号扩展 21 位，最低位恒 0）。</summary>
        [[nodiscard]] constexpr UInt32 ImmediateJ(UInt32 word) noexcept
        {
            const UInt32 bits = (((word >> 31) & 0x1u) << 20) | (((word >> 12) & 0xFFu) << 12) |
                                (((word >> 20) & 0x1u) << 11) | (((word >> 21) & 0x3FFu) << 1);
            return SignExtend(bits, 21u);
        }
    }  // namespace DisassemblerDetail

    /// <summary>反汇编一个 32 位指令字。</summary>
    /// <param name="word">待解释的指令字。</param>
    /// <param name="decoded">输出：Op 一定被填写；非法时 Op 为 Illegal。</param>
    /// <returns>合法指令返回 true；未定义编码返回 false。</returns>
    [[nodiscard]] inline bool Disassemble(UInt32 word, Rv32DecodedInstruction& decoded) noexcept
    {
        decoded = Rv32DecodedInstruction{};
        decoded.Word = word;

        const UInt32 opcode = word & 0x7Fu;
        const UInt32 rd = (word >> 7) & 0x1Fu;
        const UInt32 funct3 = (word >> 12) & 0x7u;
        const UInt32 rs1 = (word >> 15) & 0x1Fu;
        const UInt32 rs2 = (word >> 20) & 0x1Fu;
        const UInt32 funct7 = word >> 25u;

        decoded.Rd = rd;
        decoded.Rs1 = rs1;
        decoded.Rs2 = rs2;

        switch (opcode)
        {
        case 0x37u:  // LUI
            decoded.Op = Rv32Opcode::Lui;
            decoded.Immediate = word & 0xFFFFF000u;
            return true;

        case 0x17u:  // AUIPC
            decoded.Op = Rv32Opcode::Auipc;
            decoded.Immediate = word & 0xFFFFF000u;
            return true;

        case 0x6Fu:  // JAL
            decoded.Op = Rv32Opcode::Jal;
            decoded.Immediate = DisassemblerDetail::ImmediateJ(word);
            return true;

        case 0x67u:  // JALR
            if (funct3 != 0u)
            {
                return false;
            }
            decoded.Op = Rv32Opcode::Jalr;
            decoded.Immediate = DisassemblerDetail::ImmediateI(word);
            return true;

        case 0x63u:  // BRANCH
        {
            Rv32Opcode op;
            switch (funct3)
            {
            case 0u: op = Rv32Opcode::Beq; break;
            case 1u: op = Rv32Opcode::Bne; break;
            case 4u: op = Rv32Opcode::Blt; break;
            case 5u: op = Rv32Opcode::Bge; break;
            case 6u: op = Rv32Opcode::Bltu; break;
            case 7u: op = Rv32Opcode::Bgeu; break;
            default: return false;
            }
            decoded.Op = op;
            decoded.Immediate = DisassemblerDetail::ImmediateB(word);
            return true;
        }

        case 0x03u:  // LOAD
        {
            Rv32Opcode op;
            switch (funct3)
            {
            case 0u: op = Rv32Opcode::Lb; break;
            case 1u: op = Rv32Opcode::Lh; break;
            case 2u: op = Rv32Opcode::Lw; break;
            case 4u: op = Rv32Opcode::Lbu; break;
            case 5u: op = Rv32Opcode::Lhu; break;
            default: return false;
            }
            decoded.Op = op;
            decoded.Immediate = DisassemblerDetail::ImmediateI(word);
            return true;
        }

        case 0x23u:  // STORE
        {
            Rv32Opcode op;
            switch (funct3)
            {
            case 0u: op = Rv32Opcode::Sb; break;
            case 1u: op = Rv32Opcode::Sh; break;
            case 2u: op = Rv32Opcode::Sw; break;
            default: return false;
            }
            decoded.Op = op;
            decoded.Immediate = DisassemblerDetail::ImmediateS(word);
            return true;
        }

        case 0x13u:  // OP-IMM
        {
            Rv32Opcode op;
            UInt32 immediate = 0;
            switch (funct3)
            {
            case 0u: op = Rv32Opcode::Addi; immediate = DisassemblerDetail::ImmediateI(word); break;
            case 1u:
                if (funct7 != 0u)
                {
                    return false;
                }
                op = Rv32Opcode::Slli;
                immediate = rs2;
                break;
            case 2u: op = Rv32Opcode::Slti; immediate = DisassemblerDetail::ImmediateI(word); break;
            case 3u: op = Rv32Opcode::Sltiu; immediate = DisassemblerDetail::ImmediateI(word); break;
            case 4u: op = Rv32Opcode::Xori; immediate = DisassemblerDetail::ImmediateI(word); break;
            case 5u:
                if (funct7 == 0x00u)
                {
                    op = Rv32Opcode::Srli;
                }
                else if (funct7 == 0x20u)
                {
                    op = Rv32Opcode::Srai;
                }
                else
                {
                    return false;
                }
                immediate = rs2;
                break;
            case 6u: op = Rv32Opcode::Ori; immediate = DisassemblerDetail::ImmediateI(word); break;
            default: op = Rv32Opcode::Andi; immediate = DisassemblerDetail::ImmediateI(word); break;
            }
            decoded.Op = op;
            decoded.Immediate = immediate;
            return true;
        }

        case 0x33u:  // OP
        {
            Rv32Opcode op;
            if (funct7 == 0x01u)  // M 扩展
            {
                switch (funct3)
                {
                case 0u: op = Rv32Opcode::Mul; break;
                case 1u: op = Rv32Opcode::Mulh; break;
                case 2u: op = Rv32Opcode::Mulhsu; break;
                case 3u: op = Rv32Opcode::Mulhu; break;
                case 4u: op = Rv32Opcode::Div; break;
                case 5u: op = Rv32Opcode::Divu; break;
                case 6u: op = Rv32Opcode::Rem; break;
                default: op = Rv32Opcode::Remu; break;
                }
            }
            else if (funct7 == 0x00u)
            {
                switch (funct3)
                {
                case 0u: op = Rv32Opcode::Add; break;
                case 1u: op = Rv32Opcode::Sll; break;
                case 2u: op = Rv32Opcode::Slt; break;
                case 3u: op = Rv32Opcode::Sltu; break;
                case 4u: op = Rv32Opcode::Xor; break;
                case 5u: op = Rv32Opcode::Srl; break;
                case 6u: op = Rv32Opcode::Or; break;
                default: op = Rv32Opcode::And; break;
                }
            }
            else if (funct7 == 0x20u)
            {
                if (funct3 == 0u)
                {
                    op = Rv32Opcode::Sub;
                }
                else if (funct3 == 5u)
                {
                    op = Rv32Opcode::Sra;
                }
                else
                {
                    return false;
                }
            }
            else
            {
                return false;
            }
            decoded.Op = op;
            return true;
        }

        case 0x0Fu:  // FENCE / FENCE.I
            if (funct3 == 0u)
            {
                decoded.Op = Rv32Opcode::Fence;
                return true;
            }
            if (funct3 == 1u)
            {
                decoded.Op = Rv32Opcode::FenceI;
                return true;
            }
            return false;

        case 0x73u:  // SYSTEM
            if (word == 0x00000073u)
            {
                decoded.Op = Rv32Opcode::Ecall;
                return true;
            }
            if (word == 0x00100073u)
            {
                decoded.Op = Rv32Opcode::Ebreak;
                return true;
            }
            return false;

        default:
            return false;
        }
    }

    /// <summary>取指令种类的助记符（静态字符串，不做分配）。</summary>
    /// <param name="op">指令种类。</param>
    /// <returns>大写助记符；Illegal 返回 "ILLEGAL"。</returns>
    [[nodiscard]] inline const char* Mnemonic(Rv32Opcode op) noexcept
    {
        switch (op)
        {
        case Rv32Opcode::Lui: return "LUI";
        case Rv32Opcode::Auipc: return "AUIPC";
        case Rv32Opcode::Jal: return "JAL";
        case Rv32Opcode::Jalr: return "JALR";
        case Rv32Opcode::Beq: return "BEQ";
        case Rv32Opcode::Bne: return "BNE";
        case Rv32Opcode::Blt: return "BLT";
        case Rv32Opcode::Bge: return "BGE";
        case Rv32Opcode::Bltu: return "BLTU";
        case Rv32Opcode::Bgeu: return "BGEU";
        case Rv32Opcode::Lb: return "LB";
        case Rv32Opcode::Lh: return "LH";
        case Rv32Opcode::Lw: return "LW";
        case Rv32Opcode::Lbu: return "LBU";
        case Rv32Opcode::Lhu: return "LHU";
        case Rv32Opcode::Sb: return "SB";
        case Rv32Opcode::Sh: return "SH";
        case Rv32Opcode::Sw: return "SW";
        case Rv32Opcode::Addi: return "ADDI";
        case Rv32Opcode::Slti: return "SLTI";
        case Rv32Opcode::Sltiu: return "SLTIU";
        case Rv32Opcode::Xori: return "XORI";
        case Rv32Opcode::Ori: return "ORI";
        case Rv32Opcode::Andi: return "ANDI";
        case Rv32Opcode::Slli: return "SLLI";
        case Rv32Opcode::Srli: return "SRLI";
        case Rv32Opcode::Srai: return "SRAI";
        case Rv32Opcode::Add: return "ADD";
        case Rv32Opcode::Sub: return "SUB";
        case Rv32Opcode::Sll: return "SLL";
        case Rv32Opcode::Slt: return "SLT";
        case Rv32Opcode::Sltu: return "SLTU";
        case Rv32Opcode::Xor: return "XOR";
        case Rv32Opcode::Srl: return "SRL";
        case Rv32Opcode::Sra: return "SRA";
        case Rv32Opcode::Or: return "OR";
        case Rv32Opcode::And: return "AND";
        case Rv32Opcode::Mul: return "MUL";
        case Rv32Opcode::Mulh: return "MULH";
        case Rv32Opcode::Mulhsu: return "MULHSU";
        case Rv32Opcode::Mulhu: return "MULHU";
        case Rv32Opcode::Div: return "DIV";
        case Rv32Opcode::Divu: return "DIVU";
        case Rv32Opcode::Rem: return "REM";
        case Rv32Opcode::Remu: return "REMU";
        case Rv32Opcode::Fence: return "FENCE";
        case Rv32Opcode::FenceI: return "FENCE.I";
        case Rv32Opcode::Ecall: return "ECALL";
        case Rv32Opcode::Ebreak: return "EBREAK";
        default: return "ILLEGAL";
        }
    }
}  // namespace ASL::Emulation::RiscV
