#pragma once

// ============================================================================
//  ASL/Time/CalendarPerfKernels.h
//  日历数值解析与哈希内核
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

namespace ASL::Time
{
    /// <summary>日历数值解析与哈希内核。</summary>
    class CalendarPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CalendarPerfKernels() = delete;

        /// <summary>零分配无符号整数解析（指针扫描与溢出前置检查，对比 substr + stoul）。</summary>
        /// <param name="text">十进制数字视图。</param>
        /// <param name="length">字符个数。</param>
        /// <param name="out">解析结果输出。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool CalendarPerfKernelsParseUInt32(const char* text, SizeType length, UInt32& out) noexcept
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
        [[nodiscard]] static UInt64 CalendarPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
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

        /// <summary>7 次多项式求值（Estrin 树形分治，缩短关键路径，对比 Horner 链）。</summary>
        /// <param name="x">求值点。</param>
        /// <param name="c">8 项系数数组（从常数项起）。</param>
        /// <returns>多项式值。</returns>
        [[nodiscard]] static double CalendarPerfKernelsEvaluatePoly(double x, const double* c) noexcept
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
