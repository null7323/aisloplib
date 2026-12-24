#pragma once

// ============================================================================
//  ASL/Imaging/Hdr.h
//  Radiance HDR（RGBE）图像解码与编码
//
//  背景
//  --------------------------------------------------------------------------
//  Radiance HDR 以文本头开始：#?RADIANCE（或 #?RGBE）、若干注释、
//  FORMAT=32-bit_rle_rgbe、空行，再接一行分辨率（典型为 -Y 高 +X 宽）。
//  像素以 4 字节 RGBE 存储：R/G/B 为尾数，E 为共享指数；高动态范围由
//  指数提供。宽度在 8..32767 时使用逐扫描线 RLE：02 02 宽高字节，然后
//  四个通道各自用“大于 128 表示重复、否则表示字面量”的行程编码。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 只接受 FORMAT=32-bit_rle_rgbe；分辨率行必须为 -Y h +X w；
//  * 像素数上限 2^24；宽度 1..32767；宽度小于 8 时按旧式原样 RGBE 读取；
//  * 新式 RLE 每通道必须恰好产生 width 个字节，包计数 0 与越界均拒绝；
//  * 解码输出浮点 RGB（已乘指数）；编码拒绝非有限值，负分量按 0 处理；
//  * 编码对宽度小于 8 的图像写原样 RGBE，否则写新式 RLE。
// ============================================================================

#include "../Core/Types.h"

#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

namespace ASL::Imaging
{
    /// <summary>解码后的 HDR 图像。</summary>
    struct HdrImage final
    {
        /// <summary>宽度。</summary>
        UInt32 Width = 0;
        /// <summary>高度。</summary>
        UInt32 Height = 0;
        /// <summary>浮点 RGB，长度恰为 宽*高*3。</summary>
        std::vector<float> Rgb;
    };

    /// <summary>Radiance HDR 编解码。</summary>
    class HdrCodec final
    {
    public:
        /// <summary>像素数上限。</summary>
        static constexpr SizeType MaximumPixels = 1u << 24;
        /// <summary>最大宽度。</summary>
        static constexpr SizeType MaximumWidth = 32767;

        /// <summary>构造 <c>HdrCodec</c>：按参数初始化实例。</summary>
        HdrCodec() = delete;

        /// <summary>解码一个 Radiance HDR 文件。</summary>
        /// <param name="data">文件起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="image">输出；失败时保持原值。</param>
        /// <returns>头、分辨率与像素数据都合法时返回 true。</returns>
        [[nodiscard]] static bool Decode(const UInt8* data, SizeType size,
                                         HdrImage& image)
        {
            if (data == nullptr || size < 16)
            {
                return false;
            }
            SizeType position = 0;
            std::string line;
            if (!ReadLine(data, size, position, line))
            {
                return false;
            }
            if (line.rfind("#?RADIANCE", 0) != 0
                && line.rfind("#?RGBE", 0) != 0)
            {
                return false;
            }
            bool hasFormat = false;
            bool headerDone = false;
            while (ReadLine(data, size, position, line))
            {
                if (line.empty())
                {
                    headerDone = true;
                    break;
                }
                if (line.rfind("FORMAT=", 0) == 0)
                {
                    if (line != "FORMAT=32-bit_rle_rgbe")
                    {
                        return false;
                    }
                    hasFormat = true;
                }
            }
            if (!hasFormat || !headerDone
                || !ReadLine(data, size, position, line))
            {
                return false;
            }
            SizeType width = 0;
            SizeType height = 0;
            if (!ParseResolution(line, width, height))
            {
                return false;
            }
            const UInt64 pixels = static_cast<UInt64>(width) * height;
            if (pixels > MaximumPixels)
            {
                return false;
            }
            std::vector<UInt8> rgbe(static_cast<SizeType>(pixels) * 4, 0);
            if (width < 8)
            {
                const SizeType needed = static_cast<SizeType>(pixels) * 4;
                if (size - position != needed)
                {
                    return false;
                }
                for (SizeType index = 0; index < needed; ++index)
                {
                    rgbe[index] = data[position + index];
                }
            }
            else
            {
                for (SizeType y = 0; y < height; ++y)
                {
                    if (size - position < 4 || data[position] != 2
                        || data[position + 1] != 2)
                    {
                        return false;
                    }
                    const SizeType scanWidth =
                        (static_cast<SizeType>(data[position + 2]) << 8)
                        | data[position + 3];
                    position += 4;
                    if (scanWidth != width)
                    {
                        return false;
                    }
                    for (SizeType channel = 0; channel < 4; ++channel)
                    {
                        if (!DecodeChannel(data, size, position, width,
                                           rgbe, y, width, channel))
                        {
                            return false;
                        }
                    }
                }
                if (position != size)
                {
                    return false;
                }
            }
            HdrImage decoded;
            decoded.Width = static_cast<UInt32>(width);
            decoded.Height = static_cast<UInt32>(height);
            decoded.Rgb.assign(static_cast<SizeType>(pixels) * 3, 0.0f);
            for (SizeType index = 0; index < static_cast<SizeType>(pixels);
                 ++index)
            {
                const UInt8 exponent = rgbe[index * 4 + 3];
                if (exponent == 0)
                {
                    continue;
                }
                const float scale =
                    std::ldexp(1.0f, static_cast<int>(exponent) - 136);
                decoded.Rgb[index * 3] = rgbe[index * 4] * scale;
                decoded.Rgb[index * 3 + 1] = rgbe[index * 4 + 1] * scale;
                decoded.Rgb[index * 3 + 2] = rgbe[index * 4 + 2] * scale;
            }
            image = std::move(decoded);
            return true;
        }

