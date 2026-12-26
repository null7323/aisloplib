#pragma once

// ============================================================================
//  ASL/Mathematics/MathKernelPerfKernels.h
//  多项式与近似数值内核
//  硬件感知 / 算法优化内核：与同语义参考实现逐项对拍，避免 *Fast 命名。
// ============================================================================

#include "../Core/PerfKernelCommon.h"

namespace ASL::Mathematics
{
    /// <summary>多项式与近似数值内核。</summary>
    class MathKernelPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MathKernelPerfKernels() = delete;

        /// <summary>7 次多项式求值（Estrin 树形分治，缩短关键路径，对比 Horner 链）。</summary>
        /// <param name="x">求值点。</param>
        /// <param name="c">8 项系数数组（从常数项起）。</param>
        /// <returns>多项式值。</returns>
        [[nodiscard]] static double MathKernelPerfKernelsEvaluatePoly(double x, const double* c) noexcept
        {
            return ::ASL::KernelDetail::EvaluatePoly(x, c);
        }

        /// <summary>快速倒数平方根（指数折半初值 + 一次 Newton 迭代，相对误差约 1e-3）。</summary>
        /// <param name="x">正实数。</param>
        /// <returns>1 / sqrt(x) 的近似值；x 非正返回 0。</returns>
        [[nodiscard]] static double MathKernelPerfKernelsApproxInvSqrt(double x) noexcept
        {
            return ::ASL::KernelDetail::ApproxInvSqrt(x);
        }

        /// <summary>4x4 分块矩阵乘加（寄存器累加 + AVX2 4 路，对比朴素三重循环）。</summary>
        /// <param name="a">左矩阵（row-major，维度 n×n）。</param>
        /// <param name="b">右矩阵（row-major，维度 n×n）。</param>
        /// <param name="out">结果矩阵（row-major，维度 n×n）。</param>
        /// <param name="n">矩阵阶数（4 的倍数）。</param>
        /// <returns>无。</returns>
        static void MathKernelPerfKernelsBlockedMatMul4(const double* a, const double* b, double* out, SizeType n) noexcept
        {
            ::ASL::KernelDetail::BlockedMatMul4(a, b, out, n);
        }

    };
}
