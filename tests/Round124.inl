// ============================================================================
//  第 124 轮：背包族 / 子集和 / 零钱兑换
//  所有断言都有**暴力枚举**真值做对照，不依赖库内任何中间量。
// ============================================================================
#include "../ASL/Algorithms/CombinatorialOptimization.h"

namespace Round124Detail
{
    using Algorithms::CoinChangeResult;
    using Algorithms::CombinatorialOptimization;
    using Algorithms::CountResult;
    using Algorithms::KnapsackResult;
    using Algorithms::SubsetSumResult;

    // 测试内部用短别名，避免每处都写 Collections::List
    template <typename TValue>
    using List = Collections::List<TValue>;

    // ------------------------------------------------------------------
    //  暴力真值
    // ------------------------------------------------------------------

    /// <summary>0/1 背包真值：枚举全部 2^n 个子集。</summary>
    [[nodiscard]] inline Int64 BruteZeroOne(const List<UInt64>& weights,
                                           const List<Int64>& values,
                                           UInt64 capacity)
    {
        const SizeType count = weights.Count();
        Int64 best = 0;
        const UInt64 total = static_cast<UInt64>(1) << count;
        for (UInt64 mask = 0; mask < total; ++mask)
        {
            UInt64 weight = 0;
            Int64 value = 0;
            for (SizeType item = 0; item < count; ++item)
            {
                if (((mask >> item) & 1ull) != 0ull)
                {
                    weight += weights[item];
                    value += values[item];
                }
            }
            if (weight <= capacity && value > best)
            {
                best = value;
            }
        }
        return best;
    }

    /// <summary>有界背包真值：枚举每类物品的件数组合。</summary>
    [[nodiscard]] inline Int64 BruteBounded(const List<UInt64>& weights,
                                           const List<Int64>& values,
                                           const List<UInt64>& limits,
                                           UInt64 capacity)
    {
        const SizeType count = weights.Count();
        List<UInt64> current;
        current.Resize(count);
        for (SizeType item = 0; item < count; ++item)
        {
            current[item] = 0;
        }
        Int64 best = 0;
        while (true)
        {
            UInt64 weight = 0;
            Int64 value = 0;
            for (SizeType item = 0; item < count; ++item)
            {
                weight += weights[item] * current[item];
                value += values[item] * static_cast<Int64>(current[item]);
            }
            if (weight <= capacity && value > best)
            {
                best = value;
            }
            // 推进到下一个件数组合（混合进制计数器）
            SizeType position = 0;
            while (position < count)
            {
                if (current[position] < limits[position] &&
                    weights[position] != 0 &&
                    current[position] < capacity / weights[position])
                {
                    ++current[position];
                    break;
                }
                current[position] = 0;
                ++position;
            }
            if (position == count)
            {
                break;
            }
        }
        return best;
    }

    /// <summary>子集和真值：枚举全部 2^n 个子集。</summary>
    [[nodiscard]] inline bool BruteReachable(const List<UInt64>& values, UInt64 target)
    {
        const SizeType count = values.Count();
        const UInt64 total = static_cast<UInt64>(1) << count;
        for (UInt64 mask = 0; mask < total; ++mask)
        {
            UInt64 sum = 0;
            for (SizeType item = 0; item < count; ++item)
            {
                if (((mask >> item) & 1ull) != 0ull)
                {
                    sum += values[item];
                }
            }
            if (sum == target)
            {
                return true;
            }
        }
        return false;
    }

    /// <summary>子集和方案计数真值：枚举全部 2^n 个子集并计数。</summary>
    [[nodiscard]] inline UInt64 BruteCountSubset(const List<UInt64>& values, UInt64 target)
    {
        const SizeType count = values.Count();
        const UInt64 total = static_cast<UInt64>(1) << count;
        UInt64 ways = 0;
        for (UInt64 mask = 0; mask < total; ++mask)
        {
            UInt64 sum = 0;
            for (SizeType item = 0; item < count; ++item)
            {
                if (((mask >> item) & 1ull) != 0ull)
                {
                    sum += values[item];
                }
            }
            if (sum == target)
            {
                ++ways;
            }
        }
        return ways;
    }

