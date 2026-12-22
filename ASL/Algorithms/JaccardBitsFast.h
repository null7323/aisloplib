// ASL/Algorithms/JaccardBitsFast.h
// 位集 Jaccard 系数
#ifndef ASL_ALGORITHMS_JACCARDBITSFAST_H
#define ASL_ALGORITHMS_JACCARDBITSFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>按 64 位字数组计算两个位集的 Jaccard 系数。</summary>
    /// <remarks>
    /// 交集与并集都只需要一次按位运算加一次置位计数，
    /// 因此三趟扫描可以合并成同一套循环，比逐位比较快一个数量级。
    /// 并集为空（两个集合都空）时视为完全相同，返回 1。
    /// </remarks>
    class JaccardBitsFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JaccardBitsFast() = delete;
        /// <summary>求两个位集的 Jaccard 系数。</summary>
        /// <param name="left">左位集，按 64 位字存放。</param>
        /// <param name="right">右位集，按 64 位字存放。</param>
        /// <param name="wordCount">字数。</param>
        /// <returns>交集与并集的大小之比；并集为空时按完全相同返回 1，参数非法返回 0。</returns>
        [[nodiscard]] static Float32 Apply(const UInt64* left, const UInt64* right,
                                          SizeType wordCount) noexcept
        {
            if (left == nullptr || right == nullptr || wordCount == 0) { return 0.0f; }
            const SizeType common = Intersection(left, right, wordCount);
            const SizeType combined = Union(left, right, wordCount);
            if (combined == 0) { return 1.0f; }
            return static_cast<Float32>(common) / static_cast<Float32>(combined);
        }
        /// <summary>统计两个位集交集里置位的个数。</summary>
        /// <param name="left">左位集。</param>
        /// <param name="right">右位集。</param>
        /// <param name="wordCount">字数。</param>
        /// <returns>交集基数；参数非法时返回 0。</returns>
        [[nodiscard]] static SizeType Intersection(const UInt64* left, const UInt64* right,
                                                  SizeType wordCount) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < wordCount; ++index)
            {
                total += static_cast<SizeType>(BitOperations::PopCount(left[index] &
                                                                       right[index]));
            }
            return total;
        }
        /// <summary>统计两个位集并集里置位的个数。</summary>
        /// <param name="left">左位集。</param>
        /// <param name="right">右位集。</param>
        /// <param name="wordCount">字数。</param>
        /// <returns>并集基数；参数非法时返回 0。</returns>
        [[nodiscard]] static SizeType Union(const UInt64* left, const UInt64* right,
                                            SizeType wordCount) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < wordCount; ++index)
            {
                total += static_cast<SizeType>(BitOperations::PopCount(left[index] |
                                                                       right[index]));
            }
            return total;
        }
    };
}
#endif  // ASL_ALGORITHMS_JACCARDBITSFAST_H
