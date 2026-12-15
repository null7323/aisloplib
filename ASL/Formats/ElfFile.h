#pragma once

// ============================================================================
//  ASL/Formats/ElfFile.h
//  ELF 可执行文件头、节表与符号表解析
//
//  背景
//  --------------------------------------------------------------------------
//  ELF 以 e_ident（魔数 0x7F ELF、类别 32/64、字节序）开始，随后是类型、
//  机器、入口地址、程序头/节表偏移等字段。节表每项给出名称偏移、类型、标志、
//  地址、文件偏移、大小、链接节与项大小；符号表节通过 sh_link 指向字符串表，
//  符号项通过 st_name 在字符串表中取名字。本模块只读不写，不含程序头段映射、
//  重定位、动态链接或 DWARF。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 类别 1/2、字节序 1/2、版本 1；头部大小至少 52/64 字节；
//  * 节表偏移与项大小必须落在文件内，节数上限 10000、符号上限 100 万；
//  * 非 NOBITS 节的数据范围必须落在文件内；节名必须在 shstrtab 内以 NUL 结束；
//  * 仅解析 SHT_SYMTAB / SHT_DYNSYM，sh_link 必须指向合法字符串表；
//  * 符号项大小不足或大小不是项大小整数倍时拒绝。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <string>
#include <vector>

namespace ASL::Formats
{
    /// <summary>一个 ELF 节。</summary>
    struct ElfSection final
    {
        /// <summary>节名。</summary>
        std::string Name;
        /// <summary>节类型。</summary>
        UInt32 Type = 0;
        /// <summary>标志。</summary>
        UInt64 Flags = 0;
        /// <summary>虚拟地址。</summary>
        UInt64 Address = 0;
        /// <summary>文件偏移。</summary>
        UInt64 Offset = 0;
        /// <summary>大小。</summary>
        UInt64 Size = 0;
        /// <summary>链接节下标。</summary>
        UInt32 Link = 0;
        /// <summary>附加信息。</summary>
        UInt32 Info = 0;
        /// <summary>对齐。</summary>
        UInt64 Alignment = 0;
        /// <summary>项大小。</summary>
        UInt64 EntrySize = 0;
    };

    /// <summary>一个符号。</summary>
    struct ElfSymbol final
    {
        /// <summary>名称。</summary>
        std::string Name;
        /// <summary>值/地址。</summary>
        UInt64 Value = 0;
        /// <summary>大小。</summary>
        UInt64 Size = 0;
        /// <summary>绑定与类型。</summary>
        UInt8 Info = 0;
        /// <summary>可见性。</summary>
        UInt8 Other = 0;
        /// <summary>所属节下标。</summary>
        UInt16 SectionIndex = 0;
    };

    /// <summary>解析后的 ELF 文件。</summary>
    struct ElfFile final
    {
        /// <summary>是否 64 位。</summary>
        bool Is64 = false;
        /// <summary>是否大端。</summary>
        bool BigEndian = false;
        /// <summary>文件类型。</summary>
        UInt16 Type = 0;
        /// <summary>目标机器。</summary>
        UInt16 Machine = 0;
        /// <summary>入口地址。</summary>
        UInt64 Entry = 0;
        /// <summary>节表。</summary>
        std::vector<ElfSection> Sections;
        /// <summary>符号表（SYMTAB 与 DYNSYM 合并）。</summary>
        std::vector<ElfSymbol> Symbols;
    };

    /// <summary>ELF 解析。</summary>
    class ElfCodec final
    {
    public:
        /// <summary>节数量上限。</summary>
        static constexpr SizeType MaximumSections = 10000;
        /// <summary>符号数量上限。</summary>
        static constexpr SizeType MaximumSymbols = 1000000;

        /// <summary>构造 <c>ElfCodec</c>：按参数初始化实例。</summary>
        ElfCodec() = delete;