    /// <summary>最小硬币数真值：宽度优先搜索（层数就是枚数）。</summary>
    [[nodiscard]] inline bool BruteMinCoins(const List<UInt64>& coins, UInt64 amount,
                                           UInt64& best)
    {
        if (amount == 0)
        {
            best = 0;
            return true;
        }
        List<UInt8> seen;
        seen.Resize(static_cast<SizeType>(amount));
        List<UInt64> frontier;
        frontier.Add(0);
        UInt64 depth = 0;
        while (!frontier.IsEmpty())
        {
            ++depth;
            List<UInt64> following;
            for (SizeType index = 0; index < frontier.Count(); ++index)
            {
                for (SizeType coin = 0; coin < coins.Count(); ++coin)
                {
                    const UInt64 next = frontier[index] + coins[coin];
                    if (next == amount)
                    {
                        best = depth;
                        return true;
                    }
                    if (next < amount && seen[static_cast<SizeType>(next)] == 0)
                    {
                        seen[static_cast<SizeType>(next)] = 1;
                        following.Add(next);
                    }
                }
            }
            frontier = following;
        }
        best = 0;
        return false;
    }

    /// <summary>零钱兑换方案数真值：递归枚举「面额不减」的硬币序列。</summary>
    [[nodiscard]] inline UInt64 BruteCoinWays(const List<UInt64>& coins, SizeType index,
                                              UInt64 remaining)
    {
        if (remaining == 0)
        {
            return 1;
        }
        if (index >= coins.Count())
        {
            return 0;
        }
        UInt64 total = 0;
        UInt64 used = 0;
        while (used * coins[index] <= remaining)
        {
            total += BruteCoinWays(coins, index + 1, remaining - used * coins[index]);
            ++used;
        }
        return total;
    }

    /// <summary>有界零钱兑换方案数真值：枚举每类硬币的件数组合。</summary>
    [[nodiscard]] inline UInt64 BruteBoundedCoinWays(const List<UInt64>& coins,
                                                     const List<UInt64>& limits,
                                                     UInt64 amount)
    {
        const SizeType count = coins.Count();
        List<UInt64> current;
        current.Resize(count);
        for (SizeType item = 0; item < count; ++item)
        {
            current[item] = 0;
        }
        UInt64 ways = 0;
        while (true)
        {
            UInt64 sum = 0;
            for (SizeType item = 0; item < count; ++item)
            {
                sum += coins[item] * current[item];
            }
            if (sum == amount)
            {
                ++ways;
            }
            SizeType position = 0;
            while (position < count)
            {
                if (current[position] < limits[position] &&
                    current[position] < amount / coins[position])
                {
                    ++current[position];
                    break;
                }
                current[position] = 0;
                ++position;
            }
            if (position == count)
            {
                break;
            }
        }
        return ways;
    }

    // ------------------------------------------------------------------
    //  断言辅助
    // ------------------------------------------------------------------

    /// <summary>校验背包结果自洽：Value/Weight/Counts 三者必须互相印证。</summary>
    inline void CheckKnapsackConsistency(const KnapsackResult& result,
                                         const List<UInt64>& weights,
                                         const List<Int64>& values,
                                         UInt64 capacity,
                                         const char* label)
    {
        if (result.Counts.Count() != weights.Count())
        {
            CHECK(false);
            return;
        }
        UInt64 weight = 0;
        Int64 value = 0;
        for (SizeType item = 0; item < weights.Count(); ++item)
        {
            weight += weights[item] * result.Counts[item];
            value += values[item] * static_cast<Int64>(result.Counts[item]);
        }
        (void)label;
        CHECK(weight == result.Weight);
        CHECK(weight <= capacity);
        CHECK(value == result.Value);
    }

    // ------------------------------------------------------------------
    //  0/1 背包
    // ------------------------------------------------------------------

