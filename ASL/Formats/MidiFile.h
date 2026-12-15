#pragma once

// ============================================================================
//  ASL/Formats/MidiFile.h
//  Standard MIDI File（SMF）解析与写出
//
//  背景
//  --------------------------------------------------------------------------
//  SMF 由 "MThd" 头（格式 0/1/2、轨道数、division）与若干 "MTrk" 轨道块组成。
//  轨道内每个事件先是可变长 delta 时间，再是通道消息（8x..Ex）、元事件（FF）
//  或系统专用消息（F0/F7）。通道消息支持运行状态：省略状态字节时沿用上一个
//  通道状态。division 最高位为 0 表示每四分音符 tick 数，为 1 表示 SMPTE。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 只接受格式 0..2；格式 0 必须恰有 1 条轨道；division 不得为 0；
//  * VLQ 最多 4 字节、值不超过 0x0FFFFFFF；数据字节必须小于 0x80；
//  * 元事件与系统专用事件会清除运行状态；其余系统状态（F1..FE）拒绝；
//  * 轨道数上限 1024、单轨事件上限 100 万、单轨字节上限 16 MiB；
//  * 解析要求所有轨道块恰好铺满文件，写出时每条通道消息都带完整状态字节。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <vector>

namespace ASL::Formats
{
    /// <summary>一个 MIDI 事件。</summary>
    struct MidiEvent final
    {
        /// <summary>相对上一个事件的 tick 数（不超过 0x0FFFFFFF）。</summary>
        UInt32 Delta = 0;
        /// <summary>状态字节；0xFF 为元事件，F0/F7 为系统专用。</summary>
        UInt8 Status = 0;
        /// <summary>元事件类型（仅 Status=0xFF）。</summary>
        UInt8 MetaType = 0;
        /// <summary>通道消息的数据字节，或元/系统专用事件的负载。</summary>
        std::vector<UInt8> Data;
    };

    /// <summary>一条轨道。</summary>
    struct MidiTrack final
    {
        /// <summary>事件。</summary>
        std::vector<MidiEvent> Events;
    };

    /// <summary>一个 MIDI 文件。</summary>
    struct MidiFile final
    {
        /// <summary>格式 0/1/2。</summary>
        UInt16 Format = 1;
        /// <summary>division 原始值（SMPTE 时最高位为 1）。</summary>
        UInt16 Division = 480;
        /// <summary>轨道。</summary>
        std::vector<MidiTrack> Tracks;
    };

    /// <summary>SMF 解析与写出。</summary>
    class MidiCodec final
    {
    public:
        /// <summary>轨道数上限。</summary>
        static constexpr SizeType MaximumTracks = 1024;
        /// <summary>单轨事件上限。</summary>
        static constexpr SizeType MaximumEvents = 1000000;
        /// <summary>单轨字节上限。</summary>
        static constexpr SizeType MaximumTrackBytes = 16u << 20;
        /// <summary>delta 上限。</summary>
        static constexpr UInt32 MaximumDelta = 0x0FFFFFFFu;

        /// <summary>构造 <c>MidiCodec</c>：按参数初始化实例。</summary>
        MidiCodec() = delete;

        /// <summary>解析一个 SMF 文件。</summary>
        /// <param name="data">文件起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="file">输出；失败时保持原值。</param>
        /// <returns>头部、轨道与事件都合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        MidiFile& file)
        {
            if (data == nullptr || size < 14
                || !EqualsId(data, "MThd"))
            {
                return false;
            }
            const SizeType headerLength = ReadUInt32Big(data + 4);
            if (headerLength != 6)
            {
                return false;
            }
            const UInt16 format = ReadUInt16Big(data + 8);
            const SizeType trackCount = ReadUInt16Big(data + 10);
            const UInt16 division = ReadUInt16Big(data + 12);
            if (format > 2 || trackCount == 0
                || trackCount > MaximumTracks || division == 0
                || (format == 0 && trackCount != 1))
            {
                return false;
            }
            MidiFile parsed;
            parsed.Format = format;
            parsed.Division = division;
            SizeType position = 14;
            for (SizeType trackIndex = 0; trackIndex < trackCount;
                 ++trackIndex)
            {
                if (size - position < 8
                    || !EqualsId(data + position, "MTrk"))
                {
                    return false;
                }
                const SizeType length =
                    ReadUInt32Big(data + position + 4);
                if (length > MaximumTrackBytes
                    || length > size - position - 8)
                {
                    return false;
                }
                const SizeType start = position + 8;
                const SizeType end = start + length;
                MidiTrack track;
                if (!ParseTrack(data, start, end, track))
                {
                    return false;
                }
                parsed.Tracks.push_back(std::move(track));
                position = end;
            }
            if (position != size)
            {
                return false;
            }
            file = std::move(parsed);
            return true;
        }

