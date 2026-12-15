#pragma once

// ============================================================================
//  ASL/Emulation/RiscV/Rv32PeepholeOptimizer.h
//  RV32IM 机器码窥孔优化器（只减不增、分支偏移自动重定位）
//
//  定位
//  --------------------------------------------------------------------------
//  `Rv32MiniCompiler` / `Rv32Assembler` 产出的指令序列里存在大量“逐表达式
//  直译”留下的冗余：`addi rd, rd, 0`、`jal x0, 4`（跳到下一条，等价于直落）、
//  `lui rd, 0` + `addi rd, rd, lo` 这类常量物化、连续的小立即数加法、以及
//  被后一条指令覆盖的纯寄存器写入。本文件在机器码层做**保守**的窥孔优化：
//
//    * 只删除或合并，绝不插入、绝不改变剩余指令的相对顺序；
//    * 只有确认无副作用（不访存、不改变控制流、不读被删除值）时才删；
//    * 删除会改变指令下标，因此最后统一重定位所有 B/J 型偏移。
//
//  这样优化后的程序仍然可以直接投喂 `Rv32Cpu`，也可以交给 `Rv32ElfWriter`。
//
//  规则（按执行顺序，顺序即语义的一部分）
//  --------------------------------------------------------------------------
//  1. `addi rd, rd, a` 紧邻 `addi rd, rd, b`（或 `addi rd, x0, a` 紧邻
//     `addi rd, rd, b`）合并成一条 `addi`，前提是 `a + b` 落在 12 位有符号
//     范围 [-2048, 2047]。合并保留第一条的位置，删除第二条。
//  2. `lui rd, imm20` 紧邻 `addi rd, rd, lo`，若合成值
//     `(imm20 << 12) + sext12(lo)` 恰好能被 12 位有符号立即数表示，则折叠成
//     `addi rd, x0, value`。注意：由于 12 位窗口只有 4096 宽，这条规则实际
//     只在 `imm20 == 0`（以及 `rd == 0` 的退化情形）时成立。
//  3. 相邻两条纯寄存器写入指令（`lui` / `auipc` / `addi`）写同一个 `rd`，
//     且后一条不读 `rd` 时，前一条的结果被完全覆盖，删除前一条。这是局部
//     的死存储消除，处理 `lui rd, A; lui rd, B`、`addi rd, x0, a;
//     addi rd, x0, b` 等模式。
//  4. 删除空操作：
//       * `addi rd, rd, 0`（含 `addi x0, x0, 0`）；
//       * `addi x0, rs1, imm`（写零寄存器，结果被硬件丢弃）；
//       * `lui x0, imm20` / `auipc x0, imm20`；
//       * `jal x0, 4`（目标就是下一条指令，等价于直落）。
//  5. 删除终结指令之后的死代码，直到下一个**静态跳转目标**为止：
//       * `jal x0, offset`（`offset != 4`）：无链接的无条件跳转；
//       * `addi x17, x0, 2` 紧跟的 `ecall`：RV32Host 约定 a7 = 2 为 exit，
//         宿主处理后不再推进 Pc，后续指令不可达。
//     只要程序里出现任何 `jalr`（间接跳转/返回），整个死代码规则被禁用：
//     间接跳转的目标是运行期值，静态无法证明“后面不可达”。
//
//  安全边界
//  --------------------------------------------------------------------------
//  * 任何分支/跳转的**目标指令都不删除**：规则 1/2 只在第二条不是目标时
//    合并，规则 3/4 不删目标指令，规则 5 在目标处停止。因此压缩后每个目标
//    仍然存在，偏移重定位是单射的。
//  * `auipc` 的值 = 指令地址 + 立即数，删除它之前的指令会改变其值。为此
//    本优化器找出**最后一条 auipc 的下标**，把它及其之前的全部指令视为
//    “受保护前缀”：不删除、不合并掉其中任何一条（可以原地改写第一条，因为
//    改写保持净语义和指令条数）。这样所有 auipc 的地址都不会移动；之后的
//    指令可以正常优化。没有 auipc 时没有保护前缀。
//  * `jal rd, offset`（`rd != 0`）的链接值是运行期的 “当前 Pc + 4”。优化
//    移动指令后该值随之改变，但返回点（JAL 的下一条）也一起移动，因此
//    “调用 -> 返回” 语义仍然成立；把链接值当数据保存、比较或打印的代码
//    不在本优化器的支持范围内。
//  * 非法指令（例如 funct3 = 2/3 的分支）不参与任何规则，原样保留；它们
//    不产生静态目标，也不被视为终结指令。
//  * 输入被视为**自包含代码段**：所有 B/J 目标必须落在 [0, count) 内，否则
//    返回 `TargetOutOfRange`；跨段跳转请对每一段分别优化。
//
//  偏移重定位
//  --------------------------------------------------------------------------
//  先按保留位图把指令压缩到前面（原地安全：写指针永不超前读指针），再用
//  位图的 rank 查询把每条保留的 B/J 型指令的旧目标映射到新下标：
//      newDelta = (newTarget - newIndex) * 4
//  映射单调且斜率 <= 1，因此偏移只会变小、不会新增越界；仍做防御性检查，
//  越界时返回 `RelocationOverflow`。
//
//  复杂度与内存
//  --------------------------------------------------------------------------
//  * 主体是若干轮线性扫描：每轮至多一条规则生效，生效即压缩并重算目标；
//    每轮至少删除一条指令，因此轮数有界（上限 `MaxPasses`）。
//  * 目标位图与保留位图各有 16384 位（各 2 KiB），rank 前缀表 257 项；
//    全部在栈上，无堆分配、无异常。
//  * 输入输出可以为同一缓冲区（原地优化）；异地时要求不重叠。
// ============================================================================