        /// <summary>编码一个 HDR 图像。</summary>
        /// <param name="image">浮点 RGB 图像。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>尺寸、浮点与像素数组长度合法时返回 true。</returns>
        [[nodiscard]] static bool Encode(const HdrImage& image,
                                         std::vector<UInt8>& output)
        {
            output.clear();
            if (image.Width == 0 || image.Height == 0
                || image.Width > MaximumWidth)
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
            std::vector<UInt8> rgbe(static_cast<SizeType>(pixels) * 4, 0);
            for (SizeType index = 0; index < static_cast<SizeType>(pixels);
                 ++index)
            {
                float red = image.Rgb[index * 3];
                float green = image.Rgb[index * 3 + 1];
                float blue = image.Rgb[index * 3 + 2];
                if (red < 0.0f)
                {
                    red = 0.0f;
                }
                if (green < 0.0f)
                {
                    green = 0.0f;
                }
                if (blue < 0.0f)
                {
                    blue = 0.0f;
                }
                const float maximum = red > green
                                          ? (red > blue ? red : blue)
                                          : (green > blue ? green : blue);
                if (maximum < 1e-32f)
                {
                    continue;
                }
                int exponent = 0;
                const float mantissa = std::frexp(maximum, &exponent);
                if (exponent > 127)
                {
                    return false;
                }
                const float scale = mantissa * 256.0f / maximum;
                rgbe[index * 4] = Quantize(red * scale);
                rgbe[index * 4 + 1] = Quantize(green * scale);
                rgbe[index * 4 + 2] = Quantize(blue * scale);
                rgbe[index * 4 + 3] =
                    static_cast<UInt8>(exponent + 128);
            }

            std::string header = "#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y ";
            header += std::to_string(image.Height);
            header += " +X ";
            header += std::to_string(image.Width);
            header += "\n";
            output.reserve(header.size() + rgbe.size());
            output.insert(output.end(), header.begin(), header.end());
            const SizeType width = image.Width;
            if (width < 8)
            {
                output.insert(output.end(), rgbe.begin(), rgbe.end());
                return true;
            }
            for (SizeType y = 0; y < image.Height; ++y)
            {
                output.push_back(2);
                output.push_back(2);
                output.push_back(static_cast<UInt8>(width >> 8));
                output.push_back(static_cast<UInt8>(width & 0xFF));
                const SizeType rowBase = y * width * 4;
                for (SizeType channel = 0; channel < 4; ++channel)
                {
                    std::vector<UInt8> values(width, 0);
                    for (SizeType x = 0; x < width; ++x)
                    {
                        values[x] = rgbe[rowBase + x * 4 + channel];
                    }
                    EncodeChannel(values, output);
                }
            }
            return true;
        }

    private:
        /// <summary>读取一行（去掉 CR），行宽上限 1024。</summary>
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
            if (position - start > 1024)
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

