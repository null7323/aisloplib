#pragma once

// ============================================================================
//  Extension/Algorithms/BinPacking.h
//  一维装箱：首次适应递减 / 最佳适应递减 / 下界 / 小规模精确最优
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  库里没有装箱。FFD/BFD 是常数级开销的经典近似，精确最优则用子集动态规划
//  做小规模对照（n ≤ 12），既能在工程里直接选近似解，也能在测试里界定
//  近似比。与 `CombinatorialOptimization` 的背包不同：背包有容量维度的
//  价值最大化，装箱只关心"用几个箱子"。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * 物品是无符号重量；重量 0 的物品不占箱，直接忽略；
//  * 任何物品重量大于容量时，所有函数都返回 `Invalid`（不做静默截断）；
//  * `count == 0` 或全为 0 重量时返回 0；
//  * 精确最优只支持非零物品数 ≤ 12，超出返回 `Invalid`。
//
//  复杂度
//  --------------------------------------------------------------------------
//  FFD/BFD：O(n²)（n 为物品数，可用有序结构优化，但这里物品数小、排序主导）；
//  下界：O(n)；
//  精确最优：O(3^n) 子集 DP，n ≤ 12。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <algorithm>
#include <functional>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>一维装箱算法集。</summary>
    class BinPacking final
    {
    public:
        /// <summary>非法输入/超出精确解规模的返回值。</summary>
        static constexpr UInt32 Invalid = 0xFFFFFFFFu;

        /// <summary>精确最优支持的最大非零物品数。</summary>
        static constexpr UInt32 MaxExactItems = 12;

        /// <summary>首次适应递减（First Fit Decreasing）。</summary>
        /// <param name="items">物品重量数组。</param>
        /// <param name="count">物品个数。</param>
        /// <param name="capacity">每个箱子的容量。</param>
        /// <returns>使用的箱子数；非法返回 `Invalid`。</returns>
        [[nodiscard]] static UInt32 FirstFitDecreasing(const UInt32* items, SizeType count,
                                                       UInt32 capacity)
        {
            std::vector<UInt32> positive;
            if (!Prepare(items, count, capacity, positive))
            {
                return Invalid;
            }
            std::sort(positive.begin(), positive.end(), std::greater<UInt32>());
            std::vector<UInt32> remaining;
            for (UInt32 item : positive)
            {
                bool placed = false;
                for (UInt32& room : remaining)
                {
                    if (room >= item)
                    {
                        room -= item;
                        placed = true;
                        break;
                    }
                }
                if (!placed)
                {
                    remaining.push_back(capacity - item);
                }
            }
            return static_cast<UInt32>(remaining.size());
        }

        /// <summary>最佳适应递减（Best Fit Decreasing）。</summary>
        /// <param name="items">物品重量数组。</param>
        /// <param name="count">物品个数。</param>
        /// <param name="capacity">每个箱子的容量。</param>
        /// <returns>使用的箱子数；非法返回 `Invalid`。</returns>
        [[nodiscard]] static UInt32 BestFitDecreasing(const UInt32* items, SizeType count,
                                                      UInt32 capacity)
        {
            std::vector<UInt32> positive;
            if (!Prepare(items, count, capacity, positive))
            {
                return Invalid;
            }
            std::sort(positive.begin(), positive.end(), std::greater<UInt32>());
            std::vector<UInt32> remaining;
            for (UInt32 item : positive)
            {
                SizeType best = remaining.size();
                UInt32 bestRoom = 0xFFFFFFFFu;
                for (SizeType i = 0; i < remaining.size(); ++i)
                {
                    if (remaining[i] >= item && remaining[i] - item < bestRoom)
                    {
                        bestRoom = remaining[i] - item;
                        best = i;
                    }
                }
                if (best == remaining.size())
                {
                    remaining.push_back(capacity - item);
                }
                else
                {
                    remaining[best] -= item;
                }
            }
            return static_cast<UInt32>(remaining.size());
        }

        /// <summary>装箱数下界：总重量下界与"超过半容量物品数"取最大。</summary>
        /// <param name="items">物品重量数组。</param>
        /// <param name="count">物品个数。</param>
        /// <param name="capacity">每个箱子的容量。</param>
        /// <returns>下界；非法返回 `Invalid`。</returns>
        [[nodiscard]] static UInt32 LowerBound(const UInt32* items, SizeType count, UInt32 capacity)
        {
            std::vector<UInt32> positive;
            if (!Prepare(items, count, capacity, positive))
            {
                return Invalid;
            }
            if (capacity == 0)
            {
                return 0;
            }
            UInt64 total = 0;
            UInt32 large = 0;
            for (UInt32 item : positive)
            {
                total += item;
                if (static_cast<UInt64>(item) * 2 > capacity)
                {
                    ++large;
                }
            }
            const UInt32 byWeight = static_cast<UInt32>((total + capacity - 1) / capacity);
            return byWeight > large ? byWeight : large;
        }

        /// <summary>小规模精确最优（子集 DP）。</summary>
        /// <param name="items">物品重量数组。</param>
        /// <param name="count">物品个数。</param>
        /// <param name="capacity">每个箱子的容量。</param>
        /// <returns>最少箱子数；非法或非零物品超过 12 返回 `Invalid`。</returns>
        [[nodiscard]] static UInt32 Optimal(const UInt32* items, SizeType count, UInt32 capacity)
        {
            std::vector<UInt32> positive;
            if (!Prepare(items, count, capacity, positive))
            {
                return Invalid;
            }
            const UInt32 n = static_cast<UInt32>(positive.size());
            if (n == 0)
            {
                return 0;
            }
            if (n > MaxExactItems)
            {
                return Invalid;
            }
            const UInt32 totalMasks = 1u << n;
            std::vector<UInt32> sum(totalMasks, 0);
            for (UInt32 mask = 1; mask < totalMasks; ++mask)
            {
                const UInt32 low = mask & (~mask + 1u);
                UInt32 index = 0;
                while (((low >> index) & 1u) == 0)
                {
                    ++index;
                }
                sum[mask] = sum[mask ^ low] + positive[index];
            }
            std::vector<UInt32> best(totalMasks, Invalid);
            best[0] = 0;
            for (UInt32 mask = 1; mask < totalMasks; ++mask)
            {
                const UInt32 anchor = mask & (~mask + 1u);
                UInt32 value = Invalid;
                // 枚举包含 anchor 的子集，作为本箱装走的物品。
                UInt32 sub = mask;
                while (sub != 0)
                {
                    if ((sub & anchor) != 0 && sum[sub] <= capacity)
                    {
                        const UInt32 previous = best[mask ^ sub];
                        if (previous != Invalid && previous + 1 < value)
                        {
                            value = previous + 1;
                        }
                    }
                    sub = (sub - 1) & mask;
                }
                best[mask] = value;
            }
            return best[totalMasks - 1];
        }

    private:
        /// <summary>校验并收集正重量物品。</summary>
        /// <returns>输入合法返回 true。</returns>
        [[nodiscard]] static bool Prepare(const UInt32* items, SizeType count, UInt32 capacity,
                                          std::vector<UInt32>& positive)
        {
            positive.clear();
            if (count == 0)
            {
                return true;
            }
            if (items == nullptr)
            {
                return false;
            }
            for (SizeType i = 0; i < count; ++i)
            {
                if (items[i] > capacity)
                {
                    return false;
                }
                if (items[i] != 0)
                {
                    positive.push_back(items[i]);
                }
            }
            if (capacity == 0 && !positive.empty())
            {
                return false;
            }
            return true;
        }
    };
}  // namespace ASL::Algorithms