#include "../../Core/Types.h"
#include "Rv32Encoder.h"

#include <cstring>

namespace ASL::Emulation::RiscV
{
    /// <summary>窥孔优化错误码（数值稳定，供向量表与名称函数使用）。</summary>
    enum class Rv32PeepholeError : UInt8
    {
        /// <summary>优化成功。</summary>
        None = 0,
        /// <summary>输入或输出指针为空（`count > 0` 时）。</summary>
        InvalidArgument,
        /// <summary>指令条数超过 16384 的内部分析上限。</summary>
        TooManyInstructions,
        /// <summary>调用方输出缓冲区容不下输入指令（本优化器只减不增）。</summary>
        OutputTooSmall,
        /// <summary>分支/跳转的静态目标落在程序之外。</summary>
        TargetOutOfRange,
        /// <summary>分支/跳转目标不是 4 字节对齐（落在字中间）。</summary>
        UnalignedTarget,
        /// <summary>重定位后的偏移超出 B/J 型字段范围（防御性检查，正常输入不会触发）。</summary>
        RelocationOverflow
    };

    /// <summary>一次优化的统计信息。</summary>
    struct Rv32PeepholeStats final
    {
        /// <summary>输入指令条数。</summary>
        UInt32 InputInstructions = 0;
        /// <summary>输出指令条数；`InputInstructions - OutputInstructions` 即删除条数。</summary>
        UInt32 OutputInstructions = 0;
        /// <summary>成功执行的合并次数（每条合并删除一条指令）。</summary>
        UInt32 MergeCount = 0;
        /// <summary>规则扫描轮数（含最后没有变化的收尾轮）。</summary>
        UInt32 PassCount = 0;
    };

    namespace PeepholeDetail
    {
        /// <summary>指令条数分析上限（与汇编器一致）。</summary>
        inline constexpr UInt32 MaxInstructions = 16384u;
        /// <summary>位图的 64 位字数（16384 / 64）。</summary>
        inline constexpr UInt32 BitmapWordCount = MaxInstructions / 64u;
        /// <summary>rank 前缀表项数（多一项用于 position == 16384）。</summary>
        inline constexpr UInt32 PrefixEntryCount = BitmapWordCount + 1u;
        /// <summary>规则扫描轮数上限（每轮至少删除一条，正常代码远小于此）。</summary>
        inline constexpr UInt32 MaxPasses = 64u;

        /// <summary>64 位 popcount（可移植的 SWAR 实现，避免依赖编译器内建）。</summary>
        /// <param name="value">待统计的值。</param>
        /// <returns>置位个数。</returns>
        [[nodiscard]] inline UInt32 PopCount64(UInt64 value) noexcept
        {
            value = value - ((value >> 1) & 0x5555555555555555ull);
            value = (value & 0x3333333333333333ull) + ((value >> 2) & 0x3333333333333333ull);
            value = (value + (value >> 4)) & 0x0F0F0F0F0F0F0F0Full;
            return static_cast<UInt32>((value * 0x0101010101010101ull) >> 56);
        }

