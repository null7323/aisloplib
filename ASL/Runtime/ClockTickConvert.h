// ASL/Runtime/ClockTickConvert.h
// 时钟节拍换算
#ifndef ASL_RUNTIME_CLOCKTICKCONVERT_H
#define ASL_RUNTIME_CLOCKTICKCONVERT_H
#include "../Core/Types.h"
namespace ASL::Runtime
{
    /// <summary>时钟节拍与毫秒/微秒之间的整数换算。</summary>
    /// <remarks>
    /// 换算全程用整数"先除后乘 + 余数补乘"的 muldiv，避免
    /// 先乘后除导致的 64 位溢出，也避免浮点引入的精度抖动。
    /// </remarks>
    class ClockTickConvert final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ClockTickConvert() = delete;
        /// <summary>节拍转毫秒。</summary>
        /// <param name="ticks">节拍数。</param>
        /// <param name="frequency">每秒节拍数（如 10000000 表示 100ns 精度）。</param>
        /// <returns>毫秒数。</returns>
        [[nodiscard]] static UInt64 ToMillis(UInt64 ticks, UInt64 frequency) noexcept
        {
            return MulDiv(ticks, 1000ull, frequency);
        }
        /// <summary>节拍转微秒。</summary>
        /// <param name="ticks">节拍数。</param>
        /// <param name="frequency">每秒节拍数。</param>
        /// <returns>微秒数。</returns>
        [[nodiscard]] static UInt64 ToMicros(UInt64 ticks, UInt64 frequency) noexcept
        {
            return MulDiv(ticks, 1000000ull, frequency);
        }
        /// <summary>毫秒转节拍。</summary>
        /// <param name="millis">毫秒数。</param>
        /// <param name="frequency">每秒节拍数。</param>
        /// <returns>节拍数。</returns>
        [[nodiscard]] static UInt64 FromMillis(UInt64 millis, UInt64 frequency) noexcept
        {
            return MulDiv(millis, frequency, 1000ull);
        }
        /// <summary>通用 muldiv：value * numerator / denominator。</summary>
        /// <param name="value">被乘数。</param>
        /// <param name="numerator">乘数。</param>
        /// <param name="denominator">除数（为 0 返回 0）。</param>
        /// <returns>结果（溢出时饱和到 64 位最大值）。</returns>
        [[nodiscard]] static UInt64 MulDiv(UInt64 value, UInt64 numerator, UInt64 denominator) noexcept
        {
            if (denominator == 0) { return 0; }
            const UInt64 quotient = value / denominator;
            const UInt64 remainder = value % denominator;
            const UInt64 maxValue = ~static_cast<UInt64>(0);
            if (quotient > maxValue / numerator) { return maxValue; }
            const UInt64 base = quotient * numerator;
            const UInt64 extra = (remainder * numerator) / denominator;
            if (base > maxValue - extra) { return maxValue; }
            return base + extra;
        }
        /// <summary>计算两个节拍差对应的毫秒。</summary>
        /// <param name="startTicks">起始节拍。</param>
        /// <param name="endTicks">结束节拍。</param>
        /// <param name="frequency">每秒节拍数。</param>
        /// <returns>毫秒差；end 小于 start 返回 0。</returns>
        [[nodiscard]] static UInt64 ElapsedMillis(UInt64 startTicks, UInt64 endTicks,
                                                  UInt64 frequency) noexcept
        {
            if (endTicks < startTicks) { return 0; }
            return ToMillis(endTicks - startTicks, frequency);
        }
    };
}
#endif  // ASL_RUNTIME_CLOCKTICKCONVERT_H
