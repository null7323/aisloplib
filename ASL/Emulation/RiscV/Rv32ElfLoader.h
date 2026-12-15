#pragma once

// ============================================================================
//  ASL/Emulation/RiscV/Rv32ElfLoader.h
//  32 位小端 RISC-V ELF 装载器
//
//  支持范围
//  --------------------------------------------------------------------------
//  * ELFCLASS32（EI_CLASS = 1）、ELFDATA2LSB（EI_DATA = 1）、EV_CURRENT；
//  * ET_EXEC 与 ET_DYN 两种可执行类型；
//  * EM_RISCV（243）；
//  * 固定 52 字节 ELF 头、32 字节程序头、PT_LOAD 段；
//  * 最多 16 个 PT_LOAD 段，文件内数据 + 内存内 BSS（memsz > filesz）。
//
//  不受支持的内容一律**显式报错**，而不是"尽力解析"：节区表、重定位、
//  动态链接、ELF64 与大小端字节序都不在本文件职责内。机器码装载只需要
//  程序头，链接后的静态映像由链接器直接给出虚拟地址。
//
//  为什么单独写一个装载器
//  --------------------------------------------------------------------------
//  `ReverseEngineering/ElfSections.h` 是**静态分析**视图：面向节区、符号、
//  重定位，允许返回原始偏移并让调用方自行解释；本文件面向**执行**：
//  只关心 PT_LOAD，落进 `Rv32Memory` 后立刻可以 `Rv32Cpu::Run`。两者的
//  错误模型也不同 —— 前者用可选值表达"没有这个表"，后者需要在装载前
//  把"文件被截断/地址越界"全部拦下来，否则执行期才会以难以定位的方式崩溃。
//
//  安全边界
//  --------------------------------------------------------------------------
//  所有偏移/长度都用 64 位中间量计算，避免 `offset + size` 在 32 位下回绕；
//  `p_filesz <= p_memsz`、文件区间在缓冲区内、`p_vaddr + p_memsz <= 2^32`
//  三项在解析阶段就校验完毕，`Load` 阶段不再做失败分支。
//
//  性能
//  --------------------------------------------------------------------------
//  解析只在启动时发生一次，按字节小端读取，不依赖宿主字节序；装载直接
//  调用 `Rv32Memory::LoadImage` / `Fill`，页面按需分配。
// ============================================================================

#include "../../Core/Types.h"
#include "Rv32Memory.h"

namespace ASL::Emulation::RiscV
{
    /// <summary>ELF 装载错误码。</summary>
    enum class Rv32ElfError : UInt8
    {
        /// <summary>解析/装载成功。</summary>
        None = 0,
        /// <summary>缓冲区小于 52 字节的 ELF 头。</summary>
        BufferTooSmall,
        /// <summary>文件魔数不是 0x7F 'E' 'L' 'F'。</summary>
        BadMagic,
        /// <summary>不是 32 位 ELF（EI_CLASS 不等于 1）。</summary>
        NotElf32,
        /// <summary>不是小端 ELF（EI_DATA 不等于 1）。</summary>
        NotLittleEndian,
        /// <summary>EI_VERSION 不等于 EV_CURRENT（1）。</summary>
        BadIdentVersion,
        /// <summary>e_type 不是 ET_EXEC（2）或 ET_DYN（3）。</summary>
        BadFileType,
        /// <summary>e_machine 不是 EM_RISCV（243）。</summary>
        BadMachine,
        /// <summary>e_version 不等于 1。</summary>
        BadVersion,
        /// <summary>e_ehsize 不等于 52。</summary>
        BadHeaderSize,
        /// <summary>存在程序头时 e_phentsize 不等于 32。</summary>
        BadProgramHeaderSize,
        /// <summary>PT_LOAD 段数超过 16 个上限。</summary>
        TooManySegments,
        /// <summary>程序头表区间超出文件缓冲区。</summary>
        ProgramHeaderTableOutOfRange,
        /// <summary>某个 PT_LOAD 的 p_filesz 大于 p_memsz。</summary>
        SegmentFileSizeExceedsMemory,
        /// <summary>某个 PT_LOAD 的文件区间超出文件缓冲区。</summary>
        SegmentDataOutOfRange,
        /// <summary>某个 PT_LOAD 的虚拟地址加内存长度超过 2^32。</summary>
        SegmentAddressOverflow,
        /// <summary>装载时提供的镜像未成功解析（Data 为空）。</summary>
        NotParsed
    };

