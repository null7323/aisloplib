#pragma once

// ============================================================================
//  Extension/Algorithms/DynamicProgrammingClassics.h
//  动态规划题六件套：LIS 长度 / LIS 个数 / LCS / 编辑距离 / 矩阵链 / 石子合并
//
//  为什么放在 Extension
//  --------------------------------------------------------------------------
//  这些是"具体问题求解"（算法题经典），按项目约定物理分组到 Extension，
//  命名空间仍为 ASL::*。ASL/ 核心只保留通用算法设施。
//
//  实现要点
//  * LISLength：贪心 + 二分（ tails 数组）；
//  * LISCount：O(n²) DP，注意重复长度时累加方案数；
//  * LCSLength / EditDistance：二维 DP，滚动数组优化；
//  * MatrixChainCost / StoneMergeCost：区间 DP。
//
//  边界
//  --------------------------------------------------------------------------
//  空串/空数组返回 0；DP 索引用 SizeType，计数用 Int64 防溢出。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>动态规划经典题。</summary>
    class DynamicProgrammingClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        DynamicProgrammingClassics() = delete;

        /// <summary>最长严格递增子序列长度。</summary>
        [[nodiscard]] static SizeType LISLength(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            std::vector<Int32> tails;
            tails.reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                SizeType low = 0;
                SizeType high = tails.size();
                while (low < high)
                {
                    const SizeType middle = low + (high - low) / 2;
                    if (tails[middle] < values[i]) { low = middle + 1; }
                    else { high = middle; }
                }
                if (low == tails.size()) { tails.push_back(values[i]); }
                else { tails[low] = values[i]; }
            }
            return tails.size();
        }

        /// <summary>最长严格递增子序列的个数。</summary>
        [[nodiscard]] static Int64 LISCount(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            std::vector<Int32> lengths(count, 1);
            std::vector<Int64> counts(count, 1);
            for (SizeType i = 0; i < count; ++i)
            {
                for (SizeType j = 0; j < i; ++j)
                {
                    if (values[j] < values[i])
                    {
                        const Int32 candidate = lengths[j] + 1;
                        if (candidate > lengths[i])
                        {
                            lengths[i] = candidate;
                            counts[i] = counts[j];
                        }
                        else if (candidate == lengths[i])
                        {
                            counts[i] += counts[j];
                        }
                    }
                }
            }
            Int64 bestLength = 0;
            Int64 total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (static_cast<Int64>(lengths[i]) > bestLength)
                {
                    bestLength = lengths[i];
                    total = counts[i];
                }
                else if (static_cast<Int64>(lengths[i]) == bestLength)
                {
                    total += counts[i];
                }
            }
            return total;
        }

        /// <summary>最长公共子序列长度。</summary>
        [[nodiscard]] static SizeType LCSLength(StringView first, StringView second)
        {
            if (first.Length() == 0 || second.Length() == 0) { return 0; }
            std::vector<SizeType> previous(second.Length() + 1, 0);
            std::vector<SizeType> current(second.Length() + 1, 0);
            for (SizeType i = 1; i <= first.Length(); ++i)
            {
                current[0] = 0;
                for (SizeType j = 1; j <= second.Length(); ++j)
                {
                    if (first[i - 1] == second[j - 1])
                    {
                        current[j] = previous[j - 1] + 1;
                    }
                    else
                    {
                        current[j] = (previous[j] > current[j - 1]) ? previous[j] : current[j - 1];
                    }
                }
                previous.swap(current);
            }
            return previous[second.Length()];
        }

        /// <summary>Levenshtein 编辑距离。</summary>
        [[nodiscard]] static SizeType EditDistance(StringView first, StringView second)
        {
            const SizeType rows = first.Length() + 1;
            const SizeType columns = second.Length() + 1;
            std::vector<SizeType> previous(columns);
            std::vector<SizeType> current(columns);
            for (SizeType j = 0; j < columns; ++j) { previous[j] = j; }
            for (SizeType i = 1; i < rows; ++i)
            {
                current[0] = i;
                for (SizeType j = 1; j < columns; ++j)
                {
                    const SizeType cost = (first[i - 1] == second[j - 1]) ? 0 : 1;
                    SizeType best = previous[j - 1] + cost;
                    if (previous[j] + 1 < best) { best = previous[j] + 1; }
                    if (current[j - 1] + 1 < best) { best = current[j - 1] + 1; }
                    current[j] = best;
                }
                previous.swap(current);
            }
            return previous[columns - 1];
        }

        /// <summary>矩阵链乘法的最小标量乘法次数。</summary>
        /// <param name="dimensions">维度数组（n 个矩阵有 n+1 个维度）。</param>
        /// <param name="count">矩阵个数。</param>
        [[nodiscard]] static Int64 MatrixChainCost(const SizeType* dimensions, SizeType count) noexcept
        {
            if (dimensions == nullptr || count < 2) { return 0; }
            std::vector<std::vector<Int64>> dp(count, std::vector<Int64>(count, 0));
            for (SizeType length = 2; length <= count; ++length)
            {
                for (SizeType left = 0; left + length <= count; ++left)
                {
                    const SizeType right = left + length - 1;
                    Int64 best = -1;
                    for (SizeType middle = left; middle < right; ++middle)
                    {
                        const Int64 cost = dp[left][middle] + dp[middle + 1][right]
                            + static_cast<Int64>(dimensions[left])
                            * dimensions[middle + 1] * dimensions[right + 1];
                        if (best < 0 || cost < best) { best = cost; }
                    }
                    dp[left][right] = (best < 0) ? 0 : best;
                }
            }
            return dp[0][count - 1];
        }

        /// <summary>相邻石子合并的最小代价。</summary>
        /// <param name="stones">石子堆大小数组。</param>
        /// <param name="count">堆数。</param>
        [[nodiscard]] static Int64 StoneMergeCost(const Int32* stones, SizeType count) noexcept
        {
            if (stones == nullptr || count < 2) { return 0; }
            std::vector<Int64> prefix(count + 1, 0);
            for (SizeType i = 0; i < count; ++i)
            {
                prefix[i + 1] = prefix[i] + stones[i];
            }
            std::vector<std::vector<Int64>> dp(count, std::vector<Int64>(count, 0));
            for (SizeType length = 2; length <= count; ++length)
            {
                for (SizeType left = 0; left + length <= count; ++left)
                {
                    const SizeType right = left + length - 1;
                    const Int64 total = prefix[right + 1] - prefix[left];
                    Int64 best = -1;
                    for (SizeType middle = left; middle < right; ++middle)
                    {
                        const Int64 cost = dp[left][middle] + dp[middle + 1][right] + total;
                        if (best < 0 || cost < best) { best = cost; }
                    }
                    dp[left][right] = (best < 0) ? 0 : best;
                }
            }
            return dp[0][count - 1];
        }
    };
}  // namespace ASL::Algorithms
