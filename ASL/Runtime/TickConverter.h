// ASL/Runtime/TickConverter.h
// 计时 tick 单位换算
#ifndef ASL_RUNTIME_TICKCONVERTER_H
#define ASL_RUNTIME_TICKCONVERTER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>计时 tick 单位换算工具。</summary>
    class TickConverter final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TickConverter() = delete;
        /// <summary>在两种频率之间换算 tick 数（向下取整）。</summary>
        /// <param name="ticks">源 tick 数。</param>
        /// <param name="fromFrequency">源频率，需大于 0。</param>
        /// <param name="toFrequency">目标频率。</param>
        /// <param name="result">输出目标 tick 数。</param>
        /// <returns>源频率非零且中间乘积不溢出返回 true。</returns>
        [[nodiscard]] static bool Convert(UInt64 ticks, UInt64 fromFrequency, UInt64 toFrequency,
                                            UInt64& result) noexcept
        {
            result = 0;
            if (fromFrequency == 0 || toFrequency == 0) { return false; }
            if (ticks > 0xFFFFFFFFFFFFFFFFull / toFrequency) { return false; }
            result = ticks * toFrequency / fromFrequency;
            return true;
        }
        /// <summary>把 tick 换算为纳秒。</summary>
        /// <param name="ticks">tick 数。</param>
        /// <param name="frequency">每秒 tick 数。</param>
        /// <param name="nanos">输出纳秒数。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool ToNanos(UInt64 ticks, UInt64 frequency, UInt64& nanos) noexcept
        {
            return Convert(ticks, frequency, 1000000000ull, nanos);
        }
        /// <summary>把 tick 换算为微秒。</summary>
        /// <param name="ticks">tick 数。</param>
        /// <param name="frequency">每秒 tick 数。</param>
        /// <param name="micros">输出微秒数。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool ToMicros(UInt64 ticks, UInt64 frequency, UInt64& micros) noexcept
        {
            return Convert(ticks, frequency, 1000000ull, micros);
        }
        /// <summary>把毫秒换算为 tick。</summary>
        /// <param name="millis">毫秒数。</param>
        /// <param name="frequency">每秒 tick 数。</param>
        /// <param name="ticks">输出 tick 数。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool FromMillis(UInt64 millis, UInt64 frequency, UInt64& ticks) noexcept
        {
            return Convert(millis, 1000ull, frequency, ticks);
        }
    };
}
#endif  // ASL_RUNTIME_TICKCONVERTER_H
