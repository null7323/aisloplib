// ASL/Collections/BitsetCount.h
// 位图置位计数
#ifndef ASL_COLLECTIONS_BITSETCOUNT_H
#define ASL_COLLECTIONS_BITSETCOUNT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>位图置位计数工具。</summary>
    class BitsetCount final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitsetCount() = delete;
        /// <summary>统计位图中置位为 1 的位数。</summary>
        /// <param name="bits">位图字节数组。</param>
        /// <param name="bitCount">有效位数，超出部分忽略。</param>
        /// <returns>置位数量。</returns>
        [[nodiscard]] static SizeType Count(const UInt8* bits, SizeType bitCount)
        {
            SizeType total = 0;
            for (SizeType i = 0; i < bitCount; ++i)
            {
                if ((bits[i >> 3] & static_cast<UInt8>(1u << (i & 7u))) != 0) { ++total; }
            }
            return total;
        }

        public:
        /// <summary>统计字节流中目标字节的个数（SSE2 psadbw 并行累加，标量收尾）。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>命中字节数。</returns>
        [[nodiscard]] static SizeType SimdCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            SizeType total = 0, index = 0;
            #if ASL_HAS_SSE2
            const __m128i needle = _mm_set1_epi8(static_cast<char>(target));
            const __m128i zero = _mm_setzero_si128();
            __m128i accumulator = zero;
            for (; index + 16 <= length; index += 16)
            {
                const __m128i block = _mm_loadu_si128(reinterpret_cast<const __m128i*>(data + index));
                accumulator = _mm_add_epi64(accumulator, _mm_sad_epu8(_mm_cmpeq_epi8(block, needle), zero));
            }
            UInt64 lanes[2] = { 0, 0 };
            _mm_storeu_si128(reinterpret_cast<__m128i*>(lanes), accumulator);
            total += static_cast<SizeType>((lanes[0] + lanes[1]) / 255u);
            #endif
            for (; index < length; ++index) { if (data[index] == target) { ++total; } }
            return total;
        }

        /// <summary>查找目标字节首次出现位置（SSE2 movemask + 尾零计数）。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>首次下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType SimdIndexOfByte(const UInt8* data, SizeType length, UInt8 target) noexcept
        {
            if (data == nullptr || length == 0) { return InvalidIndex; }
            SizeType index = 0;
            #if ASL_HAS_SSE2
            const __m128i needle = _mm_set1_epi8(static_cast<char>(target));
            for (; index + 16 <= length; index += 16)
            {
                const __m128i block = _mm_loadu_si128(reinterpret_cast<const __m128i*>(data + index));
                const UInt32 mask = static_cast<UInt32>(_mm_movemask_epi8(_mm_cmpeq_epi8(block, needle)));
                if (mask != 0) { return index + static_cast<SizeType>(BitOperations::CountTrailingZeros(mask)); }
            }
            #endif
            for (; index < length; ++index) { if (data[index] == target) { return index; } }
            return InvalidIndex;
        }

        /// <summary>统计两个字节数组相同位置相等的个数（SSE2 并行比较）。</summary>
        /// <param name="first">左侧数组。</param>
        /// <param name="second">右侧数组。</param>
        /// <param name="length">字节数。</param>
        /// <returns>相等位置的个数。</returns>
        [[nodiscard]] static SizeType SimdCountEq(const UInt8* first, const UInt8* second, SizeType length) noexcept
        {
            if (first == nullptr || second == nullptr || length == 0) { return 0; }
            SizeType total = 0, index = 0;
            #if ASL_HAS_SSE2
            const __m128i zero = _mm_setzero_si128();
            __m128i accumulator = zero;
            for (; index + 16 <= length; index += 16)
            {
                const __m128i a = _mm_loadu_si128(reinterpret_cast<const __m128i*>(first + index));
                const __m128i b = _mm_loadu_si128(reinterpret_cast<const __m128i*>(second + index));
                accumulator = _mm_add_epi64(accumulator, _mm_sad_epu8(_mm_cmpeq_epi8(a, b), zero));
            }
            UInt64 lanes[2] = { 0, 0 };
            _mm_storeu_si128(reinterpret_cast<__m128i*>(lanes), accumulator);
            total += static_cast<SizeType>((lanes[0] + lanes[1]) / 255u);
            #endif
            for (; index < length; ++index) { if (first[index] == second[index]) { ++total; } }
            return total;
        }

        /// <summary>字节数组逐位相等判定（SSE2 块比较 + 标量收尾）。</summary>
        /// <param name="first">左侧数组。</param>
        /// <param name="second">右侧数组。</param>
        /// <param name="length">字节数。</param>
        /// <returns>全部相等返回 true。</returns>
        [[nodiscard]] static bool SimdEqual(const UInt8* first, const UInt8* second, SizeType length) noexcept
        {
            if (length == 0) { return true; }
            if (first == nullptr || second == nullptr) { return false; }
            SizeType index = 0;
            #if ASL_HAS_SSE2
            for (; index + 16 <= length; index += 16)
            {
                const __m128i a = _mm_loadu_si128(reinterpret_cast<const __m128i*>(first + index));
                const __m128i b = _mm_loadu_si128(reinterpret_cast<const __m128i*>(second + index));
                if (_mm_movemask_epi8(_mm_cmpeq_epi8(a, b)) != 0xFFFF) { return false; }
            }
            #endif
            for (; index < length; ++index) { if (first[index] != second[index]) { return false; } }
            return true;
        }

        /// <summary>按 8 字节字折叠异或（硬件友好的块状摘要，不用于密码学）。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <returns>折叠得到的 64 位摘要。</returns>
        [[nodiscard]] static UInt64 SimdXorFold(const UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            UInt64 result = 0, index = 0;
            for (; index + 8 <= length; index += 8)
            {
                UInt64 word = 0;
                for (SizeType k = 0; k < 8; ++k) { word |= static_cast<UInt64>(data[index + k]) << (k * 8); }
                result ^= word;
            }
            UInt64 tail = 0;
            for (SizeType k = index; k < length; ++k)
            {
                tail |= static_cast<UInt64>(data[k]) << ((k - index) * 8);
            }
            return result ^ tail;
        }

    };
}
#endif  // ASL_COLLECTIONS_BITSETCOUNT_H