        /// <summary>定长位图 + rank 前缀表。</summary>
        struct Bitmap final
        {
            /// <summary>置位表。</summary>
            UInt64 Words[BitmapWordCount] = {};
            /// <summary>每 64 位一块的前缀置位计数。</summary>
            UInt32 Prefix[PrefixEntryCount] = {};

            /// <summary>全部置 1（同时把 count 之外的位也置 1，调用方只查询有效下标）。</summary>
            void SetAll() noexcept
            {
                for (UInt32 i = 0; i < BitmapWordCount; ++i)
                {
                    Words[i] = ~0ull;
                }
            }

            /// <summary>全部清 0。</summary>
            void ClearAll() noexcept
            {
                for (UInt32 i = 0; i < BitmapWordCount; ++i)
                {
                    Words[i] = 0ull;
                }
            }

            /// <summary>置位一个下标。</summary>
            /// <param name="index">下标，必须小于 16384。</param>
            void Set(UInt32 index) noexcept { Words[index >> 6] |= (1ull << (index & 63u)); }

            /// <summary>清除一个下标。</summary>
            /// <param name="index">下标，必须小于 16384。</param>
            void Clear(UInt32 index) noexcept { Words[index >> 6] &= ~(1ull << (index & 63u)); }

            /// <summary>查询一个下标。</summary>
            /// <param name="index">下标，必须小于 16384。</param>
            /// <returns>置位返回 true。</returns>
            [[nodiscard]] bool Test(UInt32 index) const noexcept
            {
                return ((Words[index >> 6] >> (index & 63u)) & 1ull) != 0ull;
            }

            /// <summary>按有效条数重建 rank 前缀表。</summary>
            /// <param name="count">有效指令条数（&lt;= 16384）。</param>
            void BuildPrefix(UInt32 count) noexcept
            {
                const UInt32 blocks = (count + 63u) >> 6;
                Prefix[0] = 0;
                for (UInt32 block = 1; block <= blocks; ++block)
                {
                    Prefix[block] = Prefix[block - 1] + PopCount64(Words[block - 1]);
                }
            }

            /// <summary>查询 [0, position) 内的置位数；需先调用 <c>BuildPrefix</c>。</summary>
            /// <param name="position">0 基位置，允许等于有效条数。</param>
            /// <returns>置位个数。</returns>
            [[nodiscard]] UInt32 Rank(UInt32 position) const noexcept
            {
                const UInt32 block = position >> 6;
                UInt32 bits = Prefix[block];
                const UInt32 offset = position & 63u;
                if (offset != 0u)
                {
                    bits += PopCount64(Words[block] & ((1ull << offset) - 1ull));
                }
                return bits;
            }
        };

        /// <summary>主操作码。</summary>
        [[nodiscard]] inline UInt32 Opcode(UInt32 word) noexcept { return word & 0x7Fu; }
        /// <summary>目的寄存器。</summary>
        [[nodiscard]] inline UInt32 Rd(UInt32 word) noexcept { return (word >> 7) & 0x1Fu; }
        /// <summary>第一源寄存器。</summary>
        [[nodiscard]] inline UInt32 Rs1(UInt32 word) noexcept { return (word >> 15) & 0x1Fu; }
        /// <summary>第二源寄存器。</summary>
        [[nodiscard]] inline UInt32 Rs2(UInt32 word) noexcept { return (word >> 20) & 0x1Fu; }
        /// <summary>3 位功能码。</summary>
        [[nodiscard]] inline UInt32 Funct3(UInt32 word) noexcept { return (word >> 12) & 0x7u; }

        /// <summary>把低 12 位按有符号解释。</summary>
        /// <param name="bits">含 12 位立即数的位段。</param>
        /// <returns>符号扩展后的值。</returns>
        [[nodiscard]] inline Int32 Sext12(UInt32 bits) noexcept
        {
            return static_cast<Int32>((bits & 0xFFFu) << 20) >> 20;
        }

        /// <summary>I 型立即数。</summary>
        [[nodiscard]] inline Int32 ImmediateI(UInt32 word) noexcept { return Sext12(word >> 20); }

