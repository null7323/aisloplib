// ASL/Formats/PcapGlobalHeader.h
// libpcap 文件头与包记录头
#ifndef ASL_FORMATS_PCAPGLOBALHEADER_H
#define ASL_FORMATS_PCAPGLOBALHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>pcap 全局头。</summary>
    struct PcapGlobalHeader
    {
        /// <summary>魔数原始文本（A1B2C3D4 或 A1B23C4D，纳秒精度）。</summary>
        String Magic;
        /// <summary>是否为大端字节序。</summary>
        bool BigEndian = false;
        /// <summary>是否纳秒时间戳精度。</summary>
        bool Nanosecond = false;
        /// <summary>主版本号。</summary>
        UInt16 MajorVersion = 0;
        /// <summary>次版本号。</summary>
        UInt16 MinorVersion = 0;
        /// <summary>抓包快照长度。</summary>
        UInt32 SnapLength = 0;
        /// <summary>链路层类型（LINKTYPE_*）。</summary>
        UInt32 LinkType = 0;
    };

    /// <summary>pcap 文件头解析器。</summary>
    /// <remarks>
    /// 魔数同时决定字节序与时间戳精度：0xA1B2C3D4 / 0xA1B23C4D 是小端读出的值，
    /// 若按大端读出这两个值就说明文件是大端序。后续所有整数字段都要按该字节序读，
    /// 因此解析结果里把字节序一并返回，供包记录头继续使用。
    /// </remarks>
    class PcapGlobalHeaderParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PcapGlobalHeaderParser() = delete;
        /// <summary>解析 24 字节全局头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出头信息。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, PcapGlobalHeader& header)
        {
            if (data == nullptr || length < 24) { return false; }
            const UInt32 little = ReadUInt32(data, false);
            const UInt32 big = ReadUInt32(data, true);
            PcapGlobalHeader result;
            if (little == 0xA1B2C3D4u || little == 0xA1B23C4Du)
            {
                result.BigEndian = false;
            }
            else if (big == 0xA1B2C3D4u || big == 0xA1B23C4Du)
            {
                result.BigEndian = true;
            }
            else
            {
                return false;
            }
            const UInt32 magic = result.BigEndian ? big : little;
            result.Nanosecond = magic == 0xA1B23C4Du;
            result.Magic = result.Nanosecond ? String("A1B23C4D") : String("A1B2C3D4");
            result.MajorVersion = ReadUInt16(data + 4, result.BigEndian);
            result.MinorVersion = ReadUInt16(data + 6, result.BigEndian);
            result.SnapLength = ReadUInt32(data + 16, result.BigEndian);
            result.LinkType = ReadUInt32(data + 20, result.BigEndian);
            header = std::move(result);
            return true;
        }
        /// <summary>解析 16 字节包记录头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="bigEndian">全局头给出的字节序。</param>
        /// <param name="capturedLength">输出抓取长度。</param>
        /// <param name="originalLength">输出原始长度。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParsePacketHeader(const Byte* data, SizeType length, bool bigEndian,
                                      UInt32& capturedLength, UInt32& originalLength) noexcept
        {
            if (data == nullptr || length < 16) { return false; }
            capturedLength = ReadUInt32(data + 8, bigEndian);
            originalLength = ReadUInt32(data + 12, bigEndian);
            return true;
        }
    private:
        /// <summary>读取 16 位整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <param name="bigEndian">是否大端。</param>
        /// <returns>数值。</returns>
        static UInt16 ReadUInt16(const Byte* data, bool bigEndian) noexcept
        {
            if (bigEndian)
            {
                return static_cast<UInt16>((static_cast<UInt16>(data[0]) << 8) | data[1]);
            }
            return static_cast<UInt16>((static_cast<UInt16>(data[1]) << 8) | data[0]);
        }
        /// <summary>读取 32 位整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <param name="bigEndian">是否大端。</param>
        /// <returns>数值。</returns>
        static UInt32 ReadUInt32(const Byte* data, bool bigEndian) noexcept
        {
            if (bigEndian)
            {
                return (static_cast<UInt32>(data[0]) << 24) | (static_cast<UInt32>(data[1]) << 16) |
                       (static_cast<UInt32>(data[2]) << 8) | static_cast<UInt32>(data[3]);
            }
            return (static_cast<UInt32>(data[3]) << 24) | (static_cast<UInt32>(data[2]) << 16) |
                   (static_cast<UInt32>(data[1]) << 8) | static_cast<UInt32>(data[0]);
        }
    };
}
#endif  // ASL_FORMATS_PCAPGLOBALHEADER_H
