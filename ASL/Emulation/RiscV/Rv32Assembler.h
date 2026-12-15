#pragma once

// ============================================================================
//  ASL/Emulation/RiscV/Rv32Assembler.h
//  RV32IM 两遍式文本汇编器（源码 -> 机器码字序列）
//
//  定位
//  --------------------------------------------------------------------------
//  `Rv32Encoder` 是"位域拼装原语"，调用方仍要自己算标签、拆操作数、选助记符；
//  本文件在它之上补一层**最小可用的汇编语法**，让测试程序和代码生成结果可以
//  用可读文本维护，再交给 `Rv32Cpu` 执行或 `Rv32ElfWriter` 打成 ELF。
//
//  语法（每一条都是刻意收敛的）
//  --------------------------------------------------------------------------
//    * 标签：`名称:`，允许与指令同行，也允许连续多个；名称由字母/数字/`_`/`.`/`$`
//      组成且不以数字开头，最长 63 字节；重复定义报 `DuplicateLabel`；
//    * 注释：`#`、`;` 或 `//` 直到行尾；
//    * 寄存器：`x0`..`x31` 与 ABI 别名（zero/ra/sp/gp/tp/t0-t6/s0-s11/a0-a7），
//      大小写不敏感；
//    * 立即数：十进制、`0x` 十六进制、`0b` 二进制，允许前导 `+`/`-`；
//    * 访存：`lw rd, 8(sp)` / `lw rd, (sp)`（偏移可省略）；
//    * 分支/跳转目标：标签名，或**相对本条指令地址**的有符号字节偏移
//      （与 GNU as 的"绝对地址表达式"不同，这里明确按相对偏移解释）；
//    * 不支持：伪指令之外的数据指示符（`.word`/`.byte`/`.org`/`.align`）、
//      宏、局部数字标签、重定位。数据段请交给 `Rv32ElfWriter` 直接给出字节。
//
//  伪指令
//  --------------------------------------------------------------------------
//  `nop` `mv` `not` `neg` `seqz` `snez` `sltz` `sgtz` `li`（仅 12 位有符号
//  范围）`j` `jr` `ret` `beqz` `bnez` `blez` `bgez` `bltz` `bgtz` `bgt` `ble`
//  `bgtu` `bleu`；`jal`/`jalr` 的单操作数形式分别按 `jal ra,目标` /
//  `jalr ra, rs, 0` 展开。`li` 超出范围**显式报错**而不自动展开成两条指令：
//  自动展开会改变第一遍的行长度推断，是"两遍不一致"这类缺陷的高发点。
//
//  两遍结构
//  --------------------------------------------------------------------------
//  第一遍只认标签与行首 token，统计字节偏移（所有指令定长 4 字节）；第二遍
//  解析操作数并编码。这样第一遍不需要理解立即数，也就不会出现"第一遍按 1 条
//  计、第二遍按 2 条编"的尺寸错位。
//
//  性能与内存
//  --------------------------------------------------------------------------
//  * 输出写入调用方缓冲区，本文件不堆分配、不抛异常；
//  * 标签表是固定上限数组（256 项），标签名直接指向源文本，不做复制；
//  * 助记符匹配是对固定字面量的逐字符比较，汇编只在启动时发生一次。
// ============================================================================

#include "../../Core/Types.h"
#include "Rv32Encoder.h"

#include <cstring>

namespace ASL::Emulation::RiscV
{
    /// <summary>汇编错误码。</summary>
    enum class Rv32AsmError : UInt8
    {
        /// <summary>汇编成功。</summary>
        None = 0,
        /// <summary>无法识别的助记符（或行首不是合法标识符）。</summary>
        UnknownMnemonic,
        /// <summary>操作数形式错误（缺逗号、括号不匹配、尾随多余字符等）。</summary>
        BadOperand,
        /// <summary>需要寄存器的地方给了非法寄存器名或越界编号。</summary>
        InvalidRegister,
        /// <summary>立即数超出所处字段的表示范围（含移位量不在 0..31）。</summary>
        ImmediateOutOfRange,
        /// <summary>分支/跳转目标引用了未定义的标签。</summary>
        UnknownLabel,
        /// <summary>标签重复定义。</summary>
        DuplicateLabel,
        /// <summary>标签数量超过 256 项上限。</summary>
        TooManyLabels,
        /// <summary>指令数量超过 16384 条上限。</summary>
        TooManyInstructions,
        /// <summary>标签名超过 63 字节。</summary>
        LabelTooLong,
        /// <summary>分支/跳转相对偏移超出字段范围。</summary>
        OffsetOutOfRange,
        /// <summary>分支/跳转目标不是 2 字节对齐。</summary>
        UnalignedTarget,
        /// <summary>调用方输出缓冲区容不下汇编结果。</summary>
        OutputTooSmall
    };

    namespace AsmDetail
    {
        /// <summary>标签表容量。</summary>
        inline constexpr UInt32 MaxLabels = 256;
        /// <summary>指令条数上限。</summary>
        inline constexpr UInt32 MaxInstructions = 16384;
        /// <summary>标签名最大字节数。</summary>
        inline constexpr UInt32 MaxLabelLength = 63;

        /// <summary>行内解析游标。</summary>
        struct Cursor final
        {
            /// <summary>当前位置。</summary>
            const char* P = nullptr;
            /// <summary>本行结束位置（不含换行符）。</summary>
            const char* End = nullptr;
        };

        /// <summary>一个标签定义。</summary>
        struct LabelEntry final
        {
            /// <summary>指向源文本内的名称起点。</summary>
            const char* Name = nullptr;
            /// <summary>名称字节数。</summary>
            UInt32 Length = 0;
            /// <summary>相对代码起点的字节偏移。</summary>
            UInt32 Offset = 0;
        };

        /// <summary>两遍共用状态。</summary>
        struct State final
        {
            /// <summary>标签表（前 LabelCount 项有效）。</summary>
            LabelEntry Labels[MaxLabels] = {};
            /// <summary>已登记标签数。</summary>
            UInt32 LabelCount = 0;
            /// <summary>当前行号（1 基）。</summary>
            UInt32 Line = 0;
            /// <summary>第一遍统计出的代码字节数。</summary>
            UInt32 CodeBytes = 0;
        };

