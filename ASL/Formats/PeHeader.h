#pragma once

// ============================================================================
//  ASL/Formats/PeHeader.h
//  Windows PE/COFF 可执行文件头与节表读写（PE32 / PE32+）
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>PE 节表项。</summary>
    struct PeSection
    {
        /// <summary>节名（最多 8 字节）。</summary>
        String Name;
        /// <summary>虚拟大小。</summary>
        UInt32 VirtualSize = 0;
        /// <summary>虚拟地址（RVA）。</summary>
        UInt32 VirtualAddress = 0;
        /// <summary>节属性标志。</summary>
        UInt32 Characteristics = 0;
        /// <summary>节原始数据（写出时计算大小与偏移）。</summary>
        String Data;
    };

    /// <summary>PE 可执行文件头信息。</summary>
    struct PeDocument
    {
        /// <summary>COFF 机器类型（0x8664=AMD64，0x14c=x86）。</summary>
        UInt16 Machine = 0x8664;
        /// <summary>COFF 时间戳。</summary>
        UInt32 TimeDateStamp = 0;
        /// <summary>COFF 特征标志。</summary>
        UInt16 Characteristics = 0x0022;
        /// <summary>可选头魔数（0x10B=PE32，0x20B=PE32+）。</summary>
        UInt16 OptionalMagic = 0x20B;
        /// <summary>入口点 RVA。</summary>
        UInt32 AddressOfEntryPoint = 0;
        /// <summary>首选加载基址。</summary>
        UInt64 ImageBase = 0x140000000ULL;
        /// <summary>节对齐。</summary>
        UInt32 SectionAlignment = 0x1000;
        /// <summary>文件对齐。</summary>
        UInt32 FileAlignment = 0x200;
        /// <summary>映像总大小。</summary>
        UInt32 SizeOfImage = 0;
        /// <summary>头总大小。</summary>
        UInt32 SizeOfHeaders = 0;
        /// <summary>子系统（3=控制台，2=GUI）。</summary>
        UInt16 Subsystem = 3;
        /// <summary>节列表。</summary>
        Collections::List<PeSection> Sections;
    };

    /// <summary>PE/COFF 头部编解码器。</summary>
    class PeHeader final
    {
    public:
        /// <summary>解析 PE 文件头；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, PeDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 64 || !input.StartsWith(StringView("MZ")))
            {
                return Fail(error, "invalid DOS header");
            }
            const UInt32 peOffset = ReadLE32(input, 0x3C);
            if (peOffset < 64 || peOffset + 24 > input.Length())
            {
                return Fail(error, "invalid PE offset");
            }
            if (!input.SubView(peOffset, 4).Equals(StringView("PE\0\0", 4)))
            {
                return Fail(error, "missing PE signature");
            }
            const SizeType coff = static_cast<SizeType>(peOffset) + 4;
            PeDocument document;
            document.Machine = ReadLE16(input, coff);
            const UInt16 sectionCount = ReadLE16(input, coff + 2);
            document.TimeDateStamp = ReadLE32(input, coff + 4);
            const UInt16 optionalSize = ReadLE16(input, coff + 16);
            document.Characteristics = ReadLE16(input, coff + 18);
            const SizeType optional = coff + 20;
            if (optionalSize < 96 || optional + optionalSize > input.Length())
            {
                return Fail(error, "truncated optional header");
            }
            document.OptionalMagic = ReadLE16(input, optional);
            const bool plus = document.OptionalMagic == 0x20B;
            if (!plus && document.OptionalMagic != 0x10B)
            {
                return Fail(error, "unsupported optional magic");
            }
            document.AddressOfEntryPoint = ReadLE32(input, optional + 16);
            if (plus)
            {
                document.ImageBase = ReadLE64(input, optional + 24);
                document.SectionAlignment = ReadLE32(input, optional + 32);
                document.FileAlignment = ReadLE32(input, optional + 36);
                document.SizeOfImage = ReadLE32(input, optional + 56);
                document.SizeOfHeaders = ReadLE32(input, optional + 60);
                document.Subsystem = ReadLE16(input, optional + 68);
            }
            else
            {
                document.ImageBase = ReadLE32(input, optional + 28);
                document.SectionAlignment = ReadLE32(input, optional + 32);
                document.FileAlignment = ReadLE32(input, optional + 36);
                document.SizeOfImage = ReadLE32(input, optional + 56);
                document.SizeOfHeaders = ReadLE32(input, optional + 60);
                document.Subsystem = ReadLE16(input, optional + 68);
            }
            if (document.SectionAlignment == 0 || document.FileAlignment == 0)
            {
                return Fail(error, "invalid alignment");
            }
            const SizeType table = optional + optionalSize;
            if (table + static_cast<SizeType>(sectionCount) * 40 > input.Length())
            {
                return Fail(error, "truncated section table");
            }
            for (UInt16 i = 0; i < sectionCount; ++i)
            {
                const SizeType entry = table + static_cast<SizeType>(i) * 40;
                PeSection section;
                SizeType nameLength = 0;
                while (nameLength < 8 && input[entry + nameLength] != '\0') { ++nameLength; }
                section.Name = String(input.SubView(entry, nameLength));
                section.VirtualSize = ReadLE32(input, entry + 8);
                section.VirtualAddress = ReadLE32(input, entry + 12);
                const UInt32 rawSize = ReadLE32(input, entry + 16);
                const UInt32 rawOffset = ReadLE32(input, entry + 20);
                section.Characteristics = ReadLE32(input, entry + 36);
                if (rawSize > 0)
                {
                    if (rawOffset > input.Length() || rawSize > input.Length() - rawOffset)
                    {
                        return Fail(error, "section data out of bounds");
                    }
                    section.Data = String(input.SubView(rawOffset, rawSize));
                }
                document.Sections.PushBack(std::move(section));
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 PE 文件；非法文档返回空串。</summary>
        [[nodiscard]] static String Write(const PeDocument& document)
        {
            const bool plus = document.OptionalMagic == 0x20B;
            if (!plus && document.OptionalMagic != 0x10B) { return String(); }
            if (document.SectionAlignment == 0 || document.FileAlignment == 0 ||
                document.SectionAlignment < document.FileAlignment ||
                document.Sections.Count() > 96)
            {
                return String();
            }
            const UInt32 optionalSize = plus ? 240 : 224;
            const UInt32 headerEnd = 0x80 + 4 + 20 + optionalSize +
                                     static_cast<UInt32>(document.Sections.Count()) * 40;
            const UInt32 sizeOfHeaders =
                (headerEnd + document.FileAlignment - 1) / document.FileAlignment *
                document.FileAlignment;
            String output;
            output.Append(String(0x80, '\0'));
            output[0] = 'M';
            output[1] = 'Z';
            WriteLE32(0x80, output, 0x3C);
            output.Append(String("PE\0\0", 4));
            AppendLE16(document.Machine, output);
            AppendLE16(static_cast<UInt16>(document.Sections.Count()), output);
            AppendLE32(document.TimeDateStamp, output);
            AppendLE32(0, output);
            AppendLE32(0, output);
            AppendLE16(static_cast<UInt16>(optionalSize), output);
            AppendLE16(document.Characteristics, output);
            const SizeType optionalStart = output.Length();
            output.Append(String(optionalSize, '\0'));
            WriteLE16(document.OptionalMagic, output, optionalStart);
            WriteLE32(document.AddressOfEntryPoint, output, optionalStart + 16);
            if (plus)
            {
                WriteLE64(document.ImageBase, output, optionalStart + 24);
            }
            else
            {
                WriteLE32(static_cast<UInt32>(document.ImageBase), output, optionalStart + 28);
            }
            WriteLE32(document.SectionAlignment, output, optionalStart + 32);
            WriteLE32(document.FileAlignment, output, optionalStart + 36);
            WriteLE16(document.Subsystem, output, optionalStart + 68);
            UInt32 rva = document.SectionAlignment;
            UInt32 imageEnd = document.SectionAlignment;
            for (SizeType i = 0; i < document.Sections.Count(); ++i)
            {
                const PeSection& section = document.Sections[i];
                if (section.Name.IsEmpty() || section.Name.Length() > 8 ||
                    section.Data.Length() > 0x7FFFFFFFu)
                {
                    return String();
                }
                imageEnd = rva + static_cast<UInt32>((section.Data.Length() + 0xFFF) & ~0xFFFu);
                rva = imageEnd;
            }
            const UInt32 sizeOfImage = imageEnd == 0 ? document.SectionAlignment
                                                     : imageEnd;
            WriteLE32(sizeOfImage, output, optionalStart + 56);
            WriteLE32(sizeOfHeaders, output, optionalStart + 60);
            UInt32 rawPointer = sizeOfHeaders;
            for (SizeType i = 0; i < document.Sections.Count(); ++i)
            {
                const PeSection& section = document.Sections[i];
                String name;
                for (SizeType k = 0; k < section.Name.Length(); ++k) { name.PushBack(section.Name[k]); }
                while (name.Length() < 8) { name.PushBack('\0'); }
                output.Append(name);
                AppendLE32(static_cast<UInt32>(section.VirtualSize > 0
                    ? section.VirtualSize : section.Data.Length()), output);
                AppendLE32(static_cast<UInt32>(i + 1) * document.SectionAlignment, output);
                const UInt32 rawSize = static_cast<UInt32>(
                    (section.Data.Length() + document.FileAlignment - 1) /
                    document.FileAlignment * document.FileAlignment);
                AppendLE32(rawSize, output);
                AppendLE32(rawSize == 0 ? 0 : rawPointer, output);
                AppendLE32(0, output);
                AppendLE32(0, output);
                AppendLE16(0, output);
                AppendLE16(0, output);
                AppendLE32(section.Characteristics, output);
                rawPointer += rawSize;
            }
            while (output.Length() < sizeOfHeaders) { output.PushBack('\0'); }
            for (SizeType i = 0; i < document.Sections.Count(); ++i)
            {
                const PeSection& section = document.Sections[i];
                const UInt32 rawSize = static_cast<UInt32>(
                    (section.Data.Length() + document.FileAlignment - 1) /
                    document.FileAlignment * document.FileAlignment);
                output.Append(section.Data);
                output.Append(String(rawSize - section.Data.Length(), '\0'));
            }
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static UInt16 ReadLE16(StringView input, SizeType offset)
        {
            return static_cast<UInt16>(
                static_cast<unsigned char>(input[offset]) |
                (static_cast<UInt16>(static_cast<unsigned char>(input[offset + 1])) << 8));
        }

        [[nodiscard]] static UInt32 ReadLE32(StringView input, SizeType offset)
        {
            return static_cast<UInt32>(static_cast<unsigned char>(input[offset])) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 1])) << 8) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 2])) << 16) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 3])) << 24);
        }

        [[nodiscard]] static UInt64 ReadLE64(StringView input, SizeType offset)
        {
            return static_cast<UInt64>(ReadLE32(input, offset)) |
                   (static_cast<UInt64>(ReadLE32(input, offset + 4)) << 32);
        }

        static void AppendLE16(UInt16 value, String& output)
        {
            output.PushBack(static_cast<char>(value & 0xFFu));
            output.PushBack(static_cast<char>((value >> 8) & 0xFFu));
        }

        static void AppendLE32(UInt32 value, String& output)
        {
            for (SizeType shift = 0; shift < 32; shift += 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
            }
        }

        static void WriteLE16(UInt16 value, String& output, SizeType offset)
        {
            output[offset] = static_cast<char>(value & 0xFFu);
            output[offset + 1] = static_cast<char>((value >> 8) & 0xFFu);
        }

        static void WriteLE32(UInt32 value, String& output, SizeType offset)
        {
            for (SizeType i = 0; i < 4; ++i)
            {
                output[offset + i] = static_cast<char>((value >> (i * 8)) & 0xFFu);
            }
        }

        static void WriteLE64(UInt64 value, String& output, SizeType offset)
        {
            for (SizeType i = 0; i < 8; ++i)
            {
                output[offset + i] = static_cast<char>((value >> (i * 8)) & 0xFFu);
            }
        }
    };
}  // namespace ASL::Formats
