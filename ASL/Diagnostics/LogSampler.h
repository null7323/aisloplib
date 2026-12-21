// ASL/Diagnostics/LogSampler.h
// 周期日志采样
#ifndef ASL_DIAGNOSTICS_LOGSAMPLER_H
#define ASL_DIAGNOSTICS_LOGSAMPLER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>周期日志采样工具。</summary>
    class LogSampler final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LogSampler() = delete;
        /// <summary>按调用计数每间隔 N 次放行一次日志。</summary>
        /// <param name="counter">调用计数引用，每次调用递增。</param>
        /// <param name="everyN">采样间隔，需大于 0。</param>
        /// <returns>本次应当记录日志返回 true。</returns>
        [[nodiscard]] static bool ShouldLog(SizeType& counter, SizeType everyN)
        {
            if (everyN == 0) { return false; }
            const bool allowed = (counter % everyN) == 0;
            ++counter;
            return allowed;
        }
    };
}
#endif  // ASL_DIAGNOSTICS_LOGSAMPLER_H
