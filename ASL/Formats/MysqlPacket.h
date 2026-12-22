// ASL/Formats/MysqlPacket.h
// MySQL 协议包（3 字节小端长度 + 1 字节序号 + 负载）
#ifndef ASL_FORMATS_MYSQLPACKET_H
#define ASL_FORMATS_MYSQLPACKET_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>MySQL 协议包头部与首个负载字节。</summary>
    struct MysqlPacketInfo
    {
        /// <summary>负载长度，由前 3 字节按小端拼出。</summary>
        SizeType PayloadLength = 0;
        /// <summary>包序号，0 到 255 循环。</summary>
        UInt8 Sequence = 0;
        /// <summary>负载首字节，即命令编号。</summary>
        UInt8 Command = 0;
        /// <summary>负载长度达到上限，需要后续分片。</summary>
        bool Split = false;
    };

    /// <summary>MySQL 协议包解析器。</summary>
    class MysqlPacket final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MysqlPacket() = delete;
        /// <summary>解析包头部。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>长度自洽且缓冲足够时返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, MysqlPacketInfo& info)
        {
            if (data == nullptr || length < 4) { return false; }
            const SizeType payloadLength = static_cast<SizeType>(data[0])
                                         | (static_cast<SizeType>(data[1]) << 8)
                                         | (static_cast<SizeType>(data[2]) << 16);
            if (length < 4 + payloadLength) { return false; }
            MysqlPacketInfo result;
            result.PayloadLength = payloadLength;
            result.Sequence = data[3];
            result.Command = payloadLength == 0 ? static_cast<UInt8>(0) : data[4];
            result.Split = payloadLength >= 0x00FFFFFF;
            info = result;
            return true;
        }
        /// <summary>判断包头之后是否还有负载。</summary>
        /// <param name="info">字段。</param>
        /// <returns>负载长度大于 0 时返回 true。</returns>
        [[nodiscard]] static bool HasPayload(const MysqlPacketInfo& info) noexcept
        {
            return info.PayloadLength > 0;
        }
        /// <summary>把命令编号翻成名称。</summary>
        /// <param name="command">命令编号。</param>
        /// <returns>命令名称；未知编号返回 UNKNOWN。</returns>
        [[nodiscard]] static StringView CommandName(UInt8 command) noexcept
        {
            switch (command)
            {
            case 0x00: return StringView("COM_SLEEP");
            case 0x01: return StringView("COM_QUIT");
            case 0x02: return StringView("COM_INIT_DB");
            case 0x03: return StringView("COM_QUERY");
            case 0x0E: return StringView("COM_PING");
            default: return StringView("UNKNOWN");
            }
        }
    };
}
#endif  // ASL_FORMATS_MYSQLPACKET_H
