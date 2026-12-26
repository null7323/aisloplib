#pragma once

// ============================================================================
//  ASL/Numerics/MatrixPerfKernels.h
//  稠密矩阵分块与向量内核
//  硬件感知 / 算法优化内核：与同语义参考实现逐项对拍，避免 *Fast 命名。
// ============================================================================

#include "../Core/PerfKernelCommon.h"

namespace ASL::Numerics
{
    /// <summary>稠密矩阵分块与向量内核。</summary>
    class MatrixPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixPerfKernels() = delete;

        /// <summary>4x4 分块矩阵乘加（寄存器累加 + AVX2 4 路，对比朴素三重循环）。</summary>
        /// <param name="a">左矩阵（row-major，维度 n×n）。</param>
        /// <param name="b">右矩阵（row-major，维度 n×n）。</param>
        /// <param name="out">结果矩阵（row-major，维度 n×n）。</param>
        /// <param name="n">矩阵阶数（4 的倍数）。</param>
        /// <returns>无。</returns>
        static void MatrixPerfKernelsBlockedMatMul4(const double* a, const double* b, double* out, SizeType n) noexcept
        {
            ::ASL::KernelDetail::BlockedMatMul4(a, b, out, n);
        }

        /// <summary>7 次多项式求值（Estrin 树形分治，缩短关键路径，对比 Horner 链）。</summary>
        /// <param name="x">求值点。</param>
        /// <param name="c">8 项系数数组（从常数项起）。</param>
        /// <returns>多项式值。</returns>
        [[nodiscard]] static double MatrixPerfKernelsEvaluatePoly(double x, const double* c) noexcept
        {
            return ::ASL::KernelDetail::EvaluatePoly(x, c);
        }

        /// <summary>就地前缀和（单次运行累加 O(n)，对比逐位置重算 O(n^2)）。</summary>
        /// <param name="src">输入数组。</param>
        /// <param name="length">数组长度。</param>
        /// <param name="dst">输出前缀和数组。</param>
        /// <returns>无。</returns>
        static void MatrixPerfKernelsPrefixSum(const double* src, SizeType length, double* dst) noexcept
        {
            ::ASL::KernelDetail::PrefixSum(src, length, dst);
        }

    };
}
