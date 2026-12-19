#pragma once

// ============================================================================
//  ASL/Formats/TcpSegment.h
//  TCP 段读写（20–60 字节头、选项、伪首部校验和）
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法段返回空串。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>TCP 段。</summary>
    struct TcpDocument
    {
        /// <summary>源端口。</summary>
        UInt16 SourcePort = 0;
        /// <summary>目的端口。</summary>
        UInt16 DestinationPort = 0;
        /// <summary>序列号。</summary>
        UInt32 SequenceNumber = 0;
        /// <summary>确认号。</summary>
        UInt32 AcknowledgmentNumber = 0;
        /// <summary>8 位标志（CWR/ECE/URG/ACK/PSH/RST/SYN/FIN）。</summary>
        UInt8 Flags = 0x02;
        /// <summary>窗口大小。</summary>
        UInt16 WindowSize = 65535;
        /// <summary>紧急指针。</summary>
        UInt16 UrgentPointer = 0;
        /// <summary>选项字节（长度须为 4 的倍数，最多 40）。</summary>
        String Options;
        /// <summary>负载数据。</summary>
        String Payload;
        /// <summary>源 IPv4 地址（4 字节原始值，用于校验和；为空则校验和置 0）。</summary>
        String SourceAddress;
        /// <summary>目的 IPv4 地址（4 字节原始值，用于校验和）。</summary>
        String DestinationAddress;
    };

    /// <summary>TCP 段编解码器。</summary>
    class TcpSegment final
    {
    public:
        /// <summary>计算含 IPv4 伪首部的 TCP 校验和。</summary>
        [[nodiscard]] static UInt16 ComputeChecksum(StringView sourceAddress,
                                                    StringView destinationAddress,
                                                    StringView segment)
        {
            UInt32 sum = 0;
            if (sourceAddress.Length() == 4) { sum += SumBytes(sourceAddress); }
            if (destinationAddress.Length() == 4) { sum += SumBytes(destinationAddress); }
            sum += 6;
            sum += static_cast<UInt32>(segment.Length());
            sum += SumBytes(segment);
            while ((sum >> 16) != 0) { sum = (sum & 0xFFFFu) + (sum >> 16); }
            return static_cast<UInt16>(~static_cast<UInt16>(sum));
        }

        /// <summary>解析 TCP 段（不校验校验和）；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, TcpDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 20) { return Fail(error, "truncated TCP header"); }
            const SizeType headerLength = static_cast<SizeType>(input[12] >> 4) * 4;
            if (headerLength < 20 || headerLength > input.Length() || headerLength > 60)
            {
                return Fail(error, "invalid data offset");
            }
            TcpDocument segment;
            segment.SourcePort = ReadBE16(input, 0);
            segment.DestinationPort = ReadBE16(input, 2);
            segment.SequenceNumber = ReadBE32(input, 4);
            segment.AcknowledgmentNumber = ReadBE32(input, 8);
            segment.Flags = static_cast<UInt8>(input[13]);
            segment.WindowSize = ReadBE16(input, 14);
            segment.UrgentPointer = ReadBE16(input, 18);
            segment.Options = String(input.SubView(20, headerLength - 20));
            segment.Payload = String(input.SubView(headerLength));
            output = std::move(segment);
            return true;
        }

        /// <summary>验证 TCP 段校验和（需要源/目的 IPv4 原始字节）。</summary>
        [[nodiscard]] static bool VerifyChecksum(StringView sourceAddress,
                                                 StringView destinationAddress,
                                                 StringView segment)
        {
            if (segment.Length() < 20 || sourceAddress.Length() != 4 ||
                destinationAddress.Length() != 4)
            {
                return false;
            }
            return ComputeChecksum(sourceAddress, destinationAddress, segment) == 0;
        }

        /// <summary>写出 TCP 段并计算校验和（缺少地址时校验和为 0）；非法段返回空串。</summary>
        [[nodiscard]] static String Write(const TcpDocument& segment)
        {
            if (segment.Options.Length() % 4 != 0 || segment.Options.Length() > 40 ||
                segment.Payload.Length() > 65515)
            {
                return String();
            }
            const SizeType headerLength = 20 + segment.Options.Length();
            String output;
            AppendBE16(segment.SourcePort, output);
            AppendBE16(segment.DestinationPort, output);
            AppendBE32(segment.SequenceNumber, output);
            AppendBE32(segment.AcknowledgmentNumber, output);
            output.PushBack(static_cast<char>((headerLength / 4) << 4));
            output.PushBack(static_cast<char>(segment.Flags));
            AppendBE16(segment.WindowSize, output);
            AppendBE16(0, output);
            AppendBE16(segment.UrgentPointer, output);
            output.Append(segment.Options);
            output.Append(segment.Payload);
            if (segment.SourceAddress.Length() == 4 &&
                segment.DestinationAddress.Length() == 4)
            {
                const UInt16 checksum = ComputeChecksum(
                    StringView(segment.SourceAddress),
                    StringView(segment.DestinationAddress), StringView(output));
                output[16] = static_cast<char>((checksum >> 8) & 0xFFu);
                output[17] = static_cast<char>(checksum & 0xFFu);
            }
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static UInt32 SumBytes(StringView data)
        {
            UInt32 sum = 0;
            SizeType i = 0;
            for (; i + 1 < data.Length(); i += 2)
            {
                sum += (static_cast<UInt32>(static_cast<unsigned char>(data[i])) << 8) |
                       static_cast<unsigned char>(data[i + 1]);
            }
            if (i < data.Length())
            {
                sum += static_cast<UInt32>(static_cast<unsigned char>(data[i])) << 8;
            }
            return sum;
        }

        [[nodiscard]] static UInt16 ReadBE16(StringView input, SizeType offset)
        {
            return static_cast<UInt16>(
                (static_cast<UInt16>(static_cast<unsigned char>(input[offset])) << 8) |
                static_cast<unsigned char>(input[offset + 1]));
        }

        [[nodiscard]] static UInt32 ReadBE32(StringView input, SizeType offset)
        {
            return (static_cast<UInt32>(static_cast<unsigned char>(input[offset])) << 24) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 1])) << 16) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 2])) << 8) |
                   static_cast<UInt32>(static_cast<unsigned char>(input[offset + 3]));
        }

        static void AppendBE16(UInt16 value, String& output)
        {
            output.PushBack(static_cast<char>((value >> 8) & 0xFFu));
            output.PushBack(static_cast<char>(value & 0xFFu));
        }

        static void AppendBE32(UInt32 value, String& output)
        {
            for (SizeType shift = 24; ; shift -= 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
                if (shift == 0) { break; }
            }
        }
    };
}  // namespace ASL::Formats
