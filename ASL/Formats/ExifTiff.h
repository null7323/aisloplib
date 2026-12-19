#pragma once

// ============================================================================
//  ASL/Formats/ExifTiff.h
//  TIFF / EXIF IFD 结构读写（II/MM 字节序、常见字段类型）
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>TIFF 标签项。</summary>
    struct TiffEntry
    {
        /// <summary>标签编号（如 0x010F=Make，0x0110=Model，0x0112=Orientation）。</summary>
        UInt16 Tag = 0;
        /// <summary>数据类型（1=BYTE，2=ASCII，3=SHORT，4=LONG，5=RATIONAL，7=UNDEFINED）。</summary>
        UInt16 Type = 0;
        /// <summary>元素个数。</summary>
        UInt32 Count = 0;
        /// <summary>ASCII 文本（仅 Type=2 使用，不含结尾 NUL）。</summary>
        String Ascii;
        /// <summary>原始值字节（文件字节序，非 ASCII 类型使用）。</summary>
        String Raw;
    };

    /// <summary>TIFF/EXIF 文档。</summary>
    struct TiffDocument
    {
        /// <summary>是否为大端字节序（MM）；否则为小端（II）。</summary>
        bool BigEndian = false;
        /// <summary>IFD0 条目列表。</summary>
        Collections::List<TiffEntry> Entries;
    };

    /// <summary>TIFF / EXIF 编解码器。</summary>
    class ExifTiff final
    {
    public:
        /// <summary>解析 TIFF/EXIF 字节序列；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, TiffDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 8) { return Fail(error, "truncated TIFF header"); }
            const bool little = input.StartsWith(StringView("II"));
            const bool big = input.StartsWith(StringView("MM"));
            if (!little && !big) { return Fail(error, "invalid byte order"); }
            const bool bigEndian = big;
            if (Read16(input, 2, bigEndian) != 42)
            {
                return Fail(error, "invalid TIFF magic");
            }
            const UInt32 ifdOffset = Read32(input, 4, bigEndian);
            if (ifdOffset < 8 || ifdOffset + 2 > input.Length())
            {
                return Fail(error, "invalid IFD offset");
            }
            const UInt16 count = Read16(input, ifdOffset, bigEndian);
            if (static_cast<UInt64>(ifdOffset) + 2 + static_cast<UInt64>(count) * 12 + 4 >
                input.Length())
            {
                return Fail(error, "truncated IFD");
            }
            TiffDocument document;
            document.BigEndian = bigEndian;
            for (UInt16 i = 0; i < count; ++i)
            {
                const SizeType at = static_cast<SizeType>(ifdOffset) + 2 +
                                    static_cast<SizeType>(i) * 12;
                TiffEntry entry;
                entry.Tag = Read16(input, at, bigEndian);
                entry.Type = Read16(input, at + 2, bigEndian);
                entry.Count = Read32(input, at + 4, bigEndian);
                const SizeType unit = TypeSize(entry.Type);
                if (unit == 0) { return Fail(error, "unsupported field type"); }
                const UInt64 total = static_cast<UInt64>(unit) * entry.Count;
                StringView raw;
                if (total <= 4)
                {
                    raw = input.SubView(at + 8, static_cast<SizeType>(total));
                }
                else
                {
                    const UInt32 offset = Read32(input, at + 8, bigEndian);
                    if (offset > input.Length() || total > input.Length() - offset)
                    {
                        return Fail(error, "field data out of bounds");
                    }
                    raw = input.SubView(offset, static_cast<SizeType>(total));
                }
                if (entry.Type == 2)
                {
                    SizeType length = raw.Length();
                    while (length > 0 && raw[length - 1] == '\0') { --length; }
                    entry.Ascii = String(raw.SubView(0, length));
                }
                else
                {
                    entry.Raw = String(raw);
                }
                document.Entries.PushBack(std::move(entry));
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 TIFF/EXIF 字节序列；非法文档返回空串。</summary>
        [[nodiscard]] static String Write(const TiffDocument& document)
        {
            if (document.Entries.Count() > 65535) { return String(); }
            const bool bigEndian = document.BigEndian;
            String payload;
            UInt32 payloadOffset = static_cast<UInt32>(8 + 2 + document.Entries.Count() * 12 + 4);
            String entries;
            for (SizeType i = 0; i < document.Entries.Count(); ++i)
            {
                const TiffEntry& entry = document.Entries[i];
                const SizeType unit = TypeSize(entry.Type);
                if (unit == 0 || entry.Count == 0) { return String(); }
                const UInt64 total = static_cast<UInt64>(unit) * entry.Count;
                if (total > 0xFFFFFFFFULL) { return String(); }
                Append16(entry.Tag, bigEndian, entries);
                Append16(entry.Type, bigEndian, entries);
                Append32(entry.Count, bigEndian, entries);
                String data;
                if (entry.Type == 2)
                {
                    data = entry.Ascii;
                    data.PushBack('\0');
                    if (data.Length() != entry.Count) { return String(); }
                }
                else
                {
                    if (entry.Raw.Length() != static_cast<SizeType>(total)) { return String(); }
                    data = entry.Raw;
                }
                if (total <= 4)
                {
                    entries.Append(data);
                    for (SizeType k = data.Length(); k < 4; ++k) { entries.PushBack('\0'); }
                }
                else
                {
                    Append32(payloadOffset, bigEndian, entries);
                    payload.Append(data);
                    if (payload.Length() % 2 != 0) { payload.PushBack('\0'); }
                    payloadOffset = static_cast<UInt32>(8 + 2 +
                        document.Entries.Count() * 12 + 4 + payload.Length());
                }
            }
            String output;
            output.Append(String(bigEndian ? "MM" : "II"));
            Append16(42, bigEndian, output);
            Append32(8, bigEndian, output);
            Append16(static_cast<UInt16>(document.Entries.Count()), bigEndian, output);
            output.Append(entries);
            Append32(0, bigEndian, output);
            output.Append(payload);
            return output;
        }

        /// <summary>读取整型标签的第 index 个无符号值（BYTE/SHORT/LONG）。</summary>
        [[nodiscard]] static bool GetUnsigned(const TiffDocument& document,
                                              const TiffEntry& entry,
                                              SizeType index, UInt32& value)
        {
            if (index >= entry.Count) { return false; }
            const SizeType unit = TypeSize(entry.Type);
            const SizeType offset = index * unit;
            if (offset + unit > entry.Raw.Length()) { return false; }
            if (entry.Type == 1 || entry.Type == 7)
            {
                value = static_cast<unsigned char>(entry.Raw[offset]);
                return true;
            }
            if (entry.Type == 3)
            {
                value = Read16(entry.Raw, offset, document.BigEndian);
                return true;
            }
            if (entry.Type == 4)
            {
                value = Read32(entry.Raw, offset, document.BigEndian);
                return true;
            }
            return false;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static SizeType TypeSize(UInt16 type)
        {
            switch (type)
            {
            case 1: case 2: case 6: case 7: return 1;
            case 3: case 8: return 2;
            case 4: case 9: case 11: return 4;
            case 5: case 10: case 12: return 8;
            default: return 0;
            }
        }

        [[nodiscard]] static UInt16 Read16(StringView input, SizeType offset, bool bigEndian)
        {
            const UInt16 a = static_cast<unsigned char>(input[offset]);
            const UInt16 b = static_cast<unsigned char>(input[offset + 1]);
            return bigEndian ? static_cast<UInt16>((a << 8) | b)
                             : static_cast<UInt16>((b << 8) | a);
        }

        [[nodiscard]] static UInt32 Read32(StringView input, SizeType offset, bool bigEndian)
        {
            const UInt32 a = static_cast<unsigned char>(input[offset]);
            const UInt32 b = static_cast<unsigned char>(input[offset + 1]);
            const UInt32 c = static_cast<unsigned char>(input[offset + 2]);
            const UInt32 d = static_cast<unsigned char>(input[offset + 3]);
            return bigEndian ? ((a << 24) | (b << 16) | (c << 8) | d)
                             : ((d << 24) | (c << 16) | (b << 8) | a);
        }

        static void Append16(UInt16 value, bool bigEndian, String& output)
        {
            if (bigEndian)
            {
                output.PushBack(static_cast<char>((value >> 8) & 0xFFu));
                output.PushBack(static_cast<char>(value & 0xFFu));
            }
            else
            {
                output.PushBack(static_cast<char>(value & 0xFFu));
                output.PushBack(static_cast<char>((value >> 8) & 0xFFu));
            }
        }

        static void Append32(UInt32 value, bool bigEndian, String& output)
        {
            if (bigEndian)
            {
                for (SizeType shift = 24; ; shift -= 8)
                {
                    output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
                    if (shift == 0) { break; }
                }
            }
            else
            {
                for (SizeType shift = 0; shift < 32; shift += 8)
                {
                    output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
                }
            }
        }
    };
}  // namespace ASL::Formats
