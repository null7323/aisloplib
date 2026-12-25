// ASL/Runtime/DurationSplit.h
// 时长分段
#ifndef ASL_RUNTIME_DURATIONSPLIT_H
#define ASL_RUNTIME_DURATIONSPLIT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>时长分段。</summary>
    class DurationSplit final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DurationSplit() = delete;
        /// <summary>把毫秒时长拆分为时分秒毫秒。</summary>
        /// <param name="millis">输入毫秒。</param>
        /// <param name="hours">输出小时。</param>
        /// <param name="minutes">输出分钟。</param>
        /// <param name="seconds">输出秒。</param>
        /// <param name="ms">输出毫秒。</param>
        /// <returns>无返回值。</returns>
        static void Split(UInt64 millis, UInt32& hours, UInt32& minutes, UInt32& seconds, UInt32& ms) noexcept
        {
            ms = static_cast<UInt32>(millis % 1000ull);
            millis /= 1000ull;
            seconds = static_cast<UInt32>(millis % 60ull);
            millis /= 60ull;
            minutes = static_cast<UInt32>(millis % 60ull);
            hours = static_cast<UInt32>(millis / 60ull);
        }
        /// <summary>由时分秒毫秒组合出总毫秒数。</summary>
        /// <param name="hours">小时。</param>
        /// <param name="minutes">分钟。</param>
        /// <param name="seconds">秒。</param>
        /// <param name="ms">毫秒。</param>
        /// <returns>总毫秒数。</returns>
        [[nodiscard]] static UInt64 FromParts(UInt32 hours, UInt32 minutes, UInt32 seconds, UInt32 ms) noexcept
        {
            return (static_cast<UInt64>(hours) * 3600ull + static_cast<UInt64>(minutes) * 60ull + seconds) * 1000ull + ms;
        }
        /// <summary>总秒数（向下取整）。</summary>
        /// <param name="millis">输入毫秒。</param>
        /// <returns>总秒数。</returns>
        [[nodiscard]] static UInt32 TotalSeconds(UInt64 millis) noexcept
        {
            return static_cast<UInt32>(millis / 1000ull);
        }
        /// <summary>判定时长是否为零。</summary>
        /// <param name="millis">输入毫秒。</param>
        /// <returns>为零返回 true。</returns>
        [[nodiscard]] static bool IsZero(UInt64 millis) noexcept
        {
            return millis == 0;
        }
    };
}
#endif  // ASL_RUNTIME_DURATIONSPLIT_H
