#pragma once

// ============================================================================
//  ASL/CodeDom/CodeTextPerfKernels.h
//  代码文本扫描与标识符内核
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

namespace ASL::CodeDom
{
    /// <summary>代码文本扫描与标识符内核。</summary>
    class CodeTextPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CodeTextPerfKernels() = delete;

        /// <summary>单遍统计 ASCII 数字/大写/小写/空白数量（AVX2 32 字节比较，对比多趟分支遍历）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="classes">4 项输出计数。</param>
        /// <returns>无。</returns>
        static void CodeTextPerfKernelsCountAsciiClasses(const UInt8* data, SizeType length, SizeType* classes) noexcept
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

        /// <summary>在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="candidates">候选字节集合。</param>
        /// <param name="count">候选个数。</param>
        /// <returns>首个命中下标；未命中返回 length。</returns>
        [[nodiscard]] static SizeType CodeTextPerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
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

        /// <summary>统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>目标字节出现次数。</returns>
        [[nodiscard]] static SizeType CodeTextPerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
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
