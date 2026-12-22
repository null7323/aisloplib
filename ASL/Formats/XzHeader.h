// ASL/Formats/XzHeader.h
// xz 流头与尾
#ifndef ASL_FORMATS_XZHEADER_H
#define ASL_FORMATS_XZHEADER_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>xz 流头摘要。</summary>
    struct XzHeader
    {
        /// <summary>是否命中 FD 37 7A 58 5A 00 魔数。</summary>
        bool HasMagic = false;
        /// <summary>流标志（高 4 位为校验类型）。</summary>
        UInt8 StreamFlags = 0;
        /// <summary>校验类型（0 无、1 CRC32、4 CRC64、10 SHA-256）。</summary>
        UInt8 CheckType = 0;
        /// <summary>头长度（固定 12 字节）。</summary>
        SizeType HeaderSize = 0;
    };

    /// <summary>xz 流尾摘要。</summary>
    struct XzFooter
    {
        /// <summary>尾部魔数 YZ 是否命中。</summary>
        bool HasMagic = false;
        /// <summary>索引区大小（不含填充）。</summary>
        UInt32 IndexSize = 0;
        /// <summary>反向读取的流标志。</summary>
        UInt8 StreamFlags = 0;
    };

    /// <summary>xz 容器头解析器。</summary>
    /// <remarks>
    /// 流头是 6 字节魔数 + 2 字节流标志 + 4 字节 CRC32；尾部是 4 字节 CRC32 +
    /// 4 字节反向索引大小 + 2 字节流标志 + "YZ"。尾部字段按小端读取，
    /// 索引大小与实际索引字节数一致，因此可以据此定位块表。
    /// </remarks>
    class XzHeaderParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XzHeaderParser() = delete;
        /// <summary>解析流头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, XzHeader& header)
        {
            if (data == nullptr || length < 12) { return false; }
            if (data[0] != 0xFD || data[1] != 0x37 || data[2] != 0x7A || data[3] != 0x58 ||
                data[4] != 0x5A || data[5] != 0x00)
            {
                return false;
            }
            XzHeader result;
            result.HasMagic = true;
            result.StreamFlags = data[6];
            result.CheckType = static_cast<UInt8>((data[7] >> 4) & 0x0F);
            result.HeaderSize = 12;
            header = result;
            return true;
        }
        /// <summary>解析流尾。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="footer">输出尾部信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseFooter(const Byte* data, SizeType length, XzFooter& footer)
        {
            if (data == nullptr || length < 12) { return false; }
            const Byte* tail = data + length - 12;
            if (tail[10] != 'Y' || tail[11] != 'Z') { return false; }
            XzFooter result;
            result.HasMagic = true;
            result.IndexSize = static_cast<UInt32>(tail[4]) | (static_cast<UInt32>(tail[5]) << 8) |
                               (static_cast<UInt32>(tail[6]) << 16) |
                               (static_cast<UInt32>(tail[7]) << 24);
            result.StreamFlags = tail[9];
            footer = result;
            return true;
        }
    };
}
#endif  // ASL_FORMATS_XZHEADER_H
