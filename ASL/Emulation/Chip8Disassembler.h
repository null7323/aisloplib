#pragma once

// ============================================================================
//  ASL/Emulation/Chip8Disassembler.h
//  CHIP-8 指令反汇编 —— 覆盖标准 35 条指令与未知操作码回退
//
//  输出格式
//  --------------------------------------------------------------------------
//  * Decode：助记符大写（CLS/RET/JP/CALL/SE/SNE/LD/ADD/OR/AND/XOR/SUB/SHR/
//    SUBN/SHL/RND/DRW/SKP/SKNP），操作数使用 Vx、0xNN（字节）与 0xNNN（地址）；
//    未识别操作码输出助记符 DW 与 0xNNNN 操作数；
//  * Format：<c>0xAAAA: OOOO  MNEMONIC operands</c>（地址与操作码补足 4 位十六进制）；
//  * DecodeAt / Disassemble：从 Chip8 内存按大端读取 2 字节指令，越界地址返回
//    DW 0x0000 且 Known=false。
// ============================================================================

#include "../String.h"
#include "Chip8.h"

namespace ASL::Emulation
{
    /// <summary>一条已解码的 CHIP-8 指令。</summary>
    struct Chip8Instruction final
    {
        /// <summary>指令所在内存地址。</summary>
        UInt16 Address = 0;
        /// <summary>16 位原始操作码。</summary>
        UInt16 Opcode = 0;
        /// <summary>助记符（未知时为 DW）。</summary>
        String Mnemonic;
        /// <summary>操作数文本（无操作数时为空）。</summary>
        String Operands;
        /// <summary>是否为已识别的标准指令。</summary>
        bool Known = false;
    };

