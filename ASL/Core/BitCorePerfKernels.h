#pragma once

// ============================================================================
//  ASL/Core/BitCorePerfKernels.h
//  位运算与整数核心内核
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

namespace ASL::Core
{
    /// <summary>位运算与整数核心内核。</summary>
    class BitCorePerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitCorePerfKernels() = delete;

        /// <summary>64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>尾部连续零位个数；输入 0 返回 64。</returns>
        [[nodiscard]] static int BitCorePerfKernelsTrailingZeros64(UInt64 value) noexcept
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
        [[nodiscard]] static SizeType BitCorePerfKernelsPopCountWords(const UInt64* words, SizeType count) noexcept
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

        /// <summary>统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>目标字节出现次数。</returns>
        [[nodiscard]] static SizeType BitCorePerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            #if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            {
                auto avx2Impl = [&]() ASL_AVX2_TARGET -> SizeType
                {
                    const __m256i needle = _mm256_set1_epi8(static_cast<char>(target));
                    SizeType count = 0;
                    SizeType index = 0;
                    for (; index + 64 <= length; index += 64)
                    {
                        const __m256i b0 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(data + index));
                        const __m256i b1 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(data + index + 32));
                        const UInt32 m0 = static_cast<UInt32>(_mm256_movemask_epi8(_mm256_cmpeq_epi8(b0, needle)));
                        const UInt32 m1 = static_cast<UInt32>(_mm256_movemask_epi8(_mm256_cmpeq_epi8(b1, needle)));
                        count += static_cast<SizeType>(BitOperations::PopCount(m0) + BitOperations::PopCount(m1));
                    }
                    for (; index + 32 <= length; index += 32)
                    {
                        const __m256i block = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(data + index));
                        count += static_cast<SizeType>(BitOperations::PopCount(
                            static_cast<UInt32>(_mm256_movemask_epi8(_mm256_cmpeq_epi8(block, needle)))));
                    }
                    for (; index < length; ++index) { count += data[index] == target ? 1u : 0u; }
                    return count;
                };
            #if ASL_HAS_AVX2
                return avx2Impl();
            #else
                if (length >= 32 && ::ASL::Detail::RuntimeHasAvx2()) { return avx2Impl(); }
            #endif
            }
            #endif
            const UInt64 broadcast = 0x0101010101010101ull * static_cast<UInt64>(target);
            const UInt64 sevens = 0x7F7F7F7F7F7F7F7Full;
            const UInt64 high = 0x8080808080808080ull;
            SizeType count = 0;
            SizeType i = 0;
            for (; i + 8 <= length; i += 8)
            {
                UInt64 word;
                std::memcpy(&word, data + i, 8);
                const UInt64 x = word ^ broadcast;
                const UInt64 zero = ~(((x & sevens) + sevens) | x) & high;
                const UInt64 ones = (zero >> 7) & 0x0101010101010101ull;
                count += static_cast<SizeType>((ones * 0x0101010101010101ull) >> 56);
            }
            for (; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
            return count;
        }

    };
}
