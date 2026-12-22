// ASL/Formats/PsdHeader.h
// Photoshop 文档的 8BPS 文件头
#ifndef ASL_FORMATS_PSDHEADER_H
#define ASL_FORMATS_PSDHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>PSD 头部字段。</summary>
    struct PsdFields
    {
        /// <summary>版本：1 为 PSD，2 为 PSB。</summary>
        UInt16 Version = 0;
        /// <summary>通道数（含 alpha 通道）。</summary>
        UInt16 Channels = 0;
        /// <summary>图像高度（像素）。</summary>
        UInt32 Height = 0;
        /// <summary>图像宽度（像素）。</summary>
        UInt32 Width = 0;
        /// <summary>每通道位深：1、8、16 或 32。</summary>
        UInt16 BitDepth = 0;
        /// <summary>颜色模式：1 灰度、3 RGB、4 CMYK。</summary>
        UInt16 ColorMode = 0;
    };

    /// <summary>PSD 头部解析器。</summary>
    /// <remarks>
    /// 26 字节文件头全部大端：偏移 0 是 "8BPS"，4 是版本（1 或 2），6 起 6 字节
    /// 保留，12 是通道数，14 是高，18 是宽，22 是位深，24 是颜色模式。宽或高为 0
    /// 的文件头视为损坏。
    /// </remarks>
    class PsdHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PsdHeader() = delete;
        /// <summary>解析 PSD 头部。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>魔数、版本与尺寸都合法时返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, PsdFields& fields)
        {
            if (!HasMagic(data, length) || length < 26) { return false; }
            PsdFields result;
            result.Version = ReadBigEndian16(data + 4);
            if (result.Version != 1 && result.Version != 2) { return false; }
            result.Channels = ReadBigEndian16(data + 12);
            result.Height = ReadBigEndian32(data + 14);
            result.Width = ReadBigEndian32(data + 18);
            result.BitDepth = ReadBigEndian16(data + 22);
            result.ColorMode = ReadBigEndian16(data + 24);
            if (result.Channels == 0 || result.Width == 0 || result.Height == 0) { return false; }
            fields = std::move(result);
            return true;
        }
        /// <summary>判断缓冲是否以 "8BPS" 开头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>前 4 字节匹配时返回 true。</returns>
        [[nodiscard]] static bool HasMagic(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 4) { return false; }
            return data[0] == '8' && data[1] == 'B' && data[2] == 'P' && data[3] == 'S';
        }
        /// <summary>判断是否为 RGB 图像。</summary>
        /// <param name="fields">字段。</param>
        /// <returns>颜色模式为 3 时返回 true。</returns>
        [[nodiscard]] static bool IsRgb(const PsdFields& fields) noexcept
        {
            return fields.ColorMode == 3;
        }
    private:
        /// <summary>按大端读取 16 位整数。</summary>
        /// <param name="data">起始字节。</param>
        /// <returns>读出的数值。</returns>
        static UInt16 ReadBigEndian16(const Byte* data) noexcept
        {
            return static_cast<UInt16>((static_cast<UInt16>(data[0]) << 8) |
                                       static_cast<UInt16>(data[1]));
        }
        /// <summary>按大端读取 32 位整数。</summary>
        /// <param name="data">起始字节。</param>
        /// <returns>读出的数值。</returns>
        static UInt32 ReadBigEndian32(const Byte* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) |
                   (static_cast<UInt32>(data[1]) << 16) |
                   (static_cast<UInt32>(data[2]) << 8) |
                   static_cast<UInt32>(data[3]);
        }
    };
}
#endif  // ASL_FORMATS_PSDHEADER_H
