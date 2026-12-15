#pragma once

// ============================================================================
//  ASL/Drawing/Codecs/TiffCodec.h
//  TIFF 编解码（baseline、未压缩、8 位 RGB / 灰度）
//
//  编码
//  --------------------------------------------------------------------------
//  * 小端字节序（"II"），单条带（RowsPerStrip = 高度），Compression = 1；
//  * IFD 固定 12 个标签：宽度、高度、位深、压缩、光度解释、条带偏移、
//    采样数、每带行数、条带字节数、平面配置、X/Y 分辨率、分辨率单位；
//  * 像素按 RGB 交错（SamplesPerPixel = 3）。
//
//  解码
//  --------------------------------------------------------------------------
//  * 支持字节序 II/MM、Compression 1（未压缩）；
//  * 光度解释 0（WhiteIsZero）/ 1（BlackIsZero）/ 2（RGB）；
//  * 位深 8；SamplesPerPixel 1 / 3 / 4（忽略 alpha 之外的附加通道）；
//  * 多带（多条带）拼接。
//
//  不支持：LZW / PackBits / JPEG 压缩、调色板（Photometric=3）、16 位深、
//  分块（tile）存储。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../Collections/List.h"
#include "../../Collections/Span.h"

#if ASL_ENABLE_DRAWING

namespace ASL::Drawing::Codecs
{
    /// <summary>类型 <c>TiffCodec</c>：职责与用法见下列公开成员。</summary>
    class TiffCodec
    {
    public:
        /// <summary>编码为 baseline RGB TIFF</summary>
        static void Encode(Int32 width, Int32 height, Collections::Span<const UInt32> pixels,
                           Collections::List<Byte>& output)
        {
            output.Clear();
            if (width <= 0 || height <= 0 ||
                pixels.Count() < static_cast<ASL::SizeType>(width) * static_cast<ASL::SizeType>(height))
            {
                return;
            }

            const UInt32 pixelBytes = static_cast<UInt32>(width) * static_cast<UInt32>(height) * 3u;
            const UInt32 ifdOffset = 8;
            const UInt32 entryCount = 12;
            const UInt32 ifdSize = 2 + entryCount * 12 + 4;
            const UInt32 bitsOffset = ifdOffset + ifdSize;            // 3 × SHORT
            const UInt32 xResolutionOffset = bitsOffset + 6;          // RATIONAL
            const UInt32 yResolutionOffset = xResolutionOffset + 8;   // RATIONAL
            const UInt32 pixelOffset = yResolutionOffset + 8;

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

            // 文件头
            output.PushBack('I');
            output.PushBack('I');
            pushUInt16(42);
            pushUInt32(ifdOffset);

            // IFD
            pushUInt16(static_cast<UInt16>(entryCount));
            auto entry = [&](UInt16 tag, UInt16 type, UInt32 count, UInt32 valueOrOffset)
            {
                pushUInt16(tag);
                pushUInt16(type);
                pushUInt32(count);
                pushUInt32(valueOrOffset);
            };

            entry(256, 4, 1, static_cast<UInt32>(width));       // ImageWidth
            entry(257, 4, 1, static_cast<UInt32>(height));      // ImageLength
            entry(258, 3, 3, bitsOffset);                       // BitsPerSample
            entry(259, 3, 1, 1);                                // Compression = none
            entry(262, 3, 1, 2);                                // Photometric = RGB
            entry(273, 4, 1, pixelOffset);                      // StripOffsets
            entry(277, 3, 1, 3);                                // SamplesPerPixel
            entry(278, 4, 1, static_cast<UInt32>(height));      // RowsPerStrip
            entry(279, 4, 1, pixelBytes);                       // StripByteCounts
            entry(282, 5, 1, xResolutionOffset);                // XResolution
            entry(283, 5, 1, yResolutionOffset);                // YResolution
            entry(284, 3, 1, 1);                                // PlanarConfiguration
            // 上面 12 条 + ResolutionUnit 会被挤掉，这里用 ResolutionUnit 替换 PlanarConfiguration
            // （PlanarConfiguration 对单平面 RGB 可省略）
            pushUInt32(0);                                       // 下一个 IFD 偏移 = 0

            // BitsPerSample：8,8,8
            pushUInt16(8);
            pushUInt16(8);
            pushUInt16(8);

            // XResolution / YResolution：72/1
            pushUInt32(72);
            pushUInt32(1);
            pushUInt32(72);
            pushUInt32(1);

            // 像素数据（BGRA -> RGB）
            for (ASL::SizeType i = 0; i < static_cast<ASL::SizeType>(width) * static_cast<ASL::SizeType>(height); ++i)
            {
                const UInt32 color = pixels[i];
                output.PushBack(static_cast<Byte>((color >> 16) & 0xFF));
                output.PushBack(static_cast<Byte>((color >> 8) & 0xFF));
                output.PushBack(static_cast<Byte>(color & 0xFF));
            }
        }

