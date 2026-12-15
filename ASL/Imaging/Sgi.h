#pragma once

// ============================================================================
//  ASL/Imaging/Sgi.h
//  SGI RGB（Silicon Graphics Image）图像解码与编码
//
//  背景
//  --------------------------------------------------------------------------
//  文件以一个 512 字节大端头开始：魔数 0x01DA、存储方式（0 原样 / 1 RLE）、
//  通道字节数（1 或 2）、维度（1 灰度 / 2 多通道 / 3 带 alpha）、宽高与通道
//  数、像素最小/最大值、80 字节名称、调色板标志。像素按通道平面存储；RLE
//  存储时头部之后是 每通道每行 8 字节的偏移/长度表，再往后是逐扫描线的
//  行程编码（高位置 1 表示重复，否则为字面量）。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 只接受无调色板文件（colormap 必须为 0）；维度 1 只能 1 通道，
//    维度 2 最多 3 通道，维度 3 为 3..4 通道；
//  * 样本数上限 2^26；宽高必须 1..65535；像素值必须落在 0..最大值；
//  * RLE 行必须恰好产生 width 个样本且恰好消耗声明的字节数；
//    偏移按规范为文件绝对偏移，同时兼容相对 512 与相对数据区的历史写法；
//  * 解码输出为 16 位交错样本（1 通道时每像素 1 个，3/4 通道按 R/G/B/A），
//    8 位文件不放大；编码只写原样（storage=0）布局。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <string>
#include <vector>

namespace ASL::Imaging
{
    /// <summary>解码后的 SGI 图像。</summary>
    struct SgiImage final
    {
        /// <summary>宽度（1..65535）。</summary>
        UInt32 Width = 0;
        /// <summary>高度（1..65535）。</summary>
        UInt32 Height = 0;
        /// <summary>通道数（1..4）。</summary>
        UInt8 Channels = 0;
        /// <summary>每个样本的字节数（1 或 2）。</summary>
        UInt8 BytesPerChannel = 1;
        /// <summary>文件中的最小像素值。</summary>
        UInt16 MinValue = 0;
        /// <summary>文件中的最大像素值。</summary>
        UInt16 MaxValue = 0;
        /// <summary>头部名称（最多 79 字节）。</summary>
        std::string Name;
        /// <summary>交错样本，长度恰为 宽*高*通道数。</summary>
        std::vector<UInt16> Pixels;
    };

    /// <summary>SGI 编解码。</summary>
    class SgiCodec final
    {
    public:
        /// <summary>头部长度。</summary>
        static constexpr SizeType HeaderSize = 512;
        /// <summary>魔数。</summary>
        static constexpr UInt16 Magic = 0x01DA;
        /// <summary>样本总数上限。</summary>
        static constexpr SizeType MaximumSamples = 1u << 26;

        /// <summary>构造 <c>SgiCodec</c>：按参数初始化实例。</summary>
        SgiCodec() = delete;

