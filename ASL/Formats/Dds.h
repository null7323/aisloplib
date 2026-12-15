#pragma once

// ============================================================================
//  ASL/Formats/Dds.h
//  DirectDraw Surface（DDS）无压缩纹理解码与 BGRA8 编码
//
//  背景
//  --------------------------------------------------------------------------
//  DDS 以 4 字节魔数 "DDS " 开始，随后是 124 字节头：尺寸、标志、宽高、
//  像素格式（32 字节：标志、fourCC、位深、红绿蓝 alpha 掩码）与能力位。
//  本模块只处理无压缩 RGB 像素格式（8/16/24/32 位，按掩码取分量），
//  解码第一层表面并忽略其后的 mipmap；压缩格式（DXT/BC）拒绝。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 头尺寸必须 124，宽高非零，像素数上限 2^24；
//  * 像素格式必须带 DDPF_RGB，fourCC 必须为 0，位深限 8/16/24/32；
//  * RGB 掩码至少一个非零；alpha 掩码可选；
//  * 像素数据按小端、紧密排列读取；允许文件在首层之后还有 mipmap；
//  * 编码固定输出 32 位 BGRA，掩码 R=00FF0000 / G=0000FF00 / B=000000FF /
//    A=FF000000，无 mipmap。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <vector>

namespace ASL::Formats
{
    /// <summary>解码后的 DDS 图像。</summary>
    struct DdsImage final
    {
        /// <summary>宽度。</summary>
        UInt32 Width = 0;
        /// <summary>高度。</summary>
        UInt32 Height = 0;
        /// <summary>RGBA8 像素，长度恰为 宽*高*4。</summary>
        std::vector<UInt8> Rgba;
    };

    /// <summary>DDS 编解码。</summary>
    class DdsCodec final
    {
    public:
        /// <summary>头部长度。</summary>
        static constexpr SizeType HeaderSize = 128;
        /// <summary>像素数上限。</summary>
        static constexpr SizeType MaximumPixels = 1u << 24;
        /// <summary>DDPF_ALPHAPIXELS。</summary>
        static constexpr UInt32 FlagAlphaPixels = 0x1u;
        /// <summary>DDPF_FOURCC。</summary>
        static constexpr UInt32 FlagFourCc = 0x4u;
        /// <summary>DDPF_RGB。</summary>
        static constexpr UInt32 FlagRgb = 0x40u;

        /// <summary>构造 <c>DdsCodec</c>：按参数初始化实例。</summary>
        DdsCodec() = delete;

        /// <summary>解码一个 DDS 文件的首层表面。</summary>
        /// <param name="data">文件起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="image">输出；失败时保持原值。</param>
        /// <returns>头、像素格式与数据长度都合法时返回 true。</returns>
        [[nodiscard]] static bool Decode(const UInt8* data, SizeType size,
                                         DdsImage& image)
        {
            if (data == nullptr || size < HeaderSize
                || data[0] != 'D' || data[1] != 'D' || data[2] != 'S'
                || data[3] != ' ')
            {
                return false;
            }
            if (ReadUInt32(data + 4) != 124)
            {
                return false;
            }
            const UInt32 height = ReadUInt32(data + 12);
            const UInt32 width = ReadUInt32(data + 16);
            if (width == 0 || height == 0
                || static_cast<UInt64>(width) * height > MaximumPixels)
            {
                return false;
            }
            const UInt32 pixelFormatSize = ReadUInt32(data + 76);
            const UInt32 pixelFlags = ReadUInt32(data + 80);
            const UInt32 fourCc = ReadUInt32(data + 84);
            const UInt32 bitCount = ReadUInt32(data + 88);
            const UInt32 redMask = ReadUInt32(data + 92);
            const UInt32 greenMask = ReadUInt32(data + 96);
            const UInt32 blueMask = ReadUInt32(data + 100);
            const UInt32 alphaMask = ReadUInt32(data + 104);
            if (pixelFormatSize != 32 || (pixelFlags & FlagRgb) == 0
                || (pixelFlags & FlagFourCc) != 0 || fourCc != 0
                || (bitCount != 8 && bitCount != 16 && bitCount != 24
                    && bitCount != 32)
                || (redMask == 0 && greenMask == 0 && blueMask == 0))
            {
                return false;
            }
            const SizeType bytesPerPixel = bitCount / 8;
            const UInt64 needed = static_cast<UInt64>(width) * height
                                  * bytesPerPixel;
            if (needed > size - HeaderSize)
            {
                return false;
            }
            DdsImage decoded;
            decoded.Width = width;
            decoded.Height = height;
            decoded.Rgba.assign(static_cast<SizeType>(width) * height * 4, 0);
            const UInt8* pixels = data + HeaderSize;
            const bool hasAlpha = (pixelFlags & FlagAlphaPixels) != 0
                                  && alphaMask != 0;
            for (SizeType y = 0; y < height; ++y)
            {
                for (SizeType x = 0; x < width; ++x)
                {
                    const SizeType offset =
                        (y * width + x) * bytesPerPixel;
                    UInt32 pixel = 0;
                    if (bitCount == 8)
                    {
                        pixel = pixels[offset];
                    }
                    else if (bitCount == 16)
                    {
                        pixel = static_cast<UInt32>(pixels[offset])
                                | (static_cast<UInt32>(pixels[offset + 1])
                                   << 8);
                    }
                    else if (bitCount == 24)
                    {
                        pixel = static_cast<UInt32>(pixels[offset])
                                | (static_cast<UInt32>(pixels[offset + 1])
                                   << 8)
                                | (static_cast<UInt32>(pixels[offset + 2])
                                   << 16);
                    }
                    else
                    {
                        pixel = static_cast<UInt32>(pixels[offset])
                                | (static_cast<UInt32>(pixels[offset + 1])
                                   << 8)
                                | (static_cast<UInt32>(pixels[offset + 2])
                                   << 16)
                                | (static_cast<UInt32>(pixels[offset + 3])
                                   << 24);
                    }
                    const SizeType target = (y * width + x) * 4;
                    decoded.Rgba[target] = ScaleComponent(pixel, redMask);
                    decoded.Rgba[target + 1] = ScaleComponent(pixel, greenMask);
                    decoded.Rgba[target + 2] = ScaleComponent(pixel, blueMask);
                    decoded.Rgba[target + 3] =
                        hasAlpha ? ScaleComponent(pixel, alphaMask) : 255;
                }
            }
            image = std::move(decoded);
            return true;
        }

