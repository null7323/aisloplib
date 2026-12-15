#pragma once

// ============================================================================
//  Extension/Algorithms/JumpGame.h
//  跳跃游戏：可达性、最少跳跃数、路径计数、带代价的青蛙跳
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  `Mathematics/GraphShortestPaths.h` 的 BFS 针对显式图；跳跃游戏里每个位置
//  最多能跳 `steps[i]` 步，边是隐式的 O(n²) 条，建图既慢又费内存。本文件用
//  贪心与滑动窗口最小值在 O(n) 时间内回答四个问题：
//    1. 能否从下标 0 跳到最后一个下标；
//    2. 最少要跳几次（不能到达时返回哨兵）；
//    3. 有多少条不同的跳跃路径（溢出时明确返回 false，不回绕）；
//    4. 每次落点有代价、单次最多跳 `maxStep` 格时的最小总代价。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * 起点是下标 0，终点是下标 `count - 1`；`count == 1` 时已站在终点，
//    跳跃次数为 0、路径数为 1；
//  * `steps[i]` 表示从 `i` 最远能跳到 `i + steps[i]`，允许跳 1..steps[i] 格；
//  * `count == 0` 视为没有起点：`CanReach` 返回 false、`MinimumJumps` 返回
//    `Unreachable`、`CountPaths` 输出 0 条、`MinimumCost` 返回 `UnreachableCost`；
//  * 指针为空且 `count > 0` 一律视为非法输入，返回失败而不解引用；
//  * `MinimumCost` 把起点与终点的代价都计入，`maxStep == 0` 时只有 `count == 1`
//    可达。
//
//  溢出约定
//  --------------------------------------------------------------------------
//  * 路径数超过 `UInt64` 上限时 `CountPaths` 返回 false（已写出的 `ways` 无效），
//    不做静默回绕；
//  * `steps[i]` 是 `UInt32`，与下标相加前先与 `count - i - 1` 比较，
//    不会发生 `SizeType` 溢出。
//
//  复杂度
//  --------------------------------------------------------------------------
//  全部接口时间 O(n)，额外空间：可达性与最少跳跃 O(1)，路径计数与最小代价 O(n)。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <limits>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>跳跃游戏求解器。</summary>
    class JumpGame final
    {
    public:
        /// <summary>无法到达终点时的跳跃次数哨兵。</summary>
        static constexpr SizeType Unreachable = ~static_cast<SizeType>(0);
        /// <summary>无法到达终点时的最小代价哨兵。</summary>
        static constexpr Int64 UnreachableCost = (std::numeric_limits<Int64>::max)();

        /// <summary>判断能否从下标 0 跳到最后一个下标。</summary>
        /// <param name="steps">每个位置的最大跳跃格数。</param>
        /// <param name="count">位置个数。</param>
        /// <returns>可达返回 true。</returns>
        [[nodiscard]] static bool CanReach(const UInt32* steps, SizeType count) noexcept
        {
            if (count == 0)
            {
                return false;
            }
            if (count == 1)
            {
                return true;
            }
            if (steps == nullptr)
            {
                return false;
            }

            SizeType farthest = 0;
            for (SizeType i = 0; i + 1 < count && i <= farthest; ++i)
            {
                const SizeType target = JumpTarget(i, steps[i], count);
                if (target > farthest)
                {
                    farthest = target;
                }
                if (farthest + 1 >= count)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>从下标 0 到最后一个下标的最少跳跃次数。</summary>
        /// <param name="steps">每个位置的最大跳跃格数。</param>
        /// <param name="count">位置个数。</param>
        /// <returns>最少跳跃次数；不可达返回 `Unreachable`。</returns>
        [[nodiscard]] static SizeType MinimumJumps(const UInt32* steps, SizeType count) noexcept
        {
            if (count == 0)
            {
                return Unreachable;
            }
            if (count == 1)
            {
                return 0;
            }
            if (steps == nullptr)
            {
                return Unreachable;
            }

            SizeType jumps = 0;
            SizeType currentEnd = 0;
            SizeType farthest = 0;
            for (SizeType i = 0; i + 1 < count; ++i)
            {
                const SizeType target = JumpTarget(i, steps[i], count);
                if (target > farthest)
                {
                    farthest = target;
                }
                if (i == currentEnd)
                {
                    if (farthest <= i)
                    {
                        return Unreachable;
                    }
                    ++jumps;
                    currentEnd = farthest;
                    if (currentEnd + 1 >= count)
                    {
                        return jumps;
                    }
                }
            }
            return Unreachable;
        }

        /// <summary>从下标 0 到最后一个下标的不同跳跃路径数。</summary>
        /// <param name="steps">每个位置的最大跳跃格数。</param>
        /// <param name="count">位置个数。</param>
        /// <param name="ways">输出路径数；失败时无效。</param>
        /// <returns>路径数未溢出返回 true；溢出或输入非法返回 false。</returns>
        [[nodiscard]] static bool CountPaths(const UInt32* steps, SizeType count, UInt64& ways)
        {
            ways = 0;
            if (count == 0)
            {
                return true;
            }
            if (count == 1)
            {
                ways = 1;
                return true;
            }
            if (steps == nullptr)
            {
                return false;
            }

            // 差分区间：从位置 i 出发的路径覆盖 [i+1, target]。
            // addAt / removeAt 分开保存，避免无符号"负数"抵消掩盖真实溢出。
            const UInt64 maximum = ~static_cast<UInt64>(0);
            std::vector<UInt64> addAt(count + 1, 0);
            std::vector<UInt64> removeAt(count + 1, 0);
            addAt[0] = 1;
            removeAt[1] = 1;

            UInt64 reachable = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (addAt[i] > maximum - reachable)
                {
                    return false;
                }
                reachable += addAt[i];
                if (reachable < removeAt[i])
                {
                    return false;
                }
                reachable -= removeAt[i];
                if (i + 1 >= count)
                {
                    ways = reachable;
                    return true;
                }
                if (reachable == 0)
                {
                    continue;
                }

                const SizeType target = JumpTarget(i, steps[i], count);
                if (addAt[i + 1] > maximum - reachable)
                {
                    return false;
                }
                addAt[i + 1] += reachable;
                if (removeAt[target + 1] > maximum - reachable)
                {
                    return false;
                }
                removeAt[target + 1] += reachable;
            }
            return false;
        }

        /// <summary>带落点代价、单次最多跳 `maxStep` 格的最小总代价。</summary>
        /// <param name="costs">每个位置的落点代价（起点与终点都计入）。</param>
        /// <param name="count">位置个数。</param>
        /// <param name="maxStep">单次最多跳过的格数。</param>
        /// <returns>最小总代价；不可达返回 `UnreachableCost`。</returns>
        [[nodiscard]] static Int64 MinimumCost(const Int64* costs, SizeType count,
                                               SizeType maxStep) noexcept
        {
            if (costs == nullptr || count == 0)
            {
                return UnreachableCost;
            }
            if (count == 1)
            {
                return costs[0];
            }
            if (maxStep == 0)
            {
                return UnreachableCost;
            }

            const SizeType window = (maxStep >= count - 1) ? count - 1 : maxStep;
            std::vector<Int64> dp(count);
            std::vector<SizeType> queue(count);
            dp[0] = costs[0];
            SizeType head = 0;
            SizeType tail = 0;
            queue[tail++] = 0;

            for (SizeType i = 1; i < count; ++i)
            {
                const SizeType oldest = (i > window) ? i - window : 0;
                while (head < tail && queue[head] < oldest)
                {
                    ++head;
                }
                if (head == tail)
                {
                    return UnreachableCost;
                }

                dp[i] = dp[queue[head]] + costs[i];
                while (head < tail && dp[queue[tail - 1]] >= dp[i])
                {
                    --tail;
                }
                queue[tail++] = i;
            }
            return dp[count - 1];
        }

    private:
        /// <summary>从 `index` 出发最远能到达的下标，已截到 `count - 1`。</summary>
        [[nodiscard]] static SizeType JumpTarget(SizeType index, UInt32 steps,
                                                 SizeType count) noexcept
        {
            const SizeType remaining = count - index - 1;
            if (static_cast<SizeType>(steps) >= remaining)
            {
                return count - 1;
            }
            return index + static_cast<SizeType>(steps);
        }
    };
}  // namespace ASL::Algorithms
