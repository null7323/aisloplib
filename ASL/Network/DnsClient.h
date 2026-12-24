#pragma once

// ============================================================================
//  ASL/Network/DnsClient.h
//  DNS 线上协议客户端（RFC 1035 / RFC 3596 / RFC 2782）
//
//    * DnsRecordType / DnsResponseCode —— 记录类型与 RCODE
//    * DnsQuestion / DnsResourceRecord  —— 问题区与资源记录（Rdata 原样保存 +
//                                          常用类型的结构化视图）
//    * DnsMessage                       —— 报文模型（头部标志位 + 四个区）
//                                         Encode / TryDecode（含指针压缩还原）
//    * DnsClient                        —— BuildQuery + UDP / TCP 查询
//                                         （TC=1 时自动回退 TCP，TCP 带 2 字节长度前缀）
//
//  编解码测试使用 RFC 1035 / dig 抓包风格的固定字节向量与自编码往返；
//  网络查询只在测试里访问环回（DnsClient 的单元测试不发起真实 DNS 查询）。
// ============================================================================

#include "IPAddress.h"
#include "Tcp.h"
#include "Udp.h"

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <cstring>

namespace ASL::Network
{
    /// <summary>DNS 记录类型（常用子集）。</summary>
    enum class DnsRecordType : UInt16
    {
        /// <summary>IPv4 地址。</summary>
        A = 1,
        /// <summary>权威名称服务器。</summary>
        Ns = 2,
        /// <summary>规范名称。</summary>
        CName = 5,
        /// <summary>权威区起始。</summary>
        Soa = 6,
        /// <summary>反向指针。</summary>
        Ptr = 12,
        /// <summary>邮件交换。</summary>
        Mx = 15,
        /// <summary>文本。</summary>
        Txt = 16,
        /// <summary>IPv6 地址（RFC 3596）。</summary>
        Aaaa = 28,
        /// <summary>服务定位（RFC 2782）。</summary>
        Srv = 33,
        /// <summary>证书颁发机构授权（RFC 8659）。</summary>
        Caa = 257
    };

    /// <summary>DNS 响应码（RCODE）。</summary>
    enum class DnsResponseCode : UInt8
    {
        /// <summary>无错误。</summary>
        NoError = 0,
        /// <summary>格式错误。</summary>
        FormatError = 1,
        /// <summary>服务器失败。</summary>
        ServerFailure = 2,
        /// <summary>域名不存在（NXDOMAIN）。</summary>
        NameError = 3,
        /// <summary>未实现。</summary>
        NotImplemented = 4,
        /// <summary>拒绝。</summary>
        Refused = 5
    };

    /// <summary>问题区条目。</summary>
    struct DnsQuestion
    {
        /// <summary>查询名（已解压的点分形式）。</summary>
        String Name;
        /// <summary>记录类型。</summary>
        UInt16 Type = 1;
        /// <summary>类（通常 1 = IN）。</summary>
        UInt16 Class = 1;
    };

    /// <summary>资源记录。</summary>
    struct DnsResourceRecord
    {
        /// <summary>记录名（已解压）。</summary>
        String Name;
        /// <summary>记录类型。</summary>
        UInt16 Type = 1;
        /// <summary>类。</summary>
        UInt16 Class = 1;
        /// <summary>生存时间（秒）。</summary>
        UInt32 Ttl = 0;
        /// <summary>Rdata 原始字节。</summary>
        Collections::List<Byte> Rdata;
        /// <summary>Rdata 在完整报文里的绝对偏移（解码时填写；
        /// 供 CNAME / MX / SRV 等解析压缩指针使用；手工构造的记录为 0）。</summary>
        SizeType RdataOffset = 0;

