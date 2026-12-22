// ASL/Collections/RankIndexFast.h
// 位图秩/选择索引
#ifndef ASL_COLLECTIONS_RANKINDEXFAST_H
#define ASL_COLLECTIONS_RANKINDEXFAST_H
#include "../Core/Types.h"
namespace ASL::Collections
{
    /// <summary>位图的秩（rank）与选择（select）索引。</summary>
    /// <remarks>
    /// 每 64 字（4096 位）记一个累计数，rank 先取块累计再数块内字，
    /// 因此单次查询最多 64 次字级操作；select 用块累计做二分再线性定位。
    /// </remarks>
    class RankIndexFast final
    {
    public:
        /// <summary>每块的字节数（64 字 = 512 字节 = 4096 位）。</summary>
        static constexpr SizeType BlockWords = 64;
        /// <summary>静态类，禁止实例化。</summary>
        RankIndexFast() = delete;
        /// <summary>构建块累计数组。</summary>
        /// <param name="words">位图字数组。</param>
        /// <param name="wordCount">字数。</param>
        /// <param name="blocks">输出块累计（每块之前的置位总数）。</param>
        /// <param name="blockCapacity">块数组容量。</param>
        /// <returns>块数。</returns>
        static SizeType Build(const UInt64* words, SizeType wordCount, SizeType* blocks,
                              SizeType blockCapacity) noexcept
        {
            if (words == nullptr || blocks == nullptr || blockCapacity == 0) { return 0; }
            SizeType total = 0;
            SizeType block = 0;
            for (SizeType i = 0; i < wordCount; i += BlockWords)
            {
                if (block >= blockCapacity) { break; }
                blocks[block++] = total;
                const SizeType end = (i + BlockWords < wordCount) ? i + BlockWords : wordCount;
                for (SizeType w = i; w < end; ++w) { total += PopCount(words[w]); }
            }
            return block;
        }
        /// <summary>查询 [0, index) 内 1 的个数。</summary>
        /// <param name="words">位图。</param>
        /// <param name="wordCount">字数。</param>
        /// <param name="blocks">块累计。</param>
        /// <param name="blockCount">块数。</param>
        /// <param name="index">位下标。</param>
        /// <returns>秩；越界按边界截断。</returns>
        [[nodiscard]] static SizeType Rank(const UInt64* words, SizeType wordCount,
                                           const SizeType* blocks, SizeType blockCount,
                                           SizeType index) noexcept
        {
            if (words == nullptr || blocks == nullptr || wordCount == 0) { return 0; }
            const SizeType limit = wordCount * 64;
            if (index > limit) { index = limit; }
            const SizeType block = index / (BlockWords * 64);
            const SizeType useBlock = block < blockCount ? block : blockCount - 1;
            SizeType total = blocks[useBlock];
            SizeType begin = useBlock * BlockWords;
            if (begin > wordCount) { begin = wordCount; }
            const SizeType targetWord = index / 64;
            for (SizeType w = begin; w < targetWord && w < wordCount; ++w)
            {
                total += PopCount(words[w]);
            }
            const SizeType remainder = index % 64;
            if (remainder != 0 && targetWord < wordCount)
            {
                const UInt64 mask = (static_cast<UInt64>(1) << remainder) - 1ull;
                total += PopCount(words[targetWord] & mask);
            }
            return total;
        }
        /// <summary>定位第 k 个 1 的下标。</summary>
        /// <param name="words">位图。</param>
        /// <param name="wordCount">字数。</param>
        /// <param name="blocks">块累计。</param>
        /// <param name="blockCount">块数。</param>
        /// <param name="k">0 基序号。</param>
        /// <returns>位下标；不存在返回 wordCount*64。</returns>
        [[nodiscard]] static SizeType Select(const UInt64* words, SizeType wordCount,
                                             const SizeType* blocks, SizeType blockCount,
                                             SizeType k) noexcept
        {
            if (words == nullptr || blocks == nullptr || wordCount == 0) { return wordCount * 64; }
            SizeType block = 0;
            while (block + 1 < blockCount && blocks[block + 1] <= k) { ++block; }
            SizeType remaining = k - blocks[block];
            SizeType begin = block * BlockWords;
            const SizeType end = (begin + BlockWords < wordCount) ? begin + BlockWords : wordCount;
            for (SizeType w = begin; w < end; ++w)
            {
                const SizeType count = PopCount(words[w]);
                if (remaining >= count)
                {
                    remaining -= count;
                    continue;
                }
                SizeType bit = 0;
                while (bit < 64)
                {
                    if (((words[w] >> bit) & 1ull) != 0)
                    {
                        if (remaining == 0) { return w * 64 + bit; }
                        --remaining;
                    }
                    ++bit;
                }
            }
            return wordCount * 64;
        }
    private:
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
#endif  // ASL_COLLECTIONS_RANKINDEXFAST_H
