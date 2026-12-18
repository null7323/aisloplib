#pragma once

// ============================================================================
//  ASL/Formats/BmpImage.h
//  Windows BMP（BITMAPINFOHEADER）读写，支持 8/24/32 位与 4 字节行对齐
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法图像返回空串。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>BMP 图像头（BITMAPINFOHEADER）。</summary>
    struct BmpHeader
    {
        /// <summary>图像宽度（像素）。</summary>
        Int32 Width = 0;
        /// <summary>有符号高度（负值表示自上而下）。</summary>
        Int32 Height = 0;
        /// <summary>颜色平面数（通常为 1）。</summary>
        UInt16 Planes = 1;
        /// <summary>每像素位数（8/24/32）。</summary>
        UInt16 BitsPerPixel = 24;
        /// <summary>压缩方式（0=BI_RGB）。</summary>
        UInt32 Compression = 0;
        /// <summary>每米水平分辨率。</summary>
        Int32 XPixelsPerMeter = 0;
        /// <summary>每米垂直分辨率。</summary>
        Int32 YPixelsPerMeter = 0;
        /// <summary>实际使用的调色板项数。</summary>
        UInt32 ColorsUsed = 0;
        /// <summary>重要颜色数。</summary>
        UInt32 ImportantColors = 0;
    };

    /// <summary>BMP 图像文档。</summary>
    struct BmpDocument
    {
        /// <summary>DIB 头。</summary>
        BmpHeader Header;
        /// <summary>调色板原始字节（BRQU 四字节每项）。</summary>
        String Palette;
        /// <summary>紧密排列的像素字节（每行 Width * BitsPerPixel / 8，不含对齐填充）。</summary>
        String Pixels;
    };

    /// <summary>BMP 图像编解码器。</summary>
    class BmpImage final
    {
    public:
        /// <summary>解析 BMP 字节序列；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, BmpDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 54 || !input.StartsWith(StringView("BM")))
            {
                return Fail(error, "invalid BMP header");
            }
            const UInt32 fileSize = ReadLE32(input, 2);
            const UInt32 pixelOffset = ReadLE32(input, 10);
            const UInt32 dibSize = ReadLE32(input, 14);
            if (fileSize < 54 || fileSize > input.Length() || dibSize < 40 ||
                14ULL + dibSize > input.Length())
            {
                return Fail(error, "invalid BMP offsets");
            }
            BmpHeader header;
            header.Width = static_cast<Int32>(ReadLE32(input, 18));
            header.Height = static_cast<Int32>(ReadLE32(input, 22));
            header.Planes = ReadLE16(input, 26);
            header.BitsPerPixel = ReadLE16(input, 28);
            header.Compression = ReadLE32(input, 30);
            header.XPixelsPerMeter = static_cast<Int32>(ReadLE32(input, 38));
            header.YPixelsPerMeter = static_cast<Int32>(ReadLE32(input, 42));
            header.ColorsUsed = ReadLE32(input, 46);
            header.ImportantColors = ReadLE32(input, 50);
            if (header.Width <= 0 || header.Height == 0 || header.Planes != 1 ||
                (header.BitsPerPixel != 8 && header.BitsPerPixel != 24 &&
                 header.BitsPerPixel != 32) ||
                header.Compression != 0)
            {
                return Fail(error, "unsupported BMP format");
            }
            const SizeType rows = static_cast<SizeType>(
                header.Height < 0 ? -static_cast<Int64>(header.Height) : header.Height);
            const SizeType rowBytes =
                static_cast<SizeType>(header.Width) * (header.BitsPerPixel / 8);
            const SizeType stride = (rowBytes + 3) & ~static_cast<SizeType>(3);
            const SizeType paletteSize = header.BitsPerPixel == 8
                ? 4ULL * (header.ColorsUsed == 0 ? 256u : header.ColorsUsed) : 0;
            if (14ULL + dibSize + paletteSize > pixelOffset ||
                pixelOffset + stride * rows > fileSize)
            {
                return Fail(error, "truncated BMP data");
            }
            const String palette(StringView(input.Data() + 14 + dibSize, paletteSize));
            String pixels;
            pixels.Reserve(rowBytes * rows);
            for (SizeType row = 0; row < rows; ++row)
            {
                const SizeType offset = pixelOffset + row * stride;
                pixels.Append(String(input.SubView(offset, rowBytes)));
            }
            BmpDocument document;
            document.Header = header;
            document.Palette = palette;
            document.Pixels = std::move(pixels);
            output = std::move(document);
            return true;
        }

        /// <summary>写出 BMP 字节序列；非法图像返回空串。</summary>
        [[nodiscard]] static String Write(const BmpDocument& document)
        {
            const BmpHeader& header = document.Header;
            if (header.Width <= 0 || header.Height == 0 || header.Planes != 1 ||
                (header.BitsPerPixel != 8 && header.BitsPerPixel != 24 &&
                 header.BitsPerPixel != 32) ||
                header.Compression != 0)
            {
                return String();
            }
            const SizeType rows = static_cast<SizeType>(
                header.Height < 0 ? -static_cast<Int64>(header.Height) : header.Height);
            const SizeType rowBytes =
                static_cast<SizeType>(header.Width) * (header.BitsPerPixel / 8);
            if (document.Pixels.Length() != rowBytes * rows)
            {
                return String();
            }
            const SizeType paletteSize = header.BitsPerPixel == 8
                ? 4ULL * (header.ColorsUsed == 0 ? 256u : header.ColorsUsed) : 0;
            if (document.Palette.Length() != paletteSize) { return String(); }
            const SizeType stride = (rowBytes + 3) & ~static_cast<SizeType>(3);
            const UInt32 offset = static_cast<UInt32>(14 + 40 + paletteSize);
            const UInt32 fileSize = static_cast<UInt32>(offset + stride * rows);
            String output;
            output.Append(String("BM"));
            AppendLE32(fileSize, output);
            AppendLE32(0, output);
            AppendLE32(offset, output);
            AppendLE32(40, output);
            AppendLE32(static_cast<UInt32>(header.Width), output);
            AppendLE32(static_cast<UInt32>(header.Height), output);
            AppendLE16(header.Planes, output);
            AppendLE16(header.BitsPerPixel, output);
            AppendLE32(header.Compression, output);
            AppendLE32(static_cast<UInt32>(rowBytes * rows), output);
            AppendLE32(static_cast<UInt32>(header.XPixelsPerMeter), output);
            AppendLE32(static_cast<UInt32>(header.YPixelsPerMeter), output);
            AppendLE32(header.ColorsUsed, output);
            AppendLE32(header.ImportantColors, output);
            output.Append(document.Palette);
            for (SizeType row = 0; row < rows; ++row)
            {
                output.Append(StringView(document.Pixels.Data() + row * rowBytes, rowBytes));
                const SizeType pad = stride - rowBytes;
                output.Append(String(pad, '\0'));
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
    };
}  // namespace ASL::Formats
