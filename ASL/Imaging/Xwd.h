#pragma once

// ============================================================================
//  ASL/Imaging/Xwd.h
//  X Window Dump（XWD）图像解码与 32 位真彩编码
//
//  背景
//  --------------------------------------------------------------------------
//  XWD 以一个 100 字节大端头开始（头长度、版本 7、ZPixmap、深度、宽高、
//  字节序、位深、每行字节数、视觉类型、红绿蓝掩码、调色板项数等），随后是
//  可选的调色板（每项 12 字节：像素值 + 三个 16 位分量）与按行存储的像素。
//  本模块支持 8 位索引色/灰度、16/24/32 位真彩（按掩码取分量），
//  编码固定输出 32 位 MSBFirst 真彩。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 头长度至少 100 且不超出文件，版本必须 7、格式必须 2（ZPixmap）；
//  * 宽高至少 1，像素数上限 2^22；位深限 8/16/24/32；
//  * 每行字节数必须至少容纳一行像素，数据区必须恰好为 每行字节数*高度；
//  * 调色板最多 256 项；8 位无调色板时按灰度解释；
//  * 真彩分量的缩放为 (值*255 + 最大值/2) / 最大值。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <vector>

namespace ASL::Imaging
{
    /// <summary>解码后的 XWD 图像。</summary>
    struct XwdImage final
    {
        /// <summary>宽度。</summary>
        UInt32 Width = 0;
        /// <summary>高度。</summary>
        UInt32 Height = 0;
        /// <summary>RGBA8 像素，长度恰为 宽*高*4。</summary>
        std::vector<UInt8> Rgba;
    };

    /// <summary>XWD 编解码。</summary>
    class XwdCodec final
    {
    public:
        /// <summary>标准头长度。</summary>
        static constexpr SizeType HeaderSize = 100;
        /// <summary>像素数上限。</summary>
        static constexpr SizeType MaximumPixels = 1u << 22;

        /// <summary>构造 <c>XwdCodec</c>：按参数初始化实例。</summary>
        XwdCodec() = delete;

