#pragma once

// ============================================================================
//  ASL/Formats/Shapefile.h
//  ESRI Shapefile（.shp）读写：100 字节头 + Point / PolyLine / Polygon 记录
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <cstring>

namespace ASL::Formats
{
    /// <summary>Shapefile 二维点。</summary>
    struct ShpPoint
    {
        /// <summary>X 坐标。</summary>
        double X = 0.0;
        /// <summary>Y 坐标。</summary>
        double Y = 0.0;
    };

    /// <summary>Shapefile 记录。</summary>
    struct ShpRecord
    {
        /// <summary>记录号（从 1 开始）。</summary>
        UInt32 Number = 1;
        /// <summary>几何类型（1=Point，3=PolyLine，5=Polygon）。</summary>
        UInt32 ShapeType = 1;
        /// <summary>点记录坐标（PolyLine/Polygon 使用 Points）。</summary>
        ShpPoint Point;
        /// <summary>PolyLine/Polygon 的顶点序列。</summary>
        Collections::List<ShpPoint> Points;
        /// <summary>PolyLine/Polygon 的分段计数。</summary>
        UInt32 PartCount = 1;
        /// <summary>PolyLine/Polygon 各分段起始点索引。</summary>
        Collections::List<UInt32> Parts;
    };

    /// <summary>Shapefile 文档。</summary>
    struct ShpDocument
    {
        /// <summary>文件级几何类型。</summary>
        UInt32 ShapeType = 1;
        /// <summary>外接矩形（xmin、ymin、xmax、ymax）。</summary>
        double Bounds[4] = {0.0, 0.0, 0.0, 0.0};
        /// <summary>记录列表。</summary>
        Collections::List<ShpRecord> Records;
    };

