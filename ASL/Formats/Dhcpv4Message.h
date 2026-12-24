#pragma once

// ============================================================================
//  ASL/Formats/Dhcpv4Message.h
//  DHCPv4 报文读写（RFC 2131 固定头 + magic cookie + TLV 选项）
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法报文返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>DHCP 选项。</summary>
    struct DhcpOption
    {
        /// <summary>选项码（53=消息类型，12=主机名，50=请求 IP，54=服务器标识）。</summary>
        UInt8 Code = 0;
        /// <summary>选项数据字节。</summary>
        String Data;
    };

    /// <summary>DHCPv4 报文。</summary>
    struct DhcpDocument
    {
        /// <summary>操作（1=BOOTREQUEST，2=BOOTREPLY）。</summary>
        UInt8 Op = 1;
        /// <summary>硬件类型（1=Ethernet）。</summary>
        UInt8 HardwareType = 1;
        /// <summary>硬件地址长度（6）。</summary>
        UInt8 HardwareLength = 6;
        /// <summary>跳数。</summary>
        UInt8 Hops = 0;
        /// <summary>事务标识。</summary>
        UInt32 TransactionId = 0;
        /// <summary>秒数。</summary>
        UInt16 Seconds = 0;
        /// <summary>标志位。</summary>
        UInt16 Flags = 0;
        /// <summary>客户端地址（点分十进制，可空）。</summary>
        String ClientAddress;
        /// <summary>分配地址（点分十进制，可空）。</summary>
        String YourAddress;
        /// <summary>服务器地址（点分十进制，可空）。</summary>
        String ServerAddress;
        /// <summary>网关地址（点分十进制，可空）。</summary>
        String GatewayAddress;
        /// <summary>客户端硬件地址（6 字节）。</summary>
        String ClientHardware;
        /// <summary>服务器主机名（sname 原始文本）。</summary>
        String ServerName;
        /// <summary>启动文件名（file 原始文本）。</summary>
        String BootFile;
        /// <summary>选项列表。</summary>
        Collections::List<DhcpOption> Options;
    };

    /// <summary>DHCPv4 编解码器。</summary>
    class Dhcpv4Message final
    {
    public:
        /// <summary>解析 DHCPv4 报文；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, DhcpDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 240) { return Fail(error, "truncated DHCP packet"); }
            if (ReadBE32(input, 236) != 0x63825363u)
            {
                return Fail(error, "invalid magic cookie");
            }
            DhcpDocument packet;
            packet.Op = static_cast<UInt8>(input[0]);
            packet.HardwareType = static_cast<UInt8>(input[1]);
            packet.HardwareLength = static_cast<UInt8>(input[2]);
            packet.Hops = static_cast<UInt8>(input[3]);
            if ((packet.Op != 1 && packet.Op != 2) || packet.HardwareType != 1 ||
                packet.HardwareLength != 6)
            {
                return Fail(error, "unsupported DHCP header");
            }
            packet.TransactionId = ReadBE32(input, 4);
            packet.Seconds = ReadBE16(input, 8);
            packet.Flags = ReadBE16(input, 10);
            if (!ParseAddress(input.SubView(12, 4), packet.ClientAddress, true) ||
                !ParseAddress(input.SubView(16, 4), packet.YourAddress, true) ||
                !ParseAddress(input.SubView(20, 4), packet.ServerAddress, true) ||
                !ParseAddress(input.SubView(24, 4), packet.GatewayAddress, true))
            {
                return Fail(error, "invalid address field");
            }
            packet.ClientHardware = String(input.SubView(28, 6));
            SizeType nameLength = 0;
            while (nameLength < 64 && input[44 + nameLength] != '\0') { ++nameLength; }
            packet.ServerName = String(input.SubView(44, nameLength));
            SizeType fileLength = 0;
            while (fileLength < 128 && input[108 + fileLength] != '\0') { ++fileLength; }
            packet.BootFile = String(input.SubView(108, fileLength));
            SizeType pos = 240;
            const SizeType inputLength = input.Length();
            while (pos < inputLength)
            {
                const UInt8 code = static_cast<UInt8>(input[pos++]);
                if (code == 0) { continue; }
                if (code == 255) { break; }
                if (pos >= input.Length()) { return Fail(error, "truncated option length"); }
                const UInt8 length = static_cast<UInt8>(input[pos++]);
                if (length > input.Length() - pos)
                {
                    return Fail(error, "option overflow");
                }
                DhcpOption option;
                option.Code = code;
                option.Data = String(input.SubView(pos, length));
                pos += length;
                packet.Options.PushBack(std::move(option));
            }
            output = std::move(packet);
            return true;
        }

        /// <summary>写出 DHCPv4 报文；非法报文返回空串。</summary>
        [[nodiscard]] static String Write(const DhcpDocument& packet)
        {
            if ((packet.Op != 1 && packet.Op != 2) || packet.HardwareType != 1 ||
                packet.HardwareLength != 6 || packet.ClientHardware.Length() != 6 ||
                packet.ServerName.Length() > 64 || packet.BootFile.Length() > 128)
            {
                return String();
            }
            String output;
            output.PushBack(static_cast<char>(packet.Op));
            output.PushBack(static_cast<char>(packet.HardwareType));
            output.PushBack(static_cast<char>(packet.HardwareLength));
            output.PushBack(static_cast<char>(packet.Hops));
            AppendBE32(packet.TransactionId, output);
            AppendBE16(packet.Seconds, output);
            AppendBE16(packet.Flags, output);
            if (!AppendAddress(packet.ClientAddress, output) ||
                !AppendAddress(packet.YourAddress, output) ||
                !AppendAddress(packet.ServerAddress, output) ||
                !AppendAddress(packet.GatewayAddress, output))
            {
                return String();
            }
            output.Append(packet.ClientHardware);
            output.Append(String(10, '\0'));
            output.Append(packet.ServerName);
            output.Append(String(64 - packet.ServerName.Length(), '\0'));
            output.Append(packet.BootFile);
            output.Append(String(128 - packet.BootFile.Length(), '\0'));
            AppendBE32(0x63825363u, output);
            for (SizeType i = 0; i < packet.Options.Count(); ++i)
            {
                const DhcpOption& option = packet.Options[i];
                if (option.Code == 0 || option.Code == 255 || option.Data.Length() > 255)
                {
                    return String();
                }
                output.PushBack(static_cast<char>(option.Code));
                output.PushBack(static_cast<char>(option.Data.Length()));
                output.Append(option.Data);
            }
            output.PushBack(static_cast<char>(255));
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static bool ParseAddress(StringView bytes, String& output,
                                               bool allowZero)
        {
            if (bytes.Length() != 4) { return false; }
            if (!allowZero && bytes[0] == 0 && bytes[1] == 0 && bytes[2] == 0 &&
                bytes[3] == 0)
            {
                return false;
            }
            output = String(std::to_string(static_cast<unsigned char>(bytes[0])).c_str()) +
                     String(".") +
                     String(std::to_string(static_cast<unsigned char>(bytes[1])).c_str()) +
                     String(".") +
                     String(std::to_string(static_cast<unsigned char>(bytes[2])).c_str()) +
                     String(".") +
                     String(std::to_string(static_cast<unsigned char>(bytes[3])).c_str());
            return true;
        }

        [[nodiscard]] static bool AppendAddress(StringView text, String& output)
        {
            if (text.IsEmpty())
            {
                output.Append(String(4, '\0'));
                return true;
            }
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
                if (dot == InvalidIndex)
                {
                    if (i != 3) { return false; }
                    break;
                }
                start = dot + 1;
            }
            return true;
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
