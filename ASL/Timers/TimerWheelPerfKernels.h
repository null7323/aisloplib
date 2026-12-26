#pragma once

// ============================================================================
//  ASL/Timers/TimerWheelPerfKernels.h
//  定时轮位图与窗口内核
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

namespace ASL::Timers
{
    /// <summary>定时轮位图与窗口内核。</summary>
    class TimerWheelPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TimerWheelPerfKernels() = delete;

        /// <summary>64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>尾部连续零位个数；输入 0 返回 64。</returns>
        [[nodiscard]] static int TimerWheelPerfKernelsTrailingZeros64(UInt64 value) noexcept
        {
            if (value == 0) { return 64; }
            static constexpr int table[64] = {
                0, 1, 48, 2, 57, 49, 28, 3, 61, 58, 50, 42, 38, 29, 17, 4,
                62, 55, 59, 36, 53, 51, 43, 22, 45, 39, 33, 30, 24, 18, 12, 5,
                63, 47, 56, 27, 60, 41, 37, 16, 54, 35, 52, 21, 44, 32, 23, 11,
                46, 26, 40, 15, 34, 20, 31, 10, 25, 14, 19, 9, 13, 8, 7, 6};
            return table[((value & (~value + 1ull)) * 0x03F79D71B4CB0A89ull) >> 58];
        }

        /// <summary>批量 64 位字置位统计（AVX2 半字节查表 + SWAR 兜底，对比逐位循环）。</summary>
        /// <param name="words">64 位字数组。</param>
        /// <param name="count">字个数。</param>
        /// <returns>置位总数。</returns>
        [[nodiscard]] static SizeType TimerWheelPerfKernelsPopCountWords(const UInt64* words, SizeType count) noexcept
        {
            if (words == nullptr || count == 0) { return 0; }
            #if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            {
                auto avx2Impl = [&]() ASL_AVX2_TARGET -> SizeType
                {
                    const __m256i lut = _mm256_setr_epi8(
                        0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4,
                        0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4);
                    const __m256i lowMask = _mm256_set1_epi8(0x0F);
                    const __m256i zero = _mm256_setzero_si256();
                    __m256i accumulator = zero;
                    SizeType i = 0;
                    for (; i + 4 <= count; i += 4)
                    {
                        const __m256i block = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(words + i));
                        const __m256i low = _mm256_and_si256(block, lowMask);
                        const __m256i high = _mm256_and_si256(_mm256_srli_epi16(block, 4), lowMask);
                        const __m256i bits = _mm256_add_epi8(
                            _mm256_shuffle_epi8(lut, low), _mm256_shuffle_epi8(lut, high));
                        accumulator = _mm256_add_epi64(accumulator, _mm256_sad_epu8(bits, zero));
                    }
                    UInt64 lanes[4];
                    _mm256_storeu_si256(reinterpret_cast<__m256i*>(lanes), accumulator);
                    SizeType total = static_cast<SizeType>(lanes[0] + lanes[1] + lanes[2] + lanes[3]);
                    for (; i < count; ++i)
                    {
                        UInt64 v = words[i];
                        v -= (v >> 1) & 0x5555555555555555ull;
                        v = (v & 0x3333333333333333ull) + ((v >> 2) & 0x3333333333333333ull);
                        v = (v + (v >> 4)) & 0x0F0F0F0F0F0F0F0Full;
                        total += static_cast<SizeType>((v * 0x0101010101010101ull) >> 56);
                    }
                    return total;
                };
            #if ASL_HAS_AVX2
                return avx2Impl();
            #else
                if (count >= 4 && ::ASL::Detail::RuntimeHasAvx2()) { return avx2Impl(); }
            #endif
            }
            #endif
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                UInt64 v = words[i];
                v -= (v >> 1) & 0x5555555555555555ull;
                v = (v & 0x3333333333333333ull) + ((v >> 2) & 0x3333333333333333ull);
                v = (v + (v >> 4)) & 0x0F0F0F0F0F0F0F0Full;
                total += static_cast<SizeType>((v * 0x0101010101010101ull) >> 56);
            }
            return total;
        }

        /// <summary>定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。</summary>
        /// <param name="src">输入数组。</param>
        /// <param name="length">数组长度。</param>
        /// <param name="window">窗口宽度。</param>
        /// <param name="dst">输出数组。</param>
        /// <returns>无。</returns>
        static void TimerWheelPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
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
