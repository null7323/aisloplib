#pragma once

// ============================================================================
//  ASL/Imaging/Netpbm.h
//  Netpbm（PBM/PGM/PPM，P1–P6）读写
//
//  背景
//  --------------------------------------------------------------------------
//  Netpbm 是最简单的可移植图像格式：ASCII（P1/P2/P3）便于手写测试向量，
//  二进制（P4/P5/P6）便于快速存取；支持 "#" 注释与任意空白分隔。本模块
//  统一以 8 位通道保存像素：
//    * PBM：每像素 0/1（0 白、1 黑），P4 按行 MSB-first 打包；
//    * PGM：单通道灰度；PPM：RGB 三通道；
//    * maxval 限制 1..255（不支持 16 位样本）。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 解析返回 consumed；允许后面还有其它数据/图像（流式场景由调用方切分）；
//  * 二进制头与数据之间必须恰好一个空白字符（空格/Tab/LF/CR）；
//  * P4 每行按 8 像素补零；P5/P6 数据长度必须足够；
//  * ASCII 样本数不足或值超过 maxval 返回 false；
//  * Write 统一输出二进制 P4/P5/P6。
// ============================================================================

#include "../Core/Types.h"

#include <cctype>
#include <cstddef>
#include <string>
#include <vector>

namespace ASL::Imaging
{
    /// <summary>Netpbm 格式。</summary>
    enum class PnmFormat : UInt8
    {
        /// <summary>枚举值 <c>PbmAscii</c>。</summary>
        PbmAscii = 1,
        /// <summary>枚举值 <c>PgmAscii</c>。</summary>
        PgmAscii = 2,
        /// <summary>枚举值 <c>PpmAscii</c>。</summary>
        PpmAscii = 3,
        /// <summary>枚举值 <c>PbmBinary</c>。</summary>
        PbmBinary = 4,
        /// <summary>枚举值 <c>PgmBinary</c>。</summary>
        PgmBinary = 5,
        /// <summary>枚举值 <c>PpmBinary</c>。</summary>
        PpmBinary = 6
    };

    /// <summary>Netpbm 图像。</summary>
    struct PnmImage final
    {
        /// <summary>格式。</summary>
        PnmFormat Format = PnmFormat::PpmBinary;
        /// <summary>宽。</summary>
        UInt32 Width = 0;
        /// <summary>高。</summary>
        UInt32 Height = 0;
        /// <summary>最大样本值（1..255）。</summary>
        UInt32 MaxValue = 255;
        /// <summary>像素（PBM 每像素 1 字节 0/1；PGM 1 通道；PPM RGB）。</summary>
        std::vector<UInt8> Pixels;
    };

    /// <summary>Netpbm 编解码。</summary>
    class Netpbm final
    {
    public:
        /// <summary>构造 <c>Netpbm</c>：按参数初始化实例。</summary>
        Netpbm() = delete;

        /// <summary>解析一张图像。</summary>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        PnmImage& image, SizeType& consumed)
        {
            image = PnmImage{};
            consumed = 0;
            if (data == nullptr || size < 3 || data[0] != 'P'
                || data[1] < '1' || data[1] > '6')
            {
                return false;
            }
            const UInt8 format = static_cast<UInt8>(data[1] - '0');
            SizeType offset = 2;
            UInt32 width = 0;
            UInt32 height = 0;
            UInt32 maximum = 1;
            if (!ReadNumber(data, size, offset, width)
                || !ReadNumber(data, size, offset, height))
            {
                return false;
            }
            if (width == 0 || height == 0 || width > 0x7FFFFFFFu
                || height > 0x7FFFFFFFu)
            {
                return false;
            }
            const UInt64 pixelCount = static_cast<UInt64>(width) * height;
            if (pixelCount > (1ull << 28))
            {
                return false;
            }
            if (format != 1 && format != 4)
            {
                if (!ReadNumber(data, size, offset, maximum))
                {
                    return false;
                }
                if (maximum == 0 || maximum > 255)
                {
                    return false;
                }
            }
            image.Format = static_cast<PnmFormat>(format);
            image.Width = width;
            image.Height = height;
            image.MaxValue = (format == 1 || format == 4) ? 1 : maximum;
            const SizeType channels =
                (format == 3 || format == 6) ? 3 : 1;
            const SizeType count = static_cast<SizeType>(pixelCount);
            image.Pixels.resize(count * channels);
            if (format >= 4)
            {
                if (offset >= size
                    || (data[offset] != ' ' && data[offset] != '\t'
                        && data[offset] != '\r' && data[offset] != '\n'))
                {
                    return false;
                }
                ++offset;
                if (format == 4)
                {
                    const SizeType rowBytes = (static_cast<SizeType>(width) + 7) / 8;
                    if ((size - offset) / rowBytes < height)
                    {
                        return false;
                    }
                    for (SizeType row = 0; row < height; ++row)
                    {
                        for (SizeType column = 0; column < width; ++column)
                        {
                            const UInt8 byte = data[offset + row * rowBytes
                                                    + column / 8];
                            const UInt8 bit = static_cast<UInt8>(
                                0x80 >> (column % 8));
                            image.Pixels[row * width + column] =
                                ((byte & bit) != 0) ? 1 : 0;
                        }
                    }
                    offset += rowBytes * height;
                }
                else
                {
                    const SizeType bytes = count * channels;
                    if (size - offset < bytes)
                    {
                        return false;
                    }
                    for (SizeType index = 0; index < bytes; ++index)
                    {
                        image.Pixels[index] = data[offset + index];
                    }
                    offset += bytes;
                }
            }
            else
            {
                for (SizeType index = 0; index < count * channels; ++index)
                {
                    UInt32 sample = 0;
                    if (!ReadNumber(data, size, offset, sample))
                    {
                        return false;
                    }
                    if (sample > image.MaxValue)
                    {
                        return false;
                    }
                    image.Pixels[index] = static_cast<UInt8>(sample);
                }
            }
            consumed = offset;
            return true;
        }