        /// <summary>把 Rdata 解释为 IPv4 地址（仅 A 记录）。</summary>
        /// <param name="address">输出地址。</param>
        /// <returns>类型不符或长度不对时 false。</returns>
        [[nodiscard]] bool TryGetAddress(IPAddress& address) const
        {
            if (Type == static_cast<UInt16>(DnsRecordType::A) && Rdata.Count() == 4)
            {
                address = IPAddress(AddressFamily::InterNetwork, Rdata.Data(), 4);
                return true;
            }
            if (Type == static_cast<UInt16>(DnsRecordType::Aaaa) && Rdata.Count() == 16)
            {
                address = IPAddress(AddressFamily::InterNetworkV6, Rdata.Data(), 16);
                return true;
            }
            return false;
        }

        /// <summary>把 Rdata 解释为域名（CNAME / NS / PTR）。</summary>
        /// <param name="message">完整报文字节（供指针压缩解引用）。</param>
        /// <param name="name">输出域名。</param>
        /// <returns>类型不符或解压失败时 false。</returns>
        [[nodiscard]] bool TryGetDomainName(const Collections::List<Byte>& message,
                                            String& name) const
        {
            if (Type != static_cast<UInt16>(DnsRecordType::CName) &&
                Type != static_cast<UInt16>(DnsRecordType::Ns) &&
                Type != static_cast<UInt16>(DnsRecordType::Ptr))
            {
                return false;
            }
            SizeType offset = RdataOffset;
            return DecodeName(message.Data(), message.Count(), offset, name);
        }

        /// <summary>把 Rdata 解释为 TXT 字符串集（每段一串）。</summary>
        /// <param name="texts">输出字符串列表。</param>
        /// <returns>类型不符或段长非法时 false。</returns>
        [[nodiscard]] bool TryGetTexts(Collections::List<String>& texts) const
        {
            if (Type != static_cast<UInt16>(DnsRecordType::Txt))
            {
                return false;
            }
            SizeType position = 0;
            const SizeType RdataCount = Rdata.Count();
            while (position < RdataCount)
            {
                const UInt8 segmentLength = Rdata[position++];
                if (position + segmentLength > Rdata.Count())
                {
                    return false;
                }
                texts.PushBack(String(reinterpret_cast<const char*>(Rdata.Data() + position),
                                      segmentLength));
                position += segmentLength;
            }
            return true;
        }

        /// <summary>把 Rdata 解释为 MX（优先级 + 交换主机）。</summary>
        /// <param name="message">完整报文（解压缩用）。</param>
        /// <param name="preference">输出优先级。</param>
        /// <param name="exchange">输出交换主机名。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] bool TryGetMailExchange(const Collections::List<Byte>& message,
                                              UInt16& preference, String& exchange) const
        {
            if (Type != static_cast<UInt16>(DnsRecordType::Mx) || Rdata.Count() < 3)
            {
                return false;
            }
            preference = static_cast<UInt16>((static_cast<UInt16>(Rdata[0]) << 8) |
                                             static_cast<UInt16>(Rdata[1]));
            SizeType offset = RdataOffset + 2;
            return DecodeName(message.Data(), message.Count(), offset, exchange);
        }

