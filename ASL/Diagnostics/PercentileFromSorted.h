// ASL/Diagnostics/PercentileFromSorted.h
// 有序样本分位数
#ifndef ASL_DIAGNOSTICS_PERCENTILEFROMSORTED_H
#define ASL_DIAGNOSTICS_PERCENTILEFROMSORTED_H
#include "../Core/Types.h"
namespace ASL::Diagnostics
{
    /// <summary>已排序样本的分位数（线性插值）。</summary>
    /// <remarks>
    /// 采用与常见监控系统一致的线性插值定义：位置 p*(n-1)，
    /// 取相邻两点按小数部分加权，因此不需要复制或再排序样本。
    /// </remarks>
    class PercentileFromSorted final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PercentileFromSorted() = delete;
        /// <summary>计算分位数。</summary>
        /// <param name="sorted">升序样本。</param>
        /// <param name="count">样本数。</param>
        /// <param name="percentile">分位（0-100）。</param>
        /// <returns>分位值；空样本返回 0。</returns>
        [[nodiscard]] static double Value(const double* sorted, SizeType count,
                                          double percentile) noexcept
        {
            if (sorted == nullptr || count == 0) { return 0.0; }
            if (percentile <= 0.0) { return sorted[0]; }
            if (percentile >= 100.0) { return sorted[count - 1]; }
            if (count == 1) { return sorted[0]; }
            const double position = percentile / 100.0 * static_cast<double>(count - 1);
            const SizeType lower = static_cast<SizeType>(position);
            if (lower + 1 >= count) { return sorted[count - 1]; }
            const double fraction = position - static_cast<double>(lower);
            return sorted[lower] + (sorted[lower + 1] - sorted[lower]) * fraction;
        }
        /// <summary>中位数。</summary>
        /// <param name="sorted">升序样本。</param>
        /// <param name="count">样本数。</param>
        /// <returns>中位数。</returns>
        [[nodiscard]] static double Median(const double* sorted, SizeType count) noexcept
        {
            return Value(sorted, count, 50.0);
        }
        /// <summary>四分位距（75% - 25%）。</summary>
        /// <param name="sorted">升序样本。</param>
        /// <param name="count">样本数。</param>
        /// <returns>四分位距。</returns>
        [[nodiscard]] static double InterquartileRange(const double* sorted, SizeType count) noexcept
        {
            return Value(sorted, count, 75.0) - Value(sorted, count, 25.0);
        }
        /// <summary>取指定分位对应的样本下标（不插值）。</summary>
        /// <param name="count">样本数。</param>
        /// <param name="percentile">分位（0-100）。</param>
        /// <returns>下标。</returns>
        [[nodiscard]] static SizeType IndexOf(SizeType count, double percentile) noexcept
        {
            if (count == 0) { return 0; }
            if (percentile <= 0.0) { return 0; }
            if (percentile >= 100.0) { return count - 1; }
            const SizeType index = static_cast<SizeType>(percentile / 100.0
                                                         * static_cast<double>(count - 1));
            return index < count ? index : count - 1;
        }
    };
}
#endif  // ASL_DIAGNOSTICS_PERCENTILEFROMSORTED_H
