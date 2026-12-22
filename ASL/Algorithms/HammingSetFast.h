// ASL/Algorithms/HammingSetFast.h
// 位集汉明距离
#ifndef ASL_ALGORITHMS_HAMMINGSETFAST_H
#define ASL_ALGORITHMS_HAMMINGSETFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>按 64 位字数组计算位集的汉明距离与基数。</summary>
    /// <remarks>
    /// 异或后数置位就是汉明距离，每字一次异或加一次计数，与位数线性相关。
    /// CountBits 给出单个位集的基数，Normalized 把距离除以总位数，
    /// 便于在不同长度的位集之间横向比较。
    /// </remarks>
    class HammingSetFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HammingSetFast() = delete;
        /// <summary>求两个位集的汉明距离。</summary>
        /// <param name="left">左位集，按 64 位字存放。</param>
        /// <param name="right">右位集，按 64 位字存放。</param>
        /// <param name="wordCount">字数。</param>
        /// <returns>不同位的个数；参数非法时返回 0。</returns>
        [[nodiscard]] static SizeType Apply(const UInt64* left, const UInt64* right,
                                           SizeType wordCount) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < wordCount; ++index)
            {
                total += static_cast<SizeType>(BitOperations::PopCount(left[index] ^
                                                                       right[index]));
            }
            return total;
        }
        /// <summary>统计位集里置位的个数。</summary>
        /// <param name="words">位集，按 64 位字存放。</param>
        /// <param name="wordCount">字数。</param>
        /// <returns>置位个数；参数非法时返回 0。</returns>
        [[nodiscard]] static SizeType CountBits(const UInt64* words, SizeType wordCount) noexcept
        {
            if (words == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < wordCount; ++index)
            {
                total += static_cast<SizeType>(BitOperations::PopCount(words[index]));
            }
            return total;
        }
        /// <summary>求归一化后的汉明距离。</summary>
        /// <param name="left">左位集。</param>
        /// <param name="right">右位集。</param>
        /// <param name="wordCount">字数。</param>
        /// <returns>距离除以总位数，取值 [0, 1]；字数为 0 时返回 0。</returns>
        [[nodiscard]] static Float32 Normalized(const UInt64* left, const UInt64* right,
                                               SizeType wordCount) noexcept
        {
            if (wordCount == 0) { return 0.0f; }
            const SizeType bits = wordCount * 64;
            if (bits == 0) { return 0.0f; }
            const SizeType distance = Apply(left, right, wordCount);
            return static_cast<Float32>(distance) / static_cast<Float32>(bits);
        }
    };
}
#endif  // ASL_ALGORITHMS_HAMMINGSETFAST_H
