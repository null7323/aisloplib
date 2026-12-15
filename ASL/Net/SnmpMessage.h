#pragma once

// ============================================================================
//  ASL/Net/SnmpMessage.h
//  SNMPv1 / v2c 报文与 BER 子集编解码
//
//  背景
//  --------------------------------------------------------------------------
//  SNMP 报文是 BER 编码的 SEQUENCE：版本（INTEGER）、团体名（OCTET STRING）
//  与 PDU。PDU 内是 request-id、错误状态/索引（GetBulk 时为 non-repeaters/
//  max-repetitions）以及 VarBind 列表；每个 VarBind 是 OID + 值。本模块
//  实现 SNMPv1/v2c 所需的 BER 子集（短/长长度、INTEGER、OCTET STRING、
//  NULL、OID、IpAddress、Counter32、Gauge32、TimeTicks、Opaque、Counter64），
//  不处理 SNMPv3 安全参数、UDP 传输或 MIB 名称解析。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 只接受版本 0（v1）与 1（v2c）；PDU 标签 0xA0..0xA8；
//  * BER 长度最多 4 字节，拒绝不定长；顶层内容必须恰好耗尽输入；
//  * OID 至少 2 段，首段 0..2；首段小于 2 时第二段不超过 39；
//  * IpAddress 必须 4 字节，NULL 必须 0 字节；
//  * Counter32 / Gauge32 / TimeTicks 编码值不超过 2^32-1，Counter64 不超过
//    2^64-1；整数按最短二进制补码编码；
//  * TrapV1（0xA4）使用 enterprise/agent-addr/generic/specific/timestamp
//    的专用布局，其余 PDU 使用统一的请求字段布局。
// ============================================================================

#include "../Core/Types.h"

