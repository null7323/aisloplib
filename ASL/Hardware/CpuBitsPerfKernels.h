#pragma once

// ============================================================================
//  ASL/Hardware/CpuBitsPerfKernels.h
//  硬件位图与特性统计内核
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

namespace ASL::Hardware
{
    /// <summary>硬件位图与特性统计内核。</summary>
    class CpuBitsPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CpuBitsPerfKernels() = delete;

        /// <summary>批量 64 位字置位统计（AVX2 半字节查表 + SWAR 兜底，对比逐位循环）。</summary>
        /// <param name="words">64 位字数组。</param>
        /// <param name="count">字个数。</param>
        /// <returns>置位总数。</returns>
        [[nodiscard]] static SizeType CpuBitsPerfKernelsPopCountWords(const UInt64* words, SizeType count) noexcept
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

        /// <summary>64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>尾部连续零位个数；输入 0 返回 64。</returns>
        [[nodiscard]] static int CpuBitsPerfKernelsTrailingZeros64(UInt64 value) noexcept
        {
            if (value == 0) { return 64; }
            static constexpr int table[64] = {
                0, 1, 48, 2, 57, 49, 28, 3, 61, 58, 50, 42, 38, 29, 17, 4,
                62, 55, 59, 36, 53, 51, 43, 22, 45, 39, 33, 30, 24, 18, 12, 5,
                63, 47, 56, 27, 60, 41, 37, 16, 54, 35, 52, 21, 44, 32, 23, 11,
                46, 26, 40, 15, 34, 20, 31, 10, 25, 14, 19, 9, 13, 8, 7, 6};
            return table[((value & (~value + 1ull)) * 0x03F79D71B4CB0A89ull) >> 58];
        }

        /// <summary>在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="candidates">候选字节集合。</param>
        /// <param name="count">候选个数。</param>
        /// <returns>首个命中下标；未命中返回 length。</returns>
        [[nodiscard]] static SizeType CpuBitsPerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
        {
            if (data == nullptr || length == 0 || candidates == nullptr || count == 0) { return length; }
            #if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            if (count <= 8 && length >= 128)
            {
                auto avx2Impl = [&]() ASL_AVX2_TARGET -> SizeType
                {
                    alignas(16) UInt8 lowTable[16] = {};
                    alignas(16) UInt8 highTable[16] = {};
                    for (SizeType k = 0; k < count; ++k)
                    {
                        const UInt8 c = candidates[k];
                        const UInt8 bit = static_cast<UInt8>(1u << k);
                        lowTable[c & 15] |= bit;
                        highTable[c >> 4] |= bit;
                    }
                    const __m256i lowLut = _mm256_broadcastsi128_si256(
                        _mm_load_si128(reinterpret_cast<const __m128i*>(lowTable)));
                    const __m256i highLut = _mm256_broadcastsi128_si256(
                        _mm_load_si128(reinterpret_cast<const __m128i*>(highTable)));
                    const __m256i lowMask = _mm256_set1_epi8(0x0F);
                    const __m256i zero = _mm256_setzero_si256();
                    SizeType i = 0;
                    for (; i + 32 <= length; i += 32)
                    {
                        const __m256i block = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(data + i));
                        const __m256i low = _mm256_and_si256(block, lowMask);
                        const __m256i high = _mm256_and_si256(_mm256_srli_epi16(block, 4), lowMask);
                        const __m256i matched = _mm256_and_si256(
                            _mm256_shuffle_epi8(lowLut, low), _mm256_shuffle_epi8(highLut, high));
                        const UInt32 mask = ~static_cast<UInt32>(
                            _mm256_movemask_epi8(_mm256_cmpeq_epi8(matched, zero)));
                        if (mask != 0)
                        {
                            return i + static_cast<SizeType>(BitOperations::CountTrailingZeros(mask));
                        }
                    }
                    for (; i < length; ++i)
                    {
                        for (SizeType k = 0; k < count; ++k)
                        {
                            if (data[i] == candidates[k]) { return i; }
                        }
                    }
                    return length;
                };
            #if ASL_HAS_AVX2
                return avx2Impl();
            #else
                if (::ASL::Detail::RuntimeHasAvx2()) { return avx2Impl(); }
            #endif
            }
            #endif
            #if defined(__SSE2__) || defined(_M_X64)
            if (count <= 8)
            {
                const __m128i c0 = _mm_set1_epi8(static_cast<char>(candidates[0]));
                const __m128i c1 = _mm_set1_epi8(static_cast<char>(candidates[count > 1 ? 1 : 0]));
                const __m128i c2 = _mm_set1_epi8(static_cast<char>(candidates[count > 2 ? 2 : 0]));
                const __m128i c3 = _mm_set1_epi8(static_cast<char>(candidates[count > 3 ? 3 : 0]));
                const __m128i c4 = _mm_set1_epi8(static_cast<char>(candidates[count > 4 ? 4 : 0]));
                const __m128i c5 = _mm_set1_epi8(static_cast<char>(candidates[count > 5 ? 5 : 0]));
                const __m128i c6 = _mm_set1_epi8(static_cast<char>(candidates[count > 6 ? 6 : 0]));
                const __m128i c7 = _mm_set1_epi8(static_cast<char>(candidates[count > 7 ? 7 : 0]));
                SizeType i = 0;
                for (; i + 16 <= length; i += 16)
                {
                    const __m128i block = _mm_loadu_si128(reinterpret_cast<const __m128i*>(data + i));
                    __m128i match = _mm_or_si128(_mm_cmpeq_epi8(block, c0), _mm_cmpeq_epi8(block, c1));
                    match = _mm_or_si128(match, _mm_or_si128(_mm_cmpeq_epi8(block, c2), _mm_cmpeq_epi8(block, c3)));
                    match = _mm_or_si128(match, _mm_or_si128(_mm_cmpeq_epi8(block, c4), _mm_cmpeq_epi8(block, c5)));
                    match = _mm_or_si128(match, _mm_or_si128(_mm_cmpeq_epi8(block, c6), _mm_cmpeq_epi8(block, c7)));
                    const UInt32 mask = static_cast<UInt32>(_mm_movemask_epi8(match));
                    if (mask != 0)
                    {
                        return i + static_cast<SizeType>(BitOperations::CountTrailingZeros(mask));
                    }
                }
                for (; i < length; ++i)
                {
                    for (SizeType k = 0; k < count; ++k)
                    {
                        if (data[i] == candidates[k]) { return i; }
                    }
                }
                return length;
            }
            #endif
            UInt64 bits[4] = {};
            for (SizeType k = 0; k < count; ++k)
            {
                const UInt8 c = candidates[k];
                bits[c >> 6] |= 1ull << (c & 63);
            }
            for (SizeType i = 0; i < length; ++i)
            {
                const UInt8 c = data[i];
                if ((bits[c >> 6] >> (c & 63)) & 1ull) { return i; }
            }
            return length;
        }

    };
}