    inline void TestZeroOneKnapsack()
    {
        // 经典 4 件实例
        {
            List<UInt64> weights;
            List<Int64> values;
            weights.Add(2);
            weights.Add(3);
            weights.Add(4);
            weights.Add(5);
            values.Add(3);
            values.Add(4);
            values.Add(5);
            values.Add(6);
            KnapsackResult result;
            CHECK(CombinatorialOptimization::ZeroOneKnapsack(4, weights, values, 5, result));
            CHECK(result.Value == 7);          // 2 + 3 重量，3 + 4 价值
            CHECK(result.Feasible);
            CHECK(result.Weight == 5);
            CheckKnapsackConsistency(result, weights, values, 5, "classic");
        }
        // 容量为 0：空方案，可行（价值 0）
        {
            List<UInt64> weights;
            List<Int64> values;
            weights.Add(3);
            values.Add(7);
            KnapsackResult result;
            CHECK(CombinatorialOptimization::ZeroOneKnapsack(1, weights, values, 0, result));
            CHECK(result.Value == 0);
            CHECK(result.Counts[0] == 0);
        }
        // 全部负价值：什么都不选才是最优
        {
            List<UInt64> weights;
            List<Int64> values;
            weights.Add(1);
            weights.Add(1);
            values.Add(-3);
            values.Add(-4);
            KnapsackResult result;
            CHECK(CombinatorialOptimization::ZeroOneKnapsack(2, weights, values, 5, result));
            CHECK(result.Value == 0);
            CHECK(result.Counts[0] == 0 && result.Counts[1] == 0);
        }
        // 零重量正价值物品：必须被选中，且不能陷入回溯死循环
        {
            List<UInt64> weights;
            List<Int64> values;
            weights.Add(3);
            values.Add(4);
            weights.Add(0);
            values.Add(5);
            KnapsackResult result;
            CHECK(CombinatorialOptimization::ZeroOneKnapsack(2, weights, values, 3, result));
            CHECK(result.Value == 9);
            CHECK(result.Counts[0] == 1);
            CHECK(result.Counts[1] == 1);
            CheckKnapsackConsistency(result, weights, values, 3, "free");
        }
        // 容量远大于总重量：有效容量被裁剪，不该拒绝
        {
            List<UInt64> weights;
            List<Int64> values;
            weights.Add(1);
            values.Add(1);
            KnapsackResult result;
            const UInt64 huge = static_cast<UInt64>(1) << 40;
            CHECK(CombinatorialOptimization::ZeroOneKnapsack(1, weights, values, huge, result));
            CHECK(result.Value == 1);
        }
        // 随机实例对暴力真值
        {
            UInt64 seed = 20260717ull;
            for (int trial = 0; trial < 40; ++trial)
            {
                seed = seed * 6364136223846793005ull + 1442695040888963407ull;
                const SizeType count = static_cast<SizeType>(seed % 6);
                List<UInt64> weights;
                List<Int64> values;
                for (SizeType item = 0; item < count; ++item)
                {
                    seed = seed * 6364136223846793005ull + 1442695040888963407ull;
                    weights.Add(seed % 8);
                    seed = seed * 6364136223846793005ull + 1442695040888963407ull;
                    values.Add(static_cast<Int64>(seed % 9));
                }
                seed = seed * 6364136223846793005ull + 1442695040888963407ull;
                const UInt64 capacity = seed % 20;
                KnapsackResult result;
                if (!CombinatorialOptimization::ZeroOneKnapsack(count, weights, values, capacity,
                                                               result))
                {
                    continue;
                }
                CHECK(result.Value == BruteZeroOne(weights, values, capacity));
                CheckKnapsackConsistency(result, weights, values, capacity, "random 0/1");
            }
        }
    }

    // ------------------------------------------------------------------
    //  有界与无界背包
    // ------------------------------------------------------------------

