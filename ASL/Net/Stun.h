#pragma once

// ============================================================================
//  ASL/Net/Stun.h
//  STUN（RFC 5389）消息编解码：头部、属性 TLV、XOR-MAPPED-ADDRESS
//
//  背景
//  --------------------------------------------------------------------------
//  NAT 穿透（ICE/TURN）的第一步是 STUN Binding 请求：客户端向服务器发一个
//  20 字节头 + 属性的消息，服务器回 XOR-MAPPED-ADDRESS 告知观察到的公网
//  地址。报文的坑集中在：类型字段的 method/class 位交错、长度必须是 4 的
//  倍数、属性值的 4 字节填充，以及 XOR 地址要与 magic cookie + transaction
//  id 逐字节异或。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 头部 20 字节：type(2) length(2) cookie(4) transaction(12)，均大端；
//  * length 只统计属性区（含填充），且必须是 4 的倍数；
//  * cookie 必须等于 0x2112A442，否则 Decode 失败；
//  * Decode 要求字节数恰好等于 20 + length；属性截断/越界返回 false；
//  * 属性值按原始字节保存，不校验 MESSAGE-INTEGRITY / FINGERPRINT
//    （本模块不持有密钥，完整性由上层负责）；
//  * XOR-MAPPED-ADDRESS 支持 IPv4/IPv6，端口与大端编码一致。
//
//  复杂度
//  --------------------------------------------------------------------------
//  编解码均为 O(属性总字节数)，不分配超出结果所需的额外容器。
// ============================================================================

#include "../Core/Types.h"

