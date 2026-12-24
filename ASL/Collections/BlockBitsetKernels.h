// ASL/Collections/BlockBitsetKernels.h
// 64 位分块位集批量运算内核
#ifndef ASL_COLLECTIONS_BLOCKBITSETKERNELS_H
#define ASL_COLLECTIONS_BLOCKBITSETKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>64 位分块位集批量运算内核内核。</summary>
    class BlockBitsetKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BlockBitsetKernels() = delete;
        /// <summary>设置单个位。</summary>
        /// <param name="words">位集字数组。</param>
        /// <param name="bits">总位数。</param>
        /// <param name="index">位下标。</param>
        /// <param name="value">目标值。</param>
        /// <returns>无返回值。</returns>
        static void Set(UInt64* words, SizeType bits, SizeType index, bool value) noexcept
        {
            if (index >= bits) { return; }
            const SizeType w = index / 64;
            const UInt64 mask = 1ull << (index % 64);
            if (value) { words[w] |= mask; } else { words[w] &= ~mask; }
        }
        /// <summary>读取单个位。</summary>
        /// <param name="words">位集字数组。</param>
        /// <param name="bits">总位数。</param>
        /// <param name="index">位下标。</param>
        /// <returns>置位返回 true，越界返回 false。</returns>
        [[nodiscard]] static bool Test(const UInt64* words, SizeType bits, SizeType index) noexcept
        {
            if (index >= bits) { return false; }
            return (words[index / 64] & (1ull << (index % 64))) != 0ull;
        }
        /// <summary>统计置位数量。</summary>
        /// <param name="words">位集字数组。</param>
        /// <param name="wordCount">字数量。</param>
        /// <returns>置位数。</returns>
        [[nodiscard]] static SizeType Count(const UInt64* words, SizeType wordCount) noexcept
        {
            SizeType total = 0;
            for (SizeType i = 0; i < wordCount; ++i)
            {
                UInt64 v = words[i];
                while (v != 0) { v &= v - 1; ++total; }
            }
            return total;
        }
        /// <summary>按字执行与运算。</summary>
        /// <param name="target">目标位集。</param>
        /// <param name="source">源位集。</param>
        /// <param name="wordCount">字数量。</param>
        /// <returns>无返回值。</returns>
        static void AndInto(UInt64* target, const UInt64* source, SizeType wordCount) noexcept
        {
            for (SizeType i = 0; i < wordCount; ++i) { target[i] &= source[i]; }
        }
        /// <summary>按字执行或运算。</summary>
        /// <param name="target">目标位集。</param>
        /// <param name="source">源位集。</param>
        /// <param name="wordCount">字数量。</param>
        /// <returns>无返回值。</returns>
        static void OrInto(UInt64* target, const UInt64* source, SizeType wordCount) noexcept
        {
            for (SizeType i = 0; i < wordCount; ++i) { target[i] |= source[i]; }
        }
        /// <summary>查找首个置位下标。</summary>
        /// <param name="words">位集字数组。</param>
        /// <param name="bits">总位数。</param>
        /// <returns>首个置位下标，全零返回 bits。</returns>
        [[nodiscard]] static SizeType FirstSet(const UInt64* words, SizeType bits) noexcept
        {
            const SizeType wordCount = (bits + 63) / 64;
            for (SizeType w = 0; w < wordCount; ++w)
            {
                if (words[w] == 0ull) { continue; }
                for (SizeType b = 0; b < 64; ++b)
                {
                    const SizeType index = w * 64 + b;
                    if (index < bits && (words[w] & (1ull << b)) != 0ull) { return index; }
                }
            }
            return bits;
        }
    };
}
#endif  // ASL_COLLECTIONS_BLOCKBITSETKERNELS_H
