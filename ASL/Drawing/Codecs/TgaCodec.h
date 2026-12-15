#pragma once

// ============================================================================
//  ASL/Drawing/Codecs/TgaCodec.h
//  TGA（Truevision Targa）读写
//
//  为什么还值得支持
//  --------------------------------------------------------------------------
//  TGA 的头只有 18 字节、没有压缩算法复杂度（RLE 是逐像素的），解码只需要
//  几百行；它是截图工具、游戏引擎、3D 软件之间最省事的无损中转格式之一。
//
//  支持范围
//  --------------------------------------------------------------------------
//    图像类型  2 / 10 —— 未压缩 / RLE 真彩（24 位 BGR、32 位 BGRA）
//              3 / 11 —— 未压缩 / RLE 灰度（8 位）
//    方向       image descriptor 的 bit4（左右）与 bit5（上下）四种组合都接受，
//               解码后统一输出为"左上角原点、行优先"的 ARGB 序列
//    编码       固定写 32 位 BGRA、自上而下（兼容性最好，且保留 alpha）；
//               可选 RLE
//    不支持     colorMapType=1 的调色板 TGA、16 位（A1R5G5B5）以及带 ID 字段
//               的非零交错的 TGA 2.0 扩展区——遇到时明确返回 false
//
//  与 Rle.h 的分工
//  --------------------------------------------------------------------------
//  Rle.h 的 TgaRle 是**按字节**打包的通用实现；TGA 的 RLE 是按**像素**计数的
//  （计数器后面跟的是 bpp/8 个字节而不是 1 个字节），两者不能混用。因此这里
//  单独实现按像素的 RLE，避免把"字节数"当成"像素数"这种典型的解码错位。
//
//  设计
//  --------------------------------------------------------------------------
//  * 所有读取都先做长度检查，截断文件返回 false 而不是读出越界数据；
//  * RLE 包声明的像素数超过剩余应有像素数时直接判为非法（防止解压放大）；
//  * 编码方向固定自上而下，解码兼容四种方向，因此 round-trip 不丢方向信息
//    之外的任何内容（TGA 的 origin 本身不表示像素内容）；
//  * 全透明像素的 RGB 原样保留，不做预乘。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Collections/Span.h"
#include "../../Core/Features.h"
#include "../../Core/Types.h"

#if ASL_ENABLE_DRAWING

namespace ASL::Drawing::Codecs
{
    /// <summary>TGA 编解码。</summary>
    class TgaCodec final
    {
    private:
        /// <summary>TGA 头长度。</summary>
        static constexpr SizeType HeaderSize = 18;

        /// <summary>读 16 位小端。</summary>
        /// <param name="data">数据起点。</param>
        /// <returns>16 位值。</returns>
        [[nodiscard]] static UInt16 ReadUInt16(const Byte* data) noexcept
        {
            return static_cast<UInt16>(data[0] | (static_cast<UInt16>(data[1]) << 8));
        }

        /// <summary>写 16 位小端。</summary>
        /// <param name="data">目标。</param>
        /// <param name="value">值。</param>
        static void WriteUInt16(Byte* data, UInt16 value) noexcept
        {
            data[0] = static_cast<Byte>(value & 0xFFu);
            data[1] = static_cast<Byte>((value >> 8) & 0xFFu);
        }

    public:
        /// <summary>按头部字段判断是否像 TGA（不做解码）。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        /// <returns>头部自洽时 true。</returns>
        [[nodiscard]] static bool LooksLikeTga(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < HeaderSize)
            {
                return false;
            }
            // TGA 2.0 的 footer 是强特征
            if (length >= 26)
            {
                static const char signature[] = "TRUEVISION-XFILE.";
                bool matched = true;
                for (SizeType index = 0; index < sizeof(signature) - 1; ++index)
                {
                    if (data[length - 18 + index] != static_cast<Byte>(signature[index]))
                    {
                        matched = false;
                        break;
                    }
                }
                if (matched)
                {
                    return true;
                }
            }
            // 老式 TGA 没有 footer，只能看头字段是否自洽
            const Byte colorMapType = data[1];
            const Byte imageType = data[2];
            const Byte bitsPerPixel = data[16];
            if (colorMapType > 1)
            {
                return false;
            }
            const bool typeKnown = imageType == 2 || imageType == 3 || imageType == 10 ||
                                   imageType == 11 || imageType == 1 || imageType == 9;
            if (!typeKnown)
            {
                return false;
            }
            if (bitsPerPixel != 8 && bitsPerPixel != 15 && bitsPerPixel != 16 &&
                bitsPerPixel != 24 && bitsPerPixel != 32)
            {
                return false;
            }
            const UInt16 width = ReadUInt16(data + 12);
            const UInt16 height = ReadUInt16(data + 14);
            return width > 0 && height > 0;
        }

