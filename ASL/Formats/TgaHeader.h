// ASL/Formats/TgaHeader.h
// TGA 18 字节文件头
#ifndef ASL_FORMATS_TGAHEADER_H
#define ASL_FORMATS_TGAHEADER_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>TGA 头摘要。</summary>
    struct TgaFileHeader
    {
        /// <summary>图像 ID 字段长度。</summary>
        UInt8 IdLength = 0;
        /// <summary>调色板类型（0 无、1 有）。</summary>
        UInt8 ColorMapType = 0;
        /// <summary>图像类型（1 索引、2 真彩、3 灰度；加 8 表示 RLE）。</summary>
        UInt8 ImageType = 0;
        /// <summary>调色板首项索引。</summary>
        UInt16 ColorMapFirstIndex = 0;
        /// <summary>调色板长度（项数）。</summary>
        UInt16 ColorMapLength = 0;
        /// <summary>调色板每项位数。</summary>
        UInt8 ColorMapDepth = 0;
        /// <summary>水平原点。</summary>
        UInt16 XOrigin = 0;
        /// <summary>垂直原点。</summary>
        UInt16 YOrigin = 0;
        /// <summary>宽度。</summary>
        UInt16 Width = 0;
        /// <summary>高度。</summary>
        UInt16 Height = 0;
        /// <summary>像素位数。</summary>
        UInt8 PixelDepth = 0;
        /// <summary>图像描述（低 4 位为 alpha 位数，最高位表示自上而下）。</summary>
        UInt8 Descriptor = 0;
        /// <summary>像素数据偏移（含 ID 字段与调色板）。</summary>
        SizeType DataOffset = 0;
    };

    /// <summary>TGA 头解析器。</summary>
    /// <remarks>
    /// TGA 没有魔数，只能按 18 字节固定布局解释，因此校验依赖字段合理性：
    /// 图像类型必须在 0..11，像素位数必须在 8/15/16/24/32 之间。
    /// 数据偏移 = 18 + ID 长度 + 调色板项数 × 每项字节数。
    /// </remarks>
    class TgaHeaderParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TgaHeaderParser() = delete;
        /// <summary>解析 TGA 头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>字段合理返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, TgaFileHeader& header)
        {
            if (data == nullptr || length < 18) { return false; }
            TgaFileHeader result;
            result.IdLength = data[0];
            result.ColorMapType = data[1];
            result.ImageType = data[2];
            result.ColorMapFirstIndex = ReadUInt16(data + 3);
            result.ColorMapLength = ReadUInt16(data + 5);
            result.ColorMapDepth = data[7];
            result.XOrigin = ReadUInt16(data + 8);
            result.YOrigin = ReadUInt16(data + 10);
            result.Width = ReadUInt16(data + 12);
            result.Height = ReadUInt16(data + 14);
            result.PixelDepth = data[16];
            result.Descriptor = data[17];
            if (result.ImageType > 11 || result.Width == 0 || result.Height == 0) { return false; }
            const UInt8 depth = result.PixelDepth;
            if (depth != 8 && depth != 15 && depth != 16 && depth != 24 && depth != 32)
            {
                return false;
            }
            const SizeType paletteBytes =
                static_cast<SizeType>(result.ColorMapLength) * ((result.ColorMapDepth + 7u) / 8u);
            result.DataOffset = 18 + result.IdLength + paletteBytes;
            if (result.DataOffset > length) { return false; }
            header = std::move(result);
            return true;
        }
        /// <summary>判断是否使用 RLE 压缩。</summary>
        /// <param name="header">头信息。</param>
        /// <returns>图像类型大于等于 9 返回 true。</returns>
        [[nodiscard]] static bool IsRle(const TgaFileHeader& header) noexcept
        {
            return header.ImageType >= 9;
        }
    private:
        /// <summary>读取小端 16 位。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>数值。</returns>
        static UInt16 ReadUInt16(const Byte* data) noexcept
        {
            return static_cast<UInt16>(static_cast<UInt16>(data[0]) |
                                       (static_cast<UInt16>(data[1]) << 8));
        }
    };
}
#endif  // ASL_FORMATS_TGAHEADER_H
