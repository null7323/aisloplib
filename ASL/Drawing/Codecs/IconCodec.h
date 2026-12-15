#pragma once

// ============================================================================
//  ASL/Drawing/Codecs/IconCodec.h
//  ICO 编解码
//
//  编码
//  --------------------------------------------------------------------------
//  * 单张图标，内部图像使用 PNG（Vista 起的主流做法，32 位带 alpha）；
//  * 宽高限制 1..256（256 在目录项里记为 0）。
//
//  解码
//  --------------------------------------------------------------------------
//  * 多尺寸图标取面积最大的一张；
//  * 内部图像支持 PNG 与 BMP DIB（32bpp BGRA / 24bpp BGR，含 AND 掩码时读取并忽略）。
//
//  不写 CUR（光标）—— 文件头类型是不同的常量，本类只处理 type=1。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../Collections/List.h"
#include "../../Collections/Span.h"
#include "PngCodec.h"

#if ASL_ENABLE_DRAWING

namespace ASL::Drawing::Codecs
{
    /// <summary>类型 <c>IconCodec</c>：职责与用法见下列公开成员。</summary>
    class IconCodec
    {
    public:
        /// <summary>编码为单张 PNG-in-ICO</summary>
        static void Encode(Int32 width, Int32 height, Collections::Span<const UInt32> pixels,
                           Collections::List<Byte>& output)
        {
            output.Clear();
            if (width <= 0 || height <= 0 || width > 256 || height > 256 ||
                pixels.Count() < static_cast<ASL::SizeType>(width) * static_cast<ASL::SizeType>(height))
            {
                return;
            }

            Collections::List<Byte> png;
            PngCodec::Encode(width, height, pixels, png);
            if (png.IsEmpty())
            {
                return;
            }

            auto pushUInt16 = [&output](UInt16 value)
            {
                output.PushBack(static_cast<Byte>(value & 0xFF));
                output.PushBack(static_cast<Byte>((value >> 8) & 0xFF));
            };
            auto pushUInt32 = [&output](UInt32 value)
            {
                output.PushBack(static_cast<Byte>(value & 0xFF));
                output.PushBack(static_cast<Byte>((value >> 8) & 0xFF));
                output.PushBack(static_cast<Byte>((value >> 16) & 0xFF));
                output.PushBack(static_cast<Byte>((value >> 24) & 0xFF));
            };

            pushUInt16(0);                                    // reserved
            pushUInt16(1);                                    // type = icon
            pushUInt16(1);                                    // count

            // ICONDIRENTRY
            output.PushBack(static_cast<Byte>(width >= 256 ? 0 : width));
            output.PushBack(static_cast<Byte>(height >= 256 ? 0 : height));
            output.PushBack(0);                               // 调色板颜色数
            output.PushBack(0);                               // reserved
            pushUInt16(1);                                    // planes
            pushUInt16(32);                                   // bit count
            pushUInt32(static_cast<UInt32>(png.Count()));     // bytes in resource
            pushUInt32(22);                                   // image offset

            for (ASL::SizeType i = 0; i < png.Count(); ++i)
            {
                output.PushBack(png[i]);
            }
        }

        /// <summary>编码为单张 PNG-in-ICO（List 兼容入口）</summary>
        static void Encode(Int32 width, Int32 height, const Collections::List<UInt32>& pixels,
                           Collections::List<Byte>& output)
        {
            Encode(width, height,
                   Collections::Span<const UInt32>(pixels.Data(), pixels.Count()), output);
        }

