// ASL/Collections/BitCountWordsFast.h
// 字级批量位计数
#ifndef ASL_COLLECTIONS_BITCOUNTWORDSFAST_H
#define ASL_COLLECTIONS_BITCOUNTWORDSFAST_H
#include "../Core/Types.h"
namespace ASL::Collections
{
    /// <summary>字级批量位计数与前缀叠加。</summary>
    /// <remarks>
    /// 逐字 popcount 后累加；另提供"按累计和写出"的变体，
    /// 让基数树/位图索引一次遍历就能得到每个字的累计置位数。
    /// </remarks>
    class BitCountWordsFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitCountWordsFast() = delete;
        /// <summary>统计 64 位字数组中 1 的个数。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="count">字数。</param>
        /// <returns>置位总数。</returns>
        [[nodiscard]] static UInt64 Count(const UInt64* words, SizeType count) noexcept
        {
            if (words == nullptr) { return 0; }
            UInt64 total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                total += PopCount(words[i]);
            }
            return total;
        }
        /// <summary>统计前 prefixWords 个字的置位数。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="count">字数。</param>
        /// <param name="prefixWords">前缀字数。</param>
        /// <returns>前缀内的置位数。</returns>
        [[nodiscard]] static UInt64 CountPrefix(const UInt64* words, SizeType count,
                                                SizeType prefixWords) noexcept
        {
            if (words == nullptr) { return 0; }
            if (prefixWords > count) { prefixWords = count; }
            return Count(words, prefixWords);
        }
        /// <summary>写出每个字之后的累计置位数。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="count">字数。</param>
        /// <param name="prefixSums">输出数组，长度不小于 count。</param>
        /// <returns>总置位数。</returns>
        static UInt64 PrefixSums(const UInt64* words, SizeType count, UInt64* prefixSums) noexcept
        {
            if (words == nullptr || prefixSums == nullptr) { return 0; }
            UInt64 total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                total += PopCount(words[i]);
                prefixSums[i] = total;
            }
            return total;
        }
        /// <summary>按累计置位数定位第 index 个 1 所在的字。</summary>
        /// <param name="prefixSums">累计置位数数组。</param>
        /// <param name="count">字数。</param>
        /// <param name="index">0 基序号。</param>
        /// <returns>字下标；越界返回 count。</returns>
        [[nodiscard]] static SizeType LocateWord(const UInt64* prefixSums, SizeType count,
                                                 UInt64 index) noexcept
        {
            if (prefixSums == nullptr) { return count; }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (prefixSums[middle] <= index) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
        }
    private:
        /// <summary>SWAR 位计数。</summary>
        /// <param name="value">输入字。</param>
        /// <returns>置位个数。</returns>
        [[nodiscard]] static UInt32 PopCount(UInt64 value) noexcept
        {
            value -= (value >> 1) & 0x5555555555555555ull;
            value = (value & 0x3333333333333333ull) + ((value >> 2) & 0x3333333333333333ull);
            value = (value + (value >> 4)) & 0x0F0F0F0F0F0F0F0Full;
            return static_cast<UInt32>((value * 0x0101010101010101ull) >> 56);
        }
    };
}
#endif  // ASL_COLLECTIONS_BITCOUNTWORDSFAST_H