        /// <summary>解析 ELF 文件。</summary>
        /// <param name="data">文件起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="file">输出；失败时保持原值。</param>
        /// <returns>头部、节表与符号表都合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        ElfFile& file)
        {
            if (data == nullptr || size < 52 || data[0] != 0x7F
                || data[1] != 'E' || data[2] != 'L' || data[3] != 'F')
            {
                return false;
            }
            const UInt8 elfClass = data[4];
            const UInt8 encoding = data[5];
            if ((elfClass != 1 && elfClass != 2)
                || (encoding != 1 && encoding != 2) || data[6] != 1)
            {
                return false;
            }
            const bool is64 = elfClass == 2;
            const bool bigEndian = encoding == 2;
            const SizeType headerSize = is64 ? 64 : 52;
            if (size < headerSize)
            {
                return false;
            }
            ElfFile parsed;
            parsed.Is64 = is64;
            parsed.BigEndian = bigEndian;
            parsed.Type = ReadUInt16(data + 16, bigEndian);
            parsed.Machine = ReadUInt16(data + 18, bigEndian);
            const UInt32 version = ReadUInt32(data + 20, bigEndian);
            if (version != 1)
            {
                return false;
            }
            const SizeType shoffOffset = is64 ? 40 : 32;
            const SizeType ehsizeOffset = is64 ? 52 : 40;
            const SizeType shentsizeOffset = is64 ? 58 : 46;
            const SizeType shnumOffset = is64 ? 60 : 48;
            const SizeType shstrndxOffset = is64 ? 62 : 50;
            parsed.Entry = is64 ? ReadUInt64(data + 24, bigEndian)
                                : ReadUInt32(data + 24, bigEndian);
            const UInt64 sectionOffset =
                is64 ? ReadUInt64(data + shoffOffset, bigEndian)
                     : ReadUInt32(data + shoffOffset, bigEndian);
            const SizeType headerSizeField =
                ReadUInt16(data + ehsizeOffset, bigEndian);
            const SizeType sectionEntrySize =
                ReadUInt16(data + shentsizeOffset, bigEndian);
            const SizeType sectionCount =
                ReadUInt16(data + shnumOffset, bigEndian);
            const SizeType nameIndex =
                ReadUInt16(data + shstrndxOffset, bigEndian);
            if (headerSizeField < headerSize)
            {
                return false;
            }
            if (sectionCount == 0)
            {
                file = std::move(parsed);
                return true;
            }
            if (sectionCount > MaximumSections
                || sectionEntrySize < (is64 ? 64u : 40u)
                || sectionOffset > size
                || static_cast<UInt64>(sectionEntrySize) * sectionCount
                       > size - sectionOffset)
            {
                return false;
            }
            const SizeType sectionTable =
                static_cast<SizeType>(sectionOffset);
            std::vector<ElfSection> sections;
            sections.reserve(sectionCount);
            for (SizeType index = 0; index < sectionCount; ++index)
            {
                const UInt8* entry =
                    data + sectionTable + index * sectionEntrySize;
                ElfSection section;
                section.Type = ReadUInt32(entry + 4, bigEndian);
                if (is64)
                {
                    section.Flags = ReadUInt64(entry + 8, bigEndian);
                    section.Address = ReadUInt64(entry + 16, bigEndian);
                    section.Offset = ReadUInt64(entry + 24, bigEndian);
                    section.Size = ReadUInt64(entry + 32, bigEndian);
                    section.Link = ReadUInt32(entry + 40, bigEndian);
                    section.Info = ReadUInt32(entry + 44, bigEndian);
                    section.Alignment = ReadUInt64(entry + 48, bigEndian);
                    section.EntrySize = ReadUInt64(entry + 56, bigEndian);
                }
                else
                {
                    section.Flags = ReadUInt32(entry + 8, bigEndian);
                    section.Address = ReadUInt32(entry + 12, bigEndian);
                    section.Offset = ReadUInt32(entry + 16, bigEndian);
                    section.Size = ReadUInt32(entry + 20, bigEndian);
                    section.Link = ReadUInt32(entry + 24, bigEndian);
                    section.Info = ReadUInt32(entry + 28, bigEndian);
                    section.Alignment = ReadUInt32(entry + 32, bigEndian);
                    section.EntrySize = ReadUInt32(entry + 36, bigEndian);
                }
                if (section.Type != 8 && section.Size != 0
                    && (section.Offset > size
                        || section.Size > size - section.Offset))
                {
                    return false;
                }
                sections.push_back(std::move(section));
            }
            if (nameIndex >= sectionCount)
            {
                return false;
            }
            const ElfSection& nameSection = sections[nameIndex];
            if (nameSection.Offset > size
                || nameSection.Size > size - nameSection.Offset)
            {
                return false;
            }
            const UInt8* nameTable = data + nameSection.Offset;
            for (SizeType index = 0; index < sectionCount; ++index)
            {
                const UInt8* entry =
                    data + sectionTable + index * sectionEntrySize;
                const UInt32 nameOffset = ReadUInt32(entry, bigEndian);
                std::string name;
                if (!ReadNameHelper(nameTable, nameSection.Size, nameOffset,
                                    name))
                {
                    return false;
                }
                sections[index].Name = std::move(name);
            }
            for (const ElfSection& section : sections)
            {
                if (section.Type != 2 && section.Type != 11)
                {
                    continue;
                }
                const SizeType entrySize =
                    is64 ? static_cast<SizeType>(24)
                         : static_cast<SizeType>(16);
                if (section.EntrySize < entrySize
                    || (section.Size % section.EntrySize) != 0
                    || section.Link >= sections.size())
                {
                    return false;
                }
                const ElfSection& stringSection = sections[section.Link];
                if (stringSection.Offset > size
                    || stringSection.Size > size - stringSection.Offset)
                {
                    return false;
                }
                const UInt8* stringTable = data + stringSection.Offset;
                const SizeType count =
                    static_cast<SizeType>(section.Size / section.EntrySize);
                if (parsed.Symbols.size() + count > MaximumSymbols)
                {
                    return false;
                }
                for (SizeType symbolIndex = 0; symbolIndex < count;
                     ++symbolIndex)
                {
                    const UInt8* symbol =
                        data + static_cast<SizeType>(section.Offset)
                        + symbolIndex * static_cast<SizeType>(section.EntrySize);
                    ElfSymbol parsedSymbol;
                    const UInt32 nameOffset = ReadUInt32(symbol, bigEndian);
                    if (is64)
                    {
                        parsedSymbol.Info = symbol[4];
                        parsedSymbol.Other = symbol[5];
                        parsedSymbol.SectionIndex =
                            ReadUInt16(symbol + 6, bigEndian);
                        parsedSymbol.Value = ReadUInt64(symbol + 8, bigEndian);
                        parsedSymbol.Size = ReadUInt64(symbol + 16, bigEndian);
                    }
                    else
                    {
                        parsedSymbol.Value = ReadUInt32(symbol + 4, bigEndian);
                        parsedSymbol.Size = ReadUInt32(symbol + 8, bigEndian);
                        parsedSymbol.Info = symbol[12];
                        parsedSymbol.Other = symbol[13];
                        parsedSymbol.SectionIndex =
                            ReadUInt16(symbol + 14, bigEndian);
                    }
                    parsedSymbol.Name.clear();
                    if (!ReadNameHelper(
                            stringTable,
                            static_cast<SizeType>(stringSection.Size),
                            nameOffset, parsedSymbol.Name))
                    {
                        return false;
                    }
                    parsed.Symbols.push_back(std::move(parsedSymbol));
                }
            }
            parsed.Sections = std::move(sections);
            file = std::move(parsed);
            return true;
        }

