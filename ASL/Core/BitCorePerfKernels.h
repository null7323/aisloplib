#pragma once

// ============================================================================
//  ASL/Core/BitCorePerfKernels.h
//  位运算与整数核心内核
//  硬件感知 / 算法优化内核：与同语义参考实现逐项对拍，避免 *Fast 命名。
// ============================================================================

#include "../Core/PerfKernelCommon.h"

namespace ASL::Core
{
    /// <summary>位运算与整数核心内核。</summary>
    class BitCorePerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitCorePerfKernels() = delete;

        /// <summary>64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>尾部连续零位个数；输入 0 返回 64。</returns>
        [[nodiscard]] static int BitCorePerfKernelsTrailingZeros64(UInt64 value) noexcept
        {
            return ::ASL::KernelDetail::TrailingZeros64(value);
        }

        /// <summary>批量 64 位字置位统计（AVX2 半字节查表 + SWAR 兜底，对比逐位循环）。</summary>
        /// <param name="words">64 位字数组。</param>
        /// <param name="count">字个数。</param>
        /// <returns>置位总数。</returns>
        [[nodiscard]] static SizeType BitCorePerfKernelsPopCountWords(const UInt64* words, SizeType count) noexcept
        {
            return ::ASL::KernelDetail::PopCountWords(words, count);
        }

        /// <summary>统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>目标字节出现次数。</returns>
        [[nodiscard]] static SizeType BitCorePerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
        {
            return ::ASL::KernelDetail::CountByte(data, length, target);
        }

    };
}