        /// <summary>B 型立即数（字节偏移，符号扩展）。</summary>
        [[nodiscard]] inline Int32 ImmediateB(UInt32 word) noexcept
        {
            const UInt32 immediate = (((word >> 31) & 1u) << 12) | (((word >> 25) & 0x3Fu) << 5) |
                                     (((word >> 8) & 0xFu) << 1) | (((word >> 7) & 1u) << 11);
            return static_cast<Int32>(immediate << 19) >> 19;
        }

        /// <summary>J 型立即数（字节偏移，符号扩展）。</summary>
        [[nodiscard]] inline Int32 ImmediateJ(UInt32 word) noexcept
        {
            const UInt32 immediate = (((word >> 31) & 1u) << 20) | (((word >> 12) & 0xFFu) << 12) |
                                     (((word >> 20) & 1u) << 11) | (((word >> 21) & 0x3FFu) << 1);
            return static_cast<Int32>(immediate << 11) >> 11;
        }

        /// <summary>32 位位模式是否能由 12 位有符号立即数符号扩展得到。</summary>
        /// <param name="value">32 位位模式。</param>
        /// <returns>可表示返回 true。</returns>
        [[nodiscard]] inline bool FitsSigned12(UInt32 value) noexcept
        {
            return value < 0x800u || value >= 0xFFFFF800u;
        }

        /// <summary>是否为无副作用的空操作（规则 4）。</summary>
        /// <param name="word">指令字。</param>
        /// <returns>可安全删除返回 true（前提是它不是跳转目标）。</returns>
        [[nodiscard]] inline bool IsNoOp(UInt32 word) noexcept
        {
            const UInt32 opcode = Opcode(word);
            const UInt32 rd = Rd(word);
            if (opcode == 0x37u || opcode == 0x17u)
            {
                return rd == 0u;  // LUI / AUIPC 写 x0
            }
            if (opcode == 0x13u && Funct3(word) == 0u)
            {
                if (rd == 0u)
                {
                    return true;  // ADDI 写 x0
                }
                return rd == Rs1(word) && (word >> 20) == 0u;  // addi rd, rd, 0
            }
            if (opcode == 0x6Fu && rd == 0u)
            {
                return ImmediateJ(word) == 4;  // jal x0, 4 = 直落
            }
            return false;
        }

        /// <summary>是否为纯寄存器写入（LUI / AUIPC / ADDI）。</summary>
        [[nodiscard]] inline bool WritesRegister(UInt32 word, UInt32& rd) noexcept
        {
            const UInt32 opcode = Opcode(word);
            if (opcode == 0x37u || opcode == 0x17u)
            {
                rd = Rd(word);
                return true;
            }
            if (opcode == 0x13u && Funct3(word) == 0u)
            {
                rd = Rd(word);
                return true;
            }
            return false;
        }

        /// <summary>该纯写入指令是否读取指定寄存器。</summary>
        [[nodiscard]] inline bool ReadsRegister(UInt32 word, UInt32 reg) noexcept
        {
            return Opcode(word) == 0x13u && Rs1(word) == reg;
        }

        /// <summary>是否为会终止当前直线段的指令（规则 5）。</summary>
        /// <param name="words">当前指令数组。</param>
        /// <param name="index">待判定指令下标。</param>
        /// <param name="targets">当前程序的目标位图。</param>
        /// <returns>后续直线指令不可达返回 true。</returns>
        [[nodiscard]] inline bool IsTerminator(const UInt32* words, UInt32 index,
                                               const Bitmap& targets) noexcept
        {
            const UInt32 word = words[index];
            if (Opcode(word) == 0x6Fu && Rd(word) == 0u && ImmediateJ(word) != 4)
            {
                return true;  // jal x0, 非直落
            }
            if (word == Encoder::Ecall())
            {
                // 只有“上一条恰好是 a7 = 2”的 exit 才确定不返回；宿主对 write
                // 等调用会把 Pc 推过 ECALL 继续执行。
                if (index == 0u || targets.Test(index))
                {
                    return false;
                }
                const UInt32 previous = words[index - 1u];
                return Opcode(previous) == 0x13u && Funct3(previous) == 0u &&
                       Rd(previous) == 17u && Rs1(previous) == 0u &&
                       ImmediateI(previous) == 2;
            }
            return false;
        }
    }  // namespace PeepholeDetail

