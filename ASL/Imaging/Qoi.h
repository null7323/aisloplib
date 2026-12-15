#pragma once

// ============================================================================
//  ASL/Imaging/Qoi.h
//  QOI（Quite OK Image）编解码：无熵编码的快速 RGBA 无损格式
//
//  背景
//  --------------------------------------------------------------------------
//  QOI 用 6 种操作码（RGB/RGBA/INDEX/DIFF/LUMA/RUN）把相邻像素的冗余压掉，
//  解码器是一条 switch，编码器只需保持上一个像素与 64 色索引表。它比 PNG
//  快一个数量级、实现只有几百行，适合截图缓存与游戏资源。
//  本模块统一以 RGBA 8 位输出，输入 Channels 可为 3 或 4。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 文件头：magic "qoif" + 宽/高（大端 u32）+ channels(3/4) + colorspace(0/1)；
//  * 像素数上限 2^28，防止恶意头导致超大分配；
//  * 解码支持全部 6 种操作码；编码采用 INDEX/DIFF/LUMA/RGB/RGBA + RUN 的
//    标准策略（与前像素相同则累计 run，最多 62）；
//  * 文件必须以 7 个 0x00 + 0x01 结束；缺失或尾随多余数据均拒绝；
//  * 差分按有符号整数计算，跨 0/255 的跳变回退到 RGB/RGBA。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <cstring>
#include <vector>

namespace ASL::Imaging
{
    /// <summary>QOI 图像（RGBA 8 位）。</summary>
    struct QoiImage final
    {
        /// <summary>宽度。</summary>
        UInt32 Width = 0;
        /// <summary>高度。</summary>
        UInt32 Height = 0;
        /// <summary>原始通道数（3 或 4）。</summary>
        UInt8 Channels = 4;
        /// <summary>色彩空间（0 sRGB，1 linear）。</summary>
        UInt8 ColorSpace = 0;
        /// <summary>RGBA 像素（宽×高×4）。</summary>
        std::vector<UInt8> Pixels;
    };

    /// <summary>QOI 编解码器。</summary>
    class QoiCodec final
    {
    public:
        /// <summary>最大像素数。</summary>
        static constexpr UInt32 MaximumPixels = 1u << 28;

        /// <summary>构造 <c>QoiCodec</c>：按参数初始化实例。</summary>
        QoiCodec() = delete;