        /// <summary>解码一个 SGI 文件。</summary>
        /// <param name="data">文件起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="image">输出；失败时保持原值。</param>
        /// <returns>头部、尺寸与像素数据都合法时返回 true。</returns>
        [[nodiscard]] static bool Decode(const UInt8* data, SizeType size,
                                         SgiImage& image)
        {
            if (data == nullptr || size < HeaderSize
                || ReadUInt16(data) != Magic)
            {
                return false;
            }
            const UInt8 storage = data[2];
            const UInt8 bpc = data[3];
            const UInt16 dimension = ReadUInt16(data + 4);
            const SizeType width = ReadUInt16(data + 6);
            const SizeType height = ReadUInt16(data + 8);
            const SizeType channels = ReadUInt16(data + 10);
            const UInt32 pixelMin = ReadUInt32(data + 12);
            const UInt32 pixelMax = ReadUInt32(data + 16);
            if (storage > 1 || (bpc != 1 && bpc != 2))
            {
                return false;
            }
            if (dimension < 1 || dimension > 3 || width == 0 || height == 0
                || channels == 0 || channels > 4)
            {
                return false;
            }
            if ((dimension == 1 && channels != 1)
                || (dimension == 2 && channels > 3)
                || (dimension == 3 && channels < 3))
            {
                return false;
            }
            const UInt32 sampleMax = bpc == 1 ? 255u : 65535u;
            if (pixelMin > pixelMax || pixelMax > sampleMax)
            {
                return false;
            }
            if (ReadUInt32(data + 104) != 0)
            {
                return false;
            }
            const UInt64 samples = static_cast<UInt64>(width) * height
                                   * channels;
            if (samples > MaximumSamples)
            {
                return false;
            }
            SgiImage decoded;
            decoded.Width = static_cast<UInt32>(width);
            decoded.Height = static_cast<UInt32>(height);
            decoded.Channels = static_cast<UInt8>(channels);
            decoded.BytesPerChannel = bpc;
            decoded.MinValue = static_cast<UInt16>(pixelMin);
            decoded.MaxValue = static_cast<UInt16>(pixelMax);
            decoded.Name = ReadName(data + 24);
            decoded.Pixels.assign(static_cast<SizeType>(samples), 0);

            if (storage == 0)
            {
                const UInt64 needed = samples * bpc;
                if (static_cast<UInt64>(size) != HeaderSize + needed)
                {
                    return false;
                }
                SizeType offset = HeaderSize;
                for (SizeType channel = 0; channel < channels; ++channel)
                {
                    for (SizeType y = 0; y < height; ++y)
                    {
                        for (SizeType x = 0; x < width; ++x)
                        {
                            decoded.Pixels[(y * width + x) * channels + channel] =
                                ReadSample(data, offset, bpc);
                        }
                    }
                }
                image = std::move(decoded);
                return true;
            }

            const UInt64 tableBytes = static_cast<UInt64>(height) * channels * 8;
            if (HeaderSize + tableBytes > size)
            {
                return false;
            }
            const SizeType dataStart =
                HeaderSize + static_cast<SizeType>(tableBytes);
            for (SizeType channel = 0; channel < channels; ++channel)
            {
                for (SizeType y = 0; y < height; ++y)
                {
                    const SizeType entry =
                        HeaderSize + (channel * height + y) * 8;
                    const SizeType rleOffset = ReadUInt32(data + entry);
                    const SizeType rleLength = ReadUInt32(data + entry + 4);
                    if (rleLength == 0)
                    {
                        return false;
                    }
                    const SizeType bases[3] = {
                        rleOffset,
                        HeaderSize + rleOffset,
                        dataStart + rleOffset};
                    bool decodedLine = false;
                    for (SizeType candidate : bases)
                    {
                        if (candidate < dataStart || candidate > size
                            || rleLength > size - candidate)
                        {
                            continue;
                        }
                        if (DecodeRleLine(data, candidate, rleLength, width, bpc,
                                          decoded.Pixels, channels,
                                          (y * width) * channels + channel))
                        {
                            decodedLine = true;
                            break;
                        }
                    }
                    if (!decodedLine)
                    {
                        return false;
                    }
                }
            }
            image = std::move(decoded);
            return true;
        }