        /// <summary>是否为行内空白（换行由行切分处理）。</summary>
        [[nodiscard]] inline bool IsSpace(char c) noexcept
        {
            return c == ' ' || c == '\t' || c == '\r' || c == '\v' || c == '\f';
        }

        /// <summary>是否为十进制数字。</summary>
        [[nodiscard]] inline bool IsDigit(char c) noexcept { return c >= '0' && c <= '9'; }

        /// <summary>是否为十六进制数字。</summary>
        [[nodiscard]] inline bool IsHex(char c) noexcept
        {
            return IsDigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
        }

        /// <summary>十六进制字符值；非法返回 -1。</summary>
        [[nodiscard]] inline int HexValue(char c) noexcept
        {
            if (c >= '0' && c <= '9')
            {
                return c - '0';
            }
            if (c >= 'a' && c <= 'f')
            {
                return c - 'a' + 10;
            }
            if (c >= 'A' && c <= 'F')
            {
                return c - 'A' + 10;
            }
            return -1;
        }

        /// <summary>转小写。</summary>
        [[nodiscard]] inline char ToLower(char c) noexcept
        {
            return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
        }

        /// <summary>标识符起始字符。</summary>
        [[nodiscard]] inline bool IsIdentStart(char c) noexcept
        {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '.' || c == '$';
        }

        /// <summary>标识符后续字符。</summary>
        [[nodiscard]] inline bool IsIdentChar(char c) noexcept { return IsIdentStart(c) || IsDigit(c); }

        /// <summary>跳过行内空白。</summary>
        inline void SkipSpaces(Cursor& cursor) noexcept
        {
            while (cursor.P < cursor.End && IsSpace(*cursor.P))
            {
                ++cursor.P;
            }
        }

        /// <summary>当前位置是否开始一段注释。</summary>
        [[nodiscard]] inline bool IsCommentStart(const Cursor& cursor) noexcept
        {
            if (cursor.P >= cursor.End)
            {
                return false;
            }
            const char c = *cursor.P;
            if (c == '#' || c == ';')
            {
                return true;
            }
            return c == '/' && cursor.P + 1 < cursor.End && cursor.P[1] == '/';
        }

        /// <summary>解析一个标识符（不移动游标到终止字符之后的部分）。</summary>
        /// <param name="cursor">游标。</param>
        /// <param name="name">输出：名称起点。</param>
        /// <param name="length">输出：名称字节数。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] inline bool ParseIdentifier(Cursor& cursor, const char*& name, UInt32& length) noexcept
        {
            SkipSpaces(cursor);
            if (cursor.P >= cursor.End || !IsIdentStart(*cursor.P))
            {
                return false;
            }
            name = cursor.P;
            ++cursor.P;
            while (cursor.P < cursor.End && IsIdentChar(*cursor.P))
            {
                ++cursor.P;
            }
            length = static_cast<UInt32>(cursor.P - name);
            return true;
        }

        /// <summary>按名称查找标签。</summary>
        /// <param name="state">汇编状态。</param>
        /// <param name="name">名称起点。</param>
        /// <param name="length">名称字节数。</param>
        /// <param name="offset">输出：标签的字节偏移。</param>
        /// <returns>找到返回 None，否则 UnknownLabel。</returns>
        [[nodiscard]] inline Rv32AsmError FindLabel(const State& state, const char* name, UInt32 length,
                                                    UInt32& offset) noexcept
        {
            for (UInt32 i = 0; i < state.LabelCount; ++i)
            {
                const LabelEntry& label = state.Labels[i];
                if (label.Length == length && std::memcmp(label.Name, name, length) == 0)
                {
                    offset = label.Offset;
                    return Rv32AsmError::None;
                }
            }
            return Rv32AsmError::UnknownLabel;
        }

        /// <summary>ABI 寄存器名（下标即寄存器编号）。</summary>
        inline constexpr const char* kAbiNames[32] = {
            "zero", "ra", "sp",  "gp",  "tp", "t0", "t1", "t2",  "s0", "s1", "a0",
            "a1",   "a2", "a3",  "a4",  "a5", "a6", "a7", "s2",  "s3", "s4", "s5",
            "s6",   "s7", "s8",  "s9",  "s10", "s11", "t3", "t4", "t5", "t6"};

        /// <summary>寄存器名查表（x0..x31 或 ABI 别名，大小写不敏感）。</summary>
        [[nodiscard]] inline bool LookupRegister(const char* text, UInt32 length, UInt32& reg) noexcept
        {
            if (length >= 2 && (text[0] == 'x' || text[0] == 'X'))
            {
                UInt32 value = 0;
                for (UInt32 i = 1; i < length; ++i)
                {
                    if (!IsDigit(text[i]))
                    {
                        return false;
                    }
                    value = value * 10u + static_cast<UInt32>(text[i] - '0');
                    if (value > 31u)
                    {
                        return false;
                    }
                }
                reg = value;
                return true;
            }

            for (UInt32 i = 0; i < 32u; ++i)
            {
                const char* name = kAbiNames[i];
                UInt32 j = 0;
                for (; j < length; ++j)
                {
                    if (name[j] == '\0' || ToLower(text[j]) != name[j])
                    {
                        break;
                    }
                }
                if (j == length && name[j] == '\0')
                {
                    reg = i;
                    return true;
                }
            }
            return false;
        }

        /// <summary>解析寄存器操作数。</summary>
        [[nodiscard]] inline bool ParseRegister(Cursor& cursor, UInt32& reg) noexcept
        {
            SkipSpaces(cursor);
            const char* start = cursor.P;
            while (cursor.P < cursor.End && IsIdentChar(*cursor.P))
            {
                ++cursor.P;
            }
            const UInt32 length = static_cast<UInt32>(cursor.P - start);
            if (length == 0)
            {
                return false;
            }
            if (!LookupRegister(start, length, reg))
            {
                cursor.P = start;
                return false;
            }
            return true;
        }

