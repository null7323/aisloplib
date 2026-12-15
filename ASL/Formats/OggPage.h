#pragma once

// ============================================================================
//  ASL/Formats/OggPage.h
//  Ogg 容器页解析与编码
//
//  背景
//  --------------------------------------------------------------------------
//  Ogg 页以 "OggS" 开始，随后是版本、头类型、8 字节 granule position、
//  32 位序列号与页序号、32 位校验和、1 字节段数以及段表；段表每项给出
//  一个 lacing 值，累加即为负载长度，小于 255 的值表示一个包在此结束。
//  校验和使用多项式 0x04C11DB7、初值 0、不反射、不做最终异或，计算时
//  校验和字段本身按 0 处理。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 版本必须为 0，头类型只允许 0x01/0x02/0x04 三位；
//  * 段数最多 255，负载为所有 lacing 值之和，单页不超过 65307 字节；
//  * 解析要求校验和正确且页完整；ParseAll 要求所有字节恰好由完整页组成；
//  * 编码要求段表长度等于段数、lacing 之和等于负载长度；
//  * granule position 按无符号 64 位保存（-1 的位模式保留）。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <vector>

namespace ASL::Formats
{
    /// <summary>一个 Ogg 页。</summary>
    struct OggPage final
    {
        /// <summary>头类型（0x01 续页 / 0x02 起始 / 0x04 结束）。</summary>
        UInt8 HeaderType = 0;
        /// <summary>granule position。</summary>
        UInt64 GranulePosition = 0;
        /// <summary>流序列号。</summary>
        UInt32 Serial = 0;
        /// <summary>页序号。</summary>
        UInt32 Sequence = 0;
        /// <summary>段表。</summary>
        std::vector<UInt8> Lacing;
        /// <summary>负载。</summary>
        std::vector<UInt8> Payload;
    };

    /// <summary>Ogg 页编解码。</summary>
    class OggCodec final
    {
    public:
        /// <summary>固定头长度。</summary>
        static constexpr SizeType HeaderSize = 27;
        /// <summary>单页最大字节数。</summary>
        static constexpr SizeType MaximumPageSize = 65307;
        /// <summary>续页标志。</summary>
        static constexpr UInt8 FlagContinued = 0x01;
        /// <summary>起始页标志。</summary>
        static constexpr UInt8 FlagBeginOfStream = 0x02;
        /// <summary>结束页标志。</summary>
        static constexpr UInt8 FlagEndOfStream = 0x04;

        /// <summary>构造 <c>OggCodec</c>：按参数初始化实例。</summary>
        OggCodec() = delete;

        /// <summary>Ogg CRC-32（多项式 0x04C11DB7，初值 0）。</summary>
        /// <param name="data">数据起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <returns>CRC 值。</returns>
        [[nodiscard]] static UInt32 Crc32(const UInt8* data,
                                          SizeType size) noexcept
        {
            UInt32 crc = 0;
            for (SizeType index = 0; index < size; ++index)
            {
                crc ^= static_cast<UInt32>(data[index]) << 24;
                for (int bit = 0; bit < 8; ++bit)
                {
                    if ((crc & 0x80000000u) != 0)
                    {
                        crc = (crc << 1) ^ 0x04C11DB7u;
                    }
                    else
                    {
                        crc <<= 1;
                    }
                }
            }
            return crc;
        }

        /// <summary>解析一个 Ogg 页。</summary>
        /// <param name="data">数据起始地址。</param>
        /// <param name="size">可读字节数。</param>
        /// <param name="position">输入为页起始偏移，成功时前进到下一页。</param>
        /// <param name="page">输出；失败时保持原值。</param>
        /// <returns>页结构与校验和都合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        SizeType& position, OggPage& page)
        {
            if (data == nullptr || position > size
                || size - position < HeaderSize)
            {
                return false;
            }
            const UInt8* pageData = data + position;
            if (pageData[0] != 'O' || pageData[1] != 'g'
                || pageData[2] != 'g' || pageData[3] != 'S'
                || pageData[4] != 0
                || (pageData[5] & static_cast<UInt8>(~0x07u)) != 0)
            {
                return false;
            }
            const SizeType segmentCount = pageData[26];
            const SizeType headerBytes = HeaderSize + segmentCount;
            if (size - position < headerBytes)
            {
                return false;
            }
            SizeType payloadSize = 0;
            for (SizeType index = 0; index < segmentCount; ++index)
            {
                payloadSize += pageData[HeaderSize + index];
            }
            const SizeType total = headerBytes + payloadSize;
            if (total > MaximumPageSize || size - position < total)
            {
                return false;
            }
            const UInt32 stored = ReadUInt32(pageData + 22);
            UInt32 crc = 0;
            for (SizeType index = 0; index < total; ++index)
            {
                const UInt8 byte = (index >= 22 && index < 26)
                                       ? 0
                                       : pageData[index];
                crc ^= static_cast<UInt32>(byte) << 24;
                for (int bit = 0; bit < 8; ++bit)
                {
                    if ((crc & 0x80000000u) != 0)
                    {
                        crc = (crc << 1) ^ 0x04C11DB7u;
                    }
                    else
                    {
                        crc <<= 1;
                    }
                }
            }
            if (crc != stored)
            {
                return false;
            }
            OggPage parsed;
            parsed.HeaderType = pageData[5];
            parsed.GranulePosition = ReadUInt64(pageData + 6);
            parsed.Serial = ReadUInt32(pageData + 14);
            parsed.Sequence = ReadUInt32(pageData + 18);
            parsed.Lacing.assign(pageData + HeaderSize,
                                 pageData + HeaderSize + segmentCount);
            parsed.Payload.assign(pageData + headerBytes,
                                  pageData + total);
            position += total;
            page = std::move(parsed);
            return true;
        }

