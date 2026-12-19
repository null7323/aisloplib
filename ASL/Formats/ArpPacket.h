#pragma once

// ============================================================================
//  ASL/Formats/ArpPacket.h
//  ARP（IPv4 over Ethernet）报文读写与地址文本转换
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法报文返回空串。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>ARP 报文。</summary>
    struct ArpDocument
    {
        /// <summary>硬件类型（1=Ethernet）。</summary>
        UInt16 HardwareType = 1;
        /// <summary>协议类型（0x0800=IPv4）。</summary>
        UInt16 ProtocolType = 0x0800;
        /// <summary>硬件地址长度（6）。</summary>
        UInt8 HardwareLength = 6;
        /// <summary>协议地址长度（4）。</summary>
        UInt8 ProtocolLength = 4;
        /// <summary>操作码（1=请求，2=应答）。</summary>
        UInt16 Operation = 1;
        /// <summary>发送方 MAC（6 字节）。</summary>
        String SenderHardware;
        /// <summary>发送方 IPv4（4 字节）。</summary>
        String SenderProtocol;
        /// <summary>目标 MAC（6 字节）。</summary>
        String TargetHardware;
        /// <summary>目标 IPv4（4 字节）。</summary>
        String TargetProtocol;
    };

    /// <summary>ARP 编解码器。</summary>
    class ArpPacket final
    {
    public:
        /// <summary>将 4 字节 IPv4 格式化为点分十进制。</summary>
        [[nodiscard]] static String FormatIpv4(StringView bytes)
        {
            if (bytes.Length() != 4) { return String(); }
            return String(std::to_string(static_cast<unsigned char>(bytes[0])).c_str()) +
                   String(".") +
                   String(std::to_string(static_cast<unsigned char>(bytes[1])).c_str()) +
                   String(".") +
                   String(std::to_string(static_cast<unsigned char>(bytes[2])).c_str()) +
                   String(".") +
                   String(std::to_string(static_cast<unsigned char>(bytes[3])).c_str());
        }

        /// <summary>解析点分十进制 IPv4 为 4 字节。</summary>
        [[nodiscard]] static bool ParseIpv4(StringView text, String& output)
        {
            String bytes;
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
                bytes.PushBack(static_cast<char>(value));
                if (dot == InvalidIndex)
                {
                    if (i != 3) { return false; }
                    break;
                }
                start = dot + 1;
            }
            if (bytes.Length() != 4) { return false; }
            output = std::move(bytes);
            return true;
        }

        /// <summary>解析 ARP 报文；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, ArpDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 28) { return Fail(error, "truncated ARP packet"); }
            ArpDocument packet;
            packet.HardwareType = ReadBE16(input, 0);
            packet.ProtocolType = ReadBE16(input, 2);
            packet.HardwareLength = static_cast<UInt8>(input[4]);
            packet.ProtocolLength = static_cast<UInt8>(input[5]);
            packet.Operation = ReadBE16(input, 6);
            if (packet.HardwareType != 1 || packet.ProtocolType != 0x0800 ||
                packet.HardwareLength != 6 || packet.ProtocolLength != 4 ||
                (packet.Operation != 1 && packet.Operation != 2))
            {
                return Fail(error, "unsupported ARP format");
            }
            if (input.Length() != 28) { return Fail(error, "trailing bytes"); }
            packet.SenderHardware = String(input.SubView(8, 6));
            packet.SenderProtocol = String(input.SubView(14, 4));
            packet.TargetHardware = String(input.SubView(18, 6));
            packet.TargetProtocol = String(input.SubView(24, 4));
            output = std::move(packet);
            return true;
        }

        /// <summary>写出 ARP 报文；非法报文返回空串。</summary>
        [[nodiscard]] static String Write(const ArpDocument& packet)
        {
            if (packet.HardwareType != 1 || packet.ProtocolType != 0x0800 ||
                packet.HardwareLength != 6 || packet.ProtocolLength != 4 ||
                (packet.Operation != 1 && packet.Operation != 2) ||
                packet.SenderHardware.Length() != 6 ||
                packet.SenderProtocol.Length() != 4 ||
                packet.TargetHardware.Length() != 6 ||
                packet.TargetProtocol.Length() != 4)
            {
                return String();
            }
            String output;
            AppendBE16(packet.HardwareType, output);
            AppendBE16(packet.ProtocolType, output);
            output.PushBack(static_cast<char>(packet.HardwareLength));
            output.PushBack(static_cast<char>(packet.ProtocolLength));
            AppendBE16(packet.Operation, output);
            output.Append(packet.SenderHardware);
            output.Append(packet.SenderProtocol);
            output.Append(packet.TargetHardware);
            output.Append(packet.TargetProtocol);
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

        static void AppendBE16(UInt16 value, String& output)
        {
            output.PushBack(static_cast<char>((value >> 8) & 0xFFu));
            output.PushBack(static_cast<char>(value & 0xFFu));
        }
    };
}  // namespace ASL::Formats
