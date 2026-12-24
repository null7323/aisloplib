#pragma once

// ============================================================================
//  ASL/Drawing/Codecs/BmpCodec.h
//  BMP 编解码（Windows 位图格式，含多种位深与位域）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 解码支持：
//       位深 1 / 4 / 8（调色板）、16（BI_RGB 默认 555、BI_BITFIELDS 自定义掩码）、
//       24（BGR）、32（BGRA / BI_BITFIELDS）；
//       压缩方式 BI_RGB / BI_BITFIELDS / BI_ALPHABITFIELDS；
//       BITMAPINFOHEADER(40) 与 BITMAPV4/V5HEADER 内联掩码；
//       正高度（自下而上）与负高度（自上而下）。
//  2. 编码固定写 32bpp BI_RGB、自下而上、行 4 字节对齐：
//     这是兼容性最好的一档（GDI+ / ffmpeg / 浏览器都能读，且保留 alpha）。
//  3. 与 BMP 规范一致，行跨距按 4 字节对齐，因此解码时必须跳过填充字节。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../Collections/List.h"
#include "../../Collections/Span.h"

#if ASL_ENABLE_DRAWING

namespace ASL::Drawing::Codecs
{
    /// <summary>类型 <c>BmpCodec</c>：职责与用法见下列公开成员。</summary>
    class BmpCodec
    {
    private:
        /// <summary>执行 <c>ReadUInt16</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt16 ReadUInt16(const Byte* data) noexcept
        {
            return static_cast<UInt16>(data[0] | (static_cast<UInt16>(data[1]) << 8));
        }

        /// <summary>执行 <c>ReadUInt32</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 ReadUInt32(const Byte* data) noexcept
        {
            return static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) | (static_cast<UInt32>(data[3]) << 24);
        }

        /// <summary>执行 <c>ReadInt32</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 ReadInt32(const Byte* data) noexcept
        {
            return static_cast<Int32>(ReadUInt32(data));
        }

        /// <summary>执行 <c>WriteUInt32</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteUInt32(Collections::List<Byte>& output, UInt32 value)
        {
            output.PushBack(static_cast<Byte>(value & 0xFF));
            output.PushBack(static_cast<Byte>((value >> 8) & 0xFF));
            output.PushBack(static_cast<Byte>((value >> 16) & 0xFF));
            output.PushBack(static_cast<Byte>((value >> 24) & 0xFF));
        }

        /// <summary>从掩码取出分量，并按掩码宽度线性拉伸到 0..255</summary>
        /// <param name="pixel">其类型与用途由方法签名决定。</param>
        /// <param name="mask">位掩码。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt8 ExtractChannel(UInt32 pixel, UInt32 mask) noexcept
        {
            if (mask == 0)
            {
                return 0;
            }
            Int32 shift = 0;
            while (((mask >> shift) & 1u) == 0 && shift < 32)
            {
                ++shift;
            }
            UInt32 shifted = mask >> shift;
            UInt32 value = (pixel & mask) >> shift;
            // 掩码可能不是 8 位宽（如 555 / 565），按最大值缩放到 255
            UInt32 maxValue = shifted;
            if (maxValue == 0)
            {
                return 0;
            }
            return static_cast<UInt8>((value * 255u) / maxValue);
        }

