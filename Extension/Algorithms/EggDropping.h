#pragma once

// ============================================================================
//  Extension/Algorithms/EggDropping.h
//  鸡蛋掉落：最少试验次数与"给定次数可覆盖的楼层数"
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  鸡蛋掉落是二维动态规划的经典问题：`e` 个蛋、`t` 次试验最多能确定的楼层数
//  满足 `G(e, t) = G(e-1, t-1) + 1 + G(e, t-1)`，等价于
//  `G(e, t) = Σ_{i=1..e} C(t, i)`。用闭式公式求最少试验次数比 O(e·f²) 的
//  逐状态 DP 快得多，库里没有这一层，本文件补齐。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * 楼层从 1 开始计；`floors == 0` 时无需试验，返回 0；
//  * `eggs == 0` 且 `floors > 0` 无法确定，`MinTrials` 返回 `Invalid`；
//  * `MaxFloors` 在超过 `UInt64` 上限时饱和到 `UInt64` 最大值（只需与楼层数比较）。
//
//  复杂度
//  --------------------------------------------------------------------------
//  `MaxFloors` O(min(eggs, trials))；`MinTrials` 二分 O(log floors · min(eggs, trials))。
// ============================================================================

#include "../../ASL/Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>鸡蛋掉落求解器。</summary>
    class EggDropping final
    {
    public:
        /// <summary>无解时返回的试验次数哨兵。</summary>
        static constexpr UInt32 Invalid = 0xFFFFFFFFu;

        /// <summary>给定蛋数与试验次数可覆盖的最大楼层数。</summary>
        /// <param name="eggs">鸡蛋数。</param>
        /// <param name="trials">试验次数。</param>
        /// <returns>`Σ_{i=1..min(eggs,trials)} C(trials, i)`，溢出时饱和。</returns>
        [[nodiscard]] static UInt64 MaxFloors(UInt32 eggs, UInt32 trials) noexcept
        {
            if (eggs == 0 || trials == 0)
            {
                return 0;
            }
            const UInt32 limit = (eggs < trials) ? eggs : trials;
            const UInt64 maximum = ~static_cast<UInt64>(0);
            UInt64 total = 0;
            UInt64 combination = 1;
            for (UInt32 i = 1; i <= limit; ++i)
            {
                const UInt64 numerator = static_cast<UInt64>(trials) - i + 1;
                if (combination > maximum / numerator)
                {
                    return maximum;
                }
                combination *= numerator;
                combination /= i;
                if (total > maximum - combination)
                {
                    return maximum;
                }
                total += combination;
            }
            return total;
        }

        /// <summary>确定临界楼层所需的最少试验次数。</summary>
        /// <param name="floors">楼层数。</param>
        /// <param name="eggs">鸡蛋数。</param>
        /// <returns>最少试验次数；`eggs == 0` 且 `floors > 0` 返回 `Invalid`。</returns>
        [[nodiscard]] static UInt32 MinTrials(UInt32 floors, UInt32 eggs) noexcept
        {
            if (floors == 0)
            {
                return 0;
            }
            if (eggs == 0)
            {
                return Invalid;
            }
            UInt64 low = 1;
            UInt64 high = floors;
            while (low < high)
            {
                const UInt64 middle = low + (high - low) / 2;
                if (MaxFloors(eggs, static_cast<UInt32>(middle)) >= floors)
                {
                    high = middle;
                }
                else
                {
                    low = middle + 1;
                }
            }
            return static_cast<UInt32>(low);
        }
    };
}  // namespace ASL::Algorithms