        /// <summary>解析文件中的所有页。</summary>
        /// <param name="data">数据起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="pages">输出；失败时保持原值。</param>
        /// <returns>所有字节恰好由完整页组成时返回 true。</returns>
        [[nodiscard]] static bool ParseAll(const UInt8* data, SizeType size,
                                           std::vector<OggPage>& pages)
        {
            if (data == nullptr || size == 0)
            {
                return false;
            }
            std::vector<OggPage> parsed;
            SizeType position = 0;
            while (position < size)
            {
                OggPage page;
                if (!Parse(data, size, position, page))
                {
                    return false;
                }
                parsed.push_back(std::move(page));
            }
            pages = std::move(parsed);
            return true;
        }

        /// <summary>编码一个 Ogg 页。</summary>
        /// <param name="page">页内容。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>段表与负载一致且结构合法时返回 true。</returns>
        [[nodiscard]] static bool Write(const OggPage& page,
                                        std::vector<UInt8>& output)
        {
            output.clear();
            if ((page.HeaderType & static_cast<UInt8>(~0x07u)) != 0
                || page.Lacing.size() > 255)
            {
                return false;
            }
            SizeType payloadSize = 0;
            for (UInt8 lacing : page.Lacing)
            {
                payloadSize += lacing;
            }
            if (payloadSize != page.Payload.size())
            {
                return false;
            }
            const SizeType total =
                HeaderSize + page.Lacing.size() + payloadSize;
            if (total > MaximumPageSize)
            {
                return false;
            }
            output.reserve(total);
            output.push_back('O');
            output.push_back('g');
            output.push_back('g');
            output.push_back('S');
            output.push_back(0);
            output.push_back(page.HeaderType);
            AppendUInt64(output, page.GranulePosition);
            AppendUInt32(output, page.Serial);
            AppendUInt32(output, page.Sequence);
            AppendUInt32(output, 0);
            output.push_back(static_cast<UInt8>(page.Lacing.size()));
            output.insert(output.end(), page.Lacing.begin(), page.Lacing.end());
            output.insert(output.end(), page.Payload.begin(), page.Payload.end());
            const UInt32 crc = Crc32(output.data(), output.size());
            output[22] = static_cast<UInt8>(crc & 0xFF);
            output[23] = static_cast<UInt8>((crc >> 8) & 0xFF);
            output[24] = static_cast<UInt8>((crc >> 16) & 0xFF);
            output[25] = static_cast<UInt8>(crc >> 24);
            return true;
        }

    private:
        /// <summary>读小端 32 位。</summary>
        [[nodiscard]] static UInt32 ReadUInt32(const UInt8* data) noexcept
        {
            return static_cast<UInt32>(data[0])
                   | (static_cast<UInt32>(data[1]) << 8)
                   | (static_cast<UInt32>(data[2]) << 16)
                   | (static_cast<UInt32>(data[3]) << 24);
        }

        /// <summary>读小端 64 位。</summary>
        [[nodiscard]] static UInt64 ReadUInt64(const UInt8* data) noexcept
        {
            UInt64 value = 0;
            for (SizeType index = 0; index < 8; ++index)
            {
                value |= static_cast<UInt64>(data[index]) << (index * 8);
            }
            return value;
        }

        /// <summary>追加小端 32 位。</summary>
        static void AppendUInt32(std::vector<UInt8>& output, UInt32 value)
        {
            output.push_back(static_cast<UInt8>(value & 0xFF));
            output.push_back(static_cast<UInt8>((value >> 8) & 0xFF));
            output.push_back(static_cast<UInt8>((value >> 16) & 0xFF));
            output.push_back(static_cast<UInt8>(value >> 24));
        }

        /// <summary>追加小端 64 位。</summary>
        static void AppendUInt64(std::vector<UInt8>& output, UInt64 value)
        {
            for (SizeType index = 0; index < 8; ++index)
            {
                output.push_back(
                    static_cast<UInt8>((value >> (index * 8)) & 0xFF));
            }
        }
    };
}  // namespace ASL::Formats