        /// <summary>解码 ICO 中面积最大的一张</summary>
        [[nodiscard]] static bool Decode(const Byte* data, ASL::SizeType length, Int32& width,
                                         Int32& height, Collections::List<UInt32>& pixels)
        {
            if (data == nullptr || length < 6 + 16)
            {
                return false;
            }
            auto readUInt16 = [&](ASL::SizeType offset) -> UInt32
            {
                return static_cast<UInt32>(data[offset]) |
                       (static_cast<UInt32>(data[offset + 1]) << 8);
            };
            auto readUInt32 = [&](ASL::SizeType offset) -> UInt32
            {
                return static_cast<UInt32>(data[offset]) |
                       (static_cast<UInt32>(data[offset + 1]) << 8) |
                       (static_cast<UInt32>(data[offset + 2]) << 16) |
                       (static_cast<UInt32>(data[offset + 3]) << 24);
            };

            if (readUInt16(0) != 0 || readUInt16(2) != 1)
            {
                return false;
            }
            const UInt32 count = readUInt16(4);
            if (count == 0)
            {
                return false;
            }

            UInt32 bestIndex = 0;
            UInt32 bestArea = 0;
            for (UInt32 i = 0; i < count; ++i)
            {
                const ASL::SizeType entryOffset = 6 + static_cast<ASL::SizeType>(i) * 16;
                if (entryOffset + 16 > length)
                {
                    break;
                }
                const UInt32 entryWidth = data[entryOffset] == 0 ? 256 : data[entryOffset];
                const UInt32 entryHeight = data[entryOffset + 1] == 0 ? 256 : data[entryOffset + 1];
                const UInt32 area = entryWidth * entryHeight;
                if (area > bestArea)
                {
                    bestArea = area;
                    bestIndex = i;
                }
            }

            const ASL::SizeType entryOffset = 6 + static_cast<ASL::SizeType>(bestIndex) * 16;
            const UInt32 imageSize = readUInt32(entryOffset + 8);
            const UInt32 imageOffset = readUInt32(entryOffset + 12);
            if (imageOffset + imageSize > length || imageSize < 8)
            {
                return false;
            }

            const Byte* image = data + imageOffset;
            // PNG？
            if (image[0] == 0x89 && image[1] == 0x50 && image[2] == 0x4E && image[3] == 0x47)
            {
                return PngCodec::Decode(image, imageSize, width, height, pixels);
            }

            // BMP DIB（无 BITMAPFILEHEADER）
            if (imageSize < 40)
            {
                return false;
            }
            const UInt32 headerSize = readUInt32(0);
            if (headerSize < 40)
            {
                return false;
            }
            const UInt32 dibWidth = readUInt32(4);
            const UInt32 dibHeight = readUInt32(8) / 2;   // XOR + AND 两张
            const UInt32 bitCount = readUInt16(14);
            const UInt32 compression = readUInt32(16);
            if (dibWidth == 0 || dibHeight == 0 || compression != 0 ||
                (bitCount != 24 && bitCount != 32))
            {
                return false;
            }

            width = static_cast<Int32>(dibWidth);
            height = static_cast<Int32>(dibHeight);
            pixels.Resize(static_cast<ASL::SizeType>(width) * static_cast<ASL::SizeType>(height));
            for (ASL::SizeType i = 0; i < pixels.Count(); ++i)
            {
                pixels[i] = 0xFF000000u;
            }

            const ASL::SizeType bytesPerPixel = bitCount / 8;
            const ASL::SizeType rowBytes = ((static_cast<ASL::SizeType>(dibWidth) * bitCount + 31) / 32) * 4;
            const ASL::SizeType pixelStart = headerSize;
            for (ASL::SizeType y = 0; y < static_cast<ASL::SizeType>(dibHeight); ++y)
            {
                const ASL::SizeType sourceRow = static_cast<ASL::SizeType>(dibHeight) - 1 - y;
                const ASL::SizeType rowOffset = pixelStart + sourceRow * rowBytes;
                if (rowOffset + rowBytes > imageSize)
                {
                    return false;
                }
                for (ASL::SizeType x = 0; x < static_cast<ASL::SizeType>(dibWidth); ++x)
                {
                    const ASL::SizeType offset = rowOffset + x * bytesPerPixel;
                    const Byte blue = image[offset];
                    const Byte green = image[offset + 1];
                    const Byte red = image[offset + 2];
                    const Byte alpha = bitCount == 32 ? image[offset + 3] : 0xFF;
                    pixels[y * static_cast<ASL::SizeType>(dibWidth) + x] =
                        (static_cast<UInt32>(alpha) << 24) | (static_cast<UInt32>(red) << 16) |
                        (static_cast<UInt32>(green) << 8) | static_cast<UInt32>(blue);
                }
            }
            return true;
        }
    };
}  // namespace ASL::Drawing::Codecs

#endif  // ASL_ENABLE_DRAWING
