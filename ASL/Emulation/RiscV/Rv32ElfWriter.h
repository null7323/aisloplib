#pragma once

// ============================================================================
//  ASL/Emulation/RiscV/Rv32ElfWriter.h
//  32 位小端 RISC-V ELF 写出器（ET_EXEC + PT_LOAD）
//
//  定位
//  --------------------------------------------------------------------------
//  `Rv32ElfLoader` 负责"读"，本文件负责"写"，两者共享同一份布局约定：
//  52 字节 ELF 头、32 字节程序头、每段数据按 4 字节对齐。往返约束由
//  `tests/Round149.inl` 用 "Write -> Parse -> Load -> Run" 端到端验证。
//
//  布局（固定，便于用字节断言检查）
//  --------------------------------------------------------------------------
//    [0, 52)                     ELF 头
//    [52, 52 + 32 * count)       程序头表（e_phoff = 52）
//    [52 + 32 * count, ...)      各段文件数据，每段起点 4 字节对齐
//  节区表、符号表、重定位一律不写（e_shoff = 0、e_shnum = 0），因为本文件
//  只服务于"静态链接后的可执行映像"这一种用途。
//
//  边界
//  --------------------------------------------------------------------------
//  * 段数上限 16（与装载器一致）；
//  * `FileSize <= MemorySize`，多出的内存部分由装载器清零（BSS 语义）；
//  * `VirtualAddress + MemorySize` 不得越过 2^32；
//  * 入口地址必须是 4 字节对齐；
//  * 输出写入调用方缓冲区，不堆分配、不抛异常，容量不足时一个字节都不写。
// ============================================================================

#include "../../Core/Types.h"

#include <cstring>

namespace ASL::Emulation::RiscV
{
    /// <summary>ELF 写出错误码。</summary>
    enum class Rv32ElfWriteError : UInt8
    {
        /// <summary>写出成功。</summary>
        None = 0,
        /// <summary>输出缓冲区为空指针。</summary>
        NullOutput,
        /// <summary>没有提供任何程序段。</summary>
        NoSegments,
        /// <summary>程序段数超过 16 个上限。</summary>
        TooManySegments,
        /// <summary>某个段的 FileSize 大于 MemorySize。</summary>
        SegmentFileSizeExceedsMemory,
        /// <summary>某个段的虚拟地址加内存长度超过 2^32。</summary>
        SegmentAddressOverflow,
        /// <summary>某个段带文件数据但 Data 为空指针。</summary>
        NullSegmentData,
        /// <summary>入口地址不是 4 字节对齐。</summary>
        UnalignedEntry,
        /// <summary>代码段装载地址不是 4 字节对齐。</summary>
        UnalignedLoadAddress,
        /// <summary>输出缓冲区容量不足。</summary>
        OutputTooSmall
    };

    /// <summary>一个待写出的 PT_LOAD 段的描述。</summary>
    struct Rv32ElfWriteSegment final
    {
        /// <summary>段虚拟地址。</summary>
        UInt32 VirtualAddress = 0;
        /// <summary>段标志（1 可执行、2 可写、4 可读）。</summary>
        UInt32 Flags = 7;
        /// <summary>文件内数据起始地址；FileSize 为 0 时可为空。</summary>
        const UInt8* Data = nullptr;
        /// <summary>文件内字节数（p_filesz）。</summary>
        UInt32 FileSize = 0;
        /// <summary>内存内字节数（p_memsz，须不小于 FileSize）。</summary>
        UInt32 MemorySize = 0;
    };

    namespace ElfWriteDetail
    {
        /// <summary>ELF32 文件头长度。</summary>
        inline constexpr UInt32 Elf32HeaderSize = 52;
        /// <summary>ELF32 程序头长度。</summary>
        inline constexpr UInt32 Elf32ProgramHeaderSize = 32;
        /// <summary>最多支持的程序段数（与装载器一致）。</summary>
        inline constexpr UInt32 MaxSegments = 16;
        /// <summary>RISC-V 的 e_machine 值。</summary>
        inline constexpr UInt16 RiscVMachine = 243;
        /// <summary>4 字节对齐。</summary>
        inline constexpr UInt32 SegmentAlignment = 4;

        /// <summary>向上对齐到 4 字节。</summary>
        [[nodiscard]] inline UInt32 AlignUp(UInt32 value) noexcept
        {
            return (value + (SegmentAlignment - 1u)) & ~(SegmentAlignment - 1u);
        }

        /// <summary>按小端写 16 位。</summary>
        inline void Put16(UInt8* output, UInt32 offset, UInt16 value) noexcept
        {
            output[offset] = static_cast<UInt8>(value & 0xFFu);
            output[offset + 1] = static_cast<UInt8>((value >> 8) & 0xFFu);
        }

