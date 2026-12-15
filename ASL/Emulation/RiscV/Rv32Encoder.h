#pragma once

// ============================================================================
//  ASL/Emulation/RiscV/Rv32Encoder.h
//  RV32IM 指令编码器（纯 constexpr 位域拼装）
//
//  用途
//  --------------------------------------------------------------------------
//  1) 给 `Rv32Cpu` 写测试程序时，用可读的函数名代替魔法常量；
//  2) 作为**代码生成**的底层原语：宿主可以按需拼出机器码直接投喂内存，
//     不依赖任何外部汇编器。
//
//  设计约定
//  --------------------------------------------------------------------------
//  * 所有函数只做位域拼装，不校验寄存器编号语义（rd/rs1/rs2 取低 5 位），
//    这样 `Encode*` 系列可以安全地被越界输入调用而不 UB；
//  * 立即数超出字段宽度的部分被**截断**（与真实汇编器的 "offset out of
//    range" 相反），调用方需要保证范围合法；这是为了让编码器保持
//    constexpr 且无异常；
//  * 分支/跳转立即数按规范拆成散落的位段，不连续存放 —— 这是 RV32 最
//    容易写错的地方，也是本文件把 B/J 型单独列出的原因。
// ============================================================================

#include "../../Core/Types.h"

namespace ASL::Emulation::RiscV
{
    /// <summary>RV32 指令编码器（命名空间级 constexpr 函数）。</summary>
    namespace Encoder
    {
        /// <summary>R 型指令编码。</summary>
        /// <param name="funct7">高 7 位功能码。</param>
        /// <param name="rs2">第二源寄存器。</param>
        /// <param name="rs1">第一源寄存器。</param>
        /// <param name="funct3">3 位功能码。</param>
        /// <param name="rd">目的寄存器。</param>
        /// <param name="opcode">7 位主操作码。</param>
        /// <returns>32 位指令字。</returns>
        constexpr UInt32 R(UInt32 funct7, UInt32 rs2, UInt32 rs1, UInt32 funct3, UInt32 rd, UInt32 opcode) noexcept
        {
            return ((funct7 & 0x7Fu) << 25) | ((rs2 & 0x1Fu) << 20) | ((rs1 & 0x1Fu) << 15) |
                   ((funct3 & 0x7u) << 12) | ((rd & 0x1Fu) << 7) | (opcode & 0x7Fu);
        }

        /// <summary>I 型指令编码（12 位有符号立即数）。</summary>
        /// <param name="immediate">12 位立即数（低 12 位有效）。</param>
        /// <param name="rs1">源寄存器。</param>
        /// <param name="funct3">3 位功能码。</param>
        /// <param name="rd">目的寄存器。</param>
        /// <param name="opcode">7 位主操作码。</param>
        /// <returns>32 位指令字。</returns>
        constexpr UInt32 I(UInt32 immediate, UInt32 rs1, UInt32 funct3, UInt32 rd, UInt32 opcode) noexcept
        {
            return ((immediate & 0xFFFu) << 20) | ((rs1 & 0x1Fu) << 15) |
                   ((funct3 & 0x7u) << 12) | ((rd & 0x1Fu) << 7) | (opcode & 0x7Fu);
        }

        /// <summary>S 型指令编码（12 位有符号立即数）。</summary>
        /// <param name="immediate">12 位立即数。</param>
        /// <param name="rs2">第二源寄存器。</param>
        /// <param name="rs1">第一源寄存器。</param>
        /// <param name="funct3">3 位功能码。</param>
        /// <param name="opcode">7 位主操作码。</param>
        /// <returns>32 位指令字。</returns>
        constexpr UInt32 S(UInt32 immediate, UInt32 rs2, UInt32 rs1, UInt32 funct3, UInt32 opcode) noexcept
        {
            const UInt32 imm = immediate & 0xFFFu;
            return (((imm >> 5) & 0x7Fu) << 25) | ((rs2 & 0x1Fu) << 20) | ((rs1 & 0x1Fu) << 15) |
                   ((funct3 & 0x7u) << 12) | ((imm & 0x1Fu) << 7) | (opcode & 0x7Fu);
        }

