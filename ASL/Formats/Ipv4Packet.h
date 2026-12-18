#pragma once

// ============================================================================
//  ASL/Formats/Ipv4Packet.h
//  IPv4 数据包（RFC 791）读写与首部校验和校验
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法报文返回空串。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>IPv4 数据包。</summary>
    struct Ipv4Document
    {
        /// <summary>区分服务字段（DSCP/ECN）。</summary>
        UInt8 DifferentiatedServices = 0;
        /// <summary>总长度（含首部与负载）。</summary>
        UInt16 TotalLength = 0;
        /// <summary>标识。</summary>
        UInt16 Identification = 0;
        /// <summary>3 位标志与 13 位片偏移合并值。</summary>
        UInt16 FlagsAndOffset = 0;
        /// <summary>生存时间。</summary>
        UInt8 TimeToLive = 64;
        /// <summary>协议号（6=TCP，17=UDP）。</summary>
        UInt8 Protocol = 0;
        /// <summary>首部校验和（写出时重算）。</summary>
        UInt16 HeaderChecksum = 0;
        /// <summary>源 IP 点分十进制。</summary>
        String SourceAddress;
        /// <summary>目的 IP 点分十进制。</summary>
        String DestinationAddress;
        /// <summary>IP 选项原始字节。</summary>
        String Options;
        /// <summary>负载字节。</summary>
        String Payload;
    };

    /// <summary>IPv4 数据包编解码器。</summary>
    class Ipv4Packet final
    {
    public:
        /// <summary>计算 IPv4 首部的 Internet 校验和（大端 16 位反码求和）。</summary>
        [[nodiscard]] static UInt16 ComputeChecksum(StringView header)
        {
            UInt32 sum = 0;
            for (SizeType i = 0; i + 1 < header.Length(); i += 2)
            {
                sum += (static_cast<UInt32>(static_cast<unsigned char>(header[i])) << 8) |
                       static_cast<unsigned char>(header[i + 1]);
            }
            if (header.Length() % 2 != 0)
            {
                sum += static_cast<UInt32>(static_cast<unsigned char>(
                    header[header.Length() - 1])) << 8;
            }
            while ((sum >> 16) != 0) { sum = (sum & 0xFFFFu) + (sum >> 16); }
            return static_cast<UInt16>(~static_cast<UInt16>(sum));
        }

        /// <summary>解析 IPv4 报文并校验首部校验和；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, Ipv4Document& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 20) { return Fail(error, "truncated IPv4 header"); }
            const UInt8 first = static_cast<UInt8>(input[0]);
            if ((first >> 4) != 4) { return Fail(error, "invalid IP version"); }
            const SizeType headerLength = static_cast<SizeType>(first & 0x0Fu) * 4;
            if (headerLength < 20 || headerLength > input.Length())
            {
                return Fail(error, "invalid IHL");
            }
            const UInt16 totalLength = ReadBE16(input, 2);
            if (totalLength < headerLength || totalLength > input.Length() ||
                totalLength != input.Length())
            {
                return Fail(error, "invalid total length");
            }
            const UInt16 checksum = ReadBE16(input, 10);
            if (ComputeChecksum(input.SubView(0, headerLength)) != 0)
            {
                return Fail(error, "checksum mismatch");
            }
            Ipv4Document packet;
            packet.DifferentiatedServices = static_cast<UInt8>(input[1]);
            packet.TotalLength = totalLength;
            packet.Identification = ReadBE16(input, 4);
            packet.FlagsAndOffset = ReadBE16(input, 6);
            packet.TimeToLive = static_cast<UInt8>(input[8]);
            packet.Protocol = static_cast<UInt8>(input[9]);
            packet.HeaderChecksum = checksum;
            packet.SourceAddress = FormatAddress(input.SubView(12, 4));
            packet.DestinationAddress = FormatAddress(input.SubView(16, 4));
            packet.Options = String(input.SubView(20, headerLength - 20));
            packet.Payload = String(input.SubView(headerLength));
            output = std::move(packet);
            return true;
        }

        /// <summary>写出 IPv4 报文并重算首部校验和；非法报文返回空串。</summary>
        [[nodiscard]] static String Write(const Ipv4Document& packet)
        {
            if (packet.Options.Length() % 4 != 0 || packet.Options.Length() > 40)
            {
                return String();
            }
            const SizeType headerLength = 20 + packet.Options.Length();
            const SizeType total = headerLength + packet.Payload.Length();
            if (total > 0xFFFFu || packet.TimeToLive == 0 ||
                packet.TotalLength != 0 && packet.TotalLength != total)
            {
                return String();
            }
            String output;
            output.PushBack(static_cast<char>(0x40 | (headerLength / 4)));
            output.PushBack(static_cast<char>(packet.DifferentiatedServices));
            AppendBE16(output, static_cast<UInt16>(total));
            AppendBE16(output, packet.Identification);
            AppendBE16(output, packet.FlagsAndOffset);
            output.PushBack(static_cast<char>(packet.TimeToLive));
            output.PushBack(static_cast<char>(packet.Protocol));
            AppendBE16(output, 0);
            if (!WriteAddress(packet.SourceAddress, output) ||
                !WriteAddress(packet.DestinationAddress, output))
            {
                return String();
            }
            output.Append(packet.Options);
            const UInt16 checksum = ComputeChecksum(StringView(output));
            output[10] = static_cast<char>((checksum >> 8) & 0xFFu);
            output[11] = static_cast<char>(checksum & 0xFFu);
            output.Append(packet.Payload);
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

        [[nodiscard]] static String FormatAddress(StringView bytes)
        {
            return String(std::to_string(static_cast<unsigned char>(bytes[0])).c_str()) +
                   String(".") +
                   String(std::to_string(static_cast<unsigned char>(bytes[1])).c_str()) +
                   String(".") +
                   String(std::to_string(static_cast<unsigned char>(bytes[2])).c_str()) +
                   String(".") +
                   String(std::to_string(static_cast<unsigned char>(bytes[3])).c_str());
        }

        [[nodiscard]] static bool WriteAddress(StringView text, String& output)
        {
            SizeType start = 0;
            for (int i = 0; i < 4; ++i)
            {
                const SizeType dot = text.IndexOf('.', start);
                const StringView part = dot == InvalidIndex
                    ? text.SubView(start) : text.SubView(start, dot - start);
                if (part.IsEmpty() || part.Length() > 3) { return false; }
                int value = 0;
                for (SizeType k = 0; k < part.Length(); ++k)
                {
                    if (part[k] < '0' || part[k] > '9') { return false; }
                    value = value * 10 + (part[k] - '0');
                }
                if (value > 255) { return false; }
                output.PushBack(static_cast<char>(value));
                if (dot == InvalidIndex) { return i == 3; }
                start = dot + 1;
            }
            return false;
        }
    };
}  // namespace ASL::Formats
