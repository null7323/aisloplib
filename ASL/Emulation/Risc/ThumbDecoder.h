#pragma once

// ============================================================================
//  ASL/Emulation/Risc/ThumbDecoder.h
//  ARM Thumb-16 指令分组解码（教学子集）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  ARM 是 RISC 的另一主线，Thumb 是其 16 位压缩指令集。本文件用位掩码识别
//  常见 Thumb-16 格式（移位加/立即数/ALU/分支/加载/栈操作），输出分组与字段，
//  可用 Python 独立解码对拍。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 按高位模式依次匹配：add/sub reg、mov imm8、ALU、add/sub imm3、
//    unconditional branch、ldr imm5；
//  * 匹配不到的返回 Other 组。
//
//  边界
//  --------------------------------------------------------------------------
//  只做格式识别，不解释语义。
// ============================================================================

#include "../../Core/Types.h"

namespace ASL::Emulation::Risc
{
    /// <summary>Thumb-16 指令分组。</summary>
    enum class ThumbGroup : Int32
    {
        /// <summary>寄存器加减。</summary>
        AddSubRegister = 0,
        /// <summary>立即数传送。</summary>
        MoveImmediate = 1,
        /// <summary>ALU 操作。</summary>
        Alu = 2,
        /// <summary>立即数加减。</summary>
        AddSubImmediate = 3,
        /// <summary>无条件分支。</summary>
        Branch = 4,
        /// <summary>加载字。</summary>
        LoadWord = 5,
        /// <summary>其他/未识别。</summary>
        Other = 6
    };

    /// <summary>Thumb-16 解码结果。</summary>
    struct ThumbDecoded
    {
        /// <summary>分组。</summary>
        ThumbGroup Group = ThumbGroup::Other;
        /// <summary>目的寄存器。</summary>
        UInt32 Rd = 0;
        /// <summary>第一操作数寄存器。</summary>
        UInt32 Rn = 0;
        /// <summary>第二操作数寄存器。</summary>
        UInt32 Rm = 0;
        /// <summary>立即数/操作码扩展。</summary>
        Int32 Immediate = 0;
    };

    /// <summary>Thumb-16 解码器。</summary>
    class ThumbDecoder final
    {
    public:
        /// <summary>构造 <c>ThumbDecoder</c>：按参数初始化实例。</summary>
        ThumbDecoder() = delete;

        /// <summary>解码一条 Thumb-16 指令。</summary>
        /// <param name="word">16 位半字。</param>
        /// <returns>解码结果。</returns>
        [[nodiscard]] static ThumbDecoded Decode(UInt16 word) noexcept
        {
            ThumbDecoded result;
            if ((word & 0xFC00u) == 0x1C00u)
            {
                result.Group = ThumbGroup::AddSubRegister;
                result.Rd = word & 7u;
                result.Rn = (word >> 3) & 7u;
                result.Rm = (word >> 6) & 7u;
            }
            else if ((word & 0xF800u) == 0x2000u)
            {
                result.Group = ThumbGroup::MoveImmediate;
                result.Rd = (word >> 8) & 7u;
                result.Immediate = word & 0xffu;
            }
            else if ((word & 0xFC00u) == 0x4000u)
            {
                result.Group = ThumbGroup::Alu;
                result.Rd = word & 7u;
                result.Rn = word & 7u;
                result.Rm = (word >> 6) & 7u;
                result.Immediate = static_cast<Int32>((word >> 6) & 0xfu);
            }
            else if ((word & 0xF000u) == 0x3000u)
            {
                result.Group = ThumbGroup::AddSubImmediate;
                result.Rd = (word >> 8) & 7u;
                result.Immediate = word & 0xffu;
            }
            else if ((word & 0xF000u) == 0xE000u)
            {
                result.Group = ThumbGroup::Branch;
                const Int32 offset = static_cast<Int32>((word & 0x7ffu) << 1);
                result.Immediate = (offset & 0x800u) ? (offset - 0x1000) : offset;
            }
            else if ((word & 0xF800u) == 0x6800u)
            {
                result.Group = ThumbGroup::LoadWord;
                result.Rd = (word >> 3) & 7u;
                result.Rn = (word >> 6) & 7u;
                result.Immediate = static_cast<Int32>(((word >> 11) & 31u) * 4u);
            }
            return result;
        }
    };
}  // namespace ASL::Emulation::Risc
