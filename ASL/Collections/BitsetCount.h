// ASL/Collections/BitsetCount.h
// 位图置位计数
#ifndef ASL_COLLECTIONS_BITSETCOUNT_H
#define ASL_COLLECTIONS_BITSETCOUNT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{

#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
    namespace Detail
    {
        ASL_AVX2_TARGET
        /// <summary>AVX2 半字节查表统计字节缓冲区置位总数（32 字节块）。</summary>
        /// <param name="data">字节缓冲区首地址。</param>
        /// <param name="byteCount">整字节数。</param>
        /// <returns>置位总数。</returns>
        inline SizeType PopCountBytesAvx2(const UInt8* data, SizeType byteCount) noexcept
        {
            const __m256i lut = _mm256_setr_epi8(
                0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4,
                0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4);
            const __m256i lowMask = _mm256_set1_epi8(0x0F);
            const __m256i zero = _mm256_setzero_si256();
            __m256i accumulator = zero;
            SizeType index = 0;
            for (; index + 32 <= byteCount; index += 32)
            {
                const __m256i block = _mm256_loadu_si256(
                    reinterpret_cast<const __m256i*>(data + index));
                const __m256i low = _mm256_and_si256(block, lowMask);
                const __m256i high = _mm256_and_si256(_mm256_srli_epi16(block, 4), lowMask);
                const __m256i counts = _mm256_add_epi8(
                    _mm256_shuffle_epi8(lut, low), _mm256_shuffle_epi8(lut, high));
                accumulator = _mm256_add_epi64(accumulator, _mm256_sad_epu8(counts, zero));
            }
            UInt64 lanes[4] = { 0, 0, 0, 0 };
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(lanes), accumulator);
            SizeType total = static_cast<SizeType>(lanes[0] + lanes[1] + lanes[2] + lanes[3]);
            for (; index < byteCount; ++index)
            {
                UInt8 value = data[index];
                value = static_cast<UInt8>(value - ((value >> 1) & 0x55u));
                value = static_cast<UInt8>((value & 0x33u) + ((value >> 2) & 0x33u));
                total += static_cast<SizeType>((value + (value >> 4)) & 0x0Fu);
            }
            return total;
        }

        ASL_AVX2_TARGET
        /// <summary>AVX2 统计目标字节出现次数（32 字节比较 + 掩码位计数）。</summary>
        /// <param name="data">字节缓冲区首地址。</param>
        /// <param name="length">字节数。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>命中字节数。</returns>
        inline SizeType CountByteAvx2(const UInt8* data, SizeType length, UInt8 target) noexcept
        {
            const __m256i needle = _mm256_set1_epi8(static_cast<char>(target));
            SizeType total = 0;
            SizeType index = 0;
            for (; index + 32 <= length; index += 32)
            {
                const __m256i block = _mm256_loadu_si256(
                    reinterpret_cast<const __m256i*>(data + index));
                total += static_cast<SizeType>(BitOperations::PopCount(
                    static_cast<UInt32>(_mm256_movemask_epi8(_mm256_cmpeq_epi8(block, needle)))));
            }
            for (; index < length; ++index)
            {
                if (data[index] == target) { ++total; }
            }
            return total;
        }

        ASL_AVX2_TARGET
        /// <summary>AVX2 查找目标字节首次出现位置。</summary>
        /// <param name="data">字节缓冲区首地址。</param>
        /// <param name="length">字节数。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>下标；未找到返回 InvalidIndex。</returns>
        inline SizeType IndexOfByteAvx2(const UInt8* data, SizeType length, UInt8 target) noexcept
        {
            const __m256i needle = _mm256_set1_epi8(static_cast<char>(target));
            SizeType index = 0;
            for (; index + 32 <= length; index += 32)
            {
                const __m256i block = _mm256_loadu_si256(
                    reinterpret_cast<const __m256i*>(data + index));
                const UInt32 mask = static_cast<UInt32>(
                    _mm256_movemask_epi8(_mm256_cmpeq_epi8(block, needle)));
                if (mask != 0)
                {
                    return index + static_cast<SizeType>(BitOperations::CountTrailingZeros(mask));
                }
            }
            for (; index < length; ++index)
            {
                if (data[index] == target) { return index; }
            }
            return InvalidIndex;
        }

        ASL_AVX2_TARGET
        /// <summary>AVX2 统计两个字节缓冲区相同位置相等的个数。</summary>
        /// <param name="first">左侧数组。</param>
        /// <param name="second">右侧数组。</param>
        /// <param name="length">字节数。</param>
        /// <returns>相等位置个数。</returns>
        inline SizeType CountEqAvx2(const UInt8* first, const UInt8* second, SizeType length) noexcept
        {
            SizeType total = 0;
            SizeType index = 0;
            for (; index + 32 <= length; index += 32)
            {
                const __m256i a = _mm256_loadu_si256(
                    reinterpret_cast<const __m256i*>(first + index));
                const __m256i b = _mm256_loadu_si256(
                    reinterpret_cast<const __m256i*>(second + index));
                total += static_cast<SizeType>(BitOperations::PopCount(
                    static_cast<UInt32>(_mm256_movemask_epi8(_mm256_cmpeq_epi8(a, b)))));
            }
            for (; index < length; ++index)
            {
                if (first[index] == second[index]) { ++total; }
            }
            return total;
        }

        ASL_AVX2_TARGET
        /// <summary>AVX2 判断两个字节缓冲区是否逐字节相等。</summary>
        /// <param name="first">左侧数组。</param>
        /// <param name="second">右侧数组。</param>
        /// <param name="length">字节数。</param>
        /// <returns>全部相等返回 true。</returns>
        inline bool EqualAvx2(const UInt8* first, const UInt8* second, SizeType length) noexcept
        {
            SizeType index = 0;
            for (; index + 32 <= length; index += 32)
            {
                const __m256i a = _mm256_loadu_si256(
                    reinterpret_cast<const __m256i*>(first + index));
                const __m256i b = _mm256_loadu_si256(
                    reinterpret_cast<const __m256i*>(second + index));
                if (static_cast<UInt32>(_mm256_movemask_epi8(_mm256_cmpeq_epi8(a, b))) != 0xFFFFFFFFu)
                {
                    return false;
                }
            }
            for (; index < length; ++index)
            {
                if (first[index] != second[index]) { return false; }
            }
            return true;
        }

        ASL_AVX2_TARGET
        /// <summary>AVX2 32 字节块异或折叠摘要。</summary>
        /// <param name="data">输入字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <returns>折叠得到的 64 位摘要。</returns>
        inline UInt64 XorFoldAvx2(const UInt8* data, SizeType length) noexcept
        {
            __m256i accumulator = _mm256_setzero_si256();
            SizeType index = 0;
            for (; index + 32 <= length; index += 32)
            {
                const __m256i block = _mm256_loadu_si256(
                    reinterpret_cast<const __m256i*>(data + index));
                accumulator = _mm256_xor_si256(accumulator, block);
            }
            UInt64 lanes[4] = { 0, 0, 0, 0 };
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(lanes), accumulator);
            UInt64 result = lanes[0] ^ lanes[1] ^ lanes[2] ^ lanes[3];
            UInt64 tail = 0;
            for (SizeType k = index; k < length; ++k)
            {
                tail |= static_cast<UInt64>(data[k]) << ((k - index) * 8);
            }
            return result ^ tail;
        }
    }  // namespace Detail
