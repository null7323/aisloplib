#pragma once

// ============================================================================
//  ASL/Algorithms/SequencePerfKernels.h
//  序列扫描与窗口统计内核
//  硬件感知 / 算法优化内核：与同语义参考实现逐项对拍，避免 *Fast 命名。
// ============================================================================

#include "../Core/PerfKernelCommon.h"

namespace ASL::Algorithms
{
    /// <summary>序列扫描与窗口统计内核。</summary>
    class SequencePerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SequencePerfKernels() = delete;

        /// <summary>定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。</summary>
        /// <param name="src">输入数组。</param>
        /// <param name="length">数组长度。</param>
        /// <param name="window">窗口宽度。</param>
        /// <param name="dst">输出数组。</param>
        /// <returns>无。</returns>
        static void SequencePerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
        {
            ::ASL::KernelDetail::SlidingSum(src, length, window, dst);
        }

        /// <summary>64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>尾部连续零位个数；输入 0 返回 64。</returns>
        [[nodiscard]] static int SequencePerfKernelsTrailingZeros64(UInt64 value) noexcept
        {
            return ::ASL::KernelDetail::TrailingZeros64(value);
        }

        /// <summary>统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>目标字节出现次数。</returns>
        [[nodiscard]] static SizeType SequencePerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
        {
            return ::ASL::KernelDetail::CountByte(data, length, target);
        }

    };
}