        /// <summary>解析一个整数（十进制/0x/0b，可带符号）。超出 32 位范围时饱和。</summary>
        /// <param name="cursor">游标；成功时前进到数字之后。</param>
        /// <param name="value">输出：有符号值。</param>
        /// <returns>是否成功解析出至少一位数字。</returns>
        [[nodiscard]] inline bool ParseNumber(Cursor& cursor, Int64& value) noexcept
        {
            SkipSpaces(cursor);
            const char* start = cursor.P;
            bool negative = false;
            if (cursor.P < cursor.End && (*cursor.P == '+' || *cursor.P == '-'))
            {
                negative = *cursor.P == '-';
                ++cursor.P;
            }

            UInt64 magnitude = 0;
            bool any = false;
            const bool hex = cursor.P + 1 < cursor.End && cursor.P[0] == '0' &&
                             (cursor.P[1] == 'x' || cursor.P[1] == 'X');
            const bool binary = cursor.P + 1 < cursor.End && cursor.P[0] == '0' &&
                                (cursor.P[1] == 'b' || cursor.P[1] == 'B');

            if (hex || binary)
            {
                cursor.P += 2;
                while (cursor.P < cursor.End)
                {
                    const int digit = hex ? HexValue(*cursor.P) : ((*cursor.P == '0' || *cursor.P == '1')
                                                                       ? (*cursor.P - '0')
                                                                       : -1);
                    if (digit < 0)
                    {
                        break;
                    }
                    if (magnitude <= 0xFFFFFFFFull)
                    {
                        magnitude = magnitude * (hex ? 16ull : 2ull) + static_cast<UInt64>(digit);
                    }
                    ++cursor.P;
                    any = true;
                }
            }
            else
            {
                while (cursor.P < cursor.End && IsDigit(*cursor.P))
                {
                    if (magnitude <= 0xFFFFFFFFull)
                    {
                        magnitude = magnitude * 10ull + static_cast<UInt64>(*cursor.P - '0');
                    }
                    ++cursor.P;
                    any = true;
                }
            }

            if (!any)
            {
                cursor.P = start;
                return false;
            }
            value = negative ? -static_cast<Int64>(magnitude) : static_cast<Int64>(magnitude);
            return true;
        }

        /// <summary>要求一个逗号。</summary>
        [[nodiscard]] inline Rv32AsmError ExpectComma(Cursor& cursor) noexcept
        {
            SkipSpaces(cursor);
            if (cursor.P >= cursor.End || *cursor.P != ',')
            {
                return Rv32AsmError::BadOperand;
            }
            ++cursor.P;
            return Rv32AsmError::None;
        }

        /// <summary>解析寄存器操作数，失败报 InvalidRegister。</summary>
        [[nodiscard]] inline Rv32AsmError ParseRegisterOperand(Cursor& cursor, UInt32& reg) noexcept
        {
            return ParseRegister(cursor, reg) ? Rv32AsmError::None : Rv32AsmError::InvalidRegister;
        }

        /// <summary>解析两个寄存器操作数。</summary>
        [[nodiscard]] inline Rv32AsmError ParseTwoRegisters(Cursor& cursor, UInt32& first, UInt32& second) noexcept
        {
            Rv32AsmError error = ParseRegisterOperand(cursor, first);
            if (error != Rv32AsmError::None)
            {
                return error;
            }
            error = ExpectComma(cursor);
            if (error != Rv32AsmError::None)
            {
                return error;
            }
            return ParseRegisterOperand(cursor, second);
        }

        /// <summary>解析三个寄存器操作数。</summary>
        [[nodiscard]] inline Rv32AsmError ParseThreeRegisters(Cursor& cursor, UInt32& first, UInt32& second,
                                                              UInt32& third) noexcept
        {
            Rv32AsmError error = ParseTwoRegisters(cursor, first, second);
            if (error != Rv32AsmError::None)
            {
                return error;
            }
            error = ExpectComma(cursor);
            if (error != Rv32AsmError::None)
            {
                return error;
            }
            return ParseRegisterOperand(cursor, third);
        }

        /// <summary>解析内存操作数：可省略的偏移 + `(基址寄存器)`。</summary>
        [[nodiscard]] inline Rv32AsmError ParseMemoryOperand(Cursor& cursor, UInt32& base, Int64& offset) noexcept
        {
            SkipSpaces(cursor);
            offset = 0;
            Cursor probe = cursor;
            Int64 value = 0;
            if (ParseNumber(probe, value))
            {
                cursor = probe;
                offset = value;
            }
            SkipSpaces(cursor);
            if (cursor.P >= cursor.End || *cursor.P != '(')
            {
                return Rv32AsmError::BadOperand;
            }
            ++cursor.P;
            Rv32AsmError error = ParseRegisterOperand(cursor, base);
            if (error != Rv32AsmError::None)
            {
                return error;
            }
            SkipSpaces(cursor);
            if (cursor.P >= cursor.End || *cursor.P != ')')
            {
                return Rv32AsmError::BadOperand;
            }
            ++cursor.P;
            return Rv32AsmError::None;
        }

        /// <summary>12 位有符号立即数范围检查。</summary>
        [[nodiscard]] inline bool Fits12(Int64 value) noexcept { return value >= -2048 && value <= 2047; }

        /// <summary>解析并校验 I/S 型 12 位立即数。</summary>
        [[nodiscard]] inline Rv32AsmError ParseImmediate12(Cursor& cursor, Int64& value) noexcept
        {
            if (!ParseNumber(cursor, value))
            {
                return Rv32AsmError::BadOperand;
            }
            return Fits12(value) ? Rv32AsmError::None : Rv32AsmError::ImmediateOutOfRange;
        }

