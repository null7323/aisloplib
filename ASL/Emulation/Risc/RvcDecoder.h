#pragma once

// ============================================================================
//  ASL/Emulation/Risc/RvcDecoder.h
//  RISC-V 压缩指令（RVC）分组解码：quadrant 0/1/2 的常见格式
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Emulation/RiscV 下有完整 RV32IM 工具链，但压缩指令集（RVC，C 扩展）尚未
//  覆盖。RVC 用 16 位编码常见操作，是嵌入式 RISC-V 的主流形态。本文件提供
//  教学子集的分组解码，可用 Python 独立解码对拍。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 按 op(bit0-1) 分 quadrant，再按 funct3(bit13-15) 识别 addi4spn/lw/sw、
//    addi/jal/li、slli/lwsp；
//  * 输出 group 与 rd/rs1/rs2/imm 字段，不解释语义。
//
//  边界
//  --------------------------------------------------------------------------
//  未识别格式返回 group=7 且全字段 0。
// ============================================================================

#include "../../Core/Types.h"

namespace ASL::Emulation::Risc
{
    /// <summary>RVC 解码结果。</summary>
    struct RvcDecoded
    {
        /// <summary>指令分组。</summary>
        Int32 Group = 7;
        /// <summary>目的寄存器。</summary>
        UInt32 Rd = 0;
        /// <summary>源寄存器 1。</summary>
        UInt32 Rs1 = 0;
        /// <summary>源寄存器 2。</summary>
        UInt32 Rs2 = 0;
        /// <summary>立即数。</summary>
        Int32 Immediate = 0;
    };

    /// <summary>RVC 压缩指令解码器（教学子集）。</summary>
    class RvcDecoder final
    {
    public:
        /// <summary>构造 <c>RvcDecoder</c>：按参数初始化实例。</summary>
        RvcDecoder() = delete;

        /// <summary>解码一条 16 位压缩指令。</summary>
        /// <param name="word">半字。</param>
        /// <returns>解码结果。</returns>
        [[nodiscard]] static RvcDecoded Decode(UInt16 word) noexcept
        {
            RvcDecoded result;
            const UInt32 op = word & 3u;
            const UInt32 funct3 = (word >> 13) & 7u;
            if (op == 0)
            {
                if (funct3 == 0)
                {
                    result.Group = 0;
                    result.Rd = (word >> 2) & 7u;
                    result.Rs1 = 2;
                    result.Rs2 = 2;
                    result.Immediate = static_cast<Int32>(((word >> 7) & 15u)
                        | (((word >> 11) & 3u) << 4));
                }
                else if (funct3 == 2)
                {
                    result.Group = 1;
                    result.Rd = (word >> 2) & 7u;
                    result.Rs1 = (word >> 7) & 7u;
                    result.Immediate = static_cast<Int32>(((word >> 10) & 7u) << 2);
                }
                else if (funct3 == 6)
                {
                    result.Group = 2;
                    result.Rd = (word >> 2) & 7u;
                    result.Rs1 = (word >> 7) & 7u;
                    result.Immediate = static_cast<Int32>(((word >> 10) & 7u) << 2);
                }
            }
            else if (op == 1)
            {
                if (funct3 == 0)
                {
                    Int32 imm = static_cast<Int32>(((word >> 12) & 1u) * 32u + ((word >> 2) & 31u));
                    if ((imm & 32) != 0) { imm -= 64; }
                    result.Group = 3;
                    result.Rd = (word >> 7) & 31u;
                    result.Rs1 = result.Rd;
                    result.Immediate = imm;
                }
                else if (funct3 == 1)
                {
                    result.Group = 4;
                    result.Rd = 1;   // c.jal 把返回地址写入 x1
                    result.Immediate = static_cast<Int32>(
                        ((word >> 12) & 1u) * 2048u + ((word >> 11) & 1u) * 1024u
                        + ((word >> 9) & 3u) * 256u + ((word >> 8) & 1u) * 128u
                        + ((word >> 7) & 1u) * 64u + ((word >> 6) & 1u) * 32u
                        + ((word >> 3) & 7u) * 8u + ((word >> 2) & 1u) * 16u);
                }
                else if (funct3 == 2)
                {
                    Int32 imm = static_cast<Int32>(((word >> 12) & 1u) * 32u + ((word >> 2) & 31u));
                    if ((imm & 32) != 0) { imm -= 64; }
                    result.Group = 5;
                    result.Rd = (word >> 7) & 31u;
                    result.Immediate = imm;
                }
            }
            else if (op == 2)
            {
                if (funct3 == 0)
                {
                    result.Group = 6;
                    result.Rd = (word >> 7) & 31u;
                    result.Rs1 = result.Rd;
                    result.Immediate = static_cast<Int32>((word >> 2) & 31u);
                }
                else if (funct3 == 2)
                {
                    result.Group = 7;
                    result.Rd = (word >> 7) & 31u;
                    result.Rs1 = 2;
                    result.Immediate = static_cast<Int32>(
                        (((word >> 4) & 7u) << 2) | (((word >> 12) & 1u) << 5));
                }
            }
            return result;
        }
    };
}  // namespace ASL::Emulation::Risc
