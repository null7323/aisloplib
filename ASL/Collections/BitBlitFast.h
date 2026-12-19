// ============================================================================
//  ASL/Collections/BitBlitFast.h
//  原始 UInt64 位图批量运算：字对齐 And/Or/Xor/AndNot、区间填充与位统计
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  位图交集/并集、范围置位与首个置位查找在索引、布隆过滤与 roaring 位图里
//  都是高频操作。逐位 Get/Set 会把一次 64 位掩码访问放大成 64 次分支；
//  本文件直接按 UInt64 字批量处理，中段整字用掩码或 memset 一次完成，
//  仅首尾两个字做部分掩码，并保证尾字未使用位保持为 0。
// ============================================================================
#ifndef ASL_COLLECTIONS_BITBLITFAST_H
#define ASL_COLLECTIONS_BITBLITFAST_H

#include "../Core/Types.h"

#include <cstring>

namespace ASL::Collections
{
    /// <summary>字对齐批量位运算快速路径。</summary>
    class BitBlitFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitBlitFast() = delete;

        /// <summary>每个 UInt64 字的位数。</summary>
        static constexpr SizeType BitsPerWord = 64;

        /// <summary>计算覆盖 bitCount 位所需的 UInt64 字数。</summary>
        /// <param name="bitCount">位数。</param>
        /// <returns>字数；0 位返回 0。</returns>
        [[nodiscard]] static SizeType WordsFor(SizeType bitCount) noexcept
        {
            return (bitCount + BitsPerWord - 1) / BitsPerWord;
        }

        /// <summary>计算最后一个字中有效位的掩码。</summary>
        /// <param name="bitCount">位数。</param>
        /// <returns>尾字有效位掩码（位数为 64 的倍数时返回 ~0ull）。</returns>
        [[nodiscard]] static UInt64 TailMask(SizeType bitCount) noexcept
        {
            const SizeType remainder = bitCount % BitsPerWord;
            return remainder == 0 ? ~0ull : ((1ull << remainder) - 1ull);
        }

        /// <summary>原地按位与（dst &amp;= src）。</summary>
        /// <param name="dst">目标字数组。</param>
        /// <param name="src">源字数组。</param>
        /// <param name="bitCount">有效位数。</param>
        static void AndInto(UInt64* dst, const UInt64* src,
                            SizeType bitCount) noexcept
        {
            if (dst == nullptr || src == nullptr || bitCount == 0) { return; }
            const SizeType words = WordsFor(bitCount);
            for (SizeType i = 0; i < words; ++i) { dst[i] &= src[i]; }
            dst[words - 1] &= TailMask(bitCount);
        }

        /// <summary>原地按位或（dst |= src）。</summary>
        /// <param name="dst">目标字数组。</param>
        /// <param name="src">源字数组。</param>
        /// <param name="bitCount">有效位数。</param>
        static void OrInto(UInt64* dst, const UInt64* src,
                           SizeType bitCount) noexcept
        {
            if (dst == nullptr || src == nullptr || bitCount == 0) { return; }
            const SizeType words = WordsFor(bitCount);
            for (SizeType i = 0; i < words; ++i) { dst[i] |= src[i]; }
            dst[words - 1] &= TailMask(bitCount);
        }

        /// <summary>原地按位异或（dst ^= src）。</summary>
        /// <param name="dst">目标字数组。</param>
        /// <param name="src">源字数组。</param>
        /// <param name="bitCount">有效位数。</param>
        static void XorInto(UInt64* dst, const UInt64* src,
                            SizeType bitCount) noexcept
        {
            if (dst == nullptr || src == nullptr || bitCount == 0) { return; }
            const SizeType words = WordsFor(bitCount);
            for (SizeType i = 0; i < words; ++i) { dst[i] ^= src[i]; }
            dst[words - 1] &= TailMask(bitCount);
        }

        /// <summary>原地按位清除（dst &amp;= ~src）。</summary>
        /// <param name="dst">目标字数组。</param>
        /// <param name="src">源字数组。</param>
        /// <param name="bitCount">有效位数。</param>
        static void AndNotInto(UInt64* dst, const UInt64* src,
                               SizeType bitCount) noexcept
        {
            if (dst == nullptr || src == nullptr || bitCount == 0) { return; }
            const SizeType words = WordsFor(bitCount);
            for (SizeType i = 0; i < words; ++i) { dst[i] &= ~src[i]; }
            dst[words - 1] &= TailMask(bitCount);
        }

