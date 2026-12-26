#pragma once

// ============================================================================
//  ASL/SignalProcessing/DspPerfKernels.h
//  信号处理窗口与缩放内核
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

        /// <summary>批量定点缩放与钳位（SSE2 8 路并行乘法与 min/max，对比逐元素分支）。</summary>
        /// <param name="src">输入 16 位有符号样本。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="scaleQ8">Q8 定点缩放系数。</param>
        /// <param name="limit">绝对值上界。</param>
        /// <param name="dst">输出样本。</param>
        /// <returns>无。</returns>
        static void DspPerfKernelsScaleClamp(const Int16* src, SizeType count, Int32 scaleQ8, Int16 limit, Int16* dst) noexcept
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

        /// <summary>7 次多项式求值（Estrin 树形分治，缩短关键路径，对比 Horner 链）。</summary>
        /// <param name="x">求值点。</param>
        /// <param name="c">8 项系数数组（从常数项起）。</param>
        /// <returns>多项式值。</returns>
        [[nodiscard]] static double DspPerfKernelsEvaluatePoly(double x, const double* c) noexcept
        {
            if (c == nullptr) { return 0.0; }
            const double x2 = x * x;
            const double x4 = x2 * x2;
            const double low = (c[0] + c[1] * x) + x2 * (c[2] + c[3] * x);
            const double high = (c[4] + c[5] * x) + x2 * (c[6] + c[7] * x);
            return low + x4 * high;
        }

    };
}