        /// <summary>校验并编码一条分支指令。</summary>
        [[nodiscard]] inline Rv32AsmError EncodeBranch(UInt32 rs1, UInt32 rs2, UInt32 funct3, Int64 delta,
                                                       UInt32& word) noexcept
        {
            if (delta < -4096 || delta > 4094)
            {
                return Rv32AsmError::OffsetOutOfRange;
            }
            if ((delta & 1) != 0)
            {
                return Rv32AsmError::UnalignedTarget;
            }
            word = Encoder::B(static_cast<UInt32>(delta), rs2, rs1, funct3, 0x63u);
            return Rv32AsmError::None;
        }

        /// <summary>校验并编码一条 JAL 指令。</summary>
        [[nodiscard]] inline Rv32AsmError EncodeJump(UInt32 rd, Int64 delta, UInt32& word) noexcept
        {
            if (delta < -1048576 || delta > 1048574)
            {
                return Rv32AsmError::OffsetOutOfRange;
            }
            if ((delta & 1) != 0)
            {
                return Rv32AsmError::UnalignedTarget;
            }
            word = Encoder::Jal(rd, static_cast<UInt32>(delta));
            return Rv32AsmError::None;
        }

        /// <summary>解析分支/跳转目标：数字按相对字节偏移，否则按标签。</summary>
        [[nodiscard]] inline Rv32AsmError ParseTarget(const State& state, Cursor& cursor, UInt32 currentOffset,
                                                      Int64& delta) noexcept
        {
            SkipSpaces(cursor);
            Cursor probe = cursor;
            Int64 value = 0;
            if (ParseNumber(probe, value))
            {
                cursor = probe;
                delta = value;
                return Rv32AsmError::None;
            }

            const char* name = nullptr;
            UInt32 length = 0;
            if (!ParseIdentifier(cursor, name, length))
            {
                return Rv32AsmError::BadOperand;
            }
            UInt32 labelOffset = 0;
            Rv32AsmError error = FindLabel(state, name, length, labelOffset);
            if (error != Rv32AsmError::None)
            {
                return error;
            }
            delta = static_cast<Int64>(labelOffset) - static_cast<Int64>(currentOffset);
            return Rv32AsmError::None;
        }

        /// <summary>编码形式分类。</summary>
        enum class AsmForm : UInt8
        {
            /// <summary>R 型：rd, rs1, rs2。</summary>
            R,
            /// <summary>I 型算术：rd, rs1, imm12。</summary>
            I,
            /// <summary>移位立即数：rd, rs1, 0..31。</summary>
            Shift,
            /// <summary>LOAD：rd, off(rs1)。</summary>
            Load,
            /// <summary>STORE：rs2, off(rs1)。</summary>
            Store,
            /// <summary>分支：rs1, rs2, 目标。</summary>
            Branch,
            /// <summary>U 型：rd, imm20。</summary>
            Upper,
            /// <summary>JAL：rd, 目标（或单操作数伪形式）。</summary>
            Jump,
            /// <summary>JALR：rd, off(rs1) / rd, rs1, imm / 单寄存器伪形式。</summary>
            JumpReg,
            /// <summary>FENCE / FENCE.I：无操作数。</summary>
            Fence,
            /// <summary>ECALL / EBREAK：无操作数。</summary>
            System
        };

        /// <summary>基础指令描述表项。</summary>
        struct AsmSpec final
        {
            /// <summary>小写助记符。</summary>
            const char* Name;
            /// <summary>编码形式。</summary>
            AsmForm Form;
            /// <summary>funct3（无意义的形式填 0）。</summary>
            UInt8 Funct3;
            /// <summary>funct7（仅 R/Shift 使用）。</summary>
            UInt8 Funct7;
            /// <summary>主操作码。</summary>
            UInt8 Opcode;
        };

        /// <summary>基础指令表（不含伪指令）。</summary>
        inline constexpr AsmSpec kSpecs[] = {
            {"lui", AsmForm::Upper, 0, 0, 0x37},      {"auipc", AsmForm::Upper, 0, 0, 0x17},
            {"jal", AsmForm::Jump, 0, 0, 0x6F},       {"jalr", AsmForm::JumpReg, 0, 0, 0x67},
            {"beq", AsmForm::Branch, 0, 0, 0x63},     {"bne", AsmForm::Branch, 1, 0, 0x63},
            {"blt", AsmForm::Branch, 4, 0, 0x63},     {"bge", AsmForm::Branch, 5, 0, 0x63},
            {"bltu", AsmForm::Branch, 6, 0, 0x63},    {"bgeu", AsmForm::Branch, 7, 0, 0x63},
            {"lb", AsmForm::Load, 0, 0, 0x03},        {"lh", AsmForm::Load, 1, 0, 0x03},
            {"lw", AsmForm::Load, 2, 0, 0x03},        {"lbu", AsmForm::Load, 4, 0, 0x03},
            {"lhu", AsmForm::Load, 5, 0, 0x03},       {"sb", AsmForm::Store, 0, 0, 0x23},
            {"sh", AsmForm::Store, 1, 0, 0x23},       {"sw", AsmForm::Store, 2, 0, 0x23},
            {"addi", AsmForm::I, 0, 0, 0x13},         {"slti", AsmForm::I, 2, 0, 0x13},
            {"sltiu", AsmForm::I, 3, 0, 0x13},        {"xori", AsmForm::I, 4, 0, 0x13},
            {"ori", AsmForm::I, 6, 0, 0x13},          {"andi", AsmForm::I, 7, 0, 0x13},
            {"slli", AsmForm::Shift, 1, 0x00, 0x13},  {"srli", AsmForm::Shift, 5, 0x00, 0x13},
            {"srai", AsmForm::Shift, 5, 0x20, 0x13},  {"add", AsmForm::R, 0, 0x00, 0x33},
            {"sub", AsmForm::R, 0, 0x20, 0x33},       {"sll", AsmForm::R, 1, 0x00, 0x33},
            {"slt", AsmForm::R, 2, 0x00, 0x33},       {"sltu", AsmForm::R, 3, 0x00, 0x33},
            {"xor", AsmForm::R, 4, 0x00, 0x33},       {"srl", AsmForm::R, 5, 0x00, 0x33},
            {"sra", AsmForm::R, 5, 0x20, 0x33},       {"or", AsmForm::R, 6, 0x00, 0x33},
            {"and", AsmForm::R, 7, 0x00, 0x33},       {"mul", AsmForm::R, 0, 0x01, 0x33},
            {"mulh", AsmForm::R, 1, 0x01, 0x33},      {"mulhsu", AsmForm::R, 2, 0x01, 0x33},
            {"mulhu", AsmForm::R, 3, 0x01, 0x33},     {"div", AsmForm::R, 4, 0x01, 0x33},
            {"divu", AsmForm::R, 5, 0x01, 0x33},      {"rem", AsmForm::R, 6, 0x01, 0x33},
            {"remu", AsmForm::R, 7, 0x01, 0x33},      {"fence", AsmForm::Fence, 0, 0, 0x0F},
            {"fence.i", AsmForm::Fence, 1, 0, 0x0F},  {"ecall", AsmForm::System, 0, 0, 0x73},
            {"ebreak", AsmForm::System, 1, 0, 0x73},
        };

