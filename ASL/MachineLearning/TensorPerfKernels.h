#pragma once

// ============================================================================
//  ASL/MachineLearning/TensorPerfKernels.h
//  张量分块与近似数值内核
//  硬件感知 / 算法优化内核：与同语义参考实现逐项对拍，避免 *Fast 命名。
// ============================================================================

#include "../Core/PerfKernelCommon.h"

namespace ASL::MachineLearning
{
    /// <summary>张量分块与近似数值内核。</summary>
    class TensorPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TensorPerfKernels() = delete;

        /// <summary>4x4 分块矩阵乘加（寄存器累加 + AVX2 4 路，对比朴素三重循环）。</summary>
        /// <param name="a">左矩阵（row-major，维度 n×n）。</param>
        /// <param name="b">右矩阵（row-major，维度 n×n）。</param>
        /// <param name="out">结果矩阵（row-major，维度 n×n）。</param>
        /// <param name="n">矩阵阶数（4 的倍数）。</param>
        /// <returns>无。</returns>
        static void TensorPerfKernelsBlockedMatMul4(const double* a, const double* b, double* out, SizeType n) noexcept
        {
            ::ASL::KernelDetail::BlockedMatMul4(a, b, out, n);
        }

        /// <summary>快速倒数平方根（指数折半初值 + 一次 Newton 迭代，相对误差约 1e-3）。</summary>
        /// <param name="x">正实数。</param>
        /// <returns>1 / sqrt(x) 的近似值；x 非正返回 0。</returns>
        [[nodiscard]] static double TensorPerfKernelsApproxInvSqrt(double x) noexcept
        {
            return ::ASL::KernelDetail::ApproxInvSqrt(x);
        }

        /// <summary>定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。</summary>
        /// <param name="src">输入数组。</param>
        /// <param name="length">数组长度。</param>
        /// <param name="window">窗口宽度。</param>
        /// <param name="dst">输出数组。</param>
        /// <returns>无。</returns>
        static void TensorPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
        {
            ::ASL::KernelDetail::SlidingSum(src, length, window, dst);
        }

    };
}
