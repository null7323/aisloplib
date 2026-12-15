#pragma once

// ============================================================================
//  ASL/Net/Mqtt/MqttCodec.h
//  MQTT 3.1.1（MQTT v3.1.1，OASIS Standard）报文编解码
//
//    * MqttPacketType   —— 14 种控制报文类型
//    * MqttConnectOptions —— CONNECT 参数
//    * MqttSubscription   —— SUBSCRIBE 里的主题过滤 + 最高 QoS
//    * MqttPacketView     —— 解码结果（字符串/载荷以视图返回，**不拥有内存**，
//                            调用方必须保证输入缓冲在读取期间有效）
//    * MqttCodec          —— 各报文 Encode + 统一 TryDecode
//
//  只做字节层（QoS 0/1/2 的报文、长度前缀、剩余长度 varint）；
//  网络收发、重传与状态机由上层（Socket / Channel）组合。
//  最大剩余长度 268435455（4 字节 varint），与规范一致。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../String.h"

#include <cstring>
#include <utility>

namespace ASL::Net::Mqtt
{
    /// <summary>MQTT 控制报文类型（固定头高 4 位）。</summary>
    enum class MqttPacketType : UInt8
    {
        /// <summary>Reserved。</summary>
        Reserved = 0,
        /// <summary>连接请求。</summary>
        Connect = 1,
        /// <summary>连接确认。</summary>
        ConnAck = 2,
        /// <summary>发布。</summary>
        Publish = 3,
        /// <summary>发布确认（QoS 1）。</summary>
        PubAck = 4,
        /// <summary>发布收到（QoS 2）。</summary>
        PubRec = 5,
        /// <summary>发布释放（QoS 2，固定头标志必须是 0x02）。</summary>
        PubRel = 6,
        /// <summary>发布完成（QoS 2）。</summary>
        PubComp = 7,
        /// <summary>订阅请求（固定头标志必须是 0x02）。</summary>
        Subscribe = 8,
        /// <summary>订阅确认。</summary>
        SubAck = 9,
        /// <summary>取消订阅（固定头标志必须是 0x02）。</summary>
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

    /// <summary>SUBACK / 主题授权结果码。</summary>
    enum class MqttSubscribeCode : UInt8
    {
        /// <summary>QoS 0。</summary>
        SuccessQos0 = 0,
        /// <summary>QoS 1。</summary>
        SuccessQos1 = 1,
        /// <summary>QoS 2。</summary>
        SuccessQos2 = 2,
        /// <summary>失败。</summary>
        Failure = 0x80
    };

    /// <summary>CONNACK 返回码。</summary>
    enum class MqttConnectCode : UInt8
    {
        /// <summary>接受。</summary>
        Accepted = 0,
        /// <summary>协议版本不可接受。</summary>
        UnacceptableProtocol = 1,
        /// <summary>标识符被拒绝。</summary>
        IdentifierRejected = 2,
        /// <summary>服务端不可用。</summary>
        ServerUnavailable = 3,
        /// <summary>用户名或密码错误。</summary>
        BadCredentials = 4,
        /// <summary>未授权。</summary>
        NotAuthorized = 5
    };

    /// <summary>CONNECT 参数。</summary>
    struct MqttConnectOptions
    {
        /// <summary>客户端标识（1..23 字符推荐；空串表示请求服务端分配）。</summary>
        String ClientId;
        /// <summary>用户名（空串不发送）。</summary>
        String UserName;
        /// <summary>口令（空串不发送）。</summary>
        String Password;
        /// <summary>心跳间隔（秒，0 表示不要求）。</summary>
        UInt16 KeepAliveSeconds = 60;
        /// <summary>是否清空会话。</summary>
        bool CleanSession = true;
        /// <summary>遗嘱主题（空串表示不带遗嘱）。</summary>
        String WillTopic;
        /// <summary>遗嘱消息。</summary>
        String WillMessage;
        /// <summary>遗嘱 QoS（0..2）。</summary>
        UInt8 WillQos = 0;
        /// <summary>遗嘱保留标志。</summary>
        bool WillRetain = false;
    };

