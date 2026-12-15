#pragma once

// ============================================================================
//  Extension/Algorithms/CandyDistribution.h
//  分发糖果：评分约束下的最少糖果总数 / 每个孩子的糖果数
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  这是「相邻比较 + 两侧约束」贪心的代表：每个孩子至少 1 颗，评分高于相邻
//  孩子的必须拿到更多。约束只沿数组相邻边传播，因此左右各扫一遍即可得到
//  最小值；但两遍扫描的合并方式（取两次结果的较大者）与「只做一遍就输出」
//  的常见错误容易混淆。本文件同时给出总数与逐人分配，便于调用方核对。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * 每个孩子至少 1 颗糖；
//  * 若 `ratings[i] > ratings[i-1]`，则 `candies[i] > candies[i-1]`；
//    右侧同理；
//  * 评分允许为任意 `Int64`（包括负值），只做大小比较；
//  * 空输入返回 0；指针为空（`count > 0`）返回 0，不写输出；
//  * `BuildDistribution` 要求输出缓冲非空，否则返回 0 且不写任何内容。
//
//  溢出约定
//  --------------------------------------------------------------------------
//  单个孩子的糖果数不超过 `count`，总数按 `Int64` 累加；
//  调用方应保证 `count` 对应的糖果总数落在 `Int64` 范围内。
//
//  复杂度
//  --------------------------------------------------------------------------
//  时间 O(n)，额外空间 O(n)（保存中间分配）。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>分发糖果求解器。</summary>
    class CandyDistribution final
    {
    public:
        /// <summary>评分约束下的最少糖果总数。</summary>
        /// <param name="ratings">每个孩子的评分。</param>
        /// <param name="count">孩子个数。</param>
        /// <returns>最少糖果总数；输入为空或非法返回 0。</returns>
        [[nodiscard]] static Int64 MinimumCandies(const Int64* ratings, SizeType count)
        {
            return Compute(ratings, count, nullptr);
        }

        /// <summary>输出每个孩子的糖果数，并返回总数。</summary>
        /// <param name="ratings">每个孩子的评分。</param>
        /// <param name="count">孩子个数。</param>
        /// <param name="candies">输出数组，至少 `count` 项。</param>
        /// <returns>糖果总数；输入非法或输出为空返回 0 且不写内容。</returns>
        [[nodiscard]] static Int64 BuildDistribution(const Int64* ratings, SizeType count,
                                                     UInt32* candies)
        {
            if (candies == nullptr)
            {
                return 0;
            }
            return Compute(ratings, count, candies);
        }

    private:
        /// <summary>两遍扫描计算分配；`candies` 可为空，表示只求总数。</summary>
        [[nodiscard]] static Int64 Compute(const Int64* ratings, SizeType count,
                                           UInt32* candies)
        {
            if (ratings == nullptr || count == 0)
            {
                return 0;
            }

            std::vector<UInt32> values(count, 1u);
            // 左 → 右：评分更高者比左邻多一颗。
            for (SizeType i = 1; i < count; ++i)
            {
                if (ratings[i] > ratings[i - 1])
                {
                    values[i] = values[i - 1] + 1u;
                }
            }
            // 右 → 左：评分更高者至少比右邻多一颗，与左遍结果取较大者。
            for (SizeType i = count - 1; i > 0; --i)
            {
                if (ratings[i - 1] > ratings[i] && values[i - 1] <= values[i])
                {
                    values[i - 1] = values[i] + 1u;
                }
            }

            Int64 total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                total += static_cast<Int64>(values[i]);
                if (candies != nullptr)
                {
                    candies[i] = values[i];
                }
            }
            return total;
        }
    };
}  // namespace ASL::Algorithms
