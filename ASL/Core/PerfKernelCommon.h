#pragma once

// ============================================================================
//  ASL/Core/PerfKernelCommon.h
//  PerfKernels 共享内核实现（每族只保留一份，供各模块薄包装转发调用）
//  --------------------------------------------------------------------------
//  历史：54 个模块的 *PerfKernels.h 各自内联了相同的 AVX2/算法实现；同一种
//  CountByte 被复制 21 份、Hash64 30 份。维护与编译期都很浪费，因此统一收拢到
//  本头。模块头只保留带 XML 文档的公开静态方法，调用这里的共享实现。
//  所有实现均带 SSE2/标量兜底，AVX2 路径按 ASL_HAS_AVX2 / 运行期检测分派。
// ============================================================================

#include "Types.h"
#include <cmath>
#include <cstring>
#if defined(__SSE2__) || defined(_M_X64)
#include <emmintrin.h>
#endif

namespace ASL::KernelDetail
{
    /// <summary>统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。</summary>
    /// <param name="data">输入字节缓冲区。</param>
    /// <param name="length">缓冲区长度。</param>
    /// <param name="target">目标字节。</param>
    /// <returns>目标字节出现次数。</returns>
    [[nodiscard]] inline SizeType CountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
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

    /// <summary>在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。</summary>
    /// <param name="data">输入字节缓冲区。</param>
    /// <param name="length">缓冲区长度。</param>
    /// <param name="candidates">候选字节集合。</param>
    /// <param name="count">候选个数。</param>
    /// <returns>首个命中下标；未命中返回 length。</returns>
    [[nodiscard]] inline SizeType FindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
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

    /// <summary>把字节序列编码为大写十六进制文本（AVX2 半字节查表，对比格式化输出）。</summary>
    /// <param name="src">源字节序列。</param>
    /// <param name="length">字节个数。</param>
    /// <param name="dst">输出缓冲，长度至少 2 * length。</param>
    /// <returns>无。</returns>
    inline void EncodeHex(const UInt8* src, SizeType length, char* dst) noexcept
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

    /// <summary>64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。</summary>
    /// <param name="data">输入字节序列。</param>
    /// <param name="length">字节个数。</param>
    /// <param name="seed">初始种子。</param>
    /// <returns>64 位哈希值。</returns>
    [[nodiscard]] inline UInt64 Hash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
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

    /// <summary>定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。</summary>
    /// <param name="src">输入数组。</param>
    /// <param name="length">数组长度。</param>
    /// <param name="window">窗口宽度。</param>
    /// <param name="dst">输出数组。</param>
    /// <returns>无。</returns>
    inline void SlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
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

    /// <summary>批量 64 位字置位统计（AVX2 半字节查表 + SWAR 兜底，对比逐位循环）。</summary>
    /// <param name="words">64 位字数组。</param>
    /// <param name="count">字个数。</param>
    /// <returns>置位总数。</returns>
    [[nodiscard]] inline SizeType PopCountWords(const UInt64* words, SizeType count) noexcept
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

    /// <summary>7 次多项式求值（Estrin 树形分治，缩短关键路径，对比 Horner 链）。</summary>
    /// <param name="x">求值点。</param>
    /// <param name="c">8 项系数数组（从常数项起）。</param>
    /// <returns>多项式值。</returns>
    [[nodiscard]] inline double EvaluatePoly(double x, const double* c) noexcept
    {
        if (c == nullptr) { return 0.0; }
        const double x2 = x * x;
        const double x4 = x2 * x2;
        const double low = (c[0] + c[1] * x) + x2 * (c[2] + c[3] * x);
        const double high = (c[4] + c[5] * x) + x2 * (c[6] + c[7] * x);
        return low + x4 * high;
    }

    /// <summary>零分配无符号整数解析（指针扫描与溢出前置检查，对比 substr + stoul）。</summary>
    /// <param name="text">十进制数字视图。</param>
    /// <param name="length">字符个数。</param>
    /// <param name="out">解析结果输出。</param>
    /// <returns>解析成功返回 true。</returns>
    [[nodiscard]] inline bool ParseUInt32(const char* text, SizeType length, UInt32& out) noexcept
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

    /// <summary>快速倒数平方根（指数折半初值 + 一次 Newton 迭代，相对误差约 1e-3）。</summary>
    /// <param name="x">正实数。</param>
    /// <returns>1 / sqrt(x) 的近似值；x 非正返回 0。</returns>
    [[nodiscard]] inline double ApproxInvSqrt(double x) noexcept
    {
        if (!(x > 0.0)) { return 0.0; }
        union { double asDouble; UInt64 asBits; } value;
        value.asDouble = x;
        value.asBits = 0x5FE6EB50C7B537A9ull - (value.asBits >> 1);
        const double y0 = value.asDouble;
        return y0 * (1.5 - 0.5 * x * y0 * y0);
    }

