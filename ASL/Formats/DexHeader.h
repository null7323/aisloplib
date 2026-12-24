#pragma once

// ============================================================================
//  ASL/Formats/DexHeader.h
//  Android DEX 文件头（112 字节）、字符串表与 ULEB128 读写
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>DEX 文件头与字符串表。</summary>
    struct DexHeader
    {
        /// <summary>格式版本（如 "035"）。</summary>
        String Version = String("035");
        /// <summary>文件校验和（Adler-32，覆盖 checksum 之后的数据）。</summary>
        UInt32 Checksum = 0;
        /// <summary>SHA-1 签名（20 字节）。</summary>
        String Signature;
        /// <summary>文件总大小。</summary>
        UInt32 FileSize = 0;
        /// <summary>头大小（固定 0x70）。</summary>
        UInt32 HeaderSize = 0x70;
        /// <summary>字节序标记（0x12345678）。</summary>
        UInt32 EndianTag = 0x12345678;
        /// <summary>映射表偏移。</summary>
        UInt32 MapOffset = 0;
        /// <summary>字符串 ID 数。</summary>
        UInt32 StringIdsSize = 0;
        /// <summary>字符串 ID 表偏移。</summary>
        UInt32 StringIdsOffset = 0;
        /// <summary>类型 ID 数。</summary>
        UInt32 TypeIdsSize = 0;
        /// <summary>类型 ID 表偏移。</summary>
        UInt32 TypeIdsOffset = 0;
        /// <summary>原型 ID 数。</summary>
        UInt32 ProtoIdsSize = 0;
        /// <summary>原型 ID 表偏移。</summary>
        UInt32 ProtoIdsOffset = 0;
        /// <summary>字段 ID 数。</summary>
        UInt32 FieldIdsSize = 0;
        /// <summary>字段 ID 表偏移。</summary>
        UInt32 FieldIdsOffset = 0;
        /// <summary>方法 ID 数。</summary>
        UInt32 MethodIdsSize = 0;
        /// <summary>方法 ID 表偏移。</summary>
        UInt32 MethodIdsOffset = 0;
        /// <summary>类定义数。</summary>
        UInt32 ClassDefsSize = 0;
        /// <summary>类定义表偏移。</summary>
        UInt32 ClassDefsOffset = 0;
        /// <summary>数据区大小。</summary>
        UInt32 DataSize = 0;
        /// <summary>数据区偏移。</summary>
        UInt32 DataOffset = 0;
        /// <summary>字符串表（按 string_ids 顺序）。</summary>
        Collections::List<String> Strings;
    };

    /// <summary>DEX 头部编解码器。</summary>
    class DexHeaderCodec final
    {
    public:
        /// <summary>计算 Adler-32 校验和。</summary>
        [[nodiscard]] static UInt32 Adler32(StringView data)
        {
            UInt32 a = 1;
            UInt32 b = 0;
            const SizeType dataLength = data.Length();
            for (SizeType i = 0; i < dataLength; ++i)
            {
                a = (a + static_cast<unsigned char>(data[i])) % 65521u;
                b = (b + a) % 65521u;
            }
            return (b << 16) | a;
        }

        /// <summary>解析 DEX 头部与字符串表；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, DexHeader& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 0x70) { return Fail(error, "truncated DEX header"); }
            if (!input.StartsWith(StringView("dex\n")) || input[7] != '\0')
            {
                return Fail(error, "invalid DEX magic");
            }
            DexHeader header;
            header.Version = String(input.SubView(4, 3));
            for (SizeType i = 0; i < 3; ++i)
            {
                if (header.Version[i] < '0' || header.Version[i] > '9')
                {
                    return Fail(error, "invalid DEX version");
                }
            }
            header.Checksum = ReadLE32(input, 8);
            header.Signature = String(input.SubView(12, 20));
            header.FileSize = ReadLE32(input, 32);
            header.HeaderSize = ReadLE32(input, 36);
            header.EndianTag = ReadLE32(input, 40);
            header.MapOffset = ReadLE32(input, 52);
            header.StringIdsSize = ReadLE32(input, 56);
            header.StringIdsOffset = ReadLE32(input, 60);
            header.TypeIdsSize = ReadLE32(input, 64);
            header.TypeIdsOffset = ReadLE32(input, 68);
            header.ProtoIdsSize = ReadLE32(input, 72);
            header.ProtoIdsOffset = ReadLE32(input, 76);
            header.FieldIdsSize = ReadLE32(input, 80);
            header.FieldIdsOffset = ReadLE32(input, 84);
            header.MethodIdsSize = ReadLE32(input, 88);
            header.MethodIdsOffset = ReadLE32(input, 92);
            header.ClassDefsSize = ReadLE32(input, 96);
            header.ClassDefsOffset = ReadLE32(input, 100);
            header.DataSize = ReadLE32(input, 104);
            header.DataOffset = ReadLE32(input, 108);
            if (header.FileSize != input.Length() || header.HeaderSize != 0x70 ||
                header.EndianTag != 0x12345678u)
            {
                return Fail(error, "invalid DEX header fields");
            }
            const UInt64 tableEnd = static_cast<UInt64>(header.StringIdsOffset) +
                                    static_cast<UInt64>(header.StringIdsSize) * 4;
            if (tableEnd > input.Length())
            {
                return Fail(error, "string ids out of bounds");
            }
            for (UInt32 i = 0; i < header.StringIdsSize; ++i)
            {
                const UInt32 dataOffset = ReadLE32(input, header.StringIdsOffset + i * 4);
                if (dataOffset >= input.Length())
                {
                    return Fail(error, "string data out of bounds");
                }
                SizeType pos = dataOffset;
                UInt64 length = 0;
                if (!ReadUleb128(input, pos, length))
                {
                    return Fail(error, "invalid string length");
                }
                if (length > input.Length() - pos)
                {
                    return Fail(error, "string overflow");
                }
                header.Strings.PushBack(String(input.SubView(pos, static_cast<SizeType>(length))));
            }
            output = std::move(header);
            return true;
        }

        /// <summary>写出 DEX 字节序列（64 字节对齐字符串区）；非法文档返回空串。</summary>
        [[nodiscard]] static String Write(const DexHeader& header)
        {
            if (header.Version.Length() != 3 || header.Signature.Length() != 20 ||
                header.Strings.Count() > 65535)
            {
                return String();
            }
            const UInt32 stringIdsOffset = 0x70;
            UInt32 stringDataOffset = stringIdsOffset +
                static_cast<UInt32>(header.Strings.Count() * 4);
            String data;
            String offsets;
            for (SizeType i = 0; i < header.Strings.Count(); ++i)
            {
                while ((stringDataOffset + data.Length()) % 4 != 0) { data.PushBack('\0'); }
                AppendLE32(stringDataOffset + static_cast<UInt32>(data.Length()), offsets);
                const String& text = header.Strings[i];
                String encoded;
                AppendUleb128(static_cast<UInt64>(text.Length()), encoded);
                data.Append(encoded);
                data.Append(text);
                data.PushBack('\0');
            }
            const UInt32 fileSize = stringDataOffset + static_cast<UInt32>(data.Length());
            String output;
            output.Append(String("dex\n"));
            output.Append(header.Version);
            output.PushBack('\0');
            AppendLE32(header.Checksum, output);
            output.Append(header.Signature);
            AppendLE32(fileSize, output);
            AppendLE32(0x70, output);
            AppendLE32(0x12345678u, output);
            AppendLE32(0, output);
            AppendLE32(0, output);
            AppendLE32(0, output);
            AppendLE32(static_cast<UInt32>(header.Strings.Count()), output);
            AppendLE32(header.Strings.IsEmpty() ? 0 : stringIdsOffset, output);
            AppendLE32(header.TypeIdsSize, output);
            AppendLE32(header.TypeIdsOffset, output);
            AppendLE32(header.ProtoIdsSize, output);
            AppendLE32(header.ProtoIdsOffset, output);
            AppendLE32(header.FieldIdsSize, output);
            AppendLE32(header.FieldIdsOffset, output);
            AppendLE32(header.MethodIdsSize, output);
            AppendLE32(header.MethodIdsOffset, output);
            AppendLE32(header.ClassDefsSize, output);
            AppendLE32(header.ClassDefsOffset, output);
            AppendLE32(static_cast<UInt32>(data.Length()), output);
            AppendLE32(static_cast<UInt32>(stringDataOffset), output);
            output.Append(offsets);
            output.Append(data);
            return output;
        }

        /// <summary>读取无符号 LEB128（最多 5 字节）；失败不改 offset。</summary>
        [[nodiscard]] static bool ReadUleb128(StringView input, SizeType& offset,
                                              UInt64& value)
        {
            UInt64 result = 0;
            SizeType pos = offset;
            for (SizeType i = 0; i < 5; ++i)
            {
                if (pos >= input.Length()) { return false; }
                const UInt8 byte = static_cast<UInt8>(input[pos++]);
                result |= static_cast<UInt64>(byte & 0x7Fu) << (i * 7);
                if ((byte & 0x80u) == 0)
                {
                    offset = pos;
                    value = result;
                    return true;
                }
            }
            return false;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        static void AppendUleb128(UInt64 value, String& output)
        {
            do
            {
                UInt8 byte = static_cast<UInt8>(value & 0x7Fu);
                value >>= 7;
                if (value != 0) { byte |= 0x80u; }
                output.PushBack(static_cast<char>(byte));
            } while (value != 0);
        }

        [[nodiscard]] static UInt32 ReadLE32(StringView input, SizeType offset)
        {
            return static_cast<UInt32>(static_cast<unsigned char>(input[offset])) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 1])) << 8) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 2])) << 16) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 3])) << 24);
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
