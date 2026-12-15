#pragma once

// ============================================================================
//  ASL/ReverseEngineering/Arm64Decoder.h
//  ARM64 (AArch64) 指令解码：整数核心子集 + 分支目标计算 + 条件码
//
//  为什么需要单独一个解码器
//  --------------------------------------------------------------------------
//  在 ARM 目标上做签名扫描时，遇到的第一个问题不是「找到字节」而是
//  「这些字节是不是指令、指令有多长、跳到哪里」。AArch64 的指令**定长 4 字节**
//  （没有 Thumb 那种混合宽度），但它的编码是**位域拼接**式：
//  `ADD (immediate)` 的立即数被拆成 12 位 hw 移位 + 12 位 imm12 两段，
//  与 x86 的变长前缀式完全不同。用 x86 的思维写一个「取字节、查表」的
//  解码器只会得到一堆错误结果。
//
//  本模块覆盖哪些指令
//  --------------------------------------------------------------------------
//  只覆盖逆向时**最常撞见**的整数核心子集，外加分支与返回：
//
//      ADD / SUB (立即数、移位寄存器)
//      MOVZ / MOVN / MOVK
//      LDR / STR (无符号立即数偏移、字与双字)
//      LDR / STR / LDRB / STRB (基址+偏移寄存器、前后变址)
//      B / BL / B.cond / CBZ / CBNZ / TBZ / TBNZ
//      RET / BR / BLR
//      NOP / HINT
//      ADR / ADRP
//
//  **刻意不解码** SIMD / 浮点 / 原子 / 指针认证（PAC）/
//  系统指令（MRS/MSR）。这些的位域重叠严重，一旦写错就是把数据当指令。
//  对本模块不认识的编码，`Decode` 返回 `false` 并给出 `Unknown` 类别，
//  由调用方决定是跳过 4 字节还是停下 —— 这比「猜一个最像的助记符」安全得多。
//
//  ARM32 / Thumb 在 Arm32Decoder.h 里，不放进这个文件
//  --------------------------------------------------------------------------
//  AArch32 与 AArch64 的编码空间**几乎完全不重叠**，但它们的寄存器命名
//  （r0..r15 对 x0..x30/sp/xzr）与指令长度（4 或 2+4）差异极大。
//  合并成一个解码器会让每个函数都要先判断模式，反而更容易出错。
//
//  分支目标
//  --------------------------------------------------------------------------
//  `B`/`BL` 用 26 位立即数，单位是**指令**（×4）；`B.cond`/`CBZ`/`TBZ` 用
//  19 位或 14 位，同样按指令计。所有目标都相对**当前指令地址**计算，
//  不是相对下一条。把基准写成 `pc+4` 会让每个分支目标整体偏移 4 字节 ——
//  这个错误在单个函数里看不出来（前后都是 `+4`），只有跨分支比对才暴露。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::ReverseEngineering
{
    /// <summary>ARM64 指令类别。</summary>
    enum class Arm64Opcode : UInt8
    {
        /// <summary>枚举值 <c>Unknown</c>。</summary>
        Unknown = 0,
        /// <summary>枚举值 <c>Add</c>。</summary>
        Add,
        /// <summary>枚举值 <c>Sub</c>。</summary>
        Sub,
        /// <summary>枚举值 <c>Movz</c>。</summary>
        Movz,
        /// <summary>枚举值 <c>Movn</c>。</summary>
        Movn,
        /// <summary>枚举值 <c>Movk</c>。</summary>
        Movk,
        /// <summary>枚举值 <c>MovRegister</c>。</summary>
        MovRegister,
        /// <summary>枚举值 <c>Load</c>。</summary>
        Load,
        /// <summary>枚举值 <c>Store</c>。</summary>
        Store,
        /// <summary>枚举值 <c>LoadByte</c>。</summary>
        LoadByte,
        /// <summary>枚举值 <c>StoreByte</c>。</summary>
        StoreByte,
        /// <summary>枚举值 <c>Branch</c>。</summary>
        Branch,
        /// <summary>枚举值 <c>BranchLink</c>。</summary>
        BranchLink,
        /// <summary>枚举值 <c>BranchConditional</c>。</summary>
        BranchConditional,
        /// <summary>枚举值 <c>CompareBranchZero</c>。</summary>
        CompareBranchZero,
        /// <summary>枚举值 <c>CompareBranchNonZero</c>。</summary>
        CompareBranchNonZero,
        /// <summary>枚举值 <c>TestBitZero</c>。</summary>
        TestBitZero,
        /// <summary>枚举值 <c>TestBitNonZero</c>。</summary>
        TestBitNonZero,
        /// <summary>枚举值 <c>Return</c>。</summary>
        Return,
        /// <summary>枚举值 <c>BranchRegister</c>。</summary>
        BranchRegister,
        /// <summary>枚举值 <c>BranchLinkRegister</c>。</summary>
        BranchLinkRegister,
        /// <summary>枚举值 <c>NoOperation</c>。</summary>
        NoOperation,
        /// <summary>枚举值 <c>AddressOf</c>。</summary>
        AddressOf,
        /// <summary>枚举值 <c>AddressOfPage</c>。</summary>
        AddressOfPage,
    };

    /// <summary>ARM64 条件码（与编码里的 4 位一致）。</summary>
    enum class Arm64Condition : UInt8
    {
        /// <summary>枚举值 <c>Equal</c>。</summary>
        Equal = 0,           ///< EQ
        /// <summary>枚举值 <c>NotEqual</c>。</summary>
        NotEqual = 1,        ///< NE
        /// <summary>枚举值 <c>CarrySet</c>。</summary>
        CarrySet = 2,        ///< CS / HS
        /// <summary>枚举值 <c>CarryClear</c>。</summary>
        CarryClear = 3,      ///< CC / LO
        /// <summary>枚举值 <c>Minus</c>。</summary>
        Minus = 4,           ///< MI
        /// <summary>枚举值 <c>Plus</c>。</summary>
        Plus = 5,            ///< PL
        /// <summary>枚举值 <c>Overflow</c>。</summary>
        Overflow = 6,        ///< VS
        /// <summary>枚举值 <c>NoOverflow</c>。</summary>
        NoOverflow = 7,      ///< VC
        /// <summary>枚举值 <c>Higher</c>。</summary>
        Higher = 8,          ///< HI
        /// <summary>枚举值 <c>LowerOrSame</c>。</summary>
        LowerOrSame = 9,     ///< LS
        /// <summary>枚举值 <c>GreaterOrEqual</c>。</summary>
        GreaterOrEqual = 10, ///< GE
        /// <summary>枚举值 <c>LessThan</c>。</summary>
        LessThan = 11,       ///< LT
        /// <summary>枚举值 <c>GreaterThan</c>。</summary>
        GreaterThan = 12,    ///< GT
        /// <summary>枚举值 <c>LessOrEqual</c>。</summary>
        LessOrEqual = 13,    ///< LE
        /// <summary>枚举值 <c>Always</c>。</summary>
        Always = 14,         ///< AL（同时用作 B 的无条件编码）
        /// <summary>枚举值 <c>Never</c>。</summary>
        Never = 15,          ///< NV
    };

    /// <summary>一条解码后的 ARM64 指令。</summary>
    struct Arm64Instruction final
    {
        /// <summary>原始 4 字节编码（按小端读出的整数）。</summary>
        UInt32 Encoding = 0;

        /// <summary>指令类别。</summary>
        Arm64Opcode Opcode = Arm64Opcode::Unknown;

        /// <summary>目标寄存器编号（0..31；31 的语义随指令变化）。</summary>
        UInt8 Destination = 0;

        /// <summary>第一个源寄存器。</summary>
        UInt8 Source = 0;

        /// <summary>第二个源寄存器（仅寄存器形式有效）。</summary>
        UInt8 Source2 = 0;

        /// <summary>是否使用 64 位宽度（<c>true</c> = X 寄存器，<c>false</c> = W）。</summary>
        bool Is64Bit = false;

        /// <summary>立即数（已按指令语义算好，例如 ADD 的移位后值）。</summary>
        Int64 Immediate = 0;

        /// <summary>内存访问的位移或偏移量。</summary>
        Int64 Offset = 0;

        /// <summary>分支 / 跳转目标（绝对地址，以 <c>Address</c> 为基准算好）。</summary>
        UInt64 Target = 0;

        /// <summary>条件码（仅条件分支与 CSEL 类有效）。</summary>
        Arm64Condition Condition = Arm64Condition::Always;

        /// <summary>是否写回基址（前后变址寻址）。</summary>
        bool WriteBack = false;

        /// <summary>是否在访问前/后应用偏移（前后变址）。</summary>
        bool PreIndex = false;
    };

    /// <summary>
    /// ARM64 指令解码器。
    /// </summary>
    /// <remarks>
    /// 全部函数静态、无状态。不读全局，不依赖指令顺序，因此可以随意跳读。
    ///
    /// 返回 <c>false</c> 表示该 32 位编码不在本模块覆盖范围内 ——
    /// 这是**正常结果**，不是错误。调用方应当据此把该处标为「未知」并
    /// 前进 4 字节，而不是试图解释它。
    /// </remarks>
    class Arm64Decoder final
    {
    public:
        /// <summary>ARM64 指令固定长度。</summary>
        static constexpr SizeType kInstructionSize = 4;

        /// <summary>禁止实例化。</summary>
        Arm64Decoder() = delete;

        /// <summary>解码一条指令。</summary>
        /// <param name="encoding">4 字节编码（小端读出的 32 位整数）。</param>
        /// <param name="address">该指令的运行时地址，用于计算分支目标。</param>
        /// <param name="instruction">输出：解码结果。</param>
        /// <returns>识别成功返回 true。</returns>
        /// <remarks>
        /// <paramref name="address"/> 是**当前指令**的地址。分支偏移按
        /// 「当前地址 + 立即数 × 4」计算；写成「下一条 + ...」会让所有目标
        /// 统一偏 4 字节，而这个偏差在本函数内看不出来。
        /// </remarks>
        [[nodiscard]] static bool Decode(UInt32 encoding, UInt64 address,
                                         Arm64Instruction& instruction)
        {
            instruction = Arm64Instruction();
            instruction.Encoding = encoding;

            // -------- 分支与异常（op0 = 101） --------
            if ((encoding & 0x7C000000u) == 0x14000000u)
            {
                // B / BL：bit 31 区分，immediate26 × 4
                const bool link = (encoding & 0x80000000u) != 0;
                const UInt32 raw = encoding & 0x03FFFFFFu;
                const Int64 offset = SignExtend(raw, 26) * 4;
                instruction.Opcode = link ? Arm64Opcode::BranchLink : Arm64Opcode::Branch;
                instruction.Target = address + static_cast<UInt64>(offset);
                return true;
            }
            if ((encoding & 0xFF000000u) == 0x54000000u)
            {
                // B.cond：immediate19 × 4，cond 在低 4 位
                const UInt32 raw = (encoding >> 5) & 0x7FFFFu;
                const Int64 offset = SignExtend(raw, 19) * 4;
                instruction.Opcode = Arm64Opcode::BranchConditional;
                instruction.Condition = static_cast<Arm64Condition>(encoding & 0x0Fu);
                instruction.Target = address + static_cast<UInt64>(offset);
                return true;
            }
            if ((encoding & 0x7E000000u) == 0x34000000u)
            {
                // CBZ / CBNZ：sf<<31, op<<24, imm19, Rt
                const UInt32 raw = (encoding >> 5) & 0x7FFFFu;
                const Int64 offset = SignExtend(raw, 19) * 4;
                const bool nonZero = (encoding & 0x01000000u) != 0;
                instruction.Opcode = nonZero ? Arm64Opcode::CompareBranchNonZero
                                             : Arm64Opcode::CompareBranchZero;
                instruction.Is64Bit = (encoding & 0x80000000u) != 0;
                instruction.Source = static_cast<UInt8>(encoding & 0x1Fu);
                instruction.Target = address + static_cast<UInt64>(offset);
                return true;
            }
            if ((encoding & 0x7E000000u) == 0x36000000u)
            {
                // TBZ / TBNZ：b5<<31, op<<24, b40<<19, imm14, Rt
                const UInt32 raw = (encoding >> 5) & 0x3FFFu;
                const Int64 offset = SignExtend(raw, 14) * 4;
                const bool nonZero = (encoding & 0x01000000u) != 0;
                const UInt32 bit = ((encoding >> 26) & 0x20u) | ((encoding >> 19) & 0x1Fu);
                instruction.Opcode = nonZero ? Arm64Opcode::TestBitNonZero
                                             : Arm64Opcode::TestBitZero;
                instruction.Source = static_cast<UInt8>(encoding & 0x1Fu);
                instruction.Immediate = static_cast<Int64>(bit);
                instruction.Target = address + static_cast<UInt64>(offset);
                return true;
            }
            // -------- 无条件分支寄存器（opc = 1101011） --------
            if ((encoding & 0xFFFFFC1Fu) == 0xD65F0000u)
            {
                instruction.Opcode = Arm64Opcode::Return;
                instruction.Source = static_cast<UInt8>((encoding >> 5) & 0x1Fu);
                return true;
            }
            if ((encoding & 0xFFFFFC1Fu) == 0xD61F0000u)
            {
                instruction.Opcode = Arm64Opcode::BranchRegister;
                instruction.Source = static_cast<UInt8>((encoding >> 5) & 0x1Fu);
                return true;
            }
            if ((encoding & 0xFFFFFC1Fu) == 0xD63F0000u)
            {
                instruction.Opcode = Arm64Opcode::BranchLinkRegister;
                instruction.Source = static_cast<UInt8>((encoding >> 5) & 0x1Fu);
                return true;
            }
            // -------- 提示与空操作 --------
            if ((encoding & 0xFFFFF09Fu) == 0xD503201Fu)
            {
                instruction.Opcode = Arm64Opcode::NoOperation;
                return true;
            }
            // -------- ADD / SUB（立即数） --------
            if ((encoding & 0x1F000000u) == 0x11000000u)
            {
                // sf<<31 op<<30 S<<29 100010 sh<<22 imm12 Rn Rd
                const bool subtract = (encoding & 0x40000000u) != 0;
                const UInt32 shift = (encoding >> 22) & 0x3u;
                UInt32 imm12 = (encoding >> 10) & 0xFFFu;
                if (shift == 1)
                {
                    imm12 <<= 12; // LSL #12
                }
                instruction.Opcode = subtract ? Arm64Opcode::Sub : Arm64Opcode::Add;
                instruction.Is64Bit = (encoding & 0x80000000u) != 0;
                instruction.Destination = static_cast<UInt8>(encoding & 0x1Fu);
                instruction.Source = static_cast<UInt8>((encoding >> 5) & 0x1Fu);
                instruction.Immediate = static_cast<Int64>(imm12);
                return true;
            }
            // -------- ADD / SUB（移位寄存器） --------
            if ((encoding & 0x1F200000u) == 0x0B000000u)
            {
                // sf op S 01011 shift(2) 0 Rm imm6 Rn Rd
                const bool subtract = (encoding & 0x40000000u) != 0;
                const UInt32 shiftType = (encoding >> 22) & 0x3u;
                const UInt32 amount = (encoding >> 10) & 0x3Fu;
                instruction.Opcode = subtract ? Arm64Opcode::Sub : Arm64Opcode::Add;
                instruction.Is64Bit = (encoding & 0x80000000u) != 0;
                instruction.Destination = static_cast<UInt8>(encoding & 0x1Fu);
                instruction.Source = static_cast<UInt8>((encoding >> 5) & 0x1Fu);
                instruction.Source2 = static_cast<UInt8>((encoding >> 16) & 0x1Fu);
                // 位移类型与量折进 Immediate 的高位，便于调用方区分
                instruction.Immediate = static_cast<Int64>(static_cast<UInt64>(amount) |
                                        (static_cast<UInt64>(shiftType) << 8));
                return true;
            }
            // -------- 逻辑移位 MOV（寄存器）：ORR Xd, XZR, Xm --------
            if ((encoding & 0x7FE0FFE0u) == 0x2A0003E0u)
            {
                instruction.Opcode = Arm64Opcode::MovRegister;
                instruction.Is64Bit = (encoding & 0x80000000u) != 0;
                instruction.Destination = static_cast<UInt8>(encoding & 0x1Fu);
                instruction.Source = static_cast<UInt8>((encoding >> 16) & 0x1Fu);
                return true;
            }
            // -------- MOVZ / MOVN / MOVK --------
            if ((encoding & 0x1F800000u) == 0x12800000u)
            {
                // sf opc(2) 100101 hw(2) imm16 Rd
                const UInt32 opc = (encoding >> 29) & 0x3u;
                const UInt32 halfword = (encoding >> 21) & 0x3u;
                const UInt64 imm16 = (encoding >> 5) & 0xFFFFu;
                instruction.Is64Bit = (encoding & 0x80000000u) != 0;
                instruction.Destination = static_cast<UInt8>(encoding & 0x1Fu);
                instruction.Immediate = static_cast<Int64>(imm16) |
                                        (static_cast<Int64>(halfword) << 16);
                if (opc == 0)
                {
                    instruction.Opcode = Arm64Opcode::Movn;
                    // MOVN 是取反后写回；这里给出「取反前」的立即数，
                    // 由调用方按助记符决定是否取反，避免在本层做符号处理。
                }
                else if (opc == 2)
                {
                    instruction.Opcode = Arm64Opcode::Movz;
                }
                else if (opc == 3)
                {
                    instruction.Opcode = Arm64Opcode::Movk;
                }
                else
                {
                    instruction.Opcode = Arm64Opcode::Unknown;
                    return false;
                }
                return true;
            }
            // -------- ADR / ADRP --------
            if ((encoding & 0x1F000000u) == 0x10000000u)
            {
                // op<<31 immlo(2) 10000 immhi(19) Rd
                const bool page = (encoding & 0x80000000u) != 0;
                const UInt32 immlo = (encoding >> 29) & 0x3u;
                const UInt32 immhi = (encoding >> 5) & 0x7FFFFu;
                const UInt32 raw = (immhi << 2) | immlo;
                const Int64 offset = SignExtend(raw, 21);
                instruction.Opcode = page ? Arm64Opcode::AddressOfPage : Arm64Opcode::AddressOf;
                instruction.Destination = static_cast<UInt8>(encoding & 0x1Fu);
                if (page)
                {
                    // ADRP：立即数以 4 KiB 页为单位
                    instruction.Immediate = offset << 12;
                    instruction.Target = (address & ~0xFFFull) +
                                         static_cast<UInt64>(offset << 12);
                }
                else
                {
                    instruction.Immediate = offset;
                    instruction.Target = address + static_cast<UInt64>(offset);
                }
                return true;
            }
            // -------- LDR / STR（无符号立即数偏移） --------
            if ((encoding & 0x3B000000u) == 0x39000000u)
            {
                // size(2) 111 V 01 opc(2) imm12 Rn Rt
                const UInt32 size = (encoding >> 30) & 0x3u;
                const UInt32 opc = (encoding >> 22) & 0x3u;
                const UInt32 imm12 = (encoding >> 10) & 0xFFFu;
                // scale = 2^size（字节访问 size=0）
                const Int64 scale = static_cast<Int64>(size);
                instruction.Destination = static_cast<UInt8>(encoding & 0x1Fu);
                instruction.Source = static_cast<UInt8>((encoding >> 5) & 0x1Fu);
                instruction.Offset = static_cast<Int64>(imm12) << scale;
                instruction.Is64Bit = (size == 3);
                const bool load = (opc & 0x1u) != 0;
                if (size == 0)
                {
                    instruction.Opcode = load ? Arm64Opcode::LoadByte : Arm64Opcode::StoreByte;
                }
                else
                {
                    instruction.Opcode = load ? Arm64Opcode::Load : Arm64Opcode::Store;
                }
                return true;
            }
            // -------- LDR / STR（寄存器偏移） --------
            if ((encoding & 0x3B200C00u) == 0x38200800u)
            {
                const UInt32 size = (encoding >> 30) & 0x3u;
                const UInt32 opc = (encoding >> 22) & 0x3u;
                instruction.Destination = static_cast<UInt8>(encoding & 0x1Fu);
                instruction.Source = static_cast<UInt8>((encoding >> 5) & 0x1Fu);
                instruction.Source2 = static_cast<UInt8>((encoding >> 16) & 0x1Fu);
                instruction.Is64Bit = (size == 3);
                const bool load = (opc & 0x1u) != 0;
                if (size == 0)
                {
                    instruction.Opcode = load ? Arm64Opcode::LoadByte : Arm64Opcode::StoreByte;
                }
                else
                {
                    instruction.Opcode = load ? Arm64Opcode::Load : Arm64Opcode::Store;
                }
                return true;
            }
            // -------- LDR / STR（前变址 / 后变址，imm9 有符号） --------
            if ((encoding & 0x3B200000u) == 0x38000000u)
            {
                // size 111 V 00 opc imm9 mode(2) Rn Rt
                const UInt32 size = (encoding >> 30) & 0x3u;
                const UInt32 opc = (encoding >> 22) & 0x3u;
                const UInt32 mode = (encoding >> 10) & 0x3u;
                if (mode != 0x1u && mode != 0x3u)
                {
                    return false; // 其它模式不是本解码器的范围
                }
                const Int64 imm9 = SignExtend((encoding >> 12) & 0x1FFu, 9);
                instruction.Destination = static_cast<UInt8>(encoding & 0x1Fu);
                instruction.Source = static_cast<UInt8>((encoding >> 5) & 0x1Fu);
                instruction.Offset = imm9;
                instruction.WriteBack = true;
                // mode = 01 是后变址（post-index），11 是前变址（pre-index）。
                // 两者都写回，但**偏移的应用时机不同**：
                // 后变址用「旧基址」访问、访问后再加；前变址先加再访问。
                // 把两者当成同一个会在反汇编里给出错误的访问地址。
                instruction.PreIndex = (mode == 0x3u);
                instruction.Is64Bit = (size == 3);
                const bool load = (opc & 0x1u) != 0;
                if (size == 0)
                {
                    instruction.Opcode = load ? Arm64Opcode::LoadByte : Arm64Opcode::StoreByte;
                }
                else
                {
                    instruction.Opcode = load ? Arm64Opcode::Load : Arm64Opcode::Store;
                }
                return true;
            }
            return false;
        }

        /// <summary>把指令格式化成可读文本（用于调试与测试对齐）。</summary>
        /// <param name="instruction">已解码的指令。</param>
        /// <returns>形如 <c>"add x0, x1, #4"</c> 的文本。</returns>
        /// <remarks>
        /// 只用于人工核对与测试输出，**不追求与任何汇编器逐字一致**。
        /// 特别是位移量一律按十进制打印（除 ADRP 用十六进制页偏移），
        /// 因为这里的目标是「人能读懂」，而不是「能再汇编回去」。
        /// </remarks>
        [[nodiscard]] static String Format(const Arm64Instruction& instruction)
        {
            String text;
            switch (instruction.Opcode)
            {
            case Arm64Opcode::Add:
                text = String("add ");
                break;
            case Arm64Opcode::Sub:
                text = String("sub ");
                break;
            case Arm64Opcode::Movz:
                text = String("movz ");
                break;
            case Arm64Opcode::Movn:
                text = String("movn ");
                break;
            case Arm64Opcode::Movk:
                text = String("movk ");
                break;
            case Arm64Opcode::MovRegister:
                text = String("mov ");
                break;
            case Arm64Opcode::Load:
                text = String("ldr ");
                break;
            case Arm64Opcode::Store:
                text = String("str ");
                break;
            case Arm64Opcode::LoadByte:
                text = String("ldrb ");
                break;
            case Arm64Opcode::StoreByte:
                text = String("strb ");
                break;
            case Arm64Opcode::Branch:
                text = String("b ");
                break;
            case Arm64Opcode::BranchLink:
                text = String("bl ");
                break;
            case Arm64Opcode::BranchConditional:
                text = String("b.") + ConditionName(instruction.Condition) + String(" ");
                break;
            case Arm64Opcode::CompareBranchZero:
                text = String("cbz ");
                break;
            case Arm64Opcode::CompareBranchNonZero:
                text = String("cbnz ");
                break;
            case Arm64Opcode::TestBitZero:
                text = String("tbz ");
                break;
            case Arm64Opcode::TestBitNonZero:
                text = String("tbnz ");
                break;
            case Arm64Opcode::Return:
                text = String("ret ");
                break;
            case Arm64Opcode::BranchRegister:
                text = String("br ");
                break;
            case Arm64Opcode::BranchLinkRegister:
                text = String("blr ");
                break;
            case Arm64Opcode::NoOperation:
                return String("nop");
            case Arm64Opcode::AddressOf:
                text = String("adr ");
                break;
            case Arm64Opcode::AddressOfPage:
                text = String("adrp ");
                break;
            default:
                return String("unknown");
            }
            return text + DescribeOperands(instruction);
        }

        /// <summary>把条件码转成两位助记符。</summary>
        /// <param name="condition">条件码。</param>
        /// <returns>形如 <c>"eq"</c> 的文本。</returns>
        [[nodiscard]] static String ConditionName(Arm64Condition condition)
        {
            switch (condition)
            {
            case Arm64Condition::Equal:
                return String("eq");
            case Arm64Condition::NotEqual:
                return String("ne");
            case Arm64Condition::CarrySet:
                return String("cs");
            case Arm64Condition::CarryClear:
                return String("cc");
            case Arm64Condition::Minus:
                return String("mi");
            case Arm64Condition::Plus:
                return String("pl");
            case Arm64Condition::Overflow:
                return String("vs");
            case Arm64Condition::NoOverflow:
                return String("vc");
            case Arm64Condition::Higher:
                return String("hi");
            case Arm64Condition::LowerOrSame:
                return String("ls");
            case Arm64Condition::GreaterOrEqual:
                return String("ge");
            case Arm64Condition::LessThan:
                return String("lt");
            case Arm64Condition::GreaterThan:
                return String("gt");
            case Arm64Condition::LessOrEqual:
                return String("le");
            case Arm64Condition::Always:
                return String("al");
            case Arm64Condition::Never:
                return String("nv");
            }
            return String("??");
        }

        /// <summary>判断一条指令是否是「控制流结束」（可用于基本块切分）。</summary>
        /// <param name="instruction">已解码的指令。</param>
        /// <returns>是终结指令返回 true。</returns>
        /// <remarks>
        /// 这里的判据只包含**无条件**的终结：`ret`、`br`、以及指向非下一条的
        /// 无条件 `b`。条件分支、`bl`/`blr` 是**不**终结基本块的 ——
        /// 它们都还有一条「不跳」的后继。把条件分支当终结会让基本块切分
        /// 凭空少一半后继，后续的数据流分析随之全错。
        /// </remarks>
        [[nodiscard]] static bool IsBlockTerminator(const Arm64Instruction& instruction,
                                                   UInt64 address)
        {
            if (instruction.Opcode == Arm64Opcode::Return ||
                instruction.Opcode == Arm64Opcode::BranchRegister)
            {
                return true;
            }
            if (instruction.Opcode == Arm64Opcode::Branch)
            {
                return instruction.Target != address + kInstructionSize;
            }
            return false;
        }

    private:
        /// <summary>把 <paramref name="bits"/> 位有符号扩展成 Int64。</summary>
        /// <param name="value">待扩展的位域（已右移到最低位）。</param>
        /// <param name="bits">位宽。</param>
        /// <returns>符号扩展后的值。</returns>
        /// <remarks>
        /// 分支偏移必须做**符号**扩展：`B` 的 26 位立即数可以指向后方。
        /// 若按无符号读，所有向后跳的分支都会变成指向几 GB 之外的正地址。
        /// </remarks>
        [[nodiscard]] static Int64 SignExtend(UInt32 value, UInt32 bits)
        {
            const UInt32 signBit = static_cast<UInt32>(1) << (bits - 1);
            const UInt32 mask = (static_cast<UInt32>(1) << bits) - 1;
            const UInt32 truncated = value & mask;
            if ((truncated & signBit) != 0)
            {
                // 用 64 位做「减 2^bits」：
                //   * `static_cast<UInt32>(1) << bits` 在 bits == 32 时是**未定义行为**
                //     （移位量等于宽度），MSVC 的 C4334 正是在提醒这一点；
                //   * 按 64 位算出来的结果再截回 Int64，对 1..32 位全部正确。
                const UInt64 modulus = static_cast<UInt64>(1) << bits;
                return static_cast<Int64>(static_cast<UInt64>(truncated) - modulus);
            }
            return static_cast<Int64>(truncated);
        }

        /// <summary>把寄存器编号转成 x0..x30 / sp / xzr 文本。</summary>
        /// <param name="index">寄存器编号（0..31）。</param>
        /// <param name="is64">是否 64 位。</param>
        /// <param name="asStackPointer">编号 31 是否按 sp 解释。</param>
        /// <returns>寄存器名。</returns>
        [[nodiscard]] static String RegisterName(UInt8 index, bool is64, bool asStackPointer)
        {
            if (index == 31)
            {
                if (asStackPointer)
                {
                    return String("sp");
                }
                return is64 ? String("xzr") : String("wzr");
            }
            const char prefix = is64 ? 'x' : 'w';
            if (index >= 10)
            {
                char buffer[5] = {};
                buffer[0] = prefix;
                buffer[1] = static_cast<char>('0' + index / 10);
                buffer[2] = static_cast<char>('0' + index % 10);
                return String(buffer);
            }
            char buffer[4] = {};
            buffer[0] = prefix;
            buffer[1] = static_cast<char>('0' + index);
            return String(buffer);
        }

        /// <summary>把十进制整数转成字符串。</summary>
        /// <param name="value">待转换的值。</param>
        /// <returns>十进制文本（负数带前导 '-'）。</returns>
        [[nodiscard]] static String Decimal(Int64 value)
        {
            if (value == 0)
            {
                return String("0");
            }
            const bool negative = value < 0;
            UInt64 magnitude = negative ? static_cast<UInt64>(-(value + 1)) + 1u
                                        : static_cast<UInt64>(value);
            char buffer[24] = {};
            SizeType position = 0;
            while (magnitude != 0)
            {
                buffer[position] = static_cast<char>('0' + (magnitude % 10));
                magnitude /= 10;
                ++position;
            }
            String text;
            if (negative)
            {
                text += '-';
            }
            while (position > 0)
            {
                --position;
                text += buffer[position];
            }
            return text;
        }

        /// <summary>把十六进制值转成 <c>0x...</c> 文本。</summary>
        /// <param name="value">待转换的值。</param>
        /// <returns>十六进制文本。</returns>
        [[nodiscard]] static String Hex(UInt64 value)
        {
            const char* digits = "0123456789ABCDEF";
            char buffer[20] = {};
            SizeType position = 0;
            if (value == 0)
            {
                return String("0x0");
            }
            while (value != 0 && position < 16)
            {
                buffer[position] = digits[value & 0xFu];
                value >>= 4;
                ++position;
            }
            String text("0x");
            while (position > 0)
            {
                --position;
                text += buffer[position];
            }
            return text;
        }

        /// <summary>按操作数类别拼装文本。</summary>
        /// <param name="instruction">已解码的指令。</param>
        /// <returns>操作数部分。</returns>
        [[nodiscard]] static String DescribeOperands(const Arm64Instruction& instruction)
        {
            switch (instruction.Opcode)
            {
            case Arm64Opcode::Add:
            case Arm64Opcode::Sub:
                return RegisterName(instruction.Destination, instruction.Is64Bit, true) +
                       String(", ") + RegisterName(instruction.Source, instruction.Is64Bit, true) +
                       String(", #") + Decimal(instruction.Immediate);
            case Arm64Opcode::Movz:
            case Arm64Opcode::Movn:
            case Arm64Opcode::Movk:
                return RegisterName(instruction.Destination, instruction.Is64Bit, false) +
                       String(", #") + Decimal(instruction.Immediate);
            case Arm64Opcode::MovRegister:
                return RegisterName(instruction.Destination, instruction.Is64Bit, false) +
                       String(", ") + RegisterName(instruction.Source, instruction.Is64Bit, false);
            case Arm64Opcode::Load:
            case Arm64Opcode::Store:
            case Arm64Opcode::LoadByte:
            case Arm64Opcode::StoreByte:
                return RegisterName(instruction.Destination, instruction.Is64Bit, false) +
                       String(", [") +
                       RegisterName(instruction.Source, true, true) + String("]");
            case Arm64Opcode::Branch:
            case Arm64Opcode::BranchLink:
            case Arm64Opcode::BranchConditional:
                return Hex(instruction.Target);
            case Arm64Opcode::CompareBranchZero:
            case Arm64Opcode::CompareBranchNonZero:
                return RegisterName(instruction.Source, instruction.Is64Bit, false) + String(", ") +
                       Hex(instruction.Target);
            case Arm64Opcode::TestBitZero:
            case Arm64Opcode::TestBitNonZero:
                return RegisterName(instruction.Source, instruction.Is64Bit, false) +
                       String(", #") + Decimal(instruction.Immediate) + String(", ") +
                       Hex(instruction.Target);
            case Arm64Opcode::Return:
            case Arm64Opcode::BranchRegister:
            case Arm64Opcode::BranchLinkRegister:
                return RegisterName(instruction.Source, true, false);
            case Arm64Opcode::AddressOf:
            case Arm64Opcode::AddressOfPage:
                return RegisterName(instruction.Destination, true, false) + String(", ") +
                       Hex(instruction.Target);
            default:
                return String();
            }
        }
    };
} // namespace ASL::ReverseEngineering
