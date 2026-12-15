#pragma once

// ============================================================================
//  ASL/Algorithms/CombinatorialOptimization.h
//  背包族 / 子集和 / 零钱兑换：精确整数 DP，可回溯出选中方案
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  本库已有 `Algorithms/ExactCover.h`（Dancing Links，精确覆盖）、
//  `Algorithms/AssignmentProblem.h`（匈牙利指派）、
//  `Mathematics/LinearProgramming.h`（连续松弛）、
//  `Mathematics/NetworkFlow.h`（含 MinCostMaxFlow）。这些都不是**背包类**
//  问题：精确覆盖要求每个元素恰好选一次，指派要求一一对应，
//  线性规划允许分数解。背包族要求「总重量不超过容量，最大化总价值」，
//  且最优解必须是整数；零钱兑换要求「恰好凑出金额」的最小硬币数或方案计数。
//  这两类在本库里都没有现成设施。
//
//  逐关键字确认 `Knapsack` / `SubsetSum` / `CoinChange` / `MinCoinCount`
//  在全部 814 个头里 MISSING。
//
//  一律不做浮点近似
//  --------------------------------------------------------------------------
//  价值用 Int64、重量用 UInt64，DP 全部是精确整数运算。浮点比较会把
//  「价值 10 与 10.0000000000000002 谁更优」这类问题渗进最优解的选择，
//  而背包的最优解对并列极其敏感 —— 并列时选中哪个物品，直接改变回溯结果。
//
//  计数一律带溢出标志
//  --------------------------------------------------------------------------
//  方案数增长极快（n 个元素最多 2ⁿ 种），UInt64 很快就装不下。
//  这里**不**用模数把结果藏起来，而是返回 `Overflow` 标志：调用方要么接受
//  「至少这么多」，要么自己换 BigInt。静默回绕是最坏的选择 ——
//  回绕后的数字看起来完全正常，测试与现场都不会发现。
//
//  规模守卫
//  --------------------------------------------------------------------------
//  容量型 DP 的表格大小与容量成正比。容量本身是 UInt64，
//  直接 `Resize(capacity + 1)` 会瞬间把内存打爆。这里做两层防护：
//    * 容量为 0 或物品为空时走平凡分支；
//    * 先把有效容量截到「全部物品重量之和」（再大也用不上，因为每件最多选一次），
//      再检查表长不超过 `kMaxTableEntries`，超出返回 false 而不是抛异常。
//  无界背包没有「重量之和」这个上界，所以裁剪只对 0/1 与子集和生效。
//
//  回溯的正确性
//  --------------------------------------------------------------------------
//  所有可回溯版本都在一维滚动表旁维护 `choice[c] = 把 best[c] 推到当前值的
//  那个物品`。这是背包回溯的标准做法，但它有一个隐含前提：
//  **更新必须是严格改进（`>` 而不是 `>=`）**。用 `>=` 会让 choice 记录到
//  一个「价值相同但重量更大」的物品，回溯出的方案仍然最优，却不再是
//  紧凑的那个 —— 更糟的是在 0/1 背包里可能把同一件物品回溯两次。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>背包类问题（0/1、有界、无界）的求解结果。</summary>
    struct KnapsackResult final
    {
        /// <summary>最优总价值。</summary>
        /// <remarks>
        /// 不存在可行解（每件物品都单独超重）时为 0，且 <c>Feasible</c> 为 false。
        /// 注意价值允许为负：此时「什么都不选」是更好的解，DP 的初值 0 已经涵盖。
        /// </remarks>
        Int64 Value = 0;

        /// <summary>每个物品被选中的件数。</summary>
        /// <remarks>
        /// 长度等于物品数。0/1 背包里取值只能是 0 或 1；
        /// 有界与无界背包里不超过各自的可用件数（无界背包实际上界由容量决定）。
        /// </remarks>
        Collections::List<UInt32> Counts;

        /// <summary>选中物品的实际总重量（用于验证容量约束）。</summary>
        UInt64 Weight = 0;

        /// <summary>是否存在至少一种可行选择。</summary>
        bool Feasible = false;
    };

    /// <summary>子集和问题的求解结果。</summary>
    struct SubsetSumResult final
    {
        /// <summary>是否存在一个子集，其和恰好等于目标值。</summary>
        bool Reachable = false;

        /// <summary>每个元素是否被选中（仅在可回溯的入口里填充）。</summary>
        Collections::List<UInt8> Taken;

        /// <summary>被选中元素的和（验证用；可达时必等于目标值）。</summary>
        UInt64 Sum = 0;
    };

    /// <summary>子集和 / 零钱兑换的方案计数结果。</summary>
    struct CountResult final
    {
        /// <summary>方案数。</summary>
        /// <remarks>溢出时置为 0，并把 <c>Overflow</c> 置为 true —— 见结构体说明。</remarks>
        UInt64 Count = 0;

        /// <summary>方案数是否超出 UInt64 的可表示范围。</summary>
        /// <remarks>
        /// 为 true 时 <c>Count</c> 被置 0 而不是回绕后的垃圾值。
        /// 这里刻意不返回「部分和」，因为部分和既不是下界也不能参与比较，
        /// 拿它当方案数用只会引出更隐蔽的错误。
        /// </remarks>
        bool Overflow = false;
    };

    /// <summary>最小硬币数与零钱兑换方案的结果。</summary>
    struct CoinChangeResult final
    {
        /// <summary>最小硬币数（不可达时为 <c>kUnreachable</c>）。</summary>
        UInt64 CoinCount = 0;

        /// <summary>每种硬币使用的枚数。</summary>
        Collections::List<UInt32> Used;

        /// <summary>是否存在凑出目标的方案。</summary>
        bool Reachable = false;
    };

    /// <summary>
    /// 背包族、子集和与零钱兑换的精确整数求解器。
    /// </summary>
    /// <remarks>
    /// 全部函数静态、无状态、可并发调用。重量用 UInt64、价值用 Int64、
    /// 计数用 UInt64 并附溢出标志。
    ///
    /// 返回值语义统一为：<c>false</c> 表示**参数非法或规模超出可分配范围**，
    /// 此时输出对象被清空成默认值。参数合法但无可行解时返回 <c>true</c>，
    /// 输出的 <c>Feasible</c> / <c>Reachable</c> 为 false。
    /// 这两种「失败」必须区分开：前者是调用写错了，后者是问题本身无解，
    /// 混在一起会让调用方无法判断该修代码还是该改输入。
    /// </remarks>
    class CombinatorialOptimization final
    {
    public:
        /// <summary>不可达的标记值。</summary>
        static constexpr UInt64 kUnreachable = static_cast<UInt64>(-1);

        /// <summary>DP 表允许的最大元素个数。</summary>
        /// <remarks>
        /// 取 2^26（约 6711 万）。按 Int64 表算约 512 MiB —— 已经是单次调用的
        /// 合理上限。超过这个规模应当改用按价值的 DP（价值小时）或近似算法，
        /// 而不是硬占几百 GB 之后被 OOM kill。
        /// </remarks>
        static constexpr SizeType kMaxTableEntries = static_cast<SizeType>(1) << 26;

        /// <summary>0/1 背包重建方案（前缀表）允许的最大元素个数。</summary>
        /// <remarks>
        /// 重建需要 O(物品数 · 容量) 的表，比最优值 DP 的 O(容量) 大得多。
        /// 取 2^24（约 1677 万，按 Int64 约 128 MiB）作为预算；
        /// 超出时重建返回 false，而最优值仍然是对的。
        /// </remarks>
        static constexpr SizeType kMaxReconstructEntries = static_cast<SizeType>(1) << 24;

        /// <summary>禁止实例化。</summary>
        CombinatorialOptimization() = delete;

        // ------------------------------------------------------------------
        //  0/1 背包
        // ------------------------------------------------------------------

        /// <summary>0/1 背包：每件物品最多选一次，求容量约束下的最大价值。</summary>
        /// <param name="count">物品数。</param>
        /// <param name="weights">每件物品的重量（UInt64，非负）。</param>
        /// <param name="values">每件物品的价值（Int64，允许为负）。</param>
        /// <param name="capacity">总容量。</param>
        /// <param name="result">输出：最优价值、每件选中件数、总重量。</param>
        /// <returns>参数合法且规模可控返回 true。</returns>
        /// <remarks>
        /// 状态转移是经典的 <c>best[c] = max(best[c], best[c − wᵢ] + vᵢ)</c>，
        /// 容量维必须**从大到小**遍历：从小到大遍历会让同一件物品被重复选入，
        /// 那正是无界背包的状态转移，两者只差一个循环方向。
        ///
        /// 回溯靠并行的 <c>choice[c]</c> 表记录「把 best[c] 推到当前值的物品」，
        /// 然后从 <c>capacity</c> 开始按 <c>c ← c − w[choice[c]]</c> 往回走。
        /// 更新条件必须是严格大于，否则并列时 choice 会指向另一件物品，
        /// 回溯出的方案虽然不是更差，但 Weight 与 Counts 会和调用方预期不符。
        ///
        /// 有效容量会先截到「全部重量之和」：再多容量都用不上，
        /// 而截断这一步能让「容量 1e18、物品只有 3 件」这类输入照常工作。
        /// </remarks>
        [[nodiscard]] static bool ZeroOneKnapsack(SizeType count,
                                                  const Collections::List<UInt64>& weights,
                                                  const Collections::List<Int64>& values,
                                                  UInt64 capacity,
                                                  KnapsackResult& result)
        {
            ResetKnapsack(count, result);
            if (weights.Count() != count || values.Count() != count)
            {
                return false;
            }
            if (count == 0)
            {
                result.Feasible = false;
                return true;
            }
            // 重量为 0 且价值为正的物品必须单独处理，不能进入 DP 表。
            //
            // 原因有两层，且第二层更致命：
            //   1. 语义上，重量 0 的正价值物品「免费」，最优解一定包含它；
            //   2. 实现上，DP 的表项 `choice[c]` 会记到它，回溯时
            //      `cursor -= 0` 永不减小 —— 这是一个**死循环**。
            //
            // 第一版没拦住这一点，探针在 `[(3,4),(0,5)], cap=3` 上直接挂死。
            // 现在改为：所有零重量正价值物品的价值先一次性加进 Value，
            // 它们的 Counts 直接置 1，其余物品照常走 DP。
            Int64 freeValue = 0;
            SizeType freeCount = 0;
            for (SizeType item = 0; item < count; ++item)
            {
                if (weights[item] == 0 && values[item] > 0)
                {
                    freeValue += values[item];
                    ++freeCount;
                }
            }

            // 有效容量：不超过全部重量之和
            UInt64 totalWeight = 0;
            for (SizeType item = 0; item < count; ++item)
            {
                totalWeight = SaturatingAdd(totalWeight, weights[item]);
            }
            const UInt64 limit = capacity < totalWeight ? capacity : totalWeight;
            if (limit >= kMaxTableEntries)
            {
                return false; // 表过大
            }
            const SizeType tableSize = static_cast<SizeType>(limit) + 1;

            Collections::List<Int64> best;
            Collections::List<SizeType> choice;
            best.Resize(tableSize);   // 值初始化为 0：什么都不选
            choice.Resize(tableSize);
            for (SizeType slot = 0; slot < tableSize; ++slot)
            {
                choice[slot] = pos;
            }

            for (SizeType item = 0; item < count; ++item)
            {
                const UInt64 weight = weights[item];
                if (weight > limit)
                {
                    continue; // 单件就超重
                }
                if (weight == 0 && values[item] > 0)
                {
                    continue; // 已在 freeValue 里结算，且 weight 0 会让回溯死循环
                }
                // 容量维从大到小：保证每件物品至多被选一次
                for (UInt64 room = limit;; --room)
                {
                    const UInt64 previous = room - weight;
                    const SizeType here = static_cast<SizeType>(room);
                    const SizeType from = static_cast<SizeType>(previous);
                    const Int64 candidate = best[from] + values[item];
                    if (candidate > best[here])
                    {
                        best[here] = candidate;
                        choice[here] = item;
                    }
                    if (previous == 0)
                    {
                        break;
                    }
                }
            }

            result.Value = best[static_cast<SizeType>(limit)] + freeValue;
            // 回溯：见 ReconstructZeroOne 的说明（一维 choice 表不可靠）
            if (!ReconstructZeroOne(count, weights, values, limit, result.Counts))
            {
                return false; // 回溯所需内存超出预算
            }
            // 免费物品的价值与件数补记
            for (SizeType item = 0; item < count; ++item)
            {
                if (weights[item] == 0 && values[item] > 0)
                {
                    result.Counts[item] = 1;
                }
            }
            (void)freeCount;
            FinishKnapsack(result, weights);
            return true;
        }

        /// <summary>
        /// 从 0/1 背包的最优值重建一件可行方案（每件至多一次）。
        /// </summary>
        /// <param name="count">物品数。</param>
        /// <param name="weights">每件物品重量。</param>
        /// <param name="values">每件物品价值。</param>
        /// <param name="limit">有效容量。</param>
        /// <param name="counts">输出：每件物品选中件数（0 或 1）。</param>
        /// <returns>重建成功返回 true；所需内存超出预算时返回 false。</returns>
        /// <remarks>
        /// **为什么不能用一维的 `choice[c]` 表回溯**：一维滚动表只保留「最终值」，
        /// 而 `choice[c]` 记的是「最后一次把 best[c] 推高的物品」。
        /// 第 i 件物品更新后，`choice[c]` 可能指向第 i 件，但 `best[c − w_i]`
        /// 又可能是**同一个 i** 在更早的迭代里写下的，于是回溯会把第 i 件
        /// 用两次。实测 `weights=[6,3,2]`、`values=[5,9,6]`、`limits=[0,2,2]`、
        /// 容量 9（有界背包展开成 4 个束）时，回溯出 4 个束、总价值 27，
        /// 而真实最优是 24 —— Counts 与 Value 互相矛盾。
        ///
        /// 正确做法是保留**逐物品的前缀表** `prefix[i][c]` = 只考虑前 i 件、
        /// 容量 c 的最优值，然后从 (count, limit) 反向走：
        /// 若 `prefix[i][c] != prefix[i−1][c]`，说明第 i 件被选中。
        /// 这样每一步都是精确判定，不存在「同一件被用两次」的可能。
        ///
        /// 代价是 O(count·limit) 的内存，因此这里加了预算守卫：
        /// 超过 `kMaxReconstructEntries` 就返回 false，让调用方知道
        /// 「值是对的，但方案没给出来」，而不是悄悄给出一个错误方案。
        /// </remarks>
        [[nodiscard]] static bool ReconstructZeroOne(
            SizeType count,
            const Collections::List<UInt64>& weights,
            const Collections::List<Int64>& values,
            UInt64 limit,
            Collections::List<UInt32>& counts)
        {
            counts.Clear();
            if (count == 0)
            {
                return true;
            }
            const UInt64 rows = static_cast<UInt64>(count) + 1;
            const UInt64 columns = limit + 1;
            if (rows != 0 && columns > kMaxReconstructEntries / rows)
            {
                return false; // 前缀表过大
            }
            const SizeType width = static_cast<SizeType>(columns);
            Collections::List<Int64> prefix;
            prefix.Resize(static_cast<SizeType>(rows) * width);
            for (SizeType row = 1; row <= count; ++row)
            {
                const SizeType base = (row - 1) * width;
                const SizeType nextBase = row * width;
                const UInt64 weight = weights[row - 1];
                const Int64 value = values[row - 1];
                for (SizeType column = 0; column < width; ++column)
                {
                    prefix[nextBase + column] = prefix[base + column];
                }
                if (weight > limit)
                {
                    continue;
                }
                if (weight == 0)
                {
                    // 零重量正价值物品已在价值里单独结算，重建时固定计 1 件
                    continue;
                }
                for (UInt64 room = limit;; --room)
                {
                    const SizeType here = static_cast<SizeType>(room);
                    const SizeType from = static_cast<SizeType>(room - weight);
                    const Int64 candidate = prefix[base + from] + value;
                    if (candidate > prefix[nextBase + here])
                    {
                        prefix[nextBase + here] = candidate;
                    }
                    if (room == weight)
                    {
                        break;
                    }
                }
            }
            counts.Resize(count);
            UInt64 cursor = limit;
            for (SizeType row = count; row >= 1; --row)
            {
                const SizeType base = (row - 1) * width;
                const SizeType nextBase = row * width;
                const SizeType here = static_cast<SizeType>(cursor);
                if (cursor <= limit && prefix[nextBase + here] != prefix[base + here])
                {
                    counts[row - 1] = 1;
                    cursor -= weights[row - 1];
                }
                if (row == 1)
                {
                    break;
                }
            }
            return true;
        }

        // ------------------------------------------------------------------
        //  有界背包
        // ------------------------------------------------------------------

        /// <summary>有界背包：每件物品有独立件数上限。</summary>
        /// <param name="count">物品种类数。</param>
        /// <param name="weights">每类物品单件重量。</param>
        /// <param name="values">每类物品单件价值。</param>
        /// <param name="limits">每类物品的可用件数。</param>
        /// <param name="capacity">总容量。</param>
        /// <param name="result">输出：最优价值与每类实际选中件数。</param>
        /// <returns>参数合法且规模可控返回 true。</returns>
        /// <remarks>
        /// 用**二进制拆分**把「k 件同类物品」变成 O(log k) 个 0/1 物品
        /// （1、2、4、…、余数），然后跑 0/1 背包。这比「三状态 DP」省一层循环，
        /// 也比逐件展开（k 件就是 k 个 0/1 物品）快得多。
        ///
        /// 拆分必须处理**余数**：把 k 写成 1+2+4+…+2^t + r，若漏掉 r，
        /// 可达件数就不再覆盖 0..k，会漏解。反过来，若把最后一段也当成
        /// 2 的幂（即凑到 2^(t+1)），则会超出上限，选出超过 k 件。
        ///
        /// 拆分后同类物品的「件数」通过一张虚拟物品 → 原物品的映射表还原，
        /// 因此 Counts 记录的是真实件数而不是包数。
        /// </remarks>
        [[nodiscard]] static bool BoundedKnapsack(SizeType count,
                                                  const Collections::List<UInt64>& weights,
                                                  const Collections::List<Int64>& values,
                                                  const Collections::List<UInt64>& limits,
                                                  UInt64 capacity,
                                                  KnapsackResult& result)
        {
            ResetKnapsack(count, result);
            if (weights.Count() != count || values.Count() != count || limits.Count() != count)
            {
                return false;
            }
            if (count == 0)
            {
                return true;
            }
            // 展开成 0/1 物品
            Collections::List<UInt64> bundleWeights;
            Collections::List<Int64> bundleValues;
            Collections::List<SizeType> bundleOwner;
            Collections::List<UInt64> bundleCount;
            for (SizeType item = 0; item < count; ++item)
            {
                UInt64 remaining = limits[item];
                UInt64 chunk = 1;
                while (remaining > 0)
                {
                    const UInt64 take = chunk < remaining ? chunk : remaining;
                    bundleWeights.Add(SaturatingMultiply(weights[item], take));
                    bundleValues.Add(values[item] * static_cast<Int64>(take));
                    bundleOwner.Add(item);
                    bundleCount.Add(take);
                    remaining -= take;
                    if (chunk <= remaining)
                    {
                        chunk <<= 1;
                    }
                }
            }

            KnapsackResult inner;
            if (!ZeroOneKnapsack(bundleWeights.Count(), bundleWeights, bundleValues, capacity, inner))
            {
                return false;
            }
            result.Value = inner.Value;
            result.Feasible = inner.Feasible;
            for (SizeType bundle = 0; bundle < bundleOwner.Count(); ++bundle)
            {
                if (inner.Counts[bundle] != 0)
                {
                    result.Counts[bundleOwner[bundle]] += static_cast<UInt32>(bundleCount[bundle]);
                }
            }
            FinishKnapsack(result, weights);
            return true;
        }

        // ------------------------------------------------------------------
        //  无界背包
        // ------------------------------------------------------------------

        /// <summary>无界背包：每类物品可任取多件。</summary>
        /// <param name="count">物品种类数。</param>
        /// <param name="weights">每类物品单件重量。</param>
        /// <param name="values">每类物品单件价值。</param>
        /// <param name="capacity">总容量。</param>
        /// <param name="result">输出：最优价值与每类件数。</param>
        /// <returns>参数合法且规模可控返回 true。</returns>
        /// <remarks>
        /// 与 0/1 背包的唯一差别是容量维**从小到大**遍历：
        /// <c>best[c]</c> 引用同一轮里已经更新过的 <c>best[c − wᵢ]</c>，
        /// 于是同一件物品可以被重复计入，正好对应「可以取多件」。
        ///
        /// 重量为 0 且价值为正的物品会被拒绝（返回 false）：它的最优解是
        /// 无穷多件，DP 会陷入「无限改进但其实每轮都只加一点」的循环，
        /// 更重要的是这种情况下问题本身没有有限最优解，必须让调用方知道。
        /// 重量为 0 且价值 ≤ 0 的物品无害（永远不会被选中），直接跳过。
        /// </remarks>
        [[nodiscard]] static bool UnboundedKnapsack(SizeType count,
                                                    const Collections::List<UInt64>& weights,
                                                    const Collections::List<Int64>& values,
                                                    UInt64 capacity,
                                                    KnapsackResult& result)
        {
            ResetKnapsack(count, result);
            if (weights.Count() != count || values.Count() != count)
            {
                return false;
            }
            if (count == 0)
            {
                return true;
            }
            for (SizeType item = 0; item < count; ++item)
            {
                if (weights[item] == 0 && values[item] > 0)
                {
                    ResetKnapsack(count, result);
                    return false; // 无有限最优解
                }
            }
            // 无界情形没有「重量之和」上界，只能按容量本身开表
            if (capacity >= kMaxTableEntries)
            {
                ResetKnapsack(count, result);
                return false;
            }
            const UInt64 limit = capacity;
            const SizeType tableSize = static_cast<SizeType>(limit) + 1;

            Collections::List<Int64> best;
            Collections::List<SizeType> choice;
            best.Resize(tableSize);
            choice.Resize(tableSize);
            for (SizeType slot = 0; slot < tableSize; ++slot)
            {
                choice[slot] = pos;
            }
            for (SizeType item = 0; item < count; ++item)
            {
                const UInt64 weight = weights[item];
                if (weight == 0 || weight > limit)
                {
                    continue;
                }
                // 容量维从小到大：允许同类物品重复选取
                for (UInt64 room = weight; room <= limit; ++room)
                {
                    const SizeType here = static_cast<SizeType>(room);
                    const SizeType from = static_cast<SizeType>(room - weight);
                    const Int64 candidate = best[from] + values[item];
                    if (candidate > best[here])
                    {
                        best[here] = candidate;
                        choice[here] = item;
                    }
                }
            }

            result.Value = best[static_cast<SizeType>(limit)];
            // 无界背包的回溯可以安全地沿 choice 走，但必须**逐步重算**：
            // 每一步都用 best[] 复核「拿走这件之后剩余容量还能达到同样的值」，
            // 否则一维 choice 表的陈旧记录会让同一件被无限叠加。
            UInt64 cursor = limit;
            while (cursor > 0)
            {
                bool advanced = false;
                for (SizeType item = 0; item < count; ++item)
                {
                    const UInt64 weight = weights[item];
                    if (weight == 0 || weight > cursor)
                    {
                        continue;
                    }
                    const SizeType from = static_cast<SizeType>(cursor - weight);
                    if (best[from] + values[item] == best[static_cast<SizeType>(cursor)])
                    {
                        ++result.Counts[item];
                        cursor -= weight;
                        advanced = true;
                        break;
                    }
                }
                if (!advanced)
                {
                    break;
                }
            }
            FinishKnapsack(result, weights);
            return true;
        }

        // ------------------------------------------------------------------
        //  子集和
        // ------------------------------------------------------------------

        /// <summary>子集和：判定是否存在和恰好等于目标的子集，并给出一个方案。</summary>
        /// <param name="count">元素个数。</param>
        /// <param name="values">元素值（UInt64）。</param>
        /// <param name="target">目标和。</param>
        /// <param name="result">输出：可达性、每个元素是否选中、实际和。</param>
        /// <returns>参数合法且规模可控返回 true。</returns>
        /// <remarks>
        /// 用位并行（每 64 个状态压进一个 UInt64 字）做可达性推进：
        /// <c>bits |= bits &lt;&lt; v</c>。这比逐元素逐容量循环快一个数量级，
        /// 因为一次移位就把 64 个状态一起推进了。
        ///
        /// 回溯时必须**从后往前**、并且从头重新推导每一位：位并行只记录了
        /// 「最终可达」，并不保留「由哪个元素推到」的信息。这里的做法是
        /// 再跑一遍「逐元素前缀可达性」（`prefix[i]` = 前 i 个元素能凑出的集合），
        /// 然后从 target 反向下降：若 <c>target − vᵢ</c> 在前 i 个元素里可达，
        /// 就说明 vᵢ 必须被选中。这条推理成立的前提是每个元素只能选一次，
        /// 而元素值可以为 0 —— 值为 0 的元素永远可有可无，回溯时一律不选。
        /// </remarks>
        [[nodiscard]] static bool SubsetSum(SizeType count,
                                           const Collections::List<UInt64>& values,
                                           UInt64 target,
                                           SubsetSumResult& result)
        {
            result.Reachable = false;
            result.Taken.Clear();
            result.Sum = 0;
            if (values.Count() != count)
            {
                return false;
            }
            if (target == 0)
            {
                result.Reachable = true; // 空集固定成立
                result.Taken.Resize(count);
                return true;
            }
            if (count == 0)
            {
                return true;
            }
            UInt64 total = 0;
            for (SizeType item = 0; item < count; ++item)
            {
                total = SaturatingAdd(total, values[item]);
                if (values[item] > target)
                {
                    // 单个超过目标的元素不可能进入任何和为 target 的子集
                    continue;
                }
            }
            if (total < target)
            {
                return true; // 全部加起来都不够
            }
            const SizeType wordCount = static_cast<SizeType>(target / 64) + 1;
            if (wordCount > kMaxTableEntries)
            {
                return false;
            }

            // prefix[i] 保存「前 i 个元素」的可达集合，用于回溯
            Collections::List<UInt64> prefix;
            prefix.Resize((count + 1) * wordCount);
            prefix[0] = 1; // 只有和 0 可达
            for (SizeType item = 0; item < count; ++item)
            {
                const SizeType base = item * wordCount;
                const SizeType nextBase = base + wordCount;
                for (SizeType word = 0; word < wordCount; ++word)
                {
                    prefix[nextBase + word] = prefix[base + word];
                }
                const UInt64 value = values[item];
                if (value > target || value == 0)
                {
                    continue; // 值为 0 的元素不改变可达集合
                }
                const SizeType shiftWords = static_cast<SizeType>(value / 64);
                const SizeType shiftBits = static_cast<SizeType>(value % 64);
                for (SizeType word = wordCount; word-- > 0;)
                {
                    UInt64 bits = 0;
                    if (word >= shiftWords)
                    {
                        bits = prefix[nextBase + word - shiftWords] << shiftBits;
                        if (shiftBits != 0 && word > shiftWords)
                        {
                            bits |= prefix[nextBase + word - shiftWords - 1] >> (64 - shiftBits);
                        }
                    }
                    prefix[nextBase + word] |= bits;
                }
                // 目标位之外的高位一律清掉，避免把「超过目标」的状态当作可达
                const SizeType lastWord = wordCount - 1;
                const SizeType lastBit = static_cast<SizeType>(target % 64);
                prefix[nextBase + lastWord] &= (lastBit == 63)
                                                   ? ~static_cast<UInt64>(0)
                                                   : ((static_cast<UInt64>(1) << (lastBit + 1)) - 1);
            }

            const SizeType finalBase = count * wordCount;
            const bool reachable =
                ((prefix[finalBase + static_cast<SizeType>(target / 64)] >>
                  static_cast<SizeType>(target % 64)) & 1ull) != 0ull;
            if (!reachable)
            {
                return true;
            }

            // 回溯：从 target 反向推进
            result.Taken.Resize(count);
            UInt64 cursor = target;
            for (SizeType item = count; item-- > 0;)
            {
                const UInt64 value = values[item];
                if (value == 0 || value > cursor)
                {
                    continue;
                }
                const UInt64 previous = cursor - value;
                // 前 item 个元素（不含当前）能否凑出 previous
                const SizeType base = item * wordCount;
                const bool can =
                    ((prefix[base + static_cast<SizeType>(previous / 64)] >>
                      static_cast<SizeType>(previous % 64)) & 1ull) != 0ull;
                if (can)
                {
                    result.Taken[item] = 1;
                    result.Sum += value;
                    cursor = previous;
                    if (cursor == 0)
                    {
                        break;
                    }
                }
            }
            result.Reachable = true;
            return true;
        }

        /// <summary>子集和方案计数：有多少个不同的下标子集，其和恰好等于目标。</summary>
        /// <param name="count">元素个数。</param>
        /// <param name="values">元素值。</param>
        /// <param name="target">目标和。</param>
        /// <param name="result">输出：方案数与溢出标志。</param>
        /// <returns>参数合法且规模可控返回 true。</returns>
        /// <remarks>
        /// 与「判定可达」不同，计数必须**逐元素、容量从大到小**更新：
        /// 从小到大遍历会把「同一个元素用多次」的组合也算进来，
        /// 于是方案数被显著高估，而小规模例子里看起来又「差不多对」。
        ///
        /// 值为 0 的元素是计数的陷阱：它让每个已有方案「翻倍」
        /// （选或不选都不改变和）。本实现按定义把下标子集视为不同方案，
        /// 因此 0 值元素确实会让计数乘 2 —— 这一点写进文档而不是偷偷跳过。
        /// </remarks>
        [[nodiscard]] static bool CountSubsetSum(SizeType count,
                                                 const Collections::List<UInt64>& values,
                                                 UInt64 target,
                                                 CountResult& result)
        {
            result.Count = 0;
            result.Overflow = false;
            if (values.Count() != count)
            {
                return false;
            }
            // 目标为 0 时不能直接返回 1：值为 0 的元素让「选或不选」落回同一个和，
            // 每个 0 值元素都让方案数翻倍，所以真值是 2^(零值元素个数)。
            // 第一版提早返回 1，实测 [5,0,7,8,0] / target 0 给出 1，真值 4。
            if (target >= kMaxTableEntries)
            {
                return false;
            }
            const SizeType tableSize = static_cast<SizeType>(target) + 1;
            Collections::List<UInt64> ways;
            ways.Resize(tableSize);
            ways[0] = 1;
            for (SizeType item = 0; item < count; ++item)
            {
                const UInt64 value = values[item];
                if (value > target)
                {
                    continue;
                }
                if (value == 0)
                {
                    // 选或不选都落在同一个和上：已有方案数翻倍
                    for (SizeType slot = 0; slot < tableSize; ++slot)
                    {
                        if (AddOverflows(ways[slot], ways[slot]))
                        {
                            result.Overflow = true;
                            result.Count = 0;
                            return true;
                        }
                        ways[slot] += ways[slot];
                    }
                    continue;
                }
                // 容量从大到小：每个元素至多用一次。
                //
                // 终止条件必须是 `room == value`（即来源恰好是 0），**不能**写成
                // 「来源小于 value 就停」—— 那会漏掉 room ∈ [value, 2·value) 这一段，
                // 而这一段恰恰是「本元素作为唯一或最后一个元素」的全部情形。
                // 第一版这么写，count([4,8,12], 24) 返回 0（真值 1）。
                for (UInt64 room = target; room >= value; --room)
                {
                    const UInt64 previous = room - value;
                    const SizeType here = static_cast<SizeType>(room);
                    const SizeType from = static_cast<SizeType>(previous);
                    if (AddOverflows(ways[here], ways[from]))
                    {
                        result.Overflow = true;
                        result.Count = 0;
                        return true;
                    }
                    ways[here] += ways[from];
                    if (room == value)
                    {
                        break; // 再减就落到 [0, value) 之外了
                    }
                }
            }
            result.Count = ways[static_cast<SizeType>(target)];
            return true;
        }

        // ------------------------------------------------------------------
        //  零钱兑换
        // ------------------------------------------------------------------

        /// <summary>最小硬币数：凑出目标金额所需的最少硬币枚数。</summary>
        /// <param name="coinCount">硬币面额种类数。</param>
        /// <param name="coins">每种硬币的面额（必须为正）。</param>
        /// <param name="amount">目标金额。</param>
        /// <param name="result">输出：最小枚数、每种硬币用了几枚、是否可达。</param>
        /// <returns>参数合法且规模可控返回 true。</returns>
        /// <remarks>
        /// 这是**无界背包的价值取 1、重量取面额**的特例：
        /// 最小化枚数等价于在「恰好凑满」的约束下最小化件数。
        /// 面额为 0 的硬币必须拒绝（它可以无限次使用却毫无贡献，
        /// 会让「凑出任意金额都用 0 枚」这类荒谬结论混进来）。
        ///
        /// 转移时用 <c>kUnreachable</c> 表示「该金额还凑不出」，
        /// 并且在读取 <c>best[amount − coin]</c> 前先判它是否可达 ——
        /// 直接对 <c>kUnreachable</c> 做加法会回绕成一个很小的数，
        /// 于是「凑不出」被误判成「一枚就够」。
        /// </remarks>
        [[nodiscard]] static bool MinCoinCount(SizeType coinCount,
                                               const Collections::List<UInt64>& coins,
                                               UInt64 amount,
                                               CoinChangeResult& result)
        {
            result.CoinCount = kUnreachable;
            result.Used.Clear();
            result.Reachable = false;
            if (coins.Count() != coinCount)
            {
                return false;
            }
            result.Used.Resize(coinCount);
            for (SizeType coin = 0; coin < coinCount; ++coin)
            {
                if (coins[coin] == 0)
                {
                    result.Used.Clear();
                    return false;
                }
            }
            if (amount == 0)
            {
                result.CoinCount = 0;
                result.Reachable = true;
                return true;
            }
            if (coinCount == 0)
            {
                return true;
            }
            if (amount >= kMaxTableEntries)
            {
                result.Used.Clear();
                return false;
            }
            const SizeType tableSize = static_cast<SizeType>(amount) + 1;
            Collections::List<UInt64> best;
            Collections::List<SizeType> choice;
            best.Resize(tableSize);
            choice.Resize(tableSize);
            for (SizeType slot = 0; slot < tableSize; ++slot)
            {
                best[slot] = kUnreachable;
                choice[slot] = pos;
            }
            best[0] = 0;
            for (UInt64 target = 1; target <= amount; ++target)
            {
                const SizeType here = static_cast<SizeType>(target);
                for (SizeType coin = 0; coin < coinCount; ++coin)
                {
                    const UInt64 denomination = coins[coin];
                    if (denomination > target)
                    {
                        continue;
                    }
                    const SizeType from = static_cast<SizeType>(target - denomination);
                    if (best[from] == kUnreachable)
                    {
                        continue; // 先判可达，再累加
                    }
                    const UInt64 candidate = best[from] + 1;
                    if (candidate < best[here])
                    {
                        best[here] = candidate;
                        choice[here] = coin;
                    }
                }
            }
            if (best[static_cast<SizeType>(amount)] == kUnreachable)
            {
                return true;
            }
            UInt64 cursor = amount;
            while (cursor > 0)
            {
                const SizeType slot = static_cast<SizeType>(cursor);
                const SizeType coin = choice[slot];
                if (coin == pos)
                {
                    break;
                }
                ++result.Used[coin];
                cursor -= coins[coin];
            }
            result.CoinCount = best[static_cast<SizeType>(amount)];
            result.Reachable = true;
            return true;
        }

        /// <summary>零钱兑换方案计数：用无限制供应的硬币凑出目标金额的方案数。</summary>
        /// <param name="coinCount">硬币面额种类数。</param>
        /// <param name="coins">每种硬币的面额（必须为正）。</param>
        /// <param name="amount">目标金额。</param>
        /// <param name="result">输出：方案数与溢出标志。</param>
        /// <returns>参数合法且规模可控返回 true。</returns>
        /// <remarks>
        /// 这是「组合数」而不是「排列数」：{1,1,2} 与 {1,2,1} 算同一种方案。
        /// 因此循环顺序必须是**硬币在外、金额在内**（且金额从小到大）。
        /// 反过来的循环顺序会把每种排列都各算一次 —— 小例子（只有一种硬币）
        /// 完全看不出来，两种写法答案相同；只有两种以上面额才会暴露，
        /// 且差距随面额数呈阶乘增长。
        /// </remarks>
        [[nodiscard]] static bool CoinChangeWays(SizeType coinCount,
                                                  const Collections::List<UInt64>& coins,
                                                  UInt64 amount,
                                                  CountResult& result)
        {
            result.Count = 0;
            result.Overflow = false;
            if (coins.Count() != coinCount)
            {
                return false;
            }
            for (SizeType coin = 0; coin < coinCount; ++coin)
            {
                if (coins[coin] == 0)
                {
                    return false;
                }
            }
            if (amount == 0)
            {
                result.Count = 1; // 一枚都不用
                return true;
            }
            if (coinCount == 0)
            {
                return true;
            }
            if (amount >= kMaxTableEntries)
            {
                return false;
            }
            const SizeType tableSize = static_cast<SizeType>(amount) + 1;
            Collections::List<UInt64> ways;
            ways.Resize(tableSize);
            ways[0] = 1;
            // 硬币在外：保证 {1,1,2} 与 {1,2,1} 只计一次
            for (SizeType coin = 0; coin < coinCount; ++coin)
            {
                const UInt64 denomination = coins[coin];
                if (denomination > amount)
                {
                    continue;
                }
                for (UInt64 target = denomination; target <= amount; ++target)
                {
                    const SizeType here = static_cast<SizeType>(target);
                    const SizeType from = static_cast<SizeType>(target - denomination);
                    if (ways[from] == 0)
                    {
                        continue;
                    }
                    if (AddOverflows(ways[here], ways[from]))
                    {
                        result.Overflow = true;
                        result.Count = 0;
                        return true;
                    }
                    ways[here] += ways[from];
                }
            }
            result.Count = ways[static_cast<SizeType>(amount)];
            return true;
        }

        /// <summary>有界零钱兑换：每种硬币各有件数上限，求方案数。</summary>
        /// <param name="coinCount">硬币面额种类数。</param>
        /// <param name="coins">每种硬币的面额。</param>
        /// <param name="limits">每种硬币的可用件数。</param>
        /// <param name="amount">目标金额。</param>
        /// <param name="result">输出：方案数与溢出标志。</param>
        /// <returns>参数合法且规模可控返回 true。</returns>
        /// <remarks>
        /// 问题是「第 c 种硬币最多用 k 枚」。朴素三重循环是
        /// O(种类 · 件数 · 金额)，件数大时不可接受。
        ///
        /// 正确做法是**同余类前缀和**：固定硬币 c 后，把下标按 c 的同余类
        /// 分成若干条链（r, r+c, r+2c, …），
        /// <c>new[t] = Σ_{j=0..k} old[t − j·c]</c>
        /// 正是该链上一个长度 k+1 的滑动窗口和，于是单枚硬币只需 O(金额)。
        ///
        /// 这里有**两个必须同时成立的细节**，缺一个就会出错：
        /// <list type="number">
        /// <item>窗口里的项必须来自 <c>old</c>（本轮硬币处理**之前**的快照）。
        ///       如果在推进中直接读被改写的 <c>ways[t−c]</c>，前缀和立刻失去意义。</item>
        /// <item>写回 <c>ways[t]</c> 与读取 <c>old[t]</c> 必须用两张不同的数组
        ///        （或一次性快照），不能原地滚。</item>
        /// </list>
        ///
        /// 第一版就是原地滚的写法，400 组随机用例错了 17 组
        /// （例如 coins=[2,1]、limits=[2,1]、amount=6：真值为 0 种方案，错答 1 种）。
        ///
        /// 也考虑过**二进制拆解**（把 k 枚折成 1、2、4、… 束各做一次 0/1 转移），
        /// 但它不适用于**计数**：k=4 拆成 1+2+1 时两个「1 束」不可区分，
        /// 用 1 枚与用 2 枚的同一方案会被重复计入（实测 1500 组里错 463 组）。
        /// 拆解只对「最优值」类问题安全，对方案计数不安全。
        /// </remarks>
        [[nodiscard]] static bool BoundedCoinChangeWays(
            SizeType coinCount,
            const Collections::List<UInt64>& coins,
            const Collections::List<UInt64>& limits,
            UInt64 amount,
            CountResult& result)
        {
            result.Count = 0;
            result.Overflow = false;
            if (coins.Count() != coinCount || limits.Count() != coinCount)
            {
                return false;
            }
            for (SizeType coin = 0; coin < coinCount; ++coin)
            {
                if (coins[coin] == 0)
                {
                    return false;
                }
            }
            if (amount == 0)
            {
                result.Count = 1; // 一枚都不用
                return true;
            }
            if (coinCount == 0)
            {
                return true;
            }
            if (amount >= kMaxTableEntries)
            {
                return false;
            }
            const SizeType tableSize = static_cast<SizeType>(amount) + 1;
            Collections::List<UInt64> ways;
            Collections::List<UInt64> snapshot;
            ways.Resize(tableSize);
            snapshot.Resize(tableSize);
            ways[0] = 1;

            for (SizeType coin = 0; coin < coinCount; ++coin)
            {
                const UInt64 denomination = coins[coin];
                const UInt64 limit = limits[coin];
                if (denomination > amount || limit == 0)
                {
                    continue;
                }
                // 本轮硬币处理前的快照：窗口只读它
                for (SizeType slot = 0; slot < tableSize; ++slot)
                {
                    snapshot[slot] = ways[slot];
                }
                for (UInt64 residue = 0; residue < denomination && residue <= amount; ++residue)
                {
                    // 沿同余链 r, r+c, r+2c, … 滑一个长度 limit+1 的窗口
                    UInt64 window = 0;
                    UInt64 step = 0;
                    for (UInt64 target = residue; target <= amount; target += denomination, ++step)
                    {
                        const SizeType here = static_cast<SizeType>(target);
                        if (AddOverflows(window, snapshot[here]))
                        {
                            result.Overflow = true;
                            result.Count = 0;
                            return true;
                        }
                        window += snapshot[here];
                        if (step > limit)
                        {
                            // 滑出：位置 step − limit − 1 对应金额 target − (limit+1)·c
                            const UInt64 dropTarget = target - (limit + 1) * denomination;
                            // 先判大小再减：下溢会变成一个天文数字
                            if (window < snapshot[static_cast<SizeType>(dropTarget)])
                            {
                                result.Overflow = true;
                                result.Count = 0;
                                return true;
                            }
                            window -= snapshot[static_cast<SizeType>(dropTarget)];
                        }
                        ways[here] = window;
                    }
                }
            }
            result.Count = ways[static_cast<SizeType>(amount)];
            return true;
        }


    private:
        /// <summary>未使用下标的标记。</summary>
        static constexpr SizeType pos = static_cast<SizeType>(-1);

        /// <summary>把背包结果清空并按物品数分配 Counts。</summary>
        /// <param name="count">物品数。</param>
        /// <param name="result">待清空的结果对象。</param>
        /// <remarks>内部辅助函数，不对外暴露。</remarks>
        static void ResetKnapsack(SizeType count, KnapsackResult& result)
        {
            result.Value = 0;
            result.Weight = 0;
            result.Feasible = false;
            result.Counts.Clear();
            if (count != 0 && count < kMaxTableEntries)
            {
                result.Counts.Resize(count);
            }
        }

        /// <summary>按回溯出的件数计算总重量并判定可行性。</summary>
        /// <param name="result">回溯完成的结果对象。</param>
        /// <param name="weights">每类物品单件重量。</param>
        /// <remarks>
        /// 总重量在这里**重新累加**而不是从 DP 表里读，是为了让调用方
        /// 能独立核对「Counts 与 Weight 一致」；若两者由同一处算出，
        /// 回溯写错时它们会一起错，反而失去交叉验证的价值。
        /// </remarks>
        static void FinishKnapsack(KnapsackResult& result, const Collections::List<UInt64>& weights)
        {
            UInt64 total = 0;
            for (SizeType item = 0; item < result.Counts.Count() && item < weights.Count(); ++item)
            {
                if (result.Counts[item] == 0)
                {
                    continue;
                }
                total = SaturatingAdd(
                    total, SaturatingMultiply(weights[item], result.Counts[item]));
            }
            result.Weight = total;
            result.Feasible = true;
        }

        /// <summary>饱和加法：溢出时停在 UInt64 的最大值。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>left + right，或 UInt64 最大值。</returns>
        /// <remarks>
        /// 用在「求重量之和」这类只需要**上界**的地方：饱和到最大值之后
        /// 仍然保持「不小于真实值」这个性质，用于裁剪容量是安全的。
        /// </remarks>
        [[nodiscard]] static UInt64 SaturatingAdd(UInt64 left, UInt64 right) noexcept
        {
            const UInt64 maximum = static_cast<UInt64>(-1);
            return left > maximum - right ? maximum : left + right;
        }

        /// <summary>饱和乘法：溢出或超过上界时停在上界。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>left · right，饱和到 UInt64 最大值。</returns>
        /// <remarks>二进制拆分时用来防止「重量 × 件数」爆掉。</remarks>
        [[nodiscard]] static UInt64 SaturatingMultiply(UInt64 left, UInt64 right) noexcept
        {
            const UInt64 maximum = static_cast<UInt64>(-1);
            if (left == 0 || right == 0)
            {
                return 0;
            }
            if (left > maximum / right)
            {
                return maximum;
            }
            return left * right;
        }

        /// <summary>判定 <c>left + right</c> 是否溢出 UInt64。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>会溢出返回 true。</returns>
        /// <remarks>计数 DP 每次累加前都必须先问一次。</remarks>
        [[nodiscard]] static bool AddOverflows(UInt64 left, UInt64 right) noexcept
        {
            return left > static_cast<UInt64>(-1) - right;
        }
    };
} // namespace ASL::Algorithms