        /// <summary>解码一个 XWD 文件。</summary>
        /// <param name="data">文件起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="image">输出；失败时保持原值。</param>
        /// <returns>头、调色板与像素数据都合法时返回 true。</returns>
        [[nodiscard]] static bool Decode(const UInt8* data, SizeType size,
                                         XwdImage& image)
        {
            if (data == nullptr || size < HeaderSize)
            {
                return false;
            }
            const SizeType headerSize = ReadUInt32(data);
            const UInt32 version = ReadUInt32(data + 4);
            const UInt32 format = ReadUInt32(data + 8);
            const UInt32 width = ReadUInt32(data + 16);
            const UInt32 height = ReadUInt32(data + 20);
            const UInt32 byteOrder = ReadUInt32(data + 28);
            const UInt32 bitsPerPixel = ReadUInt32(data + 44);
            const SizeType bytesPerLine = ReadUInt32(data + 48);
            const UInt32 redMask = ReadUInt32(data + 56);
            const UInt32 greenMask = ReadUInt32(data + 60);
            const UInt32 blueMask = ReadUInt32(data + 64);
            const SizeType colorCount = ReadUInt32(data + 76);
            if (headerSize < HeaderSize || headerSize > size
                || version != 7 || format != 2 || width == 0 || height == 0
                || width > MaximumPixels || height > MaximumPixels
                || byteOrder > 1 || colorCount > 256)
            {
                return false;
            }
            if (bitsPerPixel != 8 && bitsPerPixel != 16
                && bitsPerPixel != 24 && bitsPerPixel != 32)
            {
                return false;
            }
            const UInt64 pixelCount = static_cast<UInt64>(width) * height;
            if (pixelCount > MaximumPixels)
            {
                return false;
            }
            const SizeType bytesPerPixel = bitsPerPixel / 8;
            const SizeType minimumLine =
                static_cast<SizeType>(width) * bytesPerPixel;
            if (bytesPerLine < minimumLine)
            {
                return false;
            }
            const UInt64 paletteBytes = static_cast<UInt64>(colorCount) * 12;
            const UInt64 pixelsStart = headerSize + paletteBytes;
            if (pixelsStart > size
                || static_cast<UInt64>(bytesPerLine) * height
                       != size - pixelsStart)
            {
                return false;
            }
            if (bitsPerPixel >= 16 && redMask == 0 && greenMask == 0
                && blueMask == 0)
            {
                return false;
            }
            std::vector<UInt32> palette;
            palette.reserve(colorCount);
            for (SizeType index = 0; index < colorCount; ++index)
            {
                const UInt8* entry = data + headerSize + index * 12;
                const UInt16 red = static_cast<UInt16>(
                    (static_cast<UInt16>(entry[4]) << 8) | entry[5]);
                const UInt16 green = static_cast<UInt16>(
                    (static_cast<UInt16>(entry[6]) << 8) | entry[7]);
                const UInt16 blue = static_cast<UInt16>(
                    (static_cast<UInt16>(entry[8]) << 8) | entry[9]);
                palette.push_back((static_cast<UInt32>(red >> 8) << 16)
                                  | (static_cast<UInt32>(green >> 8) << 8)
                                  | static_cast<UInt32>(blue >> 8));
            }

            XwdImage decoded;
            decoded.Width = width;
            decoded.Height = height;
            decoded.Rgba.assign(static_cast<SizeType>(pixelCount) * 4, 0);
            const UInt8* pixels = data + pixelsStart;
            for (SizeType y = 0; y < height; ++y)
            {
                const UInt8* row = pixels + y * bytesPerLine;
                for (SizeType x = 0; x < width; ++x)
                {
                    const UInt8* source = row + x * bytesPerPixel;
                    UInt32 pixel = 0;
                    if (bitsPerPixel == 8)
                    {
                        pixel = source[0];
                    }
                    else if (bitsPerPixel == 16)
                    {
                        pixel = byteOrder == 1
                                    ? (static_cast<UInt32>(source[0]) << 8)
                                          | source[1]
                                    : static_cast<UInt32>(source[0])
                                          | (static_cast<UInt32>(source[1]) << 8);
                    }
                    else if (bitsPerPixel == 24)
                    {
                        pixel = byteOrder == 1
                                    ? (static_cast<UInt32>(source[0]) << 16)
                                          | (static_cast<UInt32>(source[1]) << 8)
                                          | source[2]
                                    : static_cast<UInt32>(source[0])
                                          | (static_cast<UInt32>(source[1]) << 8)
                                          | (static_cast<UInt32>(source[2]) << 16);
                    }
                    else
                    {
                        pixel = byteOrder == 1
                                    ? (static_cast<UInt32>(source[0]) << 24)
                                          | (static_cast<UInt32>(source[1]) << 16)
                                          | (static_cast<UInt32>(source[2]) << 8)
                                          | source[3]
                                    : static_cast<UInt32>(source[0])
                                          | (static_cast<UInt32>(source[1]) << 8)
                                          | (static_cast<UInt32>(source[2]) << 16)
                                          | (static_cast<UInt32>(source[3]) << 24);
                    }
                    UInt8 red = 0;
                    UInt8 green = 0;
                    UInt8 blue = 0;
                    if (bitsPerPixel == 8)
                    {
                        if (!palette.empty())
                        {
                            if (pixel < palette.size())
                            {
                                const UInt32 color = palette[pixel];
                                red = static_cast<UInt8>(color >> 16);
                                green = static_cast<UInt8>(color >> 8);
                                blue = static_cast<UInt8>(color);
                            }
                        }
                        else
                        {
                            red = static_cast<UInt8>(pixel);
                            green = red;
                            blue = red;
                        }
                    }
                    else
                    {
                        red = ScaleComponent(pixel, redMask);
                        green = ScaleComponent(pixel, greenMask);
                        blue = ScaleComponent(pixel, blueMask);
                    }
                    const SizeType target = (y * width + x) * 4;
                    decoded.Rgba[target] = red;
                    decoded.Rgba[target + 1] = green;
                    decoded.Rgba[target + 2] = blue;
                    decoded.Rgba[target + 3] = 255;
                }
            }
            image = std::move(decoded);
            return true;
        }

