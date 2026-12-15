#pragma once

// ============================================================================
//  ASL/Net/RtpPacket.h
//  RTP（RFC 3550）固定头、CSRC、扩展与填充
//
//  背景
//  --------------------------------------------------------------------------
//  RTP 头 12 字节：V/P/X/CC、M/PT、序列号、时间戳、SSRC；随后是 CSRC 列表、
//  可选的 16 位 profile + 16 位字长的扩展，以及负载。P 位表示负载末尾有
//  填充，最后一个字节给出填充长度（含自身）。本模块只处理报文层，不含
//  RTCP、抖动缓冲、SRTP 加密或编解码。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 版本只接受 2；CC 最多 15；报文上限 65535 字节；
//  * 扩展长度以 32 位字计，超出报文即拒绝；
//  * 填充计数必须 1..255 且不超过负载长度，填充内容不校验；
//  * 编码时扩展存在则置 X 位；填充存在时按 PaddingCount 追加同值字节；
//  * 序列号/时间戳/SSRC/CSRC/扩展字均按大端处理。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <vector>

namespace ASL::Net
{
    /// <summary>一个 RTP 报文。</summary>
    struct RtpPacket final
    {
        /// <summary>负载类型（0..127）。</summary>
        UInt8 PayloadType = 0;
        /// <summary>标记位。</summary>
        bool Marker = false;
        /// <summary>是否带填充。</summary>
        bool Padding = false;
        /// <summary>填充字节数（1..255，含计数本身）。</summary>
        UInt8 PaddingCount = 0;
        /// <summary>序列号。</summary>
        UInt16 Sequence = 0;
        /// <summary>时间戳。</summary>
        UInt32 Timestamp = 0;
        /// <summary>同步源。</summary>
        UInt32 Ssrc = 0;
        /// <summary>贡献源列表（最多 15 项）。</summary>
        std::vector<UInt32> Csrc;
        /// <summary>扩展 profile。</summary>
        UInt16 ExtensionProfile = 0;
        /// <summary>扩展数据（32 位字）。</summary>
        std::vector<UInt32> ExtensionData;
        /// <summary>负载（不含填充）。</summary>
        std::vector<UInt8> Payload;
    };

    /// <summary>RTP 解析与编码。</summary>
    class RtpCodec final
    {
    public:
        /// <summary>固定头长度。</summary>
        static constexpr SizeType HeaderSize = 12;
        /// <summary>报文最大长度。</summary>
        static constexpr SizeType MaximumSize = 65535;
        /// <summary>CSRC 最大数量。</summary>
        static constexpr SizeType MaximumCsrc = 15;

        /// <summary>构造 <c>RtpCodec</c>：按参数初始化实例。</summary>
        RtpCodec() = delete;

        /// <summary>解析一个 RTP 报文。</summary>
        /// <param name="data">报文起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="packet">输出；失败时保持原值。</param>
        /// <returns>头部、扩展与填充均合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        RtpPacket& packet)
        {
            if (data == nullptr || size < HeaderSize || size > MaximumSize)
            {
                return false;
            }
            const UInt8 version = static_cast<UInt8>(data[0] >> 6);
            const bool padding = (data[0] & 0x20u) != 0;
            const bool extension = (data[0] & 0x10u) != 0;
            const SizeType csrcCount = data[0] & 0x0Fu;
            if (version != 2)
            {
                return false;
            }
            SizeType offset = HeaderSize;
            if (size - offset < csrcCount * 4)
            {
                return false;
            }
            RtpPacket parsed;
            parsed.Marker = (data[1] & 0x80u) != 0;
            parsed.PayloadType = data[1] & 0x7Fu;
            parsed.Sequence = ReadUInt16(data + 2);
            parsed.Timestamp = ReadUInt32(data + 4);
            parsed.Ssrc = ReadUInt32(data + 8);
            for (SizeType index = 0; index < csrcCount; ++index)
            {
                parsed.Csrc.push_back(ReadUInt32(data + offset));
                offset += 4;
            }
            if (extension)
            {
                if (size - offset < 4)
                {
                    return false;
                }
                parsed.ExtensionProfile = ReadUInt16(data + offset);
                const SizeType words = ReadUInt16(data + offset + 2);
                offset += 4;
                if (size - offset < words * 4)
                {
                    return false;
                }
                for (SizeType index = 0; index < words; ++index)
                {
                    parsed.ExtensionData.push_back(ReadUInt32(data + offset));
                    offset += 4;
                }
            }
            SizeType payloadEnd = size;
            if (padding)
            {
                const UInt8 count = data[size - 1];
                if (count == 0 || count > size - offset)
                {
                    return false;
                }
                payloadEnd = size - count;
                parsed.Padding = true;
                parsed.PaddingCount = count;
            }
            parsed.Payload.assign(data + offset, data + payloadEnd);
            packet = std::move(parsed);
            return true;
        }

