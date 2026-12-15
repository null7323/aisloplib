#pragma once

// ============================================================================
//  ASL/Imaging/Iff.h
//  IFF ILBM（Amiga 位平面图像）解码与索引色编码
//
//  背景
//  --------------------------------------------------------------------------
//  IFF 文件以 FORM 容器承载若干块：BMHD 给出宽高、位平面数与压缩方式，
//  CMAP 给出调色板，CAMG 给出 Amiga 显示模式（EHB 半亮、HAM 保持并修改），
//  BODY 给出逐行逐平面的位数据。压缩方式 1 为 ByteRun1（PackBits 变体），
//  位平面按每行补足到偶数字节，像素位从高到低。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 只接受类型 ILBM、BMHD 长度恰为 20、块不越界且奇数长度必须有填充字节；
//  * 位平面 1..8，压缩 0/1，掩码 0..3；掩码 1/3 时 BODY 多一个掩码平面，
//    位为 1 表示不透明；
//  * HAM6/HAM8 由 CAMG 的 0x800 位识别，EHB 由 0x80 位识别且仅在 6 平面
//    时展开 32 色调色板为 64 色；
//  * 像素数上限 2^22，BODY 上限 32 MiB，块数上限 64；CMAP 最多 256 色；
//  * 解码输出 RGBA8；编码只写非压缩或 ByteRun1 的索引色 ILBM。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <vector>

namespace ASL::Imaging
{
    /// <summary>IFF 调色板颜色。</summary>
    struct IffColor final
    {
        /// <summary>红。</summary>
        UInt8 Red = 0;
        /// <summary>绿。</summary>
        UInt8 Green = 0;
        /// <summary>蓝。</summary>
        UInt8 Blue = 0;
    };

    /// <summary>解码后的 ILBM 图像。</summary>
    struct IffImage final
    {
        /// <summary>宽度。</summary>
        UInt16 Width = 0;
        /// <summary>高度。</summary>
        UInt16 Height = 0;
        /// <summary>位平面数（1..8）。</summary>
        UInt8 Planes = 0;
        /// <summary>是否为 HAM6/HAM8。</summary>
        bool Ham = false;
        /// <summary>是否为 EHB 半亮模式。</summary>
        bool ExtraHalfBrite = false;
        /// <summary>BMHD 中的透明色索引。</summary>
        UInt16 TransparentColor = 0;
        /// <summary>BMHD 中的掩码方式（0..3）。</summary>
        UInt8 Masking = 0;
        /// <summary>调色板（EHB 时已扩展到 64 色）。</summary>
        std::vector<IffColor> Palette;
        /// <summary>RGBA8 像素，长度恰为 宽*高*4。</summary>
        std::vector<UInt8> Rgba;
    };

    /// <summary>IFF ILBM 编解码。</summary>
    class IffCodec final
    {
    public:
        /// <summary>像素数上限。</summary>
        static constexpr SizeType MaximumPixels = 1u << 22;
        /// <summary>BODY 解码后字节数上限。</summary>
        static constexpr SizeType MaximumBodyBytes = 32u << 20;
        /// <summary>块数量上限。</summary>
        static constexpr SizeType MaximumChunks = 64;

        /// <summary>构造 <c>IffCodec</c>：按参数初始化实例。</summary>
        IffCodec() = delete;