        /// <summary>编码为 QOI 字节流。</summary>
        [[nodiscard]] static bool Encode(const QoiImage& image,
                                         std::vector<UInt8>& output)
        {
            output.clear();
            if (image.Width == 0 || image.Height == 0
                || (image.Channels != 3 && image.Channels != 4)
                || image.ColorSpace > 1)
            {
                return false;
            }
            const UInt64 pixelCount = static_cast<UInt64>(image.Width)
                                      * image.Height;
            if (pixelCount == 0 || pixelCount > MaximumPixels
                || image.Pixels.size() != pixelCount * 4)
            {
                return false;
            }
            output.reserve(14 + static_cast<SizeType>(pixelCount) * 2 + 8);
            output.push_back('q');
            output.push_back('o');
            output.push_back('i');
            output.push_back('f');
            AppendUInt32(output, image.Width);
            AppendUInt32(output, image.Height);
            output.push_back(image.Channels);
            output.push_back(image.ColorSpace);

            UInt8 index[64 * 4];
            std::memset(index, 0, sizeof(index));
            UInt8 previous[4] = {0, 0, 0, 255};
            SizeType run = 0;
            const SizeType count = static_cast<SizeType>(pixelCount);
            for (SizeType pixel = 0; pixel < count; ++pixel)
            {
                const UInt8* current = &image.Pixels[pixel * 4];
                if (std::memcmp(current, previous, 4) == 0)
                {
                    ++run;
                    if (run == 62)
                    {
                        output.push_back(static_cast<UInt8>(0xC0 | (run - 1)));
                        run = 0;
                    }
                    continue;
                }
                if (run > 0)
                {
                    output.push_back(static_cast<UInt8>(0xC0 | (run - 1)));
                    run = 0;
                }
                const SizeType hash = Hash(current);
                if (std::memcmp(index + hash * 4, current, 4) == 0)
                {
                    output.push_back(static_cast<UInt8>(hash));
                }
                else
                {
                    std::memcpy(index + hash * 4, current, 4);
                    if (current[3] == previous[3])
                    {
                        const Int32 dr = static_cast<Int32>(current[0])
                                         - static_cast<Int32>(previous[0]);
                        const Int32 dg = static_cast<Int32>(current[1])
                                         - static_cast<Int32>(previous[1]);
                        const Int32 db = static_cast<Int32>(current[2])
                                         - static_cast<Int32>(previous[2]);
                        if (dr >= -2 && dr <= 1 && dg >= -2 && dg <= 1
                            && db >= -2 && db <= 1)
                        {
                            output.push_back(static_cast<UInt8>(
                                0x40 | ((dr + 2) << 4) | ((dg + 2) << 2)
                                | (db + 2)));
                        }
                        else if (dg >= -32 && dg <= 31 && dr - dg >= -8
                                 && dr - dg <= 7 && db - dg >= -8
                                 && db - dg <= 7)
                        {
                            output.push_back(static_cast<UInt8>(0x80 | (dg + 32)));
                            output.push_back(static_cast<UInt8>(
                                ((dr - dg + 8) << 4) | (db - dg + 8)));
                        }
                        else
                        {
                            output.push_back(0xFE);
                            output.push_back(current[0]);
                            output.push_back(current[1]);
                            output.push_back(current[2]);
                        }
                    }
                    else
                    {
                        output.push_back(0xFF);
                        output.push_back(current[0]);
                        output.push_back(current[1]);
                        output.push_back(current[2]);
                        output.push_back(current[3]);
                    }
                }
                std::memcpy(previous, current, 4);
            }
            if (run > 0)
            {
                output.push_back(static_cast<UInt8>(0xC0 | (run - 1)));
            }
            for (int marker = 0; marker < 7; ++marker)
            {
                output.push_back(0);
            }
            output.push_back(1);
            return true;
        }

