// ASL/Algorithms/StockProfit.h
// 单次买卖最大利润（一次遍历维护最低价）
#ifndef ASL_ALGORITHMS_STOCKPROFIT_H
#define ASL_ALGORITHMS_STOCKPROFIT_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>单次交易最大利润计算。</summary>
    class StockProfit final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StockProfit() = delete;
        /// <summary>计算先买后卖的最大利润（允许不交易为 0）。</summary>
        /// <param name="prices">价格序列。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最大利润；不足两天返回 0。</returns>
        [[nodiscard]] static Int64 MaxProfit(const Int64* prices, SizeType count) noexcept
        {
            if (prices == nullptr || count < 2) { return 0; }
            Int64 lowest = prices[0];
            Int64 best = 0;
            for (SizeType i = 1; i < count; ++i)
            {
                if (prices[i] - lowest > best) { best = prices[i] - lowest; }
                if (prices[i] < lowest) { lowest = prices[i]; }
            }
            return best;
        }
    };
}
#endif  // ASL_ALGORITHMS_STOCKPROFIT_H