    /// <summary>一个 PT_LOAD 程序段的几何信息（均为文件中的原始字段）。</summary>
    struct Rv32ElfSegment final
    {
        /// <summary>段在 32 位地址空间中的虚拟地址。</summary>
        UInt32 VirtualAddress = 0;
        /// <summary>段在文件中的起始偏移。</summary>
        UInt32 FileOffset = 0;
        /// <summary>段在文件中占用的字节数（p_filesz）。</summary>
        UInt32 FileSize = 0;
        /// <summary>段在内存中占用的字节数（p_memsz，超出 FileSize 的部分为 BSS）。</summary>
        UInt32 MemorySize = 0;
        /// <summary>段标志（p_flags：1 可执行、2 可写、4 可读）。</summary>
        UInt32 Flags = 0;
    };

    /// <summary>解析后的 ELF 映像视图；Data 指向调用方持有的文件缓冲区。</summary>
    class Rv32ElfImage final
    {
    public:
        /// <summary>最多支持的 PT_LOAD 段数。</summary>
        static constexpr UInt32 MaxSegments = 16;
        /// <summary>ELF32 文件头长度。</summary>
        static constexpr UInt32 Elf32HeaderSize = 52;
        /// <summary>ELF32 程序头长度。</summary>
        static constexpr UInt32 Elf32ProgramHeaderSize = 32;
        /// <summary>RISC-V 的 e_machine 值。</summary>
        static constexpr UInt16 RiscVMachine = 243;

        /// <summary>文件缓冲区起始地址（不持有所有权，必须覆盖镜像生命周期）。</summary>
        const UInt8* Data = nullptr;
        /// <summary>文件缓冲区字节数。</summary>
        SizeType DataSize = 0;
        /// <summary>程序入口虚拟地址（e_entry）。</summary>
        UInt32 Entry = 0;
        /// <summary>已解析的 PT_LOAD 段数。</summary>
        UInt32 SegmentCount = 0;
        /// <summary>PT_LOAD 段数组（前 SegmentCount 项有效）。</summary>
        Rv32ElfSegment Segments[MaxSegments] = {};

        /// <summary>清空视图，回到"未解析"状态。</summary>
        void Clear() noexcept
        {
            Data = nullptr;
            DataSize = 0;
            Entry = 0;
            SegmentCount = 0;
            for (UInt32 i = 0; i < MaxSegments; ++i)
            {
                Segments[i] = Rv32ElfSegment{};
            }
        }

        /// <summary>是否已经成功解析过。</summary>
        [[nodiscard]] bool IsParsed() const noexcept { return Data != nullptr; }
    };

    namespace ElfDetail
    {
        /// <summary>按小端读取 16 位值。</summary>
        [[nodiscard]] inline UInt16 Read16(const UInt8* data, SizeType offset) noexcept
        {
            return static_cast<UInt16>(static_cast<UInt16>(data[offset]) |
                                       static_cast<UInt16>(static_cast<UInt16>(data[offset + 1]) << 8));
        }

        /// <summary>按小端读取 32 位值。</summary>
        [[nodiscard]] inline UInt32 Read32(const UInt8* data, SizeType offset) noexcept
        {
            return static_cast<UInt32>(data[offset]) |
                   (static_cast<UInt32>(data[offset + 1]) << 8) |
                   (static_cast<UInt32>(data[offset + 2]) << 16) |
                   (static_cast<UInt32>(data[offset + 3]) << 24);
        }
    }  // namespace ElfDetail

