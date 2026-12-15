#pragma once

// ============================================================================
//  Extension/Algorithms/DpClassicsII.h
//  动态规划进阶四件套：0/1 背包计数 / 目标和方案数 / 石头最小剩余 / 戳气球
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  这四个题分别覆盖：二维 0/1 背包、哈希 DP（可负和）、子集和判定（bitset
//  思想）、区间 DP。它们比基础背包更接近实际场景（资源约束分配、预算拆分、
//  最优分割），也是面试高频。本文件统一实现，可用 Python 独立对拍。
//
//  实现要点
//  * CountGroups：dp[zeros][ones] 从后往前更新（0/1 背包）；
//  * CountTargetSums：用 offset 平移的滚动数组，统计 +/- 表达式方案数；
//  * LastStoneWeightII：子集和求最接近 total/2 的可达值；
//  * BurstBalloons：区间 DP，左右加哨兵 1。
//
//  边界
//  --------------------------------------------------------------------------
//  空输入返回 0；和可能为负时用 offset 平移。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>动态规划进阶。</summary>
    class DpClassicsII final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        DpClassicsII() = delete;

        /// <summary>统计最多用 maxZeros 个 0 与 maxOnes 个 1 的字符串数。</summary>
        /// <param name="strings">01 字符串数组。</param>
        /// <param name="stringCount">字符串数。</param>
        /// <param name="maxZeros">0 的容量。</param>
        /// <param name="maxOnes">1 的容量。</param>
        /// <returns>方案数。</returns>
        [[nodiscard]] static Int64 CountGroups(const char* const* strings, SizeType stringCount,
                                               SizeType maxZeros, SizeType maxOnes)
        {
            std::vector<std::vector<Int64>> dp(maxZeros + 1, std::vector<Int64>(maxOnes + 1, 0));
            dp[0][0] = 1;
            for (SizeType index = 0; index < stringCount; ++index)
            {
                if (strings[index] == nullptr) { continue; }
                SizeType zeros = 0;
                SizeType ones = 0;
                for (const char* cursor = strings[index]; *cursor != '\0'; ++cursor)
                {
                    if (*cursor == '0') { ++zeros; }
                    else if (*cursor == '1') { ++ones; }
                }
                if (zeros > maxZeros || ones > maxOnes) { continue; }
                for (SizeType i = maxZeros + 1; i-- > zeros; )
                {
                    for (SizeType j = maxOnes + 1; j-- > ones; )
                    {
                        dp[i][j] += dp[i - zeros][j - ones];
                    }
                }
            }
            return dp[maxZeros][maxOnes];
        }

        /// <summary>目标和方案数（给每个数加 + 或 -，和为 target）。</summary>
        /// <param name="values">数值数组。</param>
        /// <param name="count">元素数。</param>
        /// <param name="target">目标和（可负）。</param>
        /// <returns>方案数。</returns>
        [[nodiscard]] static Int64 CountTargetSums(const Int32* values, SizeType count, Int32 target)
        {
            if (values == nullptr || count == 0) { return target == 0 ? 1 : 0; }
            Int64 sum = 0;
            for (SizeType i = 0; i < count; ++i) { sum += values[i]; }
            if (sum < 0) { sum = -sum; }
            if (sum < std::abs(static_cast<Int64>(target))) { return 0; }
            const SizeType span = static_cast<SizeType>(2 * sum + 1);
            const SizeType offset = static_cast<SizeType>(sum);
            std::vector<Int64> current(span, 0);
            std::vector<Int64> next(span, 0);
            current[offset] = 1;
            for (SizeType i = 0; i < count; ++i)
            {
                std::fill(next.begin(), next.end(), 0);
                for (SizeType s = 0; s < span; ++s)
                {
                    if (current[s] == 0) { continue; }
                    const Int64 signedValue = static_cast<Int64>(s) - static_cast<Int64>(offset);
                    const Int64 plus = signedValue + values[i];
                    const Int64 minus = signedValue - values[i];
                    if (plus >= -sum && plus <= sum)
                    {
                        next[static_cast<SizeType>(plus + static_cast<Int64>(offset))] += current[s];
                    }
                    if (minus >= -sum && minus <= sum)
                    {
                        next[static_cast<SizeType>(minus + static_cast<Int64>(offset))] += current[s];
                    }
                }
                current.swap(next);
            }
            const Int64 finalSigned = static_cast<Int64>(target);
            if (finalSigned < -sum || finalSigned > sum) { return 0; }
            return current[static_cast<SizeType>(finalSigned + static_cast<Int64>(offset))];
        }

        /// <summary>最后一块石头的最小剩余重量（子集和）。</summary>
        /// <param name="stones">石头重量。</param>
        /// <param name="count">石头数。</param>
        /// <returns>最小剩余重量。</returns>
        [[nodiscard]] static Int32 LastStoneWeightII(const Int32* stones, SizeType count) noexcept
        {
            if (stones == nullptr || count == 0) { return 0; }
            Int32 total = 0;
            for (SizeType i = 0; i < count; ++i) { total += stones[i]; }
            const SizeType half = static_cast<SizeType>(total / 2);
            std::vector<UInt8> reachable(half + 1, 0);
            reachable[0] = 1;
            for (SizeType i = 0; i < count; ++i)
            {
                if (stones[i] < 0) { continue; }
                const SizeType weight = static_cast<SizeType>(stones[i]);
                for (SizeType j = half + 1; j-- > weight; )
                {
                    if (reachable[j - weight]) { reachable[j] = 1; }
                }
            }
            for (SizeType j = half + 1; j-- > 0; )
            {
                if (reachable[j]) { return total - 2 * static_cast<Int32>(j); }
            }
            return total;
        }

        /// <summary>戳气球最大得分（区间 DP）。</summary>
        /// <param name="values">气球分值。</param>
        /// <param name="count">气球数。</param>
        /// <returns>最大得分。</returns>
        [[nodiscard]] static Int64 BurstBalloons(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            std::vector<Int64> padded(count + 2);
            padded[0] = 1;
            padded[count + 1] = 1;
            for (SizeType i = 0; i < count; ++i) { padded[i + 1] = values[i]; }
            const SizeType size = count + 2;
            std::vector<std::vector<Int64>> dp(size, std::vector<Int64>(size, 0));
            for (SizeType length = 2; length < size; ++length)
            {
                for (SizeType left = 0; left + length < size; ++left)
                {
                    const SizeType right = left + length;
                    for (SizeType middle = left + 1; middle < right; ++middle)
                    {
                        const Int64 score = dp[left][middle] + dp[middle][right]
                            + padded[left] * padded[middle] * padded[right];
                        if (score > dp[left][right]) { dp[left][right] = score; }
                    }
                }
            }
            return dp[0][size - 1];
        }
    };
}  // namespace ASL::Algorithms