    /// <summary>一条订阅（主题过滤 + 最高 QoS）。</summary>
    struct MqttSubscription
    {
        /// <summary>主题过滤（可含 + / # 通配符）。</summary>
        String TopicFilter;
        /// <summary>请求的最高 QoS（0..2）。</summary>
        UInt8 MaximumQos = 0;
    };

    /// <summary>解码结果视图（内存由输入缓冲持有）。</summary>
    struct MqttPacketView
    {
        /// <summary>报文类型。</summary>
        MqttPacketType Type = MqttPacketType::Reserved;
        /// <summary>固定头标志位。</summary>
        UInt8 Flags = 0;
        /// <summary>报文标识符（QoS>0 的 PUBLISH 与全部 ACK / 订阅类报文）。</summary>
        UInt16 PacketId = 0;
        /// <summary>CONNACK：会话存在标志。</summary>
        bool SessionPresent = false;
        /// <summary>CONNACK：返回码。</summary>
        UInt8 ConnectCode = 0;
        /// <summary>PUBLISH / CONNECT 遗嘱：主题。</summary>
        StringView Topic;
        /// <summary>PUBLISH：载荷。</summary>
        StringView Payload;
        /// <summary>PUBLISH：QoS。</summary>
        UInt8 Qos = 0;
        /// <summary>PUBLISH：保留标志。</summary>
        bool Retain = false;
        /// <summary>PUBLISH：重复标志。</summary>
        bool Dup = false;
        /// <summary>CONNECT 解出：客户端标识。</summary>
        StringView ClientId;
        /// <summary>CONNECT 解出：用户名。</summary>
        StringView UserName;
        /// <summary>CONNECT 解出：口令。</summary>
        StringView Password;
        /// <summary>CONNECT 解出：心跳间隔。</summary>
        UInt16 KeepAliveSeconds = 0;
        /// <summary>CONNECT 解出：清空会话。</summary>
        bool CleanSession = false;
        /// <summary>CONNECT 解出：遗嘱主题。</summary>
        StringView WillTopic;
        /// <summary>CONNECT 解出：遗嘱消息。</summary>
        StringView WillMessage;
        /// <summary>CONNECT 解出：遗嘱 QoS。</summary>
        UInt8 WillQos = 0;
        /// <summary>CONNECT 解出：遗嘱保留。</summary>
        bool WillRetain = false;
        /// <summary>SUBSCRIBE 解出：订阅列表。</summary>
        Collections::List<MqttSubscription> Subscriptions;
        /// <summary>SUBACK 解出：每个过滤器的结果码。</summary>
        Collections::List<UInt8> AckCodes;
        /// <summary>UNSUBSCRIBE 解出：过滤器列表。</summary>
        Collections::List<StringView> UnsubscribeFilters;
    };

    // ========================================================================
    //  MqttCodec —— 编码与解码
    // ========================================================================
    /// <summary>类型 <c>MqttCodec</c>：职责与用法见下列公开成员。</summary>
    class MqttCodec final
    {
    public:
        /// <summary>剩余长度 varint 的最大字节数（规范上限）。</summary>
        static constexpr SizeType MaxRemainingLengthBytes = 4;
        /// <summary>规范允许的最大剩余长度。</summary>
        static constexpr UInt32 MaxRemainingLength = 268435455u;

        /// <summary>构造 <c>MqttCodec</c>：按参数初始化实例。</summary>
        MqttCodec() = delete;

        // ---- 编码 ----------------------------------------------------------