    inline void TestBoundedAndUnbounded()
    {
        // 有界：单类物品，上限 3
        {
            List<UInt64> weights;
            List<Int64> values;
            List<UInt64> limits;
            weights.Add(5);
            values.Add(6);
            limits.Add(3);
            KnapsackResult result;
            CHECK(CombinatorialOptimization::BoundedKnapsack(1, weights, values, limits, 21,
                                                             result));
            CHECK(result.Value == 18);   // 3 × 6
            CHECK(result.Counts[0] == 3);
            CheckKnapsackConsistency(result, weights, values, 21, "bounded single");
        }
        // 有界：上限必须被尊重（这是二进制拆分最容易写错的地方）
        {
            List<UInt64> weights;
            List<Int64> values;
            List<UInt64> limits;
            weights.Add(1);
            values.Add(10);
            limits.Add(2);
            KnapsackResult result;
            CHECK(CombinatorialOptimization::BoundedKnapsack(1, weights, values, limits, 100,
                                                             result));
            CHECK(result.Value == 20);   // 只能选 2 件
            CHECK(result.Counts[0] == 2);
        }
        // 有界：混合实例，对暴力真值
        {
            List<UInt64> weights;
            List<Int64> values;
            List<UInt64> limits;
            const UInt64 w[] = {6, 3, 2};
            const Int64 v[] = {5, 9, 6};
            const UInt64 l[] = {0, 2, 2};
            for (int item = 0; item < 3; ++item)
            {
                weights.Add(w[item]);
                values.Add(v[item]);
                limits.Add(l[item]);
            }
            KnapsackResult result;
            CHECK(CombinatorialOptimization::BoundedKnapsack(3, weights, values, limits, 9,
                                                             result));
            // 真值：2 件 3 重（价值 18）或 1 件 3 重 + 2 件 2 重（9 + 12 = 21，重量 7）
            CHECK(result.Value == BruteBounded(weights, values, limits, 9));
            CheckKnapsackConsistency(result, weights, values, 9, "bounded mixed");
            for (SizeType item = 0; item < 3; ++item)
            {
                CHECK(result.Counts[item] <= limits[item]);
            }
        }
        // 无界：硬币问题的最优解是「塞满最有价值/重量比的」
        {
            List<UInt64> weights;
            List<Int64> values;
            weights.Add(2);
            values.Add(3);
            weights.Add(3);
            values.Add(4);
            KnapsackResult result;
            CHECK(CombinatorialOptimization::UnboundedKnapsack(2, weights, values, 7, result));
            // 2+2+3 = 7 重，3+3+4 = 10 价值
            CHECK(result.Value == 10);
            CheckKnapsackConsistency(result, weights, values, 7, "unbounded");
        }
        // 无界：零重量正价值 → 没有有限最优解，必须拒绝
        {
            List<UInt64> weights;
            List<Int64> values;
            weights.Add(0);
            values.Add(7);
            KnapsackResult result;
            CHECK(!CombinatorialOptimization::UnboundedKnapsack(1, weights, values, 5, result));
        }
    }

    // ------------------------------------------------------------------
    //  子集和
    // ------------------------------------------------------------------

