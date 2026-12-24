// ASL/Runtime/ClockMathKernels.h
// 时钟差值与耗时格式化内核
#ifndef ASL_RUNTIME_CLOCKMATHKERNELS_H
#define ASL_RUNTIME_CLOCKMATHKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>时钟差值与耗时格式化内核内核。</summary>
    class ClockMathKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ClockMathKernels() = delete;
        /// <summary>计算两个毫秒时间戳的有符号差值。</summary>
        /// <param name="later">较晚时间戳。</param>
        /// <param name="earlier">较早时间戳。</param>
        /// <returns>有符号差值（毫秒）。</returns>
        [[nodiscard]] static Int64 DiffMillis(UInt64 later, UInt64 earlier) noexcept
        {
            if (later >= earlier) { return static_cast<Int64>(later - earlier); }
            return -static_cast<Int64>(earlier - later);
        }
        /// <summary>把毫秒耗时格式化为 h:m:s.ms 形式。</summary>
        /// <param name="millis">耗时毫秒数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType FormatElapsed(UInt64 millis, String& output)
        {
            output.Clear();
            const UInt64 hours = millis / 3600000ull;
            const UInt64 minutes = (millis / 60000ull) % 60ull;
            const UInt64 seconds = (millis / 1000ull) % 60ull;
            const UInt64 ms = millis % 1000ull;
            String tmp;
            if (hours > 0)
            {
                NumberPart(hours, output); output.PushBack('h');
            }
            NumberPart(minutes, output); output.PushBack('m');
            NumberPart(seconds, output); output.PushBack('s');
            NumberPart(ms, output); output.PushBack('m'); output.PushBack('s');
            return output.Length();
        }
        /// <summary>追加不带前导零的数值部分。</summary>
        /// <param name="value">数值。</param>
        /// <param name="output">输出字符串。</param>
        /// <returns>无返回值。</returns>
        static void NumberPart(UInt64 value, String& output)
        {
            char digits[20];
            SizeType n = 0;
            do { digits[n++] = static_cast<char>('0' + value % 10u); value /= 10u; } while (value != 0);
            while (n > 0) { output.PushBack(digits[--n]); }
        }
        /// <summary>判断当前时间是否早于或等于截止时间。</summary>
        /// <param name="now">当前时间戳。</param>
        /// <param name="deadline">截止时间戳。</param>
        /// <returns>未超时返回 true。</returns>
        [[nodiscard]] static bool IsWithinDeadline(UInt64 now, UInt64 deadline) noexcept
        {
            return now <= deadline;
        }
    };
}
#endif  // ASL_RUNTIME_CLOCKMATHKERNELS_H