        /// <summary>编码一个 SGI 文件（原样存储）。</summary>
        /// <param name="image">图像内容；Pixels 必须与尺寸一致。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>尺寸、样本范围与名称长度都合法时返回 true。</returns>
        [[nodiscard]] static bool Encode(const SgiImage& image,
                                         std::vector<UInt8>& output)
        {
            output.clear();
            if (image.Width == 0 || image.Height == 0
                || image.Width > 65535 || image.Height > 65535
                || image.Channels == 0 || image.Channels > 4)
            {
                return false;
            }
            if (image.BytesPerChannel != 1 && image.BytesPerChannel != 2)
            {
                return false;
            }
            const UInt64 samples = static_cast<UInt64>(image.Width)
                                   * image.Height * image.Channels;
            if (samples > MaximumSamples
                || samples != image.Pixels.size())
            {
                return false;
            }
            const UInt32 sampleMax =
                image.BytesPerChannel == 1 ? 255u : 65535u;
            UInt32 minimum = 0xFFFFFFFFu;
            UInt32 maximum = 0;
            for (UInt16 value : image.Pixels)
            {
                if (value > sampleMax)
                {
                    return false;
                }
                if (value < minimum)
                {
                    minimum = value;
                }
                if (value > maximum)
                {
                    maximum = value;
                }
            }
            if (minimum == 0xFFFFFFFFu)
            {
                minimum = 0;
            }
            const UInt16 dimension =
                image.Channels == 1 ? 1 : (image.Channels == 4 ? 3 : 2);
            std::vector<UInt8> header(HeaderSize, 0);
            WriteUInt16(header, 0, Magic);
            header[2] = 0;
            header[3] = image.BytesPerChannel;
            WriteUInt16(header, 4, dimension);
            WriteUInt16(header, 6, static_cast<UInt16>(image.Width));
            WriteUInt16(header, 8, static_cast<UInt16>(image.Height));
            WriteUInt16(header, 10, image.Channels);
            WriteUInt32(header, 12, minimum);
            WriteUInt32(header, 16, maximum);
            const SizeType nameLength = image.Name.size() < 79
                                            ? image.Name.size()
                                            : 79;
            for (SizeType index = 0; index < nameLength; ++index)
            {
                header[24 + index] =
                    static_cast<UInt8>(image.Name[index]);
            }
            WriteUInt32(header, 104, 0);
            const SizeType width = image.Width;
            const SizeType height = image.Height;
            const SizeType channels = image.Channels;
            output.reserve(HeaderSize + static_cast<SizeType>(samples)
                                            * image.BytesPerChannel);
            output.insert(output.end(), header.begin(), header.end());
            for (SizeType channel = 0; channel < channels; ++channel)
            {
                for (SizeType y = 0; y < height; ++y)
                {
                    for (SizeType x = 0; x < width; ++x)
                    {
                        const UInt16 value =
                            image.Pixels[(y * width + x) * channels + channel];
                        if (image.BytesPerChannel == 1)
                        {
                            output.push_back(static_cast<UInt8>(value));
                        }
                        else
                        {
                            output.push_back(static_cast<UInt8>(value >> 8));
                            output.push_back(
                                static_cast<UInt8>(value & 0xFF));
                        }
                    }
                }
            }
            return true;
        }

    private:
        /// <summary>解码一条 RLE 扫描线并写回交错样本。</summary>
        [[nodiscard]] static bool DecodeRleLine(
            const UInt8* data, SizeType start, SizeType length, SizeType width,
            SizeType bpc, std::vector<UInt16>& pixels, SizeType stride,
            SizeType base) noexcept
        {
            SizeType offset = start;
            const SizeType end = start + length;
            SizeType produced = 0;
            while (produced < width)
            {
                if (offset >= end)
                {
                    return false;
                }
                const UInt8 control = data[offset++];
                const SizeType count = control & 0x7Fu;
                if (count == 0 || count > width - produced)
                {
                    return false;
                }
                if ((control & 0x80u) != 0)
                {
                    if (end - offset < bpc)
                    {
                        return false;
                    }
                    const UInt16 value = ReadSample(data, offset, bpc);
                    for (SizeType index = 0; index < count; ++index)
                    {
                        pixels[base + (produced + index) * stride] = value;
                    }
                }
                else
                {
                    if ((end - offset) / bpc < count)
                    {
                        return false;
                    }
                    for (SizeType index = 0; index < count; ++index)
                    {
                        pixels[base + (produced + index) * stride] =
                            ReadSample(data, offset, bpc);
                    }
                }
                produced += count;
            }
            return offset == end;
        }

        /// <summary>按字节数读取一个样本。</summary>
        [[nodiscard]] static UInt16 ReadSample(const UInt8* data,
                                               SizeType& offset,
                                               SizeType bpc) noexcept
        {
            if (bpc == 1)
            {
                return data[offset++];
            }
            const UInt16 value = static_cast<UInt16>(
                (static_cast<UInt16>(data[offset]) << 8) | data[offset + 1]);
            offset += 2;
            return value;
        }

        /// <summary>读取 80 字节名称（NUL 截断）。</summary>
        [[nodiscard]] static std::string ReadName(const UInt8* data)
        {
            SizeType length = 0;
            while (length < 80 && data[length] != 0)
            {
                ++length;
            }
            return std::string(reinterpret_cast<const char*>(data), length);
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

        /// <summary>写大端 32 位。</summary>
        static void WriteUInt32(std::vector<UInt8>& output, SizeType offset,
                                UInt32 value)
        {
            output[offset] = static_cast<UInt8>(value >> 24);
            output[offset + 1] = static_cast<UInt8>(value >> 16);
            output[offset + 2] = static_cast<UInt8>(value >> 8);
            output[offset + 3] = static_cast<UInt8>(value & 0xFF);
        }
    };
}  // namespace ASL::Imaging