        /// <summary>把 Rdata 解释为 SRV（优先级 权重 端口 目标）。</summary>
        /// <param name="message">完整报文（解压缩用）。</param>
        /// <param name="priority">输出优先级。</param>
        /// <param name="weight">输出权重。</param>
        /// <param name="port">输出端口。</param>
        /// <param name="target">输出目标主机。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] bool TryGetService(const Collections::List<Byte>& message,
                                         UInt16& priority, UInt16& weight,
                                         UInt16& port, String& target) const
        {
            if (Type != static_cast<UInt16>(DnsRecordType::Srv) || Rdata.Count() < 7)
            {
                return false;
            }
            priority = static_cast<UInt16>((static_cast<UInt16>(Rdata[0]) << 8) | Rdata[1]);
            weight = static_cast<UInt16>((static_cast<UInt16>(Rdata[2]) << 8) | Rdata[3]);
            port = static_cast<UInt16>((static_cast<UInt16>(Rdata[4]) << 8) | Rdata[5]);
            SizeType offset = RdataOffset + 6;
            return DecodeName(message.Data(), message.Count(), offset, target);
        }

        /// <summary>解压域名字符串（支持 RFC 1035 指针压缩；跟随深度限 32）。</summary>
        /// <param name="message">完整报文。</param>
        /// <param name="messageLength">报文长度。</param>
        /// <param name="position">起点偏移（成功后移动到 Rdata 内的下一个元素；指针跳转不推进）。</param>
        /// <param name="output">输出点分域名。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool DecodeName(const Byte* message, SizeType messageLength,
                                             SizeType& position, String& output)
        {
            String result;
            SizeType cursor = position;
            bool jumped = false;
            SizeType nextAfterJump = 0;
            int jumps = 0;
            while (true)
            {
                if (cursor >= messageLength)
                {
                    return false;
                }
                const Byte lengthByte = message[cursor];
                if (lengthByte == 0u)
                {
                    if (!jumped)
                    {
                        ++cursor;
                        position = cursor;
                    }
                    else
                    {
                        // 走过指针压缩：调用方位置推进到指针起点之后的 2 字节处
                        position = nextAfterJump;
                    }
                    if (result.IsEmpty())
                    {
                        result.Append('.');
                    }
                    else
                    {
                        // 去掉末尾多余的 '.'（每段后都拼了一个点）
                        output = String(result.Data(), result.Length() - 1);
                    }
                    if (output.IsEmpty())
                    {
                        output = String(result.Data(), result.Length());
                    }
                    return true;
                }
                if ((lengthByte & 0xC0u) == 0xC0u)
                {
                    // 指针：14 位偏移
                    if (cursor + 1 >= messageLength || ++jumps > 32)
                    {
                        return false;
                    }
                    if (!jumped)
                    {
                        nextAfterJump = cursor + 2;
                        jumped = true;
                    }
                    cursor = static_cast<SizeType>(((static_cast<SizeType>(lengthByte) & 0x3Fu) << 8) |
                                                   message[cursor + 1]);
                    continue;
                }
                if ((lengthByte & 0xC0u) != 0u)
                {
                    return false;   // 0x40/0x80 开头的标签非法
                }
                const SizeType labelLength = lengthByte;
                if (cursor + 1 + labelLength > messageLength)
                {
                    return false;
                }
                for (SizeType index = 0; index < labelLength; ++index)
                {
                    result.Append(static_cast<char>(message[cursor + 1 + index]));
                }
                result.Append('.');
                cursor += 1 + labelLength;
            }
        }
    };

    // ========================================================================
    //  DnsMessage —— 报文模型
    // ========================================================================
    /// <summary>类型 <c>DnsMessage</c>：职责与用法见下列公开成员。</summary>
    class DnsMessage final
    {
    public:
        /// <summary>事务 ID。</summary>
        UInt16 Id = 0;
        /// <summary>标志位原始值（QR/Opcode/AA/TC/RD/RA/Z/RCODE）。</summary>
        UInt16 Flags = 0;
        /// <summary>问题区。</summary>
        Collections::List<DnsQuestion> Questions;
        /// <summary>回答区。</summary>
        Collections::List<DnsResourceRecord> Answers;
        /// <summary>权威区。</summary>
        Collections::List<DnsResourceRecord> Authority;
        /// <summary>附加区。</summary>
        Collections::List<DnsResourceRecord> Additional;

        /// <summary>是否为响应（QR 位）。</summary>
        /// <returns>QR 位值。</returns>
        [[nodiscard]] bool IsResponse() const noexcept
        {
            return (Flags & 0x8000u) != 0u;
        }

        /// <summary>设置 QR 位。</summary>
        /// <param name="isResponse">是否响应。</param>
        void SetResponse(bool isResponse) noexcept
        {
            Flags = static_cast<UInt16>(isResponse ? (Flags | 0x8000u) : (Flags & 0x7FFFu));
        }

        /// <summary>递归期望（RD 位）。</summary>
        /// <returns>RD 位值。</returns>
        [[nodiscard]] bool RecursionDesired() const noexcept
        {
            return (Flags & 0x0100u) != 0u;
        }

        /// <summary>设置 RD 位。</summary>
        /// <param name="desired">是否递归期望。</param>
        void SetRecursionDesired(bool desired) noexcept
        {
            Flags = static_cast<UInt16>(desired ? (Flags | 0x0100u) : (Flags & 0xFEFFu));
        }

        /// <summary>报文被截断（TC 位）。</summary>
        /// <returns>TC 位值。</returns>
        [[nodiscard]] bool Truncated() const noexcept
        {
            return (Flags & 0x0200u) != 0u;
        }

        /// <summary>响应码（RCODE 低 4 位）。</summary>
        /// <returns>RCODE。</returns>
        [[nodiscard]] DnsResponseCode ResponseCode() const noexcept
        {
            return static_cast<DnsResponseCode>(Flags & 0x000Fu);
        }

        /// <summary>编码为线上格式字节。</summary>
        /// <returns>报文字节。</returns>
        [[nodiscard]] Collections::List<Byte> Encode() const
        {
            Collections::List<Byte> output;
            output.PushBack(static_cast<Byte>((Id >> 8) & 0xFFu));
            output.PushBack(static_cast<Byte>(Id & 0xFFu));
            output.PushBack(static_cast<Byte>((Flags >> 8) & 0xFFu));
            output.PushBack(static_cast<Byte>(Flags & 0xFFu));
            output.PushBack(static_cast<Byte>((Questions.Count() >> 8) & 0xFFu));
            output.PushBack(static_cast<Byte>(Questions.Count() & 0xFFu));
            output.PushBack(static_cast<Byte>((Answers.Count() >> 8) & 0xFFu));
            output.PushBack(static_cast<Byte>(Answers.Count() & 0xFFu));
            output.PushBack(static_cast<Byte>((Authority.Count() >> 8) & 0xFFu));
            output.PushBack(static_cast<Byte>(Authority.Count() & 0xFFu));
            output.PushBack(static_cast<Byte>((Additional.Count() >> 8) & 0xFFu));
            output.PushBack(static_cast<Byte>(Additional.Count() & 0xFFu));

            const SizeType QuestionsCount = Questions.Count();
            for (SizeType index = 0; index < QuestionsCount; ++index)
            {
                EncodeName(output, Questions[index].Name);
                output.PushBack(static_cast<Byte>((Questions[index].Type >> 8) & 0xFFu));
                output.PushBack(static_cast<Byte>(Questions[index].Type & 0xFFu));
                output.PushBack(static_cast<Byte>((Questions[index].Class >> 8) & 0xFFu));
                output.PushBack(static_cast<Byte>(Questions[index].Class & 0xFFu));
            }
            EncodeRecords(output, Answers);
            EncodeRecords(output, Authority);
            EncodeRecords(output, Additional);
            return output;
        }

        /// <summary>从线上格式解码（指针压缩全解）。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">数据字节数。</param>
        /// <param name="output">输出报文；失败时不修改。</param>
        /// <returns>格式非法时 false。</returns>
        [[nodiscard]] static bool TryDecode(const Byte* data, SizeType length, DnsMessage& output)
        {
            if (length < 12)
            {
                return false;
            }
            DnsMessage message;
            message.Id = static_cast<UInt16>((static_cast<UInt16>(data[0]) << 8) | data[1]);
            message.Flags = static_cast<UInt16>((static_cast<UInt16>(data[2]) << 8) | data[3]);
            const SizeType questionCount = (static_cast<SizeType>(data[4]) << 8) | data[5];
            const SizeType answerCount = (static_cast<SizeType>(data[6]) << 8) | data[7];
            const SizeType authorityCount = (static_cast<SizeType>(data[8]) << 8) | data[9];
            const SizeType additionalCount = (static_cast<SizeType>(data[10]) << 8) | data[11];

            SizeType position = 12;
            for (SizeType index = 0; index < questionCount; ++index)
            {
                DnsQuestion question;
                if (!DnsResourceRecord::DecodeName(data, length, position, question.Name))
                {
                    return false;
                }
                if (position + 4 > length)
                {
                    return false;
                }
                question.Type = static_cast<UInt16>((static_cast<UInt16>(data[position]) << 8) | data[position + 1]);
                question.Class = static_cast<UInt16>((static_cast<UInt16>(data[position + 2]) << 8) | data[position + 3]);
                position += 4;
                message.Questions.PushBack(std::move(question));
            }
            if (!DecodeRecords(data, length, position, answerCount, message.Answers) ||
                !DecodeRecords(data, length, position, authorityCount, message.Authority) ||
                !DecodeRecords(data, length, position, additionalCount, message.Additional))
            {
                return false;
            }
            if (position != length)
            {
                return false;
            }
            output = std::move(message);
            return true;
        }

    private:
        /// <summary>把点分域名编码为标签序列（不做压缩；支持根 "."）。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="name">点分域名。</param>
        static void EncodeName(Collections::List<Byte>& output, const StringView& name)
        {
            if (name.IsEmpty() || name == ".")
            {
                output.PushBack(0u);
                return;
            }
            SizeType labelStart = 0;
            while (labelStart < name.Length())
            {
                SizeType labelEnd = name.SubView(labelStart).IndexOf('.');
                if (labelEnd == StringView::NPos)
                {
                    labelEnd = name.Length() - labelStart;
                }
                const SizeType labelLength = labelEnd;
                output.PushBack(static_cast<Byte>(labelLength & 0xFFu));
                for (SizeType index = 0; index < labelLength; ++index)
                {
                    output.PushBack(static_cast<Byte>(name[labelStart + index]));
                }
                labelStart += labelLength + 1;
            }
            output.PushBack(0u);
        }

        /// <summary>编码一组资源记录（Rdata 原样，不做压缩）。</summary>
        /// <param name="output">输出缓冲。</param>
        /// <param name="records">记录列表。</param>
        static void EncodeRecords(Collections::List<Byte>& output,
                                  const Collections::List<DnsResourceRecord>& records)
        {
            for (SizeType index = 0; index < records.Count(); ++index)
            {
                const DnsResourceRecord& record = records[index];
                EncodeName(output, record.Name);
                output.PushBack(static_cast<Byte>((record.Type >> 8) & 0xFFu));
                output.PushBack(static_cast<Byte>(record.Type & 0xFFu));
                output.PushBack(static_cast<Byte>((record.Class >> 8) & 0xFFu));
                output.PushBack(static_cast<Byte>(record.Class & 0xFFu));
                output.PushBack(static_cast<Byte>((record.Ttl >> 24) & 0xFFu));
                output.PushBack(static_cast<Byte>((record.Ttl >> 16) & 0xFFu));
                output.PushBack(static_cast<Byte>((record.Ttl >> 8) & 0xFFu));
                output.PushBack(static_cast<Byte>(record.Ttl & 0xFFu));
                output.PushBack(static_cast<Byte>((record.Rdata.Count() >> 8) & 0xFFu));
                output.PushBack(static_cast<Byte>(record.Rdata.Count() & 0xFFu));
                for (SizeType dataIndex = 0; dataIndex < record.Rdata.Count(); ++dataIndex)
                {
                    output.PushBack(record.Rdata[dataIndex]);
                }
            }
        }

        /// <summary>解码一组资源记录。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">总长。</param>
        /// <param name="position">读写位置。</param>
        /// <param name="count">记录数。</param>
        /// <param name="output">输出列表。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool DecodeRecords(const Byte* data, SizeType length,
                                                SizeType& position, SizeType count,
                                                Collections::List<DnsResourceRecord>& output)
        {
            for (SizeType index = 0; index < count; ++index)
            {
                DnsResourceRecord record;
                if (!DnsResourceRecord::DecodeName(data, length, position, record.Name))
                {
                    return false;
                }
                if (position + 10 > length)
                {
                    return false;
                }
                record.Type = static_cast<UInt16>((static_cast<UInt16>(data[position]) << 8) | data[position + 1]);
                record.Class = static_cast<UInt16>((static_cast<UInt16>(data[position + 2]) << 8) | data[position + 3]);
                record.Ttl = (static_cast<UInt32>(data[position + 4]) << 24) |
                             (static_cast<UInt32>(data[position + 5]) << 16) |
                             (static_cast<UInt32>(data[position + 6]) << 8) |
                             static_cast<UInt32>(data[position + 7]);
                const SizeType rdataLength =
                    (static_cast<SizeType>(data[position + 8]) << 8) | data[position + 9];
                position += 10;
                if (position + rdataLength > length)
                {
                    return false;
                }
                record.RdataOffset = position;
                record.Rdata.Resize(rdataLength);
                if (rdataLength != 0)
                {
                    std::memcpy(record.Rdata.Data(), data + position, rdataLength);
                }
                position += rdataLength;
                output.PushBack(std::move(record));
            }
            return true;
        }
    };

    // ========================================================================
    //  DnsClient —— 构造查询与 UDP/TCP 收发
    // ========================================================================
    /// <summary>类型 <c>DnsClient</c>：职责与用法见下列公开成员。</summary>
    class DnsClient final
    {
    public:
        /// <summary>DNS 服务端默认端口。</summary>
        static constexpr UInt16 DefaultPort = 53;
        /// <summary>UDP 报文建议上限（超过则必须走 TCP）。</summary>
        static constexpr SizeType MaxUdpSize = 512;

        /// <summary>构造 <c>DnsClient</c>：按参数初始化实例。</summary>
        DnsClient() = delete;

        /// <summary>构造标准递归查询报文。</summary>
        /// <param name="id">事务 ID（调用方随机生成）。</param>
        /// <param name="name">查询名（点分形式）。</param>
        /// <param name="type">记录类型。</param>
        /// <returns>查询报文字节。</returns>
        [[nodiscard]] static Collections::List<Byte> BuildQuery(UInt16 id, const StringView& name,
                                                                DnsRecordType type)
        {
            DnsMessage message;
            message.Id = id;
            message.SetRecursionDesired(true);
            DnsQuestion question;
            question.Name = String(name);
            question.Type = static_cast<UInt16>(type);
            question.Class = 1;
            message.Questions.PushBack(std::move(question));
            return message.Encode();
        }

        /// <summary>通过 UDP 向指定服务器发送查询并等待响应。</summary>
        /// <param name="server">DNS 服务器地址。</param>
        /// <param name="query">查询报文。</param>
        /// <param name="response">输出响应报文字节。</param>
        /// <param name="timeoutMilliseconds">等待超时（毫秒）。</param>
        /// <param name="port">服务器端口。</param>
        /// <returns>收发失败 / 超时 / 响应截断时 false。</returns>
        [[nodiscard]] static bool TryQueryUdp(const IPAddress& server,
                                              const Collections::List<Byte>& query,
                                              Collections::List<Byte>& response,
                                              Int32 timeoutMilliseconds = 3000,
                                              UInt16 port = DefaultPort)
        {
            UdpSocket client;
            const SocketError bindError =
                client.Bind(IPEndPoint(IPAddress::Any(server.Family()), 0));
            if (bindError != SocketError::None)
            {
                return false;
            }
            client.SetReceiveTimeout(timeoutMilliseconds);
            const IPEndPoint destination(server, port);
            if (!client.SendTo(query.Data(), query.Count(), destination).IsSuccess())
            {
                client.Close();
                return false;
            }
            IPEndPoint sender;
            const IoStatus status = client.ReceiveFrom(response, 65535, sender);
            client.Close();
            return status.IsSuccess();
        }

        /// <summary>通过 TCP 向指定服务器发送查询（带 2 字节长度前缀）。</summary>
        /// <param name="server">DNS 服务器地址。</param>
        /// <param name="query">查询报文。</param>
        /// <param name="response">输出响应报文字节（不含长度前缀）。</param>
        /// <param name="timeoutMilliseconds">等待超时（毫秒）。</param>
        /// <param name="port">服务器端口。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool TryQueryTcp(const IPAddress& server,
                                              const Collections::List<Byte>& query,
                                              Collections::List<Byte>& response,
                                              Int32 timeoutMilliseconds = 3000,
                                              UInt16 port = DefaultPort);

        /// <summary>完整查询：先 UDP，若响应带 TC 位再回退 TCP。</summary>
        /// <param name="server">DNS 服务器地址。</param>
        /// <param name="query">查询报文。</param>
        /// <param name="response">输出解析后的响应报文。</param>
        /// <param name="timeoutMilliseconds">每次尝试的超时（毫秒）。</param>
        /// <param name="port">服务器端口。</param>
        /// <returns>是否成功（含 RCODE 校验由调用方决定）。</returns>
        [[nodiscard]] static bool TryQuery(const IPAddress& server,
                                           const Collections::List<Byte>& query,
                                           DnsMessage& response,
                                           Int32 timeoutMilliseconds = 3000,
                                           UInt16 port = DefaultPort)
        {
            Collections::List<Byte> wire;
            if (!TryQueryUdp(server, query, wire, timeoutMilliseconds, port))
            {
                return false;
            }
            DnsMessage parsed;
            if (!DnsMessage::TryDecode(wire.Data(), wire.Count(), parsed))
            {
                return false;
            }
            if (parsed.Truncated())
            {
                Collections::List<Byte> tcpWire;
                if (!TryQueryTcp(server, query, tcpWire, timeoutMilliseconds, port))
                {
                    return false;
                }
                return DnsMessage::TryDecode(tcpWire.Data(), tcpWire.Count(), response);
            }
            response = std::move(parsed);
            return true;
        }
    };

    /// <summary>通过 TCP 向指定服务器发送查询（带 2 字节长度前缀）。</summary>
    inline bool DnsClient::TryQueryTcp(const IPAddress& server,
                                       const Collections::List<Byte>& query,
                                       Collections::List<Byte>& response,
                                       Int32 timeoutMilliseconds,
                                       UInt16 port)
    {
        TcpClient client;
        const SocketError connectError =
            client.Connect(IPEndPoint(server, port), timeoutMilliseconds);
        if (connectError != SocketError::None)
        {
            return false;
        }
        client.SetReceiveTimeout(timeoutMilliseconds);
        client.SetSendTimeout(timeoutMilliseconds);

        // 2 字节大端长度前缀
        Byte prefix[2];
        prefix[0] = static_cast<Byte>((query.Count() >> 8) & 0xFFu);
        prefix[1] = static_cast<Byte>(query.Count() & 0xFFu);
        if (!client.Send(prefix, 2).IsSuccess() || !client.Send(query.Data(), query.Count()).IsSuccess())
        {
            client.Close();
            return false;
        }

        Byte lengthBytes[2];
        if (!client.ReceiveExact(lengthBytes, 2).IsSuccess())
        {
            client.Close();
            return false;
        }
        const SizeType responseLength =
            (static_cast<SizeType>(lengthBytes[0]) << 8) | static_cast<SizeType>(lengthBytes[1]);
        response.Resize(responseLength);
        if (responseLength != 0 && !client.ReceiveExact(response.Data(), responseLength).IsSuccess())
        {
            client.Close();
            return false;
        }
        client.Close();
        return true;
    }
}  // namespace ASL::Network