        /// <summary>编码 CONNECT。</summary>
        /// <param name="options">连接参数。</param>
        /// <returns>报文字节。</returns>
        [[nodiscard]] static Collections::List<Byte> EncodeConnect(const MqttConnectOptions& options)
        {
            Collections::List<Byte> body;
            // 协议名 "MQTT" + level 4
            WriteMqttString(body, "MQTT");
            body.PushBack(0x04u);
            // 连接标志
            UInt8 flags = 0;
            if (options.CleanSession)
            {
                flags = static_cast<UInt8>(flags | 0x02u);
            }
            if (!options.WillTopic.IsEmpty())
            {
                flags = static_cast<UInt8>(flags | 0x04u);
                flags = static_cast<UInt8>(flags | ((options.WillQos & 0x03u) << 3));
                if (options.WillRetain)
                {
                    flags = static_cast<UInt8>(flags | 0x20u);
                }
            }
            if (!options.Password.IsEmpty())
            {
                flags = static_cast<UInt8>(flags | 0x40u);
            }
            if (!options.UserName.IsEmpty())
            {
                flags = static_cast<UInt8>(flags | 0x80u);
            }
            body.PushBack(flags);
            body.PushBack(static_cast<Byte>((options.KeepAliveSeconds >> 8) & 0xFFu));
            body.PushBack(static_cast<Byte>(options.KeepAliveSeconds & 0xFFu));
            // 载荷：ClientId [WillTopic WillMessage] [UserName] [Password]
            WriteMqttString(body, options.ClientId);
            if (!options.WillTopic.IsEmpty())
            {
                WriteMqttString(body, options.WillTopic);
                WriteMqttString(body, options.WillMessage);
            }
            if (!options.UserName.IsEmpty())
            {
                WriteMqttString(body, options.UserName);
            }
            if (!options.Password.IsEmpty())
            {
                WriteMqttString(body, options.Password);
            }
            Collections::List<Byte> packet;
            WriteFixedHeader(packet, MqttPacketType::Connect, 0u,
                             static_cast<UInt32>(body.Count()));
            AppendAll(packet, body);
            return packet;
        }

        /// <summary>编码 PUBLISH。</summary>
        /// <param name="topic">主题名。</param>
        /// <param name="payload">载荷（UTF-8 文本或任意字节）。</param>
        /// <param name="qos">QoS（0..2；2 时固定头标志为 0x04）。</param>
        /// <param name="retain">保留标志。</param>
        /// <param name="dup">重复标志（QoS>0 才有意义）。</param>
        /// <param name="packetId">报文标识符（QoS>0 必须非 0）。</param>
        /// <returns>报文字节。</returns>
        [[nodiscard]] static Collections::List<Byte> EncodePublish(const StringView& topic,
                                                                   const StringView& payload,
                                                                   UInt8 qos = 0,
                                                                   bool retain = false,
                                                                   bool dup = false,
                                                                   UInt16 packetId = 0)
        {
            Collections::List<Byte> body;
            WriteMqttString(body, topic);
            if (qos > 0)
            {
                body.PushBack(static_cast<Byte>((packetId >> 8) & 0xFFu));
                body.PushBack(static_cast<Byte>(packetId & 0xFFu));
            }
            for (SizeType index = 0; index < payload.Length(); ++index)
            {
                body.PushBack(static_cast<Byte>(payload[index]));
            }
            UInt8 flags = static_cast<UInt8>((qos & 0x03u) << 1);
            if (retain)
            {
                flags = static_cast<UInt8>(flags | 0x01u);
            }
            if (dup)
            {
                flags = static_cast<UInt8>(flags | 0x08u);
            }
            Collections::List<Byte> packet;
            WriteFixedHeader(packet, MqttPacketType::Publish, flags,
                             static_cast<UInt32>(body.Count()));
            AppendAll(packet, body);
            return packet;
        }

        /// <summary>编码 SUBSCRIBE（固定头标志固定 0x02）。</summary>
        /// <param name="packetId">报文标识符（必须非 0）。</param>
        /// <param name="subscriptions">订阅列表（至少一条）。</param>
        /// <returns>报文字节。</returns>
        [[nodiscard]] static Collections::List<Byte> EncodeSubscribe(
            UInt16 packetId, const Collections::List<MqttSubscription>& subscriptions)
        {
            Collections::List<Byte> body;
            body.PushBack(static_cast<Byte>((packetId >> 8) & 0xFFu));
            body.PushBack(static_cast<Byte>(packetId & 0xFFu));
            for (SizeType index = 0; index < subscriptions.Count(); ++index)
            {
                WriteMqttString(body, subscriptions[index].TopicFilter);
                body.PushBack(static_cast<Byte>(subscriptions[index].MaximumQos & 0x03u));
            }
            Collections::List<Byte> packet;
            WriteFixedHeader(packet, MqttPacketType::Subscribe, 0x02u,
                             static_cast<UInt32>(body.Count()));
            AppendAll(packet, body);
            return packet;
        }

