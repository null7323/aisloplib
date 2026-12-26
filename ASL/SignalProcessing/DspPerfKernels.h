#pragma once

// ============================================================================
//  ASL/SignalProcessing/DspPerfKernels.h
//  信号处理窗口与缩放内核
//  硬件感知 / 算法优化内核：与同语义参考实现逐项对拍，避免 *Fast 命名。
// ============================================================================

#include "../Core/PerfKernelCommon.h"

namespace ASL::SignalProcessing
{
    /// <summary>信号处理窗口与缩放内核。</summary>
    class DspPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DspPerfKernels() = delete;

        /// <summary>定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。</summary>
        /// <param name="src">输入数组。</param>
        /// <param name="length">数组长度。</param>
        /// <param name="window">窗口宽度。</param>
        /// <param name="dst">输出数组。</param>
        /// <returns>无。</returns>
        static void DspPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
        {
            ::ASL::KernelDetail::SlidingSum(src, length, window, dst);
        }

        /// <summary>就地前缀和（单次运行累加 O(n)，对比逐位置重算 O(n^2)）。</summary>
        /// <param name="src">输入数组。</param>
        /// <param name="length">数组长度。</param>
        /// <param name="dst">输出前缀和数组。</param>
        /// <returns>无。</returns>
        static void DspPerfKernelsPrefixSum(const double* src, SizeType length, double* dst) noexcept
        {
            ::ASL::KernelDetail::PrefixSum(src, length, dst);
        }

        /// <summary>7 次多项式求值（Estrin 树形分治，缩短关键路径，对比 Horner 链）。</summary>
        /// <param name="x">求值点。</param>
        /// <param name="c">8 项系数数组（从常数项起）。</param>
        /// <returns>多项式值。</returns>
        [[nodiscard]] static double DspPerfKernelsEvaluatePoly(double x, const double* c) noexcept
        {
            return ::ASL::KernelDetail::EvaluatePoly(x, c);
        }

    };
}
