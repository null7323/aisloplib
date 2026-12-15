#pragma once

// ============================================================================
//  ASL/Formats/Pcap.h
//  pcap（libpcap 抓包）文件解析与写出
//
//  背景
//  --------------------------------------------------------------------------
//  pcap 文件由一个 24 字节全局头（魔数、版本 2.4、时区、快照长度、链路类型）
//  和若干 16 字节记录头（秒、微秒/纳秒、捕获长度、原始长度）加数据组成。
//  魔数同时表示字节序与时间戳精度：A1B2C3D4 为微秒大端，D4C3B2A1 为微秒
//  小端，A1B23C4D / 4D3CB2A1 为纳秒版本。本模块只处理经典 pcap，不含 pcapng。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 版本必须 2.4，快照长度 1..16 MiB，链路类型任意；
//  * 记录捕获长度不得超过剩余数据与 16 MiB，原始长度不得小于捕获长度；
//  * 时间戳小数部分必须小于 10^6（微秒）或 10^9（纳秒）；
//  * 记录数上限 2^20，解析要求文件恰好由完整记录组成；
//  * 写出统一使用小端微秒格式，保留记录中的原始长度。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <vector>

namespace ASL::Formats
{
    /// <summary>一条 pcap 记录。</summary>
    struct PcapRecord final
    {
        /// <summary>时间戳秒。</summary>
        UInt32 TimestampSeconds = 0;
        /// <summary>时间戳小数部分（微秒或纳秒，取决于文件）。</summary>
        UInt32 TimestampFraction = 0;
        /// <summary>线上原始长度。</summary>
        UInt32 OriginalLength = 0;
        /// <summary>实际捕获的数据。</summary>
        std::vector<UInt8> Data;
    };

    /// <summary>一个 pcap 文件。</summary>
    struct PcapFile final
    {
        /// <summary>是否纳秒时间戳。</summary>
        bool Nanosecond = false;
        /// <summary>快照长度。</summary>
        UInt32 SnapLength = 0;
        /// <summary>链路类型（如 1 = Ethernet）。</summary>
        UInt32 LinkType = 0;
        /// <summary>记录。</summary>
        std::vector<PcapRecord> Records;
    };

    /// <summary>pcap 解析与写出。</summary>
    class PcapCodec final
    {
    public:
        /// <summary>全局头长度。</summary>
        static constexpr SizeType GlobalHeaderSize = 24;
        /// <summary>记录头长度。</summary>
        static constexpr SizeType RecordHeaderSize = 16;
        /// <summary>单条记录捕获长度上限。</summary>
        static constexpr SizeType MaximumRecordSize = 16u << 20;
        /// <summary>记录数上限。</summary>
        static constexpr SizeType MaximumRecords = 1u << 20;

        /// <summary>构造 <c>PcapCodec</c>：按参数初始化实例。</summary>
        PcapCodec() = delete;

        /// <summary>解析一个 pcap 文件。</summary>
        /// <param name="data">文件起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="file">输出；失败时保持原值。</param>
        /// <returns>头、记录与时间戳都合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        PcapFile& file)
        {
            if (data == nullptr || size < GlobalHeaderSize)
            {
                return false;
            }
            bool bigEndian = false;
            bool nanosecond = false;
            if (data[0] == 0xA1 && data[1] == 0xB2 && data[2] == 0xC3
                && data[3] == 0xD4)
            {
                bigEndian = true;
            }
            else if (data[0] == 0xD4 && data[1] == 0xC3 && data[2] == 0xB2
                     && data[3] == 0xA1)
            {
                bigEndian = false;
            }
            else if (data[0] == 0xA1 && data[1] == 0xB2 && data[2] == 0x3C
                     && data[3] == 0x4D)
            {
                bigEndian = true;
                nanosecond = true;
            }
            else if (data[0] == 0x4D && data[1] == 0x3C && data[2] == 0xB2
                     && data[3] == 0xA1)
            {
                bigEndian = false;
                nanosecond = true;
            }
            else
            {
                return false;
            }
            const SizeType major = ReadUInt16(data + 4, bigEndian);
            const SizeType minor = ReadUInt16(data + 6, bigEndian);
            if (major != 2 || minor != 4)
            {
                return false;
            }
            const UInt32 snapLength = ReadUInt32(data + 16, bigEndian);
            if (snapLength == 0 || snapLength > MaximumRecordSize)
            {
                return false;
            }
            PcapFile parsed;
            parsed.Nanosecond = nanosecond;
            parsed.SnapLength = snapLength;
            parsed.LinkType = ReadUInt32(data + 20, bigEndian);
            const UInt32 fractionLimit = nanosecond ? 1000000000u : 1000000u;

            SizeType position = GlobalHeaderSize;
            while (position < size)
            {
                if (size - position < RecordHeaderSize
                    || parsed.Records.size() >= MaximumRecords)
                {
                    return false;
                }
                PcapRecord record;
                record.TimestampSeconds =
                    ReadUInt32(data + position, bigEndian);
                record.TimestampFraction =
                    ReadUInt32(data + position + 4, bigEndian);
                const UInt32 captured =
                    ReadUInt32(data + position + 8, bigEndian);
                record.OriginalLength =
                    ReadUInt32(data + position + 12, bigEndian);
                if (captured > MaximumRecordSize
                    || captured > size - position - RecordHeaderSize
                    || record.TimestampFraction >= fractionLimit
                    || record.OriginalLength < captured)
                {
                    return false;
                }
                record.Data.assign(data + position + RecordHeaderSize,
                                   data + position + RecordHeaderSize + captured);
                parsed.Records.push_back(std::move(record));
                position += RecordHeaderSize + captured;
            }
            file = std::move(parsed);
            return true;
        }

