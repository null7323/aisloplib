#pragma once

// ============================================================================
//  ASL/Net/Socks5.h
//  SOCKS5（RFC 1928 / 1929）握手与请求/应答编解码
//
//  背景
//  --------------------------------------------------------------------------
//  Net/ 已有 HTTP、WebSocket、MQTT 等应用层协议，但代理协商层缺失。SOCKS5
//  的报文都很短，出错大多来自长度前缀、域名的 1 字节长度、端口大端序与
//  IPv6 的 16 字节地址。本模块把每条消息的构造/解析集中到一处，便于用
//  抓包字节逐字节对拍。
//
//  消息形态
//  --------------------------------------------------------------------------
//  问候       ：VER(5) NMETHODS METHODS...
//  方法选择   ：VER(5) METHOD
//  用户名密码 ：VER(1) ULEN USER PLEN PASS
//  请求       ：VER(5) CMD RSV(0) ATYP ADDR PORT(大端)
//  应答       ：VER(5) REP RSV(0) ATYP ADDR PORT(大端)
//  ATYP：1=IPv4(4 字节)、3=域名(1 字节长度 + 内容)、4=IPv6(16 字节)。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * Build 失败返回空 vector；Parse 要求字节数**恰好**等于消息长度，
//    多余字节视为失败（流式场景由调用方先切帧）；
//  * 版本号、RSV、命令、地址类型、域名长度（1..255）都严格校验；
//  * 用户名/密码长度 1..255，空串或超长 Build 失败；
//  * 域名按原始字节保存（通常是 ASCII/IDNA），本模块不做编码转换。
// ============================================================================