    /// <summary>解析一个 32 位小端 RISC-V ELF 映像。</summary>
    /// <param name="data">文件缓冲区起始地址。</param>
    /// <param name="size">文件字节数。</param>
    /// <param name="image">输出：成功时填写入口与 PT_LOAD 段；失败时被清空。</param>
    /// <returns>错误码；成功为 None。</returns>
    [[nodiscard]] inline Rv32ElfError Parse(const UInt8* data, SizeType size, Rv32ElfImage& image) noexcept
    {
        image.Clear();

        if (data == nullptr || size < Rv32ElfImage::Elf32HeaderSize)
        {
            return Rv32ElfError::BufferTooSmall;
        }
        if (data[0] != 0x7Fu || data[1] != 'E' || data[2] != 'L' || data[3] != 'F')
        {
            return Rv32ElfError::BadMagic;
        }
        if (data[4] != 1u)  // ELFCLASS32
        {
            return Rv32ElfError::NotElf32;
        }
        if (data[5] != 1u)  // ELFDATA2LSB
        {
            return Rv32ElfError::NotLittleEndian;
        }
        if (data[6] != 1u)  // EV_CURRENT
        {
            return Rv32ElfError::BadIdentVersion;
        }

        const UInt16 fileType = ElfDetail::Read16(data, 16);
        if (fileType != 2u && fileType != 3u)  // ET_EXEC / ET_DYN
        {
            return Rv32ElfError::BadFileType;
        }
        if (ElfDetail::Read16(data, 18) != Rv32ElfImage::RiscVMachine)
        {
            return Rv32ElfError::BadMachine;
        }
        if (ElfDetail::Read32(data, 20) != 1u)  // e_version
        {
            return Rv32ElfError::BadVersion;
        }
        if (ElfDetail::Read16(data, 40) != Rv32ElfImage::Elf32HeaderSize)
        {
            return Rv32ElfError::BadHeaderSize;
        }

        const UInt32 programOffset = ElfDetail::Read32(data, 28);
        const UInt16 programEntrySize = ElfDetail::Read16(data, 42);
        const UInt16 programCount = ElfDetail::Read16(data, 44);

        if (programCount == 0u)
        {
            // 没有程序头：把入口交给宿主即可，Load 不会写任何内存。
            Rv32ElfImage empty;
            empty.Data = data;
            empty.DataSize = size;
            empty.Entry = ElfDetail::Read32(data, 24);
            image = empty;
            return Rv32ElfError::None;
        }
        if (programEntrySize != Rv32ElfImage::Elf32ProgramHeaderSize)
        {
            return Rv32ElfError::BadProgramHeaderSize;
        }
        if (programCount > Rv32ElfImage::MaxSegments)
        {
            return Rv32ElfError::TooManySegments;
        }

        const UInt64 programBytes = static_cast<UInt64>(programCount) *
                                    static_cast<UInt64>(Rv32ElfImage::Elf32ProgramHeaderSize);
        if (static_cast<UInt64>(programOffset) + programBytes > static_cast<UInt64>(size))
        {
            return Rv32ElfError::ProgramHeaderTableOutOfRange;
        }

        Rv32ElfImage result;
        result.Data = data;
        result.DataSize = size;
        result.Entry = ElfDetail::Read32(data, 24);

        for (UInt16 i = 0; i < programCount; ++i)
        {
            const SizeType header = static_cast<SizeType>(programOffset) +
                                    static_cast<SizeType>(i) * Rv32ElfImage::Elf32ProgramHeaderSize;
            if (ElfDetail::Read32(data, header) != 1u)  // PT_LOAD
            {
                continue;
            }

            const UInt32 fileOffset = ElfDetail::Read32(data, header + 4);
            const UInt32 virtualAddress = ElfDetail::Read32(data, header + 8);
            const UInt32 fileSize = ElfDetail::Read32(data, header + 16);
            const UInt32 memorySize = ElfDetail::Read32(data, header + 20);
            const UInt32 flags = ElfDetail::Read32(data, header + 24);

            if (fileSize > memorySize)
            {
                return Rv32ElfError::SegmentFileSizeExceedsMemory;
            }
            if (static_cast<UInt64>(fileOffset) + static_cast<UInt64>(fileSize) > static_cast<UInt64>(size))
            {
                return Rv32ElfError::SegmentDataOutOfRange;
            }
            if (static_cast<UInt64>(virtualAddress) + static_cast<UInt64>(memorySize) > 0x100000000ull)
            {
                return Rv32ElfError::SegmentAddressOverflow;
            }
            if (result.SegmentCount >= Rv32ElfImage::MaxSegments)
            {
                return Rv32ElfError::TooManySegments;
            }

            Rv32ElfSegment& segment = result.Segments[result.SegmentCount];
            segment.VirtualAddress = virtualAddress;
            segment.FileOffset = fileOffset;
            segment.FileSize = fileSize;
            segment.MemorySize = memorySize;
            segment.Flags = flags;
            ++result.SegmentCount;
        }

        image = result;
        return Rv32ElfError::None;
    }