    public:
        /// <summary>解码；成功时填充 width / height / pixels（0xAARRGGBB）</summary>
        [[nodiscard]] static bool Decode(const Byte* data, ASL::SizeType length,
                                        Int32& width, Int32& height,
                                        Collections::List<UInt32>& pixels)
        {
            if (data == nullptr || length < 26 || data[0] != 'B' || data[1] != 'M')
            {
                return false;
            }

            const UInt32 dataOffset = ReadUInt32(data + 10);
            const UInt32 headerSize = ReadUInt32(data + 14);
            if (headerSize < 40 || length < 14u + headerSize)
            {
                return false;
            }

            const Byte* header = data + 14;
            const Int32 rawWidth = ReadInt32(header + 4);
            const Int32 rawHeight = ReadInt32(header + 8);
            const UInt16 planes = ReadUInt16(header + 12);
            const UInt16 bitCount = ReadUInt16(header + 14);
            const UInt32 compression = ReadUInt32(header + 16);
            const UInt32 colorsUsed = ReadUInt32(header + 32);

            if (planes != 1 || rawWidth <= 0 || rawHeight == 0)
            {
                return false;
            }

            const bool topDown = rawHeight < 0;
            const Int32 absoluteHeight = rawHeight < 0 ? -rawHeight : rawHeight;

            // 位域掩码：V4/V5 头内联，或者 40 字节头的 BI_BITFIELDS 紧随其后
            UInt32 redMask = 0;
            UInt32 greenMask = 0;
            UInt32 blueMask = 0;
            UInt32 alphaMask = 0;
            ASL::SizeType maskOffset = 14 + 40;
            if (headerSize >= 52)
            {
                redMask = ReadUInt32(header + 40);
                greenMask = ReadUInt32(header + 44);
                blueMask = ReadUInt32(header + 48);
                if (headerSize >= 56)
                {
                    alphaMask = ReadUInt32(header + 52);
                }
            }
            if (compression == 3u || compression == 6u)
            {
                // BI_BITFIELDS / BI_ALPHABITFIELDS：40 字节头时掩码在头之后
                if (headerSize < 52)
                {
                    if (length < maskOffset + 12)
                    {
                        return false;
                    }
                    redMask = ReadUInt32(data + maskOffset);
                    greenMask = ReadUInt32(data + maskOffset + 4);
                    blueMask = ReadUInt32(data + maskOffset + 8);
                    if (compression == 6u && length >= maskOffset + 16)
                    {
                        alphaMask = ReadUInt32(data + maskOffset + 12);
                    }
                }
            }

            // 调色板（1/4/8 位），每项 4 字节：B,G,R,保留
            Collections::List<UInt32> palette;
            if (bitCount <= 8)
            {
                UInt32 entryCount = colorsUsed != 0 ? colorsUsed : (1u << bitCount);
                if (entryCount > 256u)
                {
                    entryCount = 256u;
                }
                ASL::SizeType paletteOffset = 14 + headerSize;
                if (compression == 3u || compression == 6u)
                {
                    paletteOffset = maskOffset + ((compression == 6u) ? 16u : 12u);
                }
                if (length < paletteOffset + static_cast<ASL::SizeType>(entryCount) * 4)
                {
                    return false;
                }
                for (UInt32 i = 0; i < entryCount; ++i)
                {
                    const Byte* entry = data + paletteOffset + i * 4;
                    palette.PushBack((0xFF000000u) | (static_cast<UInt32>(entry[2]) << 16) |
                                     (static_cast<UInt32>(entry[1]) << 8) | static_cast<UInt32>(entry[0]));
                }
            }

            const ASL::SizeType stride = ((static_cast<ASL::SizeType>(rawWidth) * bitCount + 31) / 32) * 4;
            const ASL::SizeType required = dataOffset + stride * static_cast<ASL::SizeType>(absoluteHeight);
            if (length < required)
            {
                return false;
            }

            // 16 位默认掩码：BI_RGB 时是 X1R5G5B5
            if (bitCount == 16 && redMask == 0 && greenMask == 0 && blueMask == 0)
            {
                redMask = 0x7C00u;
                greenMask = 0x03E0u;
                blueMask = 0x001Fu;
            }

            pixels.Resize(static_cast<ASL::SizeType>(rawWidth) * static_cast<ASL::SizeType>(absoluteHeight));

            for (Int32 y = 0; y < absoluteHeight; ++y)
            {
                // 自下而上存储：文件里的第一行是图像最后一行
                const Int32 targetRow = topDown ? y : (absoluteHeight - 1 - y);
                const Byte* row = data + dataOffset + stride * static_cast<ASL::SizeType>(y);
                for (Int32 x = 0; x < rawWidth; ++x)
                {
                    UInt32 argb = 0;
                    switch (bitCount)
                    {
                        case 32:
                        {
                            UInt32 value = ReadUInt32(row + static_cast<ASL::SizeType>(x) * 4);
                            if (redMask != 0 || greenMask != 0 || blueMask != 0)
                            {
                                UInt8 r = ExtractChannel(value, redMask);
                                UInt8 g = ExtractChannel(value, greenMask);
                                UInt8 b = ExtractChannel(value, blueMask);
                                UInt8 a = alphaMask != 0 ? ExtractChannel(value, alphaMask) : 255;
                                argb = (static_cast<UInt32>(a) << 24) | (static_cast<UInt32>(r) << 16) |
                                       (static_cast<UInt32>(g) << 8) | static_cast<UInt32>(b);
                            }
                            else
                            {
                                // BI_RGB 32bpp：BGRA，第 4 字节是 alpha
                                UInt8 b = row[static_cast<ASL::SizeType>(x) * 4];
                                UInt8 g = row[static_cast<ASL::SizeType>(x) * 4 + 1];
                                UInt8 r = row[static_cast<ASL::SizeType>(x) * 4 + 2];
                                UInt8 a = row[static_cast<ASL::SizeType>(x) * 4 + 3];
                                argb = (static_cast<UInt32>(a) << 24) | (static_cast<UInt32>(r) << 16) |
                                       (static_cast<UInt32>(g) << 8) | static_cast<UInt32>(b);
                            }
                            break;
                        }
                        case 24:
                        {
                            UInt8 b = row[static_cast<ASL::SizeType>(x) * 3];
                            UInt8 g = row[static_cast<ASL::SizeType>(x) * 3 + 1];
                            UInt8 r = row[static_cast<ASL::SizeType>(x) * 3 + 2];
                            argb = 0xFF000000u | (static_cast<UInt32>(r) << 16) |
                                   (static_cast<UInt32>(g) << 8) | static_cast<UInt32>(b);
                            break;
                        }
                        case 16:
                        {
                            UInt16 value = ReadUInt16(row + static_cast<ASL::SizeType>(x) * 2);
                            UInt8 r = ExtractChannel(value, redMask);
                            UInt8 g = ExtractChannel(value, greenMask);
                            UInt8 b = ExtractChannel(value, blueMask);
                            UInt8 a = alphaMask != 0 ? ExtractChannel(value, alphaMask) : 255;
                            argb = (static_cast<UInt32>(a) << 24) | (static_cast<UInt32>(r) << 16) |
                                   (static_cast<UInt32>(g) << 8) | static_cast<UInt32>(b);
                            break;
                        }
                        case 8:
                        {
                            UInt32 index = row[x];
                            argb = index < palette.Count() ? palette[index] : 0xFF000000u;
                            break;
                        }
                        case 4:
                        {
                            Byte packed = row[x / 2];
                            UInt32 index = (x % 2 == 0) ? static_cast<UInt32>(packed >> 4)
                                                        : static_cast<UInt32>(packed & 0x0F);
                            argb = index < palette.Count() ? palette[index] : 0xFF000000u;
                            break;
                        }
                        case 1:
                        {
                            Byte packed = row[x / 8];
                            UInt32 index = (static_cast<UInt32>(packed) >> (7 - (x % 8))) & 1u;
                            argb = index < palette.Count() ? palette[index] : 0xFF000000u;
                            break;
                        }
                        default:
                            return false;
                    }
                    pixels[static_cast<ASL::SizeType>(targetRow) * static_cast<ASL::SizeType>(rawWidth) +
                           static_cast<ASL::SizeType>(x)] = argb;
                }
            }

            width = rawWidth;
            height = absoluteHeight;
            return true;
        }

