// ASL/Diagnostics/MetricSummary.h
// 无符号样本概要统计
#ifndef ASL_DIAGNOSTICS_METRICSUMMARY_H
#define ASL_DIAGNOSTICS_METRICSUMMARY_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>无符号样本概要统计工具。</summary>
    class MetricSummary final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MetricSummary() = delete;
        /// <summary>计算无符号 64 位样本的最小值、最大值与总和。</summary>
        /// <param name="samples">样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="minVal">输出最小值。</param>
        /// <param name="maxVal">输出最大值。</param>
        /// <param name="sum">输出总和。</param>
        /// <returns>样本非空返回 true。</returns>
        [[nodiscard]] static bool Compute(const UInt64* samples, SizeType count,
                                          UInt64& minVal, UInt64& maxVal, UInt64& sum)
        {
            if (count == 0) { return false; }
            UInt64 lo = samples[0], hi = samples[0], total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const UInt64 v = samples[i];
                if (v < lo) { lo = v; }
                if (v > hi) { hi = v; }
                total += v;
            }
            minVal = lo; maxVal = hi; sum = total;
            return true;
        }
    };
}
#endif  // ASL_DIAGNOSTICS_METRICSUMMARY_H