    /// <summary>RV32IM 机器码窥孔优化器。</summary>
    class Rv32PeepholeOptimizer final
    {
    public:
        /// <summary>指令条数分析上限。</summary>
        static constexpr UInt32 MaxInstructions = PeepholeDetail::MaxInstructions;

        /// <summary>优化一段 RV32IM 指令序列。</summary>
        /// <param name="input">输入指令数组；`count == 0` 时可为空。</param>
        /// <param name="count">输入指令条数（&lt;= 16384）。</param>
        /// <param name="output">输出缓冲区；允许与 <paramref name="input"/> 相同（原地优化），
        /// 不同时要求不重叠。</param>
        /// <param name="capacity">输出缓冲区可容纳的指令条数，必须 &gt;= <paramref name="count"/>。</param>
        /// <param name="outputCount">输出：优化后的指令条数；失败时为 0。</param>
        /// <param name="stats">可选输出：本次优化的统计信息。</param>
        /// <returns>错误码；成功为 <c>None</c>。</returns>
        [[nodiscard]] static Rv32PeepholeError Optimize(const UInt32* input, SizeType count,
                                                        UInt32* output, SizeType capacity,
                                                        SizeType& outputCount,
                                                        Rv32PeepholeStats* stats = nullptr) noexcept
        {
            outputCount = 0;
            if (stats != nullptr)
            {
                *stats = Rv32PeepholeStats{};
            }
            if (count > MaxInstructions)
            {
                return Rv32PeepholeError::TooManyInstructions;
            }
            if (count == 0)
            {
                return Rv32PeepholeError::None;
            }
            if (input == nullptr || output == nullptr)
            {
                return Rv32PeepholeError::InvalidArgument;
            }
            if (capacity < count)
            {
                return Rv32PeepholeError::OutputTooSmall;
            }
            if (input != output)
            {
                std::memcpy(output, input, count * sizeof(UInt32));
            }

            UInt32 instructions = static_cast<UInt32>(count);
            Rv32PeepholeStats local;
            local.InputInstructions = instructions;
            const Rv32PeepholeError error = Run(output, instructions, local);
            if (error != Rv32PeepholeError::None)
            {
                return error;
            }

            local.OutputInstructions = instructions;
            outputCount = static_cast<SizeType>(instructions);
            if (stats != nullptr)
            {
                *stats = local;
            }
            return Rv32PeepholeError::None;
        }

    private:
        /// <summary>别名 <c>Bitmap</c>：等价于声明中的目标类型。</summary>
        using Bitmap = PeepholeDetail::Bitmap;

        /// <summary>规则主循环。</summary>
        [[nodiscard]] static Rv32PeepholeError Run(UInt32* words, UInt32& count,
                                                   Rv32PeepholeStats& stats) noexcept
        {
            Bitmap targets;
            Bitmap keep;
            Rv32PeepholeError error = ComputeTargets(words, count, targets);
            if (error != Rv32PeepholeError::None)
            {
                return error;
            }

            // 最后一条 auipc 的下标：它及其之前的指令必须保持原位置。
            Int64 protectedEnd = -1;
            for (UInt32 i = 0; i < count; ++i)
            {
                if (PeepholeDetail::Opcode(words[i]) == 0x17u)
                {
                    protectedEnd = static_cast<Int64>(i);
                }
            }

            UInt32 passCount = 0;
            UInt32 mergeCount = 0;
            while (passCount < PeepholeDetail::MaxPasses)
            {
                ++passCount;

                keep.SetAll();
                const UInt32 mergedAddi =
                    MergeAddiChains(words, count, targets, keep, protectedEnd);
                if (mergedAddi != 0u)
                {
                    mergeCount += mergedAddi;
                    error = CompactAndRelocate(words, count, keep);
                    if (error != Rv32PeepholeError::None)
                    {
                        return error;
                    }
                    error = ComputeTargets(words, count, targets);
                    if (error != Rv32PeepholeError::None)
                    {
                        return error;
                    }
                    continue;
                }

                keep.SetAll();
                const UInt32 mergedLui =
                    MergeLuiAddi(words, count, targets, keep, protectedEnd);
                if (mergedLui != 0u)
                {
                    mergeCount += mergedLui;
                    error = CompactAndRelocate(words, count, keep);
                    if (error != Rv32PeepholeError::None)
                    {
                        return error;
                    }
                    error = ComputeTargets(words, count, targets);
                    if (error != Rv32PeepholeError::None)
                    {
                        return error;
                    }
                    continue;
                }

                keep.SetAll();
                const UInt32 overwritten =
                    RemoveOverwrittenWrites(words, count, targets, keep, protectedEnd);
                if (overwritten != 0u)
                {
                    error = CompactAndRelocate(words, count, keep);
                    if (error != Rv32PeepholeError::None)
                    {
                        return error;
                    }
                    error = ComputeTargets(words, count, targets);
                    if (error != Rv32PeepholeError::None)
                    {
                        return error;
                    }
                    continue;
                }

                keep.SetAll();
                const UInt32 noOps =
                    RemoveNoOps(words, count, targets, keep, protectedEnd);
                if (noOps != 0u)
                {
                    error = CompactAndRelocate(words, count, keep);
                    if (error != Rv32PeepholeError::None)
                    {
                        return error;
                    }
                    error = ComputeTargets(words, count, targets);
                    if (error != Rv32PeepholeError::None)
                    {
                        return error;
                    }
                    continue;
                }

                keep.SetAll();
                const UInt32 dead =
                    RemoveDeadCode(words, count, targets, keep, protectedEnd);
                if (dead != 0u)
                {
                    error = CompactAndRelocate(words, count, keep);
                    if (error != Rv32PeepholeError::None)
                    {
                        return error;
                    }
                    error = ComputeTargets(words, count, targets);
                    if (error != Rv32PeepholeError::None)
                    {
                        return error;
                    }
                    continue;
                }

                break;
            }

            stats.MergeCount = mergeCount;
            stats.PassCount = passCount;
            return Rv32PeepholeError::None;
        }

