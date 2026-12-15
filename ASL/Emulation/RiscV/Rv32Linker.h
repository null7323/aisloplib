#pragma once

// ============================================================================
//  ASL/Emulation/RiscV/Rv32Linker.h
//  RV32IM 多目标文件链接器（跨对象符号解析 + 重定位，零分配）
//
//  定位
//  --------------------------------------------------------------------------
//  `Rv32Assembler` / `Rv32CodeBuilder` 各自产出一段**独立的**指令字数组，
//  段内的标签与分支都已经在段内闭合，但段与段之间还差最后一层胶水：
//  把多个目标按顺序摆进同一片地址空间、解析跨对象的符号引用、把 B/J 型
//  分支与地址常量改写成最终值。本文件就是这一层。
//
//  与邻近模块的分工
//  --------------------------------------------------------------------------
//  * `Rv32CodeBuilder` 负责**段内**发射与标签回填，不关心段间布局；
//  * `Rv32ElfLoader` / `Rv32ElfWriter` 走的是带文件头的 ELF 容器；
//  * 本文件只处理"已经是一段机器码"的目标对象，输入输出都是裸 `UInt32` 数组，
//    不解析任何文本或文件格式，可以把构建器/汇编器/优化器的产物直接串起来。
//
//  性能模型
//  --------------------------------------------------------------------------
//  链接过程是**两趟线性**：
//    1) 一趟前缀和求出各对象在输出中的基址，一趟顺序拷贝完成布局；
//    2) 一趟顺序遍历重定位表，逐条改写目标字。
//  没有堆分配、没有异常、没有哈希表；对象基址存于固定容量（`MaxObjects`）
//  的栈上数组，符号地址在用到时由"对象基址 + 字下标"两次加法得到。
//  输出缓冲区由调用方提供，容量不足在动手前一次性拒绝。
//
//  地址模型
//  --------------------------------------------------------------------------
//  所有对象按数组顺序连续摆放，第一个对象的第一个字位于 `baseAddress`。
//  第 O 个对象第 W 个字的地址为：
//      Address = baseAddress + (PrefixWords[O] + W) * 4
//  符号只记录 `(对象, 字下标)`，地址在链接时计算，因此同一份符号表可以
//  在任意基址下复用。
//
//  重定位语义
//  --------------------------------------------------------------------------
//  记 S 为符号地址、P 为被重定位字的地址、A 为加数：
//  * `Jal`        —— 目标字必须是 JAL（opcode 0x6F），保留 rd，写入
//                    `S + A - P`，要求 2 字节对齐且落在 [-2^20, 2^20-2]；
//  * `Branch`     —— 目标字必须是 B 型（opcode 0x63），保留 rs1/rs2/funct3，
//                    写入 `S + A - P`，要求 2 字节对齐且落在 [-4096, 4094]；
//  * `Absolute`   —— 直接写入 `S + A`，要求结果是 `UInt32` 可表示的无符号值；
//  * `PcRelative` —— 直接写入 `S + A - P`，要求结果落在 `Int32` 范围。
//
//  B/J 的立即数位段是散落的，因此这两类重定位**必须**用编码器重写整字，
//  不能就地改位；同时它们要校验原指令类型，避免把重定位误用到普通指令上
//  却悄悄产出垃圾。
//
//  错误模型
//  --------------------------------------------------------------------------
//  `Link` 返回错误码，不抛异常。参数、符号与重定位的校验都按**下标顺序**
//  进行，便于向量测试精确比对；任一校验失败立即返回，**输出缓冲区的内容
//  在失败时是未指定的**（可能已经写入了一部分），调用方应在返回 `None`
//  后再使用输出。
// ============================================================================

#include "../../Core/Types.h"
#include "Rv32Encoder.h"