        /// <summary>大小写不敏感地比较助记符与字面量。</summary>
        [[nodiscard]] inline bool MnemonicEquals(const char* text, UInt32 length, const char* literal) noexcept
        {
            for (UInt32 i = 0; i < length; ++i)
            {
                if (literal[i] == '\0' || ToLower(text[i]) != literal[i])
                {
                    return false;
                }
            }
            return literal[length] == '\0';
        }
    }  // namespace AsmDetail

    /// <summary>RV32IM 两遍式文本汇编器。</summary>
    class Rv32Assembler final
    {
    public:
        /// <summary>标签表容量。</summary>
        static constexpr UInt32 MaxLabels = AsmDetail::MaxLabels;
        /// <summary>指令条数上限。</summary>
        static constexpr UInt32 MaxInstructions = AsmDetail::MaxInstructions;
        /// <summary>标签名最大字节数。</summary>
        static constexpr UInt32 MaxLabelLength = AsmDetail::MaxLabelLength;

        /// <summary>把文本源码汇编成 32 位指令字序列。</summary>
        /// <param name="source">源码起始地址；为空指针时报 BadOperand。</param>
        /// <param name="length">源码字节数（可含任意换行符，`\r` 视为空白）。</param>
        /// <param name="output">调用方提供的输出缓冲区，按指令顺序写 32 位小端无关的指令字。</param>
        /// <param name="outputCapacity">输出缓冲区可容纳的指令**条数**。</param>
        /// <param name="instructionCount">输出：成功时写入的指令条数；失败时为 0。</param>
        /// <param name="errorLine">可选输出：出错行号（1 基）；成功时为 0。</param>
        /// <returns>错误码；成功为 None。</returns>
        [[nodiscard]] static Rv32AsmError Assemble(const char* source, SizeType length, UInt32* output,
                                                   SizeType outputCapacity, SizeType& instructionCount,
                                                   UInt32* errorLine = nullptr) noexcept
        {
            instructionCount = 0;
            if (errorLine != nullptr)
            {
                *errorLine = 0;
            }
            if (source == nullptr)
            {
                return Rv32AsmError::BadOperand;
            }

            AsmDetail::State state;
            const char* const end = source + length;

            // ---- 第一遍：登记标签、统计字节偏移 --------------------------------
            {
                const char* lineStart = source;
                while (lineStart < end)
                {
                    ++state.Line;
                    const char* lineEnd = lineStart;
                    while (lineEnd < end && *lineEnd != '\n')
                    {
                        ++lineEnd;
                    }

                    AsmDetail::Cursor cursor{lineStart, lineEnd};
                    while (true)
                    {
                        AsmDetail::SkipSpaces(cursor);
                        if (cursor.P >= cursor.End || AsmDetail::IsCommentStart(cursor))
                        {
                            break;
                        }
                        AsmDetail::Cursor probe = cursor;
                        const char* name = nullptr;
                        UInt32 nameLength = 0;
                        if (!AsmDetail::ParseIdentifier(probe, name, nameLength))
                        {
                            break;
                        }
                        AsmDetail::SkipSpaces(probe);
                        if (probe.P >= probe.End || *probe.P != ':')
                        {
                            break;
                        }
                        ++probe.P;

                        if (nameLength > MaxLabelLength)
                        {
                            if (errorLine != nullptr)
                            {
                                *errorLine = state.Line;
                            }
                            return Rv32AsmError::LabelTooLong;
                        }
                        UInt32 existing = 0;
                        if (AsmDetail::FindLabel(state, name, nameLength, existing) == Rv32AsmError::None)
                        {
                            if (errorLine != nullptr)
                            {
                                *errorLine = state.Line;
                            }
                            return Rv32AsmError::DuplicateLabel;
                        }
                        if (state.LabelCount >= MaxLabels)
                        {
                            if (errorLine != nullptr)
                            {
                                *errorLine = state.Line;
                            }
                            return Rv32AsmError::TooManyLabels;
                        }
                        state.Labels[state.LabelCount].Name = name;
                        state.Labels[state.LabelCount].Length = nameLength;
                        state.Labels[state.LabelCount].Offset = state.CodeBytes;
                        ++state.LabelCount;
                        cursor = probe;
                    }

                    AsmDetail::SkipSpaces(cursor);
                    if (cursor.P < cursor.End && !AsmDetail::IsCommentStart(cursor))
                    {
                        if (state.CodeBytes / 4u >= MaxInstructions)
                        {
                            if (errorLine != nullptr)
                            {
                                *errorLine = state.Line;
                            }
                            return Rv32AsmError::TooManyInstructions;
                        }
                        state.CodeBytes += 4u;
                    }

                    lineStart = (lineEnd < end) ? lineEnd + 1 : end;
                }
            }

            const SizeType needed = static_cast<SizeType>(state.CodeBytes / 4u);
            if (needed > outputCapacity || (needed > 0 && output == nullptr))
            {
                if (errorLine != nullptr)
                {
                    *errorLine = state.Line;
                }
                return Rv32AsmError::OutputTooSmall;
            }

            // ---- 第二遍：解析操作数并编码 --------------------------------------
            state.Line = 0;
            SizeType emitted = 0;
            const char* lineStart = source;
            while (lineStart < end)
            {
                ++state.Line;
                const char* lineEnd = lineStart;
                while (lineEnd < end && *lineEnd != '\n')
                {
                    ++lineEnd;
                }

                AsmDetail::Cursor cursor{lineStart, lineEnd};
                // 跳过标签定义（第一遍已登记）。
                while (true)
                {
                    AsmDetail::SkipSpaces(cursor);
                    if (cursor.P >= cursor.End || AsmDetail::IsCommentStart(cursor))
                    {
                        break;
                    }
                    AsmDetail::Cursor probe = cursor;
                    const char* name = nullptr;
                    UInt32 nameLength = 0;
                    if (!AsmDetail::ParseIdentifier(probe, name, nameLength))
                    {
                        break;
                    }
                    (void)name;
                    (void)nameLength;
                    AsmDetail::SkipSpaces(probe);
                    if (probe.P >= probe.End || *probe.P != ':')
                    {
                        break;
                    }
                    ++probe.P;
                    cursor = probe;
                }

                AsmDetail::SkipSpaces(cursor);
                if (cursor.P >= cursor.End || AsmDetail::IsCommentStart(cursor))
                {
                    lineStart = (lineEnd < end) ? lineEnd + 1 : end;
                    continue;
                }

                const char* mnemonic = nullptr;
                UInt32 mnemonicLength = 0;
                if (!AsmDetail::ParseIdentifier(cursor, mnemonic, mnemonicLength))
                {
                    if (errorLine != nullptr)
                    {
                        *errorLine = state.Line;
                    }
                    return Rv32AsmError::UnknownMnemonic;
                }

                UInt32 word = 0;
                const Rv32AsmError error =
                    EncodeInstruction(state, mnemonic, mnemonicLength, cursor,
                                      static_cast<UInt32>(emitted * 4u), word);
                if (error != Rv32AsmError::None)
                {
                    if (errorLine != nullptr)
                    {
                        *errorLine = state.Line;
                    }
                    instructionCount = 0;
                    return error;
                }

                AsmDetail::SkipSpaces(cursor);
                if (cursor.P < cursor.End && !AsmDetail::IsCommentStart(cursor))
                {
                    if (errorLine != nullptr)
                    {
                        *errorLine = state.Line;
                    }
                    instructionCount = 0;
                    return Rv32AsmError::BadOperand;
                }

                output[emitted] = word;
                ++emitted;
                lineStart = (lineEnd < end) ? lineEnd + 1 : end;
            }

            instructionCount = emitted;
            return Rv32AsmError::None;
        }