        /// <summary>解码 QOI 字节流。</summary>
        [[nodiscard]] static bool Decode(const UInt8* data, SizeType size,
                                         QoiImage& image)
        {
            image = QoiImage{};
            if (data == nullptr || size < 14 + 8)
            {
                return false;
            }
            if (data[0] != 'q' || data[1] != 'o' || data[2] != 'i'
                || data[3] != 'f')
            {
                return false;
            }
            const UInt32 width = ReadUInt32(data + 4);
            const UInt32 height = ReadUInt32(data + 8);
            const UInt8 channels = data[12];
            const UInt8 colorSpace = data[13];
            if (width == 0 || height == 0
                || (channels != 3 && channels != 4) || colorSpace > 1)
            {
                return false;
            }
            const UInt64 pixelCount = static_cast<UInt64>(width) * height;
            if (pixelCount == 0 || pixelCount > MaximumPixels)
            {
                return false;
            }
            const SizeType count = static_cast<SizeType>(pixelCount);
            image.Width = width;
            image.Height = height;
            image.Channels = channels;
            image.ColorSpace = colorSpace;
            image.Pixels.assign(count * 4, 0);
            UInt8 index[64 * 4];
            std::memset(index, 0, sizeof(index));
            UInt8 previous[4] = {0, 0, 0, 255};
            SizeType offset = 14;
            SizeType pixel = 0;
            while (pixel < count)
            {
                if (offset >= size)
                {
                    return false;
                }
                const UInt8 opcode = data[offset++];
                if (opcode == 0xFE)
                {
                    if (size - offset < 3)
                    {
                        return false;
                    }
                    previous[0] = data[offset++];
                    previous[1] = data[offset++];
                    previous[2] = data[offset++];
                }
                else if (opcode == 0xFF)
                {
                    if (size - offset < 4)
                    {
                        return false;
                    }
                    previous[0] = data[offset++];
                    previous[1] = data[offset++];
                    previous[2] = data[offset++];
                    previous[3] = data[offset++];
                }
                else if ((opcode & 0xC0) == 0x00)
                {
                    const SizeType slot = opcode & 0x3F;
                    std::memcpy(previous, index + slot * 4, 4);
                }
                else if ((opcode & 0xC0) == 0x40)
                {
                    previous[0] = static_cast<UInt8>(
                        previous[0] + ((opcode >> 4) & 0x03) - 2);
                    previous[1] = static_cast<UInt8>(
                        previous[1] + ((opcode >> 2) & 0x03) - 2);
                    previous[2] = static_cast<UInt8>(
                        previous[2] + (opcode & 0x03) - 2);
                }
                else if ((opcode & 0xC0) == 0x80)
                {
                    if (offset >= size)
                    {
                        return false;
                    }
                    const UInt8 next = data[offset++];
                    const Int32 dg = static_cast<Int32>(opcode & 0x3F) - 32;
                    const Int32 dr = static_cast<Int32>((next >> 4) & 0x0F) - 8;
                    const Int32 db = static_cast<Int32>(next & 0x0F) - 8;
                    previous[0] = static_cast<UInt8>(previous[0] + dg + dr);
                    previous[1] = static_cast<UInt8>(previous[1] + dg);
                    previous[2] = static_cast<UInt8>(previous[2] + dg + db);
                }
                else
                {
                    const SizeType run = (opcode & 0x3F) + 1;
                    if (run > count - pixel)
                    {
                        return false;
                    }
                    for (SizeType step = 0; step < run; ++step)
                    {
                        std::memcpy(&image.Pixels[(pixel + step) * 4],
                                    previous, 4);
                    }
                    pixel += run;
                    continue;
                }
                const SizeType hash = Hash(previous);
                std::memcpy(index + hash * 4, previous, 4);
                std::memcpy(&image.Pixels[pixel * 4], previous, 4);
                ++pixel;
            }
            if (size - offset < 8)
            {
                return false;
            }
            for (int marker = 0; marker < 7; ++marker)
            {
                if (data[offset + static_cast<SizeType>(marker)] != 0)
                {
                    return false;
                }
            }
            if (data[offset + 7] != 1 || offset + 8 != size)
            {
                return false;
            }
            return true;
        }

        /// <summary>vector 版本。</summary>
        [[nodiscard]] static bool Decode(const std::vector<UInt8>& bytes,
                                         QoiImage& image)
        {
            return Decode(bytes.data(), bytes.size(), image);
        }

    private:
        /// <summary>像素哈希到 64 槽。</summary>
        [[nodiscard]] static SizeType Hash(const UInt8* pixel) noexcept
        {
            return (static_cast<SizeType>(pixel[0]) * 3
                    + static_cast<SizeType>(pixel[1]) * 5
                    + static_cast<SizeType>(pixel[2]) * 7
                    + static_cast<SizeType>(pixel[3]) * 11)
                   % 64;
        }

        /// <summary>大端写 32 位。</summary>
        static void AppendUInt32(std::vector<UInt8>& output, UInt32 value)
        {
            output.push_back(static_cast<UInt8>((value >> 24) & 0xFF));
            output.push_back(static_cast<UInt8>((value >> 16) & 0xFF));
            output.push_back(static_cast<UInt8>((value >> 8) & 0xFF));
            output.push_back(static_cast<UInt8>(value & 0xFF));
        }

        /// <summary>大端读 32 位。</summary>
        [[nodiscard]] static UInt32 ReadUInt32(const UInt8* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24)
                   | (static_cast<UInt32>(data[1]) << 16)
                   | (static_cast<UInt32>(data[2]) << 8)
                   | static_cast<UInt32>(data[3]);
        }
    };
}  // namespace ASL::Imaging
