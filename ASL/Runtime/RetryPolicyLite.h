// ASL/Runtime/RetryPolicyLite.h
// 有限次重试策略轻量工具
#ifndef ASL_RUNTIME_RETRYPOLICYLITE_H
#define ASL_RUNTIME_RETRYPOLICYLITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>有限次重试策略轻量工具内核。</summary>
    class RetryPolicyLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RetryPolicyLite() = delete;
        /// <summary>判断是否允许下一次重试。</summary>
        /// <param name="attempt">已尝试次数（从 0 开始）。</param>
        /// <param name="maxAttempts">最大尝试次数。</param>
        /// <returns>可重试返回 true。</returns>
        [[nodiscard]] static bool ShouldRetry(UInt32 attempt, UInt32 maxAttempts) noexcept
        {
            return attempt + 1u < maxAttempts;
        }
        /// <summary>按指数退避计算本次等待毫秒数。</summary>
        /// <param name="attempt">已失败次数。</param>
        /// <param name="base">基准毫秒。</param>
        /// <param name="cap">上限毫秒。</param>
        /// <returns>等待毫秒数。</returns>
        [[nodiscard]] static UInt32 BackoffMillis(UInt32 attempt, UInt32 base, UInt32 cap) noexcept
        {
            if (base == 0 || cap < base) { return 0; }
            UInt64 value = base;
            for (UInt32 i = 0; i < attempt && value < cap; ++i)
            {
                value *= 2ull;
            }
            return static_cast<UInt32>(value > cap ? cap : value);
        }
        /// <summary>在指数退避上叠加确定性抖动（不超出上限）。</summary>
        /// <param name="attempt">已失败次数。</param>
        /// <param name="base">基准毫秒。</param>
        /// <param name="cap">上限毫秒。</param>
        /// <param name="salt">扰动盐。</param>
        /// <returns>等待毫秒数。</returns>
        [[nodiscard]] static UInt32 JitteredBackoff(UInt32 attempt, UInt32 base, UInt32 cap, UInt32 salt) noexcept
        {
            const UInt32 value = BackoffMillis(attempt, base, cap);
            if (value == 0) { return 0; }
            UInt32 x = salt * 2654435761u + attempt * 40503u;
            const UInt32 ratio = (x >> 24) & 0x1Fu;
            return (value * (100u + ratio)) / 128u > cap ? cap : (value * (100u + ratio)) / 128u;
        }
    };
}
#endif  // ASL_RUNTIME_RETRYPOLICYLITE_H