        /// <summary>统计所有静态跳转目标并校验其范围/对齐。</summary>
        [[nodiscard]] static Rv32PeepholeError ComputeTargets(const UInt32* words, UInt32 count,
                                                              Bitmap& targets) noexcept
        {
            targets.ClearAll();
            for (UInt32 i = 0; i < count; ++i)
            {
                const UInt32 word = words[i];
                const UInt32 opcode = PeepholeDetail::Opcode(word);
                Int32 byteOffset = 0;
                if (opcode == 0x6Fu)
                {
                    byteOffset = PeepholeDetail::ImmediateJ(word);
                }
                else if (opcode == 0x63u)
                {
                    const UInt32 funct3 = PeepholeDetail::Funct3(word);
                    if (funct3 == 2u || funct3 == 3u)
                    {
                        continue;  // 非法分支：原样保留，不产生目标
                    }
                    byteOffset = PeepholeDetail::ImmediateB(word);
                }
                else
                {
                    continue;
                }

                if ((byteOffset & 3) != 0)
                {
                    return Rv32PeepholeError::UnalignedTarget;
                }
                const Int64 target = static_cast<Int64>(i) + byteOffset / 4;
                if (target < 0 || target >= static_cast<Int64>(count))
                {
                    return Rv32PeepholeError::TargetOutOfRange;
                }
                targets.Set(static_cast<UInt32>(target));
            }
            return Rv32PeepholeError::None;
        }

        /// <summary>规则 1：合并连续的立即数加法。</summary>
        /// <param name="words">指令数组（可原地改写）。</param>
        /// <param name="count">指令条数。</param>
        /// <param name="targets">目标位图。</param>
        /// <param name="keep">输出：保留位图（调用前应全部置 1）。</param>
        /// <param name="protectedEnd">受保护前缀的末下标（含）；小于 0 表示无保护。</param>
        /// <returns>合并次数。</returns>
        static UInt32 MergeAddiChains(UInt32* words, UInt32 count, const Bitmap& targets,
                                      Bitmap& keep, Int64 protectedEnd) noexcept
        {
            UInt32 merges = 0;
            for (UInt32 i = 0; i + 1u < count; ++i)
            {
                if (static_cast<Int64>(i + 1u) <= protectedEnd)
                {
                    continue;  // 删除会移动 auipc
                }
                if (targets.Test(i + 1u))
                {
                    continue;
                }
                const UInt32 first = words[i];
                const UInt32 second = words[i + 1u];
                if (PeepholeDetail::Opcode(first) != 0x13u || PeepholeDetail::Funct3(first) != 0u ||
                    PeepholeDetail::Opcode(second) != 0x13u || PeepholeDetail::Funct3(second) != 0u)
                {
                    continue;
                }
                const UInt32 rd = PeepholeDetail::Rd(first);
                if (PeepholeDetail::Rd(second) != rd || PeepholeDetail::Rs1(second) != rd)
                {
                    continue;
                }
                const UInt32 source = PeepholeDetail::Rs1(first);
                if (source != rd && source != 0u)
                {
                    continue;
                }
                const Int32 sum = PeepholeDetail::ImmediateI(first) + PeepholeDetail::ImmediateI(second);
                if (sum < -2048 || sum > 2047)
                {
                    continue;
                }
                words[i] = Encoder::Addi(rd, source, static_cast<UInt32>(sum));
                keep.Clear(i + 1u);
                ++merges;
                ++i;  // 第二条已删除，直接看下一条
            }
            return merges;
        }

