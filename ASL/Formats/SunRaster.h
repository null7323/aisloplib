#pragma once

// ============================================================================
//  ASL/Formats/SunRaster.h
//  Sun Raster（.ras）图像读写，含 PackBits RLE 编解码
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法图像返回空串。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>Sun Raster 图像类型。</summary>
    enum class SunRasterType : UInt32
    {
        /// <summary>经典格式。</summary>
        Old = 0,
        /// <summary>RGB 格式。</summary>
        Rgb = 1,
        /// <summary>PackBits RLE 格式。</summary>
        Rle = 2
    };

    /// <summary>Sun Raster 头。</summary>
    struct SunRasterHeader
    {
        /// <summary>图像宽度（像素）。</summary>
        UInt32 Width = 0;
        /// <summary>图像高度（像素）。</summary>
        UInt32 Height = 0;
        /// <summary>每像素位数（1/8/24/32）。</summary>
        UInt32 Depth = 8;
        /// <summary>每行字节数。</summary>
        UInt32 BytesPerLine = 0;
        /// <summary>图像编码类型。</summary>
        SunRasterType Type = SunRasterType::Rgb;
        /// <summary>调色板类型（0=无，1=RGB，2=原始）。</summary>
        UInt32 PaletteType = 0;
        /// <summary>调色板字节数。</summary>
        UInt32 PaletteSize = 0;
    };

    /// <summary>Sun Raster 图像文档。</summary>
    struct SunRasterImage
    {
        /// <summary>图像头。</summary>
        SunRasterHeader Header;
        /// <summary>调色板原始字节。</summary>
        String Palette;
        /// <summary>解码后的按行像素数据（BytesPerLine * Height 字节）。</summary>
        String Pixels;
    };

    /// <summary>Sun Raster 图像编解码器。</summary>
    class SunRaster final
    {
    public:
        /// <summary>解析 Sun Raster 字节序列；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, SunRasterImage& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 32 || ReadBE32(input, 0) != 0x59A66A95u)
            {
                return Fail(error, "invalid Sun raster magic");
            }
            SunRasterHeader header;
            header.Width = ReadBE32(input, 4);
            header.Height = ReadBE32(input, 8);
            header.Depth = ReadBE32(input, 12);
            header.BytesPerLine = ReadBE32(input, 16);
            const UInt32 type = ReadBE32(input, 20);
            header.PaletteType = ReadBE32(input, 24);
            header.PaletteSize = ReadBE32(input, 28);
            if (header.Width == 0 || header.Height == 0 || header.BytesPerLine == 0)
            {
                return Fail(error, "invalid image dimensions");
            }
            if (header.Depth != 1 && header.Depth != 8 && header.Depth != 24 &&
                header.Depth != 32)
            {
                return Fail(error, "unsupported depth");
            }
            if (type > 2 || header.PaletteType > 2)
            {
                return Fail(error, "unsupported raster type");
            }
            header.Type = static_cast<SunRasterType>(type);
            const UInt64 expectedLine = header.Depth == 1
                ? (static_cast<UInt64>(header.Width) + 7) / 8
                : static_cast<UInt64>(header.Width) * (header.Depth / 8);
            if (header.BytesPerLine < expectedLine)
            {
                return Fail(error, "line length too small");
            }
            const UInt64 start = 32ULL + header.PaletteSize;
            if (start > input.Length()) { return Fail(error, "truncated palette"); }
            const String palette(StringView(input.Data() + 32, header.PaletteSize));
            StringView body(input.Data() + start, input.Length() - static_cast<SizeType>(start));
            const UInt64 rawSize = static_cast<UInt64>(header.BytesPerLine) * header.Height;
            if (rawSize > 0xFFFFFFFFULL) { return Fail(error, "image too large"); }
            String pixels;
            if (header.Type == SunRasterType::Rle)
            {
                SizeType offset = 0;
                for (UInt32 row = 0; row < header.Height; ++row)
                {
                    String line;
                    if (!DecodePackBits(body, offset, line, error)) { return false; }
                    if (line.Length() > header.BytesPerLine)
                    {
                        return Fail(error, "RLE row overflow");
                    }
                    pixels.Append(line);
                    while (pixels.Length() < (row + 1ULL) * header.BytesPerLine)
                    {
                        pixels.PushBack('\0');
                    }
                }
                if (offset != body.Length()) { return Fail(error, "trailing bytes"); }
            }
            else
            {
                if (static_cast<UInt64>(body.Length()) != rawSize)
                {
                    return Fail(error, "truncated image data");
                }
                pixels = String(body);
            }
            SunRasterImage image;
            image.Header = header;
            image.Palette = palette;
            image.Pixels = std::move(pixels);
            output = std::move(image);
            return true;
        }

        /// <summary>写出 Sun Raster 字节序列；非法图像返回空串。</summary>
        [[nodiscard]] static String Write(const SunRasterImage& image)
        {
            const SunRasterHeader& header = image.Header;
            if (header.Width == 0 || header.Height == 0 || header.BytesPerLine == 0 ||
                header.Type > SunRasterType::Rle || header.PaletteType > 2)
            {
                return String();
            }
            if (image.Palette.Length() != header.PaletteSize ||
                image.Pixels.Length() !=
                    static_cast<SizeType>(header.BytesPerLine) * header.Height)
            {
                return String();
            }
            String output;
            output.Reserve(32 + header.PaletteSize + image.Pixels.Length());
            AppendBE32(0x59A66A95u, output);
            AppendBE32(header.Width, output);
            AppendBE32(header.Height, output);
            AppendBE32(header.Depth, output);
            AppendBE32(header.BytesPerLine, output);
            AppendBE32(static_cast<UInt32>(header.Type), output);
            AppendBE32(header.PaletteType, output);
            AppendBE32(header.PaletteSize, output);
            output.Append(image.Palette);
            if (header.Type == SunRasterType::Rle)
            {
                for (UInt32 row = 0; row < header.Height; ++row)
                {
                    const SizeType start = static_cast<SizeType>(row) * header.BytesPerLine;
                    StringView line(image.Pixels.Data() + start, header.BytesPerLine);
                    EncodePackBits(line, output);
                }
            }
            else
            {
                output.Append(image.Pixels);
            }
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

        static void AppendBE32(UInt32 value, String& output)
        {
            for (SizeType shift = 24; ; shift -= 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
                if (shift == 0) { break; }
            }
        }

        [[nodiscard]] static bool DecodePackBits(StringView input, SizeType& offset,
                                                 String& output, String* error)
        {
            Int32 remaining = static_cast<Int32>(input.Length() - offset);
            while (remaining > 0)
            {
                const Int8 control = static_cast<Int8>(input[offset++]);
                --remaining;
                if (control >= 0)
                {
                    const Int32 count = static_cast<Int32>(control) + 1;
                    if (count > remaining) { return Fail(error, "truncated RLE literal"); }
                    output.Append(StringView(input.Data() + offset, static_cast<SizeType>(count)));
                    offset += static_cast<SizeType>(count);
                    remaining -= count;
                }
                else if (control != -128)
                {
                    const Int32 count = 1 - static_cast<Int32>(control);
                    if (remaining == 0) { return Fail(error, "truncated RLE repeat"); }
                    const char value = input[offset++];
                    --remaining;
                    for (Int32 i = 0; i < count; ++i) { output.PushBack(value); }
                }
            }
            return true;
        }

        static void EncodePackBits(StringView line, String& output)
        {
            SizeType i = 0;
            const SizeType lineLength = line.Length();
            while (i < lineLength)
            {
                SizeType run = 1;
                while (i + run < line.Length() && line[i + run] == line[i] && run < 128)
                {
                    ++run;
                }
                if (run >= 3)
                {
                    output.PushBack(static_cast<char>(static_cast<Int8>(1 - static_cast<Int32>(run))));
                    output.PushBack(line[i]);
                    i += run;
                    continue;
                }
                const SizeType start = i;
                ++i;
                while (i < line.Length() && i - start < 128)
                {
                    SizeType nextRun = 1;
                    while (i + nextRun < line.Length() && line[i + nextRun] == line[i] &&
                           nextRun < 3)
                    {
                        ++nextRun;
                    }
                    if (nextRun >= 3) { break; }
                    ++i;
                }
                output.PushBack(static_cast<char>(static_cast<Int8>(i - start - 1)));
                output.Append(StringView(line.Data() + start, i - start));
            }
        }
    };
}  // namespace ASL::Formats
