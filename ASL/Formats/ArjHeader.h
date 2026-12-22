// ASL/Formats/ArjHeader.h
// ARJ 压缩包基本头
#ifndef ASL_FORMATS_ARJHEADER_H
#define ASL_FORMATS_ARJHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ARJ 基本头字段。</summary>
    struct ArjHeaderInfo
    {
        /// <summary>基本头长度，含本字段自身与尾部 CRC（最小 30）。</summary>
        UInt16 HeaderSize = 0;
        /// <summary>归档程序版本号。</summary>
        UInt8 ArchiverVersion = 0;
        /// <summary>解压所需的最低版本号。</summary>
        UInt8 MinimumVersion = 0;
        /// <summary>宿主操作系统编号（0 为 MS-DOS，2 为 Windows）。</summary>
        UInt8 HostOs = 0;
        /// <summary>归档标志位。</summary>
        UInt8 Flags = 0;
        /// <summary>成员类型（0 为二进制文件，2 为文本目录）。</summary>
        UInt8 FileType = 0;
    };

    /// <summary>ARJ 基本头解析器。</summary>
    /// <remarks>
    /// ARJ 每个成员以 0x60 0xEA 两字节魔数开头，随后是 16 位小端的
    /// 基本头长度，再往后依次是归档版本、最低版本、宿主系统、标志位、
    /// 安全版本、成员类型等单字节字段，头的最后 4 字节是该头的 CRC32。
    /// </remarks>
    class ArjHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ArjHeader() = delete;
        /// <summary>解析基本头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>魔数正确且头长度自洽时返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, ArjHeaderInfo& info) noexcept
        {
            if (!Validate(data, length)) { return false; }
            ArjHeaderInfo result;
            result.HeaderSize = ReadLittle16(data + 2);
            result.ArchiverVersion = data[5];
            result.MinimumVersion = data[6];
            result.HostOs = data[7];
            result.Flags = data[8];
            result.FileType = data[10];
            info = std::move(result);
            return true;
        }
        /// <summary>校验魔数与头长度。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>前两字节为 0x60 0xEA 且头长度介于 30 与总长度之间时返回 true。</returns>
        [[nodiscard]] static bool Validate(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 30) { return false; }
            if (data[0] != 0x60 || data[1] != 0xEA) { return false; }
            const SizeType headerSize = ReadLittle16(data + 2);
            return headerSize >= 30 && headerSize <= length;
        }
    private:
        /// <summary>按小端读取 16 位无符号整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>整数值。</returns>
        static UInt16 ReadLittle16(const Byte* data) noexcept
        {
            return static_cast<UInt16>(static_cast<UInt16>(data[0]) | (static_cast<UInt16>(data[1]) << 8));
        }
    };
}
#endif  // ASL_FORMATS_ARJHEADER_H
