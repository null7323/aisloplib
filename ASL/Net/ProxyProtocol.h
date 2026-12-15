#pragma once

// ============================================================================
//  ASL/Net/ProxyProtocol.h
//  HAProxy PROXY protocol v1 / v2（RFC 兼容的事实标准）
//
//  背景
//  --------------------------------------------------------------------------
//  反向代理转发连接时，后端需要知道真实客户端地址。PROXY protocol 在连接
//  最前面插入一小段头：
//    * v1：ASCII 单行 "PROXY TCP4 src dst sport dport\r\n"（最多 107 字节）；
//    * v2：12 字节签名 + 版本/命令 + 地址族 + 长度 + 二进制地址 + TLV。
//  本模块负责两种版本的构造与解析，不读取套接字（由调用方先读取头部）。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * v1 只支持 TCP4 / TCP6 / UNKNOWN；端口必须是 0..65535 的十进制；
//  * v2 签名固定 `\r\n\r\n\0\r\nQUIT\n`；命令 LOCAL/PROXY；
//  * v2 地址族：TCP4(0x11)、TCP6(0x21)、UNIX(0x31)、UDP4(0x12)、UDP6(0x22)；
//  * v2 长度字段是「地址块 + TLV」的总字节数；TLV 长度 2 字节大端；
//  * 解析要求输入恰好包含一条头（v1 到 CRLF、v2 到签名+length 结束）；
//  * 不校验 CRC32C TLV（只按原始 TLV 保留）。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Net
{
    /// <summary>PROXY 命令。</summary>
    enum class ProxyCommand : UInt8
    {
        /// <summary>枚举值 <c>Local</c>。</summary>
        Local = 0,
        /// <summary>枚举值 <c>Proxy</c>。</summary>
        Proxy = 1
    };

    /// <summary>v2 地址族/协议字节。</summary>
    enum class ProxyFamily : UInt8
    {
        /// <summary>枚举值 <c>Unspec</c>。</summary>
        Unspec = 0x00,
        /// <summary>枚举值 <c>Tcp4</c>。</summary>
        Tcp4 = 0x11,
        /// <summary>枚举值 <c>Udp4</c>。</summary>
        Udp4 = 0x12,
        /// <summary>枚举值 <c>Tcp6</c>。</summary>
        Tcp6 = 0x21,
        /// <summary>枚举值 <c>Udp6</c>。</summary>
        Udp6 = 0x22,
        /// <summary>枚举值 <c>Unix</c>。</summary>
        Unix = 0x31
    };

    /// <summary>地址块（IPv4 用前 4 字节，IPv6 用全部 16 字节）。</summary>
    struct ProxyAddress final
    {
        /// <summary>源地址。</summary>
        std::array<UInt8, 16> Source{};
        /// <summary>目标地址。</summary>
        std::array<UInt8, 16> Destination{};
        /// <summary>源端口。</summary>
        UInt16 SourcePort = 0;
        /// <summary>目标端口。</summary>
        UInt16 DestinationPort = 0;
        /// <summary>UNIX 套接字路径（仅 Unix 族）。</summary>
        std::string SourcePath;
        /// <summary>UNIX 目标路径。</summary>
        std::string DestinationPath;
    };

    /// <summary>v2 TLV。</summary>
    struct ProxyTlv final
    {
        /// <summary>类型。</summary>
        UInt8 Type = 0;
        /// <summary>值。</summary>
        std::vector<UInt8> Value;
    };

    /// <summary>PROXY 头。</summary>
    struct ProxyHeader final
    {
        /// <summary>LOCAL 表示连接来自本机（地址可忽略）。</summary>
        ProxyCommand Command = ProxyCommand::Proxy;
        /// <summary>地址族。</summary>
        ProxyFamily Family = ProxyFamily::Tcp4;
        /// <summary>地址与端口。</summary>
        ProxyAddress Address;
        /// <summary>v2 TLV 列表。</summary>
        std::vector<ProxyTlv> Tlvs;
    };

    /// <summary>PROXY protocol 编解码。</summary>
    class ProxyProtocol final
    {
    public:
        /// <summary>v1 允许的最大长度。</summary>
        static constexpr SizeType V1MaximumLength = 107;

        /// <summary>构造 <c>ProxyProtocol</c>：按参数初始化实例。</summary>
        ProxyProtocol() = delete;

        /// <summary>构造 v1 头（含 CRLF）。非法族/地址返回空。</summary>
        [[nodiscard]] static std::vector<UInt8> BuildV1(const ProxyHeader& header)
        {
            std::vector<UInt8> bytes;
            std::string line = "PROXY ";
            if (header.Command == ProxyCommand::Local
                || header.Family == ProxyFamily::Unspec)
            {
                line += "UNKNOWN\r\n";
                bytes.assign(line.begin(), line.end());
                return bytes;
            }
            if (header.Family != ProxyFamily::Tcp4
                && header.Family != ProxyFamily::Tcp6)
            {
                return bytes;
            }
            const bool ipv6 = header.Family == ProxyFamily::Tcp6;
            line += ipv6 ? "TCP6 " : "TCP4 ";
            line += FormatAddress(header.Address.Source, ipv6) + " ";
            line += FormatAddress(header.Address.Destination, ipv6) + " ";
            line += std::to_string(header.Address.SourcePort) + " ";
            line += std::to_string(header.Address.DestinationPort) + "\r\n";
            if (line.size() > V1MaximumLength)
            {
                return {};
            }
            bytes.assign(line.begin(), line.end());
            return bytes;
        }

        /// <summary>解析 v1；consumed 为到 CRLF（含）的字节数。</summary>
        [[nodiscard]] static bool ParseV1(const UInt8* data, SizeType size,
                                          ProxyHeader& header,
                                          SizeType& consumed) noexcept
        {
            header = ProxyHeader{};
            consumed = 0;
            if (data == nullptr || size < 6)
            {
                return false;
            }
            size_t end = 0;
            while (end + 1 < size)
            {
                if (data[end] == '\r' && data[end + 1] == '\n')
                {
                    break;
                }
                ++end;
            }
            if (end + 1 >= size || data[end] != '\r' || data[end + 1] != '\n')
            {
                return false;
            }
            consumed = end + 2;
            std::string line(reinterpret_cast<const char*>(data), end);
            if (line.compare(0, 6, "PROXY ") != 0)
            {
                return false;
            }
            const std::string rest = line.substr(6);
            if (rest == "UNKNOWN")
            {
                header.Command = ProxyCommand::Local;
                header.Family = ProxyFamily::Unspec;
                return true;
            }
            std::vector<std::string> parts;
            SizeType start = 0;
            for (SizeType index = 0; index <= rest.size(); ++index)
            {
                if (index == rest.size() || rest[index] == ' ')
                {
                    if (index > start)
                    {
                        parts.push_back(rest.substr(start, index - start));
                    }
                    start = index + 1;
                }
            }
            if (parts.size() != 5)
            {
                return false;
            }
            if (parts[0] == "TCP4")
            {
                header.Family = ProxyFamily::Tcp4;
            }
            else if (parts[0] == "TCP6")
            {
                header.Family = ProxyFamily::Tcp6;
            }
            else
            {
                return false;
            }
            const bool ipv6 = header.Family == ProxyFamily::Tcp6;
            if (!ParseAddress(parts[1], ipv6, header.Address.Source)
                || !ParseAddress(parts[2], ipv6, header.Address.Destination))
            {
                return false;
            }
            if (!ParsePort(parts[3], header.Address.SourcePort)
                || !ParsePort(parts[4], header.Address.DestinationPort))
            {
                return false;
            }
            header.Command = ProxyCommand::Proxy;
            return true;
        }

        /// <summary>构造 v2 头（含签名）。</summary>
        [[nodiscard]] static std::vector<UInt8> BuildV2(const ProxyHeader& header)
        {
            std::vector<UInt8> bytes;
            const std::array<UInt8, 12> signature = {
                '\r', '\n', '\r', '\n', 0x00, '\r', '\n', 'Q', 'U', 'I', 'T', '\n'};
            bytes.insert(bytes.end(), signature.begin(), signature.end());
            bytes.push_back(static_cast<UInt8>(
                0x20 | static_cast<UInt8>(header.Command)));
            const UInt8 family = static_cast<UInt8>(header.Family);
            bytes.push_back(family);
            std::vector<UInt8> body;
            switch (header.Family)
            {
            case ProxyFamily::Tcp4:
            case ProxyFamily::Udp4:
                body.insert(body.end(), header.Address.Source.begin(),
                            header.Address.Source.begin() + 4);
                body.insert(body.end(), header.Address.Destination.begin(),
                            header.Address.Destination.begin() + 4);
                AppendPort(body, header.Address.SourcePort);
                AppendPort(body, header.Address.DestinationPort);
                break;
            case ProxyFamily::Tcp6:
            case ProxyFamily::Udp6:
                body.insert(body.end(), header.Address.Source.begin(),
                            header.Address.Source.end());
                body.insert(body.end(), header.Address.Destination.begin(),
                            header.Address.Destination.end());
                AppendPort(body, header.Address.SourcePort);
                AppendPort(body, header.Address.DestinationPort);
                break;
            case ProxyFamily::Unix:
            {
                const SizeType sourceLength =
                    std::min(header.Address.SourcePath.size(), SizeType(108));
                const SizeType destinationLength =
                    std::min(header.Address.DestinationPath.size(), SizeType(108));
                body.insert(body.end(), header.Address.SourcePath.begin(),
                            header.Address.SourcePath.begin()
                                + static_cast<std::ptrdiff_t>(sourceLength));
                body.resize(108, 0);
                const SizeType base = 108;
                body.insert(body.end(), header.Address.DestinationPath.begin(),
                            header.Address.DestinationPath.begin()
                                + static_cast<std::ptrdiff_t>(destinationLength));
                body.resize(base + 108, 0);
                break;
            }
            default:
                break;
            }
            if (header.Command == ProxyCommand::Proxy)
            {
                for (const ProxyTlv& tlv : header.Tlvs)
                {
                    if (tlv.Value.size() > 0xFFFFu)
                    {
                        return {};
                    }
                    body.push_back(tlv.Type);
                    AppendPort(body, static_cast<UInt16>(tlv.Value.size()));
                    body.insert(body.end(), tlv.Value.begin(), tlv.Value.end());
                }
            }
            if (body.size() > 0xFFFFu)
            {
                return {};
            }
            AppendPort(bytes, static_cast<UInt16>(body.size()));
            bytes.insert(bytes.end(), body.begin(), body.end());
            return bytes;
        }

        /// <summary>解析 v2；consumed 为整条头长度。</summary>
        [[nodiscard]] static bool ParseV2(const UInt8* data, SizeType size,
                                          ProxyHeader& header,
                                          SizeType& consumed) noexcept
        {
            header = ProxyHeader{};
            consumed = 0;
            static const UInt8 signature[12] = {
                '\r', '\n', '\r', '\n', 0x00, '\r', '\n', 'Q', 'U', 'I', 'T', '\n'};
            if (data == nullptr || size < 16)
            {
                return false;
            }
            for (SizeType index = 0; index < 12; ++index)
            {
                if (data[index] != signature[index])
                {
                    return false;
                }
            }
            if ((data[12] >> 4) != 0x2)
            {
                return false;
            }
            const UInt8 command = data[12] & 0x0F;
            if (command > 1)
            {
                return false;
            }
            header.Command = static_cast<ProxyCommand>(command);
            header.Family = static_cast<ProxyFamily>(data[13]);
            const SizeType length = static_cast<SizeType>(
                (static_cast<UInt16>(data[14]) << 8) | data[15]);
            if (size != 16 + length)
            {
                return false;
            }
            SizeType offset = 16;
            switch (header.Family)
            {
            case ProxyFamily::Tcp4:
            case ProxyFamily::Udp4:
            {
                if (length < 12)
                {
                    return false;
                }
                for (SizeType index = 0; index < 4; ++index)
                {
                    header.Address.Source[index] = data[offset + index];
                    header.Address.Destination[index] = data[offset + 4 + index];
                }
                header.Address.SourcePort = ReadPort(data + offset + 8);
                header.Address.DestinationPort = ReadPort(data + offset + 10);
                offset += 12;
                break;
            }
            case ProxyFamily::Tcp6:
            case ProxyFamily::Udp6:
            {
                if (length < 36)
                {
                    return false;
                }
                for (SizeType index = 0; index < 16; ++index)
                {
                    header.Address.Source[index] = data[offset + index];
                    header.Address.Destination[index] = data[offset + 16 + index];
                }
                header.Address.SourcePort = ReadPort(data + offset + 32);
                header.Address.DestinationPort = ReadPort(data + offset + 34);
                offset += 36;
                break;
            }
            case ProxyFamily::Unix:
            {
                if (length < 216)
                {
                    return false;
                }
                header.Address.SourcePath.assign(
                    reinterpret_cast<const char*>(data + offset), 108);
                header.Address.SourcePath =
                    header.Address.SourcePath.c_str();  // 截到 NUL
                header.Address.DestinationPath.assign(
                    reinterpret_cast<const char*>(data + offset + 108), 108);
                header.Address.DestinationPath =
                    header.Address.DestinationPath.c_str();
                offset += 216;
                break;
            }
            case ProxyFamily::Unspec:
                break;
            default:
                return false;
            }
            while (offset < size)
            {
                if (size - offset < 3)
                {
                    return false;
                }
                ProxyTlv tlv;
                tlv.Type = data[offset];
                const SizeType valueSize = static_cast<SizeType>(
                    (static_cast<UInt16>(data[offset + 1]) << 8)
                    | data[offset + 2]);
                offset += 3;
                if (valueSize > size - offset)
                {
                    return false;
                }
                tlv.Value.assign(data + offset, data + offset + valueSize);
                offset += valueSize;
                header.Tlvs.push_back(std::move(tlv));
            }
            consumed = size;
            return offset == size;
        }

        /// <summary>输入是否以 v2 签名开头。</summary>
        [[nodiscard]] static bool HasV2Signature(const UInt8* data,
                                                 SizeType size) noexcept
        {
            static const UInt8 signature[12] = {
                '\r', '\n', '\r', '\n', 0x00, '\r', '\n', 'Q', 'U', 'I', 'T', '\n'};
            if (data == nullptr || size < 12)
            {
                return false;
            }
            for (SizeType index = 0; index < 12; ++index)
            {
                if (data[index] != signature[index])
                {
                    return false;
                }
            }
            return true;
        }

    private:
        /// <summary>IPv4 点分 / IPv6 十六进制格式化（v1）。</summary>
        [[nodiscard]] static std::string FormatAddress(
            const std::array<UInt8, 16>& address, bool ipv6)
        {
            std::string text;
            if (!ipv6)
            {
                for (SizeType index = 0; index < 4; ++index)
                {
                    if (index != 0)
                    {
                        text.push_back('.');
                    }
                    text += std::to_string(address[index]);
                }
                return text;
            }
            for (SizeType group = 0; group < 8; ++group)
            {
                if (group != 0)
                {
                    text.push_back(':');
                }
                const UInt32 value = (static_cast<UInt32>(address[group * 2]) << 8)
                                     | address[group * 2 + 1];
                static const char* digits = "0123456789abcdef";
                bool started = false;
                for (Int32 shift = 12; shift >= 0; shift -= 4)
                {
                    const UInt32 nibble = (value >> shift) & 0x0Fu;
                    if (nibble != 0 || started || shift == 0)
                    {
                        text.push_back(digits[nibble]);
                        started = true;
                    }
                }
            }
            return text;
        }

        /// <summary>解析 v1 地址（IPv4 点分 / IPv6 支持完整与 :: 压缩）。</summary>
        [[nodiscard]] static bool ParseAddress(const std::string& text,
                                               bool ipv6,
                                               std::array<UInt8, 16>& address) noexcept
        {
            address = std::array<UInt8, 16>{};
            if (!ipv6)
            {
                SizeType part = 0;
                SizeType value = 0;
                SizeType digits = 0;
                for (const char character : text)
                {
                    if (character == '.')
                    {
                        if (digits == 0 || part >= 3 || value > 255)
                        {
                            return false;
                        }
                        address[part++] = static_cast<UInt8>(value);
                        value = 0;
                        digits = 0;
                    }
                    else if (character >= '0' && character <= '9')
                    {
                        value = value * 10 + static_cast<SizeType>(character - '0');
                        ++digits;
                        if (digits > 3)
                        {
                            return false;
                        }
                    }
                    else
                    {
                        return false;
                    }
                }
                if (digits == 0 || part != 3 || value > 255)
                {
                    return false;
                }
                address[3] = static_cast<UInt8>(value);
                return true;
            }
            // 简化 IPv6：支持 "::" 压缩与完整 8 组。
            std::array<UInt16, 8> groups{};
            SizeType count = 0;
            SizeType compress = 8;
            SizeType index = 0;
            while (index < text.size())
            {
                if (text[index] == ':')
                {
                    if (index + 1 < text.size() && text[index + 1] == ':')
                    {
                        if (compress != 8)
                        {
                            return false;
                        }
                        compress = count;
                        index += 2;
                    }
                    else
                    {
                        ++index;
                        if (index >= text.size())
                        {
                            return false;
                        }
                    }
                    continue;
                }
                SizeType value = 0;
                SizeType digits = 0;
                while (index < text.size() && text[index] != ':')
                {
                    const char character = text[index];
                    SizeType digit = 0;
                    if (character >= '0' && character <= '9')
                    {
                        digit = static_cast<SizeType>(character - '0');
                    }
                    else if (character >= 'a' && character <= 'f')
                    {
                        digit = static_cast<SizeType>(character - 'a' + 10);
                    }
                    else if (character >= 'A' && character <= 'F')
                    {
                        digit = static_cast<SizeType>(character - 'A' + 10);
                    }
                    else
                    {
                        return false;
                    }
                    value = value * 16 + digit;
                    ++digits;
                    if (digits > 4)
                    {
                        return false;
                    }
                    ++index;
                }
                if (digits == 0 || count >= 8)
                {
                    return false;
                }
                groups[count++] = static_cast<UInt16>(value);
            }
            if (count < 8)
            {
                if (compress == 8)
                {
                    return false;
                }
                const SizeType move = 8 - count;
                for (SizeType slot = count; slot > compress; --slot)
                {
                    groups[slot + move - 1] = groups[slot - 1];
                }
                for (SizeType slot = 0; slot < move; ++slot)
                {
                    groups[compress + slot] = 0;
                }
            }
            else if (count != 8)
            {
                return false;
            }
            for (SizeType group = 0; group < 8; ++group)
            {
                address[group * 2] = static_cast<UInt8>((groups[group] >> 8) & 0xFF);
                address[group * 2 + 1] = static_cast<UInt8>(groups[group] & 0xFF);
            }
            return true;
        }

        /// <summary>十进制端口。</summary>
        [[nodiscard]] static bool ParsePort(const std::string& text,
                                            UInt16& port) noexcept
        {
            if (text.empty() || text.size() > 5)
            {
                return false;
            }
            SizeType value = 0;
            for (const char character : text)
            {
                if (character < '0' || character > '9')
                {
                    return false;
                }
                value = value * 10 + static_cast<SizeType>(character - '0');
            }
            if (value > 65535)
            {
                return false;
            }
            port = static_cast<UInt16>(value);
            return true;
        }

        /// <summary>大端写端口。</summary>
        static void AppendPort(std::vector<UInt8>& bytes, UInt16 value)
        {
            bytes.push_back(static_cast<UInt8>((value >> 8) & 0xFF));
            bytes.push_back(static_cast<UInt8>(value & 0xFF));
        }

        /// <summary>大端读端口。</summary>
        [[nodiscard]] static UInt16 ReadPort(const UInt8* data) noexcept
        {
            return static_cast<UInt16>(
                (static_cast<UInt16>(data[0]) << 8) | data[1]);
        }
    };
}  // namespace ASL::Net
