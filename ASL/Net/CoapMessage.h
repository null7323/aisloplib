#pragma once

// ============================================================================
//  ASL/Net/CoapMessage.h
//  CoAP（RFC 7252）报文、令牌与选项编解码
//
//  背景
//  --------------------------------------------------------------------------
//  CoAP 报文只 4 字节头：Ver/Type/TKL、Code、Message ID，随后是 0..8 字节
//  令牌、按编号递增排列的选项与可选负载。选项首字节高 4 位是相对上一个
//  选项的编号增量、低 4 位是长度；13 表示后跟 1 字节加 13，14 表示后跟
//  2 字节加 269，15 保留。负载以 0xFF 标记开始。本模块只做报文层，不含
//  重传、观察（Observe）语义或 DTLS。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 版本只接受 1，TKL 最多 8，选项编号最多 0xFFFF；
//  * 选项增量/长度的 15 保留值、截断的扩展字节均拒绝；
//  * 0xFF 之后必须至少有一个负载字节；空 Code（0.00）不得带令牌/选项/负载；
//  * 编码时选项按编号稳定排序，长度上限 65804（14 + 65535）；
//  * 报文最大 65535 字节；Message ID 与所有多字节字段按大端处理。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <cstddef>
#include <vector>

namespace ASL::Net
{
    /// <summary>CoAP 消息类型。</summary>
    enum class CoapType : UInt8
    {
        /// <summary>需要确认。</summary>
        Confirmable = 0,
        /// <summary>不需要确认。</summary>
        NonConfirmable = 1,
        /// <summary>确认应答。</summary>
        Acknowledgment = 2,
        /// <summary>复位。</summary>
        Reset = 3
    };

    /// <summary>一个 CoAP 选项。</summary>
    struct CoapOption final
    {
        /// <summary>选项编号。</summary>
        UInt32 Number = 0;
        /// <summary>选项值。</summary>
        std::vector<UInt8> Value;
    };

    /// <summary>一个 CoAP 报文。</summary>
    struct CoapMessage final
    {
        /// <summary>消息类型。</summary>
        CoapType Type = CoapType::Confirmable;
        /// <summary>代码（方法/响应/0.00）。</summary>
        UInt8 Code = 0;
        /// <summary>消息标识。</summary>
        UInt16 MessageId = 0;
        /// <summary>令牌（0..8 字节）。</summary>
        std::vector<UInt8> Token;
        /// <summary>选项列表（编码时按编号排序）。</summary>
        std::vector<CoapOption> Options;
        /// <summary>负载。</summary>
        std::vector<UInt8> Payload;
    };

    /// <summary>CoAP 解析与编码。</summary>
    class CoapCodec final
    {
    public:
        /// <summary>固定头长度。</summary>
        static constexpr SizeType HeaderSize = 4;
        /// <summary>令牌最大长度。</summary>
        static constexpr SizeType MaximumToken = 8;
        /// <summary>报文最大长度。</summary>
        static constexpr SizeType MaximumSize = 65535;
        /// <summary>选项值最大长度。</summary>
        static constexpr UInt32 MaximumOptionValue = 65804;

        /// <summary>构造 <c>CoapCodec</c>：按参数初始化实例。</summary>
        CoapCodec() = delete;

        /// <summary>解析一个 CoAP 报文。</summary>
        /// <param name="data">报文起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="message">输出；失败时保持原值。</param>
        /// <returns>头部、选项与负载均合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        CoapMessage& message)
        {
            if (data == nullptr || size < HeaderSize || size > MaximumSize)
            {
                return false;
            }
            const UInt8 version = static_cast<UInt8>(data[0] >> 6);
            const UInt8 typeBits = static_cast<UInt8>((data[0] >> 4) & 0x03);
            const SizeType tokenLength = data[0] & 0x0F;
            if (version != 1 || tokenLength > MaximumToken
                || size < HeaderSize + tokenLength)
            {
                return false;
            }
            CoapMessage parsed;
            parsed.Type = static_cast<CoapType>(typeBits);
            parsed.Code = data[1];
            parsed.MessageId = static_cast<UInt16>(
                (static_cast<UInt16>(data[2]) << 8) | data[3]);
            parsed.Token.assign(data + HeaderSize,
                                data + HeaderSize + tokenLength);
            SizeType offset = HeaderSize + tokenLength;
            UInt32 number = 0;
            while (offset < size)
            {
                if (data[offset] == 0xFF)
                {
                    ++offset;
                    if (offset >= size)
                    {
                        return false;
                    }
                    parsed.Payload.assign(data + offset, data + size);
                    offset = size;
                    break;
                }
                const UInt8 base = data[offset];
                ++offset;
                UInt32 delta = 0;
                UInt32 length = 0;
                if (!DecodeNibble(data, size, offset,
                                  static_cast<UInt8>(base >> 4), delta)
                    || !DecodeNibble(data, size, offset,
                                     static_cast<UInt8>(base & 0x0F), length))
                {
                    return false;
                }
                if (delta > 0xFFFFu - number || length > size - offset)
                {
                    return false;
                }
                number += delta;
                CoapOption option;
                option.Number = number;
                option.Value.assign(data + offset, data + offset + length);
                parsed.Options.push_back(std::move(option));
                offset += length;
            }
            if (parsed.Code == 0
                && (!parsed.Token.empty() || !parsed.Options.empty()
                    || !parsed.Payload.empty()))
            {
                return false;
            }
            message = std::move(parsed);
            return true;
        }