    private:
        /// <summary>在字符串表中读取以 NUL 结束的名字。</summary>
        [[nodiscard]] static bool ReadNameHelper(const UInt8* table,
                                                 SizeType size,
                                                 SizeType offset,
                                                 std::string& name)
        {
            if (offset >= size)
            {
                return false;
            }
            SizeType length = 0;
            while (offset + length < size && table[offset + length] != 0)
            {
                ++length;
            }
            if (offset + length >= size)
            {
                return false;
            }
            name.assign(reinterpret_cast<const char*>(table + offset), length);
            return true;
        }

        /// <summary>按字节序读 16 位。</summary>
        [[nodiscard]] static UInt16 ReadUInt16(const UInt8* data,
                                               bool bigEndian) noexcept
        {
            if (bigEndian)
            {
                return static_cast<UInt16>(
                    (static_cast<UInt16>(data[0]) << 8) | data[1]);
            }
            return static_cast<UInt16>(
                data[0] | (static_cast<UInt16>(data[1]) << 8));
        }

        /// <summary>按字节序读 32 位。</summary>
        [[nodiscard]] static UInt32 ReadUInt32(const UInt8* data,
                                               bool bigEndian) noexcept
        {
            if (bigEndian)
            {
                return (static_cast<UInt32>(data[0]) << 24)
                       | (static_cast<UInt32>(data[1]) << 16)
                       | (static_cast<UInt32>(data[2]) << 8)
                       | static_cast<UInt32>(data[3]);
            }
            return static_cast<UInt32>(data[0])
                   | (static_cast<UInt32>(data[1]) << 8)
                   | (static_cast<UInt32>(data[2]) << 16)
                   | (static_cast<UInt32>(data[3]) << 24);
        }

        /// <summary>按字节序读 64 位。</summary>
        [[nodiscard]] static UInt64 ReadUInt64(const UInt8* data,
                                               bool bigEndian) noexcept
        {
            if (bigEndian)
            {
                return (static_cast<UInt64>(data[0]) << 56)
                       | (static_cast<UInt64>(data[1]) << 48)
                       | (static_cast<UInt64>(data[2]) << 40)
                       | (static_cast<UInt64>(data[3]) << 32)
                       | (static_cast<UInt64>(data[4]) << 24)
                       | (static_cast<UInt64>(data[5]) << 16)
                       | (static_cast<UInt64>(data[6]) << 8)
                       | static_cast<UInt64>(data[7]);
            }
            return static_cast<UInt64>(data[0])
                   | (static_cast<UInt64>(data[1]) << 8)
                   | (static_cast<UInt64>(data[2]) << 16)
                   | (static_cast<UInt64>(data[3]) << 24)
                   | (static_cast<UInt64>(data[4]) << 32)
                   | (static_cast<UInt64>(data[5]) << 40)
                   | (static_cast<UInt64>(data[6]) << 48)
                   | (static_cast<UInt64>(data[7]) << 56);
        }
    };
}  // namespace ASL::Formats
