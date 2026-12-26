#pragma once

// ============================================================================
//  ASL/CodeDom/CodeTextPerfKernels.h
//  代码文本扫描与标识符内核
//  硬件感知 / 算法优化内核：与同语义参考实现逐项对拍，避免 *Fast 命名。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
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

        /// <summary>单遍统计 ASCII 数字/大写/小写/空白数量（256 位分类表，对比多趟分支遍历）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="classes">4 项输出计数。</param>
        /// <returns>无。</returns>
        static void CodeTextPerfKernelsCountAsciiClasses(const UInt8* data, SizeType length, SizeType* classes) noexcept
        {
            if (classes == nullptr) { return; }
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
                for (; i + 64 <= length; i += 64)
                {
                    UInt64 dm64 = 0, um64 = 0, lm64 = 0, sm64 = 0;
                    for (int blk = 0; blk < 4; ++blk)
                    {
                        const __m128i b = _mm_loadu_si128(
                            reinterpret_cast<const __m128i*>(data + i + blk * 16));
                        const __m128i dm = _mm_and_si128(_mm_cmpgt_epi8(b, dLo), _mm_cmpgt_epi8(dHi, b));
                        const __m128i um = _mm_and_si128(_mm_cmpgt_epi8(b, uLo), _mm_cmpgt_epi8(uHi, b));
                        const __m128i lm = _mm_and_si128(_mm_cmpgt_epi8(b, lLo), _mm_cmpgt_epi8(lHi, b));
                        const __m128i sm = _mm_or_si128(
                            _mm_or_si128(_mm_cmpeq_epi8(b, sp), _mm_cmpeq_epi8(b, tab)),
                            _mm_or_si128(_mm_cmpeq_epi8(b, lf), _mm_cmpeq_epi8(b, cr)));
                        const int shift = blk * 16;
                        dm64 |= static_cast<UInt64>(static_cast<UInt32>(_mm_movemask_epi8(dm))) << shift;
                        um64 |= static_cast<UInt64>(static_cast<UInt32>(_mm_movemask_epi8(um))) << shift;
                        lm64 |= static_cast<UInt64>(static_cast<UInt32>(_mm_movemask_epi8(lm))) << shift;
                        sm64 |= static_cast<UInt64>(static_cast<UInt32>(_mm_movemask_epi8(sm))) << shift;
                    }
                    digits += static_cast<SizeType>(BitOperations::PopCount(dm64));
                    upper += static_cast<SizeType>(BitOperations::PopCount(um64));
                    lower += static_cast<SizeType>(BitOperations::PopCount(lm64));
                    spaces += static_cast<SizeType>(BitOperations::PopCount(sm64));
                }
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

        /// <summary>在字节流中定位首个属于候选集合的位置（4 字位图，无内循环）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="candidates">候选字节集合。</param>
        /// <param name="count">候选个数。</param>
        /// <returns>首个命中下标；未命中返回 length。</returns>
        [[nodiscard]] static SizeType CodeTextPerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
        {
            if (data == nullptr || length == 0 || candidates == nullptr || count == 0) { return length; }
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

        /// <summary>统计缓冲区中目标字节出现次数（8 字节 SWAR 零字节检测，无分支）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>目标字节出现次数。</returns>
        [[nodiscard]] static SizeType CodeTextPerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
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
