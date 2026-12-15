#pragma once

// ============================================================================
//  ASL/Net/QuicPacket.h
//  QUIC v1（RFC 9000）报文骨架：变长整数、长/短头、Initial/Retry、包号
//
//  背景
//  --------------------------------------------------------------------------
//  QUIC 的报文格式与 TCP 差别很大：所有整数用 1/2/4/8 字节的变长编码，
//  长头的 DCID/SCID 各带 1 字节长度，Initial 还要 Token 与 Length 前缀，
//  短头则依赖「接收方已知的 DCID 长度」才能定位包号。本模块只做报文骨架
//  的编解码（不含 TLS 握手、包保护与丢包恢复），适合做抓包解析、测试向量
//  生成与协议教学。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 变长整数上限 2^62−1；编码长度由最高 2 位决定（1/2/4/8 字节）；
//  * 长头要求 form=1、fixed=1，类型取第 4..5 位；DCID/SCID 长度 0..20；
//  * Initial 的 Length 字段统计「包号 + 载荷」字节数；
//  * Retry 的剩余部分为 Token，最后 16 字节为 Integrity Tag；
//  * 短头第一字节：form=0、fixed=1、spin、reserved(2)、key phase、PN 长度−1；
//  * 解析函数返回 consumed，并**要求整个输入恰好是一条报文**（尾随字节视为
//    失败）；合并报文（coalesced packets）需要调用方先切分；
//  * 包号长度 1..4，编码时数值必须能放进指定字节数。
//
//  复杂度
//  --------------------------------------------------------------------------
//  所有编解码 O(1) 或 O(DCID/SCID/载荷长度)，不分配除结果以外的容器。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

namespace ASL::Net
{
    /// <summary>QUIC 长头包类型。</summary>
    enum class QuicPacketType : UInt8
    {
        /// <summary>枚举值 <c>Initial</c>。</summary>
        Initial = 0,
        /// <summary>枚举值 <c>ZeroRtt</c>。</summary>
        ZeroRtt = 1,
        /// <summary>枚举值 <c>Handshake</c>。</summary>
        Handshake = 2,
        /// <summary>枚举值 <c>Retry</c>。</summary>
        Retry = 3
    };

    /// <summary>QUIC 变长整数。</summary>
    class QuicVarint final
    {
    public:
        /// <summary>可表示的最大值 2^62−1。</summary>
        static constexpr UInt64 Maximum = (1ull << 62) - 1;

        /// <summary>构造 <c>QuicVarint</c>：按参数初始化实例。</summary>
        QuicVarint() = delete;

        /// <summary>编码所需字节数；超出上限返回 0。</summary>
        [[nodiscard]] static SizeType EncodedLength(UInt64 value) noexcept
        {
            if (value <= 63) { return 1; }
            if (value <= 16383) { return 2; }
            if (value <= 1073741823ull) { return 4; }
            if (value <= Maximum) { return 8; }
            return 0;
        }

        /// <summary>追加编码；超出上限返回 false 且不修改输出。</summary>
        [[nodiscard]] static bool Encode(UInt64 value,
                                         std::vector<UInt8>& output)
        {
            const SizeType length = EncodedLength(value);
            if (length == 0)
            {
                return false;
            }
            const SizeType prefix = (length == 8) ? 3 : ((length == 4) ? 2 : length - 1);
            for (SizeType byte = 0; byte < length; ++byte)
            {
                const SizeType shift = (length - 1 - byte) * 8;
                UInt8 part = static_cast<UInt8>((value >> shift) & 0xFF);
                if (byte == 0)
                {
                    part = static_cast<UInt8>(part | (prefix << 6));
                }
                output.push_back(part);
            }
            return true;
        }

        /// <summary>从字节流解码；consumed 为消耗字节数。</summary>
        [[nodiscard]] static bool Decode(const UInt8* data, SizeType size,
                                         UInt64& value,
                                         SizeType& consumed) noexcept
        {
            value = 0;
            consumed = 0;
            if (data == nullptr || size == 0)
            {
                return false;
            }
            const UInt8 prefix = static_cast<UInt8>(data[0] >> 6);
            const SizeType length = static_cast<SizeType>(1) << prefix;
            if (size < length)
            {
                return false;
            }
            UInt64 result = data[0] & 0x3F;
            for (SizeType index = 1; index < length; ++index)
            {
                result = (result << 8) | data[index];
            }
            value = result;
            consumed = length;
            return true;
        }

