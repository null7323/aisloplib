#pragma once

// ============================================================================
//  ASL/Net/RtcpPacket.h
//  RTCP（RFC 3550）复合报文、发送者报告与接收者报告
//
//  背景
//  --------------------------------------------------------------------------
//  RTCP 与 RTP 复用同一会话，报文由 4 字节头（V/P/计数/PT/长度字）和正文
//  组成。发送者报告（SR，PT=200）包含 SSRC、24 字节发送者信息和若干接收
//  报告块；接收者报告（RR，PT=201）只有 SSRC 和接收报告块。一个复合报文
//  里可以连续出现多个 RTCP 报文，长度字段以 32 位字为单位（不含自身）。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 版本只接受 2；报文类型限 200..204（SR/RR/SDES/BYE/APP）；
//  * 长度字换算的字节数必须落在剩余缓冲内，最后一个报文后不得有尾随字节；
//  * 填充计数 1..总长-4，填充内容不校验；复合报文最多 31 个成员；
//  * SR 正文恰为 24 + 报告块数*24，RR 正文恰为 4 + 报告块数*24；
//  * 累计丢失为 24 位有符号数，编码时校验 -8388608..8388607；
//  * 所有多字节字段按大端处理。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <vector>

namespace ASL::Net
{
    /// <summary>RTCP 报文类型（PT）。</summary>
    enum class RtcpType : UInt8
    {
        /// <summary>枚举值 <c>SenderReport</c>。</summary>
        SenderReport = 200,
        /// <summary>枚举值 <c>ReceiverReport</c>。</summary>
        ReceiverReport = 201,
        /// <summary>枚举值 <c>SourceDescription</c>。</summary>
        SourceDescription = 202,
        /// <summary>枚举值 <c>Bye</c>。</summary>
        Bye = 203,
        /// <summary>枚举值 <c>Application</c>。</summary>
        Application = 204
    };

    /// <summary>一个接收报告块（24 字节）。</summary>
    struct RtcpReportBlock final
    {
        /// <summary>被报告的源。</summary>
        UInt32 Ssrc = 0;
        /// <summary>自上次报告以来丢失的比例（0..255，即 0..255/256）。</summary>
        UInt8 FractionLost = 0;
        /// <summary>累计丢失包数（24 位有符号）。</summary>
        Int32 CumulativeLost = 0;
        /// <summary>扩展最高序列号。</summary>
        UInt32 ExtendedHighestSequence = 0;
        /// <summary>抖动估计（时间戳单位）。</summary>
        UInt32 Jitter = 0;
        /// <summary>最近一次发送者报告的中间 32 位 NTP 时间戳。</summary>
        UInt32 LastSenderReport = 0;
        /// <summary>距该报告的延迟（1/65536 秒）。</summary>
        UInt32 DelaySinceLastSenderReport = 0;
    };

    /// <summary>发送者信息（SR 的 24 字节固定部分）。</summary>
    struct RtcpSenderInfo final
    {
        /// <summary>NTP 时间戳高 32 位。</summary>
        UInt32 NtpTimestampHigh = 0;
        /// <summary>NTP 时间戳低 32 位。</summary>
        UInt32 NtpTimestampLow = 0;
        /// <summary>与 NTP 时间戳对应的 RTP 时间戳。</summary>
        UInt32 RtpTimestamp = 0;
        /// <summary>累计发送的 RTP 包数。</summary>
        UInt32 PacketCount = 0;
        /// <summary>累计发送的负载字节数。</summary>
        UInt32 OctetCount = 0;
    };

    /// <summary>一个 RTCP 报文：头字段与正文（不含头部和填充）。</summary>
    struct RtcpPacket final
    {
        /// <summary>报文类型。</summary>
        RtcpType Type = RtcpType::ReceiverReport;
        /// <summary>RC/SC 等计数字段（5 位）。</summary>
        UInt8 Count = 0;
        /// <summary>是否有填充。</summary>
        bool Padding = false;
        /// <summary>填充字节数（含自身）。</summary>
        UInt8 PaddingCount = 0;
        /// <summary>正文（必须按 32 位对齐，或在填充后对齐）。</summary>
        std::vector<UInt8> Payload;
    };

