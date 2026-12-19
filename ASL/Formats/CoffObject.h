#pragma once

// ============================================================================
//  ASL/Formats/CoffObject.h
//  COFF 目标文件（.obj）读写：文件头、节表、符号表与字符串表
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>COFF 节。</summary>
    struct CoffSection
    {
        /// <summary>节名（支持字符串表中的长名称）。</summary>
        String Name;
        /// <summary>虚拟大小。</summary>
        UInt32 VirtualSize = 0;
        /// <summary>节特征。</summary>
        UInt32 Characteristics = 0;
        /// <summary>节原始数据。</summary>
        String Data;
    };

    /// <summary>COFF 符号。</summary>
    struct CoffSymbol
    {
        /// <summary>符号名。</summary>
        String Name;
        /// <summary>符号值。</summary>
        UInt32 Value = 0;
        /// <summary>所在节号（0=未定义，负数为特殊节）。</summary>
        Int16 SectionNumber = 0;
        /// <summary>符号类型。</summary>
        UInt16 Type = 0;
        /// <summary>存储类。</summary>
        UInt8 StorageClass = 0;
    };

    /// <summary>COFF 目标文件。</summary>
    struct CoffDocument
    {
        /// <summary>机器类型（0x8664=AMD64，0x14c=x86）。</summary>
        UInt16 Machine = 0x8664;
        /// <summary>时间戳。</summary>
        UInt32 TimeDateStamp = 0;
        /// <summary>文件特征。</summary>
        UInt16 Characteristics = 0;
        /// <summary>节列表。</summary>
        Collections::List<CoffSection> Sections;
        /// <summary>符号列表。</summary>
        Collections::List<CoffSymbol> Symbols;
    };

    /// <summary>COFF 目标文件编解码器。</summary>
    class CoffObject final
    {
    public:
        /// <summary>解析 COFF 字节序列；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, CoffDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 20) { return Fail(error, "truncated COFF header"); }
            CoffDocument document;
            document.Machine = ReadLE16(input, 0);
            const UInt16 sectionCount = ReadLE16(input, 2);
            document.TimeDateStamp = ReadLE32(input, 4);
            const UInt32 symbolPointer = ReadLE32(input, 8);
            const UInt32 symbolCount = ReadLE32(input, 12);
            const UInt16 optionalSize = ReadLE16(input, 16);
            document.Characteristics = ReadLE16(input, 18);
            SizeType table = 20 + optionalSize;
            if (table + static_cast<SizeType>(sectionCount) * 40 > input.Length())
            {
                return Fail(error, "truncated section table");
            }
            SizeType stringTable = 0;
            if (symbolPointer != 0)
            {
                const UInt64 end = static_cast<UInt64>(symbolPointer) +
                                   static_cast<UInt64>(symbolCount) * 18;
                if (end > input.Length()) { return Fail(error, "truncated symbol table"); }
                stringTable = static_cast<SizeType>(end);
            }
            auto readName = [&](StringView field) -> String
            {
                const UInt32 first = ReadLE32(field, 0);
                if (first == 0 && stringTable != 0)
                {
                    const UInt32 offset = ReadLE32(field, 4);
                    if (offset + 2 <= input.Length() - stringTable)
                    {
                        const SizeType at = stringTable + offset;
                        SizeType end = at;
                        while (end < input.Length() && input[end] != '\0') { ++end; }
                        return String(input.SubView(at, end - at));
                    }
                    return String();
                }
                SizeType length = 0;
                while (length < 8 && field[length] != '\0') { ++length; }
                return String(field.SubView(0, length));
            };
            for (UInt16 i = 0; i < sectionCount; ++i)
            {
                const SizeType entry = table + static_cast<SizeType>(i) * 40;
                CoffSection section;
                section.Name = readName(input.SubView(entry, 8));
                section.VirtualSize = ReadLE32(input, entry + 8);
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
            SizeType symbolPos = symbolPointer;
            for (UInt32 i = 0; i < symbolCount; ++i)
            {
                if (symbolPos + 18 > input.Length()) break;
                CoffSymbol symbol;
                symbol.Name = readName(input.SubView(symbolPos, 8));
                symbol.Value = ReadLE32(input, symbolPos + 8);
                symbol.SectionNumber = static_cast<Int16>(ReadLE16(input, symbolPos + 12));
                symbol.Type = ReadLE16(input, symbolPos + 14);
                symbol.StorageClass = static_cast<UInt8>(input[symbolPos + 16]);
                const UInt8 aux = static_cast<UInt8>(input[symbolPos + 17]);
                if (symbol.StorageClass != 0)
                {
                    document.Symbols.PushBack(std::move(symbol));
                }
                symbolPos += 18 + static_cast<SizeType>(aux) * 18;
                i += aux;
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 COFF 字节序列；非法文档返回空串。</summary>
        [[nodiscard]] static String Write(const CoffDocument& document)
        {
            if (document.Sections.Count() > 65535 || document.Symbols.Count() > 65535)
            {
                return String();
            }
            String stringTable(4, '\0');
            auto encodeName = [&](const String& name, String& target) -> bool
            {
                if (name.IsEmpty() || name.Length() > 65535) { return false; }
                if (name.Length() <= 8)
                {
                    for (SizeType i = 0; i < name.Length(); ++i) { target.PushBack(name[i]); }
                    for (SizeType i = name.Length(); i < 8; ++i) { target.PushBack('\0'); }
                    return true;
                }
                const UInt32 offset = static_cast<UInt32>(stringTable.Length());
                WriteLE32(offset, stringTable, 0);
                stringTable.Append(name);
                stringTable.PushBack('\0');
                target.PushBack('\0');
                target.PushBack('\0');
                target.PushBack('\0');
                target.PushBack('\0');
                AppendLE32(offset, target);
                return true;
            };
            String sectionTable;
            UInt32 rawTotal = 0;
            UInt32 rawPointer = static_cast<UInt32>(20 + document.Sections.Count() * 40);
            for (SizeType i = 0; i < document.Sections.Count(); ++i)
            {
                const CoffSection& section = document.Sections[i];
                if (!encodeName(section.Name, sectionTable)) { return String(); }
                AppendLE32(section.VirtualSize, sectionTable);
                AppendLE32(0, sectionTable);
                const UInt32 rawSize = static_cast<UInt32>(section.Data.Length());
                AppendLE32(rawSize, sectionTable);
                AppendLE32(rawSize == 0 ? 0 : rawPointer, sectionTable);
                AppendLE32(0, sectionTable);
                AppendLE32(0, sectionTable);
                AppendLE16(0, sectionTable);
                AppendLE16(0, sectionTable);
                AppendLE32(section.Characteristics, sectionTable);
                rawPointer += rawSize;
                rawTotal += rawSize;
            }
            String symbols;
            for (SizeType i = 0; i < document.Symbols.Count(); ++i)
            {
                const CoffSymbol& symbol = document.Symbols[i];
                if (!encodeName(symbol.Name, symbols)) { return String(); }
                AppendLE32(symbol.Value, symbols);
                AppendLE16(static_cast<UInt16>(symbol.SectionNumber), symbols);
                AppendLE16(symbol.Type, symbols);
                symbols.PushBack(static_cast<char>(symbol.StorageClass));
                symbols.PushBack('\0');
            }
            while (stringTable.Length() % 4 != 0) { stringTable.PushBack('\0'); }
            WriteLE32(static_cast<UInt32>(stringTable.Length()), stringTable, 0);
            const UInt32 symbolPointer =
                document.Symbols.IsEmpty() ? 0 : 20 + static_cast<UInt32>(sectionTable.Length()) + rawTotal;
            String output;
            AppendLE16(document.Machine, output);
            AppendLE16(static_cast<UInt16>(document.Sections.Count()), output);
            AppendLE32(document.TimeDateStamp, output);
            AppendLE32(symbolPointer, output);
            AppendLE32(static_cast<UInt32>(document.Symbols.Count()), output);
            AppendLE16(0, output);
            AppendLE16(document.Characteristics, output);
            output.Append(sectionTable);
            for (SizeType i = 0; i < document.Sections.Count(); ++i)
            {
                output.Append(document.Sections[i].Data);
            }
            if (!document.Symbols.IsEmpty())
            {
                output.Append(symbols);
                output.Append(stringTable);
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

        static void WriteLE32(UInt32 value, String& output, SizeType offset)
        {
            for (SizeType i = 0; i < 4; ++i)
            {
                output[offset + i] = static_cast<char>((value >> (i * 8)) & 0xFFu);
            }
        }
    };
}  // namespace ASL::Formats