    /// <summary>把已解析的 ELF 映像装载进 RV32 内存（文件数据 + BSS 清零）。</summary>
    /// <param name="image">由 Parse 成功填写的映像；其 Data 必须仍然有效。</param>
    /// <param name="memory">目标内存模型。</param>
    /// <returns>错误码；成功为 None。</returns>
    [[nodiscard]] inline Rv32ElfError Load(const Rv32ElfImage& image, Rv32Memory& memory) noexcept
    {
        if (image.Data == nullptr || image.SegmentCount > Rv32ElfImage::MaxSegments)
        {
            return Rv32ElfError::NotParsed;
        }

        for (UInt32 i = 0; i < image.SegmentCount; ++i)
        {
            const Rv32ElfSegment& segment = image.Segments[i];
            if (segment.FileSize > 0u)
            {
                memory.LoadImage(segment.VirtualAddress,
                                 image.Data + segment.FileOffset,
                                 static_cast<SizeType>(segment.FileSize));
            }
            if (segment.MemorySize > segment.FileSize)
            {
                memory.Fill(segment.VirtualAddress + segment.FileSize, 0,
                            static_cast<SizeType>(segment.MemorySize - segment.FileSize));
            }
        }
        return Rv32ElfError::None;
    }

    /// <summary>取错误码的稳定名称（用于日志与测试断言）。</summary>
    /// <param name="error">错误码。</param>
    /// <returns>静态字符串。</returns>
    [[nodiscard]] inline const char* Rv32ElfErrorName(Rv32ElfError error) noexcept
    {
        switch (error)
        {
        case Rv32ElfError::None: return "None";
        case Rv32ElfError::BufferTooSmall: return "BufferTooSmall";
        case Rv32ElfError::BadMagic: return "BadMagic";
        case Rv32ElfError::NotElf32: return "NotElf32";
        case Rv32ElfError::NotLittleEndian: return "NotLittleEndian";
        case Rv32ElfError::BadIdentVersion: return "BadIdentVersion";
        case Rv32ElfError::BadFileType: return "BadFileType";
        case Rv32ElfError::BadMachine: return "BadMachine";
        case Rv32ElfError::BadVersion: return "BadVersion";
        case Rv32ElfError::BadHeaderSize: return "BadHeaderSize";
        case Rv32ElfError::BadProgramHeaderSize: return "BadProgramHeaderSize";
        case Rv32ElfError::TooManySegments: return "TooManySegments";
        case Rv32ElfError::ProgramHeaderTableOutOfRange: return "ProgramHeaderTableOutOfRange";
        case Rv32ElfError::SegmentFileSizeExceedsMemory: return "SegmentFileSizeExceedsMemory";
        case Rv32ElfError::SegmentDataOutOfRange: return "SegmentDataOutOfRange";
        case Rv32ElfError::SegmentAddressOverflow: return "SegmentAddressOverflow";
        default: return "NotParsed";
        }
    }
}  // namespace ASL::Emulation::RiscV
