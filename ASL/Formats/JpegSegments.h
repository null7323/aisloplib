#pragma once

// ============================================================================
//  ASL/Formats/JpegSegments.h
//  JPEG 标记段容器读写（SOI/SOF/DHT/DQT/APPn/SOS/EOI）
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>JPEG 标记段。</summary>
    struct JpegSegment
    {
        /// <summary>标记码（不含 0xFF 前缀，如 0xE0=APP0，0xDB=DQT，0xDA=SOS）。</summary>
        UInt8 Marker = 0;
        /// <summary>段负载（不含长度字段；SOS 为头部负载）。</summary>
        String Payload;
    };

    /// <summary>JPEG 文档。</summary>
    struct JpegDocument
    {
        /// <summary>段列表（按文件顺序）。</summary>
        Collections::List<JpegSegment> Segments;
        /// <summary>SOS 之后的熵编码扫描数据（含填充与重启标记）。</summary>
        String ScanData;
    };

    /// <summary>JPEG 标记段编解码器。</summary>
    class JpegSegments final
    {
    public:
        /// <summary>解析 JPEG 字节序列；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, JpegDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 4 || static_cast<UInt8>(input[0]) != 0xFF ||
                static_cast<UInt8>(input[1]) != 0xD8)
            {
                return Fail(error, "missing SOI marker");
            }
            JpegDocument document;
            SizeType pos = 2;
            bool sawScan = false;
            bool sawEnd = false;
            const SizeType inputLength = input.Length();
            while (pos < inputLength)
            {
                if (static_cast<UInt8>(input[pos]) != 0xFF)
                {
                    return Fail(error, "expected marker");
                }
                while (pos < input.Length() && static_cast<UInt8>(input[pos]) == 0xFF) { ++pos; }
                if (pos >= input.Length()) { return Fail(error, "truncated marker"); }
                const UInt8 marker = static_cast<UInt8>(input[pos++]);
                if (marker == 0xD9)
                {
                    sawEnd = true;
                    if (pos != input.Length()) { return Fail(error, "trailing bytes after EOI"); }
                    break;
                }
                if (marker == 0xD8) { return Fail(error, "unexpected SOI"); }
                JpegSegment segment;
                segment.Marker = marker;
                if ((marker >= 0xD0 && marker <= 0xD7) || marker == 0x01)
                {
                    document.Segments.PushBack(std::move(segment));
                    continue;
                }
                if (pos + 2 > input.Length()) { return Fail(error, "truncated segment length"); }
                const UInt16 length = ReadBE16(input, pos);
                pos += 2;
                if (length < 2 || length - 2 > input.Length() - pos)
                {
                    return Fail(error, "invalid segment length");
                }
                segment.Payload = String(input.SubView(pos, length - 2));
                pos += length - 2;
                const bool isScan = marker == 0xDA;
                document.Segments.PushBack(std::move(segment));
                if (isScan)
                {
                    const SizeType start = pos;
                    while (pos < input.Length())
                    {
                        if (static_cast<UInt8>(input[pos]) != 0xFF) { ++pos; continue; }
                        if (pos + 1 >= input.Length()) { return Fail(error, "truncated scan"); }
                        const UInt8 next = static_cast<UInt8>(input[pos + 1]);
                        if (next == 0x00 || (next >= 0xD0 && next <= 0xD7))
                        {
                            pos += 2;
                            continue;
                        }
                        break;
                    }
                    document.ScanData = String(input.SubView(start, pos - start));
                    sawScan = true;
                }
            }
            if (!sawEnd) { return Fail(error, "missing EOI"); }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 JPEG 字节序列；非法文档返回空串。</summary>
        [[nodiscard]] static String Write(const JpegDocument& document)
        {
            if (document.Segments.IsEmpty()) { return String(); }
            String output;
            output.PushBack(static_cast<char>(0xFF));
            output.PushBack(static_cast<char>(0xD8));
            for (SizeType i = 0; i < document.Segments.Count(); ++i)
            {
                const JpegSegment& segment = document.Segments[i];
                if (segment.Marker == 0xD8 || segment.Marker == 0xD9 ||
                    segment.Marker == 0x00 || segment.Marker == 0xFF)
                {
                    return String();
                }
                output.PushBack(static_cast<char>(0xFF));
                output.PushBack(static_cast<char>(segment.Marker));
                if ((segment.Marker >= 0xD0 && segment.Marker <= 0xD7) ||
                    segment.Marker == 0x01)
                {
                    if (!segment.Payload.IsEmpty()) { return String(); }
                    continue;
                }
                if (segment.Payload.Length() + 2 > 0xFFFFu) { return String(); }
                AppendBE16(static_cast<UInt16>(segment.Payload.Length() + 2), output);
                output.Append(segment.Payload);
                if (segment.Marker == 0xDA)
                {
                    output.Append(document.ScanData);
                }
            }
            output.PushBack(static_cast<char>(0xFF));
            output.PushBack(static_cast<char>(0xD9));
            return output;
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

        static void AppendBE16(UInt16 value, String& output)
        {
            output.PushBack(static_cast<char>((value >> 8) & 0xFFu));
            output.PushBack(static_cast<char>(value & 0xFFu));
        }
    };
}  // namespace ASL::Formats
