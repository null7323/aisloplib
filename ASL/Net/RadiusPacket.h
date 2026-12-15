#pragma once

// ============================================================================
//  ASL/Net/RadiusPacket.h
//  RADIUS（RFC 2865）报文结构与属性编解码
//
//  背景
//  --------------------------------------------------------------------------
//  RADIUS 报文 = 1 字节 Code + 1 字节 Identifier + 2 字节大端 Length +
//  16 字节 Authenticator + 若干属性。每个属性是 Type/Length/Value，
//  Length 包含 2 字节头，因此值最长 253 字节。本模块只负责报文与属性的
//  结构解析、编码与常用类型访问，不计算请求/响应 Authenticator 的 MD5，
//  也不实现 NAS 与服务器的状态机。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * Length 必须在 20..4096 之间且等于实际报文长度；
//  * Code 0 保留，1..255 均接受（含扩展码）；
//  * 属性 Type 不能为 0，属性 Length 必须 >= 2 且不越过报文；
//  * 编码时单属性值上限 253、总长上限 4096；
//  * 字符串属性按原始字节返回，不做 UTF-8 校验；
//  * 整型属性按网络字节序读写。
// ============================================================================

#include "../Core/Types.h"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace ASL::Net
{
    /// <summary>RADIUS 报文头长度。</summary>
    inline constexpr SizeType RadiusHeaderSize = 20;
    /// <summary>RADIUS 报文最大长度。</summary>
    inline constexpr SizeType RadiusMaximumSize = 4096;
    /// <summary>单个属性值最大长度。</summary>
    inline constexpr SizeType RadiusMaximumAttributeValue = 253;

    /// <summary>一个 RADIUS 属性。</summary>
    struct RadiusAttribute final
    {
        /// <summary>属性类型（1..255）。</summary>
        UInt8 Type = 0;
        /// <summary>属性值（原样字节）。</summary>
        std::vector<UInt8> Value;
    };

    /// <summary>一个 RADIUS 报文。</summary>
    struct RadiusPacket final
    {
        /// <summary>报文代码（1..255）。</summary>
        UInt8 Code = 0;
        /// <summary>请求/响应匹配标识。</summary>
        UInt8 Identifier = 0;
        /// <summary>16 字节认证字。</summary>
        std::array<UInt8, 16> Authenticator = {};
        /// <summary>属性列表（保持原始顺序）。</summary>
        std::vector<RadiusAttribute> Attributes;
    };

    /// <summary>RADIUS 解析与编码。</summary>
    class RadiusCodec final
    {
    public:
        /// <summary>构造 <c>RadiusCodec</c>：按参数初始化实例。</summary>
        RadiusCodec() = delete;

        /// <summary>解析一个 RADIUS 报文。</summary>
        /// <param name="data">报文起始地址。</param>
        /// <param name="size">可用字节数。</param>
        /// <param name="packet">输出；失败时保持原值。</param>
        /// <returns>长度、代码与属性均合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        RadiusPacket& packet)
        {
            if (data == nullptr || size < RadiusHeaderSize
                || size > RadiusMaximumSize)
            {
                return false;
            }
            if (data[0] == 0)
            {
                return false;
            }
            const SizeType declared = (static_cast<SizeType>(data[2]) << 8)
                                      | static_cast<SizeType>(data[3]);
            if (declared != size || declared < RadiusHeaderSize)
            {
                return false;
            }
            RadiusPacket parsed;
            parsed.Code = data[0];
            parsed.Identifier = data[1];
            for (SizeType index = 0; index < 16; ++index)
            {
                parsed.Authenticator[index] = data[4 + index];
            }
            SizeType offset = RadiusHeaderSize;
            while (offset < size)
            {
                if (size - offset < 2)
                {
                    return false;
                }
                const UInt8 type = data[offset];
                const SizeType length = data[offset + 1];
                if (type == 0 || length < 2 || length > size - offset)
                {
                    return false;
                }
                RadiusAttribute attribute;
                attribute.Type = type;
                attribute.Value.assign(data + offset + 2,
                                       data + offset + length);
                parsed.Attributes.push_back(std::move(attribute));
                offset += length;
            }
            packet = std::move(parsed);
            return true;
        }

        /// <summary>编码一个 RADIUS 报文。</summary>
        /// <param name="packet">报文内容。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>长度与属性合法时返回 true。</returns>
        [[nodiscard]] static bool Write(const RadiusPacket& packet,
                                        std::vector<UInt8>& output)
        {
            output.clear();
            if (packet.Code == 0)
            {
                return false;
            }
            SizeType total = RadiusHeaderSize;
            for (const RadiusAttribute& attribute : packet.Attributes)
            {
                if (attribute.Type == 0
                    || attribute.Value.size() > RadiusMaximumAttributeValue)
                {
                    return false;
                }
                total += attribute.Value.size() + 2;
            }
            if (total > RadiusMaximumSize)
            {
                return false;
            }
            output.reserve(total);
            output.push_back(packet.Code);
            output.push_back(packet.Identifier);
            output.push_back(static_cast<UInt8>(total >> 8));
            output.push_back(static_cast<UInt8>(total & 0xFF));
            for (UInt8 byte : packet.Authenticator)
            {
                output.push_back(byte);
            }
            for (const RadiusAttribute& attribute : packet.Attributes)
            {
                output.push_back(attribute.Type);
                output.push_back(
                    static_cast<UInt8>(attribute.Value.size() + 2));
                output.insert(output.end(), attribute.Value.begin(),
                              attribute.Value.end());
            }
            return true;
        }

        /// <summary>查找第一个指定类型的属性。</summary>
        /// <param name="packet">报文。</param>
        /// <param name="type">属性类型。</param>
        /// <param name="attribute">输出指针；未找到时保持原值。</param>
        /// <returns>找到时返回 true。</returns>
        [[nodiscard]] static bool FindFirst(const RadiusPacket& packet,
                                            UInt8 type,
                                            const RadiusAttribute*& attribute)
        {
            for (const RadiusAttribute& candidate : packet.Attributes)
            {
                if (candidate.Type == type)
                {
                    attribute = &candidate;
                    return true;
                }
            }
            return false;
        }

        /// <summary>读取第一个指定类型的字符串值。</summary>
        /// <param name="packet">报文。</param>
        /// <param name="type">属性类型。</param>
        /// <param name="value">输出字符串。</param>
        /// <returns>找到时返回 true。</returns>
        [[nodiscard]] static bool FindString(const RadiusPacket& packet,
                                             UInt8 type, std::string& value)
        {
            const RadiusAttribute* attribute = nullptr;
            if (!FindFirst(packet, type, attribute))
            {
                return false;
            }
            value.assign(attribute->Value.begin(), attribute->Value.end());
            return true;
        }

        /// <summary>读取第一个指定类型的 32 位整数（大端）。</summary>
        /// <param name="packet">报文。</param>
        /// <param name="type">属性类型。</param>
        /// <param name="value">输出整数。</param>
        /// <returns>找到且值恰好 4 字节时返回 true。</returns>
        [[nodiscard]] static bool FindUInt32(const RadiusPacket& packet,
                                             UInt8 type, UInt32& value)
        {
            const RadiusAttribute* attribute = nullptr;
            if (!FindFirst(packet, type, attribute)
                || attribute->Value.size() != 4)
            {
                return false;
            }
            value = (static_cast<UInt32>(attribute->Value[0]) << 24)
                    | (static_cast<UInt32>(attribute->Value[1]) << 16)
                    | (static_cast<UInt32>(attribute->Value[2]) << 8)
                    | static_cast<UInt32>(attribute->Value[3]);
            return true;
        }

        /// <summary>追加一个字符串属性。</summary>
        /// <param name="packet">报文。</param>
        /// <param name="type">属性类型（非 0）。</param>
        /// <param name="value">原始字节。</param>
        /// <returns>类型与长度合法时返回 true。</returns>
        [[nodiscard]] static bool AddString(RadiusPacket& packet, UInt8 type,
                                            const std::string& value)
        {
            if (type == 0 || value.size() > RadiusMaximumAttributeValue)
            {
                return false;
            }
            RadiusAttribute attribute;
            attribute.Type = type;
            attribute.Value.assign(value.begin(), value.end());
            packet.Attributes.push_back(std::move(attribute));
            return true;
        }

        /// <summary>追加一个 32 位整数属性（大端）。</summary>
        /// <param name="packet">报文。</param>
        /// <param name="type">属性类型（非 0）。</param>
        /// <param name="value">整数。</param>
        /// <returns>类型合法时返回 true。</returns>
        [[nodiscard]] static bool AddUInt32(RadiusPacket& packet, UInt8 type,
                                            UInt32 value)
        {
            if (type == 0)
            {
                return false;
            }
            RadiusAttribute attribute;
            attribute.Type = type;
            attribute.Value = {
                static_cast<UInt8>(value >> 24),
                static_cast<UInt8>(value >> 16),
                static_cast<UInt8>(value >> 8),
                static_cast<UInt8>(value)};
            packet.Attributes.push_back(std::move(attribute));
            return true;
        }
    };
}  // namespace ASL::Net