        /// <summary>解码一个 IFF ILBM 文件。</summary>
        /// <param name="data">文件起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="image">输出；失败时保持原值。</param>
        /// <returns>容器、块与像素数据都合法时返回 true。</returns>
        [[nodiscard]] static bool Decode(const UInt8* data, SizeType size,
                                         IffImage& image)
        {
            if (data == nullptr || size < 12)
            {
                return false;
            }
            if (!EqualsId(data, "FORM") || !EqualsId(data + 8, "ILBM"))
            {
                return false;
            }
            const SizeType formSize = ReadUInt32(data + 4);
            if (formSize < 4 || formSize != size - 8)
            {
                return false;
            }
            const SizeType formEnd = size;

            bool hasHeader = false;
            bool hasPalette = false;
            bool hasBody = false;
            bool hasCamg = false;
            std::vector<UInt8> header;
            std::vector<UInt8> palette;
            std::vector<UInt8> body;
            UInt32 camg = 0;
            SizeType chunkCount = 0;
            SizeType position = 12;
            while (position < formEnd)
            {
                if (formEnd - position < 8 || ++chunkCount > MaximumChunks)
                {
                    return false;
                }
                const SizeType chunkSize = ReadUInt32(data + position + 4);
                const SizeType chunkData = position + 8;
                if (chunkSize > formEnd - chunkData)
                {
                    return false;
                }
                const SizeType next =
                    chunkData + chunkSize + (chunkSize & 1u);
                if (next > formEnd)
                {
                    return false;
                }
                if (EqualsId(data + position, "BMHD"))
                {
                    if (hasHeader || chunkSize != 20)
                    {
                        return false;
                    }
                    header.assign(data + chunkData, data + chunkData + 20);
                    hasHeader = true;
                }
                else if (EqualsId(data + position, "CMAP"))
                {
                    if (hasPalette || chunkSize == 0 || (chunkSize % 3) != 0
                        || chunkSize > 768)
                    {
                        return false;
                    }
                    palette.assign(data + chunkData,
                                   data + chunkData + chunkSize);
                    hasPalette = true;
                }
                else if (EqualsId(data + position, "CAMG"))
                {
                    if (hasCamg || chunkSize != 4)
                    {
                        return false;
                    }
                    camg = ReadUInt32(data + chunkData);
                    hasCamg = true;
                }
                else if (EqualsId(data + position, "BODY"))
                {
                    if (hasBody || chunkSize == 0
                        || chunkSize > MaximumBodyBytes)
                    {
                        return false;
                    }
                    body.assign(data + chunkData,
                                data + chunkData + chunkSize);
                    hasBody = true;
                }
                position = next;
            }
            if (!hasHeader || !hasPalette || !hasBody)
            {
                return false;
            }

            const SizeType width = ReadUInt16(header.data());
            const SizeType height = ReadUInt16(header.data() + 2);
            const UInt8 planes = header[8];
            const UInt8 masking = header[9];
            const UInt8 compression = header[10];
            const UInt16 transparent = ReadUInt16(header.data() + 12);
            if (width == 0 || height == 0 || planes == 0 || planes > 8
                || masking > 3 || compression > 1)
            {
                return false;
            }
            const UInt64 pixelCount =
                static_cast<UInt64>(width) * height;
            if (pixelCount > MaximumPixels)
            {
                return false;
            }
            const bool ham = (camg & 0x800u) != 0;
            const bool ehb = (camg & 0x80u) != 0;
            if (ham && planes != 6 && planes != 8)
            {
                return false;
            }
            const bool hasMaskPlane = masking == 1 || masking == 3;
            const SizeType totalPlanes =
                planes + (hasMaskPlane ? 1 : 0);
            const SizeType rowBytes = ((width + 15) / 16) * 2;
            const UInt64 planarSize = static_cast<UInt64>(rowBytes) * height
                                      * totalPlanes;
            if (planarSize > MaximumBodyBytes)
            {
                return false;
            }
            std::vector<UInt8> planar;
            if (compression == 0)
            {
                if (body.size() != static_cast<SizeType>(planarSize))
                {
                    return false;
                }
                planar = std::move(body);
            }
            else
            {
                if (!DecodeByteRun1(body.data(), body.size(),
                                    static_cast<SizeType>(planarSize),
                                    planar))
                {
                    return false;
                }
            }

            IffImage decoded;
            decoded.Width = static_cast<UInt16>(width);
            decoded.Height = static_cast<UInt16>(height);
            decoded.Planes = planes;
            decoded.Ham = ham;
            decoded.ExtraHalfBrite = ehb && planes == 6 && !ham;
            decoded.TransparentColor = transparent;
            decoded.Masking = masking;
            for (SizeType index = 0; index + 2 < palette.size(); index += 3)
            {
                IffColor color;
                color.Red = palette[index];
                color.Green = palette[index + 1];
                color.Blue = palette[index + 2];
                decoded.Palette.push_back(color);
            }
            if (decoded.ExtraHalfBrite)
            {
                std::vector<IffColor> expanded;
                expanded.reserve(64);
                for (SizeType index = 0; index < 32; ++index)
                {
                    expanded.push_back(index < decoded.Palette.size()
                                           ? decoded.Palette[index]
                                           : IffColor{});
                }
                for (SizeType index = 0; index < 32; ++index)
                {
                    const IffColor base = expanded[index];
                    IffColor half;
                    half.Red = static_cast<UInt8>(base.Red / 2);
                    half.Green = static_cast<UInt8>(base.Green / 2);
                    half.Blue = static_cast<UInt8>(base.Blue / 2);
                    expanded.push_back(half);
                }
                decoded.Palette = std::move(expanded);
            }
            decoded.Rgba.assign(static_cast<SizeType>(pixelCount) * 4, 0);

            UInt8 red = 0;
            UInt8 green = 0;
            UInt8 blue = 0;
            for (SizeType y = 0; y < height; ++y)
            {
                if (ham)
                {
                    red = 0;
                    green = 0;
                    blue = 0;
                }
                for (SizeType x = 0; x < width; ++x)
                {
                    SizeType index = 0;
                    for (SizeType plane = 0; plane < planes; ++plane)
                    {
                        const UInt8* row =
                            planar.data() + (y * totalPlanes + plane) * rowBytes;
                        index |= static_cast<SizeType>(
                                     (row[x / 8] >> (7 - (x % 8))) & 1u)
                                 << plane;
                    }
                    bool opaque = true;
                    if (hasMaskPlane)
                    {
                        const UInt8* row = planar.data()
                                           + (y * totalPlanes + planes)
                                                 * rowBytes;
                        opaque = ((row[x / 8] >> (7 - (x % 8))) & 1u) != 0;
                    }
                    if (ham)
                    {
                        const UInt8 control = planes == 6
                                                  ? static_cast<UInt8>(index >> 4)
                                                  : static_cast<UInt8>(index >> 6);
                        const UInt8 value = planes == 6
                                                ? static_cast<UInt8>(index & 0x0Fu)
                                                : static_cast<UInt8>(index & 0x3Fu);
                        switch (control)
                        {
                            case 0:
                            {
                                if (value < decoded.Palette.size())
                                {
                                    const IffColor color =
                                        decoded.Palette[value];
                                    red = color.Red;
                                    green = color.Green;
                                    blue = color.Blue;
                                }
                                else
                                {
                                    red = 0;
                                    green = 0;
                                    blue = 0;
                                }
                                break;
                            }
                            case 1:
                                blue = ExpandHam(value, planes == 6);
                                break;
                            case 2:
                                red = ExpandHam(value, planes == 6);
                                break;
                            default:
                                green = ExpandHam(value, planes == 6);
                                break;
                        }
                    }
                    else
                    {
                        if (index < decoded.Palette.size())
                        {
                            const IffColor color = decoded.Palette[index];
                            red = color.Red;
                            green = color.Green;
                            blue = color.Blue;
                        }
                        else
                        {
                            red = 0;
                            green = 0;
                            blue = 0;
                        }
                    }
                    UInt8 alpha = 255;
                    if ((hasMaskPlane && !opaque)
                        || ((masking == 2 || masking == 3)
                            && index == transparent))
                    {
                        alpha = 0;
                    }
                    const SizeType target = (y * width + x) * 4;
                    decoded.Rgba[target] = red;
                    decoded.Rgba[target + 1] = green;
                    decoded.Rgba[target + 2] = blue;
                    decoded.Rgba[target + 3] = alpha;
                }
            }
            image = std::move(decoded);
            return true;
        }