        /// <summary>解析 -Y 高 +X 宽。</summary>
        [[nodiscard]] static bool ParseResolution(const std::string& line,
                                                  SizeType& width,
                                                  SizeType& height)
        {
            SizeType position = 0;
            std::string tokens[4];
            SizeType count = 0;
            while (position < line.size())
            {
                while (position < line.size() && line[position] == ' ')
                {
                    ++position;
                }
                if (position >= line.size())
                {
                    break;
                }
                if (count >= 4)
                {
                    return false;
                }
                const SizeType start = position;
                while (position < line.size() && line[position] != ' ')
                {
                    ++position;
                }
                tokens[count++] = line.substr(start, position - start);
            }
            if (count != 4 || tokens[0] != "-Y" || tokens[2] != "+X")
            {
                return false;
            }
            SizeType parsedHeight = 0;
            SizeType parsedWidth = 0;
            if (!ParseNumber(tokens[1], parsedHeight)
                || !ParseNumber(tokens[3], parsedWidth)
                || parsedWidth == 0 || parsedHeight == 0
                || parsedWidth > MaximumWidth)
            {
                return false;
            }
            width = parsedWidth;
            height = parsedHeight;
            return true;
        }

        /// <summary>解析十进制正整数。</summary>
        [[nodiscard]] static bool ParseNumber(const std::string& text,
                                              SizeType& value)
        {
            if (text.empty() || text.size() > 9)
            {
                return false;
            }
            SizeType parsed = 0;
            for (char character : text)
            {
                if (character < '0' || character > '9')
                {
                    return false;
                }
                parsed = parsed * 10 + static_cast<SizeType>(character - '0');
            }
            value = parsed;
            return true;
        }

        /// <summary>解码一个 RLE 通道。</summary>
        [[nodiscard]] static bool DecodeChannel(
            const UInt8* data, SizeType size, SizeType& position,
            SizeType width, std::vector<UInt8>& rgbe, SizeType y,
            SizeType rowWidth, SizeType channel)
        {
            SizeType produced = 0;
            while (produced < width)
            {
                if (position >= size)
                {
                    return false;
                }
                const UInt8 control = data[position++];
                if (control > 128)
                {
                    const SizeType run = control - 128;
                    if (position >= size || run > width - produced)
                    {
                        return false;
                    }
                    const UInt8 value = data[position++];
                    for (SizeType index = 0; index < run; ++index)
                    {
                        rgbe[(y * rowWidth + produced + index) * 4 + channel] =
                            value;
                    }
                    produced += run;
                }
                else
                {
                    const SizeType literal = control;
                    if (literal == 0 || literal > width - produced
                        || size - position < literal)
                    {
                        return false;
                    }
                    for (SizeType index = 0; index < literal; ++index)
                    {
                        rgbe[(y * rowWidth + produced + index) * 4 + channel] =
                            data[position + index];
                    }
                    position += literal;
                    produced += literal;
                }
            }
            return true;
        }

        /// <summary>编码一个 RLE 通道。</summary>
        static void EncodeChannel(const std::vector<UInt8>& values,
                                  std::vector<UInt8>& output)
        {
            SizeType position = 0;
            const SizeType valuesSize = values.size();
            while (position < valuesSize)
            {
                SizeType run = 1;
                while (position + run < values.size() && run < 127
                       && values[position + run] == values[position])
                {
                    ++run;
                }
                if (run >= 4)
                {
                    output.push_back(static_cast<UInt8>(128 + run));
                    output.push_back(values[position]);
                    position += run;
                    continue;
                }
                const SizeType start = position;
                SizeType count = 0;
                while (position < values.size() && count < 128)
                {
                    SizeType ahead = 1;
                    while (position + ahead < values.size() && ahead < 127
                           && values[position + ahead] == values[position])
                    {
                        ++ahead;
                    }
                    if (ahead >= 4 && count > 0)
                    {
                        break;
                    }
                    ++position;
                    ++count;
                }
                output.push_back(static_cast<UInt8>(count));
                for (SizeType index = 0; index < count; ++index)
                {
                    output.push_back(values[start + index]);
                }
            }
        }

        /// <summary>量化到 0..255。</summary>
        [[nodiscard]] static UInt8 Quantize(float value) noexcept
        {
            if (value <= 0.0f)
            {
                return 0;
            }
            if (value >= 255.0f)
            {
                return 255;
            }
            return static_cast<UInt8>(value + 0.5f);
        }

        /// <summary>浮点是否有限。</summary>
        [[nodiscard]] static bool IsFinite(float value) noexcept
        {
            return value == value && value <= 3.402823466e+38f
                   && value >= -3.402823466e+38f;
        }
    };
}  // namespace ASL::Imaging