        /// <summary>按小端写 32 位。</summary>
        inline void Put32(UInt8* output, UInt32 offset, UInt32 value) noexcept
        {
            output[offset] = static_cast<UInt8>(value & 0xFFu);
            output[offset + 1] = static_cast<UInt8>((value >> 8) & 0xFFu);
            output[offset + 2] = static_cast<UInt8>((value >> 16) & 0xFFu);
            output[offset + 3] = static_cast<UInt8>((value >> 24) & 0xFFu);
        }

        /// <summary>写 ELF 头与程序头表（不含段数据）。</summary>
        inline void WriteScaffold(UInt8* output, const Rv32ElfWriteSegment* segments, const UInt32* fileOffsets,
                                  UInt32 count, UInt32 entry) noexcept
        {
            output[0] = 0x7Fu;
            output[1] = 'E';
            output[2] = 'L';
            output[3] = 'F';
            output[4] = 1u;  // ELFCLASS32
            output[5] = 1u;  // ELFDATA2LSB
            output[6] = 1u;  // EV_CURRENT
            output[7] = 0u;  // ELFOSABI_NONE
            // 标识区剩余 8 字节由调用方的清零保持为 0。

            Put16(output, 16, 2u);  // ET_EXEC
            Put16(output, 18, RiscVMachine);
            Put32(output, 20, 1u);  // e_version
            Put32(output, 24, entry);
            Put32(output, 28, Elf32HeaderSize);  // e_phoff
            Put32(output, 32, 0u);               // e_shoff
            Put32(output, 36, 0u);               // e_flags
            Put16(output, 40, static_cast<UInt16>(Elf32HeaderSize));
            Put16(output, 42, static_cast<UInt16>(Elf32ProgramHeaderSize));
            Put16(output, 44, static_cast<UInt16>(count));
            Put16(output, 46, 0u);  // e_shentsize
            Put16(output, 48, 0u);  // e_shnum
            Put16(output, 50, 0u);  // e_shstrndx

            for (UInt32 i = 0; i < count; ++i)
            {
                const UInt32 header = Elf32HeaderSize + i * Elf32ProgramHeaderSize;
                Put32(output, header + 0, 1u);  // PT_LOAD
                Put32(output, header + 4, fileOffsets[i]);
                Put32(output, header + 8, segments[i].VirtualAddress);
                Put32(output, header + 12, 0u);  // p_paddr
                Put32(output, header + 16, segments[i].FileSize);
                Put32(output, header + 20, segments[i].MemorySize);
                Put32(output, header + 24, segments[i].Flags);
                Put32(output, header + 28, SegmentAlignment);
            }
        }
    }  // namespace ElfWriteDetail

    /// <summary>把若干内存段写成 32 位小端 RISC-V ELF（ET_EXEC）。</summary>
    /// <param name="segments">段描述数组（每段数据按调用方给定字节原样写入）。</param>
    /// <param name="count">段数（1..16）。</param>
    /// <param name="entry">入口虚拟地址（4 字节对齐）。</param>
    /// <param name="output">调用方输出缓冲区。</param>
    /// <param name="capacity">输出缓冲区字节数。</param>
    /// <param name="written">输出：成功时写出的字节数；失败时为 0。</param>
    /// <returns>错误码；成功为 None。</returns>
    [[nodiscard]] inline Rv32ElfWriteError WriteElf32(const Rv32ElfWriteSegment* segments, UInt32 count, UInt32 entry,
                                                      UInt8* output, SizeType capacity, SizeType& written) noexcept
    {
        using namespace ElfWriteDetail;

        written = 0;
        if (segments == nullptr)
        {
            return Rv32ElfWriteError::NoSegments;
        }
        if (output == nullptr)
        {
            return Rv32ElfWriteError::NullOutput;
        }
        if (count == 0u)
        {
            return Rv32ElfWriteError::NoSegments;
        }
        if (count > MaxSegments)
        {
            return Rv32ElfWriteError::TooManySegments;
        }
        if ((entry & 3u) != 0u)
        {
            return Rv32ElfWriteError::UnalignedEntry;
        }

        UInt32 fileOffsets[MaxSegments] = {};
        UInt64 cursor = static_cast<UInt64>(Elf32HeaderSize) +
                        static_cast<UInt64>(count) * Elf32ProgramHeaderSize;

        for (UInt32 i = 0; i < count; ++i)
        {
            const Rv32ElfWriteSegment& segment = segments[i];
            if (segment.FileSize > segment.MemorySize)
            {
                return Rv32ElfWriteError::SegmentFileSizeExceedsMemory;
            }
            if (static_cast<UInt64>(segment.VirtualAddress) + static_cast<UInt64>(segment.MemorySize) >
                0x100000000ull)
            {
                return Rv32ElfWriteError::SegmentAddressOverflow;
            }
            if (segment.FileSize > 0u && segment.Data == nullptr)
            {
                return Rv32ElfWriteError::NullSegmentData;
            }
            cursor = static_cast<UInt64>(AlignUp(static_cast<UInt32>(cursor)));
            if (cursor > 0xFFFFFFFFull)
            {
                return Rv32ElfWriteError::OutputTooSmall;
            }
            fileOffsets[i] = static_cast<UInt32>(cursor);
            cursor += segment.FileSize;
        }

        if (cursor > static_cast<UInt64>(capacity))
        {
            return Rv32ElfWriteError::OutputTooSmall;
        }

        const SizeType total = static_cast<SizeType>(cursor);
        std::memset(output, 0, total);
        WriteScaffold(output, segments, fileOffsets, count, entry);

        for (UInt32 i = 0; i < count; ++i)
        {
            if (segments[i].FileSize > 0u)
            {
                std::memcpy(output + fileOffsets[i], segments[i].Data, segments[i].FileSize);
            }
        }

        written = total;
        return Rv32ElfWriteError::None;
    }

