#pragma once

// ============================================================================
//  ASL/Imaging/PixelRowPerfKernels.h
//  像素行处理与编码内核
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

namespace ASL::Imaging
{
    /// <summary>像素行处理与编码内核。</summary>
    class PixelRowPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PixelRowPerfKernels() = delete;

        /// <summary>就地前缀和（单次运行累加 O(n)，对比逐位置重算 O(n^2)）。</summary>
        /// <param name="src">输入数组。</param>
        /// <param name="length">数组长度。</param>
        /// <param name="dst">输出前缀和数组。</param>
        /// <returns>无。</returns>
        static void PixelRowPerfKernelsPrefixSum(const double* src, SizeType length, double* dst) noexcept
        {
            if (src == nullptr || dst == nullptr || length == 0) { return; }
            double acc = 0.0;
            for (SizeType i = 0; i < length; ++i)
            {
                acc += src[i];
                dst[i] = acc;
            }
        }

        /// <summary>把字节序列编码为大写十六进制文本（AVX2 半字节查表，对比格式化输出）。</summary>
        /// <param name="src">源字节序列。</param>
        /// <param name="length">字节个数。</param>
        /// <param name="dst">输出缓冲，长度至少 2 * length。</param>
        /// <returns>无。</returns>
        static void PixelRowPerfKernelsEncodeHex(const UInt8* src, SizeType length, char* dst) noexcept
        {
            if (src == nullptr || dst == nullptr || length == 0) { return; }
            #if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            {
                auto avx2Impl = [&]() ASL_AVX2_TARGET
                {
                    const __m256i lut = _mm256_setr_epi8(
                        '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F',
                        '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F');
                    const __m256i mask = _mm256_set1_epi8(0x0F);
                    SizeType i = 0;
                    for (; i + 32 <= length; i += 32)
                    {
                        const __m256i input = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(src + i));
                        const __m256i high = _mm256_and_si256(_mm256_srli_epi16(input, 4), mask);
                        const __m256i low = _mm256_and_si256(input, mask);
                        const __m256i outLo = _mm256_shuffle_epi8(lut, _mm256_unpacklo_epi8(high, low));
                        const __m256i outHi = _mm256_shuffle_epi8(lut, _mm256_unpackhi_epi8(high, low));
                        _mm_storeu_si128(reinterpret_cast<__m128i*>(dst + 2 * i), _mm256_castsi256_si128(outLo));
                        _mm_storeu_si128(reinterpret_cast<__m128i*>(dst + 2 * i + 16), _mm256_castsi256_si128(outHi));
                        _mm_storeu_si128(reinterpret_cast<__m128i*>(dst + 2 * i + 32), _mm256_extracti128_si256(outLo, 1));
                        _mm_storeu_si128(reinterpret_cast<__m128i*>(dst + 2 * i + 48), _mm256_extracti128_si256(outHi, 1));
                    }
                    static constexpr char digits[17] = "0123456789ABCDEF";
                    for (; i < length; ++i)
                    {
                        const UInt8 b = src[i];
                        dst[2 * i] = digits[b >> 4];
                        dst[2 * i + 1] = digits[b & 15];
                    }
                };
            #if ASL_HAS_AVX2
                avx2Impl();
                return;
            #else
                if (length >= 32 && ::ASL::Detail::RuntimeHasAvx2()) { avx2Impl(); return; }
            #endif
            }
            #endif
            static constexpr char digits[17] = "0123456789ABCDEF";
            for (SizeType i = 0; i < length; ++i)
            {
                const UInt8 b = src[i];
                dst[2 * i] = digits[b >> 4];
                dst[2 * i + 1] = digits[b & 15];
            }
        }

        /// <summary>定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。</summary>
        /// <param name="src">输入数组。</param>
        /// <param name="length">数组长度。</param>
        /// <param name="window">窗口宽度。</param>
        /// <param name="dst">输出数组。</param>
        /// <returns>无。</returns>
        static void PixelRowPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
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
