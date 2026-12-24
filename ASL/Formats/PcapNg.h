// ============================================================================
//  ASL/Formats/PcapNg.h
//  pcapng 抓包文件读写（SHB / IDB / EPB 三种块）。
//
//    * 支持小端与大端字节序的读取（以 SHB 的字节序魔数判定），写出固定小端；
//    * 接口块读取 linktype / snaplen / if_name（选项 2）/ if_tsresol（选项 9）；
//    * 增强包块读取接口号、时间戳高低 32 位、捕获长度与原始长度、数据（4 字节对齐）；
//    * 未知块类型按长度跳过；块长度不一致、截断、魔数错误均返回 false 且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_PCAPNG_H
#define ASL_FORMATS_PCAPNG_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>pcapng 接口描述。</summary>
    struct PcapNgInterface
    {
        /// <summary>链路类型（1 = Ethernet）。</summary>
        UInt16 LinkType = 1;
        /// <summary>捕获长度上限（0 = 不限）。</summary>
        UInt32 SnapLength = 0;
        /// <summary>接口名称（if_name）。</summary>
        String Name;
        /// <summary>时间戳精度指数（if_tsresol，默认 6 = 微秒）。</summary>
        UInt8 TimestampResolution = 6;
    };

    /// <summary>pcapng 数据包。</summary>
    struct PcapNgPacket
    {
        /// <summary>接口下标。</summary>
        UInt32 InterfaceId = 0;
        /// <summary>时间戳（按接口精度计数的原始值）。</summary>
        UInt64 Timestamp = 0;
        /// <summary>捕获到的字节。</summary>
        Collections::List<Byte> Data;
        /// <summary>原始长度（可能大于捕获长度）。</summary>
        UInt32 OriginalLength = 0;
    };

    /// <summary>一份 pcapng 文档。</summary>
    struct PcapNgDocument
    {
        /// <summary>文件是否为大端字节序（仅解析时置位）。</summary>
        bool BigEndian = false;
        /// <summary>接口列表。</summary>
        Collections::List<PcapNgInterface> Interfaces;
        /// <summary>数据包列表。</summary>
        Collections::List<PcapNgPacket> Packets;
    };

    /// <summary>pcapng 编解码器。</summary>
    class PcapNg final
    {
    public:
        /// <summary>段头块类型。</summary>
        static constexpr UInt32 BlockSectionHeader = 0x0A0D0D0Au;
        /// <summary>接口描述块类型。</summary>
        static constexpr UInt32 BlockInterfaceDescription = 0x00000001u;
        /// <summary>增强包块类型。</summary>
        static constexpr UInt32 BlockEnhancedPacket = 0x00000006u;
        /// <summary>字节序魔数。</summary>
        static constexpr UInt32 ByteOrderMagic = 0x1A2B3C4Du;

        /// <summary>解析 pcapng 数据。</summary>
        /// <param name="data">数据指针。</param>
        /// <param name="length">字节数。</param>
        /// <param name="document">输出文档；失败时保持不变。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const void* data, SizeType length, PcapNgDocument& document,
                          String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (data == nullptr || length < 28)
            {
                SetError(error, "数据过短");
                return false;
            }
            const Byte* bytes = static_cast<const Byte*>(data);
            if (ReadUInt32(bytes, 0, false) != BlockSectionHeader)
            {
                SetError(error, "缺少段头块");
                return false;
            }
            bool big = false;
            const UInt32 magicLittle = ReadUInt32(bytes, 8, false);
            if (magicLittle == ByteOrderMagic)
            {
                big = false;
            }
            else if (ReadUInt32(bytes, 8, true) == ByteOrderMagic)
            {
                big = true;
            }
            else
            {
                SetError(error, "字节序魔数错误");
                return false;
            }
            PcapNgDocument parsed;
            parsed.BigEndian = big;
            SizeType position = 0;
            bool sawSection = false;
            while (position + 12 <= length)
            {
                const UInt32 type = ReadUInt32(bytes, position, big);
                const UInt32 total = ReadUInt32(bytes, position + 4, big);
                if (total < 12 || (total % 4) != 0 || position + total > length)
                {
                    SetError(error, "块长度非法");
                    return false;
                }
                if (ReadUInt32(bytes, position + total - 4, big) != total)
                {
                    SetError(error, "块长度前后不一致");
                    return false;
                }
                const SizeType bodyStart = position + 8;
                const SizeType bodyEnd = position + total - 4;
                if (type == BlockSectionHeader)
                {
                    sawSection = true;
                }
                else if (type == BlockInterfaceDescription)
                {
                    if (bodyEnd - bodyStart < 8)
                    {
                        SetError(error, "接口块过短");
                        return false;
                    }
                    PcapNgInterface interfaceInfo;
                    interfaceInfo.LinkType = ReadUInt16(bytes, bodyStart, big);
                    interfaceInfo.SnapLength = ReadUInt32(bytes, bodyStart + 4, big);
                    if (!ParseInterfaceOptions(bytes, bodyStart + 8, bodyEnd, big,
                                               interfaceInfo, error))
                    {
                        return false;
                    }
                    parsed.Interfaces.PushBack(std::move(interfaceInfo));
                }
                else if (type == BlockEnhancedPacket)
                {
                    if (bodyEnd - bodyStart < 20)
                    {
                        SetError(error, "数据包块过短");
                        return false;
                    }
                    PcapNgPacket packet;
                    packet.InterfaceId = ReadUInt32(bytes, bodyStart, big);
                    const UInt64 timestampHigh = ReadUInt32(bytes, bodyStart + 4, big);
                    const UInt64 timestampLow = ReadUInt32(bytes, bodyStart + 8, big);
                    packet.Timestamp = (timestampHigh << 32) | timestampLow;
                    const UInt32 captured = ReadUInt32(bytes, bodyStart + 12, big);
                    packet.OriginalLength = ReadUInt32(bytes, bodyStart + 16, big);
                    if (bodyStart + 20 + captured > bodyEnd)
                    {
                        SetError(error, "数据包长度越界");
                        return false;
                    }
                    for (SizeType index = 0; index < captured; ++index)
                    {
                        packet.Data.PushBack(bytes[bodyStart + 20 + index]);
                    }
                    parsed.Packets.PushBack(std::move(packet));
                }
                // 其他块类型按长度跳过
                position += total;
            }
            if (!sawSection)
            {
                SetError(error, "缺少段头块");
                return false;
            }
            document = std::move(parsed);
            return true;
        }

        /// <summary>生成 pcapng 数据（小端）。</summary>
        /// <param name="document">文档。</param>
        /// <param name="output">输出字节（会先清空）。</param>
        /// <returns>成功返回 true。</returns>
        static bool Write(const PcapNgDocument& document, Collections::List<Byte>& output)
        {
            output.Clear();
            // 段头块
            Collections::List<Byte> section;
            AppendUInt32(section, ByteOrderMagic);
            AppendUInt16(section, 1);
            AppendUInt16(section, 0);
            AppendUInt64(section, 0xFFFFFFFFFFFFFFFFull);
            AppendBlock(output, BlockSectionHeader, section);

            for (SizeType index = 0; index < document.Interfaces.Count(); ++index)
            {
                const PcapNgInterface& interfaceInfo = document.Interfaces[index];
                Collections::List<Byte> body;
                AppendUInt16(body, interfaceInfo.LinkType);
                AppendUInt16(body, 0);
                AppendUInt32(body, interfaceInfo.SnapLength);
                if (!interfaceInfo.Name.IsEmpty())
                {
                    AppendOption(body, 2, interfaceInfo.Name);
                }
                if (interfaceInfo.TimestampResolution != 6)
                {
                    Collections::List<Byte> value;
                    value.PushBack(interfaceInfo.TimestampResolution);
                    AppendOptionBytes(body, 9, value);
                }
                AppendOptionEnd(body);
                AppendBlock(output, BlockInterfaceDescription, body);
            }

            for (SizeType index = 0; index < document.Packets.Count(); ++index)
            {
                const PcapNgPacket& packet = document.Packets[index];
                Collections::List<Byte> body;
                AppendUInt32(body, packet.InterfaceId);
                AppendUInt32(body, static_cast<UInt32>(packet.Timestamp >> 32));
                AppendUInt32(body, static_cast<UInt32>(packet.Timestamp & 0xFFFFFFFFull));
                AppendUInt32(body, static_cast<UInt32>(packet.Data.Count()));
                AppendUInt32(body, packet.OriginalLength == 0
                                       ? static_cast<UInt32>(packet.Data.Count())
                                       : packet.OriginalLength);
                for (SizeType byte = 0; byte < packet.Data.Count(); ++byte)
                {
                    body.PushBack(packet.Data[byte]);
                }
                while ((body.Count() % 4) != 0) { body.PushBack(0); }
                AppendBlock(output, BlockEnhancedPacket, body);
            }
            return true;
        }

        /// <summary>把包时间戳换算为秒。</summary>
        /// <param name="packet">数据包。</param>
        /// <param name="interfaceInfo">所属接口。</param>
        /// <returns>秒数（接口缺失按微秒解释）。</returns>
        static double TimestampSeconds(const PcapNgPacket& packet,
                                       const PcapNgInterface* interfaceInfo)
        {
            const UInt8 resolution =
                interfaceInfo == nullptr ? 6 : interfaceInfo->TimestampResolution;
            double divisor = 1.0;
            for (UInt8 index = 0; index < resolution; ++index) { divisor *= 10.0; }
            return static_cast<double>(packet.Timestamp) / divisor;
        }

    private:
        /// <summary>设置错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">说明。</param>
        static void SetError(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
        }

        /// <summary>读 16 位整数。</summary>
        /// <param name="bytes">数据。</param>
        /// <param name="offset">偏移。</param>
        /// <param name="big">是否大端。</param>
        /// <returns>数值。</returns>
        static UInt16 ReadUInt16(const Byte* bytes, SizeType offset, bool big) noexcept
        {
            if (big)
            {
                return static_cast<UInt16>((static_cast<UInt16>(bytes[offset]) << 8) |
                                           bytes[offset + 1]);
            }
            return static_cast<UInt16>(bytes[offset] |
                                       (static_cast<UInt16>(bytes[offset + 1]) << 8));
        }

        /// <summary>读 32 位整数。</summary>
        /// <param name="bytes">数据。</param>
        /// <param name="offset">偏移。</param>
        /// <param name="big">是否大端。</param>
        /// <returns>数值。</returns>
        static UInt32 ReadUInt32(const Byte* bytes, SizeType offset, bool big) noexcept
        {
            if (big)
            {
                return (static_cast<UInt32>(bytes[offset]) << 24) |
                       (static_cast<UInt32>(bytes[offset + 1]) << 16) |
                       (static_cast<UInt32>(bytes[offset + 2]) << 8) |
                       static_cast<UInt32>(bytes[offset + 3]);
            }
            return static_cast<UInt32>(bytes[offset]) |
                   (static_cast<UInt32>(bytes[offset + 1]) << 8) |
                   (static_cast<UInt32>(bytes[offset + 2]) << 16) |
                   (static_cast<UInt32>(bytes[offset + 3]) << 24);
        }

        /// <summary>解析接口选项。</summary>
        /// <param name="bytes">数据。</param>
        /// <param name="start">选项起始偏移。</param>
        /// <param name="end">块体结束偏移。</param>
        /// <param name="big">是否大端。</param>
        /// <param name="interfaceInfo">输出接口。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseInterfaceOptions(const Byte* bytes, SizeType start, SizeType end,
                                          bool big, PcapNgInterface& interfaceInfo,
                                          String* error)
        {
            SizeType position = start;
            while (position + 4 <= end)
            {
                const UInt16 code = ReadUInt16(bytes, position, big);
                const UInt16 length = ReadUInt16(bytes, position + 2, big);
                position += 4;
                if (code == 0) { break; }
                if (position + length > end)
                {
                    SetError(error, "选项长度越界");
                    return false;
                }
                if (code == 2)
                {
                    interfaceInfo.Name = String(reinterpret_cast<const char*>(bytes + position),
                                                length);
                }
                else if (code == 9 && length >= 1)
                {
                    interfaceInfo.TimestampResolution = bytes[position];
                }
                position += (static_cast<SizeType>(length) + 3) & ~static_cast<SizeType>(3);
            }
            return true;
        }

        /// <summary>追加 16 位小端整数。</summary>
        /// <param name="output">输出。</param>
        /// <param name="value">数值。</param>
        static void AppendUInt16(Collections::List<Byte>& output, UInt16 value)
        {
            output.PushBack(static_cast<Byte>(value & 0xFFu));
            output.PushBack(static_cast<Byte>((value >> 8) & 0xFFu));
        }

        /// <summary>追加 32 位小端整数。</summary>
        /// <param name="output">输出。</param>
        /// <param name="value">数值。</param>
        static void AppendUInt32(Collections::List<Byte>& output, UInt32 value)
        {
            output.PushBack(static_cast<Byte>(value & 0xFFu));
            output.PushBack(static_cast<Byte>((value >> 8) & 0xFFu));
            output.PushBack(static_cast<Byte>((value >> 16) & 0xFFu));
            output.PushBack(static_cast<Byte>((value >> 24) & 0xFFu));
        }

        /// <summary>追加 64 位小端整数。</summary>
        /// <param name="output">输出。</param>
        /// <param name="value">数值。</param>
        static void AppendUInt64(Collections::List<Byte>& output, UInt64 value)
        {
            for (Int32 shift = 0; shift < 64; shift += 8)
            {
                output.PushBack(static_cast<Byte>((value >> shift) & 0xFFu));
            }
        }

        /// <summary>追加字符串选项。</summary>
        /// <param name="output">输出。</param>
        /// <param name="code">选项码。</param>
        /// <param name="value">文本。</param>
        static void AppendOption(Collections::List<Byte>& output, UInt16 code,
                                 const String& value)
        {
            Collections::List<Byte> bytes;
            const SizeType valueLength = value.Length();
            for (SizeType index = 0; index < valueLength; ++index)
            {
                bytes.PushBack(static_cast<Byte>(value.Data()[index]));
            }
            AppendOptionBytes(output, code, bytes);
        }

        /// <summary>追加字节选项（自动 4 字节填充）。</summary>
        /// <param name="output">输出。</param>
        /// <param name="code">选项码。</param>
        /// <param name="value">字节。</param>
        static void AppendOptionBytes(Collections::List<Byte>& output, UInt16 code,
                                      const Collections::List<Byte>& value)
        {
            AppendUInt16(output, code);
            AppendUInt16(output, static_cast<UInt16>(value.Count()));
            for (SizeType index = 0; index < value.Count(); ++index)
            {
                output.PushBack(value[index]);
            }
            const SizeType padding = (4 - (value.Count() % 4)) % 4;
            for (SizeType index = 0; index < padding; ++index)
            {
                output.PushBack(0);
            }
        }

        /// <summary>追加选项结束标记。</summary>
        /// <param name="output">输出。</param>
        static void AppendOptionEnd(Collections::List<Byte>& output)
        {
            AppendUInt16(output, 0);
            AppendUInt16(output, 0);
        }

        /// <summary>追加一个完整块（类型 + 长度 + 体 + 尾部长度）。</summary>
        /// <param name="output">输出。</param>
        /// <param name="type">块类型。</param>
        /// <param name="body">块体。</param>
        static void AppendBlock(Collections::List<Byte>& output, UInt32 type,
                                Collections::List<Byte>& body)
        {
            while ((body.Count() % 4) != 0) { body.PushBack(0); }
            const UInt32 total = static_cast<UInt32>(body.Count() + 12);
            AppendUInt32(output, type);
            AppendUInt32(output, total);
            for (SizeType index = 0; index < body.Count(); ++index)
            {
                output.PushBack(body[index]);
            }
            AppendUInt32(output, total);
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_PCAPNG_H
