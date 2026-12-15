#pragma once

// ============================================================================
//  ASL/Hardware/MemoryInterleave.h
//  物理地址交织拆分：channel / rank / bank 的低位交叉映射
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  内存控制器的地址映射决定了 DRAM 带宽与冲突模式：地址的低位按
//  [缓存行][channel][rank] 交织，使连续访问散布到多个通道。做访存性能建模、
//  分析大页的通道分布、解释 stride 访问的带宽差异时需要能按配置拆地址。
//  本文件把"地址 -> channel/rank/行内偏移"的位域拆分封装成可配置工具。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 地址布局：[rankBits][channelBits][lineOffsetBits][行内偏移]；
//  * LineOffsetBits 默认为 8（256B cache line，含 rank 交织粒度）；
//  * Decode 返回三元组 (channel, rank, offset)，offset 是行内偏移；
//  * 纯位运算，无状态，可用 Python 逐值对拍。
//
//  边界
//  --------------------------------------------------------------------------
//  channelBits/rankBits 在 [0,16]；lineOffsetBits 在 [0,32]；
//  地址超过 64 位无法表示（本接口用 UInt64）。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Hardware
{
    /// <summary>地址拆分结果。</summary>
    struct InterleaveSplit
    {
        /// <summary>通道号。</summary>
        UInt32 Channel = 0;
        /// <summary>rank 号。</summary>
        UInt32 Rank = 0;
        /// <summary>行内偏移（字节）。</summary>
        UInt64 Offset = 0;
    };

    /// <summary>可配置的地址交织拆分器。</summary>
    class MemoryInterleave final
    {
    private:
        /// <summary>通道位数。</summary>
        UInt32 channelBits_ = 0;
        /// <summary>rank 位数。</summary>
        UInt32 rankBits_ = 0;
        /// <summary>缓存行偏移位数。</summary>
        UInt32 lineOffsetBits_ = 8;

    public:
        /// <summary>构造拆分器。</summary>
        /// <param name="channelBits">通道位数，0 表示单通道。</param>
        /// <param name="rankBits">rank 位数，0 表示单 rank。</param>
        /// <param name="lineOffsetBits">缓存行偏移位数（默认 8）。</param>
        MemoryInterleave(UInt32 channelBits, UInt32 rankBits, UInt32 lineOffsetBits = 8)
            : channelBits_(channelBits > 16 ? 16 : channelBits)
            , rankBits_(rankBits > 16 ? 16 : rankBits)
            , lineOffsetBits_(lineOffsetBits > 32 ? 32 : lineOffsetBits)
        {
        }

        /// <summary>拆分一个物理地址。</summary>
        /// <param name="address">物理地址。</param>
        /// <returns>channel/rank/offset 三元组。</returns>
        [[nodiscard]] InterleaveSplit Decode(UInt64 address) const noexcept
        {
            InterleaveSplit split;
            const UInt32 lineBits = lineOffsetBits_;
            UInt64 shifted = (lineBits < 64) ? (address >> lineBits) : 0;
            const UInt64 channelMask = (channelBits_ == 0) ? 0 : ((1ull << channelBits_) - 1);
            split.Channel = static_cast<UInt32>(shifted & channelMask);
            shifted >>= channelBits_;
            const UInt64 rankMask = (rankBits_ == 0) ? 0 : ((1ull << rankBits_) - 1);
            split.Rank = static_cast<UInt32>(shifted & rankMask);
            const UInt64 offsetMask = (lineBits == 0)
                ? 0
                : ((lineBits >= 64) ? ~0ull : ((1ull << lineBits) - 1));
            split.Offset = address & offsetMask;
            return split;
        }

        /// <summary>通道数。</summary>
        [[nodiscard]] UInt64 ChannelCount() const noexcept
        {
            return (channelBits_ == 0) ? 1 : (1ull << channelBits_);
        }

        /// <summary>rank 数。</summary>
        [[nodiscard]] UInt64 RankCount() const noexcept
        {
            return (rankBits_ == 0) ? 1 : (1ull << rankBits_);
        }
    };
}  // namespace ASL::Hardware
