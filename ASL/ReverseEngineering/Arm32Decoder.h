#pragma once

// ============================================================================
//  ASL/ReverseEngineering/Arm32Decoder.h
//  ARM32 (AArch32) 与 Thumb 指令解码：核心子集 + 变长取指 + 分支目标
//
//  为什么必须和 AArch64 分开
//  --------------------------------------------------------------------------
//  三个硬性差异，任何一个都足以让「合并成一个解码器」变得危险：
//
//    1. **指令长度不固定**。Thumb 是 16 位，Thumb-2 是 16 或 32 位，
//       ARM 是 32 位且按 4 字节对齐。解码器必须能告诉你「这条指令占几个字节」
//       才能继续往下走 —— 这是 AArch64（定长 4）完全不需要的接口。
//    2. **分支目标要按模式修正**。Thumb 的 PC 相对偏移以「当前指令 + 4」为基准、
//       且目标地址的 bit0 保持为 1（表示切换到 Thumb）；ARM 状态以
//       「当前指令 + 8」为基准、bit0 清 0。**基准差 4 字节、位宽差 1 位**，
//       这两条一旦搞错，反汇编能出来一堆错位目标却「看起来正常」。
//    3. **字节序可切换**。ARM 允许 BE8 大端指令流。本模块只处理**小端**
//       （绝大多数实机与固件都是小端），遇到 BE8 需要调用方先做字节交换。
//
//  覆盖范围
//  --------------------------------------------------------------------------
//  ARM32（32 位）：
//      B / BL（含条件变体）/ BX / BLX(寄存器)
//      MOV / MVN (立即数) / ADD / SUB (立即数、寄存器)
//      LDR / STR (立即数偏移) / LDRB / STRB
//      CMP / TST / MOVW / MOVT
//      PUSH / POP / NOP
//  Thumb-1（16 位）：
//      MOVS / ADDS / SUBS (立即数、寄存器)
//      LDR / STR (立即数) / LDRB / STRB
//      B (无条件, 11 位偏移) / B<cond> (8 位偏移) / BX / BLX
//      PUSH / POP / CMP / NOP
//  Thumb-2（32 位，前缀 11101 / 11110 / 11111）：
//      只识别 BL / B.W 的 32 位形式，其余 32 位 Thumb-2 编码返回 `Unknown`。
//
//  **刻意不解码** SIMD/NEON、协处理器、VFP、以及 Thumb-2 的数据处理族。
//  这些的位域重叠比 AArch64 更严重（Thumb-2 的 32 位编码是「前缀决定一切」
//  的层次结构），写错一位就会把数据段当成指令。
//
//  为什么把「长度」作为一等输出
//  --------------------------------------------------------------------------
//  `Decode` 的结果里带 `Size`。调用方必须用它前进，**不能**假定 4 字节 ——
//  在 Thumb 代码段里按 4 字节前进会有一半的指令从中间被切开，之后
//  所有「解码失败」都是假的，真正的失败被掩盖在这些噪声里。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::ReverseEngineering
{
    /// <summary>ARM 指令集状态。</summary>
    enum class ArmState : UInt8
    {
        /// <summary>枚举值 <c>Arm</c>。</summary>
        Arm = 0,   ///< A32（4 字节对齐）
        /// <summary>枚举值 <c>Thumb</c>。</summary>
        Thumb = 1, ///< T32（2 字节对齐，可变长）
    };

    /// <summary>ARM32 / Thumb 指令类别。</summary>
    enum class Arm32Opcode : UInt8
    {
        /// <summary>枚举值 <c>Unknown</c>。</summary>
        Unknown = 0,
        /// <summary>枚举值 <c>Add</c>。</summary>
        Add,
        /// <summary>枚举值 <c>Sub</c>。</summary>
        Sub,
        /// <summary>枚举值 <c>Move</c>。</summary>
        Move,
        /// <summary>枚举值 <c>MoveNot</c>。</summary>
        MoveNot,
        /// <summary>枚举值 <c>Compare</c>。</summary>
        Compare,
        /// <summary>枚举值 <c>Test</c>。</summary>
        Test,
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
        /// <summary>枚举值 <c>BranchExchange</c>。</summary>
        BranchExchange,
        /// <summary>枚举值 <c>BranchLinkExchange</c>。</summary>
        BranchLinkExchange,
        /// <summary>枚举值 <c>Push</c>。</summary>
        Push,
        /// <summary>枚举值 <c>Pop</c>。</summary>
        Pop,
        /// <summary>枚举值 <c>MoveWide</c>。</summary>
        MoveWide,
        /// <summary>枚举值 <c>MoveTop</c>。</summary>
        MoveTop,
        /// <summary>枚举值 <c>NoOperation</c>。</summary>
        NoOperation,
    };

    /// <summary>ARM32 / Thumb 条件码（高 4 位，与 A32 一致）。</summary>
    enum class Arm32Condition : UInt8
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
        Always = 14,         ///< AL
        /// <summary>枚举值 <c>Never</c>。</summary>
        Never = 15,          ///< NV（A32 里也用作 BLX 的条件域编码）
    };

    /// <summary>一条解码后的 ARM32 / Thumb 指令。</summary>
    struct Arm32Instruction final
    {
        /// <summary>原始编码（Thumb 16 位时只用低 16 位）。</summary>
        UInt32 Encoding = 0;

        /// <summary>指令类别。</summary>
        Arm32Opcode Opcode = Arm32Opcode::Unknown;

        /// <summary>本条指令占用的字节数（2 或 4）。</summary>
        /// <remarks>
        /// **必须用它来前进**。见文件头关于「按 4 字节前进会切碎 Thumb」的说明。
        /// </remarks>
        SizeType Size = 4;

        /// <summary>目标寄存器（R0..R15）。</summary>
        UInt8 Destination = 0;

        /// <summary>第一个源寄存器。</summary>
        UInt8 Source = 0;

        /// <summary>第二个源寄存器。</summary>
        UInt8 Source2 = 0;

        /// <summary>立即数。</summary>
        Int64 Immediate = 0;

        /// <summary>内存访问位移。</summary>
        Int64 Offset = 0;

        /// <summary>分支目标（绝对地址，已按状态修正 bit0）。</summary>
        UInt64 Target = 0;

        /// <summary>条件码。</summary>
        Arm32Condition Condition = Arm32Condition::Always;

        /// <summary>寄存器列表掩码（仅 PUSH / POP / LDM / STM 族有效）。</summary>
        UInt16 RegisterList = 0;

        /// <summary>本条指令执行时的指令集状态。</summary>
        ArmState State = ArmState::Arm;

        /// <summary>是否在目标地址上切换到 Thumb（BX / BLX 的 bit0 判定结果）。</summary>
        bool TargetIsThumb = false;
    };

    /// <summary>
    /// ARM32 / Thumb 指令解码器。
    /// </summary>
    /// <remarks>
    /// 全部函数静态、无状态。只处理小端字节序。
    /// 返回 <c>false</c> 表示编码不在覆盖范围内，调用方应据 <c>Size</c> 前进
    /// 并记作「未知」。
    /// </remarks>
    class Arm32Decoder final
    {
    public:
        /// <summary>Thumb 指令的最小长度。</summary>
        static constexpr SizeType kThumbSize = 2;

        /// <summary>ARM 指令长度。</summary>
        static constexpr SizeType kArmSize = 4;

        /// <summary>禁止实例化。</summary>
        Arm32Decoder() = delete;

        /// <summary>从字节流读一条指令并解码。</summary>
        /// <param name="data">字节流起始。</param>
        /// <param name="available">可读字节数。</param>
        /// <param name="address">该处地址（用于分支目标计算）。</param>
        /// <param name="state">当前指令集状态。</param>
        /// <param name="instruction">输出：解码结果。</param>
        /// <returns>至少读到一个完整的指令单元并识别成功时返回 true。</returns>
        /// <remarks>
        /// 即使返回 <c>false</c>，<c>instruction.Size</c> 也会被填成
        /// 「这一单元有多长」，以便调用方继续扫描 —— 否则遇到一条未知编码
        /// 就只能停下整段分析。这是与 AArch64 定长解码器最大的接口差别。
        /// </remarks>
        [[nodiscard]] static bool Decode(Collections::Span<const Byte> data, SizeType available,
                                         UInt64 address, ArmState state,
                                         Arm32Instruction& instruction)
        {
            instruction = Arm32Instruction();
            instruction.State = state;
            if (state == ArmState::Arm)
            {
                instruction.Size = kArmSize;
                if (available < kArmSize)
                {
                    return false;
                }
                const UInt32 encoding = static_cast<UInt32>(data[0]) |
                                        (static_cast<UInt32>(data[1]) << 8) |
                                        (static_cast<UInt32>(data[2]) << 16) |
                                        (static_cast<UInt32>(data[3]) << 24);
                instruction.Encoding = encoding;
                return DecodeArmWord(encoding, address, instruction);
            }
            instruction.Size = kThumbSize;
            if (available < kThumbSize)
            {
                return false;
            }
            const UInt16 halfword = static_cast<UInt16>(data[0] | (static_cast<UInt16>(data[1]) << 8));
            instruction.Encoding = halfword;
            // Thumb-2 的 32 位形式由前缀 11101 / 11110 / 11111 指示
            const UInt16 top = static_cast<UInt16>(halfword >> 11);
            if (top == 0x1Du || top == 0x1Eu || top == 0x1Fu)
            {
                instruction.Size = 4;
                if (available < 4)
                {
                    return false;
                }
                const UInt16 second = static_cast<UInt16>(data[2] | (static_cast<UInt16>(data[3]) << 8));
                instruction.Encoding = static_cast<UInt32>(halfword) |
                                       (static_cast<UInt32>(second) << 16);
                return DecodeThumb2(halfword, second, address, instruction);
            }
            return DecodeThumb16(halfword, address, instruction);
        }

        /// <summary>把条件码转成两位助记符。</summary>
        /// <param name="condition">条件码。</param>
        /// <returns>形如 <c>"eq"</c> 的文本。</returns>
        [[nodiscard]] static String ConditionName(Arm32Condition condition)
        {
            switch (condition)
            {
            case Arm32Condition::Equal: return String("eq");
            case Arm32Condition::NotEqual: return String("ne");
            case Arm32Condition::CarrySet: return String("cs");
            case Arm32Condition::CarryClear: return String("cc");
            case Arm32Condition::Minus: return String("mi");
            case Arm32Condition::Plus: return String("pl");
            case Arm32Condition::Overflow: return String("vs");
            case Arm32Condition::NoOverflow: return String("vc");
            case Arm32Condition::Higher: return String("hi");
            case Arm32Condition::LowerOrSame: return String("ls");
            case Arm32Condition::GreaterOrEqual: return String("ge");
            case Arm32Condition::LessThan: return String("lt");
            case Arm32Condition::GreaterThan: return String("gt");
            case Arm32Condition::LessOrEqual: return String("le");
            case Arm32Condition::Always: return String("al");
            case Arm32Condition::Never: return String("nv");
            }
            return String("??");
        }

    private:
        /// <summary>解码一条 32 位 ARM 指令。</summary>
        /// <param name="encoding">32 位编码。</param>
        /// <param name="address">指令地址。</param>
        /// <param name="instruction">输出。</param>
        /// <returns>识别成功返回 true。</returns>
        /// <remarks>
        /// ARM 态的 PC 是「当前指令地址 + 8」。这不是笔误：A32 的三级流水线
        /// 让 PC 在读指令时已经超前两个字。写成 +4 会让**所有** PC 相对
        /// 分支与 `adr` 类指令整体偏 4 字节。
        /// </remarks>
        [[nodiscard]] static bool DecodeArmWord(UInt32 encoding, UInt64 address,
                                                Arm32Instruction& instruction)
        {
            const Arm32Condition condition = static_cast<Arm32Condition>((encoding >> 28) & 0xFu);
            instruction.Condition = condition;
            const UInt64 pc = address + 8;

            // B / BL：cond 000 1 0 1 L imm24
            if ((encoding & 0x0E000000u) == 0x0A000000u)
            {
                const bool link = (encoding & 0x01000000u) != 0;
                const Int64 offset = SignExtend((encoding & 0x00FFFFFFu), 24) * 4;
                instruction.Opcode = link ? Arm32Opcode::BranchLink : Arm32Opcode::Branch;
                instruction.Target = pc + static_cast<UInt64>(offset);
                return true;
            }
            // BX / BLX（寄存器）：cond 0001 0010 1111 1111 1111 0001 Rm
            if ((encoding & 0x0FFFFFF0u) == 0x012FFF10u ||
                (encoding & 0x0FFFFFF0u) == 0x012FFF30u)
            {
                const bool link = (encoding & 0x20u) != 0;
                instruction.Opcode = link ? Arm32Opcode::BranchLinkExchange
                                          : Arm32Opcode::BranchExchange;
                instruction.Source = static_cast<UInt8>(encoding & 0xFu);
                // 目标由寄存器给出，静态不可知；bit0 = 1 表示切到 Thumb
                instruction.TargetIsThumb = true;
                instruction.Target = 0;
                return true;
            }
            // MOV / MVN（立即数）：
            //   MOV: cond 0011 1010 0000 Rd rot imm8   (opcode 1101)
            //   MVN: cond 0011 1110 0000 Rd rot imm8   (opcode 1111)
            // 判别必须看 bit24..21 的完整 opcode。只看 bit23 会把 MOV
            // 也判成 MVN —— 实测 mov r6,#52 被解成 mvn，立即数还被取了反。
            if ((encoding & 0x0FEF0000u) == 0x03A00000u ||
                (encoding & 0x0FEF0000u) == 0x03E00000u)
            {
                const bool notOp = (encoding & 0x0FEF0000u) == 0x03E00000u;
                const UInt32 rotate = ((encoding >> 8) & 0xFu) * 2;
                const UInt32 imm8 = encoding & 0xFFu;
                const UInt32 rotated = RotateRight(imm8, rotate);
                instruction.Opcode = notOp ? Arm32Opcode::MoveNot : Arm32Opcode::Move;
                instruction.Destination = static_cast<UInt8>((encoding >> 12) & 0xFu);
                instruction.Immediate = static_cast<Int64>(rotated);
                return true;
            }
            // ADD / SUB（立即数）：cond 0010 0 op S Rn Rd rot imm8
            // 判据必须落在 bit27..25 = 001 且 bit25(I)=1、bit26=0 上。
            // 第一版写成 `(enc & 0x0C000000) == 0x04000000 && (enc & 0x02000000) == 0`
            // —— 这两个条件互相矛盾（前者要求 bit26=1，后者要求 bit25=0），
            // 于是整个分支是**死代码**，`add r0, r1, #4` 直接被判成 unknown。
            // clang 不会报这种错：两个条件在语法上都合法，只是永远不同时成立。
            // 注意：ADD/SUB 立即数的 opcode（bit24..21）必须是 0100 / 0010。
            // TST(1000)、CMP(1010)、MOV(1101)、MVN(1111)、MOVW/MOVT 都与它
            // 共享 bit27..26 = 00，只看这两位会把它们全部吞进 ADD/SUB。
            // 实测 `cmp r9, #1` 被判成 `sub`、`tst r10, #0x80` 被判成 `add`。
            if ((encoding & 0x0E000000u) == 0x02000000u &&
                (((encoding >> 21) & 0xFu) == 0x4u || ((encoding >> 21) & 0xFu) == 0x2u))
            {
                const bool subtract = ((encoding >> 21) & 0xFu) == 0x2u;
                const UInt32 rotate = ((encoding >> 8) & 0xFu) * 2;
                const UInt32 imm8 = encoding & 0xFFu;
                instruction.Opcode = subtract ? Arm32Opcode::Sub : Arm32Opcode::Add;
                instruction.Destination = static_cast<UInt8>((encoding >> 12) & 0xFu);
                instruction.Source = static_cast<UInt8>((encoding >> 16) & 0xFu);
                instruction.Immediate = static_cast<Int64>(RotateRight(imm8, rotate));
                return true;
            }
            // ADD / SUB（寄存器）：cond 000 0010 0 / 0100 Rn Rd imm5 type 0 Rm
            // ADD / SUB（寄存器）：cond 0000 0 op S Rn Rd imm5 type 0 Rm
            // bit27..25 = 000、bit4 = 0（不是寄存器移位形式）。
            if ((encoding & 0x0E000000u) == 0x00000000u &&
                (encoding & 0x00000010u) == 0x00000000u &&
                (((encoding >> 21) & 0xFu) == 0x4u || ((encoding >> 21) & 0xFu) == 0x2u))
            {
                const bool subtract = ((encoding >> 21) & 0xFu) == 0x2u;
                instruction.Opcode = subtract ? Arm32Opcode::Sub : Arm32Opcode::Add;
                instruction.Destination = static_cast<UInt8>((encoding >> 12) & 0xFu);
                instruction.Source = static_cast<UInt8>((encoding >> 16) & 0xFu);
                instruction.Source2 = static_cast<UInt8>(encoding & 0xFu);
                // 寄存器移位形式携带 imm5（bit11..7）与位移类型（bit6..5）。
                // 第一版丢掉了这两项，于是 `add r10, r11, r12, lsl #2` 与
                // `sub r0, r1, r2, asr #3` 的位移量都报成 0 —— 指令类别对了，
                // 但语义信息（移位多少）丢了，调用方会漏掉「左移 2 位」这类
                // 关键证据。这里把量放在 Immediate 低 8 位、类型放 bit8..9。
                const UInt32 shiftAmount = (encoding >> 7) & 0x1Fu;
                const UInt32 shiftType = (encoding >> 5) & 0x3u;
                instruction.Immediate = static_cast<Int64>(static_cast<UInt64>(shiftAmount) |
                                        (static_cast<UInt64>(shiftType) << 8));
                return true;
            }
            // CMP / TST（立即数）：
            //   CMP: cond 0011 0101 Rn 0000 rot imm8   (opcode 1010, S=1)
            //   TST: cond 0011 0001 Rn 0000 rot imm8   (opcode 1000, S=1)
            // 两者的差异在 bit 24..21 的 opcode，且 bit20 (S) 固定为 1。
            // 第一版把条件写成同一个值比较两次（`A == x || A == x`），
            // 于是 TST 分支永远不可能命中 —— 这类「复制粘贴后忘改」的
            // 判据在语法上完全合法，只能靠对照指令语料发现。
            // 掩码必须与判别位对齐：bit27..21 是 opcode、bit20 是 S。
            // 用 0x0FB00000 会把 bit20 掩掉，于是 CMP 与 TST 无法区分，
            // 而且目标值 0x03100000 / 0x03500000 里 bit20 是「必然被掩掉」的位 ——
            // clang 的 -Wtautological-bitwise-compare 正是因此报警：
            // 掩掉之后 `(x & mask) == target` 恒假，整个分支成了死代码。
            if ((encoding & 0x0FD00000u) == 0x03500000u ||   // CMP: opcode 1010
                (encoding & 0x0FD00000u) == 0x03100000u)     // TST: opcode 1000
            {
                const bool test = (encoding & 0x0FD00000u) == 0x03100000u;
                const UInt32 rotate = ((encoding >> 8) & 0xFu) * 2;
                instruction.Opcode = test ? Arm32Opcode::Test : Arm32Opcode::Compare;
                instruction.Source = static_cast<UInt8>((encoding >> 16) & 0xFu);
                instruction.Immediate = static_cast<Int64>(RotateRight(encoding & 0xFFu, rotate));
                return true;
            }
            // MOVW / MOVT：cond 0011 0000 / 0100 imm4 Rd imm12
            // 同样是掩码对齐问题：MOVW/MOVT 的区别在 bit22，0x0FB00000 会把它掩掉。
            // 改用 0x0FF00000，并把判别值写成完整的 0x03000000 / 0x03400000。
            if ((encoding & 0x0FF00000u) == 0x03000000u || (encoding & 0x0FF00000u) == 0x03400000u)
            {
                const bool top = (encoding & 0x0FF00000u) == 0x03400000u;
                const UInt32 imm16 = ((encoding >> 4) & 0xF000u) | (encoding & 0xFFFu);
                instruction.Opcode = top ? Arm32Opcode::MoveTop : Arm32Opcode::MoveWide;
                instruction.Destination = static_cast<UInt8>((encoding >> 12) & 0xFu);
                instruction.Immediate = static_cast<Int64>(imm16);
                return true;
            }
            // LDR / STR（立即数）：cond 010 P U B W L Rn Rd imm12
            // 判别位就是 bit27..26 = 01（0x04000000）。**不要**再附加
            // 「bit25 != 0」这类条件：bit25 在单数据传送里承载 I 位
            // （0 = 立即数偏移，1 = 寄存器偏移），立即数形式恰恰是 0。
            // 第一版加了那条条件，于是所有 `ldr rX,[rY,#imm]` 都被判成 unknown。
            if ((encoding & 0x0C000000u) == 0x04000000u)
            {
                const bool byteAccess = (encoding & 0x00400000u) != 0;
                const bool load = (encoding & 0x00100000u) != 0;
                const bool add = (encoding & 0x00800000u) != 0;
                const UInt32 imm12 = encoding & 0xFFFu;
                instruction.Destination = static_cast<UInt8>((encoding >> 12) & 0xFu);
                instruction.Source = static_cast<UInt8>((encoding >> 16) & 0xFu);
                instruction.Offset = add ? static_cast<Int64>(imm12)
                                         : -static_cast<Int64>(imm12);
                if (byteAccess)
                {
                    instruction.Opcode = load ? Arm32Opcode::LoadByte : Arm32Opcode::StoreByte;
                }
                else
                {
                    instruction.Opcode = load ? Arm32Opcode::Load : Arm32Opcode::Store;
                }
                return true;
            }
            // PUSH / POP：cond 100 P 0 1 0 0 1 0 0 1 1 0 1 Rm list（STMDB/LDMIA sp!）
            if ((encoding & 0x0FFF0000u) == 0x092D0000u)
            {
                instruction.Opcode = Arm32Opcode::Push;
                instruction.RegisterList = static_cast<UInt16>(encoding & 0xFFFFu);
                return true;
            }
            if ((encoding & 0x0FFF0000u) == 0x08BD0000u)
            {
                instruction.Opcode = Arm32Opcode::Pop;
                instruction.RegisterList = static_cast<UInt16>(encoding & 0xFFFFu);
                return true;
            }
            // NOP：cond 0011 0010 0000 1111 0000 0000 0000 0000
            if ((encoding & 0x0FFFFFFFu) == 0x0320F000u)
            {
                instruction.Opcode = Arm32Opcode::NoOperation;
                return true;
            }
            return false;
        }

        /// <summary>解码一条 16 位 Thumb 指令。</summary>
        /// <param name="halfword">16 位编码。</param>
        /// <param name="address">指令地址。</param>
        /// <param name="instruction">输出。</param>
        /// <returns>识别成功返回 true。</returns>
        /// <remarks>
        /// Thumb-1 的 PC 相对基准是「当前指令 + 4」—— 与 ARM 态的 +8 不同。
        /// 很多反汇编器在这里统一用 +4 处理两种状态，结果 ARM 态的分支全偏。
        /// </remarks>
        [[nodiscard]] static bool DecodeThumb16(UInt16 halfword, UInt64 address,
                                                Arm32Instruction& instruction)
        {
            const UInt64 pc = address + 4;

            // 无条件 B：11100 imm11（目标 = pc + imm11×2）
            if ((halfword & 0xF800u) == 0xE000u)
            {
                const Int64 offset = SignExtend(halfword & 0x7FFu, 11) * 2;
                instruction.Opcode = Arm32Opcode::Branch;
                instruction.Target = pc + static_cast<UInt64>(offset);
                return true;
            }
            // 条件 B：1101 cond imm8（cond 不等于 1110/1111）
            if ((halfword & 0xF000u) == 0xD000u)
            {
                const UInt32 cond = (halfword >> 8) & 0xFu;
                if (cond == 0xEu || cond == 0xFu)
                {
                    return false; // 这两条编码属于 UDF / SVC，不在本模块范围
                }
                const Int64 offset = SignExtend(halfword & 0xFFu, 8) * 2;
                instruction.Opcode = Arm32Opcode::Branch;
                instruction.Condition = static_cast<Arm32Condition>(cond);
                instruction.Target = pc + static_cast<UInt64>(offset);
                return true;
            }
            // BX / BLX（寄存器）：0100 0111 0 Rm 000 / 0100 0111 1 Rm 000
            // BX / BLX（寄存器）：0100 0111 L Rm 000
            // 掩码 0xFF87 会把 bit3..6（Rm）也掩掉，于是 0x4798（blx r3）
            // 与 0x4700 相与后虽然相等，但紧接着读 Rm 时取到的是被掩掉的位。
            // 这里改用 0xFF07：保留 L(bit7) 与 Rm，只把 bit2..0 当作固定的 000。
            if ((halfword & 0xFF07u) == 0x4700u && (halfword & 0x0007u) == 0x0000u)
            {
                const bool link = (halfword & 0x0080u) != 0;
                instruction.Opcode = link ? Arm32Opcode::BranchLinkExchange
                                          : Arm32Opcode::BranchExchange;
                instruction.Source = static_cast<UInt8>((halfword >> 3) & 0xFu);
                instruction.TargetIsThumb = true;
                return true;
            }
            // ADDS / SUBS（立即数）：001 1 0 op imm3 Rn Rd
            if ((halfword & 0xF800u) == 0x3000u)
            {
                const bool subtract = (halfword & 0x0800u) != 0;
                instruction.Opcode = subtract ? Arm32Opcode::Sub : Arm32Opcode::Add;
                instruction.Destination = static_cast<UInt8>(halfword & 0x7u);
                instruction.Source = static_cast<UInt8>((halfword >> 3) & 0x7u);
                instruction.Immediate = static_cast<Int64>((halfword >> 6) & 0x7u);
                return true;
            }
            // MOVS（立即数）：001 00 Rd imm8
            if ((halfword & 0xF800u) == 0x2000u)
            {
                instruction.Opcode = Arm32Opcode::Move;
                instruction.Destination = static_cast<UInt8>((halfword >> 8) & 0x7u);
                instruction.Immediate = static_cast<Int64>(halfword & 0xFFu);
                return true;
            }
            // ADDS / SUBS（立即数, T1）：000 1 1 1 0 imm3 Rn Rd  (0x1C00..0x1DFF)
            // 注意与下面的寄存器形式（0x1800..0x1BFF）区分：
            // bit10 = 1 表示立即数形式，bit10 = 0 才是寄存器形式。
            // 第一版漏掉了立即数形式，于是汇编器输出的 `adds r0, r1, #4`
            // （编码 0x1D08）全部被判成 unknown。
            // 判别必须用 0xFC00（bit15..10），因为 bit9 是立即数的一部分，
            // 用 0xFE00 会把 bit9 一起固定，于是 `subs r2, r3, #2`（0x1E9A）
            // 因为 imm3 的最高位落在 bit9 上而被判成不匹配。
            if ((halfword & 0xFC00u) == 0x1C00u)
            {
                const bool subtract = (halfword & 0x0200u) != 0;
                instruction.Opcode = subtract ? Arm32Opcode::Sub : Arm32Opcode::Add;
                instruction.Destination = static_cast<UInt8>(halfword & 0x7u);
                instruction.Source = static_cast<UInt8>((halfword >> 3) & 0x7u);
                instruction.Immediate = static_cast<Int64>((halfword >> 6) & 0x7u);
                return true;
            }
            // ADDS / SUBS（寄存器）：0001 100 Rm Rn Rd
            // 同样用 0xFC00：bit9 属于 Rm 字段，0xFE00 会把 0x1A88 判成不匹配。
            if ((halfword & 0xFC00u) == 0x1800u)
            {
                const bool subtract = (halfword & 0x0200u) != 0;
                instruction.Opcode = subtract ? Arm32Opcode::Sub : Arm32Opcode::Add;
                instruction.Destination = static_cast<UInt8>(halfword & 0x7u);
                instruction.Source = static_cast<UInt8>((halfword >> 3) & 0x7u);
                instruction.Source2 = static_cast<UInt8>((halfword >> 6) & 0x7u);
                return true;
            }
            // LDR / STR（立即数，字）：011 B L imm5 Rn Rt
            if ((halfword & 0xE000u) == 0x6000u)
            {
                const bool byteAccess = (halfword & 0x1000u) != 0;
                const bool load = (halfword & 0x0800u) != 0;
                const UInt32 imm5 = (halfword >> 6) & 0x1Fu;
                instruction.Destination = static_cast<UInt8>(halfword & 0x7u);
                instruction.Source = static_cast<UInt8>((halfword >> 3) & 0x7u);
                // 字访问的位移按 4 字节缩放，字节访问按 1 字节
                instruction.Offset = byteAccess ? static_cast<Int64>(imm5)
                                                : static_cast<Int64>(imm5) * 4;
                if (byteAccess)
                {
                    instruction.Opcode = load ? Arm32Opcode::LoadByte : Arm32Opcode::StoreByte;
                }
                else
                {
                    instruction.Opcode = load ? Arm32Opcode::Load : Arm32Opcode::Store;
                }
                return true;
            }
            // PUSH：1011 010 M register_list
            if ((halfword & 0xFE00u) == 0xB400u)
            {
                instruction.Opcode = Arm32Opcode::Push;
                instruction.RegisterList = static_cast<UInt16>(halfword & 0xFFu);
                if ((halfword & 0x0100u) != 0)
                {
                    // M = 1 表示「额外压入 LR」，LR 是 R14，所以置 **bit14**。
                    // 第一版写成 0x8000（bit15 = PC）—— `push {r4,r5,lr}` 于是
                    // 被报成带 PC 的压栈，调用方据此会误判函数不在栈帧里保存返回地址。
                    instruction.RegisterList = static_cast<UInt16>(instruction.RegisterList | 0x4000u);
                }
                return true;
            }
            // POP：1011 110 P register_list
            if ((halfword & 0xFE00u) == 0xBC00u)
            {
                instruction.Opcode = Arm32Opcode::Pop;
                instruction.RegisterList = static_cast<UInt16>(halfword & 0xFFu);
                if ((halfword & 0x0100u) != 0)
                {
                    instruction.RegisterList = static_cast<UInt16>(instruction.RegisterList | 0x8000u);
                }
                return true;
            }
            // CMP（立即数）：001 01 Rn imm8
            if ((halfword & 0xF800u) == 0x2800u)
            {
                instruction.Opcode = Arm32Opcode::Compare;
                instruction.Source = static_cast<UInt8>((halfword >> 8) & 0x7u);
                instruction.Immediate = static_cast<Int64>(halfword & 0xFFu);
                return true;
            }
            // NOP：1011 1111 0000 0000
            if (halfword == 0xBF00u)
            {
                instruction.Opcode = Arm32Opcode::NoOperation;
                return true;
            }
            return false;
        }

        /// <summary>解码 Thumb-2 的 32 位形式（仅 B.W / BL）。</summary>
        /// <param name="first">第一个半字。</param>
        /// <param name="second">第二个半字。</param>
        /// <param name="address">指令地址。</param>
        /// <param name="instruction">输出。</param>
        /// <returns>识别成功返回 true。</returns>
        /// <remarks>
        /// 只识别 `BL`（11110 S imm10 11 J1 1 J2 imm11）与 `B.W`（…10 …）。
        /// 其余 Thumb-2 32 位编码（数据处理、加载/存储多寄存器等）返回 false。
        ///
        /// **立即数的拼接顺序**是关键：S 位在第一个半字的 bit10，
        /// J1/J2 在第二个半字的 bit13/bit11，最终偏移是
        /// `S:I1:I2:imm10:imm11:0`，其中 `I1 = NOT(J1 XOR S)`、
        /// `I2 = NOT(J2 XOR S)`。直接把 imm10 与 imm11 拼起来会漏掉
        /// 符号位与两个「取反异或」出来的中间位 —— 跳远分支就会全错。
        /// </remarks>
        [[nodiscard]] static bool DecodeThumb2(UInt16 first, UInt16 second, UInt64 address,
                                               Arm32Instruction& instruction)
        {
            if ((first & 0xF800u) != 0xF000u)
            {
                return false; // 不是 BL / B.W 的 T4 / T3 编码
            }
            const bool link = (second & 0x4000u) != 0;
            if (!link && (second & 0x1000u) != 0)
            {
                // 第二个半字的 bit14 = 0 且 bit12 = 0 才是 B.W（T4）
                const UInt32 s = (first >> 10) & 1u;
                const UInt32 j1 = (second >> 13) & 1u;
                const UInt32 j2 = (second >> 11) & 1u;
                if ((second & 0x5000u) != 0)
                {
                    return false;
                }
                const UInt32 i1 = (~(j1 ^ s)) & 1u;
                const UInt32 i2 = (~(j2 ^ s)) & 1u;
                const UInt32 imm10 = first & 0x3FFu;
                const UInt32 imm11 = second & 0x7FFu;
                const UInt32 raw = (s << 20) | (i1 << 19) | (i2 << 18) | (imm10 << 11) | (imm11 << 1);
                const Int64 offset = SignExtend(raw, 21);
                instruction.Opcode = Arm32Opcode::Branch;
                instruction.Size = 4;
                instruction.Target = (address + 4) + static_cast<UInt64>(offset);
                return true;
            }
            if (link)
            {
                const UInt32 s = (first >> 10) & 1u;
                const UInt32 j1 = (second >> 13) & 1u;
                const UInt32 j2 = (second >> 11) & 1u;
                const UInt32 i1 = (~(j1 ^ s)) & 1u;
                const UInt32 i2 = (~(j2 ^ s)) & 1u;
                const UInt32 imm10 = first & 0x3FFu;
                const UInt32 imm11 = second & 0x7FFu;
                const UInt32 raw = (s << 24) | (i1 << 23) | (i2 << 22) | (imm10 << 12) | (imm11 << 1);
                const Int64 offset = SignExtend(raw, 25);
                instruction.Opcode = Arm32Opcode::BranchLink;
                instruction.Size = 4;
                instruction.Target = (address + 4) + static_cast<UInt64>(offset);
                return true;
            }
            return false;
        }

        /// <summary>循环右移（ARM 的旋转立即数）。</summary>
        /// <param name="value">32 位值。</param>
        /// <param name="amount">旋转位数（0..30，偶数）。</param>
        /// <returns>旋转后的值。</returns>
        /// <remarks>
        /// ARM 的立即数编码是「8 位值 + 4 位旋转量 × 2」。
        /// 旋转量为 0 时必须直接返回原值 —— 若写成 `value >> (32 - 0)`，
        /// 移位计数 32 是未定义行为，在 x64 上会变成不移位。
        /// </remarks>
        [[nodiscard]] static UInt32 RotateRight(UInt32 value, UInt32 amount)
        {
            const UInt32 shift = amount & 0x1Fu;
            if (shift == 0)
            {
                return value;
            }
            return (value >> shift) | (value << (32 - shift));
        }

        /// <summary>把 <paramref name="bits"/> 位有符号扩展成 Int64。</summary>
        /// <param name="value">待扩展的位域。</param>
        /// <param name="bits">位宽。</param>
        /// <returns>符号扩展后的值。</returns>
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
    };
} // namespace ASL::ReverseEngineering
