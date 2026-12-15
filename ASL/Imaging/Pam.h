#pragma once

// ============================================================================
//  ASL/Imaging/Pam.h
//  PAM（Netpbm P7）任意通道图像解码与编码
//
//  背景
//  --------------------------------------------------------------------------
//  PAM 在 P1–P6 之外补充任意通道数与元组类型：头部是文本键值
//  `WIDTH/HEIGHT/DEPTH/MAXVAL/TUPLTYPE`，以 `ENDHDR` 结束，随后是紧接的
//  二进制样本。样本按行交错，每样本 1 字节（本实现限定 maxval 不超过 255）。
//  TUPLTYPE 描述通道语义（如 RGB、RGB_ALPHA、GRAYSCALE）。本模块只做容器
//  编解码，不做色彩空间转换。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 魔数必须是 P7；头部键大小写不敏感，未知键、重复键均拒绝；
//  * WIDTH/HEIGHT 非零，DEPTH 1..16，MAXVAL 1..255；
//  * 像素总数上限 2^28；数据长度必须精确等于 宽×高×深；
//  * TUPLTYPE 可省略，值不得含空白；头部行可用 `#` 整行注释；
//  * 编码固定写 MAXVAL 与可选 TUPLTYPE，数据原样追加。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <string>
#include <vector>

namespace ASL::Imaging
{
    /// <summary>PAM 图像。</summary>
    struct PamImage final
    {
        /// <summary>宽度。</summary>
        UInt32 Width = 0;
        /// <summary>高度。</summary>
        UInt32 Height = 0;
        /// <summary>每像素通道数。</summary>
        UInt8 Depth = 0;
        /// <summary>最大样本值（1..255）。</summary>
        UInt16 MaxVal = 255;
        /// <summary>元组类型（可为空）。</summary>
        std::string TupleType;
        /// <summary>交错样本数据。</summary>
        std::vector<UInt8> Data;
    };

    /// <summary>PAM 编解码器。</summary>
    class PamCodec final
    {
    public:
        /// <summary>最大像素数。</summary>
        static constexpr UInt32 MaximumPixels = 1u << 28;

        /// <summary>构造 <c>PamCodec</c>：按参数初始化实例。</summary>
        PamCodec() = delete;

        /// <summary>解码 PAM 数据。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="size">字节数。</param>
        /// <param name="image">输出；失败时保持原值。</param>
        /// <returns>头部与数据长度均合法时返回 true。</returns>
        [[nodiscard]] static bool Decode(const UInt8* data, SizeType size,
                                         PamImage& image)
        {
            if (data == nullptr || size < 3)
            {
                return false;
            }
            if (data[0] != 'P' || data[1] != '7')
            {
                return false;
            }
            if (data[2] != '\n' && data[2] != '\r' && data[2] != ' '
                && data[2] != '\t')
            {
                return false;
            }
            SizeType offset = 2;
            PamImage parsed;
            bool haveWidth = false;
            bool haveHeight = false;
            bool haveDepth = false;
            bool haveMaxVal = false;
            bool haveTuple = false;
            bool haveEnd = false;
            while (offset < size)
            {
                SizeType end = offset;
                while (end < size && data[end] != '\n')
                {
                    ++end;
                }
                std::string line(
                    reinterpret_cast<const char*>(data + offset), end - offset);
                if (!line.empty() && line.back() == '\r')
                {
                    line.pop_back();
                }
                offset = end < size ? end + 1 : size;
                if (line.empty() || line[0] == '#')
                {
                    continue;
                }
                if (line == "ENDHDR")
                {
                    haveEnd = true;
                    break;
                }
                const SizeType space = line.find_first_of(" \t");
                if (space == std::string::npos)
                {
                    return false;
                }
                const std::string key = Upper(Trim(line.substr(0, space)));
                const std::string value = Trim(line.substr(space + 1));
                if (value.empty())
                {
                    return false;
                }
                if (key == "WIDTH")
                {
                    UInt32 width = 0;
                    if (haveWidth || !ParseNumber(value, MaximumPixels, width)
                        || width == 0)
                    {
                        return false;
                    }
                    parsed.Width = width;
                    haveWidth = true;
                }
                else if (key == "HEIGHT")
                {
                    UInt32 height = 0;
                    if (haveHeight
                        || !ParseNumber(value, MaximumPixels, height)
                        || height == 0)
                    {
                        return false;
                    }
                    parsed.Height = height;
                    haveHeight = true;
                }
                else if (key == "DEPTH")
                {
                    UInt32 depth = 0;
                    if (haveDepth || !ParseNumber(value, 16, depth)
                        || depth == 0)
                    {
                        return false;
                    }
                    parsed.Depth = static_cast<UInt8>(depth);
                    haveDepth = true;
                }
                else if (key == "MAXVAL")
                {
                    UInt32 maxVal = 0;
                    if (haveMaxVal || !ParseNumber(value, 255, maxVal)
                        || maxVal == 0)
                    {
                        return false;
                    }
                    parsed.MaxVal = static_cast<UInt16>(maxVal);
                    haveMaxVal = true;
                }
                else if (key == "TUPLTYPE")
                {
                    if (haveTuple || !ValidateTupleType(value))
                    {
                        return false;
                    }
                    parsed.TupleType = value;
                    haveTuple = true;
                }
                else
                {
                    return false;
                }
            }
            if (!haveEnd || !haveWidth || !haveHeight || !haveDepth
                || !haveMaxVal)
            {
                return false;
            }
            const UInt64 pixelCount =
                static_cast<UInt64>(parsed.Width) * parsed.Height;
            if (pixelCount == 0 || pixelCount > MaximumPixels)
            {
                return false;
            }
            const UInt64 expected = pixelCount * parsed.Depth;
            if (static_cast<UInt64>(size - offset) != expected)
            {
                return false;
            }
            parsed.Data.assign(data + offset, data + size);
            image = std::move(parsed);
            return true;
        }