        /// <summary>B 型指令编码（13 位有符号、2 字节对齐的立即数）。</summary>
        /// <param name="immediate">字节偏移，必须是 2 的倍数。</param>
        /// <param name="rs2">第二源寄存器。</param>
        /// <param name="rs1">第一源寄存器。</param>
        /// <param name="funct3">3 位功能码。</param>
        /// <param name="opcode">7 位主操作码。</param>
        /// <returns>32 位指令字。</returns>
        constexpr UInt32 B(UInt32 immediate, UInt32 rs2, UInt32 rs1, UInt32 funct3, UInt32 opcode) noexcept
        {
            const UInt32 imm = immediate & 0x1FFFu;
            return (((imm >> 12) & 0x1u) << 31) | (((imm >> 5) & 0x3Fu) << 25) | ((rs2 & 0x1Fu) << 20) |
                   ((rs1 & 0x1Fu) << 15) | ((funct3 & 0x7u) << 12) | (((imm >> 1) & 0xFu) << 8) |
                   (((imm >> 11) & 0x1u) << 7) | (opcode & 0x7Fu);
        }

        /// <summary>U 型指令编码（高 20 位立即数）。</summary>
        /// <param name="immediateBits">已经左移过 12 位的 20 位立即数（低 12 位忽略）。</param>
        /// <param name="rd">目的寄存器。</param>
        /// <param name="opcode">7 位主操作码。</param>
        /// <returns>32 位指令字。</returns>
        constexpr UInt32 U(UInt32 immediateBits, UInt32 rd, UInt32 opcode) noexcept
        {
            return (immediateBits & 0xFFFFF000u) | ((rd & 0x1Fu) << 7) | (opcode & 0x7Fu);
        }

        /// <summary>J 型指令编码（21 位有符号、2 字节对齐的立即数）。</summary>
        /// <param name="immediate">字节偏移，必须是 2 的倍数。</param>
        /// <param name="rd">目的寄存器。</param>
        /// <param name="opcode">7 位主操作码。</param>
        /// <returns>32 位指令字。</returns>
        constexpr UInt32 J(UInt32 immediate, UInt32 rd, UInt32 opcode) noexcept
        {
            const UInt32 imm = immediate & 0x1FFFFFu;
            return (((imm >> 20) & 0x1u) << 31) | (((imm >> 1) & 0x3FFu) << 21) |
                   (((imm >> 11) & 0x1u) << 20) | (((imm >> 12) & 0xFFu) << 12) |
                   ((rd & 0x1Fu) << 7) | (opcode & 0x7Fu);
        }

        // ---- U 型 -----------------------------------------------------------

        /// <summary>LUI：rd = imm20 左移 12 位。</summary>
        constexpr UInt32 Lui(UInt32 rd, UInt32 immediate20) noexcept { return U(immediate20 << 12, rd, 0x37u); }
        /// <summary>AUIPC：rd = pc 加 imm20 左移 12 位。</summary>
        constexpr UInt32 Auipc(UInt32 rd, UInt32 immediate20) noexcept { return U(immediate20 << 12, rd, 0x17u); }

        // ---- 跳转 -----------------------------------------------------------

        /// <summary>JAL：跳转并链接。</summary>
        constexpr UInt32 Jal(UInt32 rd, UInt32 offset) noexcept { return J(offset, rd, 0x6Fu); }
        /// <summary>JALR：寄存器间接跳转并链接。</summary>
        constexpr UInt32 Jalr(UInt32 rd, UInt32 rs1, UInt32 offset) noexcept { return I(offset, rs1, 0u, rd, 0x67u); }

        // ---- 分支 -----------------------------------------------------------

        /// <summary>BEQ：相等时分支。</summary>
        constexpr UInt32 Beq(UInt32 rs1, UInt32 rs2, UInt32 offset) noexcept { return B(offset, rs2, rs1, 0u, 0x63u); }
        /// <summary>BNE：不等时分支。</summary>
        constexpr UInt32 Bne(UInt32 rs1, UInt32 rs2, UInt32 offset) noexcept { return B(offset, rs2, rs1, 1u, 0x63u); }
        /// <summary>BLT：有符号小于时分支。</summary>
        constexpr UInt32 Blt(UInt32 rs1, UInt32 rs2, UInt32 offset) noexcept { return B(offset, rs2, rs1, 4u, 0x63u); }
        /// <summary>BGE：有符号大于等于时分支。</summary>
        constexpr UInt32 Bge(UInt32 rs1, UInt32 rs2, UInt32 offset) noexcept { return B(offset, rs2, rs1, 5u, 0x63u); }
        /// <summary>BLTU：无符号小于时分支。</summary>
        constexpr UInt32 Bltu(UInt32 rs1, UInt32 rs2, UInt32 offset) noexcept { return B(offset, rs2, rs1, 6u, 0x63u); }
        /// <summary>BGEU：无符号大于等于时分支。</summary>
        constexpr UInt32 Bgeu(UInt32 rs1, UInt32 rs2, UInt32 offset) noexcept { return B(offset, rs2, rs1, 7u, 0x63u); }

