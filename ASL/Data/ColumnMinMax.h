// ASL/Data/ColumnMinMax.h
// 矩阵列极值
#ifndef ASL_DATA_COLUMNMINMAX_H
#define ASL_DATA_COLUMNMINMAX_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>矩阵列极值工具。</summary>
    class ColumnMinMax final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ColumnMinMax() = delete;
        /// <summary>计算行主序矩阵每一列的最小值与最大值。</summary>
        /// <param name="matrix">行主序矩阵数据。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="mins">输出每列最小值数组。</param>
        /// <param name="maxs">输出每列最大值数组。</param>
        /// <returns>输出的列数；行数或列数为 0 返回 0。</returns>
        static SizeType Compute(const Int32* matrix, SizeType rows, SizeType cols,
                                Int32* mins, Int32* maxs)
        {
            if (rows == 0 || cols == 0) { return 0; }
            for (SizeType c = 0; c < cols; ++c)
            {
                Int32 low = matrix[c];
                Int32 high = matrix[c];
                for (SizeType r = 1; r < rows; ++r)
                {
                    const Int32 value = matrix[r * cols + c];
                    if (value < low) { low = value; }
                    if (value > high) { high = value; }
                }
                mins[c] = low;
                maxs[c] = high;
            }
            return cols;
        }

        public:
        /// <summary>两个 64 位字的汉明距离（SWAR 位计数）。</summary>
        /// <param name="left">左侧字。</param>
        /// <param name="right">右侧字。</param>
        /// <returns>不同位的个数。</returns>
        [[nodiscard]] static SizeType HammingDistance(UInt64 left, UInt64 right) noexcept
        {
            UInt64 diff = left ^ right;
            diff = diff - ((diff >> 1) & 0x5555555555555555ull);
            diff = (diff & 0x3333333333333333ull) + ((diff >> 2) & 0x3333333333333333ull);
            diff = (diff + (diff >> 4)) & 0x0F0F0F0F0F0F0F0Full;
            return static_cast<SizeType>((diff * 0x0101010101010101ull) >> 56);
        }

        /// <summary>两个位集的 Jaccard 相似度（交集除以并集）。</summary>
        /// <param name="left">左侧位集。</param>
        /// <param name="right">右侧位集。</param>
        /// <returns>0 到 1 的相似度。</returns>
        [[nodiscard]] static double JaccardBits(UInt64 left, UInt64 right) noexcept
        {
            const UInt64 both = left & right;
            const UInt64 either = left | right;
            if (either == 0) { return 1.0; }
            SizeType inter = 0, uni = 0;
            for (UInt64 v = both; v != 0; v &= v - 1) { ++inter; }
            for (UInt64 v = either; v != 0; v &= v - 1) { ++uni; }
            return static_cast<double>(inter) / static_cast<double>(uni);
        }

        /// <summary>带上限截断的编辑距离（第二串不超过 64 字符，超过上限返回 limit + 1）。</summary>
        /// <param name="first">第一串。</param>
        /// <param name="firstLength">第一串长度。</param>
        /// <param name="second">第二串。</param>
        /// <param name="secondLength">第二串长度，须不大于 64。</param>
        /// <param name="limit">距离上限。</param>
        /// <returns>编辑距离；超过上限或未支持长度返回 limit + 1。</returns>
        [[nodiscard]] static SizeType BoundedLevenshteinLite(const char* first, SizeType firstLength, const char* second, SizeType secondLength, SizeType limit) noexcept
        {
            if (first == nullptr || second == nullptr || secondLength > 64) { return limit + 1; }
            SizeType previous[65], current[65];
            for (SizeType j = 0; j <= secondLength; ++j) { previous[j] = j; }
            for (SizeType i = 1; i <= firstLength; ++i)
            {
                current[0] = i;
                SizeType rowBest = current[0];
                for (SizeType j = 1; j <= secondLength; ++j)
                {
                    const SizeType cost = first[i - 1] == second[j - 1] ? 0u : 1u;
                    SizeType best = previous[j] + 1;
                    if (current[j - 1] + 1 < best) { best = current[j - 1] + 1; }
                    if (previous[j - 1] + cost < best) { best = previous[j - 1] + cost; }
                    current[j] = best;
                    if (best < rowBest) { rowBest = best; }
                }
                if (rowBest > limit) { return limit + 1; }
                for (SizeType j = 0; j <= secondLength; ++j) { previous[j] = current[j]; }
            }
            return previous[secondLength] > limit ? limit + 1 : previous[secondLength];
        }

        /// <summary>基于字节直方图的近似相似度（允许精度损失，线性时间）。</summary>
        /// <param name="first">第一串。</param>
        /// <param name="firstLength">第一串长度。</param>
        /// <param name="second">第二串。</param>
        /// <param name="secondLength">第二串长度。</param>
        /// <returns>0 到 1 的相似度。</returns>
        [[nodiscard]] static double ApproxSimilarity(const char* first, SizeType firstLength, const char* second, SizeType secondLength) noexcept
        {
            if (first == nullptr || second == nullptr || firstLength == 0 || secondLength == 0) { return 0.0; }
            SizeType histA[256] = {};
            SizeType histB[256] = {};
            for (SizeType i = 0; i < firstLength; ++i)
            {
                ++histA[static_cast<unsigned char>(first[i])];
            }
            for (SizeType i = 0; i < secondLength; ++i)
            {
                ++histB[static_cast<unsigned char>(second[i])];
            }
            SizeType distance = 0;
            for (SizeType i = 0; i < 256; ++i)
            {
                distance += histA[i] > histB[i] ? histA[i] - histB[i] : histB[i] - histA[i];
            }
            const SizeType scale = firstLength > secondLength ? firstLength : secondLength;
            return 1.0 - 0.5 * static_cast<double>(distance) / static_cast<double>(scale);
        }

        /// <summary>公共前缀长度（每次比较 8 字节块的快速路径）。</summary>
        /// <param name="first">第一串。</param>
        /// <param name="firstLength">第一串长度。</param>
        /// <param name="second">第二串。</param>
        /// <param name="secondLength">第二串长度。</param>
        /// <returns>公共前缀字符数。</returns>
        [[nodiscard]] static SizeType CommonPrefixLength(const char* first, SizeType firstLength, const char* second, SizeType secondLength) noexcept
        {
            if (first == nullptr || second == nullptr) { return 0; }
            const SizeType limit = firstLength < secondLength ? firstLength : secondLength;
            SizeType index = 0;
            while (index + 8 <= limit)
            {
                UInt64 a = 0, b = 0;
                for (SizeType k = 0; k < 8; ++k)
                {
                    a |= static_cast<UInt64>(static_cast<unsigned char>(first[index + k])) << (k * 8);
                    b |= static_cast<UInt64>(static_cast<unsigned char>(second[index + k])) << (k * 8);
                }
                if (a != b) { break; }
                index += 8;
            }
            while (index < limit && first[index] == second[index]) { ++index; }
            return index;
        }

    };
}
#endif  // ASL_DATA_COLUMNMINMAX_H
