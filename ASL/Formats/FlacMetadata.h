#pragma once

// ============================================================================
//  ASL/Formats/FlacMetadata.h
//  FLAC 元数据块解析（STREAMINFO / VORBIS_COMMENT / PICTURE）
//
//  背景
//  --------------------------------------------------------------------------
//  FLAC 文件以 "fLaC" 开始，随后是若干元数据块：1 字节头（最高位表示最后
//  一块，低 7 位为类型）加 24 位大端长度。STREAMINFO 固定 34 字节，包含
//  块/帧大小、20 位采样率、3 位通道数减一、5 位位深减一、36 位总样本数与
//  16 字节 MD5；VORBIS_COMMENT 与 PICTURE 内部使用不同字节序的变长字段。
//  本模块只解析元数据，不解析音频帧，也不写回。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 第一块必须是 STREAMINFO 且长度恰为 34；重复 STREAMINFO 拒绝；
//  * 块数上限 128；块长度必须落在文件内；最后一块标志必须出现；
//  * 块大小 16..65535 且最小不大于最大；采样率非 0、通道 1..8、位深 4..32；
//  * Vorbis 注释的厂商与条目长度、图片的各字段长度都必须落在块内；
//  * 解析结束后 AudioOffset 指向第一帧音频，剩余字节不做解释。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <string>
#include <vector>

namespace ASL::Formats
{
    /// <summary>STREAMINFO 内容。</summary>
    struct FlacStreamInfo final
    {
        /// <summary>最小编码块样本数。</summary>
        UInt32 MinBlockSize = 0;
        /// <summary>最大编码块样本数。</summary>
        UInt32 MaxBlockSize = 0;
        /// <summary>最小帧字节数（0 表示未知）。</summary>
        UInt32 MinFrameSize = 0;
        /// <summary>最大帧字节数（0 表示未知）。</summary>
        UInt32 MaxFrameSize = 0;
        /// <summary>采样率。</summary>
        UInt32 SampleRate = 0;
        /// <summary>通道数（1..8）。</summary>
        UInt8 Channels = 0;
        /// <summary>位深（4..32）。</summary>
        UInt8 BitsPerSample = 0;
        /// <summary>总样本数（0 表示未知）。</summary>
        UInt64 TotalSamples = 0;
        /// <summary>未编码音频的 MD5。</summary>
        UInt8 Md5[16] = {};
    };

    /// <summary>Vorbis 注释块。</summary>
    struct FlacComment final
    {
        /// <summary>厂商字符串。</summary>
        std::string Vendor;
        /// <summary>条目（形如 KEY=value，原样保存）。</summary>
        std::vector<std::string> Entries;
    };

    /// <summary>PICTURE 块。</summary>
    struct FlacPicture final
    {
        /// <summary>图片类型。</summary>
        UInt32 Type = 0;
        /// <summary>MIME 类型。</summary>
        std::string MimeType;
        /// <summary>描述。</summary>
        std::string Description;
        /// <summary>宽。</summary>
        UInt32 Width = 0;
        /// <summary>高。</summary>
        UInt32 Height = 0;
        /// <summary>颜色深度。</summary>
        UInt32 Depth = 0;
        /// <summary>调色板颜色数。</summary>
        UInt32 Colors = 0;
        /// <summary>图片二进制数据。</summary>
        std::vector<UInt8> Data;
    };

    /// <summary>解析后的 FLAC 元数据。</summary>
    struct FlacMetadata final
    {
        /// <summary>是否已解析 STREAMINFO。</summary>
        bool HasStreamInfo = false;
        /// <summary>STREAMINFO。</summary>
        FlacStreamInfo StreamInfo;
        /// <summary>注释块。</summary>
        std::vector<FlacComment> Comments;
        /// <summary>图片块。</summary>
        std::vector<FlacPicture> Pictures;
        /// <summary>第一帧音频的偏移。</summary>
        SizeType AudioOffset = 0;
    };

    /// <summary>FLAC 元数据解析。</summary>
    class FlacCodec final
    {
    public:
        /// <summary>元数据块数量上限。</summary>
        static constexpr SizeType MaximumBlocks = 128;
        /// <summary>单个注释块的条目上限。</summary>
        static constexpr SizeType MaximumComments = 100000;
        /// <summary>图片块数量上限。</summary>
        static constexpr SizeType MaximumPictures = 256;