        /// <summary>vector 版本。</summary>
        [[nodiscard]] static bool Decode(const std::vector<UInt8>& bytes,
                                         UInt64& value,
                                         SizeType& consumed) noexcept
        {
            return Decode(bytes.data(), bytes.size(), value, consumed);
        }
    };

    /// <summary>QUIC 长头（公共部分）。</summary>
    struct QuicLongHeader final
    {
        /// <summary>包类型。</summary>
        QuicPacketType Type = QuicPacketType::Initial;
        /// <summary>版本（v1 = 0x00000001）。</summary>
        UInt32 Version = 0x00000001;
        /// <summary>目标连接 ID（0..20 字节）。</summary>
        std::vector<UInt8> DestinationId;
        /// <summary>源连接 ID（0..20 字节）。</summary>
        std::vector<UInt8> SourceId;
        /// <summary>包号字节数（1..4；Retry 不使用）。</summary>
        UInt8 PacketNumberLength = 1;
    };

    /// <summary>Initial 包。</summary>
    struct QuicInitialPacket final
    {
        /// <summary>长头公共部分。</summary>
        QuicLongHeader Header;
        /// <summary>Token。</summary>
        std::vector<UInt8> Token;
        /// <summary>包号。</summary>
        UInt32 PacketNumber = 0;
        /// <summary>包号字节数（1..4）。</summary>
        UInt8 PacketNumberLength = 1;
        /// <summary>载荷。</summary>
        std::vector<UInt8> Payload;
    };

    /// <summary>Retry 包。</summary>
    struct QuicRetryPacket final
    {
        /// <summary>长头公共部分（Type 应为 Retry）。</summary>
        QuicLongHeader Header;
        /// <summary>Retry Token。</summary>
        std::vector<UInt8> Token;
        /// <summary>16 字节完整性标签。</summary>
        std::array<UInt8, 16> IntegrityTag{};
    };

    /// <summary>短头（不含载荷；载荷紧随包号）。</summary>
    struct QuicShortHeader final
    {
        /// <summary>Spin 位。</summary>
        bool Spin = false;
        /// <summary>保留位（2 位，发送时置 0）。</summary>
        UInt8 Reserved = 0;
        /// <summary>Key Phase 位。</summary>
        bool KeyPhase = false;
        /// <summary>包号字节数（1..4）。</summary>
        UInt8 PacketNumberLength = 1;
        /// <summary>目标连接 ID（长度由调用方/连接状态决定）。</summary>
        std::vector<UInt8> DestinationId;
    };

    /// <summary>QUIC 报文编解码器。</summary>
    class QuicPacketCodec final
    {
    public:
        /// <summary>构造 <c>QuicPacketCodec</c>：按参数初始化实例。</summary>
        QuicPacketCodec() = delete;

        /// <summary>构造长头公共部分。</summary>
        [[nodiscard]] static std::vector<UInt8> BuildLongHeader(
            const QuicLongHeader& header)
        {
            std::vector<UInt8> bytes;
            if (header.DestinationId.size() > 20 || header.SourceId.size() > 20
                || header.PacketNumberLength < 1
                || header.PacketNumberLength > 4)
            {
                return bytes;
            }
            UInt8 first = static_cast<UInt8>(
                0xC0 | (static_cast<UInt8>(header.Type) << 4));
            if (header.Type != QuicPacketType::Retry)
            {
                first = static_cast<UInt8>(
                    first | ((header.PacketNumberLength - 1) & 0x03));
            }
            bytes.push_back(first);
            bytes.push_back(static_cast<UInt8>((header.Version >> 24) & 0xFF));
            bytes.push_back(static_cast<UInt8>((header.Version >> 16) & 0xFF));
            bytes.push_back(static_cast<UInt8>((header.Version >> 8) & 0xFF));
            bytes.push_back(static_cast<UInt8>(header.Version & 0xFF));
            bytes.push_back(static_cast<UInt8>(header.DestinationId.size()));
            bytes.insert(bytes.end(), header.DestinationId.begin(),
                         header.DestinationId.end());
            bytes.push_back(static_cast<UInt8>(header.SourceId.size()));
            bytes.insert(bytes.end(), header.SourceId.begin(),
                         header.SourceId.end());
            return bytes;
        }

