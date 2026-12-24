// ASL/Data/ChiSquareStats.h
// 卡方拟合优度统计量工具
#ifndef ASL_DATA_CHISQUARESTATS_H
#define ASL_DATA_CHISQUARESTATS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>卡方拟合优度统计量工具内核。</summary>
    class ChiSquareStats final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ChiSquareStats() = delete;
        /// <summary>计算 Σ(O-E)²/E。</summary>
        /// <param name="observed">观测频数数组。</param>
        /// <param name="expected">期望频数数组。</param>
        /// <param name="count">类别数。</param>
        /// <param name="chi2">输出卡方统计量。</param>
        /// <returns>期望值全为正返回 true。</returns>
        [[nodiscard]] static bool Statistic(const SizeType* observed, const double* expected, SizeType count, double& chi2)
        {
            if (observed == nullptr || expected == nullptr || count == 0) { return false; }
            double total = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (expected[i] <= 0.0) { return false; }
                const double diff = static_cast<double>(observed[i]) - expected[i];
                total += diff * diff / expected[i];
            }
            chi2 = total;
            return true;
        }
        /// <summary>计算均匀分布下的期望频数（总和为 0 时返回 0）。</summary>
        /// <param name="observed">观测频数。</param>
        /// <param name="count">类别数。</param>
        /// <returns>期望频数。</returns>
        [[nodiscard]] static double UniformExpected(const SizeType* observed, SizeType count) noexcept
        {
            if (count == 0) { return 0.0; }
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i) { total += observed[i]; }
            return static_cast<double>(total) / static_cast<double>(count);
        }
        /// <summary>计算卡方自由度（count-1）。</summary>
        /// <param name="count">类别数。</param>
        /// <returns>自由度。</returns>
        [[nodiscard]] static SizeType DegreesOfFreedom(SizeType count) noexcept
        {
            return (count > 0) ? count - 1 : 0;
        }
    };
}
#endif  // ASL_DATA_CHISQUARESTATS_H
