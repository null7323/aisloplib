#pragma once

// ============================================================================
//  ASL/Formats/ApeTag.h
//  APEv2 标签（位于文件末尾）解析
//
//  背景
//  --------------------------------------------------------------------------
//  APEv2 标签由若干项与 32 字节页脚组成。页脚含 "APETAGEX" 魔数、版本
//  （1000/2000）、标签总大小（含页脚与项、不含可选头）、项数、标志与 8 字节
//  保留区。每一项先是 4 字节小端值长度与 4 字节标志，再是以 NUL 结尾的
//  ASCII 键，最后是值；项长度不包含键的 NUL。本模块只解析文件末尾标签，
//  不处理音频帧或可选头部。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 文件至少 32 字节，最后 32 字节必须是页脚，魔数与版本合法；
//  * 标签大小至少 32 且不超过文件；项必须恰好铺满页脚之前的区域；
//  * 键为 1..255 个可打印 ASCII（0x20..0x7E），不得含等号；
//  * 值长度必须落在当前项区域内；项数上限 100000；
//  * 标志按原值保存，类型位（bit1..2）由调用方解释。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <string>
#include <vector>

namespace ASL::Formats
{
    /// <summary>一个 APEv2 项。</summary>
    struct ApeItem final
    {
        /// <summary>键（ASCII）。</summary>
        std::string Key;
        /// <summary>值。</summary>
        std::vector<UInt8> Value;
        /// <summary>项标志。</summary>
        UInt32 Flags = 0;
    };

    /// <summary>解析后的 APEv2 标签。</summary>
    struct ApeTag final
    {
        /// <summary>版本（1000 或 2000）。</summary>
        UInt32 Version = 0;
        /// <summary>页脚标志。</summary>
        UInt32 Flags = 0;
        /// <summary>项。</summary>
        std::vector<ApeItem> Items;
    };

    /// <summary>APEv2 标签解析。</summary>
    class ApeCodec final
    {
    public:
        /// <summary>页脚长度。</summary>
        static constexpr SizeType FooterSize = 32;
        /// <summary>项数上限。</summary>
        static constexpr SizeType MaximumItems = 100000;

        /// <summary>构造 <c>ApeCodec</c>：按参数初始化实例。</summary>
        ApeCodec() = delete;

        /// <summary>解析文件末尾的 APEv2 标签。</summary>
        /// <param name="data">文件起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="tag">输出；失败时保持原值。</param>
        /// <returns>页脚、项边界与键都合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        ApeTag& tag)
        {
            if (data == nullptr || size < FooterSize)
            {
                return false;
            }
            const UInt8* footer = data + size - FooterSize;
            if (footer[0] != 'A' || footer[1] != 'P' || footer[2] != 'E'
                || footer[3] != 'T' || footer[4] != 'A' || footer[5] != 'G'
                || footer[6] != 'E' || footer[7] != 'X')
            {
                return false;
            }
            const UInt32 version = ReadUInt32(footer + 8);
            if (version != 1000 && version != 2000)
            {
                return false;
            }
            const SizeType tagSize = ReadUInt32(footer + 12);
            const SizeType itemCount = ReadUInt32(footer + 16);
            if (tagSize < FooterSize || tagSize > size
                || itemCount > MaximumItems)
            {
                return false;
            }
            const SizeType tagStart = size - tagSize;
            const SizeType itemsEnd = size - FooterSize;
            ApeTag parsed;
            parsed.Version = version;
            parsed.Flags = ReadUInt32(footer + 20);
            SizeType position = tagStart;
            for (SizeType index = 0; index < itemCount; ++index)
            {
                if (itemsEnd - position < 8)
                {
                    return false;
                }
                const SizeType valueSize = ReadUInt32(data + position);
                const UInt32 flags = ReadUInt32(data + position + 4);
                position += 8;
                SizeType keyLength = 0;
                while (position + keyLength < itemsEnd
                       && data[position + keyLength] != 0)
                {
                    ++keyLength;
                }
                if (keyLength == 0 || keyLength > 255
                    || position + keyLength >= itemsEnd)
                {
                    return false;
                }
                ApeItem item;
                item.Key.assign(
                    reinterpret_cast<const char*>(data + position), keyLength);
                for (char character : item.Key)
                {
                    const unsigned char code =
                        static_cast<unsigned char>(character);
                    if (code < 0x20 || code > 0x7E || character == '=')
                    {
                        return false;
                    }
                }
                item.Flags = flags;
                position += keyLength + 1;
                if (valueSize > itemsEnd - position)
                {
                    return false;
                }
                item.Value.assign(data + position,
                                  data + position + valueSize);
                position += valueSize;
                parsed.Items.push_back(std::move(item));
            }
            if (position != itemsEnd)
            {
                return false;
            }
            tag = std::move(parsed);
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
    };
}  // namespace ASL::Formats