    /// <summary>CHIP-8 指令解码与反汇编器。</summary>
    class Chip8Disassembler final
    {
    public:
        /// <summary>解码 16 位操作码为助记符与操作数。</summary>
        /// <param name="opcode">操作码。</param>
        /// <param name="mnemonic">输出：助记符。</param>
        /// <param name="operands">输出：操作数文本（无操作数为空）。</param>
        /// <param name="known">可选输出：是否为标准指令。</param>
        static void Decode(UInt16 opcode, String& mnemonic, String& operands,
                           bool* known = nullptr)
        {
            mnemonic.Clear();
            operands.Clear();
            bool recognized = true;
            const UInt16 nnn = static_cast<UInt16>(opcode & 0x0FFFu);
            const UInt8 x = static_cast<UInt8>((opcode >> 8) & 0x0Fu);
            const UInt8 y = static_cast<UInt8>((opcode >> 4) & 0x0Fu);
            const UInt8 nn = static_cast<UInt8>(opcode & 0x00FFu);
            const UInt8 n = static_cast<UInt8>(opcode & 0x000Fu);
            switch (static_cast<UInt8>(opcode >> 12))
            {
            case 0x0:
                if (opcode == 0x00E0) { mnemonic = String("CLS"); }
                else if (opcode == 0x00EE) { mnemonic = String("RET"); }
                else
                {
                    mnemonic = String("SYS");
                    operands = Hex(nnn, 3);
                }
                break;
            case 0x1:
                mnemonic = String("JP");
                operands = Hex(nnn, 3);
                break;
            case 0x2:
                mnemonic = String("CALL");
                operands = Hex(nnn, 3);
                break;
            case 0x3:
                mnemonic = String("SE");
                operands = Register(x) + String(", ") + Hex(nn, 2);
                break;
            case 0x4:
                mnemonic = String("SNE");
                operands = Register(x) + String(", ") + Hex(nn, 2);
                break;
            case 0x5:
                if (n == 0)
                {
                    mnemonic = String("SE");
                    operands = Register(x) + String(", ") + Register(y);
                }
                else { recognized = false; }
                break;
            case 0x6:
                mnemonic = String("LD");
                operands = Register(x) + String(", ") + Hex(nn, 2);
                break;
            case 0x7:
                mnemonic = String("ADD");
                operands = Register(x) + String(", ") + Hex(nn, 2);
                break;
            case 0x8:
                switch (n)
                {
                case 0x0: mnemonic = String("LD"); operands = Register(x) + String(", ") + Register(y); break;
                case 0x1: mnemonic = String("OR"); operands = Register(x) + String(", ") + Register(y); break;
                case 0x2: mnemonic = String("AND"); operands = Register(x) + String(", ") + Register(y); break;
                case 0x3: mnemonic = String("XOR"); operands = Register(x) + String(", ") + Register(y); break;
                case 0x4: mnemonic = String("ADD"); operands = Register(x) + String(", ") + Register(y); break;
                case 0x5: mnemonic = String("SUB"); operands = Register(x) + String(", ") + Register(y); break;
                case 0x6: mnemonic = String("SHR"); operands = Register(x) + String(", ") + Register(y); break;
                case 0x7: mnemonic = String("SUBN"); operands = Register(x) + String(", ") + Register(y); break;
                case 0xE: mnemonic = String("SHL"); operands = Register(x) + String(", ") + Register(y); break;
                default: recognized = false; break;
                }
                break;
            case 0x9:
                if (n == 0)
                {
                    mnemonic = String("SNE");
                    operands = Register(x) + String(", ") + Register(y);
                }
                else { recognized = false; }
                break;
            case 0xA:
                mnemonic = String("LD");
                operands = String("I, ") + Hex(nnn, 3);
                break;
            case 0xB:
                mnemonic = String("JP");
                operands = String("V0, ") + Hex(nnn, 3);
                break;
            case 0xC:
                mnemonic = String("RND");
                operands = Register(x) + String(", ") + Hex(nn, 2);
                break;
            case 0xD:
                mnemonic = String("DRW");
                operands = Register(x) + String(", ") + Register(y) + String(", ") +
                           Hex(static_cast<UInt16>(n), 1);
                break;
            case 0xE:
                if (nn == 0x9E)
                {
                    mnemonic = String("SKP");
                    operands = Register(x);
                }
                else if (nn == 0xA1)
                {
                    mnemonic = String("SKNP");
                    operands = Register(x);
                }
                else { recognized = false; }
                break;
            case 0xF:
                switch (nn)
                {
                case 0x07: mnemonic = String("LD"); operands = Register(x) + String(", DT"); break;
                case 0x0A: mnemonic = String("LD"); operands = Register(x) + String(", K"); break;
                case 0x15: mnemonic = String("LD"); operands = String("DT, ") + Register(x); break;
                case 0x18: mnemonic = String("LD"); operands = String("ST, ") + Register(x); break;
                case 0x1E: mnemonic = String("ADD"); operands = String("I, ") + Register(x); break;
                case 0x29: mnemonic = String("LD"); operands = String("F, ") + Register(x); break;
                case 0x33: mnemonic = String("LD"); operands = String("B, ") + Register(x); break;
                case 0x55: mnemonic = String("LD"); operands = String("[I], ") + Register(x); break;
                case 0x65: mnemonic = String("LD"); operands = Register(x) + String(", [I]"); break;
                default: recognized = false; break;
                }
                break;
            default:
                recognized = false;
                break;
            }
            if (!recognized)
            {
                mnemonic = String("DW");
                operands = Hex(opcode, 4);
            }
            if (known != nullptr) { *known = recognized; }
        }

        /// <summary>把一条指令格式化为带地址与原始码的文本行（无末尾换行）。</summary>
        /// <param name="address">指令地址。</param>
        /// <param name="opcode">操作码。</param>
        /// <returns>形如 "0x0200: 6A05  LD V10, 0x05" 的文本。</returns>
        [[nodiscard]] static String Format(UInt16 address, UInt16 opcode)
        {
            String mnemonic;
            String operands;
            Decode(opcode, mnemonic, operands);
            String line(Hex(address, 4));
            line.Append(String(": "));
            line.Append(HexDigits(opcode, 4));
            line.Append(String("  "));
            line.Append(mnemonic);
            if (!operands.IsEmpty())
            {
                line.PushBack(' ');
                line.Append(operands);
            }
            return line;
        }