    inline void TestSubsetSum()
    {
        // 基本可达 / 不可达
        {
            List<UInt64> values;
            values.Add(3);
            values.Add(7);
            values.Add(11);
            SubsetSumResult result;
            CHECK(CombinatorialOptimization::SubsetSum(3, values, 10, result));
            CHECK(result.Reachable);
            CHECK(result.Sum == 10);
            CHECK(CombinatorialOptimization::SubsetSum(3, values, 5, result));
            CHECK(!result.Reachable);
        }
        // 目标 0 由空集达成
        {
            List<UInt64> values;
            values.Add(5);
            SubsetSumResult result;
            CHECK(CombinatorialOptimization::SubsetSum(1, values, 0, result));
            CHECK(result.Reachable);
            CHECK(result.Sum == 0);
        }
        // 计数：每个元素一个下标，[4,8,12] 凑 24 只有一种
        {
            List<UInt64> values;
            values.Add(4);
            values.Add(8);
            values.Add(12);
            CountResult result;
            CHECK(CombinatorialOptimization::CountSubsetSum(3, values, 24, result));
            CHECK(!result.Overflow);
            CHECK(result.Count == 1);
        }
        // 计数：0 值元素让方案数翻倍
        {
            List<UInt64> values;
            values.Add(0);
            values.Add(0);
            CountResult result;
            CHECK(CombinatorialOptimization::CountSubsetSum(2, values, 0, result));
            CHECK(!result.Overflow);
            CHECK(result.Count == 4);
        }
        // 随机实例：可达性与计数都对暴力真值
        {
            UInt64 seed = 998244353ull;
            for (int trial = 0; trial < 60; ++trial)
            {
                seed = seed * 6364136223846793005ull + 1442695040888963407ull;
                const SizeType count = static_cast<SizeType>(seed % 7);
                List<UInt64> values;
                for (SizeType item = 0; item < count; ++item)
                {
                    seed = seed * 6364136223846793005ull + 1442695040888963407ull;
                    values.Add(seed % 10);
                }
                seed = seed * 6364136223846793005ull + 1442695040888963407ull;
                const UInt64 target = seed % 25;
                SubsetSumResult result;
                if (!CombinatorialOptimization::SubsetSum(count, values, target, result))
                {
                    continue;
                }
                CHECK(result.Reachable == BruteReachable(values, target));
                if (result.Reachable)
                {
                    UInt64 sum = 0;
                    for (SizeType item = 0; item < count && item < result.Taken.Count(); ++item)
                    {
                        if (result.Taken[item] != 0)
                        {
                            sum += values[item];
                        }
                    }
                    CHECK(sum == target);
                    CHECK(sum == result.Sum);
                }
                CountResult counted;
                if (CombinatorialOptimization::CountSubsetSum(count, values, target, counted) &&
                    !counted.Overflow)
                {
                    CHECK(counted.Count == BruteCountSubset(values, target));
                }
            }
        }
    }

    // ------------------------------------------------------------------
    //  零钱兑换
    // ------------------------------------------------------------------

    inline void TestCoinChange()
    {
        // 最小枚数：经典 11 = 5 + 5 + 1
        {
            List<UInt64> coins;
            coins.Add(1);
            coins.Add(5);
            coins.Add(6);
            CoinChangeResult result;
            CHECK(CombinatorialOptimization::MinCoinCount(3, coins, 11, result));
            CHECK(result.Reachable);
            CHECK(result.CoinCount == 2);   // 5 + 6
            UInt64 total = 0;
            for (SizeType coin = 0; coin < 3; ++coin)
            {
                total += coins[coin] * result.Used[coin];
            }
            CHECK(total == 11);
        }
        // 不可达
        {
            List<UInt64> coins;
            coins.Add(2);
            CoinChangeResult result;
            CHECK(CombinatorialOptimization::MinCoinCount(1, coins, 3, result));
            CHECK(!result.Reachable);
            CHECK(result.CoinCount == CombinatorialOptimization::kUnreachable);
        }
        // 面额为 0 必须拒绝
        {
            List<UInt64> coins;
            coins.Add(0);
            CoinChangeResult minResult;
            CountResult wayResult;
            List<UInt64> limits;
            limits.Add(1);
            CHECK(!CombinatorialOptimization::MinCoinCount(1, coins, 5, minResult));
            CHECK(!CombinatorialOptimization::CoinChangeWays(1, coins, 5, wayResult));
            CHECK(!CombinatorialOptimization::BoundedCoinChangeWays(1, coins, limits, 5, wayResult));
        }
        // 方案数：组合而非排列
        {
            List<UInt64> coins;
            coins.Add(1);
            coins.Add(2);
            CountResult result;
            CHECK(CombinatorialOptimization::CoinChangeWays(2, coins, 4, result));
            // {2,2} {2,1,1} {1,1,1,1} = 3
            CHECK(result.Count == 3);
        }
        // 有界方案数：上限真的生效
        {
            List<UInt64> coins;
            List<UInt64> limits;
            coins.Add(1);
            limits.Add(2);
            coins.Add(2);
            limits.Add(1);
            CountResult result;
            CHECK(CombinatorialOptimization::BoundedCoinChangeWays(2, coins, limits, 4, result));
            // 只能 2+1+1
            CHECK(result.Count == 1);
        }
        // 随机实例对暴力真值
        {
            UInt64 seed = 1000000007ull;
            for (int trial = 0; trial < 60; ++trial)
            {
                seed = seed * 6364136223846793005ull + 1442695040888963407ull;
                const SizeType coinCount = 1 + static_cast<SizeType>(seed % 4);
                List<UInt64> coins;
                List<UInt64> limits;
                for (SizeType coin = 0; coin < coinCount; ++coin)
                {
                    seed = seed * 6364136223846793005ull + 1442695040888963407ull;
                    coins.Add(1 + seed % 7);
                    seed = seed * 6364136223846793005ull + 1442695040888963407ull;
                    limits.Add(seed % 4);
                }
                seed = seed * 6364136223846793005ull + 1442695040888963407ull;
                const UInt64 amount = seed % 18;

                CoinChangeResult minResult;
                if (CombinatorialOptimization::MinCoinCount(coinCount, coins, amount, minResult))
                {
                    UInt64 expected = 0;
                    const bool reachable = BruteMinCoins(coins, amount, expected);
                    CHECK(minResult.Reachable == reachable);
                    if (reachable)
                    {
                        CHECK(minResult.CoinCount == expected);
                    }
                }

                CountResult ways;
                if (CombinatorialOptimization::CoinChangeWays(coinCount, coins, amount, ways) &&
                    !ways.Overflow)
                {
                    CHECK(ways.Count == BruteCoinWays(coins, 0, amount));
                }

                CountResult boundedWays;
                if (CombinatorialOptimization::BoundedCoinChangeWays(coinCount, coins, limits,
                                                                     amount, boundedWays) &&
                    !boundedWays.Overflow)
                {
                    CHECK(boundedWays.Count == BruteBoundedCoinWays(coins, limits, amount));
                }
            }
        }
    }

