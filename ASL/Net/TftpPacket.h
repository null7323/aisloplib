#pragma once

// ============================================================================
//  ASL/Net/TftpPacket.h
//  TFTP（RFC 1350）报文结构与选项编解码
//
//  背景
//  --------------------------------------------------------------------------
//  TFTP 运行在 UDP 上，报文以 16 位大端操作码开头：
//    RRQ/WRQ  —— `filename\0mode\0`，可跟 `选项\0值\0` 对（RFC 2347）；
//    DATA     —— 16 位块号 + 0..65464 字节数据；
//    ACK      —— 16 位块号；
//    ERROR    —— 16 位错误码 + NUL 结尾消息。
//  本模块只处理报文层，不含重传、超时、端口协商或文件系统访问。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 操作码只接受 1..5，其它值拒绝；
//  * 文件名与模式非空；模式保留原始大小写；
//  * RRQ/WRQ 的选项必须成对出现，最后一项以 NUL 结束；
//  * DATA 数据上限 65464（RFC 2348 最大块长），ACK 必须恰好 4 字节；
//  * ERROR 码取 1..8，消息可为空但必须以 NUL 结束并占满剩余字节。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Net
{
    /// <summary>TFTP 操作码。</summary>
    enum class TftpOpcode : UInt16
    {
        /// <summary>读请求。</summary>
        ReadRequest = 1,
        /// <summary>写请求。</summary>
        WriteRequest = 2,
        /// <summary>数据块。</summary>
        Data = 3,
        /// <summary>确认。</summary>
        Acknowledge = 4,
        /// <summary>错误。</summary>
        Error = 5
    };

    /// <summary>一个 TFTP 报文。</summary>
    struct TftpPacket final
    {
        /// <summary>操作码。</summary>
        TftpOpcode Opcode = TftpOpcode::ReadRequest;
        /// <summary>文件名（RRQ/WRQ）。</summary>
        std::string FileName;
        /// <summary>传输模式（RRQ/WRQ）。</summary>
        std::string Mode;
        /// <summary>选项键值对（RRQ/WRQ）。</summary>
        std::vector<std::pair<std::string, std::string>> Options;
        /// <summary>块号（DATA/ACK）。</summary>
        UInt16 Block = 0;
        /// <summary>数据（DATA）。</summary>
        std::vector<UInt8> Data;
        /// <summary>错误码（ERROR）。</summary>
        UInt16 ErrorCode = 0;
        /// <summary>错误消息（ERROR）。</summary>
        std::string ErrorMessage;
    };

    /// <summary>TFTP 报文解析与编码。</summary>
    class TftpCodec final
    {
    public:
        /// <summary>DATA 负载上限。</summary>
        static constexpr SizeType MaximumData = 65464;

        /// <summary>构造 <c>TftpCodec</c>：按参数初始化实例。</summary>
        TftpCodec() = delete;

        /// <summary>解析一个 TFTP 报文。</summary>
        /// <param name="data">报文起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="packet">输出；失败时保持原值。</param>
        /// <returns>操作码与字段均合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        TftpPacket& packet)
        {
            if (data == nullptr || size < 2u)
            {
                return false;
            }
            const UInt16 opcode = static_cast<UInt16>(
                (static_cast<UInt16>(data[0]) << 8) | data[1]);
            TftpPacket parsed;
            if (opcode == 1 || opcode == 2)
            {
                parsed.Opcode = static_cast<TftpOpcode>(opcode);
                SizeType offset = 2;
                if (!ReadString(data, size, offset, parsed.FileName)
                    || parsed.FileName.empty()
                    || !ReadString(data, size, offset, parsed.Mode)
                    || parsed.Mode.empty())
                {
                    return false;
                }
                while (offset < size)
                {
                    std::string name;
                    std::string value;
                    if (!ReadString(data, size, offset, name)
                        || name.empty()
                        || !ReadString(data, size, offset, value))
                    {
                        return false;
                    }
                    parsed.Options.push_back({std::move(name), std::move(value)});
                }
            }
            else if (opcode == 3)
            {
                parsed.Opcode = TftpOpcode::Data;
                if (size < 4u || size - 4u > MaximumData)
                {
                    return false;
                }
                parsed.Block = static_cast<UInt16>(
                    (static_cast<UInt16>(data[2]) << 8) | data[3]);
                parsed.Data.assign(data + 4, data + size);
            }
            else if (opcode == 4)
            {
                parsed.Opcode = TftpOpcode::Acknowledge;
                if (size != 4u)
                {
                    return false;
                }
                parsed.Block = static_cast<UInt16>(
                    (static_cast<UInt16>(data[2]) << 8) | data[3]);
            }
            else if (opcode == 5)
            {
                parsed.Opcode = TftpOpcode::Error;
                if (size < 5u)
                {
                    return false;
                }
                parsed.ErrorCode = static_cast<UInt16>(
                    (static_cast<UInt16>(data[2]) << 8) | data[3]);
                if (parsed.ErrorCode < 1u || parsed.ErrorCode > 8u)
                {
                    return false;
                }
                SizeType offset = 4;
                if (!ReadString(data, size, offset, parsed.ErrorMessage)
                    || offset != size)
                {
                    return false;
                }
            }
            else
            {
                return false;
            }
            packet = std::move(parsed);
            return true;
        }

        /// <summary>编码一个 TFTP 报文。</summary>
        /// <param name="packet">报文内容。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>字段合法时返回 true。</returns>
        [[nodiscard]] static bool Write(const TftpPacket& packet,
                                        std::vector<UInt8>& output)
        {
            output.clear();
            const UInt16 opcode = static_cast<UInt16>(packet.Opcode);
            if (opcode < 1 || opcode > 5)
            {
                return false;
            }
            output.push_back(static_cast<UInt8>(opcode >> 8));
            output.push_back(static_cast<UInt8>(opcode & 0xFF));
            if (opcode == 1 || opcode == 2)
            {
                if (packet.FileName.empty() || packet.Mode.empty())
                {
                    return false;
                }
                AppendString(output, packet.FileName);
                AppendString(output, packet.Mode);
                for (const auto& option : packet.Options)
                {
                    if (option.first.empty())
                    {
                        return false;
                    }
                    AppendString(output, option.first);
                    AppendString(output, option.second);
                }
                return true;
            }
            if (opcode == 3)
            {
                if (packet.Data.size() > MaximumData)
                {
                    return false;
                }
                output.push_back(static_cast<UInt8>(packet.Block >> 8));
                output.push_back(static_cast<UInt8>(packet.Block & 0xFF));
                output.insert(output.end(), packet.Data.begin(), packet.Data.end());
                return true;
            }
            if (opcode == 4)
            {
                output.push_back(static_cast<UInt8>(packet.Block >> 8));
                output.push_back(static_cast<UInt8>(packet.Block & 0xFF));
                return true;
            }
            if (packet.ErrorCode < 1u || packet.ErrorCode > 8u)
            {
                return false;
            }
            output.push_back(static_cast<UInt8>(packet.ErrorCode >> 8));
            output.push_back(static_cast<UInt8>(packet.ErrorCode & 0xFF));
            AppendString(output, packet.ErrorMessage);
            return true;
        }

    private:
        /// <summary>读取 NUL 结尾字符串。</summary>
        [[nodiscard]] static bool ReadString(const UInt8* data, SizeType size,
                                             SizeType& offset,
                                             std::string& text)
        {
            if (offset >= size)
            {
                return false;
            }
            const SizeType begin = offset;
            while (offset < size && data[offset] != 0)
            {
                ++offset;
            }
            if (offset >= size)
            {
                return false;
            }
            text.assign(reinterpret_cast<const char*>(data + begin),
                        offset - begin);
            ++offset;
            return true;
        }

        /// <summary>追加 NUL 结尾字符串。</summary>
        static void AppendString(std::vector<UInt8>& output,
                                 const std::string& text)
        {
            output.insert(output.end(), text.begin(), text.end());
            output.push_back(0);
        }
    };
}  // namespace ASL::Net
