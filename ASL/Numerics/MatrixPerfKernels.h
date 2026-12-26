#pragma once

// ============================================================================
//  ASL/Numerics/MatrixPerfKernels.h
//  稠密矩阵分块与向量内核
//  硬件感知 / 算法优化内核：与同语义参考实现逐项对拍，避免 *Fast 命名。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#if defined(__SSE2__) || defined(_M_X64)
#include <emmintrin.h>
#endif

namespace ASL::Numerics
{
    /// <summary>稠密矩阵分块与向量内核。</summary>
    class MatrixPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixPerfKernels() = delete;

        /// <summary>4x4 分块矩阵乘加（寄存器累加 + 连续行访问，对比朴素三重循环）。</summary>
        /// <param name="a">左矩阵（row-major，维度 n×n）。</param>
        /// <param name="b">右矩阵（row-major，维度 n×n）。</param>
        /// <param name="out">结果矩阵（row-major，维度 n×n）。</param>
        /// <param name="n">矩阵阶数（4 的倍数）。</param>
        /// <returns>无。</returns>
        static void MatrixPerfKernelsBlockedMatMul4(const double* a, const double* b, double* out, SizeType n) noexcept
        {
            if (a == nullptr || b == nullptr || out == nullptr) { return; }
            for (SizeType i = 0; i < n; i += 4)
            {
                for (SizeType j = 0; j < n; j += 4)
                {
                    double c00 = 0, c01 = 0, c02 = 0, c03 = 0;
                    double c10 = 0, c11 = 0, c12 = 0, c13 = 0;
                    double c20 = 0, c21 = 0, c22 = 0, c23 = 0;
                    double c30 = 0, c31 = 0, c32 = 0, c33 = 0;
                    for (SizeType k = 0; k < n; ++k)
                    {
                        const double a0 = a[(i + 0) * n + k], a1 = a[(i + 1) * n + k];
                        const double a2 = a[(i + 2) * n + k], a3 = a[(i + 3) * n + k];
                        const double b0 = b[k * n + j + 0], b1 = b[k * n + j + 1];
                        const double b2 = b[k * n + j + 2], b3 = b[k * n + j + 3];
                        c00 += a0 * b0; c01 += a0 * b1; c02 += a0 * b2; c03 += a0 * b3;
                        c10 += a1 * b0; c11 += a1 * b1; c12 += a1 * b2; c13 += a1 * b3;
                        c20 += a2 * b0; c21 += a2 * b1; c22 += a2 * b2; c23 += a2 * b3;
                        c30 += a3 * b0; c31 += a3 * b1; c32 += a3 * b2; c33 += a3 * b3;
                    }
                    out[(i + 0) * n + j + 0] = c00; out[(i + 0) * n + j + 1] = c01;
                    out[(i + 0) * n + j + 2] = c02; out[(i + 0) * n + j + 3] = c03;
                    out[(i + 1) * n + j + 0] = c10; out[(i + 1) * n + j + 1] = c11;
                    out[(i + 1) * n + j + 2] = c12; out[(i + 1) * n + j + 3] = c13;
                    out[(i + 2) * n + j + 0] = c20; out[(i + 2) * n + j + 1] = c21;
                    out[(i + 2) * n + j + 2] = c22; out[(i + 2) * n + j + 3] = c23;
                    out[(i + 3) * n + j + 0] = c30; out[(i + 3) * n + j + 1] = c31;
                    out[(i + 3) * n + j + 2] = c32; out[(i + 3) * n + j + 3] = c33;
                }
            }
        }

        /// <summary>7 次多项式求值（Estrin 树形分治，缩短关键路径，对比 Horner 链）。</summary>
        /// <param name="x">求值点。</param>
        /// <param name="c">8 项系数数组（从常数项起）。</param>
        /// <returns>多项式值。</returns>
        [[nodiscard]] static double MatrixPerfKernelsEvaluatePoly(double x, const double* c) noexcept
        {
            if (c == nullptr) { return 0.0; }
            const double x2 = x * x;
            const double x4 = x2 * x2;
            const double low = (c[0] + c[1] * x) + x2 * (c[2] + c[3] * x);
            const double high = (c[4] + c[5] * x) + x2 * (c[6] + c[7] * x);
            return low + x4 * high;
        }

        /// <summary>批量定点缩放与钳位（SSE2 8 路并行乘法与 min/max，对比逐元素分支）。</summary>
        /// <param name="src">输入 16 位有符号样本。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="scaleQ8">Q8 定点缩放系数。</param>
        /// <param name="limit">绝对值上界。</param>
        /// <param name="dst">输出样本。</param>
        /// <returns>无。</returns>
        static void MatrixPerfKernelsScaleClamp(const Int16* src, SizeType count, Int32 scaleQ8, Int16 limit, Int16* dst) noexcept
        {
            if (src == nullptr || dst == nullptr || count == 0) { return; }
            #if defined(__SSE2__) || defined(_M_X64)
            const __m128i scale = _mm_set1_epi16(static_cast<short>(scaleQ8));
            const __m128i hi = _mm_set1_epi16(limit);
            const __m128i lo = _mm_set1_epi16(static_cast<short>(-limit));
            SizeType i = 0;
            for (; i + 8 <= count; i += 8)
            {
                __m128i v = _mm_loadu_si128(reinterpret_cast<const __m128i*>(src + i));
                v = _mm_mulhi_epi16(v, scale);
                v = _mm_min_epi16(v, hi);
                v = _mm_max_epi16(v, lo);
                _mm_storeu_si128(reinterpret_cast<__m128i*>(dst + i), v);
            }
            for (; i < count; ++i)
            {
                Int32 v = (static_cast<Int32>(src[i]) * scaleQ8) >> 16;
                if (v > limit) { v = limit; }
                if (v < -limit) { v = -limit; }
                dst[i] = static_cast<Int16>(v);
            }
            #else
            for (SizeType i = 0; i < count; ++i)
            {
                Int32 v = (static_cast<Int32>(src[i]) * scaleQ8) >> 16;
                if (v > limit) { v = limit; }
                if (v < -limit) { v = -limit; }
                dst[i] = static_cast<Int16>(v);
            }
            #endif
        }

    };
}
