#pragma once

// ============================================================================
//  ASL/Cryptography/DigestPerfKernels.h
//  摘要混合与编码内核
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

namespace ASL::Cryptography
{
    /// <summary>摘要混合与编码内核。</summary>
    class DigestPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DigestPerfKernels() = delete;

        /// <summary>64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。</summary>
        /// <param name="data">输入字节序列。</param>
        /// <param name="length">字节个数。</param>
        /// <param name="seed">初始种子。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 DigestPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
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

        /// <summary>把字节序列编码为大写十六进制文本（AVX2 半字节查表，对比格式化输出）。</summary>
        /// <param name="src">源字节序列。</param>
        /// <param name="length">字节个数。</param>
        /// <param name="dst">输出缓冲，长度至少 2 * length。</param>
        /// <returns>无。</returns>
        static void DigestPerfKernelsEncodeHex(const UInt8* src, SizeType length, char* dst) noexcept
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

        /// <summary>统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>目标字节出现次数。</returns>
        [[nodiscard]] static SizeType DigestPerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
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
