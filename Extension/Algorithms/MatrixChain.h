#pragma once

// ============================================================================
//  Extension/Algorithms/MatrixChain.h
//  矩阵链乘法：最优括号化的最小标量乘法次数
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  矩阵链 `A0·A1·…·A(n-1)` 的结合顺序会显著改变标量乘法次数。经典的区间 DP
//  在 O(n³) 时间、O(n²) 空间内求出最小代价，并可记录分裂点以还原括号结构。
//  库里没有这一层，本文件补齐。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * `dims` 长度 `count = n + 1`，第 `i` 个矩阵尺寸为 `dims[i] × dims[i+1]`；
//  * `count <= 1`（0 个或 1 个矩阵）代价为 0；`count >= 2` 时 `dims` 不得为空；
//  * `MinCostChain` 把分裂点写入 `split`（行主序 `n × n`，`split[i*n+j]` 表示
//    `[i, j]` 的最优分裂 `k`），并列最优取**最小的 k**；
//  * 维度按 `UInt64` 相乘，调用方应保证代价不超出 `UInt64`。
//
//  复杂度
//  --------------------------------------------------------------------------
//  时间 O(n³)，空间 O(n²)。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>矩阵链乘法求解器。</summary>
    class MatrixChain final
    {
    public:
        /// <summary>非法输入或代价溢出哨兵。</summary>
        static constexpr UInt64 Invalid = ~static_cast<UInt64>(0);

        /// <summary>最小标量乘法次数。</summary>
        /// <param name="dims">维度数组，长度 `矩阵数 + 1`。</param>
        /// <param name="count">维度数组长度。</param>
        /// <returns>最小代价；`dims` 非法返回 `Invalid`。</returns>
        [[nodiscard]] static UInt64 MinCost(const UInt64* dims, SizeType count)
        {
            if (count == 0)
            {
                return 0;
            }
            if (dims == nullptr)
            {
                return Invalid;
            }
            const SizeType n = count - 1;
            if (n <= 1)
            {
                return 0;
            }
            std::vector<UInt64> dp(n * n, 0);
            for (SizeType length = 2; length <= n; ++length)
            {
                for (SizeType i = 0; i + length <= n; ++i)
                {
                    const SizeType j = i + length - 1;
                    UInt64 best = Invalid;
                    for (SizeType k = i; k < j; ++k)
                    {
                        const UInt64 cost = dp[i * n + k] + dp[(k + 1) * n + j] +
                                            dims[i] * dims[k + 1] * dims[j + 1];
                        if (cost < best)
                        {
                            best = cost;
                        }
                    }
                    dp[i * n + j] = best;
                }
            }
            return dp[n - 1];
        }

        /// <summary>求最小代价并输出最优分裂点表。</summary>
        /// <param name="dims">维度数组，长度 `矩阵数 + 1`。</param>
        /// <param name="count">维度数组长度。</param>
        /// <param name="split">分裂点输出，容量至少 `n × n`。</param>
        /// <param name="splitCapacity">分裂点缓冲容量。</param>
        /// <param name="cost">输出最小代价。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool MinCostChain(const UInt64* dims, SizeType count, UInt64* split,
                                               SizeType splitCapacity, UInt64& cost)
        {
            cost = 0;
            if (count == 0)
            {
                return true;
            }
            if (dims == nullptr)
            {
                return false;
            }
            const SizeType n = count - 1;
            if (n <= 1)
            {
                return true;
            }
            if (split == nullptr || splitCapacity < n * n)
            {
                return false;
            }
            std::vector<UInt64> dp(n * n, 0);
            for (SizeType length = 2; length <= n; ++length)
            {
                for (SizeType i = 0; i + length <= n; ++i)
                {
                    const SizeType j = i + length - 1;
                    UInt64 best = Invalid;
                    SizeType bestSplit = i;
                    for (SizeType k = i; k < j; ++k)
                    {
                        const UInt64 candidate = dp[i * n + k] + dp[(k + 1) * n + j] +
                                                 dims[i] * dims[k + 1] * dims[j + 1];
                        if (candidate < best)
                        {
                            best = candidate;
                            bestSplit = k;
                        }
                    }
                    dp[i * n + j] = best;
                    split[i * n + j] = static_cast<UInt64>(bestSplit);
                }
            }
            cost = dp[n - 1];
            return true;
        }
    };
}  // namespace ASL::Algorithms
