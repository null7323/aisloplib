#pragma once

// ============================================================================
//  Extension/Algorithms/StockTrading.h
//  股票买卖：单次交易、无限次交易、至多 k 次、带冷却、带手续费
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  这是「一维序列上的状态机 DP」的经典家族：同一条价格序列，交易次数限制 /
//  冷却期 / 手续费三个约束各自改变状态转移。库里 `Algorithms/MaxSubarray.h`
//  只回答「最大子段和」，`Mathematics/Optimization.h` 处理连续优化，都没有
//  这一层离散交易模型。本文件把五种常见变体放在一起，统一用整数精确计算。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * 价格按天给出，`prices[i]` 是第 `i` 天的价格；
//  * 每天最多持有一股；买入与卖出各算一次交易，同一笔交易先买后卖；
//  * 「至多 k 次」允许不交易，因此结果不小于 0；
//  * 冷却模式：卖出后的**下一天**不能买入；
//  * 手续费按每笔卖出收取一次，`fee >= 0`；
//  * `count < 2`、`k == 0` 或输入为空时结果均为 0。
//
//  溢出约定
//  --------------------------------------------------------------------------
//  收益按 `Int64` 计算；所有价格、差价与累计收益都应落在 `Int64` 范围内。
//  本文件不做饱和处理。
//
//  复杂度
//  --------------------------------------------------------------------------
//  单次 / 无限次 / 冷却 / 手续费：时间 O(n)、额外空间 O(1)；
//  至多 k 次：时间 O(n·min(k, n/2))、空间 O(min(k, n/2))；
//  `k >= n/2` 时退化为无限次交易，避免无意义的二维表。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <limits>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>股票买卖最大收益求解器。</summary>
    class StockTrading final
    {
    public:
        /// <summary>只允许一次买卖的最大收益。</summary>
        /// <param name="prices">每日价格。</param>
        /// <param name="count">天数。</param>
        /// <returns>最大收益；无法盈利返回 0。</returns>
        [[nodiscard]] static Int64 MaxProfitOneTransaction(const Int64* prices,
                                                           SizeType count) noexcept
        {
            if (prices == nullptr || count < 2)
            {
                return 0;
            }
            Int64 lowest = prices[0];
            Int64 best = 0;
            for (SizeType i = 1; i < count; ++i)
            {
                const Int64 candidate = prices[i] - lowest;
                if (candidate > best)
                {
                    best = candidate;
                }
                if (prices[i] < lowest)
                {
                    lowest = prices[i];
                }
            }
            return best;
        }

        /// <summary>允许任意多次买卖（同一时刻最多持一股）的最大收益。</summary>
        /// <param name="prices">每日价格。</param>
        /// <param name="count">天数。</param>
        /// <returns>所有上涨日差价之和。</returns>
        [[nodiscard]] static Int64 MaxProfitUnlimited(const Int64* prices,
                                                      SizeType count) noexcept
        {
            if (prices == nullptr || count < 2)
            {
                return 0;
            }
            Int64 total = 0;
            for (SizeType i = 1; i < count; ++i)
            {
                if (prices[i] > prices[i - 1])
                {
                    total += prices[i] - prices[i - 1];
                }
            }
            return total;
        }

        /// <summary>至多 k 次买卖的最大收益。</summary>
        /// <param name="prices">每日价格。</param>
        /// <param name="count">天数。</param>
        /// <param name="maxTransactions">交易次数上限。</param>
        /// <returns>最大收益；`k == 0` 或不足两天返回 0。</returns>
        [[nodiscard]] static Int64 MaxProfitAtMostK(const Int64* prices, SizeType count,
                                                    SizeType maxTransactions)
        {
            if (prices == nullptr || count < 2 || maxTransactions == 0)
            {
                return 0;
            }
            const SizeType limit = count / 2;
            if (maxTransactions >= limit)
            {
                return MaxProfitUnlimited(prices, count);
            }

            // buy[t]：已用至多 t 次交易、当前持股的最大现金；
            // sell[t]：已用至多 t 次交易、当前空仓的最大现金。
            const Int64 negative = (std::numeric_limits<Int64>::lowest)() / 2;
            std::vector<Int64> buy(maxTransactions + 1, negative);
            std::vector<Int64> sell(maxTransactions + 1, 0);
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 price = prices[i];
                for (SizeType t = maxTransactions; t >= 1; --t)
                {
                    const Int64 candidateBuy = sell[t - 1] - price;
                    if (candidateBuy > buy[t])
                    {
                        buy[t] = candidateBuy;
                    }
                    const Int64 candidateSell = buy[t] + price;
                    if (candidateSell > sell[t])
                    {
                        sell[t] = candidateSell;
                    }
                }
            }
            return sell[maxTransactions];
        }

        /// <summary>带一天冷却期的最大收益。</summary>
        /// <param name="prices">每日价格。</param>
        /// <param name="count">天数。</param>
        /// <returns>卖出后次日不能买入的最大收益。</returns>
        [[nodiscard]] static Int64 MaxProfitWithCooldown(const Int64* prices,
                                                         SizeType count) noexcept
        {
            if (prices == nullptr || count < 2)
            {
                return 0;
            }
            Int64 hold = -prices[0];
            Int64 sold = 0;
            Int64 rest = 0;
            for (SizeType i = 1; i < count; ++i)
            {
                const Int64 nextHold = (rest - prices[i] > hold) ? rest - prices[i] : hold;
                const Int64 nextSold = hold + prices[i];
                const Int64 nextRest = (sold > rest) ? sold : rest;
                hold = nextHold;
                sold = nextSold;
                rest = nextRest;
            }
            return (sold > rest) ? sold : rest;
        }

        /// <summary>每笔卖出收取固定手续费时的最大收益。</summary>
        /// <param name="prices">每日价格。</param>
        /// <param name="count">天数。</param>
        /// <param name="fee">每笔卖出的手续费，约定不小于 0。</param>
        /// <returns>扣除手续费后的最大收益。</returns>
        [[nodiscard]] static Int64 MaxProfitWithFee(const Int64* prices, SizeType count,
                                                    Int64 fee) noexcept
        {
            if (prices == nullptr || count < 2)
            {
                return 0;
            }
            Int64 cash = 0;
            Int64 hold = -prices[0];
            for (SizeType i = 1; i < count; ++i)
            {
                const Int64 soldToday = hold + prices[i] - fee;
                if (soldToday > cash)
                {
                    cash = soldToday;
                }
                const Int64 boughtToday = cash - prices[i];
                if (boughtToday > hold)
                {
                    hold = boughtToday;
                }
            }
            return cash;
        }
    };
}  // namespace ASL::Algorithms