        /// <summary>编码一个索引色 ILBM 文件。</summary>
        /// <param name="width">宽度（1..65535）。</param>
        /// <param name="height">高度（1..65535）。</param>
        /// <param name="planes">位平面数（1..8）。</param>
        /// <param name="palette">调色板（1..256 色，不得超过 2^planes）。</param>
        /// <param name="indices">每个像素的调色板索引，长度恰为 宽*高。</param>
        /// <param name="compress">是否使用 ByteRun1。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>尺寸、索引与调色板都合法时返回 true。</returns>
        [[nodiscard]] static bool EncodeIndexed(
            UInt16 width, UInt16 height, UInt8 planes,
            const std::vector<IffColor>& palette,
            const std::vector<UInt8>& indices, bool compress,
            std::vector<UInt8>& output)
        {
            output.clear();
            if (width == 0 || height == 0 || planes == 0 || planes > 8
                || palette.empty() || palette.size() > 256)
            {
                return false;
            }
            const SizeType colorLimit = static_cast<SizeType>(1) << planes;
            if (palette.size() > colorLimit)
            {
                return false;
            }
            const UInt64 pixelCount = static_cast<UInt64>(width) * height;
            if (pixelCount > MaximumPixels
                || indices.size() != static_cast<SizeType>(pixelCount))
            {
                return false;
            }
            for (UInt8 index : indices)
            {
                if (index >= colorLimit)
                {
                    return false;
                }
            }
            const SizeType rowBytes = ((width + 15) / 16) * 2;
            const UInt64 planarSize =
                static_cast<UInt64>(rowBytes) * height * planes;
            if (planarSize > MaximumBodyBytes)
            {
                return false;
            }

            std::vector<UInt8> header(20, 0);
            WriteUInt16(header, 0, width);
            WriteUInt16(header, 2, height);
            header[8] = planes;
            header[9] = 0;
            header[10] = compress ? 1 : 0;
            header[14] = 1;
            header[15] = 1;

            std::vector<UInt8> planar(static_cast<SizeType>(planarSize), 0);
            for (SizeType y = 0; y < height; ++y)
            {
                for (SizeType plane = 0; plane < planes; ++plane)
                {
                    UInt8* row = planar.data()
                                 + (y * planes + plane) * rowBytes;
                    const SizeType base = y * width;
                    for (SizeType x = 0; x < width; ++x)
                    {
                        if (((indices[base + x] >> plane) & 1u) != 0)
                        {
                            row[x / 8] = static_cast<UInt8>(
                                row[x / 8] | (1u << (7 - (x % 8))));
                        }
                    }
                }
            }

            std::vector<UInt8> body;
            if (compress)
            {
                for (SizeType rowIndex = 0;
                     rowIndex < static_cast<SizeType>(height) * planes;
                     ++rowIndex)
                {
                    EncodeByteRun1(planar.data() + rowIndex * rowBytes,
                                   rowBytes, body);
                }
            }
            else
            {
                body = std::move(planar);
            }

            std::vector<UInt8> cmap;
            cmap.reserve(palette.size() * 3);
            for (const IffColor& color : palette)
            {
                cmap.push_back(color.Red);
                cmap.push_back(color.Green);
                cmap.push_back(color.Blue);
            }

            const SizeType formSize = 4 + 8 + 20 + 8 + cmap.size()
                                      + (cmap.size() & 1u) + 8 + body.size()
                                      + (body.size() & 1u);
            output.reserve(8 + formSize);
            AppendId(output, "FORM");
            AppendUInt32(output, static_cast<UInt32>(formSize));
            AppendId(output, "ILBM");
            AppendId(output, "BMHD");
            AppendUInt32(output, 20);
            output.insert(output.end(), header.begin(), header.end());
            AppendId(output, "CMAP");
            AppendUInt32(output, static_cast<UInt32>(cmap.size()));
            output.insert(output.end(), cmap.begin(), cmap.end());
            if ((cmap.size() & 1u) != 0)
            {
                output.push_back(0);
            }
            AppendId(output, "BODY");
            AppendUInt32(output, static_cast<UInt32>(body.size()));
            output.insert(output.end(), body.begin(), body.end());
            if ((body.size() & 1u) != 0)
            {
                output.push_back(0);
            }
            return true;
        }

