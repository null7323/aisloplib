// ============================================================================
//  ASL/Collections/BitSetScanFast.h
//  位向量区间置位/清零/计数与下一个置位查找：整字掩码 + 逐字扫描
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  空闲块位图、去重集合与权限位域经常需要批量设置/清除连续区间、统计
//  区间内 1 的个数，以及从某位置起找下一个可用位。逐位循环在长区间上
//  开销线性增长；本文件对区间内整字直接写入全 1/全 0 掩码，边界字用
//  起止位掩码合并，查找时先屏蔽起始字再逐字跳过全零字。
// ============================================================================
#ifndef ASL_COLLECTIONS_BITSETSCANFAST_H
#define ASL_COLLECTIONS_BITSETSCANFAST_H

#include "../Core/Types.h"

namespace ASL::Collections
{
    /// <summary>位向量区间操作与置位位扫描工具。</summary>
    class BitSetScanFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitSetScanFast() = delete;

        /// <summary>计算容纳指定位数需要的 UInt64 字个数。</summary>
        /// <param name="bitCount">逻辑位数。</param>
        /// <returns>字个数；0 位返回 0。</returns>
        [[nodiscard]] static SizeType WordCount(SizeType bitCount) noexcept
        {
            return (bitCount + 63) / 64;
        }

        /// <summary>把区间内所有位置为 1（超出逻辑位数的尾部保持为 0）。</summary>
        /// <param name="words">位数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <param name="begin">起始位下标。</param>
        /// <param name="count">区间位数。</param>
        /// <returns>实际置位的位数；空指针或空区间返回 0。</returns>
        [[nodiscard]] static SizeType SetRange(UInt64* words, SizeType bitCount,
                                                SizeType begin, SizeType count) noexcept
        {
            if (words == nullptr || begin >= bitCount || count == 0) { return 0; }
            if (count > bitCount - begin) { count = bitCount - begin; }
            const SizeType end = begin + count;
            const SizeType first = begin / 64;
            const SizeType last = (end - 1) / 64;
            const UInt64 firstMask = ~0ull << (begin % 64);
            const UInt64 lastMask = ((end % 64) == 0)
                                  ? ~0ull : ((1ull << (end % 64)) - 1ull);
            if (first == last)
            {
                words[first] |= firstMask & lastMask;
            }
            else
            {
                words[first] |= firstMask;
                for (SizeType w = first + 1; w < last; ++w) { words[w] = ~0ull; }
                words[last] |= lastMask;
            }
            return count;
        }

        /// <summary>把区间内所有位清零。</summary>
        /// <param name="words">位数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <param name="begin">起始位下标。</param>
        /// <param name="count">区间位数。</param>
        /// <returns>实际清除的位数；空指针或空区间返回 0。</returns>
        [[nodiscard]] static SizeType ClearRange(UInt64* words, SizeType bitCount,
                                                  SizeType begin, SizeType count) noexcept
        {
            if (words == nullptr || begin >= bitCount || count == 0) { return 0; }
            if (count > bitCount - begin) { count = bitCount - begin; }
            const SizeType end = begin + count;
            const SizeType first = begin / 64;
            const SizeType last = (end - 1) / 64;
            const UInt64 firstMask = ~0ull << (begin % 64);
            const UInt64 lastMask = ((end % 64) == 0)
                                  ? ~0ull : ((1ull << (end % 64)) - 1ull);
            if (first == last)
            {
                words[first] &= ~(firstMask & lastMask);
            }
            else
            {
                words[first] &= ~firstMask;
                for (SizeType w = first + 1; w < last; ++w) { words[w] = 0; }
                words[last] &= ~lastMask;
            }
            return count;
        }

        /// <summary>统计区间内置位的个数。</summary>
        /// <param name="words">位数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <param name="begin">起始位下标。</param>
        /// <param name="count">区间位数。</param>
        /// <returns>区间内 1 的个数；空指针或空区间返回 0。</returns>
        [[nodiscard]] static SizeType CountRange(const UInt64* words, SizeType bitCount,
                                                   SizeType begin,
                                                   SizeType count) noexcept
        {
            if (words == nullptr || begin >= bitCount || count == 0) { return 0; }
            if (count > bitCount - begin) { count = bitCount - begin; }
            const SizeType end = begin + count;
            const SizeType first = begin / 64;
            const SizeType last = (end - 1) / 64;
            const UInt64 firstMask = ~0ull << (begin % 64);
            const UInt64 lastMask = ((end % 64) == 0)
                                  ? ~0ull : ((1ull << (end % 64)) - 1ull);
            SizeType total = 0;
            if (first == last)
            {
                total += PopCount(words[first] & firstMask & lastMask);
            }
            else
            {
                total += PopCount(words[first] & firstMask);
                for (SizeType w = first + 1; w < last; ++w)
                {
                    total += PopCount(words[w]);
                }
                total += PopCount(words[last] & lastMask);
            }
            return total;
        }

        /// <summary>判断区间内是否存在至少一个置位。</summary>
        /// <param name="words">位数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <param name="begin">起始位下标。</param>
        /// <param name="count">区间位数。</param>
        /// <returns>存在置位返回 true；否则返回 false。</returns>
        [[nodiscard]] static bool AnyInRange(const UInt64* words, SizeType bitCount,
                                               SizeType begin, SizeType count) noexcept
        {
            return CountRange(words, bitCount, begin, count) != 0;
        }

        /// <summary>查找从 from 起第一个置位的位置。</summary>
        /// <param name="words">位数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <param name="from">起始位下标。</param>
        /// <returns>首个为 1 的下标；不存在返回 bitCount。</returns>
        [[nodiscard]] static SizeType NextSetBit(const UInt64* words, SizeType bitCount,
                                                   SizeType from) noexcept
        {
            return NextBit(words, bitCount, from, true);
        }

        /// <summary>查找从 from 起第一个清零的位置。</summary>
        /// <param name="words">位数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <param name="from">起始位下标。</param>
        /// <returns>首个为 0 的下标；不存在返回 bitCount。</returns>
        [[nodiscard]] static SizeType NextClearBit(const UInt64* words, SizeType bitCount,
                                                     SizeType from) noexcept
        {
            return NextBit(words, bitCount, from, false);
        }

    private:
        [[nodiscard]] static SizeType PopCount(UInt64 value) noexcept
        {
            SizeType count = 0;
            while (value != 0)
            {
                value &= value - 1ull;
                ++count;
            }
            return count;
        }

        [[nodiscard]] static SizeType NextBit(const UInt64* words, SizeType bitCount,
                                               SizeType from, bool wantSet) noexcept
        {
            if (words == nullptr || from >= bitCount) { return bitCount; }
            SizeType w = from / 64;
            SizeType offset = from % 64;
            const SizeType wordCount = WordCount(bitCount);
            while (w < wordCount)
            {
                UInt64 value = words[w];
                value >>= offset;
                if (!wantSet)
                {
                    const UInt64 valid = (offset == 0)
                                       ? ~0ull : ((1ull << (64 - offset)) - 1ull);
                    value = (~value) & valid;
                }
                if (value != 0)
                {
                    SizeType bit = offset;
                    while ((value & 1ull) == 0)
                    {
                        value >>= 1;
                        ++bit;
                    }
                    const SizeType result = w * 64 + bit;
                    return result < bitCount ? result : bitCount;
                }
                offset = 0;
                ++w;
            }
            return bitCount;
        }
    };
}  // namespace ASL::Collections

#endif  // ASL_COLLECTIONS_BITSETSCANFAST_H
