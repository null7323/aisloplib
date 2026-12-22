// ASL/Collections/NextSetBitFast.h
// 字跳过式置位查找
#ifndef ASL_COLLECTIONS_NEXTSETBITFAST_H
#define ASL_COLLECTIONS_NEXTSETBITFAST_H
#include "../Core/Types.h"
namespace ASL::Collections
{
    /// <summary>位图中下一个置位/清零下标的定位。</summary>
    /// <remarks>
    /// 先整字判断再定位字内位，稀疏位图的遍历代价与置位数成正比，
    /// 而不是与位宽成正比。
    /// </remarks>
    class NextSetBitFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NextSetBitFast() = delete;
        /// <summary>查找从 start 起（含）的下一个置位下标。</summary>
        /// <param name="words">64 位字数组（小端位序）。</param>
        /// <param name="wordCount">字数。</param>
        /// <param name="start">起始位下标。</param>
        /// <returns>置位下标；没有则返回 wordCount*64。</returns>
        [[nodiscard]] static SizeType NextSet(const UInt64* words, SizeType wordCount,
                                              SizeType start) noexcept
        {
            if (words == nullptr) { return wordCount * 64; }
            const SizeType total = wordCount * 64;
            if (start >= total) { return total; }
            SizeType wordIndex = start / 64;
            UInt64 word = words[wordIndex] & (~static_cast<UInt64>(0) << (start % 64));
            while (true)
            {
                if (word != 0) { return wordIndex * 64 + TrailingZeros(word); }
                ++wordIndex;
                if (wordIndex >= wordCount) { return total; }
                word = words[wordIndex];
            }
        }
        /// <summary>统计区间 [begin, end) 内的置位数。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="wordCount">字数。</param>
        /// <param name="begin">起始位下标。</param>
        /// <param name="end">结束位下标（不含）。</param>
        /// <returns>区间内置位数。</returns>
        [[nodiscard]] static SizeType CountRange(const UInt64* words, SizeType wordCount,
                                                 SizeType begin, SizeType end) noexcept
        {
            if (words == nullptr) { return 0; }
            const SizeType total = wordCount * 64;
            if (begin >= end || begin >= total) { return 0; }
            if (end > total) { end = total; }
            SizeType count = 0;
            SizeType wordIndex = begin / 64;
            while (wordIndex * 64 < end)
            {
                const SizeType wordBegin = wordIndex * 64;
                UInt64 word = words[wordIndex];
                if (wordBegin < begin) { word &= ~static_cast<UInt64>(0) << (begin - wordBegin); }
                if (wordBegin + 64 > end)
                {
                    const SizeType keep = end - wordBegin;
                    word &= (static_cast<UInt64>(1) << keep) - 1;
                }
                count += PopCount(word);
                ++wordIndex;
            }
            return count;
        }
    private:
        /// <summary>尾随零计数（0 返回 64）。</summary>
        /// <param name="value">输入字。</param>
        /// <returns>尾随零个数。</returns>
        [[nodiscard]] static SizeType TrailingZeros(UInt64 value) noexcept
        {
            if (value == 0) { return 64; }
            SizeType count = 0;
            while ((value & 1ull) == 0)
            {
                value >>= 1;
                ++count;
            }
            return count;
        }
        /// <summary>SWAR 位计数。</summary>
        /// <param name="value">输入字。</param>
        /// <returns>置位个数。</returns>
        [[nodiscard]] static SizeType PopCount(UInt64 value) noexcept
        {
            value -= (value >> 1) & 0x5555555555555555ull;
            value = (value & 0x3333333333333333ull) + ((value >> 2) & 0x3333333333333333ull);
            value = (value + (value >> 4)) & 0x0F0F0F0F0F0F0F0Full;
            return static_cast<SizeType>((value * 0x0101010101010101ull) >> 56);
        }
    };
}
#endif  // ASL_COLLECTIONS_NEXTSETBITFAST_H
