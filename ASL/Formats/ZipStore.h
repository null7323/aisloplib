#pragma once

// ============================================================================
//  ASL/Formats/ZipStore.h
//  ZIP 归档读写（仅存储方式 method=0：本地头 + 中央目录 + EOCD）
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>ZIP 条目。</summary>
    struct ZipEntry
    {
        /// <summary>条目路径（使用 '/' 分隔）。</summary>
        String Name;
        /// <summary>未压缩数据（本模块仅支持存储，无压缩）。</summary>
        String Data;
        /// <summary>MS-DOS 修改时间。</summary>
        UInt16 ModTime = 0;
        /// <summary>MS-DOS 修改日期。</summary>
        UInt16 ModDate = 0;
    };

    /// <summary>ZIP 归档文档。</summary>
    struct ZipDocument
    {
        /// <summary>归档注释。</summary>
        String Comment;
        /// <summary>条目列表。</summary>
        Collections::List<ZipEntry> Entries;
    };

    /// <summary>ZIP 存储归档编解码器。</summary>
    class ZipStore final
    {
    public:
        /// <summary>解析 ZIP 存储归档；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, ZipDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 22) { return Fail(error, "truncated EOCD search"); }
            SizeType eocd = InvalidIndex;
            for (SizeType i = input.Length() - 22; ; --i)
            {
                if (ReadLE32(input, i) == 0x06054B50u)
                {
                    eocd = i;
                    break;
                }
                if (i == 0) { break; }
            }
            if (eocd == InvalidIndex) { return Fail(error, "missing EOCD"); }
            const UInt16 entries = ReadLE16(input, eocd + 10);
            const UInt32 cdSize = ReadLE32(input, eocd + 12);
            const UInt32 cdOffset = ReadLE32(input, eocd + 16);
            if (cdOffset > input.Length() || cdSize > input.Length() - cdOffset)
            {
                return Fail(error, "central directory out of bounds");
            }
            ZipDocument document;
            const UInt16 commentLength = ReadLE16(input, eocd + 20);
            if (eocd + 22 + commentLength > input.Length())
            {
                return Fail(error, "truncated archive comment");
            }
            document.Comment = String(input.SubView(eocd + 22, commentLength));
            SizeType pos = cdOffset;
            const SizeType cdEnd = cdOffset + cdSize;
            for (UInt16 i = 0; i < entries; ++i)
            {
                if (pos + 46 > cdEnd || ReadLE32(input, pos) != 0x02014B50u)
                {
                    return Fail(error, "invalid central directory entry");
                }
                const UInt16 flags = ReadLE16(input, pos + 8);
                const UInt16 method = ReadLE16(input, pos + 10);
                const UInt32 crc = ReadLE32(input, pos + 16);
                const UInt32 compSize = ReadLE32(input, pos + 20);
                const UInt32 uncompSize = ReadLE32(input, pos + 24);
                const UInt16 nameLength = ReadLE16(input, pos + 28);
                const UInt16 extraLength = ReadLE16(input, pos + 30);
                const UInt16 commentLen = ReadLE16(input, pos + 32);
                const UInt32 localOffset = ReadLE32(input, pos + 42);
                const SizeType entryEnd = pos + 46 + nameLength + extraLength + commentLen;
                if (entryEnd > cdEnd) { return Fail(error, "central entry overflow"); }
                if ((flags & 0x0001u) != 0 || method != 0 || compSize != uncompSize)
                {
                    return Fail(error, "unsupported compression or encryption");
                }
                ZipEntry entry;
                entry.Name = String(input.SubView(pos + 46, nameLength));
                entry.ModTime = ReadLE16(input, pos + 12);
                entry.ModDate = ReadLE16(input, pos + 14);
                if (localOffset + 30 > input.Length() ||
                    ReadLE32(input, localOffset) != 0x04034B50u)
                {
                    return Fail(error, "invalid local header");
                }
                const UInt16 localName = ReadLE16(input, localOffset + 26);
                const UInt16 localExtra = ReadLE16(input, localOffset + 28);
                const SizeType dataStart = localOffset + 30 + localName + localExtra;
                if (dataStart > input.Length() || compSize > input.Length() - dataStart)
                {
                    return Fail(error, "entry data out of bounds");
                }
                entry.Data = String(input.SubView(dataStart, compSize));
                if (Crc32(StringView(entry.Data)) != crc)
                {
                    return Fail(error, "CRC mismatch");
                }
                document.Entries.PushBack(std::move(entry));
                pos = entryEnd;
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 ZIP 存储归档；非法文档返回空串。</summary>
        [[nodiscard]] static String Write(const ZipDocument& document)
        {
            if (document.Entries.Count() > 65535 || document.Comment.Length() > 65535)
            {
                return String();
            }
            String output;
            String central;
            for (SizeType i = 0; i < document.Entries.Count(); ++i)
            {
                const ZipEntry& entry = document.Entries[i];
                if (entry.Name.IsEmpty() || entry.Name.Length() > 65535 ||
                    entry.Data.Length() > 0xFFFFFFFFu ||
                    entry.Name.Contains(StringView("\\")))
                {
                    return String();
                }
                const UInt32 localOffset = static_cast<UInt32>(output.Length());
                const UInt32 crc = Crc32(StringView(entry.Data));
                const UInt32 size = static_cast<UInt32>(entry.Data.Length());
                AppendLE32(0x04034B50u, output);
                AppendLE16(20, output);
                AppendLE16(0, output);
                AppendLE16(0, output);
                AppendLE16(entry.ModTime, output);
                AppendLE16(entry.ModDate, output);
                AppendLE32(crc, output);
                AppendLE32(size, output);
                AppendLE32(size, output);
                AppendLE16(static_cast<UInt16>(entry.Name.Length()), output);
                AppendLE16(0, output);
                output.Append(entry.Name);
                output.Append(entry.Data);

                AppendLE32(0x02014B50u, central);
                AppendLE16(20, central);
                AppendLE16(20, central);
                AppendLE16(0, central);
                AppendLE16(0, central);
                AppendLE16(entry.ModTime, central);
                AppendLE16(entry.ModDate, central);
                AppendLE32(crc, central);
                AppendLE32(size, central);
                AppendLE32(size, central);
                AppendLE16(static_cast<UInt16>(entry.Name.Length()), central);
                AppendLE16(0, central);
                AppendLE16(0, central);
                AppendLE16(0, central);
                AppendLE16(0, central);
                AppendLE32(0, central);
                AppendLE32(localOffset, central);
                central.Append(entry.Name);
            }
            const UInt32 cdOffset = static_cast<UInt32>(output.Length());
            output.Append(central);
            AppendLE32(0x06054B50u, output);
            AppendLE16(0, output);
            AppendLE16(0, output);
            AppendLE16(static_cast<UInt16>(document.Entries.Count()), output);
            AppendLE16(static_cast<UInt16>(document.Entries.Count()), output);
            AppendLE32(static_cast<UInt32>(central.Length()), output);
            AppendLE32(cdOffset, output);
            AppendLE16(static_cast<UInt16>(document.Comment.Length()), output);
            output.Append(document.Comment);
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static UInt32 Crc32(StringView data)
        {
            UInt32 crc = 0xFFFFFFFFu;
            const SizeType dataLength = data.Length();
            for (SizeType i = 0; i < dataLength; ++i)
            {
                crc ^= static_cast<UInt32>(static_cast<unsigned char>(data[i]));
                for (int bit = 0; bit < 8; ++bit)
                {
                    crc = (crc & 1u) != 0 ? (crc >> 1) ^ 0xEDB88320u : (crc >> 1);
                }
            }
            return ~crc;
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
    };
}  // namespace ASL::Formats