        /// <summary>编码一个 32 位 MSBFirst 真彩 XWD。</summary>
        /// <param name="image">RGBA 图像。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>尺寸与像素数组长度合法时返回 true。</returns>
        [[nodiscard]] static bool Encode(const XwdImage& image,
                                         std::vector<UInt8>& output)
        {
            output.clear();
            if (image.Width == 0 || image.Height == 0
                || image.Width > MaximumPixels || image.Height > MaximumPixels)
            {
                return false;
            }
            const UInt64 pixelCount =
                static_cast<UInt64>(image.Width) * image.Height;
            if (pixelCount > MaximumPixels
                || image.Rgba.size() != static_cast<SizeType>(pixelCount) * 4)
            {
                return false;
            }
            const SizeType bytesPerLine = image.Width * 4;
            output.reserve(HeaderSize + bytesPerLine * image.Height);
            std::vector<UInt8> header(HeaderSize, 0);
            WriteUInt32(header, 0, HeaderSize);
            WriteUInt32(header, 4, 7);
            WriteUInt32(header, 8, 2);
            WriteUInt32(header, 12, 24);
            WriteUInt32(header, 16, image.Width);
            WriteUInt32(header, 20, image.Height);
            WriteUInt32(header, 24, 0);
            WriteUInt32(header, 28, 1);
            WriteUInt32(header, 32, 32);
            WriteUInt32(header, 36, 1);
            WriteUInt32(header, 40, 32);
            WriteUInt32(header, 44, 32);
            WriteUInt32(header, 48, static_cast<UInt32>(bytesPerLine));
            WriteUInt32(header, 52, 4);
            WriteUInt32(header, 56, 0x00FF0000u);
            WriteUInt32(header, 60, 0x0000FF00u);
            WriteUInt32(header, 64, 0x000000FFu);
            WriteUInt32(header, 68, 8);
            WriteUInt32(header, 72, 0);
            WriteUInt32(header, 76, 0);
            WriteUInt32(header, 80, image.Width);
            WriteUInt32(header, 84, image.Height);
            output.insert(output.end(), header.begin(), header.end());
            for (SizeType y = 0; y < image.Height; ++y)
            {
                for (SizeType x = 0; x < image.Width; ++x)
                {
                    const SizeType source = (y * image.Width + x) * 4;
                    const UInt32 pixel =
                        (static_cast<UInt32>(image.Rgba[source]) << 16)
                        | (static_cast<UInt32>(image.Rgba[source + 1]) << 8)
                        | static_cast<UInt32>(image.Rgba[source + 2]);
                    output.push_back(static_cast<UInt8>(pixel >> 24));
                    output.push_back(static_cast<UInt8>(pixel >> 16));
                    output.push_back(static_cast<UInt8>(pixel >> 8));
                    output.push_back(static_cast<UInt8>(pixel));
                }
            }
            return true;
        }

    private:
        /// <summary>按掩码提取并缩放到 0..255。</summary>
        [[nodiscard]] static UInt8 ScaleComponent(UInt32 pixel,
                                                   UInt32 mask) noexcept
        {
            if (mask == 0)
            {
                return 0;
            }
            UInt32 shift = 0;
            while (((mask >> shift) & 1u) == 0 && shift < 32)
            {
                ++shift;
            }
            const UInt32 maximum = mask >> shift;
            if (maximum == 0)
            {
                return 0;
            }
            const UInt32 value = (pixel & mask) >> shift;
            return static_cast<UInt8>((static_cast<UInt64>(value) * 255u
                                       + maximum / 2)
                                      / maximum);
        }

        /// <summary>读大端 32 位。</summary>
        [[nodiscard]] static UInt32 ReadUInt32(const UInt8* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24)
                   | (static_cast<UInt32>(data[1]) << 16)
                   | (static_cast<UInt32>(data[2]) << 8)
                   | static_cast<UInt32>(data[3]);
        }

        /// <summary>写大端 32 位。</summary>
        static void WriteUInt32(std::vector<UInt8>& output, SizeType offset,
                                UInt32 value)
        {
            output[offset] = static_cast<UInt8>(value >> 24);
            output[offset + 1] = static_cast<UInt8>(value >> 16);
            output[offset + 2] = static_cast<UInt8>(value >> 8);
            output[offset + 3] = static_cast<UInt8>(value);
        }
    };
}  // namespace ASL::Imaging