namespace ASL::Emulation::RiscV
{
    /// <summary>链接器错误码（数值稳定，与向量表共用）。</summary>
    enum class Rv32LinkError : UInt8
    {
        /// <summary>链接成功。</summary>
        None = 0,
        /// <summary>参数非法：基址未 4 字节对齐、非空计数配了空指针等。</summary>
        InvalidArgument = 1,
        /// <summary>符号的 `(对象, 字下标)` 指向不存在的对象或越界字。</summary>
        SymbolOutOfObject = 2,
        /// <summary>重定位的 `(对象, 字下标)` 指向不存在的对象或越界字。</summary>
        RelocationOutOfObject = 3,
        /// <summary>重定位引用了不存在的符号下标。</summary>
        UnknownSymbol = 4,
        /// <summary>重定位类型不是已知的四种之一。</summary>
        UnknownRelocationKind = 5,
        /// <summary>目标字的主操作码与重定位类型不匹配（Jal/Branch 专用）。</summary>
        MismatchedInstruction = 6,
        /// <summary>B/J 型偏移超出字段范围，或不是 2 字节对齐。</summary>
        OffsetOutOfRange = 7,
        /// <summary>绝对地址或 PC 相对差值超出目标宽度，或镜像越过 4 GiB。</summary>
        ValueOutOfRange = 8,
        /// <summary>调用方提供的输出缓冲区装不下全部对象。</summary>
        OutputTooSmall = 9,
        /// <summary>对象数量超过固定容量 `Rv32Linker::MaxObjects`。</summary>
        TooManyObjects = 10
    };

    /// <summary>取链接器错误码的稳定名称（用于日志与测试断言）。</summary>
    /// <param name="error">错误码。</param>
    /// <returns>静态字符串。</returns>
    [[nodiscard]] inline const char* Rv32LinkErrorName(Rv32LinkError error) noexcept
    {
        switch (error)
        {
        case Rv32LinkError::None: return "None";
        case Rv32LinkError::InvalidArgument: return "InvalidArgument";
        case Rv32LinkError::SymbolOutOfObject: return "SymbolOutOfObject";
        case Rv32LinkError::RelocationOutOfObject: return "RelocationOutOfObject";
        case Rv32LinkError::UnknownSymbol: return "UnknownSymbol";
        case Rv32LinkError::UnknownRelocationKind: return "UnknownRelocationKind";
        case Rv32LinkError::MismatchedInstruction: return "MismatchedInstruction";
        case Rv32LinkError::OffsetOutOfRange: return "OffsetOutOfRange";
        case Rv32LinkError::ValueOutOfRange: return "ValueOutOfRange";
        case Rv32LinkError::OutputTooSmall: return "OutputTooSmall";
        case Rv32LinkError::TooManyObjects: return "TooManyObjects";
        }
        return "Unknown";
    }

    /// <summary>重定位类型（数值稳定，与向量表共用）。</summary>
    enum class Rv32RelocKind : UInt8
    {
        /// <summary>J 型跳转：保留 rd，写入 `S + A - P`。</summary>
        Jal = 0,
        /// <summary>B 型分支：保留 rs1/rs2/funct3，写入 `S + A - P`。</summary>
        Branch = 1,
        /// <summary>绝对地址：整字写入 `S + A`。</summary>
        Absolute = 2,
        /// <summary>PC 相对：整字写入 `S + A - P`。</summary>
        PcRelative = 3
    };

    /// <summary>取重定位类型的稳定名称（用于日志与测试断言）。</summary>
    /// <param name="kind">重定位类型。</param>
    /// <returns>静态字符串。</returns>
    [[nodiscard]] inline const char* Rv32RelocKindName(Rv32RelocKind kind) noexcept
    {
        switch (kind)
        {
        case Rv32RelocKind::Jal: return "Jal";
        case Rv32RelocKind::Branch: return "Branch";
        case Rv32RelocKind::Absolute: return "Absolute";
        case Rv32RelocKind::PcRelative: return "PcRelative";
        }
        return "Unknown";
    }

    /// <summary>一个目标对象：一段只读指令字数组。</summary>
    struct Rv32LinkObject final
    {
        /// <summary>指令字数组首地址；`Count` 非零时必须非空。</summary>
        const UInt32* Words = nullptr;
        /// <summary>指令字个数。</summary>
        SizeType Count = 0;
    };

    /// <summary>一个导出符号：指向某对象内的某个字。</summary>
    struct Rv32LinkSymbol final
    {
        /// <summary>对象下标。</summary>
        UInt32 Object = 0;
        /// <summary>对象内的字下标。</summary>
        UInt32 WordIndex = 0;
    };

    /// <summary>一条重定位记录。</summary>
    struct Rv32LinkReloc final
    {
        /// <summary>被改写字所属的对象下标。</summary>
        UInt32 Object = 0;
        /// <summary>被改写字在对象内的下标。</summary>
        UInt32 WordIndex = 0;
        /// <summary>重定位类型。</summary>
        Rv32RelocKind Kind = Rv32RelocKind::Jal;
        /// <summary>目标符号下标。</summary>
        UInt32 Symbol = 0;
        /// <summary>加到符号地址上的有符号加数。</summary>
        Int32 Addend = 0;
    };

