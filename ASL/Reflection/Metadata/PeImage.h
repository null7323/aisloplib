#pragma once

// ============================================================================
//  ASL/Reflection/Metadata/PeImage.h
//  PE / COFF 映像解析（对应 System.Reflection.Metadata.PEReader 的底层部分）
//
//  职责
//  --------------------------------------------------------------------------
//  1. 校验 DOS 头 / NT 签名，读出 COFF 头与可选头；
//  2. 提供节表与 RVA → 文件偏移的换算（跨越节边界时会返回失败，而不是读到
//     别的节里）；
//  3. 定位 CLI 头（数据目录第 14 项）与元数据根（BSJB）。
//
//  与 .NET 的差异
//  --------------------------------------------------------------------------
//  * 只支持 PE32 / PE32+ 的**磁盘映像**，不支持内存加载后的形态（那里 RVA 就是
//    指针，不需要换算）；
//  * 不做 StrongName 校验、不解析重定位表、不处理 BoundImport 等加载器相关结构。
// ============================================================================

#include "../../Core/Types.h"
#include "../../String.h"
#include "../../Collections/Span.h"

#include <cstring>

namespace ASL::Reflection::Metadata
{
    /// <summary>PE 节表项（对应 IMAGE_SECTION_HEADER）。</summary>
    struct SectionHeader
    {
        /// <summary>字段 <c>Name</c>：保存所属类型的状态。</summary>
        char Name[9] = {};            ///< 8 字节名 + 结尾 0（不保证可打印）
        /// <summary>字段 <c>VirtualSize</c>：保存所属类型的状态。</summary>
        UInt32 VirtualSize = 0;       ///< 加载后的实际大小
        /// <summary>字段 <c>VirtualAddress</c>：保存所属类型的状态。</summary>
        UInt32 VirtualAddress = 0;    ///< 加载后的 RVA
        /// <summary>字段 <c>SizeOfRawData</c>：保存所属类型的状态。</summary>
        UInt32 SizeOfRawData = 0;     ///< 文件中的原始大小（按 FileAlignment 对齐）
        /// <summary>字段 <c>PointerToRawData</c>：保存所属类型的状态。</summary>
        UInt32 PointerToRawData = 0;  ///< 文件偏移
        /// <summary>字段 <c>Characteristics</c>：保存所属类型的状态。</summary>
        UInt32 Characteristics = 0;   ///< 节属性
    };

    /// <summary>
    /// PE 映像的只读视图。
    /// </summary>
    /// <remarks>
    /// 不拥有字节缓冲：<c>image</c> 必须在 <c>PeImage</c> 存活期间保持有效。
    /// 这与 .NET 的 <c>PEReader</c> 一致（它同样只是包装一个 <c>Stream</c> 或数组）。
    /// </remarks>
    class PeImage
    {
    public:
        /// <summary>PE 数据目录里 CLI 头的索引。</summary>
        static constexpr UInt32 CliHeaderDirectoryIndex = 14;

        /// <summary>提供 <c>PeImage</c> 相关的功能；具体语义见实现。</summary>
        PeImage() = default;