        /// <summary>写出一份 SMF 文件。</summary>
        /// <param name="file">文件内容。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>格式、轨道与事件都合法时返回 true。</returns>
        [[nodiscard]] static bool Write(const MidiFile& file,
                                        std::vector<UInt8>& output)
        {
            output.clear();
            if (file.Format > 2 || file.Division == 0
                || file.Tracks.empty()
                || file.Tracks.size() > MaximumTracks
                || (file.Format == 0 && file.Tracks.size() != 1))
            {
                return false;
            }
            std::vector<std::vector<UInt8>> tracks;
            tracks.reserve(file.Tracks.size());
            for (const MidiTrack& track : file.Tracks)
            {
                if (track.Events.size() > MaximumEvents)
                {
                    return false;
                }
                std::vector<UInt8> bytes;
                for (const MidiEvent& event : track.Events)
                {
                    if (event.Delta > MaximumDelta
                        || event.Data.size() > MaximumTrackBytes)
                    {
                        return false;
                    }
                    AppendVariable(bytes, event.Delta);
                    if (event.Status >= 0x80 && event.Status <= 0xEF)
                    {
                        const SizeType expected =
                            DataBytes(event.Status) == 1 ? 1u : 2u;
                        if (event.Data.size() != expected)
                        {
                            return false;
                        }
                        for (UInt8 value : event.Data)
                        {
                            if (value >= 0x80)
                            {
                                return false;
                            }
                        }
                        bytes.push_back(event.Status);
                        bytes.insert(bytes.end(), event.Data.begin(),
                                     event.Data.end());
                    }
                    else if (event.Status == 0xFF)
                    {
                        bytes.push_back(0xFF);
                        bytes.push_back(event.MetaType);
                        AppendVariable(bytes,
                                       static_cast<UInt32>(event.Data.size()));
                        bytes.insert(bytes.end(), event.Data.begin(),
                                     event.Data.end());
                    }
                    else if (event.Status == 0xF0 || event.Status == 0xF7)
                    {
                        bytes.push_back(event.Status);
                        AppendVariable(bytes,
                                       static_cast<UInt32>(event.Data.size()));
                        bytes.insert(bytes.end(), event.Data.begin(),
                                     event.Data.end());
                    }
                    else
                    {
                        return false;
                    }
                    if (bytes.size() > MaximumTrackBytes)
                    {
                        return false;
                    }
                }
                tracks.push_back(std::move(bytes));
            }
            output.reserve(14);
            AppendId(output, "MThd");
            AppendUInt32Big(output, 6);
            AppendUInt16Big(output, file.Format);
            AppendUInt16Big(output,
                            static_cast<UInt16>(file.Tracks.size()));
            AppendUInt16Big(output, file.Division);
            for (const std::vector<UInt8>& track : tracks)
            {
                AppendId(output, "MTrk");
                AppendUInt32Big(output, static_cast<UInt32>(track.size()));
                output.insert(output.end(), track.begin(), track.end());
            }
            return true;
        }