    private:
        /// <summary>展开 HAM 修改值到 8 位。</summary>
        [[nodiscard]] static UInt8 ExpandHam(UInt8 value,
                                             bool sixPlanes) noexcept
        {
            if (sixPlanes)
            {
                return static_cast<UInt8>((value << 4) | value);
            }
            return static_cast<UInt8>((value << 2) | (value >> 4));
        }

        /// <summary>ByteRun1 解码，要求恰好填满且恰好耗尽输入。</summary>
        [[nodiscard]] static bool DecodeByteRun1(const UInt8* data,
                                                 SizeType size,
                                                 SizeType expected,
                                                 std::vector<UInt8>& output)
        {
            output.clear();
            output.reserve(expected);
            SizeType position = 0;
            while (output.size() < expected)
            {
                if (position >= size)
                {
                    return false;
                }
                const UInt8 control = data[position++];
                if (control == 128)
                {
                    continue;
                }
                if (control < 128)
                {
                    const SizeType count = control + 1u;
                    if (size - position < count
                        || expected - output.size() < count)
                    {
                        return false;
                    }
                    output.insert(output.end(), data + position,
                                  data + position + count);
                    position += count;
                }
                else
                {
                    const SizeType count = 257u - control;
                    if (position >= size || expected - output.size() < count)
                    {
                        return false;
                    }
                    output.insert(output.end(), count, data[position++]);
                }
            }
            return position == size;
        }