        /// <summary>解析长头公共部分。</summary>
        [[nodiscard]] static bool ParseLongHeader(const UInt8* data, SizeType size,
                                                  QuicLongHeader& header,
                                                  SizeType& consumed) noexcept
        {
            header = QuicLongHeader{};
            consumed = 0;
            if (data == nullptr || size < 7)
            {
                return false;
            }
            if ((data[0] & 0xC0) != 0xC0)
            {
                return false;
            }
            header.Type = static_cast<QuicPacketType>((data[0] >> 4) & 0x03);
            header.PacketNumberLength = static_cast<UInt8>((data[0] & 0x03) + 1);
            header.Version = (static_cast<UInt32>(data[1]) << 24)
                             | (static_cast<UInt32>(data[2]) << 16)
                             | (static_cast<UInt32>(data[3]) << 8)
                             | static_cast<UInt32>(data[4]);
            SizeType offset = 5;
            const SizeType destinationLength = data[offset++];
            if (destinationLength > 20 || size - offset < destinationLength)
            {
                return false;
            }
            header.DestinationId.assign(data + offset,
                                        data + offset + destinationLength);
            offset += destinationLength;
            if (offset >= size)
            {
                return false;
            }
            const SizeType sourceLength = data[offset++];
            if (sourceLength > 20 || size - offset < sourceLength)
            {
                return false;
            }
            header.SourceId.assign(data + offset, data + offset + sourceLength);
            offset += sourceLength;
            consumed = offset;
            return true;
        }

        /// <summary>构造 Initial 包。</summary>
        [[nodiscard]] static std::vector<UInt8> BuildInitial(
            const QuicInitialPacket& packet)
        {
            std::vector<UInt8> bytes;
            if (packet.PacketNumberLength < 1 || packet.PacketNumberLength > 4)
            {
                return bytes;
            }
            QuicLongHeader header = packet.Header;
            header.Type = QuicPacketType::Initial;
            header.PacketNumberLength = packet.PacketNumberLength;
            bytes = BuildLongHeader(header);
            if (bytes.empty())
            {
                return bytes;
            }
            if (!QuicVarint::Encode(packet.Token.size(), bytes))
            {
                return {};
            }
            bytes.insert(bytes.end(), packet.Token.begin(), packet.Token.end());
            const SizeType protectedLength = packet.PacketNumberLength
                                             + packet.Payload.size();
            if (!QuicVarint::Encode(protectedLength, bytes))
            {
                return {};
            }
            const std::vector<UInt8> number = EncodePacketNumber(
                packet.PacketNumber, packet.PacketNumberLength);
            if (number.empty())
            {
                return {};
            }
            bytes.insert(bytes.end(), number.begin(), number.end());
            bytes.insert(bytes.end(), packet.Payload.begin(), packet.Payload.end());
            return bytes;
        }

        /// <summary>解析 Initial 包（要求输入恰好一条报文）。</summary>
        [[nodiscard]] static bool ParseInitial(const UInt8* data, SizeType size,
                                               QuicInitialPacket& packet,
                                               SizeType& consumed) noexcept
        {
            packet = QuicInitialPacket{};
            consumed = 0;
            SizeType offset = 0;
            if (!ParseLongHeader(data, size, packet.Header, offset))
            {
                return false;
            }
            if (packet.Header.Type != QuicPacketType::Initial)
            {
                return false;
            }
            UInt64 tokenLength = 0;
            SizeType part = 0;
            if (!QuicVarint::Decode(data + offset, size - offset, tokenLength, part))
            {
                return false;
            }
            offset += part;
            if (tokenLength > size - offset)
            {
                return false;
            }
            packet.Token.assign(data + offset, data + offset + tokenLength);
            offset += static_cast<SizeType>(tokenLength);
            UInt64 protectedLength = 0;
            if (!QuicVarint::Decode(data + offset, size - offset, protectedLength,
                                    part))
            {
                return false;
            }
            offset += part;
            if (protectedLength < 1 || protectedLength > size - offset)
            {
                return false;
            }
            if (size - offset != protectedLength)
            {
                return false;
            }
            // 包号长度来自长头首字节的低 2 位。
            packet.PacketNumberLength = packet.Header.PacketNumberLength;
            if (!DecodePacketNumber(data + offset, size - offset,
                                    packet.PacketNumberLength, packet.PacketNumber))
            {
                return false;
            }
            offset += packet.PacketNumberLength;
            packet.Payload.assign(data + offset, data + size);
            consumed = size;
            return true;
        }

