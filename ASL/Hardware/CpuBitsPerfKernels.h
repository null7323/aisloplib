#pragma once

// ============================================================================
//  ASL/Hardware/CpuBitsPerfKernels.h
//  硬件位图与特性统计内核
//  硬件感知 / 算法优化内核：与同语义参考实现逐项对拍，避免 *Fast 命名。
// ============================================================================

#include "../Core/PerfKernelCommon.h"

namespace ASL::Hardware
{
    /// <summary>硬件位图与特性统计内核。</summary>
    class CpuBitsPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CpuBitsPerfKernels() = delete;

        /// <summary>批量 64 位字置位统计（AVX2 半字节查表 + SWAR 兜底，对比逐位循环）。</summary>
        /// <param name="words">64 位字数组。</param>
        /// <param name="count">字个数。</param>
        /// <returns>置位总数。</returns>
        [[nodiscard]] static SizeType CpuBitsPerfKernelsPopCountWords(const UInt64* words, SizeType count) noexcept
        {
            return ::ASL::KernelDetail::PopCountWords(words, count);
        }

        /// <summary>64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>尾部连续零位个数；输入 0 返回 64。</returns>
        [[nodiscard]] static int CpuBitsPerfKernelsTrailingZeros64(UInt64 value) noexcept
        {
            return ::ASL::KernelDetail::TrailingZeros64(value);
        }

        /// <summary>在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="candidates">候选字节集合。</param>
        /// <param name="count">候选个数。</param>
        /// <returns>首个命中下标；未命中返回 length。</returns>
        [[nodiscard]] static SizeType CpuBitsPerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
        {
            return ::ASL::KernelDetail::FindFirstInSet(data, length, candidates, count);
        }

    };
}