    /// <summary>把一段 32 位指令字序列写成单段可执行 ELF（R+X，FileSize = MemorySize）。</summary>
    /// <param name="words">指令字数组。</param>
    /// <param name="wordCount">指令条数。</param>
    /// <param name="loadAddress">代码段虚拟地址（4 字节对齐）。</param>
    /// <param name="entry">入口虚拟地址（4 字节对齐，通常等于 loadAddress）。</param>
    /// <param name="output">调用方输出缓冲区。</param>
    /// <param name="capacity">输出缓冲区字节数。</param>
    /// <param name="written">输出：成功时写出的字节数；失败时为 0。</param>
    /// <returns>错误码；成功为 None。</returns>
    [[nodiscard]] inline Rv32ElfWriteError WriteExecutable(const UInt32* words, SizeType wordCount, UInt32 loadAddress,
                                                           UInt32 entry, UInt8* output, SizeType capacity,
                                                           SizeType& written) noexcept
    {
        using namespace ElfWriteDetail;

        written = 0;
        if (words == nullptr && wordCount > 0)
        {
            return Rv32ElfWriteError::NullSegmentData;
        }
        if (output == nullptr)
        {
            return Rv32ElfWriteError::NullOutput;
        }
        if ((entry & 3u) != 0u)
        {
            return Rv32ElfWriteError::UnalignedEntry;
        }
        if ((loadAddress & 3u) != 0u)
        {
            return Rv32ElfWriteError::UnalignedLoadAddress;
        }

        const UInt64 bytes64 = static_cast<UInt64>(wordCount) * 4ull;
        if (bytes64 > 0xFFFFFFFFull)
        {
            return Rv32ElfWriteError::OutputTooSmall;
        }
        if (static_cast<UInt64>(loadAddress) + bytes64 > 0x100000000ull)
        {
            return Rv32ElfWriteError::SegmentAddressOverflow;
        }

        const SizeType dataOffset = static_cast<SizeType>(Elf32HeaderSize + Elf32ProgramHeaderSize);
        const SizeType total = dataOffset + static_cast<SizeType>(bytes64);
        if (total > capacity)
        {
            return Rv32ElfWriteError::OutputTooSmall;
        }

        Rv32ElfWriteSegment segment;
        segment.VirtualAddress = loadAddress;
        segment.Flags = 5u;  // R | X
        segment.Data = nullptr;
        segment.FileSize = static_cast<UInt32>(bytes64);
        segment.MemorySize = segment.FileSize;

        const UInt32 fileOffset = static_cast<UInt32>(dataOffset);
        std::memset(output, 0, total);
        WriteScaffold(output, &segment, &fileOffset, 1u, entry);

        // 显式按小端序列化，避免依赖宿主字节序。
        for (SizeType i = 0; i < wordCount; ++i)
        {
            Put32(output, static_cast<UInt32>(dataOffset + i * 4u), words[i]);
        }

        written = total;
        return Rv32ElfWriteError::None;
    }

    /// <summary>取写出错误码的稳定名称（用于日志与测试断言）。</summary>
    /// <param name="error">错误码。</param>
    /// <returns>静态字符串。</returns>
    [[nodiscard]] inline const char* Rv32ElfWriteErrorName(Rv32ElfWriteError error) noexcept
    {
        switch (error)
        {
        case Rv32ElfWriteError::None: return "None";
        case Rv32ElfWriteError::NullOutput: return "NullOutput";
        case Rv32ElfWriteError::NoSegments: return "NoSegments";
        case Rv32ElfWriteError::TooManySegments: return "TooManySegments";
        case Rv32ElfWriteError::SegmentFileSizeExceedsMemory: return "SegmentFileSizeExceedsMemory";
        case Rv32ElfWriteError::SegmentAddressOverflow: return "SegmentAddressOverflow";
        case Rv32ElfWriteError::NullSegmentData: return "NullSegmentData";
        case Rv32ElfWriteError::UnalignedEntry: return "UnalignedEntry";
        case Rv32ElfWriteError::UnalignedLoadAddress: return "UnalignedLoadAddress";
        default: return "OutputTooSmall";
        }
    }
}  // namespace ASL::Emulation::RiscV
