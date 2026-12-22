// ASL/Formats/IcoHeader.h
// ICO/CUR 图标目录
#ifndef ASL_FORMATS_ICOHEADER_H
#define ASL_FORMATS_ICOHEADER_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>图标目录头。</summary>
    struct IcoHeader
    {
        /// <summary>保留字段（应为 0）。</summary>
        UInt16 Reserved = 0;
        /// <summary>类型（1 图标、2 光标）。</summary>
        UInt16 Type = 0;
        /// <summary>图像个数。</summary>
        SizeType Count = 0;
    };

    /// <summary>图标目录项。</summary>
    struct IcoDirEntry
    {
        /// <summary>宽度（0 表示 256）。</summary>
        UInt8 Width = 0;
        /// <summary>高度（0 表示 256）。</summary>
        UInt8 Height = 0;
        /// <summary>调色板颜色数（0 表示真彩）。</summary>
        UInt8 ColorCount = 0;
        /// <summary>颜色平面数（光标为热点 X）。</summary>
        UInt16 Planes = 0;
        /// <summary>每像素位数（光标为热点 Y）。</summary>
        UInt16 BitCount = 0;
        /// <summary>图像数据字节数。</summary>
        UInt32 BytesInResource = 0;
        /// <summary>图像数据在文件中的偏移。</summary>
        UInt32 ImageOffset = 0;
    };

    /// <summary>ICO 目录解析器。</summary>
    /// <remarks>
    /// 目录是 6 字节头加 count 个 16 字节项。宽高字段只有一个字节，
    /// 值为 0 时实际表示 256 像素，这是 ICO 格式里唯一需要特别解释的约定。
    /// 各图像数据按 ImageOffset 与 BytesInResource 定位，通常是 PNG 或 DIB。
    /// </remarks>
    class IcoHeaderParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IcoHeaderParser() = delete;
        /// <summary>解析目录头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, IcoHeader& header)
        {
            if (data == nullptr || length < 6) { return false; }
            IcoHeader result;
            result.Reserved = ReadUInt16(data);
            result.Type = ReadUInt16(data + 2);
            result.Count = ReadUInt16(data + 4);
            if (result.Reserved != 0 || (result.Type != 1 && result.Type != 2)) { return false; }
            if (6 + result.Count * 16 > length) { return false; }
            header = std::move(result);
            return true;
        }
        /// <summary>解析第 index 个目录项。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="index">目录项序号。</param>
        /// <param name="entry">输出目录项。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseEntry(const Byte* data, SizeType length, SizeType index, IcoDirEntry& entry)
        {
            if (data == nullptr || 6 + (index + 1) * 16 > length) { return false; }
            const SizeType offset = 6 + index * 16;
            IcoDirEntry result;
            result.Width = data[offset];
            result.Height = data[offset + 1];
            result.ColorCount = data[offset + 2];
            result.Planes = ReadUInt16(data + offset + 4);
            result.BitCount = ReadUInt16(data + offset + 6);
            result.BytesInResource = ReadUInt32(data + offset + 8);
            result.ImageOffset = ReadUInt32(data + offset + 12);
            entry = result;
            return true;
        }
        /// <summary>把宽高字段换算成像素值。</summary>
        /// <param name="value">目录项中的宽或高字节。</param>
        /// <returns>像素数（0 换算为 256）。</returns>
        [[nodiscard]] static SizeType PixelSize(UInt8 value) noexcept
        {
            return value == 0 ? 256u : static_cast<SizeType>(value);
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
#endif  // ASL_FORMATS_ICOHEADER_H
