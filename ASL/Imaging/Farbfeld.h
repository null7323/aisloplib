#pragma once

// ============================================================================
//  ASL/Imaging/Farbfeld.h
//  Farbfeld：16 位 RGBA 无损图像容器
//
//  背景
//  --------------------------------------------------------------------------
//  Farbfeld 是 suckless 提出的极简格式：8 字节魔数 "farbfeld"、宽高各 32 位
//  大端，随后按行逐像素存储 R/G/B/A 四个 16 位大端分量。它没有压缩、调色板
//  或元数据，常用于无损中间产物与图像处理管线的交换。本模块与 Netpbm/QOI
//  一样只做字节层编解码，不提供缩放或色彩管理。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 宽高必须非零，像素数上限 2^28（防止恶意头触发超大分配）；
//  * 输入长度必须精确等于 16 + 宽×高×8，多余或缺失均拒绝；
//  * 像素按 RGBA 交错保存，分量范围 0..65535；
//  * 编码不写入任何可选块；解码不接受尾部附加数据。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <vector>

namespace ASL::Imaging
{
    /// <summary>Farbfeld 图像（16 位 RGBA）。</summary>
    struct FarbfeldImage final
    {
        /// <summary>宽度。</summary>
        UInt32 Width = 0;
        /// <summary>高度。</summary>
        UInt32 Height = 0;
        /// <summary>RGBA 交错像素（宽×高×4）。</summary>
        std::vector<UInt16> Pixels;
    };

    /// <summary>Farbfeld 编解码器。</summary>
    class FarbfeldCodec final
    {
    public:
        /// <summary>文件头长度。</summary>
        static constexpr SizeType HeaderSize = 16;
        /// <summary>最大像素数。</summary>
        static constexpr UInt32 MaximumPixels = 1u << 28;

        /// <summary>构造 <c>FarbfeldCodec</c>：按参数初始化实例。</summary>
        FarbfeldCodec() = delete;

        /// <summary>解码 Farbfeld 数据。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="size">字节数。</param>
        /// <param name="image">输出；失败时保持原值。</param>
        /// <returns>魔数、尺寸与长度均合法时返回 true。</returns>
        [[nodiscard]] static bool Decode(const UInt8* data, SizeType size,
                                         FarbfeldImage& image)
        {
            if (data == nullptr || size < HeaderSize)
            {
                return false;
            }
            const char magic[8] = {'f', 'a', 'r', 'b', 'f', 'e', 'l', 'd'};
            for (SizeType index = 0; index < 8; ++index)
            {
                if (data[index] != static_cast<UInt8>(magic[index]))
                {
                    return false;
                }
            }
            const UInt32 width = ReadUInt32(data + 8);
            const UInt32 height = ReadUInt32(data + 12);
            if (width == 0 || height == 0)
            {
                return false;
            }
            const UInt64 pixelCount = static_cast<UInt64>(width) * height;
            if (pixelCount == 0 || pixelCount > MaximumPixels)
            {
                return false;
            }
            const UInt64 expected = HeaderSize + pixelCount * 8;
            if (static_cast<UInt64>(size) != expected)
            {
                return false;
            }
            FarbfeldImage parsed;
            parsed.Width = width;
            parsed.Height = height;
            parsed.Pixels.resize(static_cast<SizeType>(pixelCount) * 4);
            SizeType offset = HeaderSize;
            for (SizeType index = 0; index < parsed.Pixels.size(); ++index)
            {
                parsed.Pixels[index] = static_cast<UInt16>(
                    (static_cast<UInt16>(data[offset]) << 8)
                    | data[offset + 1]);
                offset += 2;
            }
            image = std::move(parsed);
            return true;
        }

        /// <summary>编码 Farbfeld 数据。</summary>
        /// <param name="image">图像。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>尺寸与像素数组长度一致时返回 true。</returns>
        [[nodiscard]] static bool Encode(const FarbfeldImage& image,
                                         std::vector<UInt8>& output)
        {
            output.clear();
            if (image.Width == 0 || image.Height == 0)
            {
                return false;
            }
            const UInt64 pixelCount =
                static_cast<UInt64>(image.Width) * image.Height;
            if (pixelCount == 0 || pixelCount > MaximumPixels
                || image.Pixels.size() != pixelCount * 4)
            {
                return false;
            }
            output.resize(HeaderSize + static_cast<SizeType>(pixelCount) * 8);
            const char magic[8] = {'f', 'a', 'r', 'b', 'f', 'e', 'l', 'd'};
            for (SizeType index = 0; index < 8; ++index)
            {
                output[index] = static_cast<UInt8>(magic[index]);
            }
            WriteUInt32(output.data() + 8, image.Width);
            WriteUInt32(output.data() + 12, image.Height);
            SizeType offset = HeaderSize;
            for (UInt16 value : image.Pixels)
            {
                output[offset] = static_cast<UInt8>(value >> 8);
                output[offset + 1] = static_cast<UInt8>(value & 0xFF);
                offset += 2;
            }
            return true;
        }

    private:
        /// <summary>读大端 32 位。</summary>
        [[nodiscard]] static UInt32 ReadUInt32(const UInt8* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24)
                   | (static_cast<UInt32>(data[1]) << 16)
                   | (static_cast<UInt32>(data[2]) << 8)
                   | static_cast<UInt32>(data[3]);
        }

        /// <summary>写大端 32 位。</summary>
        static void WriteUInt32(UInt8* data, UInt32 value) noexcept
        {
            data[0] = static_cast<UInt8>(value >> 24);
            data[1] = static_cast<UInt8>(value >> 16);
            data[2] = static_cast<UInt8>(value >> 8);
            data[3] = static_cast<UInt8>(value);
        }
    };
}  // namespace ASL::Imaging
