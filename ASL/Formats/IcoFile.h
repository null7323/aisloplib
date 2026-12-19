#pragma once

// ============================================================================
//  ASL/Formats/IcoFile.h
//  Windows ICO / CUR 图标容器读写
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>图标目录项。</summary>
    struct IcoEntry
    {
        /// <summary>宽度（0 表示 256）。</summary>
        UInt8 Width = 0;
        /// <summary>高度（0 表示 256）。</summary>
        UInt8 Height = 0;
        /// <summary>调色板颜色数（0 表示真彩）。</summary>
        UInt8 ColorCount = 0;
        /// <summary>保留字段。</summary>
        UInt8 Reserved = 0;
        /// <summary>ICO 为颜色平面数，CUR 为热点 X。</summary>
        UInt16 Planes = 1;
        /// <summary>ICO 为每像素位数，CUR 为热点 Y。</summary>
        UInt16 BitCount = 32;
        /// <summary>图像负载（PNG 或 DIB 字节）。</summary>
        String Data;
    };

    /// <summary>ICO/CUR 文档。</summary>
    struct IcoDocument
    {
        /// <summary>容器类型（1=ICO，2=CUR）。</summary>
        UInt16 Type = 1;
        /// <summary>图标项列表。</summary>
        Collections::List<IcoEntry> Entries;
    };

    /// <summary>ICO / CUR 编解码器。</summary>
    class IcoFile final
    {
    public:
        /// <summary>解析 ICO/CUR 字节序列；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, IcoDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 6) { return Fail(error, "truncated icon header"); }
            const UInt16 reserved = ReadLE16(input, 0);
            const UInt16 type = ReadLE16(input, 2);
            const UInt16 count = ReadLE16(input, 4);
            if (reserved != 0 || (type != 1 && type != 2) || count == 0)
            {
                return Fail(error, "invalid icon header");
            }
            if (input.Length() < 6 + static_cast<SizeType>(count) * 16)
            {
                return Fail(error, "truncated directory");
            }
            IcoDocument document;
            document.Type = type;
            for (UInt16 i = 0; i < count; ++i)
            {
                const SizeType off = 6 + static_cast<SizeType>(i) * 16;
                IcoEntry entry;
                entry.Width = static_cast<UInt8>(input[off]);
                entry.Height = static_cast<UInt8>(input[off + 1]);
                entry.ColorCount = static_cast<UInt8>(input[off + 2]);
                entry.Reserved = static_cast<UInt8>(input[off + 3]);
                entry.Planes = ReadLE16(input, off + 4);
                entry.BitCount = ReadLE16(input, off + 6);
                const UInt32 size = ReadLE32(input, off + 8);
                const UInt32 offset = ReadLE32(input, off + 12);
                if (size == 0 || offset > input.Length() ||
                    size > input.Length() - offset)
                {
                    return Fail(error, "icon payload out of bounds");
                }
                entry.Data = String(input.SubView(offset, size));
                document.Entries.PushBack(std::move(entry));
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 ICO/CUR 字节序列；非法文档返回空串。</summary>
        [[nodiscard]] static String Write(const IcoDocument& document)
        {
            if ((document.Type != 1 && document.Type != 2) ||
                document.Entries.IsEmpty() || document.Entries.Count() > 65535)
            {
                return String();
            }
            String output;
            AppendLE16(0, output);
            AppendLE16(document.Type, output);
            AppendLE16(static_cast<UInt16>(document.Entries.Count()), output);
            UInt32 offset = static_cast<UInt32>(6 + document.Entries.Count() * 16);
            String payload;
            for (SizeType i = 0; i < document.Entries.Count(); ++i)
            {
                const IcoEntry& entry = document.Entries[i];
                if (entry.Reserved != 0 || entry.Data.IsEmpty()) { return String(); }
                output.PushBack(static_cast<char>(entry.Width));
                output.PushBack(static_cast<char>(entry.Height));
                output.PushBack(static_cast<char>(entry.ColorCount));
                output.PushBack(static_cast<char>(entry.Reserved));
                AppendLE16(entry.Planes, output);
                AppendLE16(entry.BitCount, output);
                AppendLE32(static_cast<UInt32>(entry.Data.Length()), output);
                AppendLE32(offset, output);
                payload.Append(entry.Data);
                offset += static_cast<UInt32>(entry.Data.Length());
            }
            output.Append(payload);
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
    };
}  // namespace ASL::Formats