        /// <summary>构造 <c>FlacCodec</c>：按参数初始化实例。</summary>
        FlacCodec() = delete;

        /// <summary>解析一个 FLAC 文件的元数据。</summary>
        /// <param name="data">文件起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="metadata">输出；失败时保持原值。</param>
        /// <returns>魔数、块链与各块内容都合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        FlacMetadata& metadata)
        {
            if (data == nullptr || size < 8 || data[0] != 'f'
                || data[1] != 'L' || data[2] != 'a' || data[3] != 'C')
            {
                return false;
            }
            FlacMetadata parsed;
            SizeType position = 4;
            bool last = false;
            bool first = true;
            SizeType blockCount = 0;
            while (!last)
            {
                if (size - position < 4 || ++blockCount > MaximumBlocks)
                {
                    return false;
                }
                const UInt8 typeByte = data[position];
                last = (typeByte & 0x80u) != 0;
                const UInt8 type = typeByte & 0x7Fu;
                const SizeType length =
                    (static_cast<SizeType>(data[position + 1]) << 16)
                    | (static_cast<SizeType>(data[position + 2]) << 8)
                    | data[position + 3];
                position += 4;
                if (length > size - position)
                {
                    return false;
                }
                if (first)
                {
                    if (type != 0 || length != 34)
                    {
                        return false;
                    }
                    first = false;
                }
                if (type == 0)
                {
                    if (parsed.HasStreamInfo)
                    {
                        return false;
                    }
                    if (!ParseStreamInfo(data + position, length,
                                         parsed.StreamInfo))
                    {
                        return false;
                    }
                    parsed.HasStreamInfo = true;
                }
                else if (type == 4)
                {
                    FlacComment comment;
                    if (!ParseComment(data + position, length, comment))
                    {
                        return false;
                    }
                    parsed.Comments.push_back(std::move(comment));
                }
                else if (type == 6)
                {
                    if (parsed.Pictures.size() >= MaximumPictures)
                    {
                        return false;
                    }
                    FlacPicture picture;
                    if (!ParsePicture(data + position, length, picture))
                    {
                        return false;
                    }
                    parsed.Pictures.push_back(std::move(picture));
                }
                position += length;
            }
            if (!parsed.HasStreamInfo)
            {
                return false;
            }
            parsed.AudioOffset = position;
            metadata = std::move(parsed);
            return true;
        }

    private:
        /// <summary>解析 STREAMINFO。</summary>
        [[nodiscard]] static bool ParseStreamInfo(const UInt8* data,
                                                  SizeType length,
                                                  FlacStreamInfo& info)
        {
            if (length != 34)
            {
                return false;
            }
            const UInt32 minBlock = ReadUInt16(data);
            const UInt32 maxBlock = ReadUInt16(data + 2);
            const UInt32 minFrame = ReadUInt24(data + 4);
            const UInt32 maxFrame = ReadUInt24(data + 7);
            UInt64 packed = 0;
            for (SizeType index = 0; index < 8; ++index)
            {
                packed = (packed << 8) | data[10 + index];
            }
            const UInt32 sampleRate =
                static_cast<UInt32>(packed >> 44);
            const UInt8 channels =
                static_cast<UInt8>(((packed >> 41) & 0x7u) + 1u);
            const UInt8 bits =
                static_cast<UInt8>(((packed >> 36) & 0x1Fu) + 1u);
            const UInt64 total = packed & 0xFFFFFFFFFull;
            if (minBlock < 16 || maxBlock < 16 || minBlock > maxBlock
                || sampleRate == 0 || bits < 4 || bits > 32)
            {
                return false;
            }
            info.MinBlockSize = minBlock;
            info.MaxBlockSize = maxBlock;
            info.MinFrameSize = minFrame;
            info.MaxFrameSize = maxFrame;
            info.SampleRate = sampleRate;
            info.Channels = channels;
            info.BitsPerSample = bits;
            info.TotalSamples = total;
            for (SizeType index = 0; index < 16; ++index)
            {
                info.Md5[index] = data[18 + index];
            }
            return true;
        }

