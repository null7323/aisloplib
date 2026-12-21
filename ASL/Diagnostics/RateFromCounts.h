// ASL/Diagnostics/RateFromCounts.h
// 计数速率换算
#ifndef ASL_DIAGNOSTICS_RATEFROMCOUNTS_H
#define ASL_DIAGNOSTICS_RATEFROMCOUNTS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>计数速率换算工具。</summary>
    class RateFromCounts final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RateFromCounts() = delete;
        /// <summary>按计数与耗时毫秒换算每秒速率（整数除法）。</summary>
        /// <param name="count">完成的事件数。</param>
        /// <param name="elapsedMillis">经过的毫秒数。</param>
        /// <returns>每秒事件数；耗时为 0 返回 0。</returns>
        [[nodiscard]] static UInt64 Compute(UInt64 count, UInt64 elapsedMillis)
        {
            if (elapsedMillis == 0) { return 0; }
            return count * 1000u / elapsedMillis;
        }
    };
}
#endif  // ASL_DIAGNOSTICS_RATEFROMCOUNTS_H
