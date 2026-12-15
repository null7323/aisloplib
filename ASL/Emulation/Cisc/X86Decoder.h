#pragma once

// ============================================================================
//  ASL/Emulation/Cisc/X86Decoder.h
//  x86-64 指令格式解码器（前缀/REX/Opcode/ModRM/SIB/位移/立即数）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  ASL/Emulation 下已有完整的 RV32IM 工具链，但 CISC 侧完全空缺。x86-64 的
//  变长指令解码是逆向工程、二进制插桩、反汇编器的第一步。本文件实现一个
//  **子集**的指令格式解码（不解释语义），覆盖 MOV/ADD/SUB/LEA/PUSH/POP/
//  CALL/RET/JMP/NOP 与 66/67/F2/F3/REX 前缀，可用 Python 独立解码器对拍。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 先吞前缀（66/67/F2/F3），再读 REX（0x40-0x4F），再读 opcode（含 0F xx）；
//  * 有 ModRM 的 opcode 解析 mod/reg/rm，rm=4 且 mod!=3 时读 SIB；
//  * 按 mod/SIB 决定位移长度，按 opcode 决定立即数长度；
//  * 返回长度与各字段，不消费超过输入字节。
//
//  边界
//  --------------------------------------------------------------------------
//  不支持的 opcode 返回 Valid=false；截断字节返回 false。
// ============================================================================

#include "../../Core/Types.h"

namespace ASL::Emulation::Cisc
{
    /// <summary>x86-64 指令解码结果（仅格式字段）。</summary>
    struct X86Decoded
    {
        /// <summary>是否成功。</summary>
        bool Valid = false;
        /// <summary>指令总字节数。</summary>
        SizeType Length = 0;
        /// <summary>主操作码（二级 opcode 编码为 0x0F00|byte）。</summary>
        UInt32 Opcode = 0;
        /// <summary>是否有 ModRM 字节。</summary>
        bool HasModrm = false;
        /// <summary>ModRM.mod。</summary>
        UInt8 Mod = 0;
        /// <summary>ModRM.reg。</summary>
        UInt8 Reg = 0;
        /// <summary>ModRM.rm。</summary>
        UInt8 Rm = 0;
        /// <summary>是否有 SIB 字节。</summary>
        bool HasSib = false;
        /// <summary>SIB.base。</summary>
        UInt8 SibBase = 0;
        /// <summary>SIB.index。</summary>
        UInt8 SibIndex = 0;
        /// <summary>SIB.scale（1/2/4/8）。</summary>
        UInt8 SibScale = 0;
        /// <summary>位移字节数。</summary>
        UInt8 DispSize = 0;
        /// <summary>立即数字节数。</summary>
        UInt8 ImmSize = 0;
    };

    /// <summary>x86-64 指令格式解码器（子集）。</summary>
    class X86Decoder final
    {
    private:
        /// <summary>判断 opcode 是否带 ModRM。</summary>
        /// <param name="opcode">操作码。</param>
        /// <returns>带 ModRM 返回 true。</returns>
        [[nodiscard]] static bool HasModrmOpcode(UInt32 opcode) noexcept
        {
            switch (opcode)
            {
                case 0x89: case 0x8B: case 0x03: case 0x2B:
                case 0x83: case 0x8D: case 0x0F1F:
                    return true;
                default:
                    return false;
            }
        }

        /// <summary>判断 opcode 的立即数长度。</summary>
        /// <param name="opcode">操作码。</param>
        /// <returns>立即数字节数。</returns>
        [[nodiscard]] static UInt8 ImmediateSize(UInt32 opcode) noexcept
        {
            switch (opcode)
            {
                case 0x83: case 0xEB: return 1;
                case 0xB8: case 0xE8: return 4;
                default: return 0;
            }
        }

    public:
        /// <summary>构造 <c>X86Decoder</c>：按参数初始化实例。</summary>
        X86Decoder() = delete;

        /// <summary>解码一段字节。</summary>
        /// <param name="bytes">字节起始。</param>
        /// <param name="size">可用字节数。</param>
        /// <returns>解码结果。</returns>
        [[nodiscard]] static X86Decoded Decode(const UInt8* bytes, SizeType size) noexcept
        {
            X86Decoded result;
            if (bytes == nullptr || size == 0)
            {
                return result;
            }
            SizeType cursor = 0;
            // 前缀
            while (cursor < size)
            {
                const UInt8 b = bytes[cursor];
                if (b == 0x66 || b == 0x67 || b == 0xF2 || b == 0xF3)
                {
                    ++cursor;
                    continue;
                }
                break;
            }
            // REX
            if (cursor < size && bytes[cursor] >= 0x40 && bytes[cursor] <= 0x4F)
            {
                ++cursor;
            }
            if (cursor >= size)
            {
                return result;
            }
            UInt32 opcode = bytes[cursor++];
            if (opcode == 0x0F)
            {
                if (cursor >= size)
                {
                    return result;
                }
                opcode = 0x0F00u | static_cast<UInt32>(bytes[cursor++]);
            }
            result.Opcode = opcode;

            // 只接受已建模的 opcode；否则返回无效（0xFF 等未支持指令）
            bool supported = HasModrmOpcode(opcode) || ImmediateSize(opcode) != 0;
            switch (opcode)
            {
                case 0x50: case 0x58: case 0xC3: case 0x90:
                    supported = true;
                    break;
                default:
                    break;
            }
            if (!supported)
            {
                return result;
            }

            if (HasModrmOpcode(opcode))
            {
                if (cursor >= size)
                {
                    return result;
                }
                const UInt8 modrm = bytes[cursor++];
                result.HasModrm = true;
                result.Mod = static_cast<UInt8>((modrm >> 6) & 3);
                result.Reg = static_cast<UInt8>((modrm >> 3) & 7);
                result.Rm = static_cast<UInt8>(modrm & 7);

                if (result.Mod != 3 && result.Rm == 4)
                {
                    if (cursor >= size)
                    {
                        return result;
                    }
                    const UInt8 sib = bytes[cursor++];
                    result.HasSib = true;
                    result.SibScale = static_cast<UInt8>(1u << (sib >> 6));
                    result.SibIndex = static_cast<UInt8>((sib >> 3) & 7);
                    result.SibBase = static_cast<UInt8>(sib & 7);
                    if (result.Mod == 0 && result.SibBase == 5)
                    {
                        result.DispSize = 4;
                    }
                }
                else if (result.Mod == 0 && result.Rm == 5)
                {
                    result.DispSize = 4;
                }
                if (result.Mod == 1)
                {
                    result.DispSize = 1;
                }
                else if (result.Mod == 2)
                {
                    result.DispSize = 4;
                }
                cursor += result.DispSize;
            }

            result.ImmSize = ImmediateSize(opcode);
            cursor += result.ImmSize;
            if (cursor > size)
            {
                return result;
            }
            result.Length = cursor;
            result.Valid = true;
            return result;
        }
    };
}  // namespace ASL::Emulation::Cisc
