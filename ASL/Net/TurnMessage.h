#pragma once

// ============================================================================
//  ASL/Net/TurnMessage.h
//  TURN（RFC 5766 / 8656）报文助手：分配、刷新、发送、通道绑定与 ChannelData
//
//  背景
//  --------------------------------------------------------------------------
//  TURN 复用 STUN 的 20 字节头与属性 TLV，新增了中继地址、生命周期、
//  CHANNEL-NUMBER、DATA 与 ChannelData 数据面封装。本模块在
//  Net/Stun.h 之上提供 TURN 常用消息的构造/解析，避免手写属性字节序。
//
//  报文
//  --------------------------------------------------------------------------
//  * Allocate Request：REQUESTED-TRANSPORT(0x0019) + LIFETIME(0x000D)；
//  * Refresh Request ：LIFETIME；
//  * Send Indication ：XOR-PEER-ADDRESS(0x0012) + DATA(0x0013)；
//  * ChannelBind     ：CHANNEL-NUMBER(0x000C) + XOR-PEER-ADDRESS；
//  * Data Indication ：XOR-PEER-ADDRESS + DATA；
//  * ChannelData     ：2 字节通道号 + 2 字节长度 + 载荷（UDP 补 0 到 4 字节）。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 通道号必须在 0x4000..0x7FFF（RFC 5766 §11）；
//  * REQUESTED-TRANSPORT 只接受 UDP(17) / TCP(6)；
//  * ChannelData 的 Decode 接受带/不带 4 字节填充两种长度；
//  * 本模块不校验 MESSAGE-INTEGRITY（由 STUN 层按密钥处理）；
//  * 所有解析失败返回 false，且输出对象保持为空/未修改。
// ============================================================================

#include "../Core/Types.h"
#include "Stun.h"

#include <array>
#include <cstddef>
#include <utility>
#include <vector>

namespace ASL::Net
{
    /// <summary>TURN 传输协议。</summary>
    enum class TurnTransport : UInt8
    {
        /// <summary>枚举值 <c>Udp</c>。</summary>
        Udp = 17,
        /// <summary>枚举值 <c>Tcp</c>。</summary>
        Tcp = 6
    };

    /// <summary>ChannelData 数据面报文。</summary>
    struct TurnChannelData final
    {
        /// <summary>通道号。</summary>
        UInt16 Channel = 0;
        /// <summary>载荷。</summary>
        std::vector<UInt8> Payload;
    };

    /// <summary>TURN 报文助手。</summary>
    class TurnCodec final
    {
    public:
        /// <summary>TURN 属性类型。</summary>
        static constexpr UInt16 ChannelNumberType = 0x000C;
        /// <summary>字段 <c>LifetimeType</c>：保存所属类型的状态。</summary>
        static constexpr UInt16 LifetimeType = 0x000D;
        /// <summary>字段 <c>XorPeerAddressType</c>：保存所属类型的状态。</summary>
        static constexpr UInt16 XorPeerAddressType = 0x0012;
        /// <summary>字段 <c>DataType</c>：保存所属类型的状态。</summary>
        static constexpr UInt16 DataType = 0x0013;
        /// <summary>字段 <c>XorRelayedAddressType</c>：保存所属类型的状态。</summary>
        static constexpr UInt16 XorRelayedAddressType = 0x0016;
        /// <summary>字段 <c>EvenPortType</c>：保存所属类型的状态。</summary>
        static constexpr UInt16 EvenPortType = 0x0018;
        /// <summary>字段 <c>RequestedTransportType</c>：保存所属类型的状态。</summary>
        static constexpr UInt16 RequestedTransportType = 0x0019;
        /// <summary>字段 <c>RequestedAddressFamilyType</c>：保存所属类型的状态。</summary>
        static constexpr UInt16 RequestedAddressFamilyType = 0x0017;

        /// <summary>构造 <c>TurnCodec</c>：按参数初始化实例。</summary>
        TurnCodec() = delete;

        /// <summary>通道号是否合法。</summary>
        [[nodiscard]] static bool IsValidChannel(UInt16 channel) noexcept
        {
            return channel >= 0x4000u && channel <= 0x7FFFu;
        }

        /// <summary>构造 REQUESTED-TRANSPORT 属性。</summary>
        [[nodiscard]] static StunAttribute BuildRequestedTransport(
            TurnTransport transport)
        {
            StunAttribute attribute;
            attribute.Type = RequestedTransportType;
            attribute.Value = {static_cast<UInt8>(transport), 0, 0, 0};
            return attribute;
        }

        /// <summary>解析 REQUESTED-TRANSPORT。</summary>
        [[nodiscard]] static bool ParseRequestedTransport(
            const StunAttribute& attribute,
            TurnTransport& transport) noexcept
        {
            if (attribute.Type != RequestedTransportType
                || attribute.Value.size() != 4)
            {
                return false;
            }
            const UInt8 protocol = attribute.Value[0];
            if (protocol != static_cast<UInt8>(TurnTransport::Udp)
                && protocol != static_cast<UInt8>(TurnTransport::Tcp))
            {
                return false;
            }
            if (attribute.Value[1] != 0 || attribute.Value[2] != 0
                || attribute.Value[3] != 0)
            {
                return false;
            }
            transport = static_cast<TurnTransport>(protocol);
            return true;
        }