    /// <summary>发送者报告（SR）的语义视图。</summary>
    struct RtcpSenderReport final
    {
        /// <summary>发送者 SSRC。</summary>
        UInt32 Ssrc = 0;
        /// <summary>发送者信息。</summary>
        RtcpSenderInfo Sender;
        /// <summary>接收报告块（最多 31 个）。</summary>
        std::vector<RtcpReportBlock> Reports;
    };

    /// <summary>接收者报告（RR）的语义视图。</summary>
    struct RtcpReceiverReport final
    {
        /// <summary>报告者 SSRC。</summary>
        UInt32 Ssrc = 0;
        /// <summary>接收报告块（最多 31 个）。</summary>
        std::vector<RtcpReportBlock> Reports;
    };

    /// <summary>RTCP 解析与编码。</summary>
    class RtcpCodec final
    {
    public:
        /// <summary>固定头长度。</summary>
        static constexpr SizeType HeaderSize = 4;
        /// <summary>单个报文最大字节数。</summary>
        static constexpr SizeType MaximumSize = 65535;
        /// <summary>复合报文最大成员数。</summary>
        static constexpr SizeType MaximumPackets = 31;
        /// <summary>报告块最大数量。</summary>
        static constexpr SizeType MaximumReports = 31;

        /// <summary>构造 <c>RtcpCodec</c>：按参数初始化实例。</summary>
        RtcpCodec() = delete;

        /// <summary>解析一个 RTCP 复合报文。</summary>
        /// <param name="data">报文起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="packets">输出；失败时保持原值。</param>
        /// <returns>每个成员的头、长度与填充都合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        std::vector<RtcpPacket>& packets)
        {
            if (data == nullptr || size < HeaderSize || size > MaximumSize)
            {
                return false;
            }
            std::vector<RtcpPacket> parsed;
            SizeType offset = 0;
            while (offset < size)
            {
                if (parsed.size() >= MaximumPackets || size - offset < HeaderSize)
                {
                    return false;
                }
                const UInt8 version = static_cast<UInt8>(data[offset] >> 6);
                const bool padding = (data[offset] & 0x20u) != 0;
                const UInt8 count = data[offset] & 0x1Fu;
                const UInt8 typeCode = data[offset + 1];
                if (version != 2 || typeCode < 200 || typeCode > 204)
                {
                    return false;
                }
                const SizeType lengthWords = ReadUInt16(data + offset + 2);
                const SizeType total = (lengthWords + 1) * 4;
                if (total < HeaderSize || total > size - offset)
                {
                    return false;
                }
                RtcpPacket packet;
                packet.Type = static_cast<RtcpType>(typeCode);
                packet.Count = count;
                SizeType payloadEnd = total;
                if (padding)
                {
                    const UInt8 amount = data[offset + total - 1];
                    if (amount == 0 || amount > total - HeaderSize)
                    {
                        return false;
                    }
                    payloadEnd = total - amount;
                    packet.Padding = true;
                    packet.PaddingCount = amount;
                }
                packet.Payload.assign(data + offset + HeaderSize,
                                      data + offset + payloadEnd);
                parsed.push_back(std::move(packet));
                offset += total;
            }
            packets = std::move(parsed);
            return true;
        }

