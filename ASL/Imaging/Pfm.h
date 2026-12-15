#pragma once

// ============================================================================
//  ASL/Imaging/Pfm.h
//  Portable Float Map（PFM）浮点图像解码与编码
//
//  背景
//  --------------------------------------------------------------------------
//  PFM 是 Netpbm 家族的浮点格式：首行 "PF"（彩色）或 "Pf"（灰度），
//  第二行宽高，第三行 scale——负值表示小端、正值表示大端，绝对值通常为 1。
//  随后是 32 位浮点样本，彩色每像素 3 个、灰度每像素 1 个；行按自下而上
//  存储。本模块输出统一为浮点 RGB（灰度复制到三通道）。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 魔数只接受 PF/Pf；宽高 1..1000000，像素数上限 2^24；
//  * scale 必须有限且非 0，其符号决定字节序，绝对值保存在 Scale；
//  * 数据区必须恰为 宽*高*通道数*4 字节，不接受尾随；
//  * 解码拒绝非有限样本；编码固定写 scale=-1.0（小端），行序自下而上。
// ============================================================================

#include "../Core/Types.h"

#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <string>
#include <vector>

namespace ASL::Imaging
{
    /// <summary>解码后的 PFM 图像。</summary>
    struct PfmImage final
    {
        /// <summary>宽度。</summary>
        UInt32 Width = 0;
        /// <summary>高度。</summary>
        UInt32 Height = 0;
        /// <summary>是否彩色（PF）。</summary>
        bool Color = true;
        /// <summary>scale 绝对值。</summary>
        float Scale = 1.0f;
        /// <summary>浮点 RGB，长度恰为 宽*高*3。</summary>
        std::vector<float> Rgb;
    };

    /// <summary>PFM 编解码。</summary>
    class PfmCodec final
    {
    public:
        /// <summary>像素数上限。</summary>
        static constexpr SizeType MaximumPixels = 1u << 24;
        /// <summary>单边长度上限。</summary>
        static constexpr SizeType MaximumDimension = 1000000;

        /// <summary>构造 <c>PfmCodec</c>：按参数初始化实例。</summary>
        PfmCodec() = delete;

        /// <summary>解码一个 PFM 文件。</summary>
        /// <param name="data">文件起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="image">输出；失败时保持原值。</param>
        /// <returns>头、尺寸与样本都合法时返回 true。</returns>
        [[nodiscard]] static bool Decode(const UInt8* data, SizeType size,
                                         PfmImage& image)
        {
            if (data == nullptr || size < 9)
            {
                return false;
            }
            SizeType position = 0;
            std::string line;
            if (!ReadLine(data, size, position, line))
            {
                return false;
            }
            bool color = false;
            if (line == "PF")
            {
                color = true;
            }
            else if (line == "Pf")
            {
                color = false;
            }
            else
            {
                return false;
            }
            if (!ReadLine(data, size, position, line))
            {
                return false;
            }
            SizeType width = 0;
            SizeType height = 0;
            if (!ParseDimensions(line, width, height))
            {
                return false;
            }
            if (!ReadLine(data, size, position, line))
            {
                return false;
            }
            float scale = 0.0f;
            if (!ParseScale(line, scale))
            {
                return false;
            }
            const UInt64 pixels = static_cast<UInt64>(width) * height;
            if (pixels > MaximumPixels)
            {
                return false;
            }
            const SizeType channels = color ? 3u : 1u;
            const UInt64 needed = pixels * channels * 4;
            if (needed != size - position)
            {
                return false;
            }
            const bool littleEndian = scale < 0.0f;
            PfmImage decoded;
            decoded.Width = static_cast<UInt32>(width);
            decoded.Height = static_cast<UInt32>(height);
            decoded.Color = color;
            decoded.Scale = std::fabs(scale);
            decoded.Rgb.assign(static_cast<SizeType>(pixels) * 3, 0.0f);
            const UInt8* samples = data + position;
            for (SizeType y = 0; y < height; ++y)
            {
                const SizeType sourceRow = height - 1 - y;
                for (SizeType x = 0; x < width; ++x)
                {
                    const SizeType target = (y * width + x) * 3;
                    const SizeType source =
                        (sourceRow * width + x) * channels;
                    if (color)
                    {
                        for (SizeType channel = 0; channel < 3; ++channel)
                        {
                            float value = 0.0f;
                            if (!ReadFloat(samples,
                                           (source + channel) * 4,
                                           littleEndian, value))
                            {
                                return false;
                            }
                            decoded.Rgb[target + channel] = value;
                        }
                    }
                    else
                    {
                        float value = 0.0f;
                        if (!ReadFloat(samples, source * 4, littleEndian,
                                       value))
                        {
                            return false;
                        }
                        decoded.Rgb[target] = value;
                        decoded.Rgb[target + 1] = value;
                        decoded.Rgb[target + 2] = value;
                    }
                }
            }
            image = std::move(decoded);
            return true;
        }

