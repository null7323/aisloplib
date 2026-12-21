// ============================================================================
//  ASL/Data/ColumnStats.h
//  整数列基础统计：计数、最小值、最大值、总和与均值
// ============================================================================
#ifndef ASL_DATA_COLUMNSTATS_H
#define ASL_DATA_COLUMNSTATS_H

#include "../Core/Types.h"

namespace ASL::Data
{
    /// <summary>整数列统计摘要。</summary>
    struct ColumnStatsSummary
    {
        /// <summary>有效样本数。</summary>
        SizeType Count = 0;
        /// <summary>最小值。</summary>
        Int64 Min = 0;
        /// <summary>最大值。</summary>
        Int64 Max = 0;
        /// <summary>总和。</summary>
        Int64 Sum = 0;
        /// <summary>算术平均。</summary>
        Float64 Mean = 0.0;
    };

    /// <summary>整数列统计计算工具。</summary>
    class ColumnStats final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ColumnStats() = delete;

        /// <summary>计算整数列统计摘要。</summary>
        /// <param name="data">整数数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>统计摘要；空输入各字段为 0。</returns>
        [[nodiscard]] static ColumnStatsSummary Compute(const Int64* data,
                                                          SizeType count) noexcept
        {
            ColumnStatsSummary summary;
            if (data == nullptr || count == 0) { return summary; }
            summary.Count = count;
            summary.Min = data[0];
            summary.Max = data[0];
            Int64 sum = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 value = data[i];
                if (value < summary.Min) { summary.Min = value; }
                if (value > summary.Max) { summary.Max = value; }
                sum += value;
            }
            summary.Sum = sum;
            summary.Mean = static_cast<Float64>(sum) / static_cast<Float64>(count);
            return summary;
        }
    };
}  // namespace ASL::Data

#endif  // ASL_DATA_COLUMNSTATS_H