        /// <summary>编码一个 RTP 报文。</summary>
        /// <param name="packet">报文内容。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>字段合法时返回 true。</returns>
        [[nodiscard]] static bool Write(const RtpPacket& packet,
                                        std::vector<UInt8>& output)
        {
            output.clear();
            if (packet.Csrc.size() > MaximumCsrc
                || packet.PayloadType > 127)
            {
                return false;
            }
            const bool extension = !packet.ExtensionData.empty();
            SizeType total = HeaderSize + packet.Csrc.size() * 4
                             + packet.Payload.size();
            if (extension)
            {
                if (packet.ExtensionData.size() > 0xFFFFu)
                {
                    return false;
                }
                total += 4 + packet.ExtensionData.size() * 4;
            }
            if (packet.Padding)
            {
                if (packet.PaddingCount == 0)
                {
                    return false;
                }
                total += packet.PaddingCount;
            }
            if (total > MaximumSize)
            {
                return false;
            }
            output.reserve(total);
            output.push_back(static_cast<UInt8>(
                (2u << 6)
                | (packet.Padding ? 0x20u : 0u)
                | (extension ? 0x10u : 0u)
                | static_cast<UInt8>(packet.Csrc.size())));
            output.push_back(static_cast<UInt8>(
                (packet.Marker ? 0x80u : 0u) | packet.PayloadType));
            AppendUInt16(output, packet.Sequence);
            AppendUInt32(output, packet.Timestamp);
            AppendUInt32(output, packet.Ssrc);
            for (UInt32 csrc : packet.Csrc)
            {
                AppendUInt32(output, csrc);
            }
            if (extension)
            {
                AppendUInt16(output, packet.ExtensionProfile);
                AppendUInt16(output,
                             static_cast<UInt16>(packet.ExtensionData.size()));
                for (UInt32 word : packet.ExtensionData)
                {
                    AppendUInt32(output, word);
                }
            }
            output.insert(output.end(), packet.Payload.begin(),
                          packet.Payload.end());
            if (packet.Padding)
            {
                output.insert(output.end(), packet.PaddingCount,
                              packet.PaddingCount);
            }
            return true;
        }

    private:
        /// <summary>读大端 16 位。</summary>
        [[nodiscard]] static UInt16 ReadUInt16(const UInt8* data) noexcept
        {
            return static_cast<UInt16>((static_cast<UInt16>(data[0]) << 8)
                                       | data[1]);
        }

        /// <summary>读大端 32 位。</summary>
        [[nodiscard]] static UInt32 ReadUInt32(const UInt8* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24)
                   | (static_cast<UInt32>(data[1]) << 16)
                   | (static_cast<UInt32>(data[2]) << 8)
                   | static_cast<UInt32>(data[3]);
        }

        /// <summary>追加大端 16 位。</summary>
        static void AppendUInt16(std::vector<UInt8>& output, UInt16 value)
        {
            output.push_back(static_cast<UInt8>(value >> 8));
            output.push_back(static_cast<UInt8>(value & 0xFF));
        }

        /// <summary>追加大端 32 位。</summary>
        static void AppendUInt32(std::vector<UInt8>& output, UInt32 value)
        {
            output.push_back(static_cast<UInt8>(value >> 24));
            output.push_back(static_cast<UInt8>(value >> 16));
            output.push_back(static_cast<UInt8>(value >> 8));
            output.push_back(static_cast<UInt8>(value & 0xFF));
        }
    };
}  // namespace ASL::Net