    /// <summary>链接统计（可选输出，便于测试与诊断）。</summary>
    struct Rv32LinkStats final
    {
        /// <summary>参与链接的对象数。</summary>
        UInt32 ObjectCount = 0;
        /// <summary>符号总数。</summary>
        UInt32 SymbolCount = 0;
        /// <summary>重定位总数。</summary>
        UInt32 RelocationCount = 0;
        /// <summary>成功应用的重定位数（失败时可能小于总数）。</summary>
        UInt32 AppliedCount = 0;
        /// <summary>镜像总字数。</summary>
        SizeType WordCount = 0;
    };

    /// <summary>RV32IM 多目标文件链接器。</summary>
    class Rv32Linker final
    {
    public:
        /// <summary>一次链接允许的最大对象数（基址表在栈上固定分配）。</summary>
        static constexpr UInt32 MaxObjects = 64;

        /// <summary>把多个目标对象链接成一段连续镜像，并应用全部重定位。</summary>
        /// <param name="objects">对象数组；`objectCount` 为 0 时可为空。</param>
        /// <param name="objectCount">对象个数，不得超过 `MaxObjects`。</param>
        /// <param name="symbols">符号数组；`symbolCount` 为 0 时可为空。</param>
        /// <param name="symbolCount">符号个数。</param>
        /// <param name="relocs">重定位数组；`relocCount` 为 0 时可为空。</param>
        /// <param name="relocCount">重定位个数。</param>
        /// <param name="baseAddress">第一个字的地址，必须 4 字节对齐。</param>
        /// <param name="output">输出缓冲区；总字数为 0 时可为空。</param>
        /// <param name="outputCapacity">输出缓冲区可容纳的字数。</param>
        /// <param name="wordCount">成功时写入输出镜像的字数；入口先被清零。</param>
        /// <param name="stats">可选的统计输出。</param>
        /// <returns>`None` 表示成功，否则为首个失败原因。</returns>
        [[nodiscard]] static Rv32LinkError Link(const Rv32LinkObject* objects, UInt32 objectCount,
                                                const Rv32LinkSymbol* symbols, UInt32 symbolCount,
                                                const Rv32LinkReloc* relocs, UInt32 relocCount,
                                                UInt32 baseAddress, UInt32* output, SizeType outputCapacity,
                                                SizeType& wordCount, Rv32LinkStats* stats = nullptr) noexcept
        {
            wordCount = 0;
            if (stats != nullptr)
            {
                *stats = Rv32LinkStats{};
            }

            // ---- 1. 参数与容量 ------------------------------------------------
            if ((baseAddress & 3u) != 0u)
            {
                return Rv32LinkError::InvalidArgument;
            }
            if (objectCount > MaxObjects)
            {
                return Rv32LinkError::TooManyObjects;
            }
            if ((objectCount != 0 && objects == nullptr) ||
                (symbolCount != 0 && symbols == nullptr) ||
                (relocCount != 0 && relocs == nullptr))
            {
                return Rv32LinkError::InvalidArgument;
            }

            // ---- 2. 前缀和：各对象在输出中的基址 ------------------------------
            SizeType objectBase[MaxObjects] = {};
            SizeType totalWords = 0;
            for (UInt32 i = 0; i < objectCount; ++i)
            {
                const Rv32LinkObject& object = objects[i];
                if (object.Count != 0 && object.Words == nullptr)
                {
                    return Rv32LinkError::InvalidArgument;
                }
                objectBase[i] = totalWords;
                totalWords += object.Count;
            }

            if (totalWords > outputCapacity)
            {
                return Rv32LinkError::OutputTooSmall;
            }
            // 整段镜像（含最后一个字）必须落在 32 位地址空间内。
            const UInt64 imageEnd = static_cast<UInt64>(baseAddress) + static_cast<UInt64>(totalWords) * 4ull;
            if (imageEnd > 0x100000000ull)
            {
                return Rv32LinkError::ValueOutOfRange;
            }
            if (totalWords != 0 && output == nullptr)
            {
                return Rv32LinkError::InvalidArgument;
            }

            wordCount = totalWords;
            if (stats != nullptr)
            {
                stats->ObjectCount = objectCount;
                stats->SymbolCount = symbolCount;
                stats->RelocationCount = relocCount;
                stats->WordCount = totalWords;
            }

            // ---- 3. 布局：一次顺序拷贝 ----------------------------------------
            for (UInt32 i = 0; i < objectCount; ++i)
            {
                const Rv32LinkObject& object = objects[i];
                UInt32* destination = output + objectBase[i];
                for (SizeType w = 0; w < object.Count; ++w)
                {
                    destination[w] = object.Words[w];
                }
            }

            // ---- 4. 符号校验 ---------------------------------------------------
            for (UInt32 s = 0; s < symbolCount; ++s)
            {
                const Rv32LinkSymbol& symbol = symbols[s];
                if (symbol.Object >= objectCount || symbol.WordIndex >= objects[symbol.Object].Count)
                {
                    return Rv32LinkError::SymbolOutOfObject;
                }
            }

            // ---- 5. 重定位：一次顺序遍历 --------------------------------------
            for (UInt32 r = 0; r < relocCount; ++r)
            {
                const Rv32LinkReloc& reloc = relocs[r];
                if (reloc.Object >= objectCount)
                {
                    return Rv32LinkError::RelocationOutOfObject;
                }
                if (static_cast<SizeType>(reloc.WordIndex) >= objects[reloc.Object].Count)
                {
                    return Rv32LinkError::RelocationOutOfObject;
                }
                if (reloc.Symbol >= symbolCount)
                {
                    return Rv32LinkError::UnknownSymbol;
                }

                // 符号与目标字都已校验，下面两次乘加不会越界。
                const Rv32LinkSymbol& symbol = symbols[reloc.Symbol];
                const UInt64 symbolWord =
                    static_cast<UInt64>(objectBase[symbol.Object]) + static_cast<UInt64>(symbol.WordIndex);
                const Int64 symbolAddress = static_cast<Int64>(baseAddress) + static_cast<Int64>(symbolWord * 4ull);

                const SizeType patchIndex = objectBase[reloc.Object] + static_cast<SizeType>(reloc.WordIndex);
                const Int64 patchAddress =
                    static_cast<Int64>(baseAddress) + static_cast<Int64>(static_cast<UInt64>(patchIndex) * 4ull);

                const Int64 addend = static_cast<Int64>(reloc.Addend);
                UInt32 word = output[patchIndex];

                switch (reloc.Kind)
                {
                case Rv32RelocKind::Jal:
                {
                    if ((word & 0x7Fu) != 0x6Fu)
                    {
                        return Rv32LinkError::MismatchedInstruction;
                    }
                    const Int64 offset = symbolAddress + addend - patchAddress;
                    if ((offset & 1ll) != 0ll || offset < -1048576ll || offset > 1048574ll)
                    {
                        return Rv32LinkError::OffsetOutOfRange;
                    }
                    const UInt32 rd = (word >> 7) & 0x1Fu;
                    output[patchIndex] = Encoder::J(static_cast<UInt32>(offset), rd, 0x6Fu);
                    break;
                }
                case Rv32RelocKind::Branch:
                {
                    if ((word & 0x7Fu) != 0x63u)
                    {
                        return Rv32LinkError::MismatchedInstruction;
                    }
                    const Int64 offset = symbolAddress + addend - patchAddress;
                    if ((offset & 1ll) != 0ll || offset < -4096ll || offset > 4094ll)
                    {
                        return Rv32LinkError::OffsetOutOfRange;
                    }
                    const UInt32 rs2 = (word >> 20) & 0x1Fu;
                    const UInt32 rs1 = (word >> 15) & 0x1Fu;
                    const UInt32 funct3 = (word >> 12) & 0x7u;
                    output[patchIndex] = Encoder::B(static_cast<UInt32>(offset), rs2, rs1, funct3, 0x63u);
                    break;
                }
                case Rv32RelocKind::Absolute:
                {
                    const Int64 value = symbolAddress + addend;
                    if (value < 0ll || value > 4294967295ll)
                    {
                        return Rv32LinkError::ValueOutOfRange;
                    }
                    output[patchIndex] = static_cast<UInt32>(value);
                    break;
                }
                case Rv32RelocKind::PcRelative:
                {
                    const Int64 delta = symbolAddress + addend - patchAddress;
                    if (delta < -2147483648ll || delta > 2147483647ll)
                    {
                        return Rv32LinkError::ValueOutOfRange;
                    }
                    output[patchIndex] = static_cast<UInt32>(static_cast<Int32>(delta));
                    break;
                }
                default:
                    return Rv32LinkError::UnknownRelocationKind;
                }

                if (stats != nullptr)
                {
                    ++stats->AppliedCount;
                }
            }

            return Rv32LinkError::None;
        }
    };
}  // namespace ASL::Emulation::RiscV
