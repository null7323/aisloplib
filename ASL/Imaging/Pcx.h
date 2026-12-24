#pragma once

// ============================================================================
//  ASL/Imaging/Pcx.h
//  PCX（ZSoft Paintbrush）8 位图像解码与 RGB 编码
//
//  背景
//  --------------------------------------------------------------------------
//  PCX 由 128 字节头与逐扫描线 RLE 数据组成。本模块支持最常见的两种 8 位
//  布局：单平面（256 色调色板，调色板位于数据之后的 0x0C 标记后）与三平面
//  （R/G/B 各一段）。每个平面每行固定 bytesPerLine 字节，行尾可能有填充。
//  RLE 用最高两位为 11 的字节表示「重复次数 + 下一字节」，单字节大于等于
//  0xC0 时必须转义。输出统一为 RGB 8 位；编码固定写三平面、版本 5。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 只接受 8 位、1 或 3 平面、编码方式 1；其它组合返回 false；
//  * 宽高由 xmin/xmax/ymin/ymax 计算，必须非零且不超过 65535；
//  * bytesPerLine 必须不小于宽度；单平面必须带 0x0C + 768 字节调色板；
//  * RLE 运行不得跨扫描线或越界；截断、缺调色板、尾随字节均拒绝；
//  * 编码把宽度补齐到偶数字节，不写 16 色头调色板内容（全部置零）。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <vector>

namespace ASL::Imaging
{
    /// <summary>PCX 图像（RGB 8 位）。</summary>
    struct PcxImage final
    {
        /// <summary>宽度。</summary>
        UInt16 Width = 0;
        /// <summary>高度。</summary>
        UInt16 Height = 0;
        /// <summary>RGB 像素（宽×高×3）。</summary>
        std::vector<UInt8> Pixels;
    };

    /// <summary>PCX 编解码器。</summary>
    class PcxCodec final
    {
    public:
        /// <summary>文件头长度。</summary>
        static constexpr SizeType HeaderSize = 128;
        /// <summary>VGA 调色板长度。</summary>
        static constexpr SizeType PaletteSize = 768;
        /// <summary>最大像素数。</summary>
        static constexpr UInt32 MaximumPixels = 1u << 28;

        /// <summary>构造 <c>PcxCodec</c>：按参数初始化实例。</summary>
        PcxCodec() = delete;

        /// <summary>解码 PCX 数据。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="size">字节数。</param>
        /// <param name="image">输出；失败时保持原值。</param>
        /// <returns>头部、RLE 与调色板均合法时返回 true。</returns>
        [[nodiscard]] static bool Decode(const UInt8* data, SizeType size,
                                         PcxImage& image)
        {
            if (data == nullptr || size < HeaderSize)
            {
                return false;
            }
            if (data[0] != 0x0A || data[2] != 1 || data[3] != 8)
            {
                return false;
            }
            const UInt8 version = data[1];
            if (version != 0 && version != 2 && version != 3 && version != 5)
            {
                return false;
            }
            const UInt16 xmin = ReadUInt16(data + 4);
            const UInt16 ymin = ReadUInt16(data + 6);
            const UInt16 xmax = ReadUInt16(data + 8);
            const UInt16 ymax = ReadUInt16(data + 10);
            if (xmax < xmin || ymax < ymin)
            {
                return false;
            }
            const UInt32 width = static_cast<UInt32>(xmax) - xmin + 1u;
            const UInt32 height = static_cast<UInt32>(ymax) - ymin + 1u;
            if (width > 65535u || height > 65535u)
            {
                return false;
            }
            const UInt64 pixelCount = static_cast<UInt64>(width) * height;
            if (pixelCount == 0 || pixelCount > MaximumPixels)
            {
                return false;
            }
            const UInt8 planes = data[65];
            const UInt16 bytesPerLine = ReadUInt16(data + 66);
            if ((planes != 1 && planes != 3) || bytesPerLine < width)
            {
                return false;
            }
            SizeType offset = HeaderSize;
            std::vector<UInt8> line;
            std::vector<UInt8> indices;
            if (planes == 1)
            {
                indices.resize(static_cast<SizeType>(width) * height);
            }
            PcxImage parsed;
            parsed.Width = static_cast<UInt16>(width);
            parsed.Height = static_cast<UInt16>(height);
            parsed.Pixels.assign(static_cast<SizeType>(width) * height * 3, 0);
            for (UInt32 row = 0; row < height; ++row)
            {
                for (UInt8 plane = 0; plane < planes; ++plane)
                {
                    if (!DecodeLine(data, size, offset, bytesPerLine, line))
                    {
                        return false;
                    }
                    if (planes == 1)
                    {
                        for (UInt32 column = 0; column < width; ++column)
                        {
                            indices[static_cast<SizeType>(row) * width + column]
                                = line[column];
                        }
                    }
                    else
                    {
                        for (UInt32 column = 0; column < width; ++column)
                        {
                            parsed.Pixels[
                                (static_cast<SizeType>(row) * width + column)
                                * 3 + plane] = line[column];
                        }
                    }
                }
            }
            if (planes == 1)
            {
                if (size - offset < 1u + PaletteSize
                    || data[offset] != 0x0C)
                {
                    return false;
                }
                ++offset;
                const UInt8* palette = data + offset;
                offset += PaletteSize;
                if (offset != size)
                {
                    return false;
                }
                for (SizeType pixel = 0; pixel < indices.size(); ++pixel)
                {
                    const UInt8 index = indices[pixel];
                    parsed.Pixels[pixel * 3] = palette[index * 3];
                    parsed.Pixels[pixel * 3 + 1] = palette[index * 3 + 1];
                    parsed.Pixels[pixel * 3 + 2] = palette[index * 3 + 2];
                }
            }
            else if (offset != size)
            {
                return false;
            }
            image = std::move(parsed);
            return true;
        }

