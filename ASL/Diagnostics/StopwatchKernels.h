// ASL/Diagnostics/StopwatchKernels.h
// 计时与比例换算内核
#ifndef ASL_DIAGNOSTICS_STOPWATCHKERNELS_H
#define ASL_DIAGNOSTICS_STOPWATCHKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>计时与比例换算内核工具。</summary>
    class StopwatchKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StopwatchKernels() = delete;
        /// <summary>按频率把起止 tick 差换算为毫秒。</summary>
        /// <param name="startTicks">起始 tick。</param>
        /// <param name="endTicks">结束 tick。</param>
        /// <param name="ticksPerSecond">每秒 tick 数。</param>
        /// <returns>毫秒数；参数非法返回 0。</returns>
        [[nodiscard]] static UInt64 ElapsedMillis(UInt64 startTicks, UInt64 endTicks,
                                                   UInt64 ticksPerSecond) noexcept
        {
            if (ticksPerSecond == 0 || endTicks < startTicks) { return 0; }
            const UInt64 ticks = endTicks - startTicks;
            return ticks / ticksPerSecond * 1000ull +
                   (ticks % ticksPerSecond) * 1000ull / ticksPerSecond;
        }
        /// <summary>把毫秒格式化为 mm:ss.mmm。</summary>
        /// <param name="millis">毫秒数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType FormatElapsed(UInt64 millis, String& output)
        {
            output.Clear();
            const UInt64 minutes = millis / 60000ull;
            const UInt64 seconds = (millis % 60000ull) / 1000ull;
            const UInt64 remainder = millis % 1000ull;
            AppendPadded(minutes, 2, output);
            output.PushBack(':');
            AppendPadded(seconds, 2, output);
            output.PushBack('.');
            AppendPadded(remainder, 3, output);
            return output.Length();
        }
        /// <summary>把部分/总量换算为万分比整数。</summary>
        /// <param name="part">部分量。</param>
        /// <param name="total">总量。</param>
        /// <returns>万分比（向下取整）；总量为 0 返回 0。</returns>
        [[nodiscard]] static UInt32 BasisPoints(UInt64 part, UInt64 total) noexcept
        {
            if (total == 0 || part >= total) { return part >= total && total != 0 ? 10000u : 0u; }
            return static_cast<UInt32>((part / total) * 10000ull +
                                       (part % total) * 10000ull / total);
        }
        /// <summary>计算整数均值。</summary>
        /// <param name="total">总量。</param>
        /// <param name="count">计数。</param>
        /// <returns>均值；计数为 0 返回 0。</returns>
        [[nodiscard]] static UInt64 Average(UInt64 total, UInt64 count) noexcept
        {
            return count == 0 ? 0 : total / count;
        }
        /// <summary>饱和减法。</summary>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <returns>left 大于 right 时为差，否则为 0。</returns>
        [[nodiscard]] static UInt64 SaturatingSub(UInt64 left, UInt64 right) noexcept
        {
            return left > right ? left - right : 0;
        }
    private:
        /// <summary>追加定宽零填充整数。</summary>
        /// <param name="value">数值。</param>
        /// <param name="width">最小宽度。</param>
        /// <param name="output">目标字符串。</param>
        /// <returns>无返回值。</returns>
        static void AppendPadded(UInt64 value, SizeType width, String& output)
        {
            char digits[24] = {};
            SizeType count = 0;
            do { digits[count++] = static_cast<char>('0' + (value % 10ull)); value /= 10ull; }
            while (value > 0);
            while (count < width) { digits[count++] = '0'; }
            while (count > 0) { output.PushBack(digits[--count]); }
        }
    };
}
#endif  // ASL_DIAGNOSTICS_STOPWATCHKERNELS_H