        /// <summary>规则 2：折叠 LUI + ADDI 常量物化。</summary>
        /// <returns>合并次数。</returns>
        static UInt32 MergeLuiAddi(UInt32* words, UInt32 count, const Bitmap& targets,
                                   Bitmap& keep, Int64 protectedEnd) noexcept
        {
            UInt32 merges = 0;
            for (UInt32 i = 0; i + 1u < count; ++i)
            {
                if (static_cast<Int64>(i + 1u) <= protectedEnd)
                {
                    continue;
                }
                if (targets.Test(i + 1u))
                {
                    continue;
                }
                const UInt32 first = words[i];
                const UInt32 second = words[i + 1u];
                if (PeepholeDetail::Opcode(first) != 0x37u ||
                    PeepholeDetail::Opcode(second) != 0x13u ||
                    PeepholeDetail::Funct3(second) != 0u)
                {
                    continue;
                }
                const UInt32 rd = PeepholeDetail::Rd(first);
                if (PeepholeDetail::Rd(second) != rd || PeepholeDetail::Rs1(second) != rd)
                {
                    continue;
                }
                const UInt32 value = (first & 0xFFFFF000u) +
                                     static_cast<UInt32>(PeepholeDetail::ImmediateI(second));
                if (!PeepholeDetail::FitsSigned12(value))
                {
                    continue;
                }
                words[i] = Encoder::Addi(rd, 0u, value);
                keep.Clear(i + 1u);
                ++merges;
                ++i;
            }
            return merges;
        }

        /// <summary>规则 3：删除被后一条纯写入完全覆盖的前一条写入。</summary>
        /// <returns>删除条数。</returns>
        static UInt32 RemoveOverwrittenWrites(UInt32* words, UInt32 count, const Bitmap& targets,
                                              Bitmap& keep, Int64 protectedEnd) noexcept
        {
            UInt32 removed = 0;
            for (UInt32 i = 0; i + 1u < count; ++i)
            {
                if (static_cast<Int64>(i) <= protectedEnd)
                {
                    continue;
                }
                if (targets.Test(i))
                {
                    continue;
                }
                UInt32 firstRd = 0;
                UInt32 secondRd = 0;
                if (!PeepholeDetail::WritesRegister(words[i], firstRd) || firstRd == 0u)
                {
                    continue;
                }
                if (!PeepholeDetail::WritesRegister(words[i + 1u], secondRd) || secondRd != firstRd)
                {
                    continue;
                }
                if (PeepholeDetail::ReadsRegister(words[i + 1u], firstRd))
                {
                    continue;
                }
                keep.Clear(i);
                ++removed;
            }
            return removed;
        }

        /// <summary>规则 4：删除空操作。</summary>
        /// <returns>删除条数。</returns>
        static UInt32 RemoveNoOps(const UInt32* words, UInt32 count, const Bitmap& targets,
                                  Bitmap& keep, Int64 protectedEnd) noexcept
        {
            UInt32 removed = 0;
            for (UInt32 i = 0; i < count; ++i)
            {
                if (static_cast<Int64>(i) <= protectedEnd)
                {
                    continue;
                }
                if (targets.Test(i))
                {
                    continue;
                }
                if (PeepholeDetail::IsNoOp(words[i]))
                {
                    keep.Clear(i);
                    ++removed;
                }
            }
            return removed;
        }

