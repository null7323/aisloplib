// ASL/Diagnostics/MetricDelta.h
// 计数器样本增量计算
#ifndef ASL_DIAGNOSTICS_METRICDELTA_H
#define ASL_DIAGNOSTICS_METRICDELTA_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>计数器样本增量计算工具。</summary>
    class MetricDelta final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MetricDelta() = delete;
        /// <summary>计算相邻样本之间的非负增量，样本回落时增量记为 0。</summary>
        /// <param name="samples">按时间排列的样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="deltas">输出增量数组，长度至少为 count - 1。</param>
        /// <returns>输出增量个数；样本不足 2 个返回 0。</returns>
        static SizeType Compute(const UInt64* samples, SizeType count, UInt64* deltas)
        {
            if (count <= 1) { return 0; }
            for (SizeType i = 1; i < count; ++i)
            {
                deltas[i - 1] = samples[i] >= samples[i - 1] ? samples[i] - samples[i - 1] : 0;
            }
            return count - 1;
        }
    };
}
#endif  // ASL_DIAGNOSTICS_METRICDELTA_H
