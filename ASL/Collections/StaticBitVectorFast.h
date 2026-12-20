// ============================================================================
//  ASL/Collections/StaticBitVectorFast.h
//  定点位向量快速路径：首字/尾字掩码 + 分字 popcount 的 Rank/Select
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  压缩索引、布隆过滤与倒排位图需要对 UInt64 位向量做置位、计数、前缀
//  排名与选择第 k 个置位。按位循环在稀疏或长向量上很慢；本文件按字使用
//  六十四位字内计数，Rank 只累加完整字并屏蔽边界，Select 先按字计数跳跃
//  再在目标字内逐位定位，边界检查统一钳制。
// ============================================================================
#ifndef ASL_COLLECTIONS_STATICBITVECTORFAST_H
#define ASL_COLLECTIONS_STATICBITVECTORFAST_H

#include "../Core/Types.h"

namespace ASL::Collections
{
    /// <summary>基于外部 UInt64 字数组的位向量统计与定位工具。</summary>
    class StaticBitVectorFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StaticBitVectorFast() = delete;

        /// <summary>清零整个字数组。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="wordCount">字个数。</param>
        static void ClearAll(UInt64* words, SizeType wordCount) noexcept
        {
            if (words == nullptr) { return; }
            for (SizeType i = 0; i < wordCount; ++i) { words[i] = 0; }
        }

        /// <summary>置位指定下标（越界忽略）。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <param name="bitIndex">位下标。</param>
        /// <returns>下标在范围内并成功置位返回 true。</returns>
        [[nodiscard]] static bool SetBit(UInt64* words, SizeType bitCount,
                                           SizeType bitIndex) noexcept
        {
            if (words == nullptr || bitIndex >= bitCount) { return false; }
            words[bitIndex / 64] |= (1ull << (bitIndex % 64));
            return true;
        }

        /// <summary>清除指定下标（越界忽略）。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <param name="bitIndex">位下标。</param>
        /// <returns>下标在范围内返回 true。</returns>
        [[nodiscard]] static bool ClearBit(UInt64* words, SizeType bitCount,
                                             SizeType bitIndex) noexcept
        {
            if (words == nullptr || bitIndex >= bitCount) { return false; }
            words[bitIndex / 64] &= ~(1ull << (bitIndex % 64));
            return true;
        }

        /// <summary>读取指定下标的位值。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <param name="bitIndex">位下标。</param>
        /// <returns>位为 1 返回 true；为 0 或越界返回 false。</returns>
        [[nodiscard]] static bool GetBit(const UInt64* words, SizeType bitCount,
                                           SizeType bitIndex) noexcept
        {
            if (words == nullptr || bitIndex >= bitCount) { return false; }
            return ((words[bitIndex / 64] >> (bitIndex % 64)) & 1ull) != 0;
        }

        /// <summary>统计逻辑位范围内置位的总数。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <returns>置位个数。</returns>
        [[nodiscard]] static SizeType Count(const UInt64* words, SizeType bitCount) noexcept
        {
            if (words == nullptr || bitCount == 0) { return 0; }
            const SizeType fullWords = bitCount / 64;
            const SizeType remainder = bitCount % 64;
            SizeType total = 0;
            for (SizeType i = 0; i < fullWords; ++i) { total += PopCount(words[i]); }
            if (remainder != 0)
            {
                const UInt64 mask = (1ull << remainder) - 1ull;
                total += PopCount(words[fullWords] & mask);
            }
            return total;
        }

        /// <summary>统计下标小于 bitIndex 的置位数（Rank 查询）。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <param name="bitIndex">上界下标，超过 bitCount 时按 bitCount 处理。</param>
        /// <returns>[0, min(bitIndex, bitCount)) 内置位个数。</returns>
        [[nodiscard]] static SizeType Rank(const UInt64* words, SizeType bitCount,
                                             SizeType bitIndex) noexcept
        {
            if (words == nullptr || bitCount == 0 || bitIndex == 0) { return 0; }
            if (bitIndex > bitCount) { bitIndex = bitCount; }
            const SizeType fullWords = bitIndex / 64;
            const SizeType remainder = bitIndex % 64;
            SizeType total = 0;
            for (SizeType i = 0; i < fullWords; ++i) { total += PopCount(words[i]); }
            if (remainder != 0)
            {
                const UInt64 mask = (1ull << remainder) - 1ull;
                total += PopCount(words[fullWords] & mask);
            }
            return total;
        }

        /// <summary>选择第 order 个置位（从 0 开始）的下标。</summary>
        /// <param name="words">字数组。</param>
        /// <param name="bitCount">逻辑位数。</param>
        /// <param name="order">置位序号，从 0 开始。</param>
        /// <returns>对应位下标；不存在返回 bitCount。</returns>
        [[nodiscard]] static SizeType Select(const UInt64* words, SizeType bitCount,
                                               SizeType order) noexcept
        {
            if (words == nullptr || bitCount == 0) { return bitCount; }
            SizeType remaining = order;
            const SizeType wordCount = (bitCount + 63) / 64;
            for (SizeType w = 0; w < wordCount; ++w)
            {
                UInt64 value = words[w];
                if (w + 1 == wordCount && (bitCount % 64) != 0)
                {
                    value &= (1ull << (bitCount % 64)) - 1ull;
                }
                const SizeType bits = PopCount(value);
                if (remaining >= bits)
                {
                    remaining -= bits;
                    continue;
                }
                SizeType pos = w * 64;
                while (value != 0)
                {
                    if ((value & 1ull) != 0)
                    {
                        if (remaining == 0) { return pos; }
                        --remaining;
                    }
                    value >>= 1;
                    ++pos;
                }
            }
            return bitCount;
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
    };
}  // namespace ASL::Collections

#endif  // ASL_COLLECTIONS_STATICBITVECTORFAST_H