#include <array>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Net
{
    /// <summary>SNMP 对象标识符。</summary>
    struct SnmpOid final
    {
        /// <summary>各段编号。</summary>
        std::vector<UInt32> Arcs;
    };

    /// <summary>SNMP 值类型。</summary>
    enum class SnmpValueType : UInt8
    {
        /// <summary>INTEGER。</summary>
        Integer = 0,
        /// <summary>OCTET STRING。</summary>
        OctetString = 1,
        /// <summary>NULL。</summary>
        Null = 2,
        /// <summary>OBJECT IDENTIFIER。</summary>
        ObjectIdentifier = 3,
        /// <summary>IpAddress。</summary>
        IpAddress = 4,
        /// <summary>Counter32。</summary>
        Counter32 = 5,
        /// <summary>Gauge32。</summary>
        Gauge32 = 6,
        /// <summary>TimeTicks。</summary>
        TimeTicks = 7,
        /// <summary>Opaque。</summary>
        Opaque = 8,
        /// <summary>Counter64。</summary>
        Counter64 = 9
    };

    /// <summary>一个 SNMP 值。</summary>
    struct SnmpValue final
    {
        /// <summary>类型。</summary>
        SnmpValueType Type = SnmpValueType::Null;
        /// <summary>有符号整数（Integer）。</summary>
        Int64 Integer = 0;
        /// <summary>无符号整数（Counter32/Gauge32/TimeTicks/Counter64）。</summary>
        UInt64 Unsigned = 0;
        /// <summary>字节串（OctetString/Opaque/IpAddress）。</summary>
        std::vector<UInt8> Bytes;
        /// <summary>对象标识符。</summary>
        SnmpOid Oid;
    };

    /// <summary>一个 VarBind。</summary>
    struct SnmpVarBind final
    {
        /// <summary>对象标识符。</summary>
        SnmpOid Oid;
        /// <summary>值。</summary>
        SnmpValue Value;
    };

    /// <summary>SNMP PDU 类型。</summary>
    enum class SnmpPduType : UInt8
    {
        /// <summary>GetRequest。</summary>
        GetRequest = 0,
        /// <summary>GetNextRequest。</summary>
        GetNextRequest = 1,
        /// <summary>Response。</summary>
        Response = 2,
        /// <summary>SetRequest。</summary>
        SetRequest = 3,
        /// <summary>TrapV1。</summary>
        TrapV1 = 4,
        /// <summary>GetBulkRequest。</summary>
        GetBulkRequest = 5,
        /// <summary>InformRequest。</summary>
        InformRequest = 6,
        /// <summary>TrapV2。</summary>
        TrapV2 = 7,
        /// <summary>Report。</summary>
        Report = 8
    };

    /// <summary>一个 SNMP 报文。</summary>
    struct SnmpMessage final
    {
        /// <summary>版本：0 为 v1，1 为 v2c。</summary>
        Int32 Version = 1;
        /// <summary>团体名。</summary>
        std::string Community;
        /// <summary>PDU 类型。</summary>
        SnmpPduType Pdu = SnmpPduType::GetRequest;
        /// <summary>请求标识。</summary>
        Int32 RequestId = 0;
        /// <summary>错误状态；GetBulk 时为 non-repeaters。</summary>
        Int32 ErrorStatus = 0;
        /// <summary>错误索引；GetBulk 时为 max-repetitions。</summary>
        Int32 ErrorIndex = 0;
        /// <summary>变量绑定列表。</summary>
        std::vector<SnmpVarBind> VarBinds;
        /// <summary>TrapV1 的企业 OID。</summary>
        SnmpOid Enterprise;
        /// <summary>TrapV1 的代理地址。</summary>
        std::array<UInt8, 4> AgentAddress = {};
        /// <summary>TrapV1 的 generic-trap。</summary>
        Int32 GenericTrap = 0;
        /// <summary>TrapV1 的 specific-trap。</summary>
        Int32 SpecificTrap = 0;
        /// <summary>TrapV1 的 timestamp。</summary>
        UInt32 TimeStamp = 0;
    };

    /// <summary>SNMP 报文解析与编码。</summary>
    class SnmpCodec final
    {
    public:
        /// <summary>构造 <c>SnmpCodec</c>：按参数初始化实例。</summary>
        SnmpCodec() = delete;

        /// <summary>解析一个 SNMP 报文。</summary>
        /// <param name="data">报文起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="message">输出；失败时保持原值。</param>
        /// <returns>BER 结构与字段均合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        SnmpMessage& message)
        {
            if (data == nullptr || size == 0)
            {
                return false;
            }
            Reader reader(data, size);
            UInt8 tag = 0;
            const UInt8* content = nullptr;
            SizeType length = 0;
            if (!reader.ReadTlv(tag, content, length) || tag != 0x30
                || reader.Remaining() != 0)
            {
                return false;
            }
            Reader body(content, length);
            const UInt8* integerData = nullptr;
            SizeType integerLength = 0;
            if (!body.ReadTlv(tag, integerData, integerLength) || tag != 0x02)
            {
                return false;
            }
            Int64 version = 0;
            if (!DecodeInteger(integerData, integerLength, version)
                || (version != 0 && version != 1))
            {
                return false;
            }
            const UInt8* communityData = nullptr;
            SizeType communityLength = 0;
            if (!body.ReadTlv(tag, communityData, communityLength)
                || tag != 0x04)
            {
                return false;
            }
            SnmpMessage parsed;
            parsed.Version = static_cast<Int32>(version);
            parsed.Community.assign(
                reinterpret_cast<const char*>(communityData), communityLength);
            const UInt8* pduData = nullptr;
            SizeType pduLength = 0;
            if (!body.ReadTlv(tag, pduData, pduLength) || tag < 0xA0
                || tag > 0xA8)
            {
                return false;
            }
            if (body.Remaining() != 0)
            {
                return false;
            }
            parsed.Pdu = static_cast<SnmpPduType>(tag - 0xA0);
            if (!ParsePdu(parsed, pduData, pduLength))
            {
                return false;
            }
            message = std::move(parsed);
            return true;
        }

        /// <summary>编码一个 SNMP 报文。</summary>
        /// <param name="message">报文内容。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>字段与值均合法时返回 true。</returns>
        [[nodiscard]] static bool Write(const SnmpMessage& message,
                                        std::vector<UInt8>& output)
        {
            output.clear();
            if (message.Version != 0 && message.Version != 1)
            {
                return false;
            }
            if (message.Community.size() > 0xFFFFu)
            {
                return false;
            }
            const UInt8 pduTag =
                static_cast<UInt8>(0xA0 + static_cast<UInt8>(message.Pdu));
            if (static_cast<UInt8>(message.Pdu) > 8)
            {
                return false;
            }
            std::vector<UInt8> pdu;
            if (message.Pdu == SnmpPduType::TrapV1)
            {
                std::vector<UInt8> enterprise;
                if (!EncodeOid(message.Enterprise, enterprise))
                {
                    return false;
                }
                AppendTlv(pdu, 0x06, enterprise);
                std::vector<UInt8> address(message.AgentAddress.begin(),
                                           message.AgentAddress.end());
                AppendTlv(pdu, 0x40, address);
                AppendIntegerTlv(pdu, message.GenericTrap);
                AppendIntegerTlv(pdu, message.SpecificTrap);
                std::vector<UInt8> timestamp;
                AppendUnsigned(timestamp, message.TimeStamp);
                AppendTlv(pdu, 0x43, timestamp);
            }
            else
            {
                AppendIntegerTlv(pdu, message.RequestId);
                AppendIntegerTlv(pdu, message.ErrorStatus);
                AppendIntegerTlv(pdu, message.ErrorIndex);
            }
            std::vector<UInt8> varBinds;
            for (const SnmpVarBind& varBind : message.VarBinds)
            {
                std::vector<UInt8> entry;
                std::vector<UInt8> oid;
                if (!EncodeOid(varBind.Oid, oid))
                {
                    return false;
                }
                AppendTlv(entry, 0x06, oid);
                if (!EncodeValue(varBind.Value, entry))
                {
                    return false;
                }
                AppendTlv(varBinds, 0x30, entry);
            }
            AppendTlv(pdu, 0x30, varBinds);
            std::vector<UInt8> body;
            AppendIntegerTlv(body, message.Version);
            std::vector<UInt8> community(message.Community.begin(),
                                          message.Community.end());
            AppendTlv(body, 0x04, community);
            AppendTlv(body, pduTag, pdu);
            AppendTlv(output, 0x30, body);
            return true;
        }

    private:
        /// <summary>BER 顺序读取器。</summary>
        struct Reader final
        {
            /// <summary>字段 <c>Data</c>：保存所属类型的状态。</summary>
            const UInt8* Data = nullptr;
            /// <summary>字段 <c>Size</c>：保存所属类型的状态。</summary>
            SizeType Size = 0;
            /// <summary>字段 <c>Offset</c>：保存所属类型的状态。</summary>
            SizeType Offset = 0;

            /// <summary>函数 <c>Reader</c>：按参数完成对应操作。</summary>
            /// <param name="data">输入参数 <c>data</c>。</param>
            /// <param name="size">输入参数 <c>size</c>。</param>
            /// <returns>操作结果。</returns>
            Reader(const UInt8* data, SizeType size) noexcept
                : Data(data), Size(size)
            {}

            /// <summary>剩余字节数。</summary>
            [[nodiscard]] SizeType Remaining() const noexcept
            {
                return Size - Offset;
            }

            /// <summary>读取一个 TLV。</summary>
            [[nodiscard]] bool ReadTlv(UInt8& tag, const UInt8*& content,
                                       SizeType& length) noexcept
            {
                if (Offset >= Size)
                {
                    return false;
                }
                tag = Data[Offset++];
                if (Offset >= Size)
                {
                    return false;
                }
                const UInt8 first = Data[Offset++];
                if (first == 0x80)
                {
                    return false;
                }
                if ((first & 0x80) == 0)
                {
                    length = first;
                }
                else
                {
                    const UInt8 count = static_cast<UInt8>(first & 0x7F);
                    if (count == 0 || count > 4 || Offset + count > Size)
                    {
                        return false;
                    }
                    length = 0;
                    for (UInt8 index = 0; index < count; ++index)
                    {
                        length = (length << 8) | Data[Offset++];
                    }
                }
                if (length > Remaining())
                {
                    return false;
                }
                content = Data + Offset;
                Offset += length;
                return true;
            }
        };

        /// <summary>解码有符号整数。</summary>
        [[nodiscard]] static bool DecodeInteger(const UInt8* data,
                                                SizeType length,
                                                Int64& value) noexcept
        {
            if (data == nullptr || length == 0 || length > 8)
            {
                return false;
            }
            UInt64 bits = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                bits = (bits << 8) | data[index];
            }
            if (length < 8 && (data[0] & 0x80) != 0)
            {
                bits |= ~static_cast<UInt64>(0) << (length * 8);
            }
            value = static_cast<Int64>(bits);
            return true;
        }

        /// <summary>解码无符号整数。</summary>
        [[nodiscard]] static bool DecodeUnsigned(const UInt8* data,
                                                 SizeType length,
                                                 UInt64& value) noexcept
        {
            if (data == nullptr || length == 0 || length > 9)
            {
                return false;
            }
            SizeType start = 0;
            if (length == 9)
            {
                if (data[0] != 0)
                {
                    return false;
                }
                start = 1;
            }
            UInt64 bits = 0;
            for (SizeType index = start; index < length; ++index)
            {
                bits = (bits << 8) | data[index];
            }
            value = bits;
            return true;
        }

        /// <summary>解码 OID。</summary>
        [[nodiscard]] static bool DecodeOid(const UInt8* data, SizeType length,
                                            SnmpOid& oid)
        {
            if (data == nullptr || length == 0)
            {
                return false;
            }
            SnmpOid parsed;
            SizeType offset = 0;
            bool first = true;
            while (offset < length)
            {
                UInt64 value = 0;
                bool terminated = false;
                while (offset < length)
                {
                    const UInt8 byte = data[offset];
                    ++offset;
                    if (value > (0xFFFFFFFFFFull >> 7))
                    {
                        return false;
                    }
                    value = (value << 7) | (byte & 0x7F);
                    if ((byte & 0x80) == 0)
                    {
                        terminated = true;
                        break;
                    }
                }
                if (!terminated)
                {
                    return false;
                }
                if (first)
                {
                    const UInt64 combined = value;
                    if (combined < 40)
                    {
                        parsed.Arcs.push_back(0);
                        parsed.Arcs.push_back(static_cast<UInt32>(combined));
                    }
                    else if (combined < 80)
                    {
                        parsed.Arcs.push_back(1);
                        parsed.Arcs.push_back(
                            static_cast<UInt32>(combined - 40));
                    }
                    else
                    {
                        const UInt64 second = combined - 80;
                        if (second > 0xFFFFFFFFull)
                        {
                            return false;
                        }
                        parsed.Arcs.push_back(2);
                        parsed.Arcs.push_back(static_cast<UInt32>(second));
                    }
                    first = false;
                }
                else
                {
                    if (value > 0xFFFFFFFFull)
                    {
                        return false;
                    }
                    parsed.Arcs.push_back(static_cast<UInt32>(value));
                }
            }
            if (first || parsed.Arcs.size() < 2)
            {
                return false;
            }
            oid = std::move(parsed);
            return true;
        }

        /// <summary>从 PDU 内容填充消息。</summary>
        [[nodiscard]] static bool ParsePdu(SnmpMessage& message,
                                           const UInt8* data, SizeType size)
        {
            Reader reader(data, size);
            UInt8 tag = 0;
            const UInt8* value = nullptr;
            SizeType length = 0;
            if (message.Pdu == SnmpPduType::TrapV1)
            {
                if (!reader.ReadTlv(tag, value, length) || tag != 0x06
                    || !DecodeOid(value, length, message.Enterprise))
                {
                    return false;
                }
                if (!reader.ReadTlv(tag, value, length) || tag != 0x40
                    || length != 4)
                {
                    return false;
                }
                for (SizeType index = 0; index < 4; ++index)
                {
                    message.AgentAddress[index] = value[index];
                }
                if (!ReadIntegerField(reader, message.GenericTrap)
                    || !ReadIntegerField(reader, message.SpecificTrap))
                {
                    return false;
                }
                if (!reader.ReadTlv(tag, value, length) || tag != 0x43)
                {
                    return false;
                }
                UInt64 timestamp = 0;
                if (!DecodeUnsigned(value, length, timestamp)
                    || timestamp > 0xFFFFFFFFull)
                {
                    return false;
                }
                message.TimeStamp = static_cast<UInt32>(timestamp);
            }
            else
            {
                if (!ReadIntegerField(reader, message.RequestId)
                    || !ReadIntegerField(reader, message.ErrorStatus)
                    || !ReadIntegerField(reader, message.ErrorIndex))
                {
                    return false;
                }
            }
            if (!reader.ReadTlv(tag, value, length) || tag != 0x30)
            {
                return false;
            }
            if (reader.Remaining() != 0)
            {
                return false;
            }
            Reader list(value, length);
            while (list.Remaining() > 0)
            {
                const UInt8* entry = nullptr;
                SizeType entryLength = 0;
                if (!list.ReadTlv(tag, entry, entryLength) || tag != 0x30)
                {
                    return false;
                }
                Reader item(entry, entryLength);
                const UInt8* oidData = nullptr;
                SizeType oidLength = 0;
                if (!item.ReadTlv(tag, oidData, oidLength) || tag != 0x06)
                {
                    return false;
                }
                SnmpVarBind varBind;
                if (!DecodeOid(oidData, oidLength, varBind.Oid))
                {
                    return false;
                }
                const UInt8* valueData = nullptr;
                SizeType valueLength = 0;
                if (!item.ReadTlv(tag, valueData, valueLength)
                    || item.Remaining() != 0
                    || !DecodeValue(tag, valueData, valueLength, varBind.Value))
                {
                    return false;
                }
                message.VarBinds.push_back(std::move(varBind));
            }
            return true;
        }

        /// <summary>读取一个 INTEGER 字段。</summary>
        [[nodiscard]] static bool ReadIntegerField(Reader& reader,
                                                   Int32& field)
        {
            UInt8 tag = 0;
            const UInt8* data = nullptr;
            SizeType length = 0;
            if (!reader.ReadTlv(tag, data, length) || tag != 0x02)
            {
                return false;
            }
            Int64 value = 0;
            if (!DecodeInteger(data, length, value)
                || value < -2147483648ll || value > 2147483647ll)
            {
                return false;
            }
            field = static_cast<Int32>(value);
            return true;
        }

        /// <summary>解码一个值 TLV。</summary>
        [[nodiscard]] static bool DecodeValue(UInt8 tag, const UInt8* data,
                                              SizeType length,
                                              SnmpValue& value)
        {
            switch (tag)
            {
            case 0x02:
            {
                Int64 integer = 0;
                if (!DecodeInteger(data, length, integer))
                {
                    return false;
                }
                value.Type = SnmpValueType::Integer;
                value.Integer = integer;
                return true;
            }
            case 0x04:
                value.Type = SnmpValueType::OctetString;
                value.Bytes.assign(data, data + length);
                return true;
            case 0x05:
                if (length != 0)
                {
                    return false;
                }
                value.Type = SnmpValueType::Null;
                return true;
            case 0x06:
                value.Type = SnmpValueType::ObjectIdentifier;
                return DecodeOid(data, length, value.Oid);
            case 0x40:
                if (length != 4)
                {
                    return false;
                }
                value.Type = SnmpValueType::IpAddress;
                value.Bytes.assign(data, data + 4);
                return true;
            case 0x41:
            case 0x42:
            case 0x43:
            {
                UInt64 number = 0;
                if (!DecodeUnsigned(data, length, number)
                    || number > 0xFFFFFFFFull)
                {
                    return false;
                }
                value.Type = tag == 0x41 ? SnmpValueType::Counter32
                    : (tag == 0x42 ? SnmpValueType::Gauge32
                                   : SnmpValueType::TimeTicks);
                value.Unsigned = number;
                return true;
            }
            case 0x44:
                value.Type = SnmpValueType::Opaque;
                value.Bytes.assign(data, data + length);
                return true;
            case 0x46:
            {
                UInt64 number = 0;
                if (!DecodeUnsigned(data, length, number))
                {
                    return false;
                }
                value.Type = SnmpValueType::Counter64;
                value.Unsigned = number;
                return true;
            }
            default:
                return false;
            }
        }

        /// <summary>编码一个值 TLV。</summary>
        [[nodiscard]] static bool EncodeValue(const SnmpValue& value,
                                              std::vector<UInt8>& output)
        {
            switch (value.Type)
            {
            case SnmpValueType::Integer:
                AppendIntegerTlv(output, value.Integer);
                return true;
            case SnmpValueType::OctetString:
                AppendTlv(output, 0x04, value.Bytes);
                return true;
            case SnmpValueType::Null:
                AppendTlv(output, 0x05, {});
                return true;
            case SnmpValueType::ObjectIdentifier:
            {
                std::vector<UInt8> oid;
                if (!EncodeOid(value.Oid, oid))
                {
                    return false;
                }
                AppendTlv(output, 0x06, oid);
                return true;
            }
            case SnmpValueType::IpAddress:
                if (value.Bytes.size() != 4)
                {
                    return false;
                }
                AppendTlv(output, 0x40, value.Bytes);
                return true;
            case SnmpValueType::Counter32:
            case SnmpValueType::Gauge32:
            case SnmpValueType::TimeTicks:
            {
                if (value.Unsigned > 0xFFFFFFFFull)
                {
                    return false;
                }
                std::vector<UInt8> bytes;
                AppendUnsigned(bytes, value.Unsigned);
                const UInt8 tag = value.Type == SnmpValueType::Counter32 ? 0x41
                    : (value.Type == SnmpValueType::Gauge32 ? 0x42 : 0x43);
                AppendTlv(output, tag, bytes);
                return true;
            }
            case SnmpValueType::Opaque:
                AppendTlv(output, 0x44, value.Bytes);
                return true;
            case SnmpValueType::Counter64:
            {
                std::vector<UInt8> bytes;
                AppendUnsigned(bytes, value.Unsigned);
                AppendTlv(output, 0x46, bytes);
                return true;
            }
            default:
                return false;
            }
        }

        /// <summary>编码 OID 内容。</summary>
        [[nodiscard]] static bool EncodeOid(const SnmpOid& oid,
                                            std::vector<UInt8>& output)
        {
            output.clear();
            if (oid.Arcs.size() < 2 || oid.Arcs[0] > 2)
            {
                return false;
            }
            if (oid.Arcs[0] < 2 && oid.Arcs[1] > 39)
            {
                return false;
            }
            AppendBase128(output,
                          static_cast<UInt64>(oid.Arcs[0]) * 40u + oid.Arcs[1]);
            for (SizeType index = 2; index < oid.Arcs.size(); ++index)
            {
                AppendBase128(output, oid.Arcs[index]);
            }
            return true;
        }

        /// <summary>追加 base-128 变长整数。</summary>
        static void AppendBase128(std::vector<UInt8>& output, UInt64 value)
        {
            UInt8 buffer[10];
            SizeType length = 0;
            do
            {
                buffer[length] = static_cast<UInt8>(value & 0x7Fu);
                value >>= 7;
                ++length;
            } while (value != 0);
            while (length > 0)
            {
                --length;
                UInt8 byte = buffer[length];
                if (length != 0)
                {
                    byte |= 0x80u;
                }
                output.push_back(byte);
            }
        }

        /// <summary>追加一个 TLV。</summary>
        static void AppendTlv(std::vector<UInt8>& output, UInt8 tag,
                              const std::vector<UInt8>& content)
        {
            output.push_back(tag);
            AppendLength(output, content.size());
            output.insert(output.end(), content.begin(), content.end());
        }

        /// <summary>追加 BER 长度。</summary>
        static void AppendLength(std::vector<UInt8>& output, SizeType length)
        {
            if (length < 0x80u)
            {
                output.push_back(static_cast<UInt8>(length));
                return;
            }
            UInt8 buffer[4];
            SizeType count = 0;
            while (length != 0)
            {
                buffer[count] = static_cast<UInt8>(length & 0xFFu);
                length >>= 8;
                ++count;
            }
            output.push_back(static_cast<UInt8>(0x80u | count));
            while (count > 0)
            {
                --count;
                output.push_back(buffer[count]);
            }
        }

        /// <summary>追加 INTEGER TLV（最短补码）。</summary>
        static void AppendIntegerTlv(std::vector<UInt8>& output, Int64 value)
        {
            std::vector<UInt8> bytes;
            const UInt64 bits = static_cast<UInt64>(value);
            UInt8 raw[8];
            for (SizeType index = 0; index < 8; ++index)
            {
                raw[7 - index] = static_cast<UInt8>(bits >> (index * 8));
            }
            SizeType start = 0;
            while (start + 1 < 8)
            {
                if (raw[start] == 0x00 && (raw[start + 1] & 0x80u) == 0)
                {
                    ++start;
                }
                else if (raw[start] == 0xFF && (raw[start + 1] & 0x80u) != 0)
                {
                    ++start;
                }
                else
                {
                    break;
                }
            }
            bytes.assign(raw + start, raw + 8);
            AppendTlv(output, 0x02, bytes);
        }

        /// <summary>追加无符号最短内容。</summary>
        static void AppendUnsigned(std::vector<UInt8>& output, UInt64 value)
        {
            UInt8 raw[9];
            for (SizeType index = 0; index < 8; ++index)
            {
                raw[8 - index] = static_cast<UInt8>(value >> (index * 8));
            }
            raw[0] = 0;
            SizeType start = 0;
            while (start + 1 < 9)
            {
                if (raw[start] == 0x00 && (raw[start + 1] & 0x80u) == 0)
                {
                    ++start;
                }
                else
                {
                    break;
                }
            }
            output.assign(raw + start, raw + 9);
        }
    };
}  // namespace ASL::Net
