#pragma once

// ============================================================================
//  ASL/Net/Icmpv6Packet.h
//  ICMPv6 回显报文与 IPv6 伪首部校验和
//
//  背景
//  --------------------------------------------------------------------------
//  ICMPv6（IPv6 下一头部 58）与 ICMPv4 的最大差别是校验和覆盖 IPv6 伪首部：
//  16 字节源地址、16 字节目的地址、32 位上层长度、3 字节零和 1 字节下一头部。
//  回显请求类型 128、回显应答 129，固定 8 字节头（类型/代码/校验和/标识/序号）
//  之后是任意数据。本模块只处理回显与校验和，不含邻居发现、路由通告或套接字。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 源/目的地址各 16 字节，调用方保证非空；报文 8..65535 字节；
//  * 校验和为 16 位反码和，奇数长度末尾补零；构建时把校验和字段按 0 计算；
//  * 解析只接受类型 128/129、代码 0，并验证伪首部校验和等于 0xFFFF；
//  * 所有多字节字段按大端处理。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <vector>

namespace ASL::Net
{
    /// <summary>解析后的 ICMPv6 回显报文。</summary>
    struct Icmpv6Echo final
    {
        /// <summary>128 为请求，129 为应答。</summary>
        UInt8 Type = 128;
        /// <summary>代码（必须为 0）。</summary>
        UInt8 Code = 0;
        /// <summary>校验和是否验证通过。</summary>
        bool ChecksumValid = false;
        /// <summary>标识。</summary>
        UInt16 Identifier = 0;
        /// <summary>序号。</summary>
        UInt16 Sequence = 0;
        /// <summary>回显数据。</summary>
        std::vector<UInt8> Data;
    };

    /// <summary>ICMPv6 回显编解码。</summary>
    class Icmpv6Codec final
    {
    public:
        /// <summary>回显固定头长度。</summary>
        static constexpr SizeType HeaderSize = 8;
        /// <summary>报文最大长度。</summary>
        static constexpr SizeType MaximumSize = 65535;

        /// <summary>构造 <c>Icmpv6Codec</c>：按参数初始化实例。</summary>
        Icmpv6Codec() = delete;

        /// <summary>计算含伪首部的 ICMPv6 校验和。</summary>
        /// <param name="source">16 字节源地址。</param>
        /// <param name="destination">16 字节目的地址。</param>
        /// <param name="packet">ICMPv6 报文起始地址。</param>
        /// <param name="size">报文字节数。</param>
        /// <returns>应写入校验和字段的值。</returns>
        [[nodiscard]] static UInt16 ComputeChecksum(const UInt8* source,
                                                    const UInt8* destination,
                                                    const UInt8* packet,
                                                    SizeType size) noexcept
        {
            if (source == nullptr || destination == nullptr || packet == nullptr
                || size > MaximumSize)
            {
                return 0;
            }
            return static_cast<UInt16>(~Sum(source, destination, packet, size)
                                       & 0xFFFFu);
        }

        /// <summary>构造一个 ICMPv6 回显报文。</summary>
        /// <param name="reply">false 为请求，true 为应答。</param>
        /// <param name="identifier">标识。</param>
        /// <param name="sequence">序号。</param>
        /// <param name="data">数据起始地址（可为空，当长度为 0）。</param>
        /// <param name="dataSize">数据字节数。</param>
        /// <param name="source">16 字节源地址。</param>
        /// <param name="destination">16 字节目的地址。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>长度与地址合法时返回 true。</returns>
        [[nodiscard]] static bool BuildEcho(
            bool reply, UInt16 identifier, UInt16 sequence, const UInt8* data,
            SizeType dataSize, const UInt8* source, const UInt8* destination,
            std::vector<UInt8>& output)
        {
            output.clear();
            if (source == nullptr || destination == nullptr
                || (data == nullptr && dataSize != 0)
                || dataSize > MaximumSize - HeaderSize)
            {
                return false;
            }
            output.reserve(HeaderSize + dataSize);
            output.push_back(reply ? 129 : 128);
            output.push_back(0);
            output.push_back(0);
            output.push_back(0);
            AppendUInt16(output, identifier);
            AppendUInt16(output, sequence);
            if (dataSize != 0)
            {
                output.insert(output.end(), data, data + dataSize);
            }
            const UInt16 checksum =
                ComputeChecksum(source, destination, output.data(),
                                output.size());
            output[2] = static_cast<UInt8>(checksum >> 8);
            output[3] = static_cast<UInt8>(checksum & 0xFF);
            return true;
        }

        /// <summary>解析并校验一个 ICMPv6 回显报文。</summary>
        /// <param name="packet">报文起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="source">16 字节源地址。</param>
        /// <param name="destination">16 字节目的地址。</param>
        /// <param name="echo">输出；失败时保持原值。</param>
        /// <returns>类型/代码/长度/校验和都合法时返回 true。</returns>
        [[nodiscard]] static bool ParseEcho(const UInt8* packet, SizeType size,
                                            const UInt8* source,
                                            const UInt8* destination,
                                            Icmpv6Echo& echo)
        {
            if (packet == nullptr || source == nullptr
                || destination == nullptr || size < HeaderSize
                || size > MaximumSize)
            {
                return false;
            }
            if (packet[0] != 128 && packet[0] != 129)
            {
                return false;
            }
            if (packet[1] != 0)
            {
                return false;
            }
            if (Sum(source, destination, packet, size) != 0xFFFFu)
            {
                return false;
            }
            Icmpv6Echo parsed;
            parsed.Type = packet[0];
            parsed.Code = packet[1];
            parsed.ChecksumValid = true;
            parsed.Identifier = ReadUInt16(packet + 4);
            parsed.Sequence = ReadUInt16(packet + 6);
            parsed.Data.assign(packet + HeaderSize, packet + size);
            echo = std::move(parsed);
            return true;
        }

    private:
        /// <summary>含伪首部的 16 位反码和（折叠后）。</summary>
        [[nodiscard]] static UInt32 Sum(const UInt8* source,
                                        const UInt8* destination,
                                        const UInt8* packet,
                                        SizeType size) noexcept
        {
            UInt32 total = 0;
            AddBytes(total, source, 16);
            AddBytes(total, destination, 16);
            total += static_cast<UInt32>(size >> 16);
            total += static_cast<UInt32>(size & 0xFFFFu);
            total += 0x0000u;
            total += 0x003Au;
            AddBytes(total, packet, size);
            while ((total >> 16) != 0)
            {
                total = (total & 0xFFFFu) + (total >> 16);
            }
            return total;
        }

        /// <summary>把字节序列按大端 16 位累加到反码和。</summary>
        static void AddBytes(UInt32& total, const UInt8* data,
                             SizeType size) noexcept
        {
            SizeType index = 0;
            while (index + 1 < size)
            {
                total += (static_cast<UInt32>(data[index]) << 8)
                         | data[index + 1];
                index += 2;
            }
            if (index < size)
            {
                total += static_cast<UInt32>(data[index]) << 8;
            }
        }

        /// <summary>读大端 16 位。</summary>
        [[nodiscard]] static UInt16 ReadUInt16(const UInt8* data) noexcept
        {
            return static_cast<UInt16>((static_cast<UInt16>(data[0]) << 8)
                                       | data[1]);
        }

        /// <summary>追加大端 16 位。</summary>
        static void AppendUInt16(std::vector<UInt8>& output, UInt16 value)
        {
            output.push_back(static_cast<UInt8>(value >> 8));
            output.push_back(static_cast<UInt8>(value & 0xFF));
        }
    };
}  // namespace ASL::Net