        /// <summary>ByteRun1 编码一个平面行。</summary>
        static void EncodeByteRun1(const UInt8* data, SizeType size,
                                   std::vector<UInt8>& output)
        {
            SizeType position = 0;
            while (position < size)
            {
                SizeType run = 1;
                while (position + run < size && run < 128
                       && data[position + run] == data[position])
                {
                    ++run;
                }
                if (run >= 3)
                {
                    output.push_back(static_cast<UInt8>(257 - run));
                    output.push_back(data[position]);
                    position += run;
                    continue;
                }
                const SizeType start = position;
                SizeType count = 0;
                while (position < size && count < 128)
                {
                    SizeType ahead = 1;
                    while (position + ahead < size && ahead < 128
                           && data[position + ahead] == data[position])
                    {
                        ++ahead;
                    }
                    if (ahead >= 3 && count > 0)
                    {
                        break;
                    }
                    ++position;
                    ++count;
                }
                output.push_back(static_cast<UInt8>(count - 1));
                for (SizeType index = 0; index < count; ++index)
                {
                    output.push_back(data[start + index]);
                }
            }
        }

        /// <summary>比较四字节块标识。</summary>
        [[nodiscard]] static bool EqualsId(const UInt8* data,
                                           const char* id) noexcept
        {
            return data[0] == static_cast<UInt8>(id[0])
                   && data[1] == static_cast<UInt8>(id[1])
                   && data[2] == static_cast<UInt8>(id[2])
                   && data[3] == static_cast<UInt8>(id[3]);
        }

        /// <summary>追加四字节块标识。</summary>
        static void AppendId(std::vector<UInt8>& output, const char* id)
        {
            for (SizeType index = 0; index < 4; ++index)
            {
                output.push_back(static_cast<UInt8>(id[index]));
            }
        }

        /// <summary>读大端 16 位。</summary>
        [[nodiscard]] static UInt16 ReadUInt16(const UInt8* data) noexcept
        {
            return static_cast<UInt16>((static_cast<UInt16>(data[0]) << 8)
                                       | data[1]);
        }

        /// <summary>读大端 32 位。</summary>
        [[nodiscard]] static UInt32 ReadUInt32(const UInt8* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24)
                   | (static_cast<UInt32>(data[1]) << 16)
                   | (static_cast<UInt32>(data[2]) << 8)
                   | static_cast<UInt32>(data[3]);
        }

        /// <summary>写大端 16 位。</summary>
        static void WriteUInt16(std::vector<UInt8>& output, SizeType offset,
                                UInt16 value)
        {
            output[offset] = static_cast<UInt8>(value >> 8);
            output[offset + 1] = static_cast<UInt8>(value & 0xFF);
        }

        /// <summary>追加大端 32 位。</summary>
        static void AppendUInt32(std::vector<UInt8>& output, UInt32 value)
        {
            output.push_back(static_cast<UInt8>(value >> 24));
            output.push_back(static_cast<UInt8>(value >> 16));
            output.push_back(static_cast<UInt8>(value >> 8));
            output.push_back(static_cast<UInt8>(value & 0xFF));
        }
    };
}  // namespace ASL::Imaging