        /// <summary>解码 TGA 到 ARGB 像素（左上角原点、行优先）。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">字节数。</param>
        /// <param name="width">输出宽度。</param>
        /// <param name="height">输出高度。</param>
        /// <param name="pixels">输出像素。</param>
        /// <returns>格式不支持或数据截断时 false。</returns>
        [[nodiscard]] static bool Decode(const Byte* data, SizeType length, Int32& width,
                                         Int32& height, Collections::List<UInt32>& pixels)
        {
            if (data == nullptr || length < HeaderSize)
            {
                return false;
            }
            const Byte idLength = data[0];
            const Byte colorMapType = data[1];
            const Byte imageType = data[2];
            const UInt16 bitsPerPixel = data[16];
            const Byte descriptor = data[17];
            const UInt16 rawWidth = ReadUInt16(data + 12);
            const UInt16 rawHeight = ReadUInt16(data + 14);
            if (rawWidth == 0 || rawHeight == 0)
            {
                return false;
            }

            const bool rle = imageType == 10 || imageType == 11;
            const bool grayscale = imageType == 3 || imageType == 11;
            const bool trueColor = imageType == 2 || imageType == 10;
            if (!grayscale && !trueColor)
            {
                return false;   // 调色板（1/9）与未知类型
            }
            if (colorMapType != 0)
            {
                return false;   // 带调色板的真彩 TGA 也拒绝，避免误读色表
            }
            if (grayscale && bitsPerPixel != 8)
            {
                return false;
            }
            if (trueColor && bitsPerPixel != 24 && bitsPerPixel != 32)
            {
                return false;
            }

            const SizeType bytesPerPixel = static_cast<SizeType>(bitsPerPixel) / 8u;
            const SizeType totalPixels = static_cast<SizeType>(rawWidth) *
                                         static_cast<SizeType>(rawHeight);
            SizeType offset = HeaderSize + static_cast<SizeType>(idLength);
            if (offset > length)
            {
                return false;
            }

            // 先把原始像素字节解出来（RLE 展开成定长序列）
            Collections::List<Byte> raw;
            raw.Reserve(totalPixels * bytesPerPixel);
            if (rle)
            {
                SizeType written = 0;
                while (written < totalPixels)
                {
                    if (offset >= length)
                    {
                        return false;
                    }
                    const Byte packet = data[offset];
                    ++offset;
                    const SizeType count = static_cast<SizeType>(packet & 0x7Fu) + 1u;
                    if (written + count > totalPixels)
                    {
                        return false;   // 包声明的像素数超出图像规模
                    }
                    if ((packet & 0x80u) != 0)
                    {
                        if (length - offset < bytesPerPixel)
                        {
                            return false;
                        }
                        for (SizeType repeat = 0; repeat < count; ++repeat)
                        {
                            for (SizeType byte = 0; byte < bytesPerPixel; ++byte)
                            {
                                raw.PushBack(data[offset + byte]);
                            }
                        }
                        offset += bytesPerPixel;
                    }
                    else
                    {
                        const SizeType span = count * bytesPerPixel;
                        if (length - offset < span)
                        {
                            return false;
                        }
                        for (SizeType byte = 0; byte < span; ++byte)
                        {
                            raw.PushBack(data[offset + byte]);
                        }
                        offset += span;
                    }
                    written += count;
                }
            }
            else
            {
                const SizeType span = totalPixels * bytesPerPixel;
                if (length - offset < span)
                {
                    return false;
                }
                for (SizeType byte = 0; byte < span; ++byte)
                {
                    raw.PushBack(data[offset + byte]);
                }
            }

            const bool topDown = (descriptor & 0x20u) != 0;
            const bool rightToLeft = (descriptor & 0x10u) != 0;
            Collections::List<UInt32> result;
            result.Reserve(totalPixels);
            for (Int32 y = 0; y < static_cast<Int32>(rawHeight); ++y)
            {
                const Int32 sourceRow = topDown
                    ? y
                    : (static_cast<Int32>(rawHeight) - 1 - y);
                for (Int32 x = 0; x < static_cast<Int32>(rawWidth); ++x)
                {
                    const Int32 sourceColumn = rightToLeft
                        ? (static_cast<Int32>(rawWidth) - 1 - x)
                        : x;
                    const SizeType source =
                        (static_cast<SizeType>(sourceRow) * static_cast<SizeType>(rawWidth) +
                         static_cast<SizeType>(sourceColumn)) * bytesPerPixel;
                    if (grayscale)
                    {
                        const UInt32 gray = raw[source];
                        result.PushBack(0xFF000000u | (gray << 16) | (gray << 8) | gray);
                    }
                    else
                    {
                        const UInt32 blue = raw[source];
                        const UInt32 green = raw[source + 1];
                        const UInt32 red = raw[source + 2];
                        const UInt32 alpha = bytesPerPixel == 4 ? raw[source + 3] : 0xFFu;
                        result.PushBack((alpha << 24) | (red << 16) | (green << 8) | blue);
                    }
                }
            }

            width = static_cast<Int32>(rawWidth);
            height = static_cast<Int32>(rawHeight);
            pixels = std::move(result);
            return true;
        }