        /// <summary>
        /// 校验并解析 PE 映像。
        /// </summary>
        /// <param name="image">完整的文件字节。</param>
        /// <param name="out">输出：解析结果（失败时不修改）。</param>
        /// <param name="error">输出：失败原因。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryOpen(Collections::Span<const Byte> image, PeImage& out,
                                          String& error) noexcept
        {
            PeImage result;
            result.image = image;
            if (image.Count() < 0x40)
            {
                error = String("PE: image is too small to hold a DOS header.");
                return false;
            }
            if (result.ReadUInt16At(0) != 0x5A4D)   // 'MZ'
            {
                error = String("PE: missing MZ signature.");
                return false;
            }

            const UInt32 peOffset = result.ReadUInt32At(0x3C);
            if (!result.CheckRange(peOffset, 24))
            {
                error = String("PE: e_lfanew points outside the image.");
                return false;
            }
            if (result.ReadUInt32At(peOffset) != 0x00004550)   // 'PE\0\0'
            {
                error = String("PE: missing PE signature.");
                return false;
            }

            const UInt32 coff = peOffset + 4;
            result.machine = result.ReadUInt16At(coff);
            result.sectionCount = result.ReadUInt16At(coff + 2);
            result.characteristics = result.ReadUInt16At(coff + 18);
            const UInt16 optionalHeaderSize = result.ReadUInt16At(coff + 16);

            const UInt32 optionalHeader = coff + 20;
            if (!result.CheckRange(optionalHeader, optionalHeaderSize) || optionalHeaderSize < 2)
            {
                error = String("PE: optional header is truncated.");
                return false;
            }

            const UInt16 magic = result.ReadUInt16At(optionalHeader);
            if (magic == 0x10B)
            {
                result.pe32Plus = false;
                result.dataDirectoryOffset = optionalHeader + 96;
            }
            else if (magic == 0x20B)
            {
                result.pe32Plus = true;
                result.dataDirectoryOffset = optionalHeader + 112;
            }
            else
            {
                error = String("PE: unknown optional header magic.");
                return false;
            }

            if (optionalHeaderSize < result.dataDirectoryOffset - optionalHeader)
            {
                error = String("PE: optional header is too short for the data directories.");
                return false;
            }
            result.directoryCount = result.ReadUInt32At(result.dataDirectoryOffset - 4);

            // 节表紧跟在可选头之后
            const UInt32 sectionTable = optionalHeader + optionalHeaderSize;
            if (!result.CheckRange(sectionTable, static_cast<UInt32>(result.sectionCount) * 40u))
            {
                error = String("PE: section table is truncated.");
                return false;
            }
            result.sections.Reserve(result.sectionCount);
            for (UInt16 index = 0; index < result.sectionCount; ++index)
            {
                const UInt32 entry = sectionTable + static_cast<UInt32>(index) * 40u;
                SectionHeader header;
                for (SizeType byteIndex = 0; byteIndex < 8; ++byteIndex)
                {
                    header.Name[byteIndex] = static_cast<char>(image[entry + byteIndex]);
                }
                header.VirtualSize = result.ReadUInt32At(entry + 8);
                header.VirtualAddress = result.ReadUInt32At(entry + 12);
                header.SizeOfRawData = result.ReadUInt32At(entry + 16);
                header.PointerToRawData = result.ReadUInt32At(entry + 20);
                header.Characteristics = result.ReadUInt32At(entry + 36);
                result.sections.PushBack(header);
            }

            // CLI 头：数据目录第 14 项
            result.cliHeaderOffset = -1;
            if (result.directoryCount > CliHeaderDirectoryIndex)
            {
                const UInt32 entry = result.dataDirectoryOffset + CliHeaderDirectoryIndex * 8u;
                const UInt32 cliRva = result.ReadUInt32At(entry);
                const UInt32 cliSize = result.ReadUInt32At(entry + 4);
                if (cliRva != 0 && cliSize != 0)
                {
                    UInt32 offset = 0;
                    if (!result.TryRvaToOffset(cliRva, offset) || !result.CheckRange(offset, 16))
                    {
                        error = String("PE: CLI header RVA does not map to the image.");
                        return false;
                    }
                    result.cliHeaderOffset = static_cast<Int32>(offset);
                }
            }

            result.valid = true;
            out = result;
            return true;
        }

        /// <summary>解析是否成功。</summary>
        /// <returns>有效时为 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return valid; }

        /// <summary>COFF Machine 字段（0x8664 = x64，0x14C = x86，0xAA64 = ARM64）。</summary>
        /// <returns>机器类型。</returns>
        [[nodiscard]] UInt16 Machine() const noexcept { return machine; }

        /// <summary>节数量。</summary>
        /// <returns>节的个数。</returns>
        [[nodiscard]] UInt16 SectionCount() const noexcept { return sectionCount; }

        /// <summary>是否为 PE32+（64 位可选头）。</summary>
        /// <returns>PE32+ 时为 true。</returns>
        [[nodiscard]] bool IsPe32Plus() const noexcept { return pe32Plus; }

        /// <summary>COFF Characteristics 标志（0x0002 = 可执行，0x2000 = DLL）。</summary>
        /// <returns>标志位。</returns>
        [[nodiscard]] UInt16 Characteristics() const noexcept { return characteristics; }

        /// <summary>节表项。</summary>
        /// <param name="index">下标，必须小于 <c>SectionCount()</c>。</param>
        /// <returns>节头。</returns>
        [[nodiscard]] const SectionHeader& Section(SizeType index) const noexcept
        {
            return sections[index];
        }

        /// <summary>是否带 CLI 头（即是否托管程序集）。</summary>
        /// <returns>有 CLI 头时为 true。</returns>
        [[nodiscard]] bool HasCliHeader() const noexcept { return cliHeaderOffset >= 0; }

