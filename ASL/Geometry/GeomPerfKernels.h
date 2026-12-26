#pragma once

// ============================================================================
//  ASL/Geometry/GeomPerfKernels.h
//  几何数值与近似内核
//  硬件感知 / 算法优化内核：与同语义参考实现逐项对拍，避免 *Fast 命名。
// ============================================================================

#include "../Core/PerfKernelCommon.h"

namespace ASL::Geometry
{
    /// <summary>几何数值与近似内核。</summary>
    class GeomPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GeomPerfKernels() = delete;

        /// <summary>快速倒数平方根（指数折半初值 + 一次 Newton 迭代，相对误差约 1e-3）。</summary>
        /// <param name="x">正实数。</param>
        /// <returns>1 / sqrt(x) 的近似值；x 非正返回 0。</returns>
        [[nodiscard]] static double GeomPerfKernelsApproxInvSqrt(double x) noexcept
        {
            return ::ASL::KernelDetail::ApproxInvSqrt(x);
        }

        /// <summary>7 次多项式求值（Estrin 树形分治，缩短关键路径，对比 Horner 链）。</summary>
        /// <param name="x">求值点。</param>
        /// <param name="c">8 项系数数组（从常数项起）。</param>
        /// <returns>多项式值。</returns>
        [[nodiscard]] static double GeomPerfKernelsEvaluatePoly(double x, const double* c) noexcept
        {
            return ::ASL::KernelDetail::EvaluatePoly(x, c);
        }

        /// <summary>定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。</summary>
        /// <param name="src">输入数组。</param>
        /// <param name="length">数组长度。</param>
        /// <param name="window">窗口宽度。</param>
        /// <param name="dst">输出数组。</param>
        /// <returns>无。</returns>
        static void GeomPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
        {
            ::ASL::KernelDetail::SlidingSum(src, length, window, dst);
        }

    };
}
