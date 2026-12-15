#pragma once

// ============================================================================
//  ASL/Net/DhcpPacket.h
//  DHCPv4（RFC 2131）报文与选项编解码
//
//  背景
//  --------------------------------------------------------------------------
//  DHCP 报文复用 BOOTP 的 236 字节固定头，随后是 4 字节魔数
//  0x63825363 与 TLV 选项。固定头包含 op/htype/hlen/hops、事务号 xid、
//  秒数/标志、四个 IPv4 地址、16 字节客户端硬件地址、64 字节服务器名与
//  128 字节启动文件名。本模块只处理报文与选项结构，不实现租约状态机、
//  UDP 广播或中继逻辑。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 报文至少 240 字节（含魔数），最大 4096；op 只接受 1（请求）与 2（应答）；
//  * 选项长度 0..255，PAD(0) 跳过，END(255) 必须出现，END 之后只允许 PAD；
//  * 服务器名最长 63、启动文件名最长 127（保留结尾 NUL）；
//  * 输出不自动补齐到 BOOTP 的 300 字节最小长度；
//  * 地址与整数按网络字节序；选项顺序在解析与编码中保持。
// ============================================================================

#include "../Core/Types.h"

#include <array>
#include <cstddef>
#include <cstring>
#include <string>
#include <vector>

namespace ASL::Net
{
    /// <summary>DHCP 固定头与魔数长度。</summary>
    inline constexpr SizeType DhcpHeaderSize = 240;
    /// <summary>DHCP 报文最大长度。</summary>
    inline constexpr SizeType DhcpMaximumSize = 4096;

    /// <summary>DHCP 消息类型（选项 53）。</summary>
    enum class DhcpMessageType : UInt8
    {
        /// <summary>DISCOVER。</summary>
        Discover = 1,
        /// <summary>OFFER。</summary>
        Offer = 2,
        /// <summary>REQUEST。</summary>
        Request = 3,
        /// <summary>DECLINE。</summary>
        Decline = 4,
        /// <summary>ACK。</summary>
        Ack = 5,
        /// <summary>NAK。</summary>
        Nak = 6,
        /// <summary>RELEASE。</summary>
        Release = 7,
        /// <summary>INFORM。</summary>
        Inform = 8
    };

    /// <summary>一个 DHCP 选项。</summary>
    struct DhcpOption final
    {
        /// <summary>选项代码（1..254）。</summary>
        UInt8 Code = 0;
        /// <summary>选项值（0..255 字节）。</summary>
        std::vector<UInt8> Value;
    };

    /// <summary>一个 DHCP 报文。</summary>
    struct DhcpPacket final
    {
        /// <summary>操作码：1 请求，2 应答。</summary>
        UInt8 Op = 1;
        /// <summary>硬件类型（1 为以太网）。</summary>
        UInt8 HardwareType = 1;
        /// <summary>硬件地址长度（以太网为 6）。</summary>
        UInt8 HardwareLength = 6;
        /// <summary>中继跳数。</summary>
        UInt8 Hops = 0;
        /// <summary>事务标识。</summary>
        UInt32 TransactionId = 0;
        /// <summary>客户端已用秒数。</summary>
        UInt16 Seconds = 0;
        /// <summary>标志位（最高位为广播）。</summary>
        UInt16 Flags = 0;
        /// <summary>客户端地址。</summary>
        std::array<UInt8, 4> ClientAddress = {};
        /// <summary>分配给客户端的地址。</summary>
        std::array<UInt8, 4> YourAddress = {};
        /// <summary>下一跳服务器地址。</summary>
        std::array<UInt8, 4> ServerAddress = {};
        /// <summary>中继代理地址。</summary>
        std::array<UInt8, 4> GatewayAddress = {};
        /// <summary>客户端硬件地址（16 字节，前 HardwareLength 有效）。</summary>
        std::array<UInt8, 16> ClientHardware = {};
        /// <summary>服务器名（最多 63 字节）。</summary>
        std::string ServerName;
        /// <summary>启动文件名（最多 127 字节）。</summary>
        std::string BootFile;
        /// <summary>选项列表（不含 PAD/END）。</summary>
        std::vector<DhcpOption> Options;
    };

    /// <summary>DHCP 解析与编码。</summary>
    class DhcpCodec final
    {
    public:
        /// <summary>构造 <c>DhcpCodec</c>：按参数初始化实例。</summary>
        DhcpCodec() = delete;

