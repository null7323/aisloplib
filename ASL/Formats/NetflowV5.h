#pragma once

// ============================================================================
//  ASL/Formats/NetflowV5.h
//  NetFlow v5 导出数据包读写（24 字节头 + 48 字节流记录）
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>NetFlow v5 流记录。</summary>
    struct NetflowV5Record
    {
        /// <summary>源 IPv4 地址（点分十进制）。</summary>
        String SourceAddress;
        /// <summary>目的 IPv4 地址（点分十进制）。</summary>
        String DestinationAddress;
        /// <summary>下一跳 IPv4 地址（点分十进制）。</summary>
        String NextHopAddress;
        /// <summary>入接口索引。</summary>
        UInt16 InputInterface = 0;
        /// <summary>出接口索引。</summary>
        UInt16 OutputInterface = 0;
        /// <summary>数据包数。</summary>
        UInt32 PacketCount = 0;
        /// <summary>字节数。</summary>
        UInt32 OctetCount = 0;
        /// <summary>流起始时间（系统运行毫秒）。</summary>
        UInt32 FirstSwitched = 0;
        /// <summary>流结束时间（系统运行毫秒）。</summary>
        UInt32 LastSwitched = 0;
        /// <summary>源端口。</summary>
        UInt16 SourcePort = 0;
        /// <summary>目的端口。</summary>
        UInt16 DestinationPort = 0;
        /// <summary>TCP 标志。</summary>
        UInt8 TcpFlags = 0;
        /// <summary>协议号。</summary>
        UInt8 Protocol = 0;
        /// <summary>服务类型。</summary>
        UInt8 Tos = 0;
        /// <summary>源 AS 号。</summary>
        UInt16 SourceAs = 0;
        /// <summary>目的 AS 号。</summary>
        UInt16 DestinationAs = 0;
        /// <summary>源地址掩码长度。</summary>
        UInt8 SourceMask = 0;
        /// <summary>目的地址掩码长度。</summary>
        UInt8 DestinationMask = 0;
    };

    /// <summary>NetFlow v5 导出包。</summary>
    struct NetflowV5Document
    {
        /// <summary>设备运行时间（毫秒）。</summary>
        UInt32 SysUptime = 0;
        /// <summary>UNIX 秒数。</summary>
        UInt32 UnixSeconds = 0;
        /// <summary>UNIX 纳秒部分。</summary>
        UInt32 UnixNanoseconds = 0;
        /// <summary>流序列号。</summary>
        UInt32 FlowSequence = 0;
        /// <summary>引擎类型。</summary>
        UInt8 EngineType = 0;
        /// <summary>引擎编号。</summary>
        UInt8 EngineId = 0;
        /// <summary>采样间隔模式。</summary>
        UInt16 SamplingInterval = 0;
        /// <summary>流记录列表。</summary>
        Collections::List<NetflowV5Record> Records;
    };

    /// <summary>NetFlow v5 编解码器。</summary>
    class NetflowV5 final
    {
    public:
        /// <summary>解析 NetFlow v5 报文；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, NetflowV5Document& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 24) { return Fail(error, "truncated NetFlow header"); }
            if (ReadBE16(input, 0) != 5) { return Fail(error, "invalid version"); }
            const UInt16 count = ReadBE16(input, 2);
            if (static_cast<UInt64>(input.Length()) != 24ULL + 48ULL * count)
            {
                return Fail(error, "record count or length mismatch");
            }
            NetflowV5Document document;
            document.SysUptime = ReadBE32(input, 4);
            document.UnixSeconds = ReadBE32(input, 8);
            document.UnixNanoseconds = ReadBE32(input, 12);
            document.FlowSequence = ReadBE32(input, 16);
            document.EngineType = static_cast<UInt8>(input[20]);
            document.EngineId = static_cast<UInt8>(input[21]);
            document.SamplingInterval = ReadBE16(input, 22);
            for (UInt16 i = 0; i < count; ++i)
            {
                const SizeType at = 24 + static_cast<SizeType>(i) * 48;
                NetflowV5Record record;
                record.SourceAddress = FormatIpv4(input.SubView(at, 4));
                record.DestinationAddress = FormatIpv4(input.SubView(at + 4, 4));
                record.NextHopAddress = FormatIpv4(input.SubView(at + 8, 4));
                record.InputInterface = ReadBE16(input, at + 12);
                record.OutputInterface = ReadBE16(input, at + 14);
                record.PacketCount = ReadBE32(input, at + 16);
                record.OctetCount = ReadBE32(input, at + 20);
                record.FirstSwitched = ReadBE32(input, at + 24);
                record.LastSwitched = ReadBE32(input, at + 28);
                record.SourcePort = ReadBE16(input, at + 32);
                record.DestinationPort = ReadBE16(input, at + 34);
                record.TcpFlags = static_cast<UInt8>(input[at + 37]);
                record.Protocol = static_cast<UInt8>(input[at + 38]);
                record.Tos = static_cast<UInt8>(input[at + 39]);
                record.SourceAs = ReadBE16(input, at + 40);
                record.DestinationAs = ReadBE16(input, at + 42);
                record.SourceMask = static_cast<UInt8>(input[at + 44]);
                record.DestinationMask = static_cast<UInt8>(input[at + 45]);
                document.Records.PushBack(std::move(record));
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 NetFlow v5 报文；非法文档返回空串。</summary>
        [[nodiscard]] static String Write(const NetflowV5Document& document)
        {
            if (document.Records.Count() > 30) { return String(); }
            String output;
            AppendBE16(5, output);
            AppendBE16(static_cast<UInt16>(document.Records.Count()), output);
            AppendBE32(document.SysUptime, output);
            AppendBE32(document.UnixSeconds, output);
            AppendBE32(document.UnixNanoseconds, output);
            AppendBE32(document.FlowSequence, output);
            output.PushBack(static_cast<char>(document.EngineType));
            output.PushBack(static_cast<char>(document.EngineId));
            AppendBE16(document.SamplingInterval, output);
            for (SizeType i = 0; i < document.Records.Count(); ++i)
            {
                const NetflowV5Record& record = document.Records[i];
                if (!AppendIpv4(record.SourceAddress, output) ||
                    !AppendIpv4(record.DestinationAddress, output) ||
                    !AppendIpv4(record.NextHopAddress, output))
                {
                    return String();
                }
                AppendBE16(record.InputInterface, output);
                AppendBE16(record.OutputInterface, output);
                AppendBE32(record.PacketCount, output);
                AppendBE32(record.OctetCount, output);
                AppendBE32(record.FirstSwitched, output);
                AppendBE32(record.LastSwitched, output);
                AppendBE16(record.SourcePort, output);
                AppendBE16(record.DestinationPort, output);
                output.PushBack('\0');
                output.PushBack(static_cast<char>(record.TcpFlags));
                output.PushBack(static_cast<char>(record.Protocol));
                output.PushBack(static_cast<char>(record.Tos));
                AppendBE16(record.SourceAs, output);
                AppendBE16(record.DestinationAs, output);
                output.PushBack(static_cast<char>(record.SourceMask));
                output.PushBack(static_cast<char>(record.DestinationMask));
                AppendBE16(0, output);
            }
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static String FormatIpv4(StringView bytes)
        {
            return String(std::to_string(static_cast<unsigned char>(bytes[0])).c_str()) +
                   String(".") +
                   String(std::to_string(static_cast<unsigned char>(bytes[1])).c_str()) +
                   String(".") +
                   String(std::to_string(static_cast<unsigned char>(bytes[2])).c_str()) +
                   String(".") +
                   String(std::to_string(static_cast<unsigned char>(bytes[3])).c_str());
        }

        [[nodiscard]] static bool AppendIpv4(StringView text, String& output)
        {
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
