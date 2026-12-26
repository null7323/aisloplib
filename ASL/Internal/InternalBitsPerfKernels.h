#pragma once

// ============================================================================
//  ASL/Internal/InternalBitsPerfKernels.h
//  内部位与哈希基础设施
//  硬件感知 / 算法优化内核：与同语义参考实现逐项对拍，避免 *Fast 命名。
// ============================================================================

#include "../Core/PerfKernelCommon.h"

namespace ASL::Internal
{
    /// <summary>内部位与哈希基础设施。</summary>
    class InternalBitsPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        InternalBitsPerfKernels() = delete;

        /// <summary>批量 64 位字置位统计（AVX2 半字节查表 + SWAR 兜底，对比逐位循环）。</summary>
        /// <param name="words">64 位字数组。</param>
        /// <param name="count">字个数。</param>
        /// <returns>置位总数。</returns>
        [[nodiscard]] static SizeType InternalBitsPerfKernelsPopCountWords(const UInt64* words, SizeType count) noexcept
        {
            return ::ASL::KernelDetail::PopCountWords(words, count);
        }

        /// <summary>64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。</summary>
        /// <param name="data">输入字节序列。</param>
        /// <param name="length">字节个数。</param>
        /// <param name="seed">初始种子。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 InternalBitsPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
        {
            return ::ASL::KernelDetail::Hash64(data, length, seed);
        }

        /// <summary>64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>尾部连续零位个数；输入 0 返回 64。</returns>
        [[nodiscard]] static int InternalBitsPerfKernelsTrailingZeros64(UInt64 value) noexcept
        {
            return ::ASL::KernelDetail::TrailingZeros64(value);
        }

    };
}