        /// <summary>构造 Retry 包。</summary>
        [[nodiscard]] static std::vector<UInt8> BuildRetry(
            const QuicRetryPacket& packet)
        {
            QuicLongHeader header = packet.Header;
            header.Type = QuicPacketType::Retry;
            std::vector<UInt8> bytes = BuildLongHeader(header);
            if (bytes.empty())
            {
                return bytes;
            }
            bytes.insert(bytes.end(), packet.Token.begin(), packet.Token.end());
            bytes.insert(bytes.end(), packet.IntegrityTag.begin(),
                         packet.IntegrityTag.end());
            return bytes;
        }

        /// <summary>解析 Retry 包（要求输入恰好一条报文）。</summary>
        [[nodiscard]] static bool ParseRetry(const UInt8* data, SizeType size,
                                             QuicRetryPacket& packet,
                                             SizeType& consumed) noexcept
        {
            packet = QuicRetryPacket{};
            consumed = 0;
            SizeType offset = 0;
            if (!ParseLongHeader(data, size, packet.Header, offset))
            {
                return false;
            }
            if (packet.Header.Type != QuicPacketType::Retry
                || size - offset < 16)
            {
                return false;
            }
            const SizeType tokenLength = size - offset - 16;
            packet.Token.assign(data + offset, data + offset + tokenLength);
            offset += tokenLength;
            for (SizeType index = 0; index < 16; ++index)
            {
                packet.IntegrityTag[index] = data[offset + index];
            }
            consumed = size;
            return true;
        }

        /// <summary>构造短头（不含包号与载荷）。</summary>
        [[nodiscard]] static std::vector<UInt8> BuildShortHeader(
            const QuicShortHeader& header)
        {
            std::vector<UInt8> bytes;
            if (header.DestinationId.size() > 20
                || header.PacketNumberLength < 1
                || header.PacketNumberLength > 4)
            {
                return bytes;
            }
            UInt8 first = 0x40;
            if (header.Spin)
            {
                first = static_cast<UInt8>(first | 0x20);
            }
            first = static_cast<UInt8>(first | ((header.Reserved & 0x03) << 3));
            if (header.KeyPhase)
            {
                first = static_cast<UInt8>(first | 0x04);
            }
            first = static_cast<UInt8>(first
                                       | ((header.PacketNumberLength - 1) & 0x03));
            bytes.push_back(first);
            bytes.insert(bytes.end(), header.DestinationId.begin(),
                         header.DestinationId.end());
            return bytes;
        }

        /// <summary>解析短头；dcidLength 由连接状态提供。</summary>
        [[nodiscard]] static bool ParseShortHeader(const UInt8* data, SizeType size,
                                                   SizeType dcidLength,
                                                   QuicShortHeader& header,
                                                   SizeType& consumed) noexcept
        {
            header = QuicShortHeader{};
            consumed = 0;
            if (data == nullptr || size < 1 + dcidLength || dcidLength > 20)
            {
                return false;
            }
            if ((data[0] & 0xC0) != 0x40)
            {
                return false;
            }
            header.Spin = (data[0] & 0x20) != 0;
            header.Reserved = static_cast<UInt8>((data[0] >> 3) & 0x03);
            header.KeyPhase = (data[0] & 0x04) != 0;
            header.PacketNumberLength = static_cast<UInt8>((data[0] & 0x03) + 1);
            header.DestinationId.assign(data + 1, data + 1 + dcidLength);
            consumed = 1 + dcidLength;
            return true;
        }

        /// <summary>编码包号（1..4 字节，大端）；放不下返回空。</summary>
        [[nodiscard]] static std::vector<UInt8> EncodePacketNumber(
            UInt32 number, UInt8 length)
        {
            std::vector<UInt8> bytes;
            if (length < 1 || length > 4)
            {
                return bytes;
            }
            if (length < 4 && (number >> (8 * length)) != 0)
            {
                return bytes;
            }
            for (SizeType index = 0; index < length; ++index)
            {
                const SizeType shift = (static_cast<SizeType>(length) - 1 - index) * 8;
                bytes.push_back(static_cast<UInt8>((number >> shift) & 0xFF));
            }
            return bytes;
        }

        /// <summary>解码包号。</summary>
        [[nodiscard]] static bool DecodePacketNumber(const UInt8* data,
                                                     SizeType size, UInt8 length,
                                                     UInt32& number) noexcept
        {
            number = 0;
            if (data == nullptr || length < 1 || length > 4 || size < length)
            {
                return false;
            }
            for (SizeType index = 0; index < length; ++index)
            {
                number = (number << 8) | data[index];
            }
            return true;
        }
    };
}  // namespace ASL::Net