        /// <summary>编码一个 PFM 文件（小端）。</summary>
        /// <param name="image">浮点 RGB 图像；Color=false 时只写红通道。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>尺寸、样本与数组长度合法时返回 true。</returns>
        [[nodiscard]] static bool Encode(const PfmImage& image,
                                         std::vector<UInt8>& output)
        {
            output.clear();
            if (image.Width == 0 || image.Height == 0
                || image.Width > MaximumDimension
                || image.Height > MaximumDimension)
            {
                return false;
            }
            const UInt64 pixels =
                static_cast<UInt64>(image.Width) * image.Height;
            if (pixels > MaximumPixels
                || image.Rgb.size() != static_cast<SizeType>(pixels) * 3)
            {
                return false;
            }
            for (float value : image.Rgb)
            {
                if (!IsFinite(value))
                {
                    return false;
                }
            }
            std::string header = image.Color ? "PF\n" : "Pf\n";
            header += std::to_string(image.Width);
            header.push_back(' ');
            header += std::to_string(image.Height);
            header += "\n-1.0\n";
            output.reserve(header.size()
                           + static_cast<SizeType>(pixels)
                                 * (image.Color ? 12u : 4u));
            output.insert(output.end(), header.begin(), header.end());
            const SizeType channels = image.Color ? 3u : 1u;
            for (SizeType y = 0; y < image.Height; ++y)
            {
                const SizeType sourceRow = image.Height - 1 - y;
                for (SizeType x = 0; x < image.Width; ++x)
                {
                    const SizeType source =
                        (sourceRow * image.Width + x) * 3;
                    for (SizeType channel = 0; channel < channels; ++channel)
                    {
                        const UInt32 bits = std::bit_cast<UInt32>(
                            image.Rgb[source + channel]);
                        output.push_back(static_cast<UInt8>(bits & 0xFF));
                        output.push_back(
                            static_cast<UInt8>((bits >> 8) & 0xFF));
                        output.push_back(
                            static_cast<UInt8>((bits >> 16) & 0xFF));
                        output.push_back(static_cast<UInt8>(bits >> 24));
                    }
                }
            }
            return true;
        }

    private:
        /// <summary>读取一行（去掉 CR）。</summary>
        [[nodiscard]] static bool ReadLine(const UInt8* data, SizeType size,
                                           SizeType& position,
                                           std::string& line)
        {
            if (position >= size)
            {
                return false;
            }
            const SizeType start = position;
            while (position < size && data[position] != '\n')
            {
                ++position;
            }
            if (position - start > 256)
            {
                return false;
            }
            SizeType end = position;
            if (position < size)
            {
                ++position;
            }
            if (end > start && data[end - 1] == '\r')
            {
                --end;
            }
            line.assign(reinterpret_cast<const char*>(data + start),
                        end - start);
            return true;
        }

        /// <summary>解析宽高。</summary>
        [[nodiscard]] static bool ParseDimensions(const std::string& line,
                                                   SizeType& width,
                                                   SizeType& height)
        {
            SizeType position = 0;
            SizeType values[2] = {0, 0};
            for (SizeType index = 0; index < 2; ++index)
            {
                while (position < line.size()
                       && (line[position] == ' ' || line[position] == '\t'))
                {
                    ++position;
                }
                if (position >= line.size())
                {
                    return false;
                }
                const SizeType start = position;
                while (position < line.size() && line[position] >= '0'
                       && line[position] <= '9')
                {
                    ++position;
                }
                if (start == position || position - start > 7)
                {
                    return false;
                }
                SizeType value = 0;
                for (SizeType digit = start; digit < position; ++digit)
                {
                    value = value * 10
                            + static_cast<SizeType>(line[digit] - '0');
                }
                values[index] = value;
            }
            while (position < line.size()
                   && (line[position] == ' ' || line[position] == '\t'))
            {
                ++position;
            }
            if (position != line.size() || values[0] == 0 || values[1] == 0
                || values[0] > MaximumDimension
                || values[1] > MaximumDimension)
            {
                return false;
            }
            width = values[0];
            height = values[1];
            return true;
        }

        /// <summary>解析 scale。</summary>
        [[nodiscard]] static bool ParseScale(const std::string& line,
                                              float& scale)
        {
            if (line.empty())
            {
                return false;
            }
            const char* cursor = line.c_str();
            char* end = nullptr;
            const float value = std::strtof(cursor, &end);
            if (end == cursor || *end != '\0' || !IsFinite(value)
                || value == 0.0f)
            {
                return false;
            }
            scale = value;
            return true;
        }

        /// <summary>按字节序读取一个浮点并检查有限。</summary>
        [[nodiscard]] static bool ReadFloat(const UInt8* data,
                                             SizeType offset,
                                             bool littleEndian,
                                             float& value)
        {
            UInt32 bits = 0;
            if (littleEndian)
            {
                bits = static_cast<UInt32>(data[offset])
                       | (static_cast<UInt32>(data[offset + 1]) << 8)
                       | (static_cast<UInt32>(data[offset + 2]) << 16)
                       | (static_cast<UInt32>(data[offset + 3]) << 24);
            }
            else
            {
                bits = (static_cast<UInt32>(data[offset]) << 24)
                       | (static_cast<UInt32>(data[offset + 1]) << 16)
                       | (static_cast<UInt32>(data[offset + 2]) << 8)
                       | static_cast<UInt32>(data[offset + 3]);
            }
            value = std::bit_cast<float>(bits);
            return IsFinite(value);
        }

        /// <summary>浮点是否有限。</summary>
        [[nodiscard]] static bool IsFinite(float value) noexcept
        {
            return value == value && value <= 3.402823466e+38f
                   && value >= -3.402823466e+38f;
        }
    };
}  // namespace ASL::Imaging
