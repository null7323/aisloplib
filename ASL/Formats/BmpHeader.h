// ASL/Formats/BmpHeader.h
// BMP 文件头与信息头
#ifndef ASL_FORMATS_BMPHEADER_H
#define ASL_FORMATS_BMPHEADER_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>BMP 头摘要。</summary>
    struct BmpFileHeader
    {
        /// <summary>是否命中 BM 标识。</summary>
        bool HasMagic = false;
        /// <summary>文件总字节数。</summary>
        UInt32 FileSize = 0;
        /// <summary>像素数据偏移。</summary>
        UInt32 DataOffset = 0;
        /// <summary>信息头长度（40 为 BITMAPINFOHEADER）。</summary>
        UInt32 InfoSize = 0;
        /// <summary>宽度（可能为负，表示从右到左）。</summary>
        Int32 Width = 0;
        /// <summary>高度（可能为负，表示自上而下）。</summary>
        Int32 Height = 0;
        /// <summary>位深。</summary>
        UInt16 BitCount = 0;
        /// <summary>压缩方式（0 无压缩、1 RLE8、2 RLE4、3 BITFIELDS）。</summary>
        UInt32 Compression = 0;
    };

    /// <summary>BMP 头解析器。</summary>
    /// <remarks>
    /// 文件头 14 字节（BM、文件长、保留、像素偏移），随后是信息头。
    /// 宽高是有符号数：负高度表示位图自上而下存储，负宽度表示自右向左，
    /// 因此读的时候必须按有符号解释，不能简单取绝对值。
    /// </remarks>
    class BmpHeaderParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BmpHeaderParser() = delete;
        /// <summary>解析 BMP 头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, BmpFileHeader& header)
        {
            if (data == nullptr || length < 54) { return false; }
            if (data[0] != 'B' || data[1] != 'M') { return false; }
            BmpFileHeader result;
            result.HasMagic = true;
            result.FileSize = ReadUInt32(data + 2);
            result.DataOffset = ReadUInt32(data + 10);
            result.InfoSize = ReadUInt32(data + 14);
            result.Width = static_cast<Int32>(ReadUInt32(data + 18));
            result.Height = static_cast<Int32>(ReadUInt32(data + 22));
            result.BitCount = static_cast<UInt16>(data[28] | (static_cast<UInt16>(data[29]) << 8));
            result.Compression = ReadUInt32(data + 30);
            header = std::move(result);
            return true;
        }
        /// <summary>判断是否无压缩。</summary>
        /// <param name="header">头信息。</param>
        /// <returns>压缩方式为 0 返回 true。</returns>
        [[nodiscard]] static bool IsUncompressed(const BmpFileHeader& header) noexcept
        {
            return header.Compression == 0;
        }
    private:
        /// <summary>读取小端 32 位。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>数值。</returns>
        static UInt32 ReadUInt32(const Byte* data) noexcept
        {
            return static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) | (static_cast<UInt32>(data[3]) << 24);
        }
    };
}
#endif  // ASL_FORMATS_BMPHEADER_H
