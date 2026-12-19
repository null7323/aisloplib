#pragma once

// ============================================================================
//  ASL/Formats/SqliteHeader.h
//  SQLite 3 数据库 100 字节文件头读写与 varint 解码
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法头部返回空串。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>SQLite 3 数据库文件头。</summary>
    struct SqliteHeader
    {
        /// <summary>页大小（512–65536，2 的幂）。</summary>
        UInt32 PageSize = 4096;
        /// <summary>文件格式写版本（1 或 2）。</summary>
        UInt8 WriteVersion = 1;
        /// <summary>文件格式读版本（1 或 2）。</summary>
        UInt8 ReadVersion = 1;
        /// <summary>每页保留字节数。</summary>
        UInt8 ReservedSpace = 0;
        /// <summary>文件变更计数器。</summary>
        UInt32 ChangeCounter = 0;
        /// <summary>数据库总页数。</summary>
        UInt32 PageCount = 0;
        /// <summary>首个空闲页号。</summary>
        UInt32 FirstFreelistPage = 0;
        /// <summary>空闲页总数。</summary>
        UInt32 FreelistPageCount = 0;
        /// <summary>模式 Cookie。</summary>
        UInt32 SchemaCookie = 0;
        /// <summary>模式格式号（1–4）。</summary>
        UInt32 SchemaFormat = 4;
        /// <summary>默认页缓存大小。</summary>
        UInt32 DefaultCacheSize = 0;
        /// <summary>最大根 B 树页号。</summary>
        UInt32 LargestRootPage = 0;
        /// <summary>文本编码（1=UTF-8，2=UTF-16le，3=UTF-16be）。</summary>
        UInt32 TextEncoding = 1;
        /// <summary>用户版本。</summary>
        UInt32 UserVersion = 0;
        /// <summary>增量 vacuum 模式。</summary>
        UInt32 IncrementalVacuum = 0;
        /// <summary>应用标识。</summary>
        UInt32 ApplicationId = 0;
        /// <summary>版本有效计数器。</summary>
        UInt32 VersionValidFor = 0;
        /// <summary>写入该文件的 SQLite 版本号。</summary>
        UInt32 SqliteVersionNumber = 3045000;
    };

    /// <summary>SQLite 头与 varint 编解码器。</summary>
    class SqliteHeaderCodec final
    {
    public:
        /// <summary>解析 SQLite 头 100 字节；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, SqliteHeader& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 100 ||
                !input.StartsWith(StringView("SQLite format 3\0", 16)))
            {
                return Fail(error, "invalid SQLite magic");
            }
            SqliteHeader header;
            const UInt16 rawPageSize = ReadBE16(input, 16);
            header.PageSize = rawPageSize == 1 ? 65536u : rawPageSize;
            if (header.PageSize < 512 || header.PageSize > 65536 ||
                (header.PageSize & (header.PageSize - 1)) != 0)
            {
                return Fail(error, "invalid page size");
            }
            header.WriteVersion = static_cast<UInt8>(input[18]);
            header.ReadVersion = static_cast<UInt8>(input[19]);
            header.ReservedSpace = static_cast<UInt8>(input[20]);
            header.ChangeCounter = ReadBE32(input, 24);
            header.PageCount = ReadBE32(input, 28);
            header.FirstFreelistPage = ReadBE32(input, 32);
            header.FreelistPageCount = ReadBE32(input, 36);
            header.SchemaCookie = ReadBE32(input, 40);
            header.SchemaFormat = ReadBE32(input, 44);
            header.DefaultCacheSize = ReadBE32(input, 48);
            header.LargestRootPage = ReadBE32(input, 52);
            header.TextEncoding = ReadBE32(input, 56);
            header.UserVersion = ReadBE32(input, 60);
            header.IncrementalVacuum = ReadBE32(input, 64);
            header.ApplicationId = ReadBE32(input, 68);
            header.VersionValidFor = ReadBE32(input, 92);
            header.SqliteVersionNumber = ReadBE32(input, 96);
            if ((header.WriteVersion != 1 && header.WriteVersion != 2) ||
                (header.ReadVersion != 1 && header.ReadVersion != 2) ||
                header.SchemaFormat < 1 || header.SchemaFormat > 4 ||
                header.TextEncoding < 1 || header.TextEncoding > 3)
            {
                return Fail(error, "invalid header field");
            }
            if (header.ReservedSpace >= header.PageSize)
            {
                return Fail(error, "reserved space too large");
            }
            output = header;
            return true;
        }

        /// <summary>写出 SQLite 头 100 字节；非法字段返回空串。</summary>
        [[nodiscard]] static String Write(const SqliteHeader& header)
        {
            if (header.PageSize < 512 || header.PageSize > 65536 ||
                (header.PageSize & (header.PageSize - 1)) != 0 ||
                (header.WriteVersion != 1 && header.WriteVersion != 2) ||
                (header.ReadVersion != 1 && header.ReadVersion != 2) ||
                header.SchemaFormat < 1 || header.SchemaFormat > 4 ||
                header.TextEncoding < 1 || header.TextEncoding > 3 ||
                header.ReservedSpace >= header.PageSize)
            {
                return String();
            }
            String output;
            output.Append(String("SQLite format 3\0", 16));
            AppendBE16(static_cast<UInt16>(header.PageSize == 65536 ? 1 : header.PageSize),
                       output);
            output.PushBack(static_cast<char>(header.WriteVersion));
            output.PushBack(static_cast<char>(header.ReadVersion));
            output.PushBack(static_cast<char>(header.ReservedSpace));
            output.PushBack(static_cast<char>(64));
            output.PushBack(static_cast<char>(32));
            output.PushBack(static_cast<char>(32));
            AppendBE32(header.ChangeCounter, output);
            AppendBE32(header.PageCount, output);
            AppendBE32(header.FirstFreelistPage, output);
            AppendBE32(header.FreelistPageCount, output);
            AppendBE32(header.SchemaCookie, output);
            AppendBE32(header.SchemaFormat, output);
            AppendBE32(header.DefaultCacheSize, output);
            AppendBE32(header.LargestRootPage, output);
            AppendBE32(header.TextEncoding, output);
            AppendBE32(header.UserVersion, output);
            AppendBE32(header.IncrementalVacuum, output);
            AppendBE32(header.ApplicationId, output);
            output.Append(String(20, '\0'));
            AppendBE32(header.VersionValidFor, output);
            AppendBE32(header.SqliteVersionNumber, output);
            return output;
        }

        /// <summary>解码一个 SQLite varint（1–9 字节大端）；失败不改 offset。</summary>
        [[nodiscard]] static bool ReadVarint(StringView input, SizeType& offset,
                                             UInt64& value)
        {
            UInt64 result = 0;
            SizeType pos = offset;
            for (SizeType i = 0; i < 8; ++i)
            {
                if (pos >= input.Length()) { return false; }
                const UInt8 byte = static_cast<UInt8>(input[pos++]);
                result = (result << 7) | static_cast<UInt64>(byte & 0x7Fu);
                if ((byte & 0x80u) == 0)
                {
                    offset = pos;
                    value = result;
                    return true;
                }
            }
            if (pos >= input.Length()) { return false; }
            result = (result << 8) | static_cast<UInt64>(static_cast<UInt8>(input[pos++]));
            offset = pos;
            value = result;
            return true;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static UInt16 ReadBE16(StringView input, SizeType offset)
        {
            return static_cast<UInt16>(
                (static_cast<UInt16>(static_cast<unsigned char>(input[offset])) << 8) |
                static_cast<unsigned char>(input[offset + 1]));
        }

        [[nodiscard]] static UInt32 ReadBE32(StringView input, SizeType offset)
        {
            return (static_cast<UInt32>(static_cast<unsigned char>(input[offset])) << 24) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 1])) << 16) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 2])) << 8) |
                   static_cast<UInt32>(static_cast<unsigned char>(input[offset + 3]));
        }

        static void AppendBE16(UInt16 value, String& output)
        {
            output.PushBack(static_cast<char>((value >> 8) & 0xFFu));
            output.PushBack(static_cast<char>(value & 0xFFu));
        }

        static void AppendBE32(UInt32 value, String& output)
        {
            for (SizeType shift = 24; ; shift -= 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
                if (shift == 0) { break; }
            }
        }
    };
}  // namespace ASL::Formats