        /// <summary>构造 LIFETIME 属性（秒）。</summary>
        [[nodiscard]] static StunAttribute BuildLifetime(UInt32 seconds)
        {
            StunAttribute attribute;
            attribute.Type = LifetimeType;
            attribute.Value = {
                static_cast<UInt8>((seconds >> 24) & 0xFF),
                static_cast<UInt8>((seconds >> 16) & 0xFF),
                static_cast<UInt8>((seconds >> 8) & 0xFF),
                static_cast<UInt8>(seconds & 0xFF)};
            return attribute;
        }

        /// <summary>解析 LIFETIME。</summary>
        [[nodiscard]] static bool ParseLifetime(const StunAttribute& attribute,
                                                UInt32& seconds) noexcept
        {
            if (attribute.Type != LifetimeType || attribute.Value.size() != 4)
            {
                return false;
            }
            seconds = (static_cast<UInt32>(attribute.Value[0]) << 24)
                      | (static_cast<UInt32>(attribute.Value[1]) << 16)
                      | (static_cast<UInt32>(attribute.Value[2]) << 8)
                      | static_cast<UInt32>(attribute.Value[3]);
            return true;
        }

        /// <summary>构造 CHANNEL-NUMBER 属性；通道号非法返回 false。</summary>
        [[nodiscard]] static bool BuildChannelNumber(UInt16 channel,
                                                     StunAttribute& attribute)
        {
            if (!IsValidChannel(channel))
            {
                return false;
            }
            attribute.Type = ChannelNumberType;
            attribute.Value = {static_cast<UInt8>((channel >> 8) & 0xFF),
                               static_cast<UInt8>(channel & 0xFF), 0, 0};
            return true;
        }

        /// <summary>解析 CHANNEL-NUMBER。</summary>
        [[nodiscard]] static bool ParseChannelNumber(
            const StunAttribute& attribute, UInt16& channel) noexcept
        {
            if (attribute.Type != ChannelNumberType
                || attribute.Value.size() != 4)
            {
                return false;
            }
            const UInt16 value = static_cast<UInt16>(
                (static_cast<UInt16>(attribute.Value[0]) << 8)
                | attribute.Value[1]);
            if (!IsValidChannel(value) || attribute.Value[2] != 0
                || attribute.Value[3] != 0)
            {
                return false;
            }
            channel = value;
            return true;
        }

        /// <summary>构造 EVEN-PORT 属性。</summary>
        [[nodiscard]] static StunAttribute BuildEvenPort(bool reserveNext)
        {
            StunAttribute attribute;
            attribute.Type = EvenPortType;
            attribute.Value = {static_cast<UInt8>(reserveNext ? 0x80 : 0x00)};
            return attribute;
        }

        /// <summary>构造 REQUESTED-ADDRESS-FAMILY 属性。</summary>
        [[nodiscard]] static StunAttribute BuildRequestedAddressFamily(bool ipv6)
        {
            StunAttribute attribute;
            attribute.Type = RequestedAddressFamilyType;
            attribute.Value = {static_cast<UInt8>(ipv6 ? 0x02 : 0x01), 0, 0, 0};
            return attribute;
        }

        /// <summary>构造 XOR-PEER-ADDRESS 属性。</summary>
        [[nodiscard]] static StunAttribute BuildXorPeerAddress(
            const UInt8* address, bool ipv6, UInt16 port,
            const std::array<UInt8, 12>& transactionId)
        {
            StunAttribute attribute;
            attribute.Type = XorPeerAddressType;
            attribute.Value = StunCodec::EncodeXorMappedAddress(
                address, ipv6, port, transactionId);
            return attribute;
        }

        /// <summary>解析 XOR-PEER-ADDRESS。</summary>
        [[nodiscard]] static bool ParseXorPeerAddress(
            const StunAttribute& attribute,
            const std::array<UInt8, 12>& transactionId, bool& ipv6,
            std::array<UInt8, 16>& address, UInt16& port) noexcept
        {
            if (attribute.Type != XorPeerAddressType)
            {
                return false;
            }
            return StunCodec::DecodeXorMappedAddress(attribute.Value,
                                                     transactionId, ipv6,
                                                     address, port);
        }

        /// <summary>构造 DATA 属性。</summary>
        [[nodiscard]] static StunAttribute BuildData(
            const std::vector<UInt8>& payload)
        {
            StunAttribute attribute;
            attribute.Type = DataType;
            attribute.Value = payload;
            return attribute;
        }

        /// <summary>构造 Allocate Request。</summary>
        [[nodiscard]] static StunMessage BuildAllocateRequest(
            const std::array<UInt8, 12>& transactionId, UInt32 lifetimeSeconds,
            TurnTransport transport = TurnTransport::Udp)
        {
            StunMessage message;
            message.Class = StunClass::Request;
            message.Method = StunMethod::Allocate;
            message.TransactionId = transactionId;
            message.Attributes.push_back(BuildRequestedTransport(transport));
            message.Attributes.push_back(BuildLifetime(lifetimeSeconds));
            return message;
        }