#endif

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
            if (bits == nullptr || bitCount == 0) { return 0; }
            const SizeType fullBytes = bitCount >> 3;
            SizeType total = 0;
            if (fullBytes != 0)
            {
                bool countedByAvx2 = false;
#if ASL_HAS_AVX2
                total = Detail::PopCountBytesAvx2(bits, fullBytes);
                countedByAvx2 = true;
#elif ASL_HAS_RUNTIME_AVX2
                if (fullBytes >= 32 && ::ASL::Detail::RuntimeHasAvx2())
                {
                    total = Detail::PopCountBytesAvx2(bits, fullBytes);
                    countedByAvx2 = true;
                }
#endif
                if (!countedByAvx2)
                {
                    for (SizeType byteIndex = 0; byteIndex < fullBytes; ++byteIndex)
                    {
                        UInt8 value = bits[byteIndex];
                        value = static_cast<UInt8>(value - ((value >> 1) & 0x55u));
                        value = static_cast<UInt8>((value & 0x33u) + ((value >> 2) & 0x33u));
                        total += static_cast<SizeType>((value + (value >> 4)) & 0x0Fu);
                    }
                }
            }
            const SizeType remainingBits = bitCount & 7u;
            if (remainingBits != 0)
            {
                const UInt8 mask = static_cast<UInt8>((1u << remainingBits) - 1u);
                UInt8 value = static_cast<UInt8>(bits[fullBytes] & mask);
                value = static_cast<UInt8>(value - ((value >> 1) & 0x55u));
                value = static_cast<UInt8>((value & 0x33u) + ((value >> 2) & 0x33u));
                total += static_cast<SizeType>((value + (value >> 4)) & 0x0Fu);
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
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
#if ASL_HAS_AVX2
            return Detail::CountByteAvx2(data, length, target);
#else
            if (length >= 32 && ::ASL::Detail::RuntimeHasAvx2())
            {
                return Detail::CountByteAvx2(data, length, target);
            }
#endif
#endif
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
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
#if ASL_HAS_AVX2
            return Detail::IndexOfByteAvx2(data, length, target);
#else
            if (length >= 32 && ::ASL::Detail::RuntimeHasAvx2())
            {
                return Detail::IndexOfByteAvx2(data, length, target);
            }
#endif
#endif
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
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
#if ASL_HAS_AVX2
            return Detail::CountEqAvx2(first, second, length);
#else
            if (length >= 32 && ::ASL::Detail::RuntimeHasAvx2())
            {
                return Detail::CountEqAvx2(first, second, length);
            }
#endif
#endif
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
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
#if ASL_HAS_AVX2
            return Detail::EqualAvx2(first, second, length);
#else
            if (length >= 32 && ::ASL::Detail::RuntimeHasAvx2())
            {
                return Detail::EqualAvx2(first, second, length);
            }
#endif
#endif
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
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
#if ASL_HAS_AVX2
            return Detail::XorFoldAvx2(data, length);
#else
            if (length >= 32 && ::ASL::Detail::RuntimeHasAvx2())
            {
                return Detail::XorFoldAvx2(data, length);
            }
#endif
#endif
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
