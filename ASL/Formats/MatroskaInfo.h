#pragma once

// ============================================================================
//  ASL/Formats/MatroskaInfo.h
//  Matroska/WebM 段信息与轨道元数据（基于 EBML 元素树）
//
//  背景
//  --------------------------------------------------------------------------
//  Matroska 文件由 EBML 头与 Segment 组成；Segment 内的 Info 给出时间戳
//  刻度、时长与应用名，Tracks 内的 TrackEntry 给出轨道号、UID、类型、编解码
//  器、名称以及 Video/Audio 子元素中的像素尺寸、采样率与声道数。
//  本模块只读取这些元数据，不解析 Cluster、帧数据、字幕或附件。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 必须有 Segment 与 Info；时间戳刻度必须非 0，时长必须有限且非负；
//  * 轨道号必须非 0，轨道类型 1..8，像素尺寸不超过 1000000；
//  * 音频采样率必须有限且大于 0，声道数 1..8；
//  * 无符号整数长度 1..8、浮点长度 4 或 8，其他长度视为非法；
//  * 未知元素与 Cluster 全部跳过；字符串去掉尾部 NUL。
// ============================================================================

#include "../Core/Types.h"
#include "Ebml.h"

#include <bit>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

namespace ASL::Formats
{
    /// <summary>一条 Matroska 轨道。</summary>
    struct MatroskaTrack final
    {
        /// <summary>轨道号。</summary>
        UInt64 Number = 0;
        /// <summary>轨道 UID。</summary>
        UInt64 Uid = 0;
        /// <summary>轨道类型（1 视频 / 2 音频 / 其他 3..8）。</summary>
        UInt8 Type = 0;
        /// <summary>编解码器 ID。</summary>
        std::string CodecId;
        /// <summary>轨道名称。</summary>
        std::string Name;
        /// <summary>视频像素宽。</summary>
        UInt32 PixelWidth = 0;
        /// <summary>视频像素高。</summary>
        UInt32 PixelHeight = 0;
        /// <summary>音频采样率。</summary>
        double SamplingFrequency = 0.0;
        /// <summary>音频声道数。</summary>
        UInt8 Channels = 0;
    };

    /// <summary>Matroska 元数据。</summary>
    struct MatroskaInfo final
    {
        /// <summary>时间戳刻度（纳秒）。</summary>
        double TimecodeScale = 1000000.0;
        /// <summary>时长（时间戳单位）。</summary>
        double Duration = 0.0;
        /// <summary>封装应用。</summary>
        std::string MuxingApp;
        /// <summary>写入应用。</summary>
        std::string WritingApp;
        /// <summary>轨道。</summary>
        std::vector<MatroskaTrack> Tracks;
    };

    /// <summary>Matroska 元数据解析。</summary>
    class MatroskaCodec final
    {
    public:
        /// <summary>构造 <c>MatroskaCodec</c>：按参数初始化实例。</summary>
        MatroskaCodec() = delete;

        /// <summary>解析 Matroska 元数据。</summary>
        /// <param name="data">文件起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="info">输出；失败时保持原值。</param>
        /// <returns>Segment、Info 与轨道字段都合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        MatroskaInfo& info)
        {
            const std::vector<UInt32> masters = {
                0x18538067u, 0x1549A966u, 0x1654AE6Bu, 0xAEu, 0xE0u, 0xE1u};
            std::vector<EbmlElement> elements;
            if (!EbmlCodec::Parse(data, size, masters, elements))
            {
                return false;
            }
            const EbmlElement* segment = nullptr;
            for (const EbmlElement& element : elements)
            {
                if (element.Id == 0x18538067u)
                {
                    segment = &element;
                    break;
                }
            }
            if (segment == nullptr)
            {
                return false;
            }
            MatroskaInfo parsed;
            parsed.TimecodeScale = 0.0;
            bool hasInfo = false;
            for (const EbmlElement& child : segment->Children)
            {
                if (child.Id == 0x1549A966u)
                {
                    if (!ParseInfo(child, data, parsed))
                    {
                        return false;
                    }
                    hasInfo = true;
                }
                else if (child.Id == 0x1654AE6Bu)
                {
                    for (const EbmlElement& entry : child.Children)
                    {
                        if (entry.Id != 0xAEu)
                        {
                            continue;
                        }
                        MatroskaTrack track;
                        if (!ParseTrack(entry, data, track))
                        {
                            return false;
                        }
                        parsed.Tracks.push_back(std::move(track));
                    }
                }
            }
            if (!hasInfo || !(parsed.TimecodeScale > 0.0)
                || !std::isfinite(parsed.Duration) || parsed.Duration < 0.0)
            {
                return false;
            }
            info = std::move(parsed);
            return true;
        }

    private:
        /// <summary>解析 Info 子元素。</summary>
        [[nodiscard]] static bool ParseInfo(const EbmlElement& info,
                                             const UInt8* data,
                                             MatroskaInfo& output)
        {
            for (const EbmlElement& child : info.Children)
            {
                if (child.Id == 0x2AD7B1u)
                {
                    UInt64 value = 0;
                    if (!ReadUInt(child, data, value) || value == 0)
                    {
                        return false;
                    }
                    output.TimecodeScale = static_cast<double>(value);
                }
                else if (child.Id == 0x4489u)
                {
                    double value = 0.0;
                    if (!ReadFloat(child, data, value))
                    {
                        return false;
                    }
                    output.Duration = value;
                }
                else if (child.Id == 0x4D80u)
                {
                    output.MuxingApp = ReadString(child, data);
                }
                else if (child.Id == 0x5741u)
                {
                    output.WritingApp = ReadString(child, data);
                }
            }
            return true;
        }

