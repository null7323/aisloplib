#pragma once

// ============================================================================
//  Extension/Algorithms/GameTheoryClassics.h
//  博弈经典题：Nim 取石子 / 石子游戏（区间差分）
//
//  为什么放在 Extension
//  --------------------------------------------------------------------------
//  两题是明确的题面求解（Nim 异或判定、石子游戏的最优差值），不是通用
//  数据结构；按项目约定放 Extension，命名空间仍为 ASL::*。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * `NimWins`：每堆可取任意正数，取走最后一颗者胜；异或和非零先手必胜；
//    空堆数或指针为空返回 false；
//  * `StoneGameFirstWins`：偶数堆排成一行，双方轮流从两端取，先手是否
//    不输；允许平局按先手胜处理（差值 >= 0）。
//    内部用 O(n²) 区间 DP 求「当前玩家最多领先对手多少分」。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>博弈经典问题求解器。</summary>
    class GameTheoryClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        GameTheoryClassics() = delete;

        /// <summary>Nim 游戏先手是否必胜。</summary>
        /// <param name="piles">每堆石子数。</param>
        /// <param name="count">堆数。</param>
        /// <returns>先手必胜返回 true；输入为空或非法返回 false。</returns>
        [[nodiscard]] static bool NimWins(const UInt64* piles, SizeType count) noexcept
        {
            if (piles == nullptr || count == 0)
            {
                return false;
            }
            UInt64 xorSum = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                xorSum ^= piles[i];
            }
            return xorSum != 0;
        }

        /// <summary>石子游戏先手是否不输。</summary>
        /// <param name="piles">每堆石子数（偶数堆）。</param>
        /// <param name="count">堆数。</param>
        /// <returns>先手差值 >= 0 返回 true；输入为空或非法返回 false。</returns>
        [[nodiscard]] static bool StoneGameFirstWins(const Int64* piles, SizeType count)
        {
            if (piles == nullptr || count == 0 || (count & 1u) != 0)
            {
                return false;
            }
            // difference[left][right]：当前玩家在区间内最多领先对手的分数。
            // 用一维滚动表：长度从 2 到 count 递增。
            std::vector<Int64> difference(count, 0);
            for (SizeType i = 0; i < count; ++i)
            {
                difference[i] = piles[i];
            }
            for (SizeType length = 2; length <= count; ++length)
            {
                for (SizeType left = 0; left + length <= count; ++left)
                {
                    const SizeType right = left + length - 1;
                    const Int64 takeLeft = piles[left] - difference[left + 1];
                    const Int64 takeRight = piles[right] - difference[left];
                    difference[left] = (takeLeft > takeRight) ? takeLeft : takeRight;
                }
            }
            return difference[0] >= 0;
        }
    };
}  // namespace ASL::Algorithms