        /// <summary>解析一个 DHCP 报文。</summary>
        /// <param name="data">报文起始地址。</param>
        /// <param name="size">可用字节数。</param>
        /// <param name="packet">输出；失败时保持原值。</param>
        /// <returns>结构完整且选项合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        DhcpPacket& packet)
        {
            if (data == nullptr || size < DhcpHeaderSize
                || size > DhcpMaximumSize)
            {
                return false;
            }
            if (data[0] != 1 && data[0] != 2)
            {
                return false;
            }
            if (data[2] > 16)
            {
                return false;
            }
            if (data[236] != 0x63 || data[237] != 0x82
                || data[238] != 0x53 || data[239] != 0x63)
            {
                return false;
            }
            DhcpPacket parsed;
            parsed.Op = data[0];
            parsed.HardwareType = data[1];
            parsed.HardwareLength = data[2];
            parsed.Hops = data[3];
            parsed.TransactionId = ReadUInt32(data + 4);
            parsed.Seconds = ReadUInt16(data + 8);
            parsed.Flags = ReadUInt16(data + 10);
            for (SizeType index = 0; index < 4; ++index)
            {
                parsed.ClientAddress[index] = data[12 + index];
                parsed.YourAddress[index] = data[16 + index];
                parsed.ServerAddress[index] = data[20 + index];
                parsed.GatewayAddress[index] = data[24 + index];
            }
            for (SizeType index = 0; index < 16; ++index)
            {
                parsed.ClientHardware[index] = data[28 + index];
            }
            parsed.ServerName = ReadCString(data + 44, 64);
            parsed.BootFile = ReadCString(data + 108, 128);

            SizeType offset = DhcpHeaderSize;
            bool endSeen = false;
            while (offset < size)
            {
                const UInt8 code = data[offset];
                ++offset;
                if (code == 0)
                {
                    continue;
                }
                if (code == 255)
                {
                    endSeen = true;
                    break;
                }
                if (offset >= size)
                {
                    return false;
                }
                const SizeType length = data[offset];
                ++offset;
                if (length > size - offset)
                {
                    return false;
                }
                DhcpOption option;
                option.Code = code;
                option.Value.assign(data + offset, data + offset + length);
                parsed.Options.push_back(std::move(option));
                offset += length;
            }
            if (!endSeen)
            {
                return false;
            }
            while (offset < size)
            {
                if (data[offset] != 0)
                {
                    return false;
                }
                ++offset;
            }
            packet = std::move(parsed);
            return true;
        }

        /// <summary>编码一个 DHCP 报文。</summary>
        /// <param name="packet">报文内容。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>字段与选项合法时返回 true。</returns>
        [[nodiscard]] static bool Write(const DhcpPacket& packet,
                                        std::vector<UInt8>& output)
        {
            output.clear();
            if (packet.Op != 1 && packet.Op != 2)
            {
                return false;
            }
            if (packet.HardwareLength > 16
                || packet.ServerName.size() > 63
                || packet.BootFile.size() > 127)
            {
                return false;
            }
            SizeType total = DhcpHeaderSize;
            for (const DhcpOption& option : packet.Options)
            {
                if (option.Code == 0 || option.Code == 255
                    || option.Value.size() > 255)
                {
                    return false;
                }
                total += option.Value.size() + 2;
            }
            if (total + 1 > DhcpMaximumSize)
            {
                return false;
            }
            output.assign(DhcpHeaderSize, 0);
            output[0] = packet.Op;
            output[1] = packet.HardwareType;
            output[2] = packet.HardwareLength;
            output[3] = packet.Hops;
            WriteUInt32(output.data() + 4, packet.TransactionId);
            WriteUInt16(output.data() + 8, packet.Seconds);
            WriteUInt16(output.data() + 10, packet.Flags);
            for (SizeType index = 0; index < 4; ++index)
            {
                output[12 + index] = packet.ClientAddress[index];
                output[16 + index] = packet.YourAddress[index];
                output[20 + index] = packet.ServerAddress[index];
                output[24 + index] = packet.GatewayAddress[index];
            }
            for (SizeType index = 0; index < 16; ++index)
            {
                output[28 + index] = packet.ClientHardware[index];
            }
            std::memcpy(output.data() + 44, packet.ServerName.data(),
                        packet.ServerName.size());
            std::memcpy(output.data() + 108, packet.BootFile.data(),
                        packet.BootFile.size());
            output[236] = 0x63;
            output[237] = 0x82;
            output[238] = 0x53;
            output[239] = 0x63;
            for (const DhcpOption& option : packet.Options)
            {
                output.push_back(option.Code);
                output.push_back(static_cast<UInt8>(option.Value.size()));
                output.insert(output.end(), option.Value.begin(),
                              option.Value.end());
            }
            output.push_back(255);
            return true;
        }

