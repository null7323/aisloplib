#pragma once

// ============================================================================
//  ASL/Formats/MqttPacket.h
//  MQTT 3.1.1 数据包编解码（CONNECT/CONNACK/PUBLISH/SUBSCRIBE 等）
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法报文返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>MQTT 控制报文类型。</summary>
    enum class MqttType : UInt8
    {
        /// <summary>连接请求。</summary>
        Connect = 1,
        /// <summary>连接确认。</summary>
        ConnAck = 2,
        /// <summary>发布消息。</summary>
        Publish = 3,
        /// <summary>发布确认（QoS 1）。</summary>
        PubAck = 4,
        /// <summary>发布收到（QoS 2）。</summary>
        PubRec = 5,
        /// <summary>发布释放（QoS 2）。</summary>
        PubRel = 6,
        /// <summary>发布完成（QoS 2）。</summary>
        PubComp = 7,
        /// <summary>订阅请求。</summary>
        Subscribe = 8,
        /// <summary>订阅确认。</summary>
        SubAck = 9,
        /// <summary>取消订阅。</summary>
        Unsubscribe = 10,
        /// <summary>取消订阅确认。</summary>
        UnsubAck = 11,
        /// <summary>心跳请求。</summary>
        PingReq = 12,
        /// <summary>心跳响应。</summary>
        PingResp = 13,
        /// <summary>断开连接。</summary>
        Disconnect = 14
    };

    /// <summary>MQTT 订阅主题过滤器。</summary>
    struct MqttTopicFilter
    {
        /// <summary>主题过滤器。</summary>
        String Filter;
        /// <summary>请求的服务质量（0/1/2）。</summary>
        UInt8 RequestedQos = 0;
    };

    /// <summary>MQTT 控制报文。</summary>
    struct MqttPacket
    {
        /// <summary>控制报文类型。</summary>
        MqttType Type = MqttType::PingReq;
        /// <summary>固定头低 4 位标志。</summary>
        UInt8 Flags = 0;
        /// <summary>可变头与负载总字节数。</summary>
        UInt32 RemainingLength = 0;
        /// <summary>CONNECT 客户端标识。</summary>
        String ClientId;
        /// <summary>CONNECT 协议级别（4 表示 3.1.1）。</summary>
        UInt8 ProtocolLevel = 4;
        /// <summary>CONNECT 连接标志。</summary>
        UInt8 ConnectFlags = 2;
        /// <summary>CONNECT 保活时间（秒）。</summary>
        UInt16 KeepAlive = 60;
        /// <summary>CONNACK 返回码。</summary>
        UInt8 ReturnCode = 0;
        /// <summary>PUBLISH 主题名。</summary>
        String Topic;
        /// <summary>报文标识符（QoS &gt; 0 或订阅类报文使用）。</summary>
        UInt16 PacketId = 0;
        /// <summary>PUBLISH 负载。</summary>
        String Payload;
        /// <summary>SUBSCRIBE 主题过滤器列表。</summary>
        Collections::List<MqttTopicFilter> Subscriptions;
    };

    /// <summary>MQTT 3.1.1 报文编解码器。</summary>
    class MqttPacketCodec final
    {
    public:
        /// <summary>解析 MQTT 报文；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, MqttPacket& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 2) { return Fail(error, "truncated fixed header"); }
            const UInt8 header = static_cast<UInt8>(input[0]);
            const UInt8 typeValue = static_cast<UInt8>(header >> 4);
            if (typeValue < 1 || typeValue > 14)
            {
                return Fail(error, "invalid packet type");
            }
            UInt32 remaining = 0;
            SizeType offset = 1;
            UInt32 multiplier = 1;
            for (SizeType i = 0; i < 4; ++i)
            {
                if (offset >= input.Length()) { return Fail(error, "truncated length"); }
                const UInt8 byte = static_cast<UInt8>(input[offset++]);
                remaining += static_cast<UInt32>(byte & 0x7Fu) * multiplier;
                if ((byte & 0x80u) == 0) { break; }
                if (i == 3) { return Fail(error, "malformed remaining length"); }
                multiplier *= 128;
            }
            if (input.Length() - offset != remaining)
            {
                return Fail(error, "remaining length mismatch");
            }
            MqttPacket packet;
            packet.Type = static_cast<MqttType>(typeValue);
            packet.Flags = static_cast<UInt8>(header & 0x0Fu);
            packet.RemainingLength = remaining;
            const UInt8 expectedFlags =
                (packet.Type == MqttType::PubRel ||
                 packet.Type == MqttType::Subscribe ||
                 packet.Type == MqttType::Unsubscribe) ? 0x02 : 0;
            if (packet.Type != MqttType::Publish && expectedFlags != 0 &&
                packet.Flags != expectedFlags)
            {
                return Fail(error, "invalid fixed header flags");
            }
            StringView body(input.Data() + offset, remaining);
            if (!ParseBody(packet, body, error)) { return false; }
            output = std::move(packet);
            return true;
        }

        /// <summary>写出 MQTT 报文；非法报文返回空串。</summary>
        [[nodiscard]] static String Write(const MqttPacket& packet)
        {
            const UInt8 typeValue = static_cast<UInt8>(packet.Type);
            if (typeValue < 1 || typeValue > 14) { return String(); }
            UInt8 flags = packet.Flags;
            if (packet.Type == MqttType::Publish)
            {
                const UInt8 qos = static_cast<UInt8>((flags >> 1) & 0x03u);
                if (qos > 2) { return String(); }
            }
            else
            {
                const UInt8 expected = (packet.Type == MqttType::PubRel ||
                                        packet.Type == MqttType::Subscribe ||
                                        packet.Type == MqttType::Unsubscribe) ? 0x02 : 0;
                if (flags != expected) { return String(); }
            }
            String body;
            if (!WriteBody(packet, body)) { return String(); }
            String output;
            output.PushBack(static_cast<char>((typeValue << 4) | flags));
            UInt32 value = static_cast<UInt32>(body.Length());
            do
            {
                UInt8 encoded = static_cast<UInt8>(value % 128);
                value /= 128;
                if (value > 0) { encoded |= 0x80u; }
                output.PushBack(static_cast<char>(encoded));
            } while (value > 0);
            output.Append(body);
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static UInt16 ReadBE16(StringView input, SizeType offset)
        {
            return static_cast<UInt16>(
                (static_cast<UInt16>(static_cast<unsigned char>(input[offset])) << 8) |
                static_cast<unsigned char>(input[offset + 1]));
        }

        static void AppendBE16(String& output, UInt16 value)
        {
            output.PushBack(static_cast<char>((value >> 8) & 0xFFu));
            output.PushBack(static_cast<char>(value & 0xFFu));
        }

        [[nodiscard]] static bool ReadString(StringView body, SizeType& offset,
                                             String& output, String* error)
        {
            if (offset + 2 > body.Length()) { return Fail(error, "truncated string"); }
            const UInt16 length = ReadBE16(body, offset);
            offset += 2;
            if (length > body.Length() - offset) { return Fail(error, "truncated string"); }
            output = String(body.SubView(offset, length));
            offset += length;
            return true;
        }

        static void AppendString(String& output, StringView text)
        {
            AppendBE16(output, static_cast<UInt16>(text.Length()));
            output.Append(String(text));
        }

        [[nodiscard]] static bool ParseBody(MqttPacket& packet, StringView body,
                                            String* error)
        {
            SizeType offset = 0;
            switch (packet.Type)
            {
            case MqttType::Connect:
            {
                String protocol;
                if (!ReadString(body, offset, protocol, error)) { return false; }
                if (protocol != String("MQTT")) { return Fail(error, "invalid protocol name"); }
                if (offset + 4 > body.Length()) { return Fail(error, "truncated CONNECT"); }
                packet.ProtocolLevel = static_cast<UInt8>(body[offset++]);
                packet.ConnectFlags = static_cast<UInt8>(body[offset++]);
                packet.KeepAlive = ReadBE16(body, offset);
                offset += 2;
                if (packet.ProtocolLevel != 4 || (packet.ConnectFlags & 0x01u) != 0)
                {
                    return Fail(error, "invalid protocol level or flags");
                }
                return ReadString(body, offset, packet.ClientId, error) &&
                       offset == body.Length();
            }
            case MqttType::ConnAck:
                if (body.Length() != 2) { return Fail(error, "invalid CONNACK length"); }
                packet.Flags = static_cast<UInt8>(body[0]);
                packet.ReturnCode = static_cast<UInt8>(body[1]);
                return true;
            case MqttType::Publish:
            {
                if (!ReadString(body, offset, packet.Topic, error)) { return false; }
                const UInt8 qos = static_cast<UInt8>((packet.Flags >> 1) & 0x03u);
                if (qos == 3) { return Fail(error, "invalid QoS"); }
                if (qos > 0)
                {
                    if (offset + 2 > body.Length()) { return Fail(error, "missing packet id"); }
                    packet.PacketId = ReadBE16(body, offset);
                    offset += 2;
                }
                packet.Payload = String(body.SubView(offset));
                return true;
            }
            case MqttType::PubAck:
            case MqttType::PubRec:
            case MqttType::PubRel:
            case MqttType::PubComp:
            case MqttType::UnsubAck:
                if (body.Length() != 2) { return Fail(error, "missing packet id"); }
                packet.PacketId = ReadBE16(body, 0);
                return true;
            case MqttType::Subscribe:
            case MqttType::Unsubscribe:
            {
                if (offset + 2 > body.Length()) { return Fail(error, "missing packet id"); }
                packet.PacketId = ReadBE16(body, offset);
                offset += 2;
                const SizeType bodyLength = body.Length();
                while (offset < bodyLength)
                {
                    MqttTopicFilter subscription;
                    if (!ReadString(body, offset, subscription.Filter, error)) { return false; }
                    if (packet.Type == MqttType::Subscribe)
                    {
                        if (offset >= body.Length()) { return Fail(error, "missing QoS"); }
                        subscription.RequestedQos = static_cast<UInt8>(body[offset++]);
                        if (subscription.RequestedQos > 2)
                        {
                            return Fail(error, "invalid QoS");
                        }
                    }
                    packet.Subscriptions.PushBack(std::move(subscription));
                }
                return packet.Subscriptions.Count() > 0;
            }
            case MqttType::SubAck:
                if (body.Length() < 3) { return Fail(error, "invalid SUBACK length"); }
                packet.PacketId = ReadBE16(body, 0);
                return true;
            case MqttType::PingReq:
            case MqttType::PingResp:
            case MqttType::Disconnect:
                return body.IsEmpty() ? true : Fail(error, "unexpected payload");
            default:
                return Fail(error, "unsupported packet type");
            }
        }

        [[nodiscard]] static bool WriteBody(const MqttPacket& packet, String& body)
        {
            switch (packet.Type)
            {
            case MqttType::Connect:
                AppendString(body, StringView("MQTT"));
                body.PushBack(static_cast<char>(packet.ProtocolLevel));
                body.PushBack(static_cast<char>(packet.ConnectFlags));
                AppendBE16(body, packet.KeepAlive);
                AppendString(body, StringView(packet.ClientId));
                return true;
            case MqttType::ConnAck:
                body.PushBack(static_cast<char>(packet.Flags));
                body.PushBack(static_cast<char>(packet.ReturnCode));
                return true;
            case MqttType::Publish:
            {
                const UInt8 qos = static_cast<UInt8>((packet.Flags >> 1) & 0x03u);
                if (qos > 2) { return false; }
                AppendString(body, StringView(packet.Topic));
                if (qos > 0) { AppendBE16(body, packet.PacketId); }
                body.Append(packet.Payload);
                return true;
            }
            case MqttType::PubAck:
            case MqttType::PubRec:
            case MqttType::PubRel:
            case MqttType::PubComp:
            case MqttType::UnsubAck:
                AppendBE16(body, packet.PacketId);
                return true;
            case MqttType::Subscribe:
            case MqttType::Unsubscribe:
                if (packet.Subscriptions.IsEmpty()) { return false; }
                AppendBE16(body, packet.PacketId);
                for (SizeType i = 0; i < packet.Subscriptions.Count(); ++i)
                {
                    AppendString(body, StringView(packet.Subscriptions[i].Filter));
                    if (packet.Type == MqttType::Subscribe)
                    {
                        body.PushBack(static_cast<char>(packet.Subscriptions[i].RequestedQos));
                    }
                }
                return true;
            case MqttType::SubAck:
                if (packet.Payload.IsEmpty()) { return false; }
                AppendBE16(body, packet.PacketId);
                body.Append(packet.Payload);
                return true;
            case MqttType::PingReq:
            case MqttType::PingResp:
            case MqttType::Disconnect:
                return true;
            default:
                return false;
            }
        }
    };
}  // namespace ASL::Formats