        /// <summary>编码 PAM 数据。</summary>
        /// <param name="image">图像。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>字段与数据长度合法时返回 true。</returns>
        [[nodiscard]] static bool Encode(const PamImage& image,
                                         std::vector<UInt8>& output)
        {
            output.clear();
            if (image.Width == 0 || image.Height == 0 || image.Depth == 0
                || image.Depth > 16 || image.MaxVal == 0 || image.MaxVal > 255)
            {
                return false;
            }
            const UInt64 pixelCount =
                static_cast<UInt64>(image.Width) * image.Height;
            if (pixelCount == 0 || pixelCount > MaximumPixels
                || image.Data.size() != pixelCount * image.Depth)
            {
                return false;
            }
            if (!image.TupleType.empty()
                && !ValidateTupleType(image.TupleType))
            {
                return false;
            }
            std::string header = "P7\r\nWIDTH ";
            header += std::to_string(image.Width);
            header += "\r\nHEIGHT ";
            header += std::to_string(image.Height);
            header += "\r\nDEPTH ";
            header += std::to_string(static_cast<UInt32>(image.Depth));
            header += "\r\nMAXVAL ";
            header += std::to_string(static_cast<UInt32>(image.MaxVal));
            header += "\r\n";
            if (!image.TupleType.empty())
            {
                header += "TUPLTYPE ";
                header += image.TupleType;
                header += "\r\n";
            }
            header += "ENDHDR\r\n";
            output.assign(header.begin(), header.end());
            output.insert(output.end(), image.Data.begin(), image.Data.end());
            return true;
        }

    private:
        /// <summary>ASCII 转大写。</summary>
        [[nodiscard]] static std::string Upper(std::string text)
        {
            for (char& character : text)
            {
                if (character >= 'a' && character <= 'z')
                {
                    character = static_cast<char>(character - 'a' + 'A');
                }
            }
            return text;
        }

        /// <summary>去两端空格与制表。</summary>
        [[nodiscard]] static std::string Trim(const std::string& text)
        {
            SizeType begin = 0;
            SizeType end = text.size();
            while (begin < end && (text[begin] == ' ' || text[begin] == '\t'))
            {
                ++begin;
            }
            while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t'))
            {
                --end;
            }
            return text.substr(begin, end - begin);
        }

        /// <summary>解析十进制数字。</summary>
        [[nodiscard]] static bool ParseNumber(const std::string& text,
                                              UInt32 limit, UInt32& value)
        {
            if (text.empty() || text.size() > 10)
            {
                return false;
            }
            UInt64 result = 0;
            for (char character : text)
            {
                if (character < '0' || character > '9')
                {
                    return false;
                }
                result = result * 10u
                         + static_cast<UInt64>(character - '0');
                if (result > limit)
                {
                    return false;
                }
            }
            value = static_cast<UInt32>(result);
            return true;
        }

        /// <summary>元组类型为不含空白的可见字符。</summary>
        [[nodiscard]] static bool ValidateTupleType(const std::string& text)
        {
            if (text.empty())
            {
                return false;
            }
            for (char character : text)
            {
                if (character <= ' ' || character == 127)
                {
                    return false;
                }
            }
            return true;
        }
    };
}  // namespace ASL::Imaging
