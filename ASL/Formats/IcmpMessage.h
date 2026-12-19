#pragma once

// ============================================================================
//  ASL/Formats/IcmpMessage.h
//  ICMPv4 报文读写（Echo 请求/应答、目的不可达、超时）与校验和
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法报文返回空串。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>ICMP 报文。</summary>
    struct IcmpDocument
    {
        /// <summary>类型（0=应答，8=请求，3=不可达，11=超时）。</summary>
        UInt8 Type = 8;
        /// <summary>代码。</summary>
        UInt8 Code = 0;
        /// <summary>回显标识（Type 0/8）。</summary>
        UInt16 Identifier = 0;
        /// <summary>回显序号（Type 0/8）。</summary>
        UInt16 Sequence = 0;
        /// <summary>非回显报文的 32 位 rest-of-header 字段。</summary>
        UInt32 RestOfHeader = 0;
        /// <summary>负载字节。</summary>
        String Payload;
    };

    /// <summary>ICMPv4 编解码器。</summary>
    class IcmpMessage final
    {
    public:
        /// <summary>计算 ICMP 校验和（16 位反码求和）。</summary>
        [[nodiscard]] static UInt16 ComputeChecksum(StringView data)
        {
            UInt32 sum = 0;
            for (SizeType i = 0; i + 1 < data.Length(); i += 2)
            {
                sum += (static_cast<UInt32>(static_cast<unsigned char>(data[i])) << 8) |
                       static_cast<unsigned char>(data[i + 1]);
            }
            if (data.Length() % 2 != 0)
            {
                sum += static_cast<UInt32>(static_cast<unsigned char>(
                    data[data.Length() - 1])) << 8;
            }
            while ((sum >> 16) != 0) { sum = (sum & 0xFFFFu) + (sum >> 16); }
            return static_cast<UInt16>(~static_cast<UInt16>(sum));
        }

        /// <summary>解析 ICMP 报文并验证校验和；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, IcmpDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 8) { return Fail(error, "truncated ICMP header"); }
            if (ComputeChecksum(input) != 0)
            {
                return Fail(error, "checksum mismatch");
            }
            IcmpDocument packet;
            packet.Type = static_cast<UInt8>(input[0]);
            packet.Code = static_cast<UInt8>(input[1]);
            const UInt32 rest = ReadBE32(input, 4);
            if (packet.Type == 0 || packet.Type == 8)
            {
                packet.Identifier = static_cast<UInt16>(rest >> 16);
                packet.Sequence = static_cast<UInt16>(rest & 0xFFFFu);
            }
            else
            {
                packet.RestOfHeader = rest;
            }
            packet.Payload = String(input.SubView(8));
            output = std::move(packet);
            return true;
        }

        /// <summary>写出 ICMP 报文并重算校验和；非法报文返回空串。</summary>
        [[nodiscard]] static String Write(const IcmpDocument& packet)
        {
            if (packet.Payload.Length() > 65507) { return String(); }
            String output;
            output.PushBack(static_cast<char>(packet.Type));
            output.PushBack(static_cast<char>(packet.Code));
            output.PushBack('\0');
            output.PushBack('\0');
            const UInt32 rest = (packet.Type == 0 || packet.Type == 8)
                ? ((static_cast<UInt32>(packet.Identifier) << 16) | packet.Sequence)
                : packet.RestOfHeader;
            AppendBE32(rest, output);
            output.Append(packet.Payload);
            const UInt16 checksum = ComputeChecksum(StringView(output));
            output[2] = static_cast<char>((checksum >> 8) & 0xFFu);
            output[3] = static_cast<char>(checksum & 0xFFu);
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static UInt32 ReadBE32(StringView input, SizeType offset)
        {
            return (static_cast<UInt32>(static_cast<unsigned char>(input[offset])) << 24) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 1])) << 16) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 2])) << 8) |
                   static_cast<UInt32>(static_cast<unsigned char>(input[offset + 3]));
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
