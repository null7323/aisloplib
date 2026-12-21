// ============================================================================
//  ASL/Data/RankStats.h
//  最近秩百分位数与中位数（先排序副本后取值）
// ============================================================================
#ifndef ASL_DATA_RANKSTATS_H
#define ASL_DATA_RANKSTATS_H

#include "../Core/Types.h"

#include <algorithm>
#include <vector>

namespace ASL::Data
{
    /// <summary>基于排序的百分位与中位数统计。</summary>
    class RankStats final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RankStats() = delete;

        /// <summary>计算最近秩百分位数。</summary>
        /// <param name="values">样本数组。</param>
        /// <param name="count">样本数。</param>
        /// <param name="percentile">百分位（0..100，越界钳制）。</param>
        /// <param name="result">输出结果。</param>
        /// <returns>样本非空返回 true。</returns>
        [[nodiscard]] static bool NearestRank(const Float64* values, SizeType count,
                                                Float64 percentile, Float64& result)
        {
            if (values == nullptr || count == 0) { return false; }
            if (percentile < 0.0) { percentile = 0.0; }
            if (percentile > 100.0) { percentile = 100.0; }
            std::vector<Float64> sorted(values, values + count);
            std::sort(sorted.begin(), sorted.end());
            SizeType rank = static_cast<SizeType>(percentile * static_cast<Float64>(count) / 100.0);
            if (static_cast<Float64>(rank) * 100.0 < percentile * static_cast<Float64>(count))
            {
                ++rank;
            }
            if (rank == 0) { rank = 1; }
            if (rank > count) { rank = count; }
            result = sorted[rank - 1];
            return true;
        }

        /// <summary>计算中位数（偶数个样本取中间两值平均）。</summary>
        /// <param name="values">样本数组。</param>
        /// <param name="count">样本数。</param>
        /// <param name="result">输出中位数。</param>
        /// <returns>样本非空返回 true。</returns>
        [[nodiscard]] static bool Median(const Float64* values, SizeType count,
                                           Float64& result)
        {
            if (values == nullptr || count == 0) { return false; }
            std::vector<Float64> sorted(values, values + count);
            std::sort(sorted.begin(), sorted.end());
            if ((count & 1u) != 0)
            {
                result = sorted[count / 2];
            }
            else
            {
                result = (sorted[count / 2 - 1] + sorted[count / 2]) * 0.5;
            }
            return true;
        }
    };
}  // namespace ASL::Data

#endif  // ASL_DATA_RANKSTATS_H
