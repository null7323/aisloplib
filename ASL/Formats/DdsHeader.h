// ASL/Formats/DdsHeader.h
// DirectDraw 表面 DDS 文件头
#ifndef ASL_FORMATS_DDSHEADER_H
#define ASL_FORMATS_DDSHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>DDS 头部字段。</summary>
    struct DdsFields
    {
        /// <summary>头部长度，固定 124。</summary>
        UInt32 HeaderSize = 0;
        /// <summary>能力标志位（DDSD_* 掩码组合）。</summary>
        UInt32 Flags = 0;
        /// <summary>图像高度（像素）。</summary>
        UInt32 Height = 0;
        /// <summary>图像宽度（像素）。</summary>
        UInt32 Width = 0;
        /// <summary>mipmap 层数；0 表示未声明。</summary>
        UInt32 MipMapCount = 0;
        /// <summary>像素格式 FourCC，如 DXT5；未压缩格式为空。</summary>
        String FourCC;
    };

    /// <summary>DDS 头部解析器：字段全部小端，FourCC 位于偏移 84。</summary>
    class DdsHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DdsHeader() = delete;
        /// <summary>解析 DDS 头部。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>魔数与头部长度都合法时返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, DdsFields& fields)
        {
            if (!HasMagic(data, length) || length < 128) { return false; }
            DdsFields result;
            result.HeaderSize = ReadLittleEndian32(data + 4);
            if (result.HeaderSize != 124) { return false; }
            result.Flags = ReadLittleEndian32(data + 8);
            result.Height = ReadLittleEndian32(data + 12);
            result.Width = ReadLittleEndian32(data + 16);
            result.MipMapCount = ReadLittleEndian32(data + 28);
            result.FourCC = ReadFourCC(data + 84);
            if (result.Width == 0 || result.Height == 0) { return false; }
            fields = std::move(result);
            return true;
        }
        /// <summary>判断缓冲是否以 "DDS " 开头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>前 4 字节匹配时返回 true。</returns>
        [[nodiscard]] static bool HasMagic(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 4) { return false; }
            return data[0] == 'D' && data[1] == 'D' && data[2] == 'S' && data[3] == ' ';
        }
        /// <summary>判断是否声明了 mipmap 链。</summary>
        /// <param name="fields">字段。</param>
        /// <returns>MipMapCount 大于 1 时返回 true。</returns>
        [[nodiscard]] static bool HasMipMaps(const DdsFields& fields) noexcept
        {
            return fields.MipMapCount > 1;
        }
    private:
        /// <summary>按小端读取 32 位整数。</summary>
        static UInt32 ReadLittleEndian32(const Byte* data) noexcept
        {
            return static_cast<UInt32>(data[0]) |
                   (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) |
                   (static_cast<UInt32>(data[3]) << 24);
        }
        /// <summary>读取像素格式里的四字符编码。</summary>
        static String ReadFourCC(const Byte* data)
        {
            String result;
            for (SizeType index = 0; index < 4; ++index)
            {
                if (data[index] < 0x20 || data[index] > 0x7E) { return String(); }
                result.PushBack(static_cast<char>(data[index]));
            }
            return result;
        }
    };
}
#endif  // ASL_FORMATS_DDSHEADER_H