        /// <summary>编码 UNSUBSCRIBE（固定头标志固定 0x02）。</summary>
        /// <param name="packetId">报文标识符。</param>
        /// <param name="filters">主题过滤列表。</param>
        /// <returns>报文字节。</returns>
        [[nodiscard]] static Collections::List<Byte> EncodeUnsubscribe(
            UInt16 packetId, const Collections::List<String>& filters)
        {
            Collections::List<Byte> body;
            body.PushBack(static_cast<Byte>((packetId >> 8) & 0xFFu));
            body.PushBack(static_cast<Byte>(packetId & 0xFFu));
            for (SizeType index = 0; index < filters.Count(); ++index)
            {
                WriteMqttString(body, filters[index]);
            }
            Collections::List<Byte> packet;
            WriteFixedHeader(packet, MqttPacketType::Unsubscribe, 0x02u,
                             static_cast<UInt32>(body.Count()));
            AppendAll(packet, body);
            return packet;
        }

        /// <summary>编码 PUBACK / PUBREC / PUBCOMP（空标志）。</summary>
        /// <param name="type">报文类型。</param>
        /// <param name="packetId">报文标识符。</param>
        /// <returns>报文字节。</returns>
        [[nodiscard]] static Collections::List<Byte> EncodeAck(MqttPacketType type, UInt16 packetId)
        {
            Collections::List<Byte> packet;
            packet.PushBack(static_cast<Byte>((static_cast<UInt8>(type) << 4) | 0x00u));
            packet.PushBack(0x02u);
            packet.PushBack(static_cast<Byte>((packetId >> 8) & 0xFFu));
            packet.PushBack(static_cast<Byte>(packetId & 0xFFu));
            return packet;
        }

        /// <summary>编码 PUBREL（固定头标志固定 0x02）。</summary>
        /// <param name="packetId">报文标识符。</param>
        /// <returns>报文字节。</returns>
        [[nodiscard]] static Collections::List<Byte> EncodePubRel(UInt16 packetId)
        {
            Collections::List<Byte> packet;
            packet.PushBack(static_cast<Byte>((static_cast<UInt8>(MqttPacketType::PubRel) << 4) | 0x02u));
            packet.PushBack(0x02u);
            packet.PushBack(static_cast<Byte>((packetId >> 8) & 0xFFu));
            packet.PushBack(static_cast<Byte>(packetId & 0xFFu));
            return packet;
        }

        /// <summary>编码 SUBACK。</summary>
        /// <param name="packetId">报文标识符。</param>
        /// <param name="codes">与过滤器一一对应的结果码。</param>
        /// <returns>报文字节。</returns>
        [[nodiscard]] static Collections::List<Byte> EncodeSubAck(
            UInt16 packetId, const Collections::List<UInt8>& codes)
        {
            Collections::List<Byte> body;
            body.PushBack(static_cast<Byte>((packetId >> 8) & 0xFFu));
            body.PushBack(static_cast<Byte>(packetId & 0xFFu));
            for (SizeType index = 0; index < codes.Count(); ++index)
            {
                body.PushBack(codes[index]);
            }
            Collections::List<Byte> packet;
            WriteFixedHeader(packet, MqttPacketType::SubAck, 0u,
                             static_cast<UInt32>(body.Count()));
            AppendAll(packet, body);
            return packet;
        }

        /// <summary>编码 UNSUBACK。</summary>
        /// <param name="packetId">报文标识符。</param>
        /// <returns>报文字节。</returns>
        [[nodiscard]] static Collections::List<Byte> EncodeUnsubAck(UInt16 packetId)
        {
            return EncodeAck(MqttPacketType::UnsubAck, packetId);
        }

        /// <summary>编码 PINGREQ。</summary>
        /// <returns>报文字节（C0 00）。</returns>
        [[nodiscard]] static Collections::List<Byte> EncodePingReq()
        {
            Collections::List<Byte> packet;
            packet.PushBack(static_cast<Byte>(static_cast<UInt8>(MqttPacketType::PingReq) << 4));
            packet.PushBack(0x00u);
            return packet;
        }

