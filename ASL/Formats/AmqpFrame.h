// ASL/Formats/AmqpFrame.h
// AMQP 0-9-1 帧头
#ifndef ASL_FORMATS_AMQPFRAME_H
#define ASL_FORMATS_AMQPFRAME_H
#include "../Core/Types.h"
namespace ASL::Formats
{
    /// <summary>AMQP 帧类型。</summary>
    enum class AmqpFrameType : UInt8
    {
        /// <summary>方法帧。</summary>
        Method = 1,
        /// <summary>内容头帧。</summary>
        Header = 2,
        /// <summary>内容体帧。</summary>
        Body = 3,
        /// <summary>心跳帧。</summary>
        Heartbeat = 8,
    };

    /// <summary>AMQP 帧视图。</summary>
    struct AmqpFrame
    {
        /// <summary>帧类型。</summary>
        AmqpFrameType Type = AmqpFrameType::Method;
        /// <summary>通道号。</summary>
        UInt16 Channel = 0;
        /// <summary>负载长度。</summary>
        UInt32 PayloadSize = 0;
        /// <summary>负载在输入中的偏移。</summary>
        SizeType PayloadOffset = 0;
        /// <summary>方法类 ID（仅方法帧）。</summary>
        UInt16 ClassId = 0;
        /// <summary>方法 ID（仅方法帧）。</summary>
        UInt16 MethodId = 0;
    };

    /// <summary>AMQP 0-9-1 帧解析器。</summary>
    class AmqpFrameCodec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AmqpFrameCodec() = delete;
        /// <summary>帧结束标记。</summary>
        static constexpr Byte FrameEnd = 0xCE;
        /// <summary>解析 offset 处的一帧。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="offset">起始偏移。</param>
        /// <param name="frame">输出帧信息。</param>
        /// <param name="nextOffset">输出下一帧偏移。</param>
        /// <returns>帧完整返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, SizeType offset, AmqpFrame& frame,
                          SizeType& nextOffset) noexcept
        {
            if (data == nullptr || offset + 8 > count) { return false; }
            const UInt8 type = data[offset];
            if (type != 1 && type != 2 && type != 3 && type != 8) { return false; }
            frame.Type = static_cast<AmqpFrameType>(type);
            frame.Channel = static_cast<UInt16>((data[offset + 1] << 8) | data[offset + 2]);
            frame.PayloadSize = ReadBigEndian32(data + offset + 3);
            frame.PayloadOffset = offset + 7;
            if (frame.PayloadOffset + frame.PayloadSize >= count) { return false; }
            if (data[frame.PayloadOffset + frame.PayloadSize] != FrameEnd) { return false; }
            if (frame.Type == AmqpFrameType::Method && frame.PayloadSize >= 4)
            {
                frame.ClassId = static_cast<UInt16>((data[frame.PayloadOffset] << 8)
                                                   | data[frame.PayloadOffset + 1]);
                frame.MethodId = static_cast<UInt16>((data[frame.PayloadOffset + 2] << 8)
                                                    | data[frame.PayloadOffset + 3]);
            }
            nextOffset = frame.PayloadOffset + frame.PayloadSize + 1;
            return true;
        }
        /// <summary>统计缓冲中的完整帧数。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>帧数（遇到不完整帧停止）。</returns>
        static SizeType CountFrames(const Byte* data, SizeType count) noexcept
        {
            SizeType total = 0;
            SizeType offset = 0;
            AmqpFrame frame;
            SizeType next = 0;
            while (offset < count)
            {
                if (!Parse(data, count, offset, frame, next)) { break; }
                ++total;
                offset = next;
            }
            return total;
        }
        /// <summary>编码帧头（9 字节，含结束标记之前的长度字段）。</summary>
        /// <param name="type">帧类型。</param>
        /// <param name="channel">通道号。</param>
        /// <param name="payloadSize">负载长度。</param>
        /// <param name="output">输出缓冲（至少 7 字节）。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>写入的字节数。</returns>
        static SizeType WriteHeader(AmqpFrameType type, UInt16 channel, UInt32 payloadSize,
                                    Byte* output, SizeType capacity) noexcept
        {
            if (output == nullptr || capacity < 7) { return 0; }
            output[0] = static_cast<Byte>(type);
            output[1] = static_cast<Byte>((channel >> 8) & 0xFF);
            output[2] = static_cast<Byte>(channel & 0xFF);
            output[3] = static_cast<Byte>((payloadSize >> 24) & 0xFF);
            output[4] = static_cast<Byte>((payloadSize >> 16) & 0xFF);
            output[5] = static_cast<Byte>((payloadSize >> 8) & 0xFF);
            output[6] = static_cast<Byte>(payloadSize & 0xFF);
            return 7;
        }
    private:
        /// <summary>读 32 位大端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt32 ReadBigEndian32(const Byte* source) noexcept
        {
            return (static_cast<UInt32>(source[0]) << 24) | (static_cast<UInt32>(source[1]) << 16)
                | (static_cast<UInt32>(source[2]) << 8) | static_cast<UInt32>(source[3]);
        }
    };
}
#endif  // ASL_FORMATS_AMQPFRAME_H
