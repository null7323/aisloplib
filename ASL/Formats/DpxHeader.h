// ASL/Formats/DpxHeader.h
// DPX 图像文件头
#ifndef ASL_FORMATS_DPXHEADER_H
#define ASL_FORMATS_DPXHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>DPX 文件头字段。</summary>
    struct DpxHeaderFields
    {
        /// <summary>文件是否为大端（魔数 "SDPX" 为大端，"XPDS" 为小端）。</summary>
        bool BigEndian = true;
        /// <summary>图像宽度（偏移 0x104）。</summary>
        UInt32 Width = 0;
        /// <summary>图像高度（偏移 0x108）。</summary>
        UInt32 Height = 0;
        /// <summary>头部版本串（偏移 8，8 字节）。</summary>
        String Version;
    };

    /// <summary>DPX 文件头解析器。</summary>
    /// <remarks>
    /// 头部固定 2048 字节。0-3 字节是魔数：大端文件写 "SDPX"，小端文件写
    /// 字节序翻转后的 "XPDS"。8-15 字节是版本串（如 "V2.0"），图像信息从
    /// 偏移 0x100 开始，其中 0x104 是宽、0x108 是高。宽度高度的字节序
    /// 与魔数方向一致，因此必须按 BigEndian 标志切换读取方式。
    /// </remarks>
    class DpxHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DpxHeader() = delete;
        /// <summary>解析所需的最小字节数。</summary>
        static constexpr SizeType HeaderSize = 0x10C;
        /// <summary>判断是否为 DPX 文件。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>魔数匹配且长度足够返回 true。</returns>
        static bool IsValid(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < HeaderSize) { return false; }
            return IsMagic(data, 'S', 'D', 'P', 'X') || IsMagic(data, 'X', 'P', 'D', 'S');
        }
        /// <summary>解析 DPX 文件头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>解析成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, DpxHeaderFields& fields)
        {
            if (!IsValid(data, length)) { return false; }
            DpxHeaderFields result;
            result.BigEndian = IsMagic(data, 'S', 'D', 'P', 'X');
            result.Version = ReadText(data, 8, 8);
            result.Width = result.BigEndian ? ReadBig32(data + 0x104) : ReadLittle32(data + 0x104);
            result.Height = result.BigEndian ? ReadBig32(data + 0x108) : ReadLittle32(data + 0x108);
            fields = std::move(result);
            return true;
        }
        /// <summary>判断文件是否大端。</summary>
        /// <param name="fields">头字段。</param>
        /// <returns>大端返回 true。</returns>
        [[nodiscard]] static bool IsBigEndian(const DpxHeaderFields& fields) noexcept
        {
            return fields.BigEndian;
        }
    private:
        /// <summary>比较 4 字节魔数。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="a">第 1 字节。</param>
        /// <param name="b">第 2 字节。</param>
        /// <param name="c">第 3 字节。</param>
        /// <param name="d">第 4 字节。</param>
        /// <returns>完全相同返回 true。</returns>
        static bool IsMagic(const Byte* data, char a, char b, char c, char d) noexcept
        {
            return data[0] == static_cast<Byte>(a) && data[1] == static_cast<Byte>(b) &&
                   data[2] == static_cast<Byte>(c) && data[3] == static_cast<Byte>(d);
        }
        /// <summary>读取定长文本，遇 NUL 结束。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="offset">起点。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>文本。</returns>
        static String ReadText(const Byte* data, SizeType offset, SizeType capacity)
        {
            String text;
            for (SizeType index = 0; index < capacity && data[offset + index] != 0; ++index)
            {
                text.PushBack(static_cast<char>(data[offset + index]));
            }
            return text;
        }
        /// <summary>读取 32 位大端整数。</summary>
        /// <param name="data">起始字节。</param>
        /// <returns>读出的值。</returns>
        static UInt32 ReadBig32(const Byte* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) |
                   (static_cast<UInt32>(data[1]) << 16) |
                   (static_cast<UInt32>(data[2]) << 8) |
                   static_cast<UInt32>(data[3]);
        }
        /// <summary>读取 32 位小端整数。</summary>
        /// <param name="data">起始字节。</param>
        /// <returns>读出的值。</returns>
        static UInt32 ReadLittle32(const Byte* data) noexcept
        {
            return (static_cast<UInt32>(data[0])) |
                   (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) |
                   (static_cast<UInt32>(data[3]) << 24);
        }
    };
}
#endif  // ASL_FORMATS_DPXHEADER_H