    /// <summary>就地前缀和（单次运行累加 O(n)，对比逐位置重算 O(n^2)）。</summary>
    /// <param name="src">输入数组。</param>
    /// <param name="length">数组长度。</param>
    /// <param name="dst">输出前缀和数组。</param>
    /// <returns>无。</returns>
    inline void PrefixSum(const double* src, SizeType length, double* dst) noexcept
    {
        if (src == nullptr || dst == nullptr || length == 0) { return; }
        double acc = 0.0;
        for (SizeType i = 0; i < length; ++i)
        {
            acc += src[i];
            dst[i] = acc;
        }
    }

    /// <summary>64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。</summary>
    /// <param name="value">输入 64 位字。</param>
    /// <returns>尾部连续零位个数；输入 0 返回 64。</returns>
    [[nodiscard]] inline int TrailingZeros64(UInt64 value) noexcept
    {
        if (value == 0) { return 64; }
        static constexpr int table[64] = {
            0, 1, 48, 2, 57, 49, 28, 3, 61, 58, 50, 42, 38, 29, 17, 4,
            62, 55, 59, 36, 53, 51, 43, 22, 45, 39, 33, 30, 24, 18, 12, 5,
            63, 47, 56, 27, 60, 41, 37, 16, 54, 35, 52, 21, 44, 32, 23, 11,
            46, 26, 40, 15, 34, 20, 31, 10, 25, 14, 19, 9, 13, 8, 7, 6};
        return table[((value & (~value + 1ull)) * 0x03F79D71B4CB0A89ull) >> 58];
    }