    private:
        /// <summary>别名 <c>Cursor</c>：等价于声明中的目标类型。</summary>
        using Cursor = AsmDetail::Cursor;
        /// <summary>别名 <c>State</c>：等价于声明中的目标类型。</summary>
        using State = AsmDetail::State;

        /// <summary>解析并编码一条指令（伪指令在此展开）。</summary>
        [[nodiscard]] static Rv32AsmError EncodeInstruction(const State& state, const char* mnemonic,
                                                            UInt32 length, Cursor& cursor, UInt32 currentOffset,
                                                            UInt32& word) noexcept
        {
            using namespace AsmDetail;

            // ---- 伪指令 --------------------------------------------------------
            if (MnemonicEquals(mnemonic, length, "nop"))
            {
                word = Encoder::Addi(0, 0, 0);
                return Rv32AsmError::None;
            }
            if (MnemonicEquals(mnemonic, length, "ret"))
            {
                word = Encoder::Jalr(0, 1, 0);
                return Rv32AsmError::None;
            }
            if (MnemonicEquals(mnemonic, length, "mv") || MnemonicEquals(mnemonic, length, "not") ||
                MnemonicEquals(mnemonic, length, "neg") || MnemonicEquals(mnemonic, length, "seqz") ||
                MnemonicEquals(mnemonic, length, "snez") || MnemonicEquals(mnemonic, length, "sltz") ||
                MnemonicEquals(mnemonic, length, "sgtz"))
            {
                UInt32 rd = 0;
                UInt32 rs = 0;
                Rv32AsmError error = ParseTwoRegisters(cursor, rd, rs);
                if (error != Rv32AsmError::None)
                {
                    return error;
                }
                if (MnemonicEquals(mnemonic, length, "mv"))
                {
                    word = Encoder::Addi(rd, rs, 0);
                }
                else if (MnemonicEquals(mnemonic, length, "not"))
                {
                    word = Encoder::Xori(rd, rs, 0xFFFu);
                }
                else if (MnemonicEquals(mnemonic, length, "neg"))
                {
                    word = Encoder::Sub(rd, 0, rs);
                }
                else if (MnemonicEquals(mnemonic, length, "seqz"))
                {
                    word = Encoder::Sltiu(rd, rs, 1);
                }
                else if (MnemonicEquals(mnemonic, length, "snez"))
                {
                    word = Encoder::Sltu(rd, 0, rs);
                }
                else if (MnemonicEquals(mnemonic, length, "sltz"))
                {
                    word = Encoder::Slt(rd, rs, 0);
                }
                else
                {
                    word = Encoder::Slt(rd, 0, rs);
                }
                return Rv32AsmError::None;
            }
            if (MnemonicEquals(mnemonic, length, "li"))
            {
                UInt32 rd = 0;
                Rv32AsmError error = ParseRegisterOperand(cursor, rd);
                if (error != Rv32AsmError::None)
                {
                    return error;
                }
                error = ExpectComma(cursor);
                if (error != Rv32AsmError::None)
                {
                    return error;
                }
                Int64 immediate = 0;
                error = ParseImmediate12(cursor, immediate);
                if (error != Rv32AsmError::None)
                {
                    return error;
                }
                word = Encoder::Addi(rd, 0, static_cast<UInt32>(immediate));
                return Rv32AsmError::None;
            }
            if (MnemonicEquals(mnemonic, length, "j") || MnemonicEquals(mnemonic, length, "jr"))
            {
                if (MnemonicEquals(mnemonic, length, "jr"))
                {
                    UInt32 rs = 0;
                    Rv32AsmError error = ParseRegisterOperand(cursor, rs);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    word = Encoder::Jalr(0, rs, 0);
                    return Rv32AsmError::None;
                }
                Int64 delta = 0;
                Rv32AsmError error = ParseTarget(state, cursor, currentOffset, delta);
                if (error != Rv32AsmError::None)
                {
                    return error;
                }
                return EncodeJump(0, delta, word);
            }
            if (MnemonicEquals(mnemonic, length, "beqz") || MnemonicEquals(mnemonic, length, "bnez") ||
                MnemonicEquals(mnemonic, length, "blez") || MnemonicEquals(mnemonic, length, "bgez") ||
                MnemonicEquals(mnemonic, length, "bltz") || MnemonicEquals(mnemonic, length, "bgtz"))
            {
                UInt32 rs = 0;
                Rv32AsmError error = ParseRegisterOperand(cursor, rs);
                if (error != Rv32AsmError::None)
                {
                    return error;
                }
                error = ExpectComma(cursor);
                if (error != Rv32AsmError::None)
                {
                    return error;
                }
                Int64 delta = 0;
                error = ParseTarget(state, cursor, currentOffset, delta);
                if (error != Rv32AsmError::None)
                {
                    return error;
                }

                if (MnemonicEquals(mnemonic, length, "beqz"))
                {
                    return EncodeBranch(rs, 0, 0, delta, word);
                }
                if (MnemonicEquals(mnemonic, length, "bnez"))
                {
                    return EncodeBranch(rs, 0, 1, delta, word);
                }
                if (MnemonicEquals(mnemonic, length, "blez"))
                {
                    return EncodeBranch(0, rs, 5, delta, word);
                }
                if (MnemonicEquals(mnemonic, length, "bgez"))
                {
                    return EncodeBranch(rs, 0, 5, delta, word);
                }
                if (MnemonicEquals(mnemonic, length, "bltz"))
                {
                    return EncodeBranch(rs, 0, 4, delta, word);
                }
                return EncodeBranch(0, rs, 4, delta, word);  // bgtz
            }
            if (MnemonicEquals(mnemonic, length, "bgt") || MnemonicEquals(mnemonic, length, "ble") ||
                MnemonicEquals(mnemonic, length, "bgtu") || MnemonicEquals(mnemonic, length, "bleu"))
            {
                UInt32 rs1 = 0;
                UInt32 rs2 = 0;
                Rv32AsmError error = ParseTwoRegisters(cursor, rs1, rs2);
                if (error != Rv32AsmError::None)
                {
                    return error;
                }
                error = ExpectComma(cursor);
                if (error != Rv32AsmError::None)
                {
                    return error;
                }
                Int64 delta = 0;
                error = ParseTarget(state, cursor, currentOffset, delta);
                if (error != Rv32AsmError::None)
                {
                    return error;
                }

                if (MnemonicEquals(mnemonic, length, "bgt"))
                {
                    return EncodeBranch(rs2, rs1, 4, delta, word);
                }
                if (MnemonicEquals(mnemonic, length, "ble"))
                {
                    return EncodeBranch(rs2, rs1, 5, delta, word);
                }
                if (MnemonicEquals(mnemonic, length, "bgtu"))
                {
                    return EncodeBranch(rs2, rs1, 6, delta, word);
                }
                return EncodeBranch(rs2, rs1, 7, delta, word);  // bleu
            }

            // ---- 基础指令表 ----------------------------------------------------
            for (const AsmSpec& spec : kSpecs)
            {
                if (!MnemonicEquals(mnemonic, length, spec.Name))
                {
                    continue;
                }

                switch (spec.Form)
                {
                case AsmForm::R:
                {
                    UInt32 rd = 0;
                    UInt32 rs1 = 0;
                    UInt32 rs2 = 0;
                    const Rv32AsmError error = ParseThreeRegisters(cursor, rd, rs1, rs2);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    word = Encoder::R(spec.Funct7, rs2, rs1, spec.Funct3, rd, spec.Opcode);
                    return Rv32AsmError::None;
                }
                case AsmForm::I:
                {
                    UInt32 rd = 0;
                    UInt32 rs1 = 0;
                    Rv32AsmError error = ParseRegisterOperand(cursor, rd);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    error = ExpectComma(cursor);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    error = ParseRegisterOperand(cursor, rs1);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    error = ExpectComma(cursor);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    Int64 immediate = 0;
                    error = ParseImmediate12(cursor, immediate);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    word = Encoder::I(static_cast<UInt32>(immediate), rs1, spec.Funct3, rd, spec.Opcode);
                    return Rv32AsmError::None;
                }
                case AsmForm::Shift:
                {
                    UInt32 rd = 0;
                    UInt32 rs1 = 0;
                    Rv32AsmError error = ParseRegisterOperand(cursor, rd);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    error = ExpectComma(cursor);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    error = ParseRegisterOperand(cursor, rs1);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    error = ExpectComma(cursor);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    Int64 shift = 0;
                    if (!ParseNumber(cursor, shift))
                    {
                        return Rv32AsmError::BadOperand;
                    }
                    if (shift < 0 || shift > 31)
                    {
                        return Rv32AsmError::ImmediateOutOfRange;
                    }
                    const UInt32 immediate =
                        (static_cast<UInt32>(spec.Funct7) << 5) | static_cast<UInt32>(shift);
                    word = Encoder::I(immediate, rs1, spec.Funct3, rd, spec.Opcode);
                    return Rv32AsmError::None;
                }
                case AsmForm::Load:
                {
                    UInt32 rd = 0;
                    UInt32 base = 0;
                    Int64 offset = 0;
                    Rv32AsmError error = ParseRegisterOperand(cursor, rd);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    error = ExpectComma(cursor);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    error = ParseMemoryOperand(cursor, base, offset);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    if (!Fits12(offset))
                    {
                        return Rv32AsmError::ImmediateOutOfRange;
                    }
                    word = Encoder::I(static_cast<UInt32>(offset), base, spec.Funct3, rd, spec.Opcode);
                    return Rv32AsmError::None;
                }
                case AsmForm::Store:
                {
                    UInt32 rs2 = 0;
                    UInt32 base = 0;
                    Int64 offset = 0;
                    Rv32AsmError error = ParseRegisterOperand(cursor, rs2);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    error = ExpectComma(cursor);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    error = ParseMemoryOperand(cursor, base, offset);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    if (!Fits12(offset))
                    {
                        return Rv32AsmError::ImmediateOutOfRange;
                    }
                    word = Encoder::S(static_cast<UInt32>(offset), rs2, base, spec.Funct3, spec.Opcode);
                    return Rv32AsmError::None;
                }
                case AsmForm::Branch:
                {
                    UInt32 rs1 = 0;
                    UInt32 rs2 = 0;
                    Rv32AsmError error = ParseTwoRegisters(cursor, rs1, rs2);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    error = ExpectComma(cursor);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    Int64 delta = 0;
                    error = ParseTarget(state, cursor, currentOffset, delta);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    return EncodeBranch(rs1, rs2, spec.Funct3, delta, word);
                }
                case AsmForm::Upper:
                {
                    UInt32 rd = 0;
                    Rv32AsmError error = ParseRegisterOperand(cursor, rd);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    error = ExpectComma(cursor);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    Int64 immediate = 0;
                    if (!ParseNumber(cursor, immediate))
                    {
                        return Rv32AsmError::BadOperand;
                    }
                    if (immediate < -524288 || immediate > 1048575)
                    {
                        return Rv32AsmError::ImmediateOutOfRange;
                    }
                    word = Encoder::U((static_cast<UInt32>(immediate) & 0xFFFFFu) << 12, rd, spec.Opcode);
                    return Rv32AsmError::None;
                }
                case AsmForm::Jump:
                {
                    // 两种形式：`jal rd, 目标` 与单操作数 `jal 目标`（rd = ra）。
                    UInt32 rd = 1;
                    Cursor probe = cursor;
                    UInt32 candidate = 0;
                    if (ParseRegister(probe, candidate))
                    {
                        SkipSpaces(probe);
                        if (probe.P < probe.End && *probe.P == ',')
                        {
                            ++probe.P;
                            cursor = probe;
                            rd = candidate;
                        }
                    }
                    Int64 delta = 0;
                    const Rv32AsmError error = ParseTarget(state, cursor, currentOffset, delta);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    return EncodeJump(rd, delta, word);
                }
                case AsmForm::JumpReg:
                {
                    // 形式：`jalr rd, off(rs1)` / `jalr rd, rs1, imm` / `jalr rs`（rd = ra）。
                    UInt32 rd = 1;
                    Cursor probe = cursor;
                    UInt32 candidate = 0;
                    if (ParseRegister(probe, candidate))
                    {
                        SkipSpaces(probe);
                        if (probe.P < probe.End && *probe.P == ',')
                        {
                            ++probe.P;
                            cursor = probe;
                            rd = candidate;
                        }
                        else
                        {
                            // 单寄存器形式（`jalr rs`）：必须把游标推进到已消费的位置，
                            // 否则外层会把它当成尾随多余字符。
                            cursor = probe;
                            word = Encoder::Jalr(1, candidate, 0);
                            return Rv32AsmError::None;
                        }
                    }

                    Cursor memoryProbe = cursor;
                    UInt32 base = 0;
                    Int64 offset = 0;
                    if (ParseMemoryOperand(memoryProbe, base, offset) == Rv32AsmError::None)
                    {
                        if (!Fits12(offset))
                        {
                            return Rv32AsmError::ImmediateOutOfRange;
                        }
                        word = Encoder::Jalr(rd, base, static_cast<UInt32>(offset));
                        cursor = memoryProbe;
                        return Rv32AsmError::None;
                    }

                    UInt32 rs1 = 0;
                    Rv32AsmError error = ParseRegisterOperand(cursor, rs1);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    error = ExpectComma(cursor);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    Int64 immediate = 0;
                    error = ParseImmediate12(cursor, immediate);
                    if (error != Rv32AsmError::None)
                    {
                        return error;
                    }
                    word = Encoder::Jalr(rd, rs1, static_cast<UInt32>(immediate));
                    return Rv32AsmError::None;
                }
                case AsmForm::Fence:
                    word = (spec.Funct3 == 1u) ? Encoder::FenceI() : Encoder::Fence();
                    return Rv32AsmError::None;
                default:  // System
                    word = (spec.Funct3 == 1u) ? Encoder::Ebreak() : Encoder::Ecall();
                    return Rv32AsmError::None;
                }
            }

            return Rv32AsmError::UnknownMnemonic;
        }
    };