    private:
        /// <summary>解析一条轨道的事件。</summary>
        [[nodiscard]] static bool ParseTrack(const UInt8* data, SizeType start,
                                             SizeType end, MidiTrack& track)
        {
            SizeType position = start;
            UInt8 running = 0;
            while (position < end)
            {
                if (track.Events.size() >= MaximumEvents)
                {
                    return false;
                }
                UInt32 delta = 0;
                if (!ReadVariable(data, position, end, delta))
                {
                    return false;
                }
                if (position >= end)
                {
                    return false;
                }
                MidiEvent event;
                event.Delta = delta;
                UInt8 status = data[position++];
                if (status < 0x80)
                {
                    if (running == 0)
                    {
                        return false;
                    }
                    event.Status = running;
                    event.Data.push_back(status);
                    const SizeType count = DataBytes(running);
                    while (event.Data.size() < count)
                    {
                        if (position >= end || data[position] >= 0x80)
                        {
                            return false;
                        }
                        event.Data.push_back(data[position++]);
                    }
                }
                else if (status >= 0x80 && status <= 0xEF)
                {
                    running = status;
                    event.Status = status;
                    const SizeType count = DataBytes(status);
                    for (SizeType index = 0; index < count; ++index)
                    {
                        if (position >= end || data[position] >= 0x80)
                        {
                            return false;
                        }
                        event.Data.push_back(data[position++]);
                    }
                }
                else if (status == 0xFF)
                {
                    running = 0;
                    if (position >= end)
                    {
                        return false;
                    }
                    event.Status = 0xFF;
                    event.MetaType = data[position++];
                    UInt32 length = 0;
                    if (!ReadVariable(data, position, end, length)
                        || length > end - position)
                    {
                        return false;
                    }
                    event.Data.assign(data + position,
                                      data + position + length);
                    position += length;
                }
                else if (status == 0xF0 || status == 0xF7)
                {
                    running = 0;
                    event.Status = status;
                    UInt32 length = 0;
                    if (!ReadVariable(data, position, end, length)
                        || length > end - position)
                    {
                        return false;
                    }
                    event.Data.assign(data + position,
                                      data + position + length);
                    position += length;
                }
                else
                {
                    return false;
                }
                track.Events.push_back(std::move(event));
            }
            return true;
        }

        /// <summary>读 VLQ（最多 4 字节）。</summary>
        [[nodiscard]] static bool ReadVariable(const UInt8* data,
                                               SizeType& position,
                                               SizeType end, UInt32& value)
        {
            value = 0;
            for (SizeType index = 0; index < 4; ++index)
            {
                if (position >= end)
                {
                    return false;
                }
                const UInt8 byte = data[position++];
                value = (value << 7) | (byte & 0x7Fu);
                if ((byte & 0x80u) == 0)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>写 VLQ。</summary>
        static void AppendVariable(std::vector<UInt8>& output, UInt32 value)
        {
            UInt8 buffer[4];
            SizeType count = 0;
            do
            {
                buffer[count++] = static_cast<UInt8>(value & 0x7Fu);
                value >>= 7;
            } while (value != 0 && count < 4);
            while (count > 1)
            {
                --count;
                output.push_back(static_cast<UInt8>(buffer[count] | 0x80u));
            }
            output.push_back(buffer[0]);
        }

        /// <summary>通道消息的数据字节数量。</summary>
        [[nodiscard]] static SizeType DataBytes(UInt8 status) noexcept
        {
            const UInt8 high = static_cast<UInt8>(status >> 4);
            return (high == 0xC || high == 0xD) ? 1 : 2;
        }

        /// <summary>四字节标识比较。</summary>
        [[nodiscard]] static bool EqualsId(const UInt8* data,
                                           const char* id) noexcept
        {
            return data[0] == static_cast<UInt8>(id[0])
                   && data[1] == static_cast<UInt8>(id[1])
                   && data[2] == static_cast<UInt8>(id[2])
                   && data[3] == static_cast<UInt8>(id[3]);
        }

        /// <summary>追加四字节标识。</summary>
        static void AppendId(std::vector<UInt8>& output, const char* id)
        {
            for (SizeType index = 0; index < 4; ++index)
            {
                output.push_back(static_cast<UInt8>(id[index]));
            }
        }

        /// <summary>读大端 16 位。</summary>
        [[nodiscard]] static UInt16 ReadUInt16Big(const UInt8* data) noexcept
        {
            return static_cast<UInt16>((static_cast<UInt16>(data[0]) << 8)
                                       | data[1]);
        }

        /// <summary>读大端 32 位。</summary>
        [[nodiscard]] static UInt32 ReadUInt32Big(const UInt8* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24)
                   | (static_cast<UInt32>(data[1]) << 16)
                   | (static_cast<UInt32>(data[2]) << 8)
                   | static_cast<UInt32>(data[3]);
        }

        /// <summary>追加大端 16 位。</summary>
        static void AppendUInt16Big(std::vector<UInt8>& output, UInt16 value)
        {
            output.push_back(static_cast<UInt8>(value >> 8));
            output.push_back(static_cast<UInt8>(value & 0xFF));
        }

        /// <summary>追加大端 32 位。</summary>
        static void AppendUInt32Big(std::vector<UInt8>& output, UInt32 value)
        {
            output.push_back(static_cast<UInt8>(value >> 24));
            output.push_back(static_cast<UInt8>(value >> 16));
            output.push_back(static_cast<UInt8>(value >> 8));
            output.push_back(static_cast<UInt8>(value & 0xFF));
        }
    };
}  // namespace ASL::Formats
