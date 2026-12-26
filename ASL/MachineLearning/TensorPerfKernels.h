#pragma once

// ============================================================================
//  ASL/MachineLearning/TensorPerfKernels.h
//  张量分块与近似数值内核
//  硬件感知 / 算法优化内核：与同语义参考实现逐项对拍，避免 *Fast 命名。
// ============================================================================

#include "../Core/Types.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#if defined(__SSE2__) || defined(_M_X64)
#include <emmintrin.h>
#endif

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
            if (a == nullptr || b == nullptr || out == nullptr) { return; }
            #if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            if (n >= 4)
            {
                auto avx2Impl = [&]() ASL_AVX2_TARGET
                {
                    for (SizeType i = 0; i < n; i += 4)
                    {
                        for (SizeType j = 0; j < n; j += 4)
                        {
                            __m256d c0 = _mm256_setzero_pd();
                            __m256d c1 = _mm256_setzero_pd();
                            __m256d c2 = _mm256_setzero_pd();
                            __m256d c3 = _mm256_setzero_pd();
                            const double* a0 = a + (i + 0) * n;
                            const double* a1 = a + (i + 1) * n;
                            const double* a2 = a + (i + 2) * n;
                            const double* a3 = a + (i + 3) * n;
                            const double* bRow = b + j;
                            for (SizeType k = 0; k < n; ++k)
                            {
                                const __m256d bv = _mm256_loadu_pd(bRow);
                                c0 = _mm256_add_pd(c0, _mm256_mul_pd(_mm256_set1_pd(a0[k]), bv));
                                c1 = _mm256_add_pd(c1, _mm256_mul_pd(_mm256_set1_pd(a1[k]), bv));
                                c2 = _mm256_add_pd(c2, _mm256_mul_pd(_mm256_set1_pd(a2[k]), bv));
                                c3 = _mm256_add_pd(c3, _mm256_mul_pd(_mm256_set1_pd(a3[k]), bv));
                                bRow += n;
                            }
                            _mm256_storeu_pd(out + (i + 0) * n + j, c0);
                            _mm256_storeu_pd(out + (i + 1) * n + j, c1);
                            _mm256_storeu_pd(out + (i + 2) * n + j, c2);
                            _mm256_storeu_pd(out + (i + 3) * n + j, c3);
                        }
                    }
                };
            #if ASL_HAS_AVX2
                avx2Impl();
                return;
            #else
                if (::ASL::Detail::RuntimeHasAvx2()) { avx2Impl(); return; }
            #endif
            }
            #endif
            #if defined(__SSE2__) || defined(_M_X64)
            for (SizeType i = 0; i < n; i += 4)
            {
                for (SizeType j = 0; j < n; j += 4)
                {
                    __m128d c00 = _mm_setzero_pd(), c01 = _mm_setzero_pd();
                    __m128d c10 = _mm_setzero_pd(), c11 = _mm_setzero_pd();
                    __m128d c20 = _mm_setzero_pd(), c21 = _mm_setzero_pd();
                    __m128d c30 = _mm_setzero_pd(), c31 = _mm_setzero_pd();
                    const double* a0 = a + (i + 0) * n;
                    const double* a1 = a + (i + 1) * n;
                    const double* a2 = a + (i + 2) * n;
                    const double* a3 = a + (i + 3) * n;
                    const double* bRow = b + j;
                    for (SizeType k = 0; k < n; ++k)
                    {
                        const __m128d b01 = _mm_loadu_pd(bRow);
                        const __m128d b23 = _mm_loadu_pd(bRow + 2);
                        const __m128d va0 = _mm_set1_pd(a0[k]);
                        c00 = _mm_add_pd(c00, _mm_mul_pd(va0, b01));
                        c01 = _mm_add_pd(c01, _mm_mul_pd(va0, b23));
                        const __m128d va1 = _mm_set1_pd(a1[k]);
                        c10 = _mm_add_pd(c10, _mm_mul_pd(va1, b01));
                        c11 = _mm_add_pd(c11, _mm_mul_pd(va1, b23));
                        const __m128d va2 = _mm_set1_pd(a2[k]);
                        c20 = _mm_add_pd(c20, _mm_mul_pd(va2, b01));
                        c21 = _mm_add_pd(c21, _mm_mul_pd(va2, b23));
                        const __m128d va3 = _mm_set1_pd(a3[k]);
                        c30 = _mm_add_pd(c30, _mm_mul_pd(va3, b01));
                        c31 = _mm_add_pd(c31, _mm_mul_pd(va3, b23));
                        bRow += n;
                    }
                    _mm_storeu_pd(out + (i + 0) * n + j, c00);
                    _mm_storeu_pd(out + (i + 0) * n + j + 2, c01);
                    _mm_storeu_pd(out + (i + 1) * n + j, c10);
                    _mm_storeu_pd(out + (i + 1) * n + j + 2, c11);
                    _mm_storeu_pd(out + (i + 2) * n + j, c20);
                    _mm_storeu_pd(out + (i + 2) * n + j + 2, c21);
                    _mm_storeu_pd(out + (i + 3) * n + j, c30);
                    _mm_storeu_pd(out + (i + 3) * n + j + 2, c31);
                }
            }
            #else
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
            #endif
        }

        /// <summary>快速倒数平方根（指数折半初值 + 一次 Newton 迭代，相对误差约 1e-3）。</summary>
        /// <param name="x">正实数。</param>
        /// <returns>1 / sqrt(x) 的近似值；x 非正返回 0。</returns>
        [[nodiscard]] static double TensorPerfKernelsApproxInvSqrt(double x) noexcept
        {
            if (!(x > 0.0)) { return 0.0; }
            union { double asDouble; UInt64 asBits; } value;
            value.asDouble = x;
            value.asBits = 0x5FE6EB50C7B537A9ull - (value.asBits >> 1);
            const double y0 = value.asDouble;
            return y0 * (1.5 - 0.5 * x * y0 * y0);
        }

        /// <summary>定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。</summary>
        /// <param name="src">输入数组。</param>
        /// <param name="length">数组长度。</param>
        /// <param name="window">窗口宽度。</param>
        /// <param name="dst">输出数组。</param>
        /// <returns>无。</returns>
        static void TensorPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
        {
            if (src == nullptr || dst == nullptr || length == 0 || window == 0) { return; }
            double acc = 0.0;
            SizeType i = 0;
            for (; i < window && i < length; ++i)
            {
                acc += src[i];
                dst[i] = acc;
            }
            for (; i < length; ++i)
            {
                acc += src[i] - src[i - window];
                dst[i] = acc;
            }
        }

    };
}
