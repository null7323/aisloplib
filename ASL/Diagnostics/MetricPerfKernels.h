#pragma once

// ============================================================================
//  ASL/Diagnostics/MetricPerfKernels.h
//  指标采样与统计内核
//  硬件感知 / 算法优化内核：与同语义参考实现逐项对拍，避免 *Fast 命名。
// ============================================================================

#include "../Core/PerfKernelCommon.h"

namespace ASL::Diagnostics
{
    /// <summary>指标采样与统计内核。</summary>
    class MetricPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MetricPerfKernels() = delete;

        /// <summary>定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。</summary>
        /// <param name="src">输入数组。</param>
        /// <param name="length">数组长度。</param>
        /// <param name="window">窗口宽度。</param>
        /// <param name="dst">输出数组。</param>
        /// <returns>无。</returns>
        static void MetricPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
        {
            ::ASL::KernelDetail::SlidingSum(src, length, window, dst);
        }

        /// <summary>7 次多项式求值（Estrin 树形分治，缩短关键路径，对比 Horner 链）。</summary>
        /// <param name="x">求值点。</param>
        /// <param name="c">8 项系数数组（从常数项起）。</param>
        /// <returns>多项式值。</returns>
        [[nodiscard]] static double MetricPerfKernelsEvaluatePoly(double x, const double* c) noexcept
        {
            return ::ASL::KernelDetail::EvaluatePoly(x, c);
        }

        /// <summary>64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。</summary>
        /// <param name="data">输入字节序列。</param>
        /// <param name="length">字节个数。</param>
        /// <param name="seed">初始种子。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 MetricPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
        {
            return ::ASL::KernelDetail::Hash64(data, length, seed);
        }

    };
}