        /// <summary>编码一个 CoAP 报文。</summary>
        /// <param name="message">报文内容。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>字段与选项合法时返回 true。</returns>
        [[nodiscard]] static bool Write(const CoapMessage& message,
                                        std::vector<UInt8>& output)
        {
            output.clear();
            if (message.Token.size() > MaximumToken)
            {
                return false;
            }
            if (static_cast<UInt8>(message.Type) > 3)
            {
                return false;
            }
            if (message.Code == 0
                && (!message.Token.empty() || !message.Options.empty()
                    || !message.Payload.empty()))
            {
                return false;
            }
            std::vector<CoapOption> options = message.Options;
            std::stable_sort(options.begin(), options.end(),
                             [](const CoapOption& left, const CoapOption& right)
                             {
                                 return left.Number < right.Number;
                             });
            SizeType total = HeaderSize + message.Token.size();
            UInt32 previous = 0;
            for (const CoapOption& option : options)
            {
                if (option.Number > 0xFFFFu || option.Number < previous
                    || option.Value.size() > MaximumOptionValue)
                {
                    return false;
                }
                const UInt32 delta = option.Number - previous;
                previous = option.Number;
                total += OptionSize(delta, option.Value.size());
            }
            if (!message.Payload.empty())
            {
                total += 1 + message.Payload.size();
            }
            if (total > MaximumSize)
            {
                return false;
            }
            output.push_back(static_cast<UInt8>(
                (1u << 6) | (static_cast<UInt8>(message.Type) << 4)
                | static_cast<UInt8>(message.Token.size())));
            output.push_back(message.Code);
            output.push_back(static_cast<UInt8>(message.MessageId >> 8));
            output.push_back(static_cast<UInt8>(message.MessageId & 0xFF));
            output.insert(output.end(), message.Token.begin(),
                          message.Token.end());
            previous = 0;
            for (const CoapOption& option : options)
            {
                const UInt32 delta = option.Number - previous;
                previous = option.Number;
                UInt8 deltaNibble = 0;
                UInt8 lengthNibble = 0;
                std::vector<UInt8> deltaExtension;
                std::vector<UInt8> lengthExtension;
                if (!EncodeNibble(delta, deltaNibble, deltaExtension)
                    || !EncodeNibble(static_cast<UInt32>(option.Value.size()),
                                     lengthNibble, lengthExtension))
                {
                    return false;
                }
                output.push_back(
                    static_cast<UInt8>((deltaNibble << 4) | lengthNibble));
                output.insert(output.end(), deltaExtension.begin(),
                              deltaExtension.end());
                output.insert(output.end(), lengthExtension.begin(),
                              lengthExtension.end());
                output.insert(output.end(), option.Value.begin(),
                              option.Value.end());
            }
            if (!message.Payload.empty())
            {
                output.push_back(0xFF);
                output.insert(output.end(), message.Payload.begin(),
                              message.Payload.end());
            }
            return true;
        }

        /// <summary>查找编号最小的指定选项。</summary>
        /// <param name="message">报文。</param>
        /// <param name="number">选项编号。</param>
        /// <param name="option">输出指针；未找到时保持原值。</param>
        /// <returns>找到时返回 true。</returns>
        [[nodiscard]] static bool FindOption(const CoapMessage& message,
                                             UInt32 number,
                                             const CoapOption*& option)
        {
            for (const CoapOption& candidate : message.Options)
            {
                if (candidate.Number == number)
                {
                    option = &candidate;
                    return true;
                }
            }
            return false;
        }

    private:
        /// <summary>解码 4 位长度/增量字段。</summary>
        [[nodiscard]] static bool DecodeNibble(const UInt8* data, SizeType size,
                                               SizeType& offset, UInt8 nibble,
                                               UInt32& value)
        {
            if (nibble <= 12)
            {
                value = nibble;
                return true;
            }
            if (nibble == 13)
            {
                if (offset >= size)
                {
                    return false;
                }
                value = 13u + data[offset];
                ++offset;
                return true;
            }
            if (nibble == 14)
            {
                if (size - offset < 2)
                {
                    return false;
                }
                value = 269u + ((static_cast<UInt32>(data[offset]) << 8)
                                | data[offset + 1]);
                offset += 2;
                return true;
            }
            return false;
        }

        /// <summary>编码 4 位长度/增量字段。</summary>
        [[nodiscard]] static bool EncodeNibble(UInt32 value, UInt8& nibble,
                                               std::vector<UInt8>& extension)
        {
            if (value <= 12)
            {
                nibble = static_cast<UInt8>(value);
                return true;
            }
            if (value <= 268)
            {
                nibble = 13;
                extension.push_back(static_cast<UInt8>(value - 13));
                return true;
            }
            if (value <= MaximumOptionValue)
            {
                nibble = 14;
                const UInt32 raw = value - 269;
                extension.push_back(static_cast<UInt8>(raw >> 8));
                extension.push_back(static_cast<UInt8>(raw & 0xFF));
                return true;
            }
            return false;
        }

        /// <summary>计算一个选项占用的字节数。</summary>
        [[nodiscard]] static SizeType OptionSize(UInt32 delta, SizeType length)
        {
            SizeType size = 1 + length;
            size += delta <= 12 ? 0 : (delta <= 268 ? 1 : 2);
            size += length <= 12 ? 0 : (length <= 268 ? 1 : 2);
            return size;
        }
    };
}  // namespace ASL::Net