        /// <summary>编码为 32bpp BI_RGB、自下而上的 BMP</summary>
        static void Encode(Int32 width, Int32 height, Collections::Span<const UInt32> pixels,
                           Collections::List<Byte>& output)
        {
            output.Clear();
            // 防御：宽高必须为正且像素缓冲足够长，否则按 y*width+x 索引会越界。
            if (width <= 0 || height <= 0 ||
                pixels.Count() < static_cast<ASL::SizeType>(width) * static_cast<ASL::SizeType>(height))
            {
                return;
            }
            const ASL::SizeType stride = static_cast<ASL::SizeType>(width) * 4;
            const ASL::SizeType imageSize = stride * static_cast<ASL::SizeType>(height);
            const UInt32 fileSize = static_cast<UInt32>(14 + 40 + imageSize);

            output.Reserve(14 + 40 + static_cast<SizeType>(imageSize));
            output.PushBack('B');
            output.PushBack('M');
            WriteUInt32(output, fileSize);
            WriteUInt32(output, 0);                       // 保留
            WriteUInt32(output, 14 + 40);                 // 像素数据偏移

            // BITMAPINFOHEADER
            WriteUInt32(output, 40);
            WriteUInt32(output, static_cast<UInt32>(width));
            WriteUInt32(output, static_cast<UInt32>(height));   // 正高度 = 自下而上
            output.PushBack(1);
            output.PushBack(0);                            // planes = 1
            output.PushBack(32);
            output.PushBack(0);                            // bitCount = 32
            WriteUInt32(output, 0);                        // BI_RGB
            WriteUInt32(output, static_cast<UInt32>(imageSize));
            WriteUInt32(output, 2835);                     // 72 DPI
            WriteUInt32(output, 2835);
            WriteUInt32(output, 0);                        // clrUsed
            WriteUInt32(output, 0);                        // clrImportant

            for (Int32 y = height - 1; y >= 0; --y)
            {
                for (Int32 x = 0; x < width; ++x)
                {
                    UInt32 argb = pixels[static_cast<ASL::SizeType>(y) * static_cast<ASL::SizeType>(width) +
                                         static_cast<ASL::SizeType>(x)];
                    output.PushBack(static_cast<Byte>(argb & 0xFF));           // B
                    output.PushBack(static_cast<Byte>((argb >> 8) & 0xFF));    // G
                    output.PushBack(static_cast<Byte>((argb >> 16) & 0xFF));   // R
                    output.PushBack(static_cast<Byte>((argb >> 24) & 0xFF));   // A
                }
            }
        }

        /// <summary>编码为 32bpp BI_RGB、自下而上的 BMP（List 兼容入口）</summary>
        static void Encode(Int32 width, Int32 height, const Collections::List<UInt32>& pixels,
                           Collections::List<Byte>& output)
        {
            Encode(width, height,
                   Collections::Span<const UInt32>(pixels.Data(), pixels.Count()), output);
        }
    };
}  // namespace ASL::Drawing::Codecs

#endif  // ASL_ENABLE_DRAWING