        /// <summary>构造 Refresh Request。</summary>
        [[nodiscard]] static StunMessage BuildRefreshRequest(
            const std::array<UInt8, 12>& transactionId, UInt32 lifetimeSeconds)
        {
            StunMessage message;
            message.Class = StunClass::Request;
            message.Method = StunMethod::Refresh;
            message.TransactionId = transactionId;
            message.Attributes.push_back(BuildLifetime(lifetimeSeconds));
            return message;
        }

        /// <summary>构造 Send Indication。</summary>
        [[nodiscard]] static StunMessage BuildSendIndication(
            const std::array<UInt8, 12>& transactionId, const UInt8* peerAddress,
            bool ipv6, UInt16 peerPort, const std::vector<UInt8>& payload)
        {
            StunMessage message;
            message.Class = StunClass::Indication;
            message.Method = StunMethod::Send;
            message.TransactionId = transactionId;
            message.Attributes.push_back(BuildXorPeerAddress(
                peerAddress, ipv6, peerPort, transactionId));
            message.Attributes.push_back(BuildData(payload));
            return message;
        }

        /// <summary>构造 ChannelBind Request。</summary>
        [[nodiscard]] static bool BuildChannelBindRequest(
            const std::array<UInt8, 12>& transactionId, UInt16 channel,
            const UInt8* peerAddress, bool ipv6, UInt16 peerPort,
            StunMessage& message)
        {
            message = StunMessage{};
            StunAttribute channelAttribute;
            if (!BuildChannelNumber(channel, channelAttribute))
            {
                return false;
            }
            message.Class = StunClass::Request;
            message.Method = StunMethod::ChannelBind;
            message.TransactionId = transactionId;
            message.Attributes.push_back(std::move(channelAttribute));
            message.Attributes.push_back(BuildXorPeerAddress(
                peerAddress, ipv6, peerPort, transactionId));
            return true;
        }

        /// <summary>解析 Data Indication。</summary>
        [[nodiscard]] static bool ParseDataIndication(
            const StunMessage& message,
            const std::array<UInt8, 12>& transactionId, bool& ipv6,
            std::array<UInt8, 16>& peer, UInt16& port,
            std::vector<UInt8>& payload) noexcept
        {
            if (message.Method != StunMethod::Data
                || message.Class != StunClass::Indication)
            {
                return false;
            }
            const StunAttribute* peerAttribute =
                message.Find(XorPeerAddressType);
            const StunAttribute* dataAttribute = message.Find(DataType);
            if (peerAttribute == nullptr || dataAttribute == nullptr)
            {
                return false;
            }
            if (!StunCodec::DecodeXorMappedAddress(peerAttribute->Value,
                                                   transactionId, ipv6, peer,
                                                   port))
            {
                return false;
            }
            payload = dataAttribute->Value;
            return true;
        }

        /// <summary>构造 ChannelData（带 4 字节对齐填充）。</summary>
        [[nodiscard]] static std::vector<UInt8> EncodeChannelData(UInt16 channel,
                                                                  const std::vector<UInt8>& payload)
        {
            std::vector<UInt8> bytes;
            if (!IsValidChannel(channel) || payload.size() > 0xFFFFu)
            {
                return bytes;
            }
            bytes.reserve(4 + payload.size() + 3);
            bytes.push_back(static_cast<UInt8>((channel >> 8) & 0xFF));
            bytes.push_back(static_cast<UInt8>(channel & 0xFF));
            bytes.push_back(static_cast<UInt8>((payload.size() >> 8) & 0xFF));
            bytes.push_back(static_cast<UInt8>(payload.size() & 0xFF));
            bytes.insert(bytes.end(), payload.begin(), payload.end());
            while (bytes.size() % 4 != 0)
            {
                bytes.push_back(0);
            }
            return bytes;
        }

        /// <summary>解析 ChannelData（接受带/不带填充）。</summary>
        [[nodiscard]] static bool DecodeChannelData(const UInt8* data,
                                                    SizeType size,
                                                    TurnChannelData& message,
                                                    SizeType& consumed) noexcept
        {
            message = TurnChannelData{};
            consumed = 0;
            if (data == nullptr || size < 4)
            {
                return false;
            }
            const UInt16 channel = static_cast<UInt16>(
                (static_cast<UInt16>(data[0]) << 8) | data[1]);
            const SizeType length = static_cast<SizeType>(
                (static_cast<UInt16>(data[2]) << 8) | data[3]);
            if (!IsValidChannel(channel) || size < 4 + length)
            {
                return false;
            }
            const SizeType aligned = (4 + length + 3) & ~static_cast<SizeType>(3);
            if (size != 4 + length && size != aligned)
            {
                return false;
            }
            message.Channel = channel;
            message.Payload.assign(data + 4, data + 4 + length);
            consumed = size;
            return true;
        }
    };
}  // namespace ASL::Net
