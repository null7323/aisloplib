#pragma once

// ============================================================================
//  ASL/Formats/Ebml.h
//  EBML（Extensible Binary Meta Language）元素树解析
//
//  背景
//  --------------------------------------------------------------------------
//  EBML 用可变长整数表示元素 ID 与长度：首字节最高位的位置给出总字节数，
//  ID 保留标记位，长度去掉标记位；长度全 1 表示“未知长度”（直播 Matroska
//  的 Segment/Cluster 常用）。本模块提供 ID/长度读取与按“主元素 ID 列表”
//  递归建树，不绑定具体 Matroska 语义。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * ID 最长 4 字节、长度最长 8 字节；ID 为 0 或长度首字节为 0 拒绝；
//  * 已知长度元素的数据必须落在父范围内；未知长度仅允许主元素，占满父范围；
//  * 嵌套深度上限 32、元素总数上限 10 万；
//  * 未知长度的叶子元素无法确定边界，直接拒绝；
//  * 解析要求子元素恰好铺满父范围，不跳过尾部字节。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <vector>

namespace ASL::Formats
{
    /// <summary>一个 EBML 元素。</summary>
    struct EbmlElement final
    {
        /// <summary>元素 ID（含标记位）。</summary>
        UInt32 Id = 0;
        /// <summary>声明的长度；未知长度时为解析出的数据长度。</summary>
        UInt64 Size = 0;
        /// <summary>是否为未知长度元素。</summary>
        bool UnknownSize = false;
        /// <summary>数据区在文件中的绝对偏移。</summary>
        SizeType DataOffset = 0;
        /// <summary>数据区长度。</summary>
        SizeType DataSize = 0;
        /// <summary>子元素（仅主元素）。</summary>
        std::vector<EbmlElement> Children;
    };

    /// <summary>EBML 读取与建树。</summary>
    class EbmlCodec final
    {
    public:
        /// <summary>嵌套深度上限。</summary>
        static constexpr SizeType MaximumDepth = 32;
        /// <summary>元素总数上限。</summary>
        static constexpr SizeType MaximumElements = 100000;

        /// <summary>构造 <c>EbmlCodec</c>：按参数初始化实例。</summary>
        EbmlCodec() = delete;

        /// <summary>读取一个元素 ID。</summary>
        /// <param name="data">缓冲区起始地址。</param>
        /// <param name="size">可读字节数。</param>
        /// <param name="position">输入为起始偏移，成功时前进。</param>
        /// <param name="id">输出 ID（含标记位）。</param>
        /// <returns>ID 长度 1..4 且不越界时返回 true。</returns>
        [[nodiscard]] static bool ReadId(const UInt8* data, SizeType size,
                                          SizeType& position, UInt32& id)
        {
            if (data == nullptr || position >= size || data[position] == 0)
            {
                return false;
            }
            const UInt8 first = data[position];
            SizeType length = 1;
            UInt8 mask = 0x80;
            while (mask > 0 && (first & mask) == 0)
            {
                ++length;
                mask = static_cast<UInt8>(mask >> 1);
            }
            if (length > 4 || length > size - position)
            {
                return false;
            }
            UInt32 value = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                value = (value << 8) | data[position + index];
            }
            id = value;
            position += length;
            return true;
        }

        /// <summary>读取一个元素长度。</summary>
        /// <param name="data">缓冲区起始地址。</param>
        /// <param name="size">可读字节数。</param>
        /// <param name="position">输入为起始偏移，成功时前进。</param>
        /// <param name="length">输出长度。</param>
        /// <param name="unknown">输出是否为未知长度。</param>
        /// <returns>长度字段合法且不越界时返回 true。</returns>
        [[nodiscard]] static bool ReadSize(const UInt8* data, SizeType size,
                                            SizeType& position, UInt64& length,
                                            bool& unknown)
        {
            if (data == nullptr || position >= size || data[position] == 0)
            {
                return false;
            }
            const UInt8 first = data[position];
            SizeType bytes = 1;
            UInt8 mask = 0x80;
            while (mask > 0 && (first & mask) == 0)
            {
                ++bytes;
                mask = static_cast<UInt8>(mask >> 1);
            }
            if (bytes > 8 || bytes > size - position)
            {
                return false;
            }
            UInt64 value = first & (0xFFu >> bytes);
            for (SizeType index = 1; index < bytes; ++index)
            {
                value = (value << 7) | (data[position + index] & 0x7Fu);
            }
            const UInt64 allOnes =
                (1ull << (6 * bytes + 1)) - 1ull;
            unknown = value == allOnes;
            length = value;
            position += bytes;
            return true;
        }

        /// <summary>解析一段 EBML 数据为元素树。</summary>
        /// <param name="data">数据起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="masterIds">需要递归展开的主元素 ID 列表。</param>
        /// <param name="elements">输出顶层元素；失败时保持原值。</param>
        /// <returns>所有元素边界与深度都合法时返回 true。</returns>
        [[nodiscard]] static bool Parse(const UInt8* data, SizeType size,
                                        const std::vector<UInt32>& masterIds,
                                        std::vector<EbmlElement>& elements)
        {
            if (data == nullptr || size == 0)
            {
                return false;
            }
            std::vector<EbmlElement> parsed;
            SizeType total = 0;
            if (!ParseChildren(data, 0, size, masterIds, 0, total, parsed))
            {
                return false;
            }
            elements = std::move(parsed);
            return true;
        }

    private:
        /// <summary>递归解析子元素。</summary>
        [[nodiscard]] static bool ParseChildren(
            const UInt8* data, SizeType start, SizeType end,
            const std::vector<UInt32>& masterIds, SizeType depth,
            SizeType& total, std::vector<EbmlElement>& output)
        {
            if (depth > MaximumDepth)
            {
                return false;
            }
            SizeType position = start;
            while (position < end)
            {
                if (total >= MaximumElements)
                {
                    return false;
                }
                SizeType cursor = position;
                UInt32 id = 0;
                UInt64 declared = 0;
                bool unknown = false;
                if (!ReadId(data, end, cursor, id)
                    || !ReadSize(data, end, cursor, declared, unknown))
                {
                    return false;
                }
                const SizeType dataOffset = cursor;
                SizeType elementEnd = end;
                if (!unknown)
                {
                    if (declared > end - dataOffset)
                    {
                        return false;
                    }
                    elementEnd = dataOffset + static_cast<SizeType>(declared);
                }
                const bool master = IsMaster(id, masterIds);
                if (unknown && !master)
                {
                    return false;
                }
                EbmlElement element;
                element.Id = id;
                element.UnknownSize = unknown;
                element.Size = unknown ? static_cast<UInt64>(end - dataOffset)
                                       : declared;
                element.DataOffset = dataOffset;
                element.DataSize = elementEnd - dataOffset;
                if (master
                    && !ParseChildren(data, dataOffset, elementEnd,
                                      masterIds, depth + 1, total,
                                      element.Children))
                {
                    return false;
                }
                ++total;
                output.push_back(std::move(element));
                position = elementEnd;
            }
            return position == end;
        }

        /// <summary>是否在主线元素列表中。</summary>
        [[nodiscard]] static bool IsMaster(
            UInt32 id, const std::vector<UInt32>& masterIds) noexcept
        {
            for (UInt32 candidate : masterIds)
            {
                if (candidate == id)
                {
                    return true;
                }
            }
            return false;
        }
    };
}  // namespace ASL::Formats
