// ASL/Runtime/CpuTimeFormat.h
// CPU 时间片格式化工具
#ifndef ASL_RUNTIME_CPUTIMEFORMAT_H
#define ASL_RUNTIME_CPUTIMEFORMAT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>CPU 时间片格式化工具内核。</summary>
    class CpuTimeFormat final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CpuTimeFormat() = delete;
        /// <summary>把 CPU tick 换算为秒与小数部分文本。</summary>
        /// <param name="ticks">tick 数。</param>
        /// <param name="frequency">每秒 tick 数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数，频率为 0 返回 0。</returns>
        static SizeType FormatTicks(UInt64 ticks, UInt64 frequency, String& output)
        {
            output.Clear();
            if (frequency == 0) { return 0; }
            const UInt64 whole = ticks / frequency;
            const UInt64 frac = (ticks % frequency) * 1000ull / frequency;
            char digits[24]; SizeType n = 0;
            UInt64 v = whole;
            do { digits[n++] = static_cast<char>('0' + v % 10u); v /= 10u; } while (v != 0);
            while (n > 0) { output.PushBack(digits[--n]); }
            output.PushBack('.');
            output.PushBack(static_cast<char>('0' + (frac / 100u) % 10u));
            output.PushBack(static_cast<char>('0' + (frac / 10u) % 10u));
            output.PushBack(static_cast<char>('0' + frac % 10u));
            output.PushBack('s');
            return output.Length();
        }
        /// <summary>把 CPU tick 转换为毫秒（向下取整）。</summary>
        /// <param name="ticks">tick 数。</param>
        /// <param name="frequency">每秒 tick 数。</param>
        /// <returns>毫秒数。</returns>
        [[nodiscard]] static UInt64 ToMilliseconds(UInt64 ticks, UInt64 frequency) noexcept
        {
            return (frequency == 0) ? 0ull : ticks * 1000ull / frequency;
        }
    };
}
#endif  // ASL_RUNTIME_CPUTIMEFORMAT_H
