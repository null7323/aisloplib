#pragma once

// ============================================================================
//  ASL/Formats/PcxImage.h
//  ZSoft PCX 图像读写（128 字节头 + RLE + 256 色调色板）
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>PCX 头部字段。</summary>
    struct PcxHeader
    {
        /// <summary>版本（5=PC Paintbrush 3.0+）。</summary>
        UInt8 Version = 5;
        /// <summary>每像素位数（8 表示 8 位索引或 24 位 3 平面）。</summary>
        UInt8 BitsPerPixel = 8;
        /// <summary>图像左边界。</summary>
        UInt16 XMin = 0;
        /// <summary>图像上边界。</summary>
        UInt16 YMin = 0;
        /// <summary>图像右边界（含）。</summary>
        UInt16 XMax = 0;
        /// <summary>图像下边界（含）。</summary>
        UInt16 YMax = 0;
        /// <summary>水平 DPI。</summary>
        UInt16 HDpi = 72;
        /// <summary>垂直 DPI。</summary>
        UInt16 VDpi = 72;
        /// <summary>调色板信息（1=有 256 色）.</summary>
        UInt16 PaletteInfo = 1;
        /// <summary>颜色平面数（1=256 色索引，3=24 位真彩）。</summary>
        UInt8 ColorPlanes = 1;
        /// <summary>每行字节数（每平面）。</summary>
        UInt16 BytesPerLine = 0;
    };

    /// <summary>PCX 图像文档。</summary>
    struct PcxDocument
    {
        /// <summary>图像头。</summary>
        PcxHeader Header;
        /// <summary>768 字节 RGB 调色板（无则为空）。</summary>
        String Palette;
        /// <summary>解码后的按行原始字节（BytesPerLine * ColorPlanes * Height）.</summary>
        String Pixels;
    };

    /// <summary>PCX 图像编解码器。</summary>
    class PcxImage final
    {
    public:
        /// <summary>解析 PCX 字节序列；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, PcxDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 128 || static_cast<UInt8>(input[0]) != 0x0A)
            {
                return Fail(error, "invalid PCX header");
            }
            const UInt8 encoding = static_cast<UInt8>(input[2]);
            if (encoding != 1) { return Fail(error, "unsupported PCX encoding"); }
            PcxHeader header;
            header.Version = static_cast<UInt8>(input[1]);
            header.BitsPerPixel = static_cast<UInt8>(input[3]);
            header.XMin = ReadLE16(input, 4);
            header.YMin = ReadLE16(input, 6);
            header.XMax = ReadLE16(input, 8);
            header.YMax = ReadLE16(input, 10);
            header.HDpi = ReadLE16(input, 12);
            header.VDpi = ReadLE16(input, 14);
            header.ColorPlanes = static_cast<UInt8>(input[65]);
            header.BytesPerLine = ReadLE16(input, 66);
            header.PaletteInfo = ReadLE16(input, 68);
            if (header.XMax < header.XMin || header.YMax < header.YMin ||
                header.BitsPerPixel != 8 || header.BytesPerLine == 0 ||
                (header.ColorPlanes != 1 && header.ColorPlanes != 3))
            {
                return Fail(error, "invalid PCX dimensions or planes");
            }
            const SizeType width = static_cast<SizeType>(header.XMax) - header.XMin + 1;
            const SizeType height = static_cast<SizeType>(header.YMax) - header.YMin + 1;
            if (header.BytesPerLine < width)
            {
                return Fail(error, "bytes per line too small");
            }
            const SizeType expected = static_cast<SizeType>(header.BytesPerLine) *
                                      header.ColorPlanes * height;
            String pixels;
            pixels.Reserve(expected);
            SizeType pos = 128;
            bool hasTrailerPalette = false;
            if (input.Length() >= 128 + 769 && header.PaletteInfo == 1)
            {
                hasTrailerPalette = static_cast<UInt8>(input[input.Length() - 769]) == 0x0C;
            }
            const SizeType dataEnd = hasTrailerPalette ? input.Length() - 769 : input.Length();
            while (pixels.Length() < expected)
            {
                if (pos >= dataEnd) { return Fail(error, "truncated RLE data"); }
                const UInt8 byte = static_cast<UInt8>(input[pos++]);
                if ((byte & 0xC0u) == 0xC0u)
                {
                    const SizeType count = static_cast<SizeType>(byte & 0x3Fu);
                    if (pos >= dataEnd) { return Fail(error, "truncated RLE run"); }
                    const char value = input[pos++];
                    if (pixels.Length() + count > expected)
                    {
                        return Fail(error, "RLE overflow");
                    }
                    pixels.Append(String(count, value));
                }
                else
                {
                    pixels.PushBack(static_cast<char>(byte));
                }
            }
            String palette;
            if (hasTrailerPalette)
            {
                palette = String(input.SubView(input.Length() - 768, 768));
            }
            else
            {
                palette = String(input.SubView(16, 48));
            }
            PcxDocument document;
            document.Header = header;
            document.Palette = std::move(palette);
            document.Pixels = std::move(pixels);
            output = std::move(document);
            return true;
        }

        /// <summary>写出 PCX 字节序列；非法图像返回空串。</summary>
        [[nodiscard]] static String Write(const PcxDocument& document)
        {
            const PcxHeader& header = document.Header;
            if (header.XMax < header.XMin || header.YMax < header.YMin ||
                header.BitsPerPixel != 8 || header.BytesPerLine == 0 ||
                (header.ColorPlanes != 1 && header.ColorPlanes != 3) ||
                document.Palette.Length() != 768)
            {
                return String();
            }
            const SizeType height = static_cast<SizeType>(header.YMax) - header.YMin + 1;
            if (document.Pixels.Length() != static_cast<SizeType>(header.BytesPerLine) *
                                                header.ColorPlanes * height)
            {
                return String();
            }
            String output;
            output.Append(String(128, '\0'));
            output[0] = static_cast<char>(0x0A);
            output[1] = static_cast<char>(header.Version);
            output[2] = static_cast<char>(1);
            output[3] = static_cast<char>(header.BitsPerPixel);
            WriteLE16(header.XMin, output, 4);
            WriteLE16(header.YMin, output, 6);
            WriteLE16(header.XMax, output, 8);
            WriteLE16(header.YMax, output, 10);
            WriteLE16(header.HDpi, output, 12);
            WriteLE16(header.VDpi, output, 14);
            for (SizeType i = 0; i < 48; ++i) { output[16 + i] = document.Palette[i]; }
            output[65] = static_cast<char>(header.ColorPlanes);
            WriteLE16(header.BytesPerLine, output, 66);
            WriteLE16(header.PaletteInfo, output, 68);
            SizeType i = 0;
            while (i < document.Pixels.Length())
            {
                SizeType run = 1;
                while (i + run < document.Pixels.Length() && run < 63 &&
                       document.Pixels[i + run] == document.Pixels[i])
                {
                    ++run;
                }
                const unsigned char value =
                    static_cast<unsigned char>(document.Pixels[i]);
                if (run > 1 || (value & 0xC0u) == 0xC0u)
                {
                    output.PushBack(static_cast<char>(0xC0u | run));
                    output.PushBack(static_cast<char>(value));
                    i += run;
                }
                else
                {
                    output.PushBack(static_cast<char>(value));
                    ++i;
                }
            }
            output.PushBack(static_cast<char>(0x0C));
            output.Append(document.Palette);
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

        static void WriteLE16(UInt16 value, String& output, SizeType offset)
        {
            output[offset] = static_cast<char>(value & 0xFFu);
            output[offset + 1] = static_cast<char>((value >> 8) & 0xFFu);
        }
    };
}  // namespace ASL::Formats