#include <array>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Net
{
    /// <summary>STUN 消息类别。</summary>
    enum class StunClass : UInt8
    {
        /// <summary>枚举值 <c>Request</c>。</summary>
        Request = 0,
        /// <summary>枚举值 <c>Indication</c>。</summary>
        Indication = 1,
        /// <summary>枚举值 <c>SuccessResponse</c>。</summary>
        SuccessResponse = 2,
        /// <summary>枚举值 <c>ErrorResponse</c>。</summary>
        ErrorResponse = 3
    };

    /// <summary>STUN 方法（常用子集）。</summary>
    enum class StunMethod : UInt16
    {
        /// <summary>枚举值 <c>Binding</c>。</summary>
        Binding = 0x001,
        /// <summary>枚举值 <c>Allocate</c>。</summary>
        Allocate = 0x003,
        /// <summary>枚举值 <c>Refresh</c>。</summary>
        Refresh = 0x004,
        /// <summary>枚举值 <c>Send</c>。</summary>
        Send = 0x006,
        /// <summary>枚举值 <c>Data</c>。</summary>
        Data = 0x007,
        /// <summary>枚举值 <c>CreatePermission</c>。</summary>
        CreatePermission = 0x008,
        /// <summary>枚举值 <c>ChannelBind</c>。</summary>
        ChannelBind = 0x009
    };

    /// <summary>常用属性类型。</summary>
    enum class StunAttributeType : UInt16
    {
        /// <summary>枚举值 <c>MappedAddress</c>。</summary>
        MappedAddress = 0x0001,
        /// <summary>枚举值 <c>Username</c>。</summary>
        Username = 0x0006,
        /// <summary>枚举值 <c>MessageIntegrity</c>。</summary>
        MessageIntegrity = 0x0008,
        /// <summary>枚举值 <c>ErrorCode</c>。</summary>
        ErrorCode = 0x0009,
        /// <summary>枚举值 <c>UnknownAttributes</c>。</summary>
        UnknownAttributes = 0x000A,
        /// <summary>枚举值 <c>Realm</c>。</summary>
        Realm = 0x0014,
        /// <summary>枚举值 <c>Nonce</c>。</summary>
        Nonce = 0x0015,
        /// <summary>枚举值 <c>XorMappedAddress</c>。</summary>
        XorMappedAddress = 0x0020,
        /// <summary>枚举值 <c>Priority</c>。</summary>
        Priority = 0x0024,
        /// <summary>枚举值 <c>UseCandidate</c>。</summary>
        UseCandidate = 0x0025,
        /// <summary>枚举值 <c>Software</c>。</summary>
        Software = 0x8022,
        /// <summary>枚举值 <c>Fingerprint</c>。</summary>
        Fingerprint = 0x8028,
        /// <summary>枚举值 <c>IceControlled</c>。</summary>
        IceControlled = 0x8029,
        /// <summary>枚举值 <c>IceControlling</c>。</summary>
        IceControlling = 0x802A
    };

    /// <summary>一个属性（类型 + 原始值，不含填充）。</summary>
    struct StunAttribute final
    {
        /// <summary>属性类型。</summary>
        UInt16 Type = 0;
        /// <summary>属性值字节。</summary>
        std::vector<UInt8> Value;
    };

    /// <summary>STUN 消息。</summary>
    struct StunMessage final
    {
        /// <summary>类别。</summary>
        StunClass Class = StunClass::Request;
        /// <summary>方法。</summary>
        StunMethod Method = StunMethod::Binding;
        /// <summary>12 字节事务 ID。</summary>
        std::array<UInt8, 12> TransactionId{};
        /// <summary>属性列表（保持编码顺序）。</summary>
        std::vector<StunAttribute> Attributes;

        /// <summary>按类型查找属性；不存在返回 nullptr。</summary>
        [[nodiscard]] const StunAttribute* Find(UInt16 type) const noexcept
        {
            for (const StunAttribute& attribute : Attributes)
            {
                if (attribute.Type == type)
                {
                    return &attribute;
                }
            }
            return nullptr;
        }
    };

    /// <summary>STUN 编解码器。</summary>
    class StunCodec final
    {
    public:
        /// <summary>magic cookie。</summary>
        static constexpr UInt32 MagicCookie = 0x2112A442u;

        /// <summary>构造 <c>StunCodec</c>：按参数初始化实例。</summary>
        StunCodec() = delete;

        /// <summary>把 method/class 编码为 14 位类型字段。</summary>
        [[nodiscard]] static UInt16 EncodeType(StunMethod method,
                                               StunClass messageClass) noexcept
        {
            const UInt16 methodValue = static_cast<UInt16>(method);
            const UInt16 classValue = static_cast<UInt16>(messageClass);
            return static_cast<UInt16>(
                (methodValue & 0x000Fu)
                | ((methodValue & 0x0070u) << 1)
                | ((methodValue & 0x0F80u) << 2)
                | ((classValue & 0x0002u) << 7)
                | ((classValue & 0x0001u) << 4));
        }

        /// <summary>解码 14 位类型字段。</summary>
        [[nodiscard]] static bool DecodeType(UInt16 type, StunMethod& method,
                                             StunClass& messageClass) noexcept
        {
            if ((type & 0xC000u) != 0)
            {
                return false;
            }
            const UInt16 methodValue = static_cast<UInt16>(
                (type & 0x000Fu) | ((type & 0x00E0u) >> 1)
                | ((type & 0x3E00u) >> 2));
            const UInt16 classValue = static_cast<UInt16>(
                ((type & 0x0100u) >> 7) | ((type & 0x0010u) >> 4));
            method = static_cast<StunMethod>(methodValue);
            messageClass = static_cast<StunClass>(classValue);
            return true;
        }

        /// <summary>编码整条消息（属性自动补 4 字节填充）。</summary>
        [[nodiscard]] static std::vector<UInt8> Encode(const StunMessage& message)
        {
            std::vector<UInt8> body;
            for (const StunAttribute& attribute : message.Attributes)
            {
                if (attribute.Value.size() > 0xFFFFu)
                {
                    return {};
                }
                AppendUInt16(body, attribute.Type);
                AppendUInt16(body, static_cast<UInt16>(attribute.Value.size()));
                body.insert(body.end(), attribute.Value.begin(),
                            attribute.Value.end());
                while (body.size() % 4 != 0)
                {
                    body.push_back(0);
                }
            }
            if (body.size() > 0xFFFFu)
            {
                return {};
            }
            std::vector<UInt8> messageBytes;
            messageBytes.reserve(20 + body.size());
            AppendUInt16(messageBytes, EncodeType(message.Method, message.Class));
            AppendUInt16(messageBytes, static_cast<UInt16>(body.size()));
            AppendUInt32(messageBytes, MagicCookie);
            messageBytes.insert(messageBytes.end(), message.TransactionId.begin(),
                                message.TransactionId.end());
            messageBytes.insert(messageBytes.end(), body.begin(), body.end());
            return messageBytes;
        }

        /// <summary>解析整条消息；失败返回 false 且 output 被清空。</summary>
        [[nodiscard]] static bool Decode(const UInt8* data, SizeType size,
                                         StunMessage& message)
        {
            message = StunMessage{};
            if (data == nullptr || size < 20)
            {
                return false;
            }
            const UInt16 type = ReadUInt16(data);
            const UInt16 length = ReadUInt16(data + 2);
            if (length % 4 != 0 || size != 20 + static_cast<SizeType>(length))
            {
                return false;
            }
            if (ReadUInt32(data + 4) != MagicCookie)
            {
                return false;
            }
            if (!DecodeType(type, message.Method, message.Class))
            {
                return false;
            }
            for (SizeType index = 0; index < 12; ++index)
            {
                message.TransactionId[index] = data[8 + index];
            }
            SizeType offset = 20;
            const SizeType end = size;
            while (offset < end)
            {
                if (end - offset < 4)
                {
                    return false;
                }
                StunAttribute attribute;
                attribute.Type = ReadUInt16(data + offset);
                const SizeType valueSize = ReadUInt16(data + offset + 2);
                offset += 4;
                if (valueSize > end - offset)
                {
                    return false;
                }
                attribute.Value.assign(data + offset, data + offset + valueSize);
                offset += valueSize;
                offset += (4 - valueSize % 4) % 4;
                if (offset > end)
                {
                    return false;
                }
                message.Attributes.push_back(std::move(attribute));
            }
            return offset == end;
        }

        /// <summary>解析 vector 版本。</summary>
        [[nodiscard]] static bool Decode(const std::vector<UInt8>& bytes,
                                         StunMessage& message)
        {
            return Decode(bytes.data(), bytes.size(), message);
        }

        /// <summary>
        /// 构造 XOR-MAPPED-ADDRESS 属性值。address 指向 4 或 16 字节地址。
        /// </summary>
        [[nodiscard]] static std::vector<UInt8> EncodeXorMappedAddress(
            const UInt8* address, bool ipv6, UInt16 port,
            const std::array<UInt8, 12>& transactionId)
        {
            std::vector<UInt8> value;
            value.reserve(ipv6 ? 20 : 8);
            value.push_back(0);
            value.push_back(ipv6 ? 0x02 : 0x01);
            const UInt16 maskedPort = static_cast<UInt16>(
                port ^ static_cast<UInt16>(MagicCookie >> 16));
            value.push_back(static_cast<UInt8>((maskedPort >> 8) & 0xFF));
            value.push_back(static_cast<UInt8>(maskedPort & 0xFF));
            const SizeType count = ipv6 ? 16 : 4;
            for (SizeType index = 0; index < count; ++index)
            {
                UInt8 mask = 0;
                if (index < 4)
                {
                    mask = static_cast<UInt8>(
                        (MagicCookie >> (24 - 8 * index)) & 0xFF);
                }
                else
                {
                    mask = transactionId[index - 4];
                }
                value.push_back(static_cast<UInt8>(address[index] ^ mask));
            }
            return value;
        }

        /// <summary>
        /// 解析 XOR-MAPPED-ADDRESS 属性值。address 至少 16 字节；
        /// 返回时 ipv6 决定前 4 或前 16 字节有效。
        /// </summary>
        [[nodiscard]] static bool DecodeXorMappedAddress(
            const std::vector<UInt8>& value,
            const std::array<UInt8, 12>& transactionId, bool& ipv6,
            std::array<UInt8, 16>& address, UInt16& port) noexcept
        {
            if (value.size() != 8 && value.size() != 20)
            {
                return false;
            }
            if (value[0] != 0)
            {
                return false;
            }
            ipv6 = (value[1] == 0x02);
            if ((ipv6 && value.size() != 20) || (!ipv6 && value.size() != 8))
            {
                return false;
            }
            const UInt16 maskedPort = static_cast<UInt16>(
                (static_cast<UInt16>(value[2]) << 8) | value[3]);
            port = static_cast<UInt16>(
                maskedPort ^ static_cast<UInt16>(MagicCookie >> 16));
            address = std::array<UInt8, 16>{};
            const SizeType count = ipv6 ? 16 : 4;
            for (SizeType index = 0; index < count; ++index)
            {
                UInt8 mask = 0;
                if (index < 4)
                {
                    mask = static_cast<UInt8>(
                        (MagicCookie >> (24 - 8 * index)) & 0xFF);
                }
                else
                {
                    mask = transactionId[index - 4];
                }
                address[index] = static_cast<UInt8>(value[4 + index] ^ mask);
            }
            return true;
        }

        /// <summary>构造普通 MAPPED-ADDRESS 属性值（不异或）。</summary>
        [[nodiscard]] static std::vector<UInt8> EncodeMappedAddress(
            const UInt8* address, bool ipv6, UInt16 port)
        {
            std::vector<UInt8> value;
            value.reserve(ipv6 ? 20 : 8);
            value.push_back(0);
            value.push_back(ipv6 ? 0x02 : 0x01);
            value.push_back(static_cast<UInt8>((port >> 8) & 0xFF));
            value.push_back(static_cast<UInt8>(port & 0xFF));
            const SizeType count = ipv6 ? 16 : 4;
            for (SizeType index = 0; index < count; ++index)
            {
                value.push_back(address[index]);
            }
            return value;
        }

        /// <summary>解析普通 MAPPED-ADDRESS 属性值。</summary>
        [[nodiscard]] static bool DecodeMappedAddress(
            const std::vector<UInt8>& value, bool& ipv6,
            std::array<UInt8, 16>& address, UInt16& port) noexcept
        {
            if (value.size() != 8 && value.size() != 20)
            {
                return false;
            }
            if (value[0] != 0)
            {
                return false;
            }
            ipv6 = (value[1] == 0x02);
            if ((ipv6 && value.size() != 20) || (!ipv6 && value.size() != 8))
            {
                return false;
            }
            port = static_cast<UInt16>(
                (static_cast<UInt16>(value[2]) << 8) | value[3]);
            address = std::array<UInt8, 16>{};
            const SizeType count = ipv6 ? 16 : 4;
            for (SizeType index = 0; index < count; ++index)
            {
                address[index] = value[4 + index];
            }
            return true;
        }

    private:
        /// <summary>大端写 16 位。</summary>
        static void AppendUInt16(std::vector<UInt8>& bytes, UInt16 value)
        {
            bytes.push_back(static_cast<UInt8>((value >> 8) & 0xFF));
            bytes.push_back(static_cast<UInt8>(value & 0xFF));
        }

        /// <summary>大端写 32 位。</summary>
        static void AppendUInt32(std::vector<UInt8>& bytes, UInt32 value)
        {
            bytes.push_back(static_cast<UInt8>((value >> 24) & 0xFF));
            bytes.push_back(static_cast<UInt8>((value >> 16) & 0xFF));
            bytes.push_back(static_cast<UInt8>((value >> 8) & 0xFF));
            bytes.push_back(static_cast<UInt8>(value & 0xFF));
        }

        /// <summary>大端读 16 位。</summary>
        [[nodiscard]] static UInt16 ReadUInt16(const UInt8* data) noexcept
        {
            return static_cast<UInt16>(
                (static_cast<UInt16>(data[0]) << 8) | data[1]);
        }

        /// <summary>大端读 32 位。</summary>
        [[nodiscard]] static UInt32 ReadUInt32(const UInt8* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24)
                   | (static_cast<UInt32>(data[1]) << 16)
                   | (static_cast<UInt32>(data[2]) << 8)
                   | static_cast<UInt32>(data[3]);
        }
    };
}  // namespace ASL::Net