        /// <summary>规则 5：删除终结指令之后的死代码。</summary>
        /// <returns>删除条数。</returns>
        static UInt32 RemoveDeadCode(const UInt32* words, UInt32 count, const Bitmap& targets,
                                     Bitmap& keep, Int64 protectedEnd) noexcept
        {
            // 出现任何间接跳转，静态可达性不再成立，整条规则禁用。
            for (UInt32 i = 0; i < count; ++i)
            {
                if (PeepholeDetail::Opcode(words[i]) == 0x67u)
                {
                    return 0;
                }
            }

            UInt32 removed = 0;
            bool dead = false;
            for (UInt32 i = 0; i < count; ++i)
            {
                if (dead)
                {
                    if (targets.Test(i))
                    {
                        dead = false;
                    }
                    else if (static_cast<Int64>(i) > protectedEnd)
                    {
                        keep.Clear(i);
                        ++removed;
                        continue;
                    }
                }
                if (PeepholeDetail::IsTerminator(words, i, targets))
                {
                    dead = true;
                }
            }
            return removed;
        }

        /// <summary>按保留位图压缩并重定位 B/J 型偏移。</summary>
        [[nodiscard]] static Rv32PeepholeError CompactAndRelocate(UInt32* words, UInt32& count,
                                                                  Bitmap& keep) noexcept
        {
            const UInt32 oldCount = count;
            UInt32 write = 0;
            for (UInt32 i = 0; i < oldCount; ++i)
            {
                if (keep.Test(i))
                {
                    words[write] = words[i];
                    ++write;
                }
            }

            keep.BuildPrefix(oldCount);
            UInt32 newIndex = 0;
            for (UInt32 i = 0; i < oldCount; ++i)
            {
                if (!keep.Test(i))
                {
                    continue;
                }
                const UInt32 word = words[newIndex];
                const UInt32 opcode = PeepholeDetail::Opcode(word);
                if (opcode == 0x6Fu)
                {
                    const Int64 oldTarget = static_cast<Int64>(i) + PeepholeDetail::ImmediateJ(word) / 4;
                    const UInt32 newTarget = keep.Rank(static_cast<UInt32>(oldTarget));
                    const Int64 delta = (static_cast<Int64>(newTarget) - static_cast<Int64>(newIndex)) * 4;
                    if (delta < -(1ll << 20) || delta > (1ll << 20) - 2)
                    {
                        return Rv32PeepholeError::RelocationOverflow;
                    }
                    words[newIndex] = Encoder::Jal(PeepholeDetail::Rd(word), static_cast<UInt32>(delta));
                }
                else if (opcode == 0x63u)
                {
                    const UInt32 funct3 = PeepholeDetail::Funct3(word);
                    if (funct3 != 2u && funct3 != 3u)
                    {
                        const Int64 oldTarget =
                            static_cast<Int64>(i) + PeepholeDetail::ImmediateB(word) / 4;
                        const UInt32 newTarget = keep.Rank(static_cast<UInt32>(oldTarget));
                        const Int64 delta =
                            (static_cast<Int64>(newTarget) - static_cast<Int64>(newIndex)) * 4;
                        if (delta < -4096 || delta > 4094)
                        {
                            return Rv32PeepholeError::RelocationOverflow;
                        }
                        words[newIndex] = Encoder::B(static_cast<UInt32>(delta),
                                                    PeepholeDetail::Rs2(word),
                                                    PeepholeDetail::Rs1(word), funct3, 0x63u);
                    }
                }
                ++newIndex;
            }

            count = write;
            return Rv32PeepholeError::None;
        }
    };

    /// <summary>取窥孔优化错误码的稳定名称（用于日志与测试断言）。</summary>
    /// <param name="error">错误码。</param>
    /// <returns>静态字符串。</returns>
    [[nodiscard]] inline const char* Rv32PeepholeErrorName(Rv32PeepholeError error) noexcept
    {
        switch (error)
        {
        case Rv32PeepholeError::None: return "None";
        case Rv32PeepholeError::InvalidArgument: return "InvalidArgument";
        case Rv32PeepholeError::TooManyInstructions: return "TooManyInstructions";
        case Rv32PeepholeError::OutputTooSmall: return "OutputTooSmall";
        case Rv32PeepholeError::TargetOutOfRange: return "TargetOutOfRange";
        case Rv32PeepholeError::UnalignedTarget: return "UnalignedTarget";
        default: return "RelocationOverflow";
        }
    }
}  // namespace ASL::Emulation::RiscV