        /// <summary>编码一个 32 位 BGRA DDS 文件。</summary>
        /// <param name="image">RGBA 图像。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>尺寸与像素数组长度合法时返回 true。</returns>
        [[nodiscard]] static bool Encode(const DdsImage& image,
                                         std::vector<UInt8>& output)
        {
            output.clear();
            if (image.Width == 0 || image.Height == 0
                || static_cast<UInt64>(image.Width) * image.Height
                       > MaximumPixels
                || image.Rgba.size()
                       != static_cast<SizeType>(image.Width) * image.Height * 4)
            {
                return false;
            }
            output.assign(HeaderSize, 0);
            output[0] = 'D';
            output[1] = 'D';
            output[2] = 'S';
            output[3] = ' ';
            WriteUInt32(output, 4, 124);
            WriteUInt32(output, 8,
                        0x1u | 0x2u | 0x4u | 0x8u | 0x1000u);
            WriteUInt32(output, 12, image.Height);
            WriteUInt32(output, 16, image.Width);
            WriteUInt32(output, 20, image.Width * 4);
            WriteUInt32(output, 76, 32);
            WriteUInt32(output, 80, FlagRgb | FlagAlphaPixels);
            WriteUInt32(output, 84, 0);
            WriteUInt32(output, 88, 32);
            WriteUInt32(output, 92, 0x00FF0000u);
            WriteUInt32(output, 96, 0x0000FF00u);
            WriteUInt32(output, 100, 0x000000FFu);
            WriteUInt32(output, 104, 0xFF000000u);
            WriteUInt32(output, 108, 0x1000u);
            output.reserve(HeaderSize
                           + static_cast<SizeType>(image.Width)
                                 * image.Height * 4);
            for (SizeType index = 0;
                 index < static_cast<SizeType>(image.Width) * image.Height;
                 ++index)
            {
                output.push_back(image.Rgba[index * 4 + 2]);
                output.push_back(image.Rgba[index * 4 + 1]);
                output.push_back(image.Rgba[index * 4]);
                output.push_back(image.Rgba[index * 4 + 3]);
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
            while (shift < 32 && ((mask >> shift) & 1u) == 0)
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

        /// <summary>读小端 32 位。</summary>
        [[nodiscard]] static UInt32 ReadUInt32(const UInt8* data) noexcept
        {
            return static_cast<UInt32>(data[0])
                   | (static_cast<UInt32>(data[1]) << 8)
                   | (static_cast<UInt32>(data[2]) << 16)
                   | (static_cast<UInt32>(data[3]) << 24);
        }

        /// <summary>写小端 32 位。</summary>
        static void WriteUInt32(std::vector<UInt8>& output, SizeType offset,
                                UInt32 value)
        {
            output[offset] = static_cast<UInt8>(value & 0xFF);
            output[offset + 1] = static_cast<UInt8>((value >> 8) & 0xFF);
            output[offset + 2] = static_cast<UInt8>((value >> 16) & 0xFF);
            output[offset + 3] = static_cast<UInt8>(value >> 24);
        }
    };
}  // namespace ASL::Formats
