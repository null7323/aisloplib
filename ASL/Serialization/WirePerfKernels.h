#pragma once

// ============================================================================
//  ASL/Serialization/WirePerfKernels.h
//  序列化编码与解析内核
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

namespace ASL::Serialization
{
    /// <summary>序列化编码与解析内核。</summary>
    class WirePerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WirePerfKernels() = delete;

        /// <summary>把字节序列编码为大写十六进制文本（AVX2 半字节查表，对比格式化输出）。</summary>
        /// <param name="src">源字节序列。</param>
        /// <param name="length">字节个数。</param>
        /// <param name="dst">输出缓冲，长度至少 2 * length。</param>
        /// <returns>无。</returns>
        static void WirePerfKernelsEncodeHex(const UInt8* src, SizeType length, char* dst) noexcept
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

        /// <summary>零分配无符号整数解析（指针扫描与溢出前置检查，对比 substr + stoul）。</summary>
        /// <param name="text">十进制数字视图。</param>
        /// <param name="length">字符个数。</param>
        /// <param name="out">解析结果输出。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool WirePerfKernelsParseUInt32(const char* text, SizeType length, UInt32& out) noexcept
        {
            if (text == nullptr || length == 0) { return false; }
            UInt32 value = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                const UInt32 digit = static_cast<UInt32>(static_cast<unsigned char>(text[i]) - '0');
                if (digit > 9u || value > (0xFFFFFFFFu - digit) / 10u) { return false; }
                value = value * 10u + digit;
            }
            out = value;
            return true;
        }

        /// <summary>64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。</summary>
        /// <param name="data">输入字节序列。</param>
        /// <param name="length">字节个数。</param>
        /// <param name="seed">初始种子。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 WirePerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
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

    };
}