        /// <summary>编码为三平面 PCX。</summary>
        /// <param name="image">RGB 图像。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>尺寸与像素数组一致时返回 true。</returns>
        [[nodiscard]] static bool Encode(const PcxImage& image,
                                         std::vector<UInt8>& output)
        {
            output.clear();
            if (image.Width == 0 || image.Height == 0)
            {
                return false;
            }
            const UInt64 expected = static_cast<UInt64>(image.Width)
                                    * image.Height * 3;
            if (image.Pixels.size() != expected)
            {
                return false;
            }
            const SizeType bytesPerLine =
                static_cast<SizeType>(image.Width) + (image.Width & 1u);
            if (bytesPerLine > 0xFFFFu)
            {
                return false;
            }
            output.assign(HeaderSize, 0);
            output[0] = 0x0A;
            output[1] = 5;
            output[2] = 1;
            output[3] = 8;
            WriteUInt16(output.data() + 4, 0);
            WriteUInt16(output.data() + 6, 0);
            WriteUInt16(output.data() + 8,
                        static_cast<UInt16>(image.Width - 1));
            WriteUInt16(output.data() + 10,
                        static_cast<UInt16>(image.Height - 1));
            WriteUInt16(output.data() + 12, 72);
            WriteUInt16(output.data() + 14, 72);
            output[65] = 3;
            WriteUInt16(output.data() + 66,
                        static_cast<UInt16>(bytesPerLine));
            output[68] = 1;
            std::vector<UInt8> line(bytesPerLine, 0);
            for (SizeType row = 0; row < image.Height; ++row)
            {
                for (SizeType plane = 0; plane < 3; ++plane)
                {
                    for (SizeType column = 0; column < image.Width; ++column)
                    {
                        line[column] = image.Pixels[
                            (row * image.Width + column) * 3 + plane];
                    }
                    for (SizeType column = image.Width; column < bytesPerLine;
                         ++column)
                    {
                        line[column] = 0;
                    }
                    EncodeLine(line, output);
                }
            }
            return true;
        }

    private:
        /// <summary>读小端 16 位。</summary>
        [[nodiscard]] static UInt16 ReadUInt16(const UInt8* data) noexcept
        {
            return static_cast<UInt16>(static_cast<UInt16>(data[0])
                                       | (static_cast<UInt16>(data[1]) << 8));
        }

        /// <summary>写小端 16 位。</summary>
        static void WriteUInt16(UInt8* data, UInt16 value) noexcept
        {
            data[0] = static_cast<UInt8>(value & 0xFF);
            data[1] = static_cast<UInt8>(value >> 8);
        }

        /// <summary>解码一条 RLE 扫描线。</summary>
        [[nodiscard]] static bool DecodeLine(const UInt8* data, SizeType size,
                                             SizeType& offset,
                                             SizeType bytesPerLine,
                                             std::vector<UInt8>& line)
        {
            line.assign(bytesPerLine, 0);
            SizeType produced = 0;
            while (produced < bytesPerLine)
            {
                if (offset >= size)
                {
                    return false;
                }
                const UInt8 byte = data[offset];
                ++offset;
                if ((byte & 0xC0u) == 0xC0u)
                {
                    const SizeType run = byte & 0x3Fu;
                    if (run == 0 || offset >= size
                        || run > bytesPerLine - produced)
                    {
                        return false;
                    }
                    const UInt8 value = data[offset];
                    ++offset;
                    for (SizeType index = 0; index < run; ++index)
                    {
                        line[produced] = value;
                        ++produced;
                    }
                }
                else
                {
                    line[produced] = byte;
                    ++produced;
                }
            }
            return true;
        }

        /// <summary>RLE 编码一条扫描线。</summary>
        static void EncodeLine(const std::vector<UInt8>& line,
                               std::vector<UInt8>& output)
        {
            SizeType index = 0;
            const SizeType lineSize = line.size();
            while (index < lineSize)
            {
                const UInt8 value = line[index];
                SizeType run = 1;
                while (index + run < line.size() && line[index + run] == value
                       && run < 63)
                {
                    ++run;
                }
                if (run > 1 || (value & 0xC0u) == 0xC0u)
                {
                    output.push_back(
                        static_cast<UInt8>(0xC0u | static_cast<UInt8>(run)));
                    output.push_back(value);
                }
                else
                {
                    output.push_back(value);
                }
                index += run;
            }
        }
    };
}  // namespace ASL::Imaging