        /// <summary>编码 PINGRESP。</summary>
        /// <returns>报文字节（D0 00）。</returns>
        [[nodiscard]] static Collections::List<Byte> EncodePingResp()
        {
            Collections::List<Byte> packet;
            packet.PushBack(static_cast<Byte>(static_cast<UInt8>(MqttPacketType::PingResp) << 4));
            packet.PushBack(0x00u);
            return packet;
        }

        /// <summary>编码 DISCONNECT。</summary>
        /// <returns>报文字节（E0 00）。</returns>
        [[nodiscard]] static Collections::List<Byte> EncodeDisconnect()
        {
            Collections::List<Byte> packet;
            packet.PushBack(static_cast<Byte>(static_cast<UInt8>(MqttPacketType::Disconnect) << 4));
            packet.PushBack(0x00u);
            return packet;
        }

        // ---- 解码 ----------------------------------------------------------

        /// <summary>读固定头：类型 / 标志 / 剩余长度 / 头部大小。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">数据字节数。</param>
        /// <param name="type">输出报文类型。</param>
        /// <param name="flags">输出标志位。</param>
        /// <param name="remainingLength">输出剩余长度。</param>
        /// <param name="headerSize">输出固定头字节数（2..5）。</param>
        /// <returns>头部是否完整合法。</returns>
        [[nodiscard]] static bool TryReadFixedHeader(const Byte* data, SizeType length,
                                                     MqttPacketType& type, UInt8& flags,
                                                     UInt32& remainingLength,
                                                     SizeType& headerSize)
        {
            if (length < 2)
            {
                return false;
            }
            const UInt8 first = data[0];
            type = static_cast<MqttPacketType>(first >> 4);
            flags = static_cast<UInt8>(first & 0x0Fu);
            UInt32 value = 0;
            UInt32 multiplier = 1;
            SizeType index = 1;
            while (index < length && index <= MaxRemainingLengthBytes)
            {
                const Byte current = data[index++];
                value += static_cast<UInt32>(current & 0x7Fu) * multiplier;
                if ((current & 0x80u) == 0u)
                {
                    remainingLength = value;
                    headerSize = index;
                    return true;
                }
                multiplier *= 128u;
            }
            return false;   // 剩余长度字段不完整 / 超过 4 字节
        }

