// ASL/Formats/AmqpProtocolHeader.h
// AMQP 0-9-1 协议头与方法帧头
#ifndef ASL_FORMATS_AMQPPROTOCOLHEADER_H
#define ASL_FORMATS_AMQPPROTOCOLHEADER_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>AMQP 协议头与帧头字段。</summary>
    struct AmqpProtocolHeaderInfo
    {
        /// <summary>主版本号。</summary>
        UInt8 Major = 0;
        /// <summary>次版本号。</summary>
        UInt8 Minor = 0;
        /// <summary>修订号。</summary>
        UInt8 Revision = 0;
        /// <summary>帧类型，1 方法、2 头部、3 正文、8 心跳。</summary>
        UInt8 FrameType = 0;
        /// <summary>通道号，大端 2 字节。</summary>
        UInt16 Channel = 0;
        /// <summary>帧负载长度，大端 4 字节。</summary>
        UInt32 FrameSize = 0;
    };

    /// <summary>AMQP 协议头解析器。</summary>
    class AmqpProtocolHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AmqpProtocolHeader() = delete;
        /// <summary>解析协议头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>AMQP 加零字节开头时返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, AmqpProtocolHeaderInfo& info)
        {
            if (!IsProtocolHeader(data, length)) { return false; }
            AmqpProtocolHeaderInfo result;
            result.Major = data[5];
            result.Minor = data[6];
            result.Revision = data[7];
            info = result;
            return true;
        }
        /// <summary>解析帧头。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>缓冲至少 7 字节时返回 true。</returns>
        static bool ParseFrame(const Byte* data, SizeType length, AmqpProtocolHeaderInfo& info)
        {
            if (data == nullptr || length < 7) { return false; }
            AmqpProtocolHeaderInfo result;
            result.FrameType = data[0];
            result.Channel = static_cast<UInt16>((static_cast<UInt16>(data[1]) << 8)
                                               | static_cast<UInt16>(data[2]));
            result.FrameSize = (static_cast<UInt32>(data[3]) << 24)
                             | (static_cast<UInt32>(data[4]) << 16)
                             | (static_cast<UInt32>(data[5]) << 8)
                             | static_cast<UInt32>(data[6]);
            info = result;
            return true;
        }
        /// <summary>判断是否为协议头魔数。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>AMQP 加零字节开头时返回 true。</returns>
        [[nodiscard]] static bool IsProtocolHeader(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 8) { return false; }
            return data[0] == 'A' && data[1] == 'M' && data[2] == 'Q' && data[3] == 'P'
                && data[4] == 0;
        }
    };
}
#endif  // ASL_FORMATS_AMQPPROTOCOLHEADER_H