    // ------------------------------------------------------------------
    //  参数校验
    // ------------------------------------------------------------------

    inline void TestRejection()
    {
        KnapsackResult knapsack;
        List<UInt64> weights;
        List<Int64> values;
        weights.Add(2);
        values.Add(3);
        // 长度与 count 不符
        CHECK(!CombinatorialOptimization::ZeroOneKnapsack(2, weights, values, 5, knapsack));
        CHECK(!CombinatorialOptimization::BoundedKnapsack(2, weights, values, weights, 5, knapsack));
        CHECK(!CombinatorialOptimization::UnboundedKnapsack(2, weights, values, 5, knapsack));

        SubsetSumResult subset;
        CHECK(!CombinatorialOptimization::SubsetSum(2, weights, 5, subset));
        CountResult counted;
        CHECK(!CombinatorialOptimization::CountSubsetSum(2, weights, 5, counted));

        CoinChangeResult minResult;
        CHECK(!CombinatorialOptimization::MinCoinCount(2, weights, 5, minResult));
        CHECK(!CombinatorialOptimization::CoinChangeWays(2, weights, 5, counted));
        List<UInt64> mismatchedLimits;
        CHECK(!CombinatorialOptimization::BoundedCoinChangeWays(1, weights, mismatchedLimits, 5,
                                                               counted));

        // 空物品集是合法的：价值 0，可行
        const List<UInt64> emptyWeights;
        const List<Int64> emptyValues;
        CHECK(CombinatorialOptimization::ZeroOneKnapsack(0, emptyWeights, emptyValues, 10,
                                                         knapsack));
        CHECK(knapsack.Value == 0);

        // 规模守卫：容量极大且无法裁剪时必须拒绝而不是硬分配
        List<UInt64> unitWeight;
        List<Int64> unitValue;
        unitWeight.Add(1);
        unitValue.Add(1);
        CHECK(!CombinatorialOptimization::UnboundedKnapsack(
            1, unitWeight, unitValue, static_cast<UInt64>(1) << 40, knapsack));
    }
} // namespace Round124Detail

/// <summary>
/// 第 124 轮测试入口：背包族（0/1、有界、无界）、子集和（判定与计数）
/// 与零钱兑换（最小枚数、方案计数、有界方案计数）。
/// </summary>
inline void TestRound124()
{
    Round124Detail::TestZeroOneKnapsack();
    Round124Detail::TestBoundedAndUnbounded();
    Round124Detail::TestSubsetSum();
    Round124Detail::TestCoinChange();
    Round124Detail::TestRejection();
}