#include "../Core/Types.h"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace ASL::Net
{
    /// <summary>SOCKS5 地址类型。</summary>
    enum class Socks5AddressType : UInt8
    {
        /// <summary>枚举值 <c>IPv4</c>。</summary>
        IPv4 = 1,
        /// <summary>枚举值 <c>Domain</c>。</summary>
        Domain = 3,
        /// <summary>枚举值 <c>IPv6</c>。</summary>
        IPv6 = 4
    };

    /// <summary>SOCKS5 命令。</summary>
    enum class Socks5Command : UInt8
    {
        /// <summary>枚举值 <c>Connect</c>。</summary>
        Connect = 1,
        /// <summary>枚举值 <c>Bind</c>。</summary>
        Bind = 2,
        /// <summary>枚举值 <c>UdpAssociate</c>。</summary>
        UdpAssociate = 3
    };

    /// <summary>SOCKS5 认证方法。</summary>
    enum class Socks5Method : UInt8
    {
        /// <summary>枚举值 <c>NoAuthentication</c>。</summary>
        NoAuthentication = 0,
        /// <summary>枚举值 <c>GssApi</c>。</summary>
        GssApi = 1,
        /// <summary>枚举值 <c>UserPassword</c>。</summary>
        UserPassword = 2,
        /// <summary>枚举值 <c>NoAcceptable</c>。</summary>
        NoAcceptable = 0xFF
    };

    /// <summary>SOCKS5 应答码。</summary>
    enum class Socks5Reply : UInt8
    {
        /// <summary>枚举值 <c>Succeeded</c>。</summary>
        Succeeded = 0,
        /// <summary>枚举值 <c>GeneralFailure</c>。</summary>
        GeneralFailure = 1,
        /// <summary>枚举值 <c>NotAllowed</c>。</summary>
        NotAllowed = 2,
        /// <summary>枚举值 <c>NetworkUnreachable</c>。</summary>
        NetworkUnreachable = 3,
        /// <summary>枚举值 <c>HostUnreachable</c>。</summary>
        HostUnreachable = 4,
        /// <summary>枚举值 <c>ConnectionRefused</c>。</summary>
        ConnectionRefused = 5,
        /// <summary>枚举值 <c>TtlExpired</c>。</summary>
        TtlExpired = 6,
        /// <summary>枚举值 <c>CommandNotSupported</c>。</summary>
        CommandNotSupported = 7,
        /// <summary>枚举值 <c>AddressTypeNotSupported</c>。</summary>
        AddressTypeNotSupported = 8
    };

    /// <summary>目标地址：类型决定有效字段。</summary>
    struct Socks5Address final
    {
        /// <summary>地址类型。</summary>
        Socks5AddressType Type = Socks5AddressType::IPv4;
        /// <summary>IPv4 用前 4 字节，IPv6 用全部 16 字节。</summary>
        std::array<UInt8, 16> Bytes{};
        /// <summary>域名（仅 Type == Domain 时有效）。</summary>
        std::string Domain;
    };

    /// <summary>SOCKS5 请求。</summary>
    struct Socks5Request final
    {
        /// <summary>命令。</summary>
        Socks5Command Command = Socks5Command::Connect;
        /// <summary>目标地址。</summary>
        Socks5Address Address;
        /// <summary>目标端口（主机字节序）。</summary>
        UInt16 Port = 0;
    };

    /// <summary>SOCKS5 应答。</summary>
    struct Socks5ReplyMessage final
    {
        /// <summary>应答码。</summary>
        Socks5Reply Reply = Socks5Reply::Succeeded;
        /// <summary>绑定地址。</summary>
        Socks5Address Address;
        /// <summary>绑定端口（主机字节序）。</summary>
        UInt16 Port = 0;
    };

    /// <summary>SOCKS5 编解码器。</summary>
    class Socks5Codec final
    {
    public:
        /// <summary>构造 <c>Socks5Codec</c>：按参数初始化实例。</summary>
        Socks5Codec() = delete;

        /// <summary>构造问候：VER NMETHODS METHODS...。空表或超过 255 项失败。</summary>
        [[nodiscard]] static std::vector<UInt8> BuildGreeting(
            const std::vector<Socks5Method>& methods)
        {
            std::vector<UInt8> message;
            if (methods.empty() || methods.size() > 255)
            {
                return message;
            }
            message.reserve(methods.size() + 2);
            message.push_back(Version);
            message.push_back(static_cast<UInt8>(methods.size()));
            for (const Socks5Method method : methods)
            {
                message.push_back(static_cast<UInt8>(method));
            }
            return message;
        }

        /// <summary>解析问候；要求长度精确且 NMETHODS ≥ 1。</summary>
        [[nodiscard]] static bool ParseGreeting(const UInt8* data, SizeType size,
                                                std::vector<Socks5Method>& methods)
        {
            methods.clear();
            if (data == nullptr || size < 3 || data[0] != Version)
            {
                return false;
            }
            const SizeType count = data[1];
            if (count == 0 || size != count + 2)
            {
                return false;
            }
            methods.reserve(count);
            for (SizeType index = 0; index < count; ++index)
            {
                methods.push_back(static_cast<Socks5Method>(data[2 + index]));
            }
            return true;
        }

        /// <summary>构造方法选择：VER METHOD。</summary>
        [[nodiscard]] static std::vector<UInt8> BuildMethodSelection(
            Socks5Method method)
        {
            return std::vector<UInt8>{Version, static_cast<UInt8>(method)};
        }

        /// <summary>解析方法选择。</summary>
        [[nodiscard]] static bool ParseMethodSelection(const UInt8* data,
                                                       SizeType size,
                                                       Socks5Method& method)
        {
            if (data == nullptr || size != 2 || data[0] != Version)
            {
                return false;
            }
            method = static_cast<Socks5Method>(data[1]);
            return true;
        }

        /// <summary>构造用户名/密码认证（RFC 1929）。</summary>
        [[nodiscard]] static std::vector<UInt8> BuildUserPassword(
            const std::string& username, const std::string& password)
        {
            std::vector<UInt8> message;
            if (username.empty() || username.size() > 255
                || password.empty() || password.size() > 255)
            {
                return message;
            }
            message.reserve(username.size() + password.size() + 3);
            message.push_back(0x01);
            message.push_back(static_cast<UInt8>(username.size()));
            message.insert(message.end(), username.begin(), username.end());
            message.push_back(static_cast<UInt8>(password.size()));
            message.insert(message.end(), password.begin(), password.end());
            return message;
        }

        /// <summary>解析用户名/密码认证。</summary>
        [[nodiscard]] static bool ParseUserPassword(const UInt8* data,
                                                    SizeType size,
                                                    std::string& username,
                                                    std::string& password)
        {
            username.clear();
            password.clear();
            if (data == nullptr || size < 5 || data[0] != 0x01)
            {
                return false;
            }
            const SizeType usernameLength = data[1];
            if (usernameLength == 0 || size < 3 + usernameLength)
            {
                return false;
            }
            const SizeType passwordLength = data[2 + usernameLength];
            if (passwordLength == 0
                || size != 3 + usernameLength + passwordLength)
            {
                return false;
            }
            username.assign(reinterpret_cast<const char*>(data + 2),
                            usernameLength);
            password.assign(
                reinterpret_cast<const char*>(data + 3 + usernameLength),
                passwordLength);
            return true;
        }

        /// <summary>构造命令请求。</summary>
        [[nodiscard]] static std::vector<UInt8> BuildRequest(
            const Socks5Request& request)
        {
            std::vector<UInt8> message;
            if (static_cast<UInt8>(request.Command) < 1
                || static_cast<UInt8>(request.Command) > 3)
            {
                return message;
            }
            message.push_back(Version);
            message.push_back(static_cast<UInt8>(request.Command));
            message.push_back(0);
            if (!AppendAddress(message, request.Address))
            {
                return {};
            }
            AppendPort(message, request.Port);
            return message;
        }

        /// <summary>解析命令请求。</summary>
        [[nodiscard]] static bool ParseRequest(const UInt8* data, SizeType size,
                                               Socks5Request& request)
        {
            request = Socks5Request{};
            if (data == nullptr || size < 4 || data[0] != Version || data[2] != 0)
            {
                return false;
            }
            const UInt8 command = data[1];
            if (command < 1 || command > 3)
            {
                return false;
            }
            request.Command = static_cast<Socks5Command>(command);
            SizeType offset = 3;
            if (!ReadAddress(data, size, offset, request.Address))
            {
                return false;
            }
            return ReadPort(data, size, offset, request.Port) && offset == size;
        }

        /// <summary>构造应答。</summary>
        [[nodiscard]] static std::vector<UInt8> BuildReply(
            const Socks5ReplyMessage& reply)
        {
            std::vector<UInt8> message;
            if (static_cast<UInt8>(reply.Reply) > 8)
            {
                return message;
            }
            message.push_back(Version);
            message.push_back(static_cast<UInt8>(reply.Reply));
            message.push_back(0);
            if (!AppendAddress(message, reply.Address))
            {
                return {};
            }
            AppendPort(message, reply.Port);
            return message;
        }

        /// <summary>解析应答。</summary>
        [[nodiscard]] static bool ParseReply(const UInt8* data, SizeType size,
                                             Socks5ReplyMessage& reply)
        {
            reply = Socks5ReplyMessage{};
            if (data == nullptr || size < 4 || data[0] != Version || data[2] != 0)
            {
                return false;
            }
            if (data[1] > 8)
            {
                return false;
            }
            reply.Reply = static_cast<Socks5Reply>(data[1]);
            SizeType offset = 3;
            if (!ReadAddress(data, size, offset, reply.Address))
            {
                return false;
            }
            return ReadPort(data, size, offset, reply.Port) && offset == size;
        }

    private:
        /// <summary>协议版本。</summary>
        static constexpr UInt8 Version = 0x05;

        /// <summary>追加地址（ATYP + 地址字节）。</summary>
        [[nodiscard]] static bool AppendAddress(std::vector<UInt8>& message,
                                                const Socks5Address& address)
        {
            switch (address.Type)
            {
            case Socks5AddressType::IPv4:
                message.push_back(static_cast<UInt8>(Socks5AddressType::IPv4));
                message.insert(message.end(), address.Bytes.begin(),
                               address.Bytes.begin() + 4);
                return true;
            case Socks5AddressType::IPv6:
                message.push_back(static_cast<UInt8>(Socks5AddressType::IPv6));
                message.insert(message.end(), address.Bytes.begin(),
                               address.Bytes.end());
                return true;
            case Socks5AddressType::Domain:
                if (address.Domain.empty() || address.Domain.size() > 255)
                {
                    return false;
                }
                message.push_back(static_cast<UInt8>(Socks5AddressType::Domain));
                message.push_back(static_cast<UInt8>(address.Domain.size()));
                message.insert(message.end(), address.Domain.begin(),
                               address.Domain.end());
                return true;
            default:
                return false;
            }
        }

        /// <summary>读取地址；offset 前移。</summary>
        [[nodiscard]] static bool ReadAddress(const UInt8* data, SizeType size,
                                              SizeType& offset,
                                              Socks5Address& address)
        {
            if (offset >= size)
            {
                return false;
            }
            const UInt8 type = data[offset++];
            address = Socks5Address{};
            if (type == static_cast<UInt8>(Socks5AddressType::IPv4))
            {
                if (size - offset < 4)
                {
                    return false;
                }
                address.Type = Socks5AddressType::IPv4;
                for (SizeType index = 0; index < 4; ++index)
                {
                    address.Bytes[index] = data[offset + index];
                }
                offset += 4;
                return true;
            }
            if (type == static_cast<UInt8>(Socks5AddressType::IPv6))
            {
                if (size - offset < 16)
                {
                    return false;
                }
                address.Type = Socks5AddressType::IPv6;
                for (SizeType index = 0; index < 16; ++index)
                {
                    address.Bytes[index] = data[offset + index];
                }
                offset += 16;
                return true;
            }
            if (type == static_cast<UInt8>(Socks5AddressType::Domain))
            {
                if (offset >= size)
                {
                    return false;
                }
                const SizeType length = data[offset++];
                if (length == 0 || size - offset < length)
                {
                    return false;
                }
                address.Type = Socks5AddressType::Domain;
                address.Domain.assign(
                    reinterpret_cast<const char*>(data + offset), length);
                offset += length;
                return true;
            }
            return false;
        }

        /// <summary>追加大端端口。</summary>
        static void AppendPort(std::vector<UInt8>& message, UInt16 port)
        {
            message.push_back(static_cast<UInt8>((port >> 8) & 0xFF));
            message.push_back(static_cast<UInt8>(port & 0xFF));
        }

        /// <summary>读取大端端口；offset 前移。</summary>
        [[nodiscard]] static bool ReadPort(const UInt8* data, SizeType size,
                                           SizeType& offset, UInt16& port)
        {
            if (size - offset < 2)
            {
                return false;
            }
            port = static_cast<UInt16>((static_cast<UInt16>(data[offset]) << 8)
                                       | data[offset + 1]);
            offset += 2;
            return true;
        }
    };
}  // namespace ASL::Net
