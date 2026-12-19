// ============================================================================
//  ASL/Collections/BitSetIterFast.h
//  位图置位/清零位检索快速路径：整字跳过 + 位运算定位 + 区间计数
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  逐位循环检查每个位是否置位在位图稀疏时会浪费大量比较；位图迭代器与
//  空闲槽查找需要快速找到下一个置位或清零位。本文件按 64 位字整块跳过
//  全零/全一字，再用尾零计数定位首个命中位，并支持向前回退、区间计数
//  与限量收集置位下标，尾字有效位之外一律屏蔽。
// ============================================================================
#ifndef ASL_COLLECTIONS_BITSETITERFAST_H
#define ASL_COLLECTIONS_BITSETITERFAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"

namespace ASL::Collections
{
    /// <summary>UInt64 位图的置位/清零位检索工具。</summary>
    class BitSetIterFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitSetIterFast() = delete;

        /// <summary>查找从 start 起第一个置位位。</summary>
        /// <param name="words">位图字数组。</param>
        /// <param name="bitCount">有效位数。</param>
        /// <param name="start">起始位下标。</param>
        /// <returns>首个置位下标；无命中返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType NextSet(const UInt64* words,
                                               SizeType bitCount,
                                               SizeType start = 0) noexcept
        {
            if (words == nullptr || start >= bitCount) { return InvalidIndex; }
            SizeType wordIndex = start / 64;
            const SizeType wordsCount = (bitCount + 63) / 64;
            UInt64 word = words[wordIndex] & (~0ull << (start % 64));
            for (;;)
            {
                const SizeType remaining = bitCount - wordIndex * 64;
                const UInt64 mask = remaining >= 64 ? ~0ull : ((1ull << remaining) - 1ull);
                word &= mask;
                if (word != 0)
                {
                    return wordIndex * 64 + static_cast<SizeType>(__builtin_ctzll(word));
                }
                ++wordIndex;
                if (wordIndex >= wordsCount) { return InvalidIndex; }
                word = words[wordIndex];
            }
        }

        /// <summary>查找从 start 起第一个清零位。</summary>
        /// <param name="words">位图字数组。</param>
        /// <param name="bitCount">有效位数。</param>
        /// <param name="start">起始位下标。</param>
        /// <returns>首个清零位下标；无命中返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType NextClear(const UInt64* words,
                                                 SizeType bitCount,
                                                 SizeType start = 0) noexcept
        {
            if (words == nullptr || start >= bitCount) { return InvalidIndex; }
            SizeType wordIndex = start / 64;
            const SizeType wordsCount = (bitCount + 63) / 64;
            UInt64 word = ~words[wordIndex] & (~0ull << (start % 64));
            for (;;)
            {
                const SizeType remaining = bitCount - wordIndex * 64;
                const UInt64 mask = remaining >= 64 ? ~0ull : ((1ull << remaining) - 1ull);
                word &= mask;
                if (word != 0)
                {
                    return wordIndex * 64 + static_cast<SizeType>(__builtin_ctzll(word));
                }
                ++wordIndex;
                if (wordIndex >= wordsCount) { return InvalidIndex; }
                word = ~words[wordIndex];
            }
        }

        /// <summary>查找不晚于 start 的最后一个置位位。</summary>
        /// <param name="words">位图字数组。</param>
        /// <param name="bitCount">有效位数。</param>
        /// <param name="start">搜索起点上界（含）；超出有效位时按末位处理。</param>
        /// <returns>最后一个置位下标；无命中返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType PrevSet(const UInt64* words,
                                               SizeType bitCount,
                                               SizeType start) noexcept
        {
            if (words == nullptr || bitCount == 0) { return InvalidIndex; }
            if (start >= bitCount) { start = bitCount - 1; }
            SizeType wordIndex = start / 64;
            const UInt64 lowMask = (~0ull >> (63 - (start % 64)));
            UInt64 word = words[wordIndex] & lowMask;
            for (;;)
            {
                if (word != 0)
                {
                    return wordIndex * 64 + static_cast<SizeType>(63 - __builtin_clzll(word));
                }
                if (wordIndex == 0) { return InvalidIndex; }
                --wordIndex;
                word = words[wordIndex];
            }
        }

        /// <summary>统计半开位区间 [bitBegin, bitEnd) 内的置位个数。</summary>
        /// <param name="words">位图字数组。</param>
        /// <param name="bitCount">有效位数。</param>
        /// <param name="bitBegin">区间起点（含）。</param>
        /// <param name="bitEnd">区间终点（不含），超出 bitCount 时截断。</param>
        /// <returns>区间内置位个数。</returns>
        [[nodiscard]] static SizeType CountRange(const UInt64* words,
                                                  SizeType bitCount,
                                                  SizeType bitBegin,
                                                  SizeType bitEnd) noexcept
        {
            if (words == nullptr || bitBegin >= bitCount || bitBegin >= bitEnd)
            {
                return 0;
            }
            if (bitEnd > bitCount) { bitEnd = bitCount; }
            SizeType count = 0;
            const SizeType firstWord = bitBegin / 64;
            const SizeType lastWord = (bitEnd - 1) / 64;
            for (SizeType w = firstWord; w <= lastWord; ++w)
            {
                const SizeType base = w * 64;
                const SizeType from = bitBegin > base ? bitBegin - base : 0;
                const SizeType to = (bitEnd - base < 64) ? bitEnd - base : 64;
                UInt64 mask = ~0ull << from;
                if (to < 64) { mask &= (1ull << to) - 1ull; }
                count += static_cast<SizeType>(__builtin_popcountll(words[w] & mask));
            }
            return count;
        }

        /// <summary>收集置位下标到列表中。</summary>
        /// <param name="words">位图字数组。</param>
        /// <param name="bitCount">有效位数。</param>
        /// <param name="output">输出列表（调用前清空）。</param>
        /// <param name="limit">最多收集个数；0 表示不限制。</param>
        /// <returns>实际收集个数。</returns>
        static SizeType CollectSet(const UInt64* words, SizeType bitCount,
                                   List<SizeType>& output, SizeType limit = 0)
        {
            output.Clear();
            if (words == nullptr || bitCount == 0) { return 0; }
            const SizeType wordsCount = (bitCount + 63) / 64;
            SizeType found = 0;
            for (SizeType w = 0; w < wordsCount; ++w)
            {
                UInt64 word = words[w];
                const SizeType remaining = bitCount - w * 64;
                if (remaining < 64) { word &= (1ull << remaining) - 1ull; }
                while (word != 0)
                {
                    const SizeType bit = static_cast<SizeType>(__builtin_ctzll(word));
                    output.PushBack(w * 64 + bit);
                    ++found;
                    if (limit != 0 && found >= limit) { return found; }
                    word &= word - 1ull;
                }
            }
            return found;
        }
    };
}  // namespace ASL::Collections

#endif  // ASL_COLLECTIONS_BITSETITERFAST_H