        /// <summary>解码一个完整报文（数据必须恰好包含一个报文）。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">数据字节数。</param>
        /// <param name="output">输出视图（字符串与载荷指向输入缓冲）。</param>
        /// <returns>格式非法 / 固定头标志不符时 false。</returns>
        [[nodiscard]] static bool TryDecode(const Byte* data, SizeType length, MqttPacketView& output)
        {
            MqttPacketType type = MqttPacketType::Reserved;
            UInt8 flags = 0;
            UInt32 remainingLength = 0;
            SizeType headerSize = 0;
            if (!TryReadFixedHeader(data, length, type, flags, remainingLength, headerSize))
            {
                return false;
            }
            if (static_cast<SizeType>(remainingLength) > length - headerSize)
            {
                return false;
            }
            const SizeType end = headerSize + remainingLength;
            SizeType position = headerSize;
            output = MqttPacketView();
            output.Type = type;
            output.Flags = flags;

            // 固定头标志校验（规范 2.3.1.1）
            if (type == MqttPacketType::PubRel || type == MqttPacketType::Subscribe ||
                type == MqttPacketType::Unsubscribe)
            {
                if (flags != 0x02u)
                {
                    return false;
                }
            }
            else if (type != MqttPacketType::Publish)
            {
                if (flags != 0x00u)
                {
                    return false;
                }
            }

            switch (type)
            {
            case MqttPacketType::Connect:
                return DecodeConnect(data, end, position, output);
            case MqttPacketType::ConnAck:
            {
                if (end - position < 2)
                {
                    return false;
                }
                output.SessionPresent = (data[position] & 0x01u) != 0u;
                output.ConnectCode = data[position + 1];
                position += 2;
                return position == end;
            }
            case MqttPacketType::Publish:
                return DecodePublish(data, end, position, flags, output);
            case MqttPacketType::PubAck:
            case MqttPacketType::PubRec:
            case MqttPacketType::PubRel:
            case MqttPacketType::PubComp:
            case MqttPacketType::UnsubAck:
                return TryReadPacketId(data, end, position, output.PacketId) && position == end;
            case MqttPacketType::Subscribe:
            {
                if (!TryReadPacketId(data, end, position, output.PacketId))
                {
                    return false;
                }
                while (position < end)
                {
                    MqttSubscription subscription;
                    StringView filter;
                    if (!TryReadMqttStringView(data, end, position, filter))
                    {
                        return false;
                    }
                    if (position >= end)
                    {
                        return false;
                    }
                    subscription.TopicFilter = String(filter);
                    subscription.MaximumQos = static_cast<UInt8>(data[position] & 0x03u);
                    ++position;
                    output.Subscriptions.PushBack(std::move(subscription));
                }
                return !output.Subscriptions.IsEmpty();
            }
            case MqttPacketType::SubAck:
            {
                if (!TryReadPacketId(data, end, position, output.PacketId))
                {
                    return false;
                }
                while (position < end)
                {
                    output.AckCodes.PushBack(data[position++]);
                }
                return !output.AckCodes.IsEmpty();
            }
            case MqttPacketType::Unsubscribe:
            {
                if (!TryReadPacketId(data, end, position, output.PacketId))
                {
                    return false;
                }
                while (position < end)
                {
                    StringView filter;
                    if (!TryReadMqttStringView(data, end, position, filter))
                    {
                        return false;
                    }
                    output.UnsubscribeFilters.PushBack(filter);
                }
                return !output.UnsubscribeFilters.IsEmpty();
            }
            case MqttPacketType::PingReq:
            case MqttPacketType::PingResp:
            case MqttPacketType::Disconnect:
                return position == end;
            default:
                return false;
            }
        }

    private:
        /// <summary>写固定头（类型 + 标志 + 剩余长度 varint）。</summary>
        /// <param name="packet">输出缓冲。</param>
        /// <param name="type">报文类型。</param>
        /// <param name="flags">标志位。</param>
        /// <param name="remainingLength">剩余长度。</param>
        static void WriteFixedHeader(Collections::List<Byte>& packet, MqttPacketType type,
                                     UInt8 flags, UInt32 remainingLength)
        {
            packet.PushBack(static_cast<Byte>((static_cast<UInt8>(type) << 4) | (flags & 0x0Fu)));
            UInt32 value = remainingLength;
            while (true)
            {
                Byte current = static_cast<Byte>(value % 128u);
                value /= 128u;
                if (value != 0u)
                {
                    current = static_cast<Byte>(current | 0x80u);
                }
                packet.PushBack(current);
                if (value == 0u)
                {
                    break;
                }
            }
        }

        /// <summary>写 MQTT 字符串（2 字节大端长度 + UTF-8）。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="text">文本。</param>
        static void WriteMqttString(Collections::List<Byte>& output, const StringView& text)
        {
            const UInt16 textLength = static_cast<UInt16>(text.Length());
            output.PushBack(static_cast<Byte>((textLength >> 8) & 0xFFu));
            output.PushBack(static_cast<Byte>(textLength & 0xFFu));
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                output.PushBack(static_cast<Byte>(text[index]));
            }
        }

        /// <summary>把缓冲追加到输出。</summary>
        /// <param name="target">目标。</param>
        /// <param name="source">来源。</param>
        static void AppendAll(Collections::List<Byte>& target, const Collections::List<Byte>& source)
        {
            for (SizeType index = 0; index < source.Count(); ++index)
            {
                target.PushBack(source[index]);
            }
        }

        /// <summary>读 2 字节大端报文标识符。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="end">本报文结束偏移。</param>
        /// <param name="position">读写位置。</param>
        /// <param name="packetId">输出标识符。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool TryReadPacketId(const Byte* data, SizeType end,
                                                  SizeType& position, UInt16& packetId)
        {
            if (position + 2 > end)
            {
                return false;
            }
            packetId = static_cast<UInt16>((static_cast<UInt16>(data[position]) << 8) |
                                           static_cast<UInt16>(data[position + 1]));
            position += 2;
            return true;
        }

