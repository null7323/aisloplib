#pragma once

// ============================================================================
//  ASL/Security/AclScanPerfKernels.h
//  策略文本扫描与哈希内核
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

namespace ASL::Security
{
    /// <summary>策略文本扫描与哈希内核。</summary>
    class AclScanPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AclScanPerfKernels() = delete;

        /// <summary>在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="candidates">候选字节集合。</param>
        /// <param name="count">候选个数。</param>
        /// <returns>首个命中下标；未命中返回 length。</returns>
        [[nodiscard]] static SizeType AclScanPerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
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

        /// <summary>64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。</summary>
        /// <param name="data">输入字节序列。</param>
        /// <param name="length">字节个数。</param>
        /// <param name="seed">初始种子。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 AclScanPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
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

        /// <summary>单遍统计 ASCII 数字/大写/小写/空白数量（AVX2 32 字节比较，对比多趟分支遍历）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="classes">4 项输出计数。</param>
        /// <returns>无。</returns>
        static void AclScanPerfKernelsCountAsciiClasses(const UInt8* data, SizeType length, SizeType* classes) noexcept
        {
            if (classes == nullptr) { return; }
            #if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            if (data != nullptr && length >= 32)
            {
                auto avx2Impl = [&]() ASL_AVX2_TARGET
                {
                    SizeType digits = 0, upper = 0, lower = 0, spaces = 0;
                    const __m256i dLo = _mm256_set1_epi8(static_cast<char>('0' - 1));
                    const __m256i dHi = _mm256_set1_epi8(static_cast<char>('9' + 1));
                    const __m256i uLo = _mm256_set1_epi8(static_cast<char>('A' - 1));
                    const __m256i uHi = _mm256_set1_epi8(static_cast<char>('Z' + 1));
                    const __m256i lLo = _mm256_set1_epi8(static_cast<char>('a' - 1));
                    const __m256i lHi = _mm256_set1_epi8(static_cast<char>('z' + 1));
                    const __m256i sp = _mm256_set1_epi8(32);
                    const __m256i tab = _mm256_set1_epi8(9);
                    const __m256i lf = _mm256_set1_epi8(10);
                    const __m256i cr = _mm256_set1_epi8(13);
                    SizeType i = 0;
                    for (; i + 32 <= length; i += 32)
                    {
                        const __m256i b = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(data + i));
                        const __m256i dm = _mm256_and_si256(_mm256_cmpgt_epi8(b, dLo), _mm256_cmpgt_epi8(dHi, b));
                        const __m256i um = _mm256_and_si256(_mm256_cmpgt_epi8(b, uLo), _mm256_cmpgt_epi8(uHi, b));
                        const __m256i lm = _mm256_and_si256(_mm256_cmpgt_epi8(b, lLo), _mm256_cmpgt_epi8(lHi, b));
                        const __m256i sm = _mm256_or_si256(
                            _mm256_or_si256(_mm256_cmpeq_epi8(b, sp), _mm256_cmpeq_epi8(b, tab)),
                            _mm256_or_si256(_mm256_cmpeq_epi8(b, lf), _mm256_cmpeq_epi8(b, cr)));
                        digits += static_cast<SizeType>(BitOperations::PopCount(
                            static_cast<UInt32>(_mm256_movemask_epi8(dm))));
                        upper += static_cast<SizeType>(BitOperations::PopCount(
                            static_cast<UInt32>(_mm256_movemask_epi8(um))));
                        lower += static_cast<SizeType>(BitOperations::PopCount(
                            static_cast<UInt32>(_mm256_movemask_epi8(lm))));
                        spaces += static_cast<SizeType>(BitOperations::PopCount(
                            static_cast<UInt32>(_mm256_movemask_epi8(sm))));
                    }
                    for (; i < length; ++i)
                    {
                        const UInt8 c = data[i];
                        digits += (c >= '0' && c <= '9') ? 1u : 0u;
                        upper += (c >= 'A' && c <= 'Z') ? 1u : 0u;
                        lower += (c >= 'a' && c <= 'z') ? 1u : 0u;
                        spaces += (c == 32 || c == 9 || c == 10 || c == 13) ? 1u : 0u;
                    }
                    classes[0] = digits; classes[1] = upper; classes[2] = lower; classes[3] = spaces;
                };
            #if ASL_HAS_AVX2
                avx2Impl();
                return;
            #else
                if (::ASL::Detail::RuntimeHasAvx2()) { avx2Impl(); return; }
            #endif
            }
            #endif
            SizeType digits = 0, upper = 0, lower = 0, spaces = 0;
            if (data != nullptr)
            {
                SizeType i = 0;
            #if defined(__SSE2__) || defined(_M_X64)
                const __m128i dLo = _mm_set1_epi8(static_cast<char>('0' - 1));
                const __m128i dHi = _mm_set1_epi8(static_cast<char>('9' + 1));
                const __m128i uLo = _mm_set1_epi8(static_cast<char>('A' - 1));
                const __m128i uHi = _mm_set1_epi8(static_cast<char>('Z' + 1));
                const __m128i lLo = _mm_set1_epi8(static_cast<char>('a' - 1));
                const __m128i lHi = _mm_set1_epi8(static_cast<char>('z' + 1));
                const __m128i sp = _mm_set1_epi8(32);
                const __m128i tab = _mm_set1_epi8(9);
                const __m128i lf = _mm_set1_epi8(10);
                const __m128i cr = _mm_set1_epi8(13);
                for (; i + 16 <= length; i += 16)
                {
                    const __m128i b = _mm_loadu_si128(reinterpret_cast<const __m128i*>(data + i));
                    const __m128i dm = _mm_and_si128(_mm_cmpgt_epi8(b, dLo), _mm_cmpgt_epi8(dHi, b));
                    const __m128i um = _mm_and_si128(_mm_cmpgt_epi8(b, uLo), _mm_cmpgt_epi8(uHi, b));
                    const __m128i lm = _mm_and_si128(_mm_cmpgt_epi8(b, lLo), _mm_cmpgt_epi8(lHi, b));
                    const __m128i sm = _mm_or_si128(
                        _mm_or_si128(_mm_cmpeq_epi8(b, sp), _mm_cmpeq_epi8(b, tab)),
                        _mm_or_si128(_mm_cmpeq_epi8(b, lf), _mm_cmpeq_epi8(b, cr)));
                    digits += static_cast<SizeType>(BitOperations::PopCount(
                        static_cast<UInt32>(_mm_movemask_epi8(dm))));
                    upper += static_cast<SizeType>(BitOperations::PopCount(
                        static_cast<UInt32>(_mm_movemask_epi8(um))));
                    lower += static_cast<SizeType>(BitOperations::PopCount(
                        static_cast<UInt32>(_mm_movemask_epi8(lm))));
                    spaces += static_cast<SizeType>(BitOperations::PopCount(
                        static_cast<UInt32>(_mm_movemask_epi8(sm))));
                }
            #endif
                for (; i < length; ++i)
                {
                    const UInt8 c = data[i];
                    digits += (c >= '0' && c <= '9') ? 1u : 0u;
                    upper += (c >= 'A' && c <= 'Z') ? 1u : 0u;
                    lower += (c >= 'a' && c <= 'z') ? 1u : 0u;
                    spaces += (c == 32 || c == 9 || c == 10 || c == 13) ? 1u : 0u;
                }
            }
            classes[0] = digits; classes[1] = upper; classes[2] = lower; classes[3] = spaces;
        }

    };
}