        /// <summary>查找第一个指定代码的选项。</summary>
        /// <param name="packet">报文。</param>
        /// <param name="code">选项代码。</param>
        /// <param name="option">输出指针；未找到时保持原值。</param>
        /// <returns>找到时返回 true。</returns>
        [[nodiscard]] static bool FindOption(const DhcpPacket& packet,
                                             UInt8 code,
                                             const DhcpOption*& option)
        {
            for (const DhcpOption& candidate : packet.Options)
            {
                if (candidate.Code == code)
                {
                    option = &candidate;
                    return true;
                }
            }
            return false;
        }

        /// <summary>读取消息类型（选项 53）。</summary>
        /// <param name="packet">报文。</param>
        /// <param name="type">输出消息类型。</param>
        /// <returns>选项存在且长度为 1 时返回 true。</returns>
        [[nodiscard]] static bool FindMessageType(const DhcpPacket& packet,
                                                  DhcpMessageType& type)
        {
            const DhcpOption* option = nullptr;
            if (!FindOption(packet, 53, option) || option->Value.size() != 1)
            {
                return false;
            }
            type = static_cast<DhcpMessageType>(option->Value[0]);
            return true;
        }

        /// <summary>读取 4 字节地址选项。</summary>
        /// <param name="packet">报文。</param>
        /// <param name="code">选项代码。</param>
        /// <param name="address">输出地址。</param>
        /// <returns>选项存在且长度为 4 时返回 true。</returns>
        [[nodiscard]] static bool FindAddress(const DhcpPacket& packet,
                                              UInt8 code,
                                              std::array<UInt8, 4>& address)
        {
            const DhcpOption* option = nullptr;
            if (!FindOption(packet, code, option) || option->Value.size() != 4)
            {
                return false;
            }
            for (SizeType index = 0; index < 4; ++index)
            {
                address[index] = option->Value[index];
            }
            return true;
        }

        /// <summary>追加一个选项。</summary>
        /// <param name="packet">报文。</param>
        /// <param name="code">选项代码（1..254）。</param>
        /// <param name="value">选项值（最多 255 字节）。</param>
        /// <returns>代码与长度合法时返回 true。</returns>
        [[nodiscard]] static bool AddOption(DhcpPacket& packet, UInt8 code,
                                            std::vector<UInt8> value)
        {
            if (code == 0 || code == 255 || value.size() > 255)
            {
                return false;
            }
            DhcpOption option;
            option.Code = code;
            option.Value = std::move(value);
            packet.Options.push_back(std::move(option));
            return true;
        }

        /// <summary>追加一个地址选项。</summary>
        /// <param name="packet">报文。</param>
        /// <param name="code">选项代码（1..254）。</param>
        /// <param name="address">4 字节地址。</param>
        /// <returns>代码合法时返回 true。</returns>
        [[nodiscard]] static bool AddAddress(DhcpPacket& packet, UInt8 code,
                                             const std::array<UInt8, 4>& address)
        {
            return AddOption(packet, code,
                             {address[0], address[1], address[2], address[3]});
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

        /// <summary>写大端 16 位。</summary>
        static void WriteUInt16(UInt8* data, UInt16 value) noexcept
        {
            data[0] = static_cast<UInt8>(value >> 8);
            data[1] = static_cast<UInt8>(value);
        }

        /// <summary>写大端 32 位。</summary>
        static void WriteUInt32(UInt8* data, UInt32 value) noexcept
        {
            data[0] = static_cast<UInt8>(value >> 24);
            data[1] = static_cast<UInt8>(value >> 16);
            data[2] = static_cast<UInt8>(value >> 8);
            data[3] = static_cast<UInt8>(value);
        }

        /// <summary>从定长字段读取 NUL 结尾字符串。</summary>
        [[nodiscard]] static std::string ReadCString(const UInt8* data,
                                                     SizeType length)
        {
            SizeType end = 0;
            while (end < length && data[end] != 0)
            {
                ++end;
            }
            return std::string(reinterpret_cast<const char*>(data), end);
        }
    };
}  // namespace ASL::Net