        /// <summary>读 MQTT 字符串视图（零拷贝）。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="end">本报文结束偏移。</param>
        /// <param name="position">读写位置。</param>
        /// <param name="text">输出视图。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool TryReadMqttStringView(const Byte* data, SizeType end,
                                                        SizeType& position, StringView& text)
        {
            if (position + 2 > end)
            {
                return false;
            }
            const UInt16 textLength = static_cast<UInt16>((static_cast<UInt16>(data[position]) << 8) |
                                                          static_cast<UInt16>(data[position + 1]));
            position += 2;
            if (position + textLength > end)
            {
                return false;
            }
            text = StringView(reinterpret_cast<const char*>(data + position), textLength);
            position += textLength;
            return true;
        }

        /// <summary>解码 CONNECT 载荷。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="end">报文结束偏移。</param>
        /// <param name="position">读写位置（进入时指向可变头开始）。</param>
        /// <param name="output">输出视图。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool DecodeConnect(const Byte* data, SizeType end,
                                                SizeType& position, MqttPacketView& output)
        {
            // 协议名 "MQTT" + level 4
            StringView protocolName;
            if (!TryReadMqttStringView(data, end, position, protocolName) ||
                protocolName != "MQTT" || position >= end || data[position] != 0x04u)
            {
                return false;
            }
            ++position;
            if (position >= end)
            {
                return false;
            }
            const UInt8 connectFlags = data[position++];
            output.CleanSession = (connectFlags & 0x02u) != 0u;
            output.WillQos = static_cast<UInt8>((connectFlags >> 3) & 0x03u);
            output.WillRetain = (connectFlags & 0x20u) != 0u;
            const bool hasWill = (connectFlags & 0x04u) != 0u;
            const bool hasPassword = (connectFlags & 0x40u) != 0u;
            const bool hasUserName = (connectFlags & 0x80u) != 0u;
            // 遗志标志与 QoS 一致性（规范 3.1.2.11）
            if (!hasWill && ((connectFlags & 0x18u) != 0u || output.WillRetain))
            {
                return false;
            }
            if (position + 2 > end)
            {
                return false;
            }
            output.KeepAliveSeconds = static_cast<UInt16>((static_cast<UInt16>(data[position]) << 8) |
                                                          static_cast<UInt16>(data[position + 1]));
            position += 2;
            // 载荷
            if (!TryReadMqttStringView(data, end, position, output.ClientId))
            {
                return false;
            }
            if (hasWill)
            {
                if (!TryReadMqttStringView(data, end, position, output.WillTopic))
                {
                    return false;
                }
                if (!TryReadMqttStringView(data, end, position, output.WillMessage))
                {
                    return false;
                }
            }
            if (hasUserName && !TryReadMqttStringView(data, end, position, output.UserName))
            {
                return false;
            }
            if (hasPassword && !TryReadMqttStringView(data, end, position, output.Password))
            {
                return false;
            }
            return position == end;
        }

        /// <summary>解码 PUBLISH。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="end">报文结束偏移。</param>
        /// <param name="position">读写位置。</param>
        /// <param name="flags">固定头标志。</param>
        /// <param name="output">输出视图。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool DecodePublish(const Byte* data, SizeType end,
                                                SizeType& position, UInt8 flags,
                                                MqttPacketView& output)
        {
            output.Dup = (flags & 0x08u) != 0u;
            output.Qos = static_cast<UInt8>((flags >> 1) & 0x03u);
            output.Retain = (flags & 0x01u) != 0u;
            if (output.Qos == 3u)
            {
                return false;   // QoS 3 非法
            }
            if (!TryReadMqttStringView(data, end, position, output.Topic))
            {
                return false;
            }
            if (output.Qos > 0u)
            {
                if (!TryReadPacketId(data, end, position, output.PacketId))
                {
                    return false;
                }
            }
            output.Payload = StringView(reinterpret_cast<const char*>(data + position),
                                        end - position);
            return true;
        }
    };
}  // namespace ASL::Net::Mqtt