        // ---- 访存 -----------------------------------------------------------

        /// <summary>LB：读字节并符号扩展。</summary>
        constexpr UInt32 Lb(UInt32 rd, UInt32 rs1, UInt32 offset) noexcept { return I(offset, rs1, 0u, rd, 0x03u); }
        /// <summary>LH：读半字并符号扩展。</summary>
        constexpr UInt32 Lh(UInt32 rd, UInt32 rs1, UInt32 offset) noexcept { return I(offset, rs1, 1u, rd, 0x03u); }
        /// <summary>LW：读字。</summary>
        constexpr UInt32 Lw(UInt32 rd, UInt32 rs1, UInt32 offset) noexcept { return I(offset, rs1, 2u, rd, 0x03u); }
        /// <summary>LBU：读字节并零扩展。</summary>
        constexpr UInt32 Lbu(UInt32 rd, UInt32 rs1, UInt32 offset) noexcept { return I(offset, rs1, 4u, rd, 0x03u); }
        /// <summary>LHU：读半字并零扩展。</summary>
        constexpr UInt32 Lhu(UInt32 rd, UInt32 rs1, UInt32 offset) noexcept { return I(offset, rs1, 5u, rd, 0x03u); }
        /// <summary>SB：写字节。</summary>
        constexpr UInt32 Sb(UInt32 rs2, UInt32 rs1, UInt32 offset) noexcept { return S(offset, rs2, rs1, 0u, 0x23u); }
        /// <summary>SH：写半字。</summary>
        constexpr UInt32 Sh(UInt32 rs2, UInt32 rs1, UInt32 offset) noexcept { return S(offset, rs2, rs1, 1u, 0x23u); }
        /// <summary>SW：写字。</summary>
        constexpr UInt32 Sw(UInt32 rs2, UInt32 rs1, UInt32 offset) noexcept { return S(offset, rs2, rs1, 2u, 0x23u); }

        // ---- 立即数运算 -----------------------------------------------------

        /// <summary>ADDI：rd = rs1 + imm。</summary>
        constexpr UInt32 Addi(UInt32 rd, UInt32 rs1, UInt32 immediate) noexcept { return I(immediate, rs1, 0u, rd, 0x13u); }
        /// <summary>SLTI：有符号小于立即数时置 1。</summary>
        constexpr UInt32 Slti(UInt32 rd, UInt32 rs1, UInt32 immediate) noexcept { return I(immediate, rs1, 2u, rd, 0x13u); }
        /// <summary>SLTIU：无符号小于立即数时置 1。</summary>
        constexpr UInt32 Sltiu(UInt32 rd, UInt32 rs1, UInt32 immediate) noexcept { return I(immediate, rs1, 3u, rd, 0x13u); }
        /// <summary>XORI：rd = rs1 异或 imm。</summary>
        constexpr UInt32 Xori(UInt32 rd, UInt32 rs1, UInt32 immediate) noexcept { return I(immediate, rs1, 4u, rd, 0x13u); }
        /// <summary>ORI：rd = rs1 或 imm。</summary>
        constexpr UInt32 Ori(UInt32 rd, UInt32 rs1, UInt32 immediate) noexcept { return I(immediate, rs1, 6u, rd, 0x13u); }
        /// <summary>ANDI：rd = rs1 与 imm。</summary>
        constexpr UInt32 Andi(UInt32 rd, UInt32 rs1, UInt32 immediate) noexcept { return I(immediate, rs1, 7u, rd, 0x13u); }
        /// <summary>SLLI：逻辑左移（移位量 0..31）。</summary>
        constexpr UInt32 Slli(UInt32 rd, UInt32 rs1, UInt32 shift) noexcept { return I(shift & 0x1Fu, rs1, 1u, rd, 0x13u); }
        /// <summary>SRLI：逻辑右移（移位量 0..31）。</summary>
        constexpr UInt32 Srli(UInt32 rd, UInt32 rs1, UInt32 shift) noexcept { return I(shift & 0x1Fu, rs1, 5u, rd, 0x13u); }
        /// <summary>SRAI：算术右移（移位量 0..31）。</summary>
        constexpr UInt32 Srai(UInt32 rd, UInt32 rs1, UInt32 shift) noexcept
        {
            return I((0x20u << 5) | (shift & 0x1Fu), rs1, 5u, rd, 0x13u);
        }