        /// <summary>写出二进制 Netpbm。</summary>
        [[nodiscard]] static std::vector<UInt8> Write(const PnmImage& image)
        {
            std::vector<UInt8> output;
            const SizeType channels =
                (image.Format == PnmFormat::PpmAscii
                 || image.Format == PnmFormat::PpmBinary) ? 3 : 1;
            const SizeType expected = static_cast<SizeType>(image.Width)
                                      * image.Height * channels;
            if (image.Width == 0 || image.Height == 0
                || image.MaxValue == 0 || image.MaxValue > 255
                || image.Pixels.size() != expected)
            {
                return output;
            }
            const bool pbm = image.Format == PnmFormat::PbmAscii
                             || image.Format == PnmFormat::PbmBinary;
            const char magic = pbm ? '4' : ((channels == 3) ? '6' : '5');
            output.push_back('P');
            output.push_back(static_cast<UInt8>(magic));
            output.push_back('\n');
            AppendNumber(output, image.Width);
            output.push_back(' ');
            AppendNumber(output, image.Height);
            output.push_back('\n');
            if (!pbm)
            {
                AppendNumber(output, image.MaxValue);
                output.push_back('\n');
            }
            if (pbm)
            {
                const SizeType rowBytes = (static_cast<SizeType>(image.Width) + 7) / 8;
                for (SizeType row = 0; row < image.Height; ++row)
                {
                    for (SizeType byte = 0; byte < rowBytes; ++byte)
                    {
                        UInt8 value = 0;
                        for (SizeType bit = 0; bit < 8; ++bit)
                        {
                            const SizeType column = byte * 8 + bit;
                            if (column < image.Width
                                && image.Pixels[row * image.Width + column] != 0)
                            {
                                value = static_cast<UInt8>(value | (0x80 >> bit));
                            }
                        }
                        output.push_back(value);
                    }
                }
            }
            else
            {
                output.insert(output.end(), image.Pixels.begin(),
                              image.Pixels.end());
            }
            return output;
        }

        /// <summary>vector 版本。</summary>
        [[nodiscard]] static bool Parse(const std::vector<UInt8>& bytes,
                                        PnmImage& image, SizeType& consumed)
        {
            return Parse(bytes.data(), bytes.size(), image, consumed);
        }

    private:
        /// <summary>跳过空白与 # 注释。</summary>
        static void SkipSpace(const UInt8* data, SizeType size,
                              SizeType& offset) noexcept
        {
            while (offset < size)
            {
                const UInt8 character = data[offset];
                if (character == '#')
                {
                    while (offset < size && data[offset] != '\n')
                    {
                        ++offset;
                    }
                }
                else if (character == ' ' || character == '\t'
                         || character == '\r' || character == '\n')
                {
                    ++offset;
                }
                else
                {
                    break;
                }
            }
        }

        /// <summary>读十进制数。</summary>
        [[nodiscard]] static bool ReadNumber(const UInt8* data, SizeType size,
                                             SizeType& offset,
                                             UInt32& value) noexcept
        {
            SkipSpace(data, size, offset);
            if (offset >= size || data[offset] < '0' || data[offset] > '9')
            {
                return false;
            }
            UInt64 result = 0;
            while (offset < size && data[offset] >= '0' && data[offset] <= '9')
            {
                result = result * 10 + static_cast<UInt64>(data[offset] - '0');
                if (result > 0xFFFFFFFFull)
                {
                    return false;
                }
                ++offset;
            }
            value = static_cast<UInt32>(result);
            return true;
        }

        /// <summary>写十进制数。</summary>
        static void AppendNumber(std::vector<UInt8>& output, UInt32 value)
        {
            const std::string text = std::to_string(value);
            output.insert(output.end(), text.begin(), text.end());
        }
    };
}  // namespace ASL::Imaging
