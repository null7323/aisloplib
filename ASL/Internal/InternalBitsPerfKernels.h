#pragma once

// ============================================================================
//  ASL/Internal/InternalBitsPerfKernels.h
//  内部位与哈希基础设施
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

namespace ASL::Internal
{
    /// <summary>内部位与哈希基础设施。</summary>
    class InternalBitsPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        InternalBitsPerfKernels() = delete;

        /// <summary>批量 64 位字置位统计（AVX2 半字节查表 + SWAR 兜底，对比逐位循环）。</summary>
        /// <param name="words">64 位字数组。</param>
        /// <param name="count">字个数。</param>
        /// <returns>置位总数。</returns>
        [[nodiscard]] static SizeType InternalBitsPerfKernelsPopCountWords(const UInt64* words, SizeType count) noexcept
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

        /// <summary>64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。</summary>
        /// <param name="data">输入字节序列。</param>
        /// <param name="length">字节个数。</param>
        /// <param name="seed">初始种子。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 InternalBitsPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
        {
            UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
            if (data != nullptr)
            {
                SizeType i = 0;
            #if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
                if (length >= 32)
                {
                    auto avx2Impl = [&]() ASL_AVX2_TARGET -> UInt64
                    {
                        __m256i lanes = _mm256_setzero_si256();
                        const __m256i cLow = _mm256_set1_epi64x(0xBF58476D1CE4E5B9ull & 0xFFFFFFFFull);
                        const __m256i cHigh = _mm256_set1_epi64x(0xBF58476D1CE4E5B9ull >> 32);
                        SizeType k = 0;
                        for (; k + 32 <= length; k += 32)
                        {
                            const __m256i block = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(data + k));
                            lanes = _mm256_xor_si256(lanes, block);
                            const __m256i p00 = _mm256_mul_epu32(lanes, cLow);
                            const __m256i p01 = _mm256_mul_epu32(lanes, cHigh);
                            const __m256i p10 = _mm256_mul_epu32(_mm256_srli_epi64(lanes, 32), cLow);
                            lanes = _mm256_add_epi64(p00, _mm256_slli_epi64(_mm256_add_epi64(p01, p10), 32));
                            lanes = _mm256_xor_si256(lanes, _mm256_srli_epi64(lanes, 31));
                        }
                        UInt64 laneValues[4];
                        _mm256_storeu_si256(reinterpret_cast<__m256i*>(laneValues), lanes);
                        UInt64 hh = h ^ laneValues[0] ^ laneValues[1] ^ laneValues[2] ^ laneValues[3];
                        for (; k + 8 <= length; k += 8)
                        {
                            UInt64 word;
                            std::memcpy(&word, data + k, 8);
                            hh ^= word;
                            hh *= 0xBF58476D1CE4E5B9ull;
                            hh ^= hh >> 31;
                        }
                        for (; k < length; ++k)
                        {
                            hh ^= static_cast<UInt64>(data[k]);
                            hh *= 0x94D049BB133111EBull;
                        }
                        hh ^= hh >> 33;
                        hh *= 0xFF51AFD7ED558CCDull;
                        hh ^= hh >> 33;
                        return hh;
                    };
            #if ASL_HAS_AVX2
                    return avx2Impl();
            #else
                    if (::ASL::Detail::RuntimeHasAvx2()) { return avx2Impl(); }
            #endif
                }
            #endif
                UInt64 lanes[4] = {0, 0, 0, 0};
                for (; i + 32 <= length; i += 32)
                {
                    for (int lane = 0; lane < 4; ++lane)
                    {
                        UInt64 word;
                        std::memcpy(&word, data + i + lane * 8, 8);
                        UInt64 value = lanes[lane] ^ word;
                        value *= 0xBF58476D1CE4E5B9ull;
                        value ^= value >> 31;
                        lanes[lane] = value;
                    }
                }
                h ^= lanes[0] ^ lanes[1] ^ lanes[2] ^ lanes[3];
                for (; i + 8 <= length; i += 8)
                {
                    UInt64 word;
                    std::memcpy(&word, data + i, 8);
                    h ^= word;
                    h *= 0xBF58476D1CE4E5B9ull;
                    h ^= h >> 31;
                }
                for (; i < length; ++i)
                {
                    h ^= static_cast<UInt64>(data[i]);
                    h *= 0x94D049BB133111EBull;
                }
            }
            h ^= h >> 33;
            h *= 0xFF51AFD7ED558CCDull;
            h ^= h >> 33;
            return h;
        }

        /// <summary>64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>尾部连续零位个数；输入 0 返回 64。</returns>
        [[nodiscard]] static int InternalBitsPerfKernelsTrailingZeros64(UInt64 value) noexcept
        {
            if (value == 0) { return 64; }
            static constexpr int table[64] = {
                0, 1, 48, 2, 57, 49, 28, 3, 61, 58, 50, 42, 38, 29, 17, 4,
                62, 55, 59, 36, 53, 51, 43, 22, 45, 39, 33, 30, 24, 18, 12, 5,
                63, 47, 56, 27, 60, 41, 37, 16, 54, 35, 52, 21, 44, 32, 23, 11,
                46, 26, 40, 15, 34, 20, 31, 10, 25, 14, 19, 9, 13, 8, 7, 6};
            return table[((value & (~value + 1ull)) * 0x03F79D71B4CB0A89ull) >> 58];
        }

    };
}