        /// <summary>编码一个 RTCP 报文。</summary>
        /// <param name="packet">报文内容。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>类型、计数、填充与对齐都合法时返回 true。</returns>
        [[nodiscard]] static bool Write(const RtcpPacket& packet,
                                        std::vector<UInt8>& output)
        {
            output.clear();
            const UInt8 typeCode = static_cast<UInt8>(packet.Type);
            if (typeCode < 200 || typeCode > 204 || packet.Count > 31)
            {
                return false;
            }
            const SizeType padding = packet.Padding
                                         ? static_cast<SizeType>(
                                               packet.PaddingCount)
                                         : 0;
            if (packet.Padding && packet.PaddingCount == 0)
            {
                return false;
            }
            const SizeType total = HeaderSize + packet.Payload.size() + padding;
            if (total > MaximumSize || (total % 4) != 0)
            {
                return false;
            }
            output.reserve(total);
            output.push_back(static_cast<UInt8>((2u << 6)
                                               | (packet.Padding ? 0x20u : 0u)
                                               | packet.Count));
            output.push_back(typeCode);
            AppendUInt16(output, static_cast<UInt16>(total / 4 - 1));
            output.insert(output.end(), packet.Payload.begin(),
                          packet.Payload.end());
            if (packet.Padding)
            {
                output.insert(output.end(), padding, packet.PaddingCount);
            }
            return true;
        }

        /// <summary>从 SR 报文中取出语义字段。</summary>
        /// <param name="packet">类型必须为 SR。</param>
        /// <param name="report">输出；失败时保持原值。</param>
        /// <returns>正文长度与报告块数一致时返回 true。</returns>
        [[nodiscard]] static bool ParseSenderReport(const RtcpPacket& packet,
                                                    RtcpSenderReport& report)
        {
            if (packet.Type != RtcpType::SenderReport)
            {
                return false;
            }
            const SizeType expected = 24 + static_cast<SizeType>(packet.Count) * 24;
            if (packet.Payload.size() != expected)
            {
                return false;
            }
            RtcpSenderReport parsed;
            const UInt8* body = packet.Payload.data();
            parsed.Ssrc = ReadUInt32(body);
            parsed.Sender.NtpTimestampHigh = ReadUInt32(body + 4);
            parsed.Sender.NtpTimestampLow = ReadUInt32(body + 8);
            parsed.Sender.RtpTimestamp = ReadUInt32(body + 12);
            parsed.Sender.PacketCount = ReadUInt32(body + 16);
            parsed.Sender.OctetCount = ReadUInt32(body + 20);
            for (SizeType index = 0; index < packet.Count; ++index)
            {
                parsed.Reports.push_back(
                    ReadReportBlock(body + 24 + index * 24));
            }
            report = std::move(parsed);
            return true;
        }

        /// <summary>构造一个 SR 报文。</summary>
        /// <param name="report">语义字段。</param>
        /// <param name="packet">输出；失败时保持原值。</param>
        /// <returns>报告块数量与累计丢失范围合法时返回 true。</returns>
        [[nodiscard]] static bool BuildSenderReport(const RtcpSenderReport& report,
                                                    RtcpPacket& packet)
        {
            if (report.Reports.size() > MaximumReports)
            {
                return false;
            }
            for (const RtcpReportBlock& block : report.Reports)
            {
                if (!IsCumulativeLostValid(block.CumulativeLost))
                {
                    return false;
                }
            }
            RtcpPacket built;
            built.Type = RtcpType::SenderReport;
            built.Count = static_cast<UInt8>(report.Reports.size());
            built.Payload.reserve(24 + report.Reports.size() * 24);
            AppendUInt32(built.Payload, report.Ssrc);
            AppendUInt32(built.Payload, report.Sender.NtpTimestampHigh);
            AppendUInt32(built.Payload, report.Sender.NtpTimestampLow);
            AppendUInt32(built.Payload, report.Sender.RtpTimestamp);
            AppendUInt32(built.Payload, report.Sender.PacketCount);
            AppendUInt32(built.Payload, report.Sender.OctetCount);
            for (const RtcpReportBlock& block : report.Reports)
            {
                WriteReportBlock(built.Payload, block);
            }
            packet = std::move(built);
            return true;
        }