    /// <summary>4x4 分块矩阵乘加（寄存器累加 + AVX2 4 路，对比朴素三重循环）。</summary>
    /// <param name="a">左矩阵（row-major，维度 n×n）。</param>
    /// <param name="b">右矩阵（row-major，维度 n×n）。</param>
    /// <param name="out">结果矩阵（row-major，维度 n×n）。</param>
    /// <param name="n">矩阵阶数（4 的倍数）。</param>
    /// <returns>无。</returns>
    inline void BlockedMatMul4(const double* a, const double* b, double* out, SizeType n) noexcept
    {
        if (a == nullptr || b == nullptr || out == nullptr) { return; }
        #if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
        if (n >= 4)
        {
            auto avx2Impl = [&]() ASL_AVX2_TARGET
            {
                for (SizeType i = 0; i < n; i += 4)
                {
                    for (SizeType j = 0; j < n; j += 4)
                    {
                        __m256d c0 = _mm256_setzero_pd();
                        __m256d c1 = _mm256_setzero_pd();
                        __m256d c2 = _mm256_setzero_pd();
                        __m256d c3 = _mm256_setzero_pd();
                        const double* a0 = a + (i + 0) * n;
                        const double* a1 = a + (i + 1) * n;
                        const double* a2 = a + (i + 2) * n;
                        const double* a3 = a + (i + 3) * n;
                        const double* bRow = b + j;
                        for (SizeType k = 0; k < n; ++k)
                        {
                            const __m256d bv = _mm256_loadu_pd(bRow);
                            c0 = _mm256_add_pd(c0, _mm256_mul_pd(_mm256_set1_pd(a0[k]), bv));
                            c1 = _mm256_add_pd(c1, _mm256_mul_pd(_mm256_set1_pd(a1[k]), bv));
                            c2 = _mm256_add_pd(c2, _mm256_mul_pd(_mm256_set1_pd(a2[k]), bv));
                            c3 = _mm256_add_pd(c3, _mm256_mul_pd(_mm256_set1_pd(a3[k]), bv));
                            bRow += n;
                        }
                        _mm256_storeu_pd(out + (i + 0) * n + j, c0);
                        _mm256_storeu_pd(out + (i + 1) * n + j, c1);
                        _mm256_storeu_pd(out + (i + 2) * n + j, c2);
                        _mm256_storeu_pd(out + (i + 3) * n + j, c3);
                    }
                }
            };
        #if ASL_HAS_AVX2
            avx2Impl();
            return;
        #else
            if (::ASL::Detail::RuntimeHasAvx2()) { avx2Impl(); return; }
        #endif
        }
        #endif
        #if defined(__SSE2__) || defined(_M_X64)
        for (SizeType i = 0; i < n; i += 4)
        {
            for (SizeType j = 0; j < n; j += 4)
            {
                __m128d c00 = _mm_setzero_pd(), c01 = _mm_setzero_pd();
                __m128d c10 = _mm_setzero_pd(), c11 = _mm_setzero_pd();
                __m128d c20 = _mm_setzero_pd(), c21 = _mm_setzero_pd();
                __m128d c30 = _mm_setzero_pd(), c31 = _mm_setzero_pd();
                const double* a0 = a + (i + 0) * n;
                const double* a1 = a + (i + 1) * n;
                const double* a2 = a + (i + 2) * n;
                const double* a3 = a + (i + 3) * n;
                const double* bRow = b + j;
                for (SizeType k = 0; k < n; ++k)
                {
                    const __m128d b01 = _mm_loadu_pd(bRow);
                    const __m128d b23 = _mm_loadu_pd(bRow + 2);
                    const __m128d va0 = _mm_set1_pd(a0[k]);
                    c00 = _mm_add_pd(c00, _mm_mul_pd(va0, b01));
                    c01 = _mm_add_pd(c01, _mm_mul_pd(va0, b23));
                    const __m128d va1 = _mm_set1_pd(a1[k]);
                    c10 = _mm_add_pd(c10, _mm_mul_pd(va1, b01));
                    c11 = _mm_add_pd(c11, _mm_mul_pd(va1, b23));
                    const __m128d va2 = _mm_set1_pd(a2[k]);
                    c20 = _mm_add_pd(c20, _mm_mul_pd(va2, b01));
                    c21 = _mm_add_pd(c21, _mm_mul_pd(va2, b23));
                    const __m128d va3 = _mm_set1_pd(a3[k]);
                    c30 = _mm_add_pd(c30, _mm_mul_pd(va3, b01));
                    c31 = _mm_add_pd(c31, _mm_mul_pd(va3, b23));
                    bRow += n;
                }
                _mm_storeu_pd(out + (i + 0) * n + j, c00);
                _mm_storeu_pd(out + (i + 0) * n + j + 2, c01);
                _mm_storeu_pd(out + (i + 1) * n + j, c10);
                _mm_storeu_pd(out + (i + 1) * n + j + 2, c11);
                _mm_storeu_pd(out + (i + 2) * n + j, c20);
                _mm_storeu_pd(out + (i + 2) * n + j + 2, c21);
                _mm_storeu_pd(out + (i + 3) * n + j, c30);
                _mm_storeu_pd(out + (i + 3) * n + j + 2, c31);
            }
        }
        #else
        for (SizeType i = 0; i < n; i += 4)
        {
            for (SizeType j = 0; j < n; j += 4)
            {
                double c00 = 0, c01 = 0, c02 = 0, c03 = 0;
                double c10 = 0, c11 = 0, c12 = 0, c13 = 0;
                double c20 = 0, c21 = 0, c22 = 0, c23 = 0;
                double c30 = 0, c31 = 0, c32 = 0, c33 = 0;
                for (SizeType k = 0; k < n; ++k)
                {
                    const double a0 = a[(i + 0) * n + k], a1 = a[(i + 1) * n + k];
                    const double a2 = a[(i + 2) * n + k], a3 = a[(i + 3) * n + k];
                    const double b0 = b[k * n + j + 0], b1 = b[k * n + j + 1];
                    const double b2 = b[k * n + j + 2], b3 = b[k * n + j + 3];
                    c00 += a0 * b0; c01 += a0 * b1; c02 += a0 * b2; c03 += a0 * b3;
                    c10 += a1 * b0; c11 += a1 * b1; c12 += a1 * b2; c13 += a1 * b3;
                    c20 += a2 * b0; c21 += a2 * b1; c22 += a2 * b2; c23 += a2 * b3;
                    c30 += a3 * b0; c31 += a3 * b1; c32 += a3 * b2; c33 += a3 * b3;
                }
                out[(i + 0) * n + j + 0] = c00; out[(i + 0) * n + j + 1] = c01;
                out[(i + 0) * n + j + 2] = c02; out[(i + 0) * n + j + 3] = c03;
                out[(i + 1) * n + j + 0] = c10; out[(i + 1) * n + j + 1] = c11;
                out[(i + 1) * n + j + 2] = c12; out[(i + 1) * n + j + 3] = c13;
                out[(i + 2) * n + j + 0] = c20; out[(i + 2) * n + j + 1] = c21;
                out[(i + 2) * n + j + 2] = c22; out[(i + 2) * n + j + 3] = c23;
                out[(i + 3) * n + j + 0] = c30; out[(i + 3) * n + j + 1] = c31;
                out[(i + 3) * n + j + 2] = c32; out[(i + 3) * n + j + 3] = c33;
            }
        }
        #endif
    }

    /// <summary>单遍统计 ASCII 数字/大写/小写/空白数量（AVX2 32 字节比较，对比多趟分支遍历）。</summary>
    /// <param name="data">输入字节缓冲区。</param>
    /// <param name="length">缓冲区长度。</param>
    /// <param name="classes">4 项输出计数。</param>
    /// <returns>无。</returns>
    inline void CountAsciiClasses(const UInt8* data, SizeType length, SizeType* classes) noexcept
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
}