        /// <summary>CLI 头在文件中的偏移；没有时为 -1。</summary>
        /// <returns>文件偏移。</returns>
        [[nodiscard]] Int32 CliHeaderOffset() const noexcept { return cliHeaderOffset; }

        /// <summary>原始映像。</summary>
        /// <returns>只读字节视图。</returns>
        [[nodiscard]] Collections::Span<const Byte> Image() const noexcept { return image; }

        /// <summary>
        /// RVA → 文件偏移。
        /// </summary>
        /// <param name="rva">相对虚拟地址。</param>
        /// <param name="offset">输出：文件偏移。</param>
        /// <returns>映射成功时为 true。</returns>
        /// <remarks>
        /// 只按 <c>SizeOfRawData</c> 判定，且要求 RVA 落在节的原始数据范围内——
        /// 未初始化数据的尾部（<c>VirtualSize &gt; SizeOfRawData</c> 的部分）在文件里
        /// 没有对应字节，会返回 false 而不是给出一个看似合理的偏移。
        /// </remarks>
        [[nodiscard]] bool TryRvaToOffset(UInt32 rva, UInt32& offset) const noexcept
        {
            const SizeType sectionsCount = sections.Count();
            for (SizeType index = 0; index < sectionsCount; ++index)
            {
                const SectionHeader& header = sections[index];
                if (rva < header.VirtualAddress)
                {
                    continue;
                }
                const UInt32 delta = rva - header.VirtualAddress;
                if (delta >= header.SizeOfRawData)
                {
                    continue;
                }
                offset = header.PointerToRawData + delta;
                if (offset >= image.Count())
                {
                    return false;
                }
                return true;
            }
            return false;
        }

        /// <summary>读 UInt16（小端）。</summary>
        /// <param name="offset">文件偏移。</param>
        /// <returns>读到的值；越界时返回 0。</returns>
        [[nodiscard]] UInt16 ReadUInt16At(UInt32 offset) const noexcept
        {
            if (!CheckRange(offset, 2)) { return 0; }
            return static_cast<UInt16>(image[offset] | (image[offset + 1] << 8));
        }

        /// <summary>读 UInt32（小端）。</summary>
        /// <param name="offset">文件偏移。</param>
        /// <returns>读到的值；越界时返回 0。</returns>
        [[nodiscard]] UInt32 ReadUInt32At(UInt32 offset) const noexcept
        {
            if (!CheckRange(offset, 4)) { return 0; }
            return static_cast<UInt32>(image[offset]) |
                   (static_cast<UInt32>(image[offset + 1]) << 8) |
                   (static_cast<UInt32>(image[offset + 2]) << 16) |
                   (static_cast<UInt32>(image[offset + 3]) << 24);
        }

        /// <summary>读 UInt64（小端）。</summary>
        /// <param name="offset">文件偏移。</param>
        /// <returns>读到的值；越界时返回 0。</returns>
        [[nodiscard]] UInt64 ReadUInt64At(UInt32 offset) const noexcept
        {
            const UInt64 low = ReadUInt32At(offset);
            const UInt64 high = ReadUInt32At(offset + 4);
            return low | (high << 32);
        }

        /// <summary>检查 [offset, offset+length) 是否落在映像内。</summary>
        /// <param name="offset">偏移。</param>
        /// <param name="length">长度。</param>
        /// <returns>完全落在映像内时为 true。</returns>
        [[nodiscard]] bool CheckRange(UInt32 offset, UInt32 length) const noexcept
        {
            if (offset > image.Count())
            {
                return false;
            }
            return length <= image.Count() - offset;
        }

    private:
        Collections::Span<const Byte> image;      ///< 原始字节（不拥有）
        Collections::List<SectionHeader> sections;///< 节表
        UInt16 machine = 0;                       ///< COFF Machine
        UInt16 sectionCount = 0;                  ///< 节数量
        UInt16 characteristics = 0;               ///< COFF Characteristics
        UInt32 directoryCount = 0;                ///< 数据目录项数
        UInt32 dataDirectoryOffset = 0;           ///< 数据目录起始偏移
        Int32 cliHeaderOffset = -1;               ///< CLI 头偏移，-1 表示没有
        bool pe32Plus = false;                    ///< 是否 PE32+
        bool valid = false;                       ///< 是否解析成功
    };
}  // namespace ASL::Reflection::Metadata