        // ---- 寄存器运算 -----------------------------------------------------

        /// <summary>ADD：rd = rs1 + rs2。</summary>
        constexpr UInt32 Add(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept { return R(0x00u, rs2, rs1, 0u, rd, 0x33u); }
        /// <summary>SUB：rd = rs1 - rs2。</summary>
        constexpr UInt32 Sub(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept { return R(0x20u, rs2, rs1, 0u, rd, 0x33u); }
        /// <summary>SLL：rd = rs1 逻辑左移 rs2 低 5 位。</summary>
        constexpr UInt32 Sll(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept { return R(0x00u, rs2, rs1, 1u, rd, 0x33u); }
        /// <summary>SLT：有符号小于置 1。</summary>
        constexpr UInt32 Slt(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept { return R(0x00u, rs2, rs1, 2u, rd, 0x33u); }
        /// <summary>SLTU：无符号小于置 1。</summary>
        constexpr UInt32 Sltu(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept { return R(0x00u, rs2, rs1, 3u, rd, 0x33u); }
        /// <summary>XOR：按位异或。</summary>
        constexpr UInt32 Xor(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept { return R(0x00u, rs2, rs1, 4u, rd, 0x33u); }
        /// <summary>SRL：逻辑右移。</summary>
        constexpr UInt32 Srl(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept { return R(0x00u, rs2, rs1, 5u, rd, 0x33u); }
        /// <summary>SRA：算术右移。</summary>
        constexpr UInt32 Sra(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept { return R(0x20u, rs2, rs1, 5u, rd, 0x33u); }
        /// <summary>OR：按位或。</summary>
        constexpr UInt32 Or(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept { return R(0x00u, rs2, rs1, 6u, rd, 0x33u); }
        /// <summary>AND：按位与。</summary>
        constexpr UInt32 And(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept { return R(0x00u, rs2, rs1, 7u, rd, 0x33u); }

        // ---- M 扩展 ---------------------------------------------------------

        /// <summary>MUL：乘积低 32 位。</summary>
        constexpr UInt32 Mul(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept { return R(0x01u, rs2, rs1, 0u, rd, 0x33u); }
        /// <summary>MULH：有符号乘有符号的高 32 位。</summary>
        constexpr UInt32 Mulh(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept { return R(0x01u, rs2, rs1, 1u, rd, 0x33u); }
        /// <summary>MULHSU：有符号乘无符号的高 32 位。</summary>
        constexpr UInt32 Mulhsu(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept { return R(0x01u, rs2, rs1, 2u, rd, 0x33u); }
        /// <summary>MULHU：无符号乘无符号的高 32 位。</summary>
        constexpr UInt32 Mulhu(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept { return R(0x01u, rs2, rs1, 3u, rd, 0x33u); }
        /// <summary>DIV：有符号除法（除零得 -1，溢出得被除数）。</summary>
        constexpr UInt32 Div(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept { return R(0x01u, rs2, rs1, 4u, rd, 0x33u); }
        /// <summary>DIVU：无符号除法（除零得 0xFFFFFFFF）。</summary>
        constexpr UInt32 Divu(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept { return R(0x01u, rs2, rs1, 5u, rd, 0x33u); }
        /// <summary>REM：有符号取余（除零得被除数，溢出得 0）。</summary>
        constexpr UInt32 Rem(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept { return R(0x01u, rs2, rs1, 6u, rd, 0x33u); }
        /// <summary>REMU：无符号取余（除零得被除数）。</summary>
        constexpr UInt32 Remu(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept { return R(0x01u, rs2, rs1, 7u, rd, 0x33u); }

        // ---- 系统 -----------------------------------------------------------

        /// <summary>FENCE：内存访问顺序（本模拟器视为空操作）。</summary>
        constexpr UInt32 Fence() noexcept { return 0x0FF0000Fu; }
        /// <summary>FENCE.I：指令流同步（本模拟器视为空操作）。</summary>
        constexpr UInt32 FenceI() noexcept { return 0x0000100Fu; }
        /// <summary>ECALL：环境调用，模拟器停机并返回 Ecall 陷阱。</summary>
        constexpr UInt32 Ecall() noexcept { return 0x00000073u; }
        /// <summary>EBREAK：断点，模拟器停机并返回 Breakpoint 陷阱。</summary>
        constexpr UInt32 Ebreak() noexcept { return 0x00100073u; }
    }  // namespace Encoder
}  // namespace ASL::Emulation::RiscV
