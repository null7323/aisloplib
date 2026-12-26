#pragma once

// ============================================================================
//  ASL/Channels/ChannelPerfKernels.h
//  通道消息字节与位图内核
//  硬件感知 / 算法优化内核：与同语义参考实现逐项对拍，避免 *Fast 命名。
// ============================================================================

#include "../Core/PerfKernelCommon.h"

namespace ASL::Channels
{
    /// <summary>通道消息字节与位图内核。</summary>
    class ChannelPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ChannelPerfKernels() = delete;

        /// <summary>统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>目标字节出现次数。</returns>
        [[nodiscard]] static SizeType ChannelPerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
        {
            return ::ASL::KernelDetail::CountByte(data, length, target);
        }

        /// <summary>64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>尾部连续零位个数；输入 0 返回 64。</returns>
        [[nodiscard]] static int ChannelPerfKernelsTrailingZeros64(UInt64 value) noexcept
        {
            return ::ASL::KernelDetail::TrailingZeros64(value);
        }

        /// <summary>64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。</summary>
        /// <param name="data">输入字节序列。</param>
        /// <param name="length">字节个数。</param>
        /// <param name="seed">初始种子。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 ChannelPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
        {
            return ::ASL::KernelDetail::Hash64(data, length, seed);
        }

    };
}