        /// <summary>解析 TrackEntry 子元素。</summary>
        [[nodiscard]] static bool ParseTrack(const EbmlElement& entry,
                                              const UInt8* data,
                                              MatroskaTrack& track)
        {
            for (const EbmlElement& child : entry.Children)
            {
                if (child.Id == 0xD7u)
                {
                    if (!ReadUInt(child, data, track.Number)
                        || track.Number == 0)
                    {
                        return false;
                    }
                }
                else if (child.Id == 0x73C5u)
                {
                    if (!ReadUInt(child, data, track.Uid))
                    {
                        return false;
                    }
                }
                else if (child.Id == 0x83u)
                {
                    UInt64 value = 0;
                    if (!ReadUInt(child, data, value) || value == 0
                        || value > 8)
                    {
                        return false;
                    }
                    track.Type = static_cast<UInt8>(value);
                }
                else if (child.Id == 0x86u)
                {
                    track.CodecId = ReadString(child, data);
                }
                else if (child.Id == 0x536Eu)
                {
                    track.Name = ReadString(child, data);
                }
                else if (child.Id == 0xE0u)
                {
                    if (!ParseVideo(child, data, track))
                    {
                        return false;
                    }
                }
                else if (child.Id == 0xE1u)
                {
                    if (!ParseAudio(child, data, track))
                    {
                        return false;
                    }
                }
            }
            return track.Number != 0 && track.Type != 0;
        }

        /// <summary>解析 Video 子元素。</summary>
        [[nodiscard]] static bool ParseVideo(const EbmlElement& video,
                                              const UInt8* data,
                                              MatroskaTrack& track)
        {
            for (const EbmlElement& child : video.Children)
            {
                if (child.Id == 0xB0u)
                {
                    UInt64 value = 0;
                    if (!ReadUInt(child, data, value) || value > 1000000)
                    {
                        return false;
                    }
                    track.PixelWidth = static_cast<UInt32>(value);
                }
                else if (child.Id == 0xBAu)
                {
                    UInt64 value = 0;
                    if (!ReadUInt(child, data, value) || value > 1000000)
                    {
                        return false;
                    }
                    track.PixelHeight = static_cast<UInt32>(value);
                }
            }
            return true;
        }

        /// <summary>解析 Audio 子元素。</summary>
        [[nodiscard]] static bool ParseAudio(const EbmlElement& audio,
                                              const UInt8* data,
                                              MatroskaTrack& track)
        {
            for (const EbmlElement& child : audio.Children)
            {
                if (child.Id == 0xB5u)
                {
                    double value = 0.0;
                    if (!ReadFloat(child, data, value) || !(value > 0.0))
                    {
                        return false;
                    }
                    track.SamplingFrequency = value;
                }
                else if (child.Id == 0x9Fu)
                {
                    UInt64 value = 0;
                    if (!ReadUInt(child, data, value) || value == 0
                        || value > 8)
                    {
                        return false;
                    }
                    track.Channels = static_cast<UInt8>(value);
                }
            }
            return true;
        }

        /// <summary>读取 1..8 字节大端无符号整数。</summary>
        [[nodiscard]] static bool ReadUInt(const EbmlElement& element,
                                            const UInt8* data, UInt64& value)
        {
            if (element.DataSize < 1 || element.DataSize > 8)
            {
                return false;
            }
            UInt64 parsed = 0;
            for (SizeType index = 0; index < element.DataSize; ++index)
            {
                parsed = (parsed << 8) | data[element.DataOffset + index];
            }
            value = parsed;
            return true;
        }

        /// <summary>读取 4/8 字节大端浮点。</summary>
        [[nodiscard]] static bool ReadFloat(const EbmlElement& element,
                                             const UInt8* data,
                                             double& value)
        {
            if (element.DataSize != 4 && element.DataSize != 8)
            {
                return false;
            }
            UInt64 bits = 0;
            for (SizeType index = 0; index < element.DataSize; ++index)
            {
                bits = (bits << 8) | data[element.DataOffset + index];
            }
            if (element.DataSize == 4)
            {
                value = static_cast<double>(
                    std::bit_cast<float>(static_cast<UInt32>(bits)));
            }
            else
            {
                value = std::bit_cast<double>(bits);
            }
            return std::isfinite(value);
        }

        /// <summary>读取字符串并去掉尾部 NUL。</summary>
        [[nodiscard]] static std::string ReadString(
            const EbmlElement& element, const UInt8* data)
        {
            SizeType length = element.DataSize;
            while (length > 0 && data[element.DataOffset + length - 1] == 0)
            {
                --length;
            }
            return std::string(
                reinterpret_cast<const char*>(data + element.DataOffset),
                length);
        }
    };
}  // namespace ASL::Formats