        /// <summary>编码为 TGA（32 位 BGRA、自上而下）。</summary>
        /// <param name="width">宽度。</param>
        /// <param name="height">高度。</param>
        /// <param name="pixels">ARGB 像素，长度至少 width*height。</param>
        /// <param name="output">输出字节。</param>
        /// <param name="useRle">是否使用 RLE 压缩，默认开启。</param>
        static void Encode(Int32 width, Int32 height, Collections::Span<const UInt32> pixels,
                           Collections::List<Byte>& output, bool useRle = true)
        {
            output.Clear();
            if (width <= 0 || height <= 0 ||
                pixels.Count() < static_cast<SizeType>(width) * static_cast<SizeType>(height))
            {
                return;
            }

            Byte header[HeaderSize] = {};
            header[0] = 0;                                     // idLength
            header[1] = 0;                                     // colorMapType
            header[2] = useRle ? 10 : 2;                       // imageType
            WriteUInt16(header + 12, static_cast<UInt16>(width));
            WriteUInt16(header + 14, static_cast<UInt16>(height));
            header[16] = 32;                                   // bitsPerPixel
            header[17] = static_cast<Byte>(0x20 | 0x08);       // 自上而下 + 8 位 alpha
            for (const Byte byte : header)
            {
                output.PushBack(byte);
            }

            const SizeType total = static_cast<SizeType>(width) * static_cast<SizeType>(height);
            // 把一个 ARGB 像素写成 BGRA 的 4 个字节
            auto appendPixel = [&output, &pixels](SizeType index)
            {
                const UInt32 color = pixels[index];
                output.PushBack(static_cast<Byte>(color & 0xFFu));          // B
                output.PushBack(static_cast<Byte>((color >> 8) & 0xFFu));   // G
                output.PushBack(static_cast<Byte>((color >> 16) & 0xFFu));  // R
                output.PushBack(static_cast<Byte>((color >> 24) & 0xFFu));  // A
            };

            if (!useRle)
            {
                for (SizeType index = 0; index < total; ++index)
                {
                    appendPixel(index);
                }
                return;
            }

            // 按像素打包：finder 找同色游程，输出 run 包或裸包（上限各 128 像素）
            SizeType position = 0;
            while (position < total)
            {
                SizeType run = 1;
                while (run < 128 && position + run < total &&
                       pixels[position + run] == pixels[position])
                {
                    ++run;
                }
                if (run >= 2)
                {
                    output.PushBack(static_cast<Byte>(0x80u | static_cast<Byte>(run - 1)));
                    appendPixel(position);
                    position += run;
                    continue;
                }
                // 裸包：一直收集到下一个长度 >= 2 的游程
                SizeType literalStart = position;
                SizeType literalCount = 0;
                while (position < total && literalCount < 128)
                {
                    if (position > literalStart &&
                        position + 1 < total && pixels[position] == pixels[position + 1])
                    {
                        break;
                    }
                    ++position;
                    ++literalCount;
                }
                output.PushBack(static_cast<Byte>(literalCount - 1));
                for (SizeType index = 0; index < literalCount; ++index)
                {
                    appendPixel(literalStart + index);
                }
            }
        }

        /// <summary>编码为 TGA（List 兼容入口）。</summary>
        /// <param name="width">宽度。</param>
        /// <param name="height">高度。</param>
        /// <param name="pixels">ARGB 像素，长度至少 width*height。</param>
        /// <param name="output">输出字节。</param>
        /// <param name="useRle">是否使用 RLE 压缩，默认开启。</param>
        static void Encode(Int32 width, Int32 height, const Collections::List<UInt32>& pixels,
                           Collections::List<Byte>& output, bool useRle = true)
        {
            Encode(width, height,
                   Collections::Span<const UInt32>(pixels.Data(), pixels.Count()), output, useRle);
        }
    };
}  // namespace ASL::Drawing::Codecs

#endif  // ASL_ENABLE_DRAWING