        /// <summary>解析 Vorbis 注释块。</summary>
        [[nodiscard]] static bool ParseComment(const UInt8* data,
                                                SizeType length,
                                                FlacComment& comment)
        {
            SizeType position = 0;
            UInt32 vendorLength = 0;
            if (!ReadUInt32Le(data, length, position, vendorLength)
                || vendorLength > length - position)
            {
                return false;
            }
            comment.Vendor.assign(
                reinterpret_cast<const char*>(data + position), vendorLength);
            position += vendorLength;
            UInt32 count = 0;
            if (!ReadUInt32Le(data, length, position, count)
                || count > MaximumComments)
            {
                return false;
            }
            comment.Entries.reserve(count);
            for (SizeType index = 0; index < count; ++index)
            {
                UInt32 entryLength = 0;
                if (!ReadUInt32Le(data, length, position, entryLength)
                    || entryLength > length - position)
                {
                    return false;
                }
                comment.Entries.emplace_back(
                    reinterpret_cast<const char*>(data + position),
                    entryLength);
                position += entryLength;
            }
            return position == length;
        }

        /// <summary>解析 PICTURE 块。</summary>
        [[nodiscard]] static bool ParsePicture(const UInt8* data,
                                                SizeType length,
                                                FlacPicture& picture)
        {
            SizeType position = 0;
            UInt32 fields[4] = {};
            if (!ReadUInt32Be(data, length, position, fields[0]))
            {
                return false;
            }
            picture.Type = fields[0];
            if (!ReadUInt32Be(data, length, position, fields[0])
                || fields[0] > length - position)
            {
                return false;
            }
            picture.MimeType.assign(
                reinterpret_cast<const char*>(data + position), fields[0]);
            position += fields[0];
            if (!ReadUInt32Be(data, length, position, fields[0])
                || fields[0] > length - position)
            {
                return false;
            }
            picture.Description.assign(
                reinterpret_cast<const char*>(data + position), fields[0]);
            position += fields[0];
            for (SizeType index = 0; index < 4; ++index)
            {
                if (!ReadUInt32Be(data, length, position, fields[index]))
                {
                    return false;
                }
            }
            picture.Width = fields[0];
            picture.Height = fields[1];
            picture.Depth = fields[2];
            picture.Colors = fields[3];
            UInt32 dataLength = 0;
            if (!ReadUInt32Be(data, length, position, dataLength)
                || dataLength > length - position)
            {
                return false;
            }
            picture.Data.assign(data + position,
                                data + position + dataLength);
            position += dataLength;
            return position == length;
        }

        /// <summary>读大端 16 位。</summary>
        [[nodiscard]] static UInt16 ReadUInt16(const UInt8* data) noexcept
        {
            return static_cast<UInt16>(
                (static_cast<UInt16>(data[0]) << 8) | data[1]);
        }

        /// <summary>读大端 24 位。</summary>
        [[nodiscard]] static UInt32 ReadUInt24(const UInt8* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 16)
                   | (static_cast<UInt32>(data[1]) << 8)
                   | static_cast<UInt32>(data[2]);
        }

        /// <summary>读大端 32 位。</summary>
        [[nodiscard]] static bool ReadUInt32Be(const UInt8* data,
                                               SizeType size,
                                               SizeType& position,
                                               UInt32& value) noexcept
        {
            if (size - position < 4)
            {
                return false;
            }
            value = (static_cast<UInt32>(data[position]) << 24)
                    | (static_cast<UInt32>(data[position + 1]) << 16)
                    | (static_cast<UInt32>(data[position + 2]) << 8)
                    | static_cast<UInt32>(data[position + 3]);
            position += 4;
            return true;
        }

        /// <summary>读小端 32 位。</summary>
        [[nodiscard]] static bool ReadUInt32Le(const UInt8* data,
                                               SizeType size,
                                               SizeType& position,
                                               UInt32& value) noexcept
        {
            if (size - position < 4)
            {
                return false;
            }
            value = static_cast<UInt32>(data[position])
                    | (static_cast<UInt32>(data[position + 1]) << 8)
                    | (static_cast<UInt32>(data[position + 2]) << 16)
                    | (static_cast<UInt32>(data[position + 3]) << 24);
            position += 4;
            return true;
        }
    };
}  // namespace ASL::Formats