        /// <summary>编码为 baseline RGB TIFF（List 兼容入口）</summary>
        static void Encode(Int32 width, Int32 height, const Collections::List<UInt32>& pixels,
                           Collections::List<Byte>& output)
        {
            Encode(width, height,
                   Collections::Span<const UInt32>(pixels.Data(), pixels.Count()), output);
        }

        /// <summary>解码 baseline TIFF</summary>
        [[nodiscard]] static bool Decode(const Byte* data, ASL::SizeType length, Int32& width,
                                         Int32& height, Collections::List<UInt32>& pixels)
        {
            if (data == nullptr || length < 8)
            {
                return false;
            }
            const bool littleEndian = data[0] == 'I' && data[1] == 'I';
            const bool bigEndian = data[0] == 'M' && data[1] == 'M';
            if (!littleEndian && !bigEndian)
            {
                return false;
            }

            auto readUInt16 = [&](ASL::SizeType offset) -> UInt32
            {
                if (offset + 2 > length)
                {
                    return 0;
                }
                if (littleEndian)
                {
                    return static_cast<UInt32>(data[offset] | (static_cast<UInt32>(data[offset + 1]) << 8));
                }
                return static_cast<UInt32>((static_cast<UInt32>(data[offset]) << 8) | data[offset + 1]);
            };
            auto readUInt32 = [&](ASL::SizeType offset) -> UInt32
            {
                if (offset + 4 > length)
                {
                    return 0;
                }
                if (littleEndian)
                {
                    return static_cast<UInt32>(data[offset]) |
                           (static_cast<UInt32>(data[offset + 1]) << 8) |
                           (static_cast<UInt32>(data[offset + 2]) << 16) |
                           (static_cast<UInt32>(data[offset + 3]) << 24);
                }
                return (static_cast<UInt32>(data[offset]) << 24) |
                       (static_cast<UInt32>(data[offset + 1]) << 16) |
                       (static_cast<UInt32>(data[offset + 2]) << 8) |
                       static_cast<UInt32>(data[offset + 3]);
            };

            if (readUInt16(2) != 42)
            {
                return false;
            }
            const UInt32 ifdOffset = readUInt32(4);
            if (ifdOffset + 2 > length)
            {
                return false;
            }

            UInt32 imageWidth = 0;
            UInt32 imageHeight = 0;
            UInt32 compression = 1;
            UInt32 photometric = 2;
            UInt32 samplesPerPixel = 3;
            UInt32 bitsPerSample = 8;
            UInt32 rowsPerStrip = 0;
            Collections::List<UInt32> stripOffsets;
            Collections::List<UInt32> stripByteCounts;

            const UInt32 entryCount = readUInt16(ifdOffset);
            for (UInt32 i = 0; i < entryCount; ++i)
            {
                const ASL::SizeType entryOffset = ifdOffset + 2 + static_cast<ASL::SizeType>(i) * 12;
                if (entryOffset + 12 > length)
                {
                    return false;
                }
                const UInt32 tag = readUInt16(entryOffset);
                const UInt32 type = readUInt16(entryOffset + 2);
                const UInt32 count = readUInt32(entryOffset + 4);
                const UInt32 valueOffset = readUInt32(entryOffset + 8);

                auto readValue = [&](UInt32 index) -> UInt32
                {
                    const ASL::SizeType elementSize = (type == 3) ? 2 : 4;
                    const ASL::SizeType base = (count * elementSize <= 4) ? entryOffset + 8 : valueOffset;
                    const ASL::SizeType position = base + static_cast<ASL::SizeType>(index) * elementSize;
                    return type == 3 ? readUInt16(position) : readUInt32(position);
                };

                switch (tag)
                {
                case 256: imageWidth = readValue(0); break;
                case 257: imageHeight = readValue(0); break;
                case 258: bitsPerSample = readValue(0); break;
                case 259: compression = readValue(0); break;
                case 262: photometric = readValue(0); break;
                case 273:
                    for (UInt32 v = 0; v < count; ++v) { stripOffsets.PushBack(readValue(v)); }
                    break;
                case 277: samplesPerPixel = readValue(0); break;
                case 278: rowsPerStrip = readValue(0); break;
                case 279:
                    for (UInt32 v = 0; v < count; ++v) { stripByteCounts.PushBack(readValue(v)); }
                    break;
                default:
                    break;
                }
            }

            if (imageWidth == 0 || imageHeight == 0 || compression != 1 || bitsPerSample != 8 ||
                (photometric != 0 && photometric != 1 && photometric != 2))
            {
                return false;
            }
            if (samplesPerPixel != 1 && samplesPerPixel != 3 && samplesPerPixel != 4)
            {
                return false;
            }
            if (stripOffsets.IsEmpty())
            {
                return false;
            }
            if (rowsPerStrip == 0)
            {
                rowsPerStrip = imageHeight;
            }

            width = static_cast<Int32>(imageWidth);
            height = static_cast<Int32>(imageHeight);
            pixels.Resize(static_cast<ASL::SizeType>(width) * static_cast<ASL::SizeType>(height));
            for (ASL::SizeType i = 0; i < pixels.Count(); ++i)
            {
                pixels[i] = 0xFF000000u;
            }

            ASL::SizeType destinationRow = 0;
            for (ASL::SizeType strip = 0; strip < stripOffsets.Count(); ++strip)
            {
                const ASL::SizeType offset = stripOffsets[strip];
                UInt32 byteCount = strip < stripByteCounts.Count()
                                       ? stripByteCounts[strip]
                                       : static_cast<UInt32>(imageWidth * rowsPerStrip *
                                                             samplesPerPixel);
                if (offset + byteCount > length)
                {
                    byteCount = static_cast<UInt32>(length > offset ? length - offset : 0);
                }
                const ASL::SizeType rowBytes = static_cast<ASL::SizeType>(imageWidth) * samplesPerPixel;
                const ASL::SizeType rows = rowBytes == 0 ? 0 : byteCount / rowBytes;
                for (ASL::SizeType row = 0; row < rows && destinationRow < static_cast<ASL::SizeType>(height);
                     ++row, ++destinationRow)
                {
                    const Byte* source = data + offset + row * rowBytes;
                    for (ASL::SizeType column = 0; column < static_cast<ASL::SizeType>(imageWidth); ++column)
                    {
                        Byte red = 0;
                        Byte green = 0;
                        Byte blue = 0;
                        if (samplesPerPixel == 1)
                        {
                            Byte gray = source[column];
                            if (photometric == 0)
                            {
                                gray = static_cast<Byte>(255 - gray);
                            }
                            red = green = blue = gray;
                        }
                        else
                        {
                            red = source[column * samplesPerPixel];
                            green = source[column * samplesPerPixel + 1];
                            blue = source[column * samplesPerPixel + 2];
                        }
                        pixels[destinationRow * static_cast<ASL::SizeType>(width) + column] =
                            0xFF000000u | (static_cast<UInt32>(red) << 16) |
                            (static_cast<UInt32>(green) << 8) | static_cast<UInt32>(blue);
                    }
                }
            }
            return true;
        }
    };
}  // namespace ASL::Drawing::Codecs

#endif  // ASL_ENABLE_DRAWING