        /// <summary>从 RR 报文中取出语义字段。</summary>
        /// <param name="packet">类型必须为 RR。</param>
        /// <param name="report">输出；失败时保持原值。</param>
        /// <returns>正文长度与报告块数一致时返回 true。</returns>
        [[nodiscard]] static bool ParseReceiverReport(const RtcpPacket& packet,
                                                      RtcpReceiverReport& report)
        {
            if (packet.Type != RtcpType::ReceiverReport)
            {
                return false;
            }
            const SizeType expected = 4 + static_cast<SizeType>(packet.Count) * 24;
            if (packet.Payload.size() != expected)
            {
                return false;
            }
            RtcpReceiverReport parsed;
            const UInt8* body = packet.Payload.data();
            parsed.Ssrc = ReadUInt32(body);
            for (SizeType index = 0; index < packet.Count; ++index)
            {
                parsed.Reports.push_back(ReadReportBlock(body + 4 + index * 24));
            }
            report = std::move(parsed);
            return true;
        }

        /// <summary>构造一个 RR 报文。</summary>
        /// <param name="report">语义字段。</param>
        /// <param name="packet">输出；失败时保持原值。</param>
        /// <returns>报告块数量与累计丢失范围合法时返回 true。</returns>
        [[nodiscard]] static bool BuildReceiverReport(
            const RtcpReceiverReport& report, RtcpPacket& packet)
        {
            if (report.Reports.size() > MaximumReports)
            {
                return false;
            }
            for (const RtcpReportBlock& block : report.Reports)
            {
                if (!IsCumulativeLostValid(block.CumulativeLost))
                {
                    return false;
                }
            }
            RtcpPacket built;
            built.Type = RtcpType::ReceiverReport;
            built.Count = static_cast<UInt8>(report.Reports.size());
            built.Payload.reserve(4 + report.Reports.size() * 24);
            AppendUInt32(built.Payload, report.Ssrc);
            for (const RtcpReportBlock& block : report.Reports)
            {
                WriteReportBlock(built.Payload, block);
            }
            packet = std::move(built);
            return true;
        }

    private:
        /// <summary>累计丢失是否落在 24 位有符号范围内。</summary>
        [[nodiscard]] static bool IsCumulativeLostValid(Int32 value) noexcept
        {
            return value >= -8388608 && value <= 8388607;
        }

        /// <summary>读一个报告块。</summary>
        [[nodiscard]] static RtcpReportBlock ReadReportBlock(
            const UInt8* data) noexcept
        {
            RtcpReportBlock block;
            block.Ssrc = ReadUInt32(data);
            block.FractionLost = data[4];
            UInt32 lost = (static_cast<UInt32>(data[5]) << 16)
                          | (static_cast<UInt32>(data[6]) << 8)
                          | static_cast<UInt32>(data[7]);
            if ((lost & 0x800000u) != 0)
            {
                lost |= 0xFF000000u;
            }
            block.CumulativeLost = static_cast<Int32>(lost);
            block.ExtendedHighestSequence = ReadUInt32(data + 8);
            block.Jitter = ReadUInt32(data + 12);
            block.LastSenderReport = ReadUInt32(data + 16);
            block.DelaySinceLastSenderReport = ReadUInt32(data + 20);
            return block;
        }

        /// <summary>写一个报告块。</summary>
        static void WriteReportBlock(std::vector<UInt8>& output,
                                     const RtcpReportBlock& block)
        {
            AppendUInt32(output, block.Ssrc);
            output.push_back(block.FractionLost);
            const UInt32 lost = static_cast<UInt32>(block.CumulativeLost)
                                & 0xFFFFFFu;
            output.push_back(static_cast<UInt8>(lost >> 16));
            output.push_back(static_cast<UInt8>(lost >> 8));
            output.push_back(static_cast<UInt8>(lost & 0xFF));
            AppendUInt32(output, block.ExtendedHighestSequence);
            AppendUInt32(output, block.Jitter);
            AppendUInt32(output, block.LastSenderReport);
            AppendUInt32(output, block.DelaySinceLastSenderReport);
        }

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