        /// <summary>从 CHIP-8 内存读取并解码指定地址的指令。</summary>
        /// <param name="chip">模拟器实例（只读取内存）。</param>
        /// <param name="address">指令地址。</param>
        /// <returns>解码结果；越界时返回 DW 0x0000 且 Known=false。</returns>
        [[nodiscard]] static Chip8Instruction DecodeAt(const Chip8& chip, UInt16 address)
        {
            Chip8Instruction instruction;
            instruction.Address = address;
            if (static_cast<SizeType>(address) + 1 >= Chip8::MemorySize)
            {
                instruction.Mnemonic = String("DW");
                instruction.Operands = String("0x0000");
                instruction.Known = false;
                return instruction;
            }
            instruction.Opcode = static_cast<UInt16>(
                (static_cast<UInt16>(chip.ReadMemory(address)) << 8) |
                static_cast<UInt16>(chip.ReadMemory(static_cast<UInt16>(address + 1))));
            bool known = false;
            Decode(instruction.Opcode, instruction.Mnemonic, instruction.Operands, &known);
            instruction.Known = known;
            return instruction;
        }

        /// <summary>反汇编内存区间（每行一条，末尾换行）。</summary>
        /// <param name="chip">模拟器实例。</param>
        /// <param name="start">起始地址。</param>
        /// <param name="count">最多解码的指令条数。</param>
        /// <returns>多行文本；区间无效或 count 为 0 时为空的。</returns>
        [[nodiscard]] static String Disassemble(const Chip8& chip, UInt16 start, SizeType count)
        {
            String text;
            for (SizeType i = 0; i < count; ++i)
            {
                const SizeType address = static_cast<SizeType>(start) + i * 2;
                if (address + 1 >= Chip8::MemorySize) { break; }
                const UInt16 opcode = static_cast<UInt16>(
                    (static_cast<UInt16>(chip.ReadMemory(static_cast<UInt16>(address))) << 8) |
                    static_cast<UInt16>(chip.ReadMemory(static_cast<UInt16>(address + 1))));
                text.Append(Format(static_cast<UInt16>(address), opcode));
                text.PushBack('\n');
            }
            return text;
        }

    private:
        /// <summary>格式化 V 寄存器操作数。</summary>
        /// <param name="index">寄存器编号 0..15。</param>
        /// <returns>形如 "V10" 的文本。</returns>
        [[nodiscard]] static String Register(UInt8 index)
        {
            String text("V");
            AppendDecimal(text, index);
            return text;
        }

        /// <summary>格式化 0x 前缀的定宽大写十六进制。</summary>
        /// <param name="value">数值。</param>
        /// <param name="digits">最小位数。</param>
        /// <returns>十六进制文本。</returns>
        [[nodiscard]] static String Hex(UInt16 value, SizeType digits)
        {
            return String("0x") + HexDigits(value, digits);
        }

        /// <summary>格式化无前缀的定宽大写十六进制数字。</summary>
        /// <param name="value">数值。</param>
        /// <param name="digits">最小位数。</param>
        /// <returns>十六进制数字文本。</returns>
        [[nodiscard]] static String HexDigits(UInt16 value, SizeType digits)
        {
            String text;
            const char* table = "0123456789ABCDEF";
            for (SizeType shift = digits; shift > 0; --shift)
            {
                text.PushBack(table[(value >> ((shift - 1) * 4)) & 0xFu]);
            }
            return text;
        }

        /// <summary>追加无符号十进制整数。</summary>
        /// <param name="output">目标文本。</param>
        /// <param name="value">数值。</param>
        static void AppendDecimal(String& output, UInt8 value)
        {
            char buffer[4];
            int count = 0;
            UInt8 current = value;
            do
            {
                buffer[count++] = static_cast<char>('0' + current % 10);
                current = static_cast<UInt8>(current / 10);
            } while (current > 0);
            while (count > 0) { output.PushBack(buffer[--count]); }
        }
    };
}  // namespace ASL::Emulation
