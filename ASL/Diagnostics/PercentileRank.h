// ASL/Diagnostics/PercentileRank.h
// 有序样本百分位排名
#ifndef ASL_DIAGNOSTICS_PERCENTILERANK_H
#define ASL_DIAGNOSTICS_PERCENTILERANK_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>有序样本百分位排名工具。</summary>
    class PercentileRank final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PercentileRank() = delete;
        /// <summary>计算有序样本中小于等于给定值的元素百分比（0-100）。</summary>
        /// <param name="sorted">升序样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="value">目标值。</param>
        /// <returns>百分位排名；空样本返回 0。</returns>
        [[nodiscard]] static SizeType Percent(const Int32* sorted, SizeType count, Int32 value)
        {
            if (count == 0) { return 0; }
            SizeType le = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (sorted[i] <= value) { ++le; }
                else { break; }
            }
            return le * 100 / count;
        }
    };
}
#endif  // ASL_DIAGNOSTICS_PERCENTILERANK_H
