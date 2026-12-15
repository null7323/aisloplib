#pragma once

// ============================================================================
//  ASL/Data/ContentDefinedChunking.h
//  内容定义分块（Gear 哈希 CDC）
//
//  背景
//  --------------------------------------------------------------------------
//  去重存储需要把文件切成「内容决定」的块：插入或删除一段字节只影响附近
//  的少数块，而不是像固定长度分块那样让后续所有块错位。Gear 哈希用滚动式
//  乘法更新 `h = (h << 1) + table[byte]`，当 `h & mask == 0` 时切块；配合
//  最小/最大块长约束，既保证局部性又限制元数据规模。本模块只做分块规划，
//  不计算块哈希、不落盘、不做压缩。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 最小块长 >= 64；平均块长会向上取到 2 的幂作为切点概率；
//  * 除最后一块外，每块长度位于 [MinimumSize, MaximumSize]；
//  * 空输入或不合法指针产生空块列表；最后一块允许小于最小块长；
//  * 同一数据与同一参数的分块结果完全确定；
//  * 表由固定种子的 SplitMix64 生成，跨平台一致。
// ============================================================================

#include "../Core/Types.h"

#include <array>
#include <cstddef>
#include <vector>

namespace ASL::Data
{
    /// <summary>一个内容定义块。</summary>
    struct ContentDefinedChunk final
    {
        /// <summary>相对输入起点的偏移。</summary>
        SizeType Offset = 0;
        /// <summary>块长度。</summary>
        SizeType Size = 0;
    };

    /// <summary>内容定义分块器。</summary>
    class ContentDefinedChunker final
    {
    public:
        /// <summary>分块参数。</summary>
        struct Options final
        {
            /// <summary>最小块长（会被夹取到至少 64）。</summary>
            SizeType MinimumSize = 2048;
            /// <summary>平均块长（会被夹取到不小于最小块长）。</summary>
            SizeType AverageSize = 8192;
            /// <summary>最大块长（会被夹取到不小于平均块长）。</summary>
            SizeType MaximumSize = 65536;
        };

        /// <summary>用默认参数构造。</summary>
        ContentDefinedChunker() noexcept
            : ContentDefinedChunker(Options{})
        {}

        /// <summary>用参数构造；越界值会被夹取。</summary>
        /// <param name="options">分块参数。</param>
        explicit ContentDefinedChunker(const Options& options) noexcept
            : options_(options)
        {
            if (options_.MinimumSize < 64)
            {
                options_.MinimumSize = 64;
            }
            if (options_.AverageSize < options_.MinimumSize)
            {
                options_.AverageSize = options_.MinimumSize;
            }
            if (options_.MaximumSize < options_.AverageSize)
            {
                options_.MaximumSize = options_.AverageSize;
            }
            const SizeType limit = static_cast<SizeType>(1) << 30;
            if (options_.MaximumSize > limit)
            {
                options_.MaximumSize = limit;
            }
            SizeType bits = 0;
            while (bits < 30
                   && (static_cast<SizeType>(1) << bits) < options_.AverageSize)
            {
                ++bits;
            }
            mask_ = (static_cast<UInt64>(1) << bits) - 1;
        }

        /// <summary>实际生效的参数。</summary>
        /// <returns>夹取后的参数副本。</returns>
        [[nodiscard]] const Options& Configuration() const noexcept
        {
            return options_;
        }

        /// <summary>Gear 表项。</summary>
        /// <param name="byte">字节值。</param>
        /// <returns>对应的 64 位表项。</returns>
        [[nodiscard]] static UInt64 Gear(UInt8 byte) noexcept
        {
            return GearTable()[byte];
        }

        /// <summary>把数据切分为内容定义块。</summary>
        /// <param name="data">输入字节；空指针视为空输入。</param>
        /// <param name="size">字节数。</param>
        /// <param name="chunks">输出块列表（覆盖旧内容）。</param>
        void Chunk(const UInt8* data, SizeType size,
                   std::vector<ContentDefinedChunk>& chunks) const
        {
            chunks.clear();
            if (data == nullptr || size == 0)
            {
                return;
            }
            SizeType start = 0;
            while (start < size)
            {
                SizeType end = start + options_.MinimumSize;
                if (end >= size)
                {
                    chunks.push_back({start, size - start});
                    break;
                }
                const SizeType remaining = size - start;
                const SizeType limit = remaining > options_.MaximumSize
                    ? start + options_.MaximumSize
                    : size;
                UInt64 hash = 0;
                SizeType position = end;
                for (; position < limit; ++position)
                {
                    hash = (hash << 1) + Gear(data[position]);
                    if ((hash & mask_) == 0)
                    {
                        ++position;
                        break;
                    }
                }
                chunks.push_back({start, position - start});
                start = position;
            }
        }

    private:
        /// <summary>固定种子生成的 256 项表。</summary>
        [[nodiscard]] static const std::array<UInt64, 256>& GearTable() noexcept
        {
            static const std::array<UInt64, 256> table = []() {
                std::array<UInt64, 256> values{};
                UInt64 state = 0x9E3779B97F4A7C15ull;
                for (UInt64& value : values)
                {
                    state += 0x9E3779B97F4A7C15ull;
                    UInt64 z = state;
                    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
                    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
                    value = z ^ (z >> 31);
                }
                return values;
            }();
            return table;
        }

        Options options_;
        UInt64 mask_;
    };
}  // namespace ASL::Data
