#pragma once

// ============================================================================
//  ASL/Emulation/Risc/MipsDecoder.h
//  MIPS32 指令格式解码：R/I/J 三类字段提取
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Emulation/RiscV 下有完整 RV32 工具链，但经典 MIPS（RISC 教学另一主线）
//  完全空缺。MIPS 的 R/I/J 定长格式是理解 RISC 指令编码的基础。本文件提供
//  纯字段提取解码器，可用 Python 独立解码对拍。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * R 型（opcode=0）：rs/rt/rd/shamt/funct；
//  * I 型：rs/rt/imm16（符号扩展）；
//  * J 型（opcode=2/3）：26 位 target 地址。
//
//  边界
//  --------------------------------------------------------------------------
//  不做语义解释；imm 符号扩展为 Int32。
// ============================================================================

#include "../../Core/Types.h"

namespace ASL::Emulation::Risc
{
    /// <summary>MIPS 指令格式。</summary>
    enum class MipsFormat : Int32
    {
        /// <summary>R 型。</summary>
        Register = 0,
        /// <summary>I 型。</summary>
        Immediate = 1,
        /// <summary>J 型。</summary>
        Jump = 2
    };

    /// <summary>MIPS32 解码结果。</summary>
    struct MipsDecoded
    {
        /// <summary>格式。</summary>
        MipsFormat Format = MipsFormat::Register;
        /// <summary>6 位操作码。</summary>
        UInt32 Opcode = 0;
        /// <summary>rs 字段。</summary>
        UInt32 Rs = 0;
        /// <summary>rt 字段。</summary>
        UInt32 Rt = 0;
        /// <summary>rd 字段。</summary>
        UInt32 Rd = 0;
        /// <summary>移位量。</summary>
        UInt32 Shamt = 0;
        /// <summary>功能码。</summary>
        UInt32 Funct = 0;
        /// <summary>符号扩展立即数（I 型）。</summary>
        Int32 Immediate = 0;
        /// <summary>跳转目标（J 型）。</summary>
        UInt32 Target = 0;
    };

    /// <summary>MIPS32 指令解码器。</summary>
    class MipsDecoder final
    {
    public:
        /// <summary>构造 <c>MipsDecoder</c>：按参数初始化实例。</summary>
        MipsDecoder() = delete;

        /// <summary>解码一条 MIPS 指令。</summary>
        /// <param name="word">32 位指令字。</param>
        /// <returns>解码结果。</returns>
        [[nodiscard]] static MipsDecoded Decode(UInt32 word) noexcept
        {
            MipsDecoded result;
            result.Opcode = (word >> 26) & 0x3fu;
            if (result.Opcode == 0)
            {
                result.Format = MipsFormat::Register;
                result.Rs = (word >> 21) & 31u;
                result.Rt = (word >> 16) & 31u;
                result.Rd = (word >> 11) & 31u;
                result.Shamt = (word >> 6) & 31u;
                result.Funct = word & 0x3fu;
            }
            else if (result.Opcode == 2 || result.Opcode == 3)
            {
                result.Format = MipsFormat::Jump;
                result.Target = word & 0x03FFFFFFu;
            }
            else
            {
                result.Format = MipsFormat::Immediate;
                result.Rs = (word >> 21) & 31u;
                result.Rt = (word >> 16) & 31u;
                const UInt32 raw = word & 0xFFFFu;
                result.Immediate = ((raw & 0x8000u) != 0)
                    ? static_cast<Int32>(raw) - 0x10000
                    : static_cast<Int32>(raw);
            }
            return result;
        }
    };
}  // namespace ASL::Emulation::Risc