    /// <summary>ESRI Shapefile 编解码器。</summary>
    class Shapefile final
    {
    public:
        /// <summary>解析 .shp 字节序列；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, ShpDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 100) { return Fail(error, "truncated SHP header"); }
            if (ReadBE32(input, 0) != 9994) { return Fail(error, "invalid SHP file code"); }
            const UInt32 fileWords = ReadBE32(input, 24);
            if (static_cast<UInt64>(fileWords) * 2 != input.Length())
            {
                return Fail(error, "file length mismatch");
            }
            if (ReadLE32(input, 28) != 1000) { return Fail(error, "invalid SHP version"); }
            ShpDocument document;
            document.ShapeType = ReadLE32(input, 32);
            if (document.ShapeType != 1 && document.ShapeType != 3 &&
                document.ShapeType != 5)
            {
                return Fail(error, "unsupported shape type");
            }
            for (int i = 0; i < 4; ++i)
            {
                document.Bounds[i] = ReadLEDouble(input, 36 + i * 8);
            }
            SizeType pos = 100;
            const SizeType inputLength = input.Length();
            while (pos < inputLength)
            {
                if (pos + 8 > input.Length()) { return Fail(error, "truncated record header"); }
                const UInt32 number = ReadBE32(input, pos);
                const UInt32 contentWords = ReadBE32(input, pos + 4);
                pos += 8;
                const SizeType contentSize = static_cast<SizeType>(contentWords) * 2;
                if (contentSize < 4 || contentSize > input.Length() - pos)
                {
                    return Fail(error, "record overflow");
                }
                const StringView content = input.SubView(pos, contentSize);
                pos += contentSize;
                ShpRecord record;
                record.Number = number;
                record.ShapeType = ReadLE32(content, 0);
                if (record.ShapeType != document.ShapeType)
                {
                    return Fail(error, "record type mismatch");
                }
                if (record.ShapeType == 1)
                {
                    if (content.Length() != 20) { return Fail(error, "invalid point record"); }
                    record.Point.X = ReadLEDouble(content, 4);
                    record.Point.Y = ReadLEDouble(content, 12);
                }
                else
                {
                    if (content.Length() < 44) { return Fail(error, "truncated poly record"); }
                    const UInt32 parts = ReadLE32(content, 36);
                    const UInt32 points = ReadLE32(content, 40);
                    if (parts == 0 || points == 0) { return Fail(error, "empty poly record"); }
                    const UInt64 need = 44ULL + parts * 4ULL + points * 16ULL;
                    if (need != content.Length()) { return Fail(error, "poly record length mismatch"); }
                    record.PartCount = parts;
                    for (UInt32 i = 0; i < parts; ++i)
                    {
                        record.Parts.PushBack(ReadLE32(content, 44 + i * 4));
                    }
                    for (UInt32 i = 0; i < points; ++i)
                    {
                        ShpPoint point;
                        const SizeType at = 44 + parts * 4 + i * 16;
                        point.X = ReadLEDouble(content, at);
                        point.Y = ReadLEDouble(content, at + 8);
                        record.Points.PushBack(point);
                    }
                }
                document.Records.PushBack(std::move(record));
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 .shp 字节序列；非法文档返回空串。</summary>
        [[nodiscard]] static String Write(const ShpDocument& document)
        {
            if (document.ShapeType != 1 && document.ShapeType != 3 &&
                document.ShapeType != 5)
            {
                return String();
            }
            String records;
            double bounds[4] = {0.0, 0.0, 0.0, 0.0};
            bool hasBounds = false;
            for (SizeType i = 0; i < document.Records.Count(); ++i)
            {
                const ShpRecord& record = document.Records[i];
                if (record.ShapeType != document.ShapeType) { return String(); }
                String content;
                AppendLE32(record.ShapeType, content);
                auto expand = [&](double x, double y)
                {
                    if (!hasBounds)
                    {
                        bounds[0] = bounds[2] = x;
                        bounds[1] = bounds[3] = y;
                        hasBounds = true;
                        return;
                    }
                    if (x < bounds[0]) { bounds[0] = x; }
                    if (y < bounds[1]) { bounds[1] = y; }
                    if (x > bounds[2]) { bounds[2] = x; }
                    if (y > bounds[3]) { bounds[3] = y; }
                };
                if (record.ShapeType == 1)
                {
                    AppendLEDouble(record.Point.X, content);
                    AppendLEDouble(record.Point.Y, content);
                    expand(record.Point.X, record.Point.Y);
                }
                else
                {
                    if (record.Points.IsEmpty() || record.PartCount == 0 ||
                        record.PartCount > record.Points.Count())
                    {
                        return String();
                    }
                    double xmin = record.Points[0].X, xmax = record.Points[0].X;
                    double ymin = record.Points[0].Y, ymax = record.Points[0].Y;
                    for (SizeType k = 0; k < record.Points.Count(); ++k)
                    {
                        const ShpPoint& p = record.Points[k];
                        if (p.X < xmin) { xmin = p.X; }
                        if (p.Y < ymin) { ymin = p.Y; }
                        if (p.X > xmax) { xmax = p.X; }
                        if (p.Y > ymax) { ymax = p.Y; }
                        expand(p.X, p.Y);
                    }
                    AppendLEDouble(xmin, content);
                    AppendLEDouble(ymin, content);
                    AppendLEDouble(xmax, content);
                    AppendLEDouble(ymax, content);
                    AppendLE32(record.PartCount, content);
                    AppendLE32(static_cast<UInt32>(record.Points.Count()), content);
                    const bool hasParts = record.Parts.Count() == record.PartCount;
                    for (UInt32 part = 0; part < record.PartCount; ++part)
                    {
                        const UInt32 index = hasParts
                            ? record.Parts[part]
                            : (part == 0 ? 0u : static_cast<UInt32>(record.Points.Count() / record.PartCount) * part);
                        AppendLE32(index, content);
                    }
                    for (SizeType k = 0; k < record.Points.Count(); ++k)
                    {
                        AppendLEDouble(record.Points[k].X, content);
                        AppendLEDouble(record.Points[k].Y, content);
                    }
                }
                AppendBE32(record.Number, records);
                AppendBE32(static_cast<UInt32>(content.Length() / 2), records);
                records.Append(content);
            }
            const SizeType totalBytes = 100 + records.Length();
            if (totalBytes % 2 != 0 || totalBytes > 0xFFFFFFFEu) { return String(); }
            String output;
            output.Append(String(100, '\0'));
            WriteBE32(9994, output, 0);
            WriteBE32(static_cast<UInt32>(totalBytes / 2), output, 24);
            WriteLE32(1000, output, 28);
            WriteLE32(document.ShapeType, output, 32);
            for (int i = 0; i < 4; ++i)
            {
                WriteLEDouble(hasBounds ? bounds[i] : document.Bounds[i], output, 36 + i * 8);
            }
            output.Append(records);
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static UInt32 ReadBE32(StringView input, SizeType offset)
        {
            return (static_cast<UInt32>(static_cast<unsigned char>(input[offset])) << 24) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 1])) << 16) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 2])) << 8) |
                   static_cast<UInt32>(static_cast<unsigned char>(input[offset + 3]));
        }

        [[nodiscard]] static UInt32 ReadLE32(StringView input, SizeType offset)
        {
            return static_cast<UInt32>(static_cast<unsigned char>(input[offset])) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 1])) << 8) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 2])) << 16) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 3])) << 24);
        }

        [[nodiscard]] static double ReadLEDouble(StringView input, SizeType offset)
        {
            UInt64 bits = 0;
            for (int i = 0; i < 8; ++i)
            {
                bits |= static_cast<UInt64>(static_cast<unsigned char>(input[offset + i])) << (i * 8);
            }
            double value = 0.0;
            std::memcpy(&value, &bits, sizeof(double));
            return value;
        }

        static void AppendBE32(UInt32 value, String& output)
        {
            for (SizeType shift = 24; ; shift -= 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
                if (shift == 0) { break; }
            }
        }

        static void AppendLE32(UInt32 value, String& output)
        {
            for (SizeType shift = 0; shift < 32; shift += 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
            }
        }

        static void AppendLEDouble(double value, String& output)
        {
            UInt64 bits = 0;
            std::memcpy(&bits, &value, sizeof(double));
            for (int i = 0; i < 8; ++i)
            {
                output.PushBack(static_cast<char>((bits >> (i * 8)) & 0xFFu));
            }
        }

        static void WriteBE32(UInt32 value, String& output, SizeType offset)
        {
            for (int i = 0; i < 4; ++i)
            {
                output[offset + i] = static_cast<char>((value >> ((3 - i) * 8)) & 0xFFu);
            }
        }

        static void WriteLE32(UInt32 value, String& output, SizeType offset)
        {
            for (int i = 0; i < 4; ++i)
            {
                output[offset + i] = static_cast<char>((value >> (i * 8)) & 0xFFu);
            }
        }

        static void WriteLEDouble(double value, String& output, SizeType offset)
        {
            UInt64 bits = 0;
            std::memcpy(&bits, &value, sizeof(double));
            for (int i = 0; i < 8; ++i)
            {
                output[offset + i] = static_cast<char>((bits >> (i * 8)) & 0xFFu);
            }
        }
    };
}  // namespace ASL::Formats