    /// <summary>取汇编错误码的稳定名称（用于日志与测试断言）。</summary>
    /// <param name="error">错误码。</param>
    /// <returns>静态字符串。</returns>
    [[nodiscard]] inline const char* Rv32AsmErrorName(Rv32AsmError error) noexcept
    {
        switch (error)
        {
        case Rv32AsmError::None: return "None";
        case Rv32AsmError::UnknownMnemonic: return "UnknownMnemonic";
        case Rv32AsmError::BadOperand: return "BadOperand";
        case Rv32AsmError::InvalidRegister: return "InvalidRegister";
        case Rv32AsmError::ImmediateOutOfRange: return "ImmediateOutOfRange";
        case Rv32AsmError::UnknownLabel: return "UnknownLabel";
        case Rv32AsmError::DuplicateLabel: return "DuplicateLabel";
        case Rv32AsmError::TooManyLabels: return "TooManyLabels";
        case Rv32AsmError::TooManyInstructions: return "TooManyInstructions";
        case Rv32AsmError::LabelTooLong: return "LabelTooLong";
        case Rv32AsmError::OffsetOutOfRange: return "OffsetOutOfRange";
        case Rv32AsmError::UnalignedTarget: return "UnalignedTarget";
        default: return "OutputTooSmall";
        }
    }
}  // namespace ASL::Emulation::RiscV