        /// <summary>把指定位区间统一置 1 或清 0（支持任意非对齐起点与长度）。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="bitCount">总有效位数。</param>
        /// <param name="start">区间起点（含）。</param>
        /// <param name="length">区间长度。</param>
        /// <param name="value">true 置位，false 清除。</param>
        static void SetRange(UInt64* words, SizeType bitCount,
                             SizeType start, SizeType length,
                             bool value) noexcept
        {
            if (words == nullptr || length == 0 || start >= bitCount) { return; }
            if (length > bitCount - start) { length = bitCount - start; }
            const SizeType end = start + length;
            const SizeType firstWord = start / BitsPerWord;
            const SizeType lastWord = (end - 1) / BitsPerWord;
            UInt64 firstMask = ~0ull << (start % BitsPerWord);
            UInt64 lastMask = (end % BitsPerWord == 0)
                                  ? ~0ull : ((1ull << (end % BitsPerWord)) - 1ull);
            if (firstWord == lastWord)
            {
                const UInt64 mask = firstMask & lastMask;
                if (value) { words[firstWord] |= mask; }
                else { words[firstWord] &= ~mask; }
                return;
            }
            if (value)
            {
                words[firstWord] |= firstMask;
                if (lastWord > firstWord + 1)
                {
                    std::memset(words + firstWord + 1, 0xFF,
                                (lastWord - firstWord - 1) * sizeof(UInt64));
                }
                words[lastWord] |= lastMask;
            }
            else
            {
                words[firstWord] &= ~firstMask;
                if (lastWord > firstWord + 1)
                {
                    std::memset(words + firstWord + 1, 0,
                                (lastWord - firstWord - 1) * sizeof(UInt64));
                }
                words[lastWord] &= ~lastMask;
            }
            words[WordsFor(bitCount) - 1] &= TailMask(bitCount);
        }

        /// <summary>统计有效位中置位（1）的个数。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="bitCount">有效位数。</param>
        /// <returns>置位总数；空位图返回 0。</returns>
        [[nodiscard]] static SizeType CountSetBits(const UInt64* words,
                                                   SizeType bitCount) noexcept
        {
            if (words == nullptr || bitCount == 0) { return 0; }
            const SizeType fullWords = bitCount / BitsPerWord;
            SizeType count = 0;
            for (SizeType i = 0; i < fullWords; ++i)
            {
                count += static_cast<SizeType>(PopCount(words[i]));
            }
            const SizeType tail = bitCount % BitsPerWord;
            if (tail != 0)
            {
                count += static_cast<SizeType>(PopCount(words[fullWords] & TailMask(bitCount)));
            }
            return count;
        }

        /// <summary>查找第一个置位位的下标。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="bitCount">有效位数。</param>
        /// <returns>首个置位下标；没有置位返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FindFirstSet(const UInt64* words,
                                                   SizeType bitCount) noexcept
        {
            if (words == nullptr || bitCount == 0) { return InvalidIndex; }
            const SizeType wordsCount = WordsFor(bitCount);
            for (SizeType i = 0; i < wordsCount; ++i)
            {
                const SizeType remaining = bitCount - i * BitsPerWord;
                const UInt64 mask = remaining >= BitsPerWord
                                        ? ~0ull : ((1ull << remaining) - 1ull);
                UInt64 word = words[i] & mask;
                if (word == 0) { continue; }
                return i * BitsPerWord + static_cast<SizeType>(CountTrailingZeros(word));
            }
            return InvalidIndex;
        }

    private:
        static int PopCount(UInt64 value) noexcept
        {
#if defined(__GNUC__) || defined(__clang__)
            return __builtin_popcountll(value);
#else
            value = value - ((value >> 1) & 0x5555555555555555ull);
            value = (value & 0x3333333333333333ull) + ((value >> 2) & 0x3333333333333333ull);
            value = (value + (value >> 4)) & 0x0F0F0F0F0F0F0F0Full;
            return static_cast<int>((value * 0x0101010101010101ull) >> 56);
#endif
        }

        static int CountTrailingZeros(UInt64 value) noexcept
        {
#if defined(__GNUC__) || defined(__clang__)
            return __builtin_ctzll(value);
#else
            int index = 0;
            while ((value & 1ull) == 0) { value >>= 1; ++index; }
            return index;
#endif
        }
    };
}  // namespace ASL::Collections

#endif  // ASL_COLLECTIONS_BITBLITFAST_H