        /// <summary>写出一份 pcap 文件（小端微秒格式）。</summary>
        /// <param name="file">文件内容。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>快照长度、记录长度与时间戳都合法时返回 true。</returns>
        [[nodiscard]] static bool Write(const PcapFile& file,
                                        std::vector<UInt8>& output)
        {
            output.clear();
            if (file.SnapLength == 0 || file.SnapLength > MaximumRecordSize
                || file.Records.size() > MaximumRecords)
            {
                return false;
            }
            const UInt32 fractionLimit =
                file.Nanosecond ? 1000000000u : 1000000u;
            for (const PcapRecord& record : file.Records)
            {
                if (record.Data.size() > MaximumRecordSize
                    || record.OriginalLength < record.Data.size()
                    || record.TimestampFraction >= fractionLimit)
                {
                    return false;
                }
            }
            output.reserve(GlobalHeaderSize + file.Records.size()
                                                  * RecordHeaderSize);
            if (file.Nanosecond)
            {
                AppendUInt32(output, 0xA1B23C4Du);  // 写出时用大端魔数占位
            }
            else
            {
                AppendUInt32(output, 0xA1B2C3D4u);
            }
            // 上面的魔数按小端写出，字节为 D4 C3 B2 A1 / 4D 3C B2 A1。
            AppendUInt16(output, 2);
            AppendUInt16(output, 4);
            AppendUInt32(output, 0);
            AppendUInt32(output, 0);
            AppendUInt32(output, file.SnapLength);
            AppendUInt32(output, file.LinkType);
            for (const PcapRecord& record : file.Records)
            {
                AppendUInt32(output, record.TimestampSeconds);
                AppendUInt32(output, record.TimestampFraction);
                AppendUInt32(output,
                             static_cast<UInt32>(record.Data.size()));
                AppendUInt32(output, record.OriginalLength);
                output.insert(output.end(), record.Data.begin(),
                              record.Data.end());
            }
            return true;
        }

        /// <summary>把记录时间戳换算为秒（浮点）。</summary>
        /// <param name="record">记录。</param>
        /// <param name="nanosecond">文件是否为纳秒精度。</param>
        /// <returns>秒数。</returns>
        [[nodiscard]] static double Timestamp(const PcapRecord& record,
                                              bool nanosecond) noexcept
        {
            const double divisor = nanosecond ? 1000000000.0 : 1000000.0;
            return static_cast<double>(record.TimestampSeconds)
                   + static_cast<double>(record.TimestampFraction) / divisor;
        }

    private:
        /// <summary>按字节序读 16 位。</summary>
        [[nodiscard]] static UInt16 ReadUInt16(const UInt8* data,
                                               bool bigEndian) noexcept
        {
            if (bigEndian)
            {
                return static_cast<UInt16>(
                    (static_cast<UInt16>(data[0]) << 8) | data[1]);
            }
            return static_cast<UInt16>(
                data[0] | (static_cast<UInt16>(data[1]) << 8));
        }

        /// <summary>按字节序读 32 位。</summary>
        [[nodiscard]] static UInt32 ReadUInt32(const UInt8* data,
                                               bool bigEndian) noexcept
        {
            if (bigEndian)
            {
                return (static_cast<UInt32>(data[0]) << 24)
                       | (static_cast<UInt32>(data[1]) << 16)
                       | (static_cast<UInt32>(data[2]) << 8)
                       | static_cast<UInt32>(data[3]);
            }
            return static_cast<UInt32>(data[0])
                   | (static_cast<UInt32>(data[1]) << 8)
                   | (static_cast<UInt32>(data[2]) << 16)
                   | (static_cast<UInt32>(data[3]) << 24);
        }

        /// <summary>追加小端 16 位。</summary>
        static void AppendUInt16(std::vector<UInt8>& output, UInt16 value)
        {
            output.push_back(static_cast<UInt8>(value & 0xFF));
            output.push_back(static_cast<UInt8>(value >> 8));
        }

        /// <summary>追加小端 32 位。</summary>
        static void AppendUInt32(std::vector<UInt8>& output, UInt32 value)
        {
            output.push_back(static_cast<UInt8>(value & 0xFF));
            output.push_back(static_cast<UInt8>((value >> 8) & 0xFF));
            output.push_back(static_cast<UInt8>((value >> 16) & 0xFF));
            output.push_back(static_cast<UInt8>(value >> 24));
        }
    };
}  // namespace ASL::Formats
