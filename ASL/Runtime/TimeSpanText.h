// ASL/Runtime/TimeSpanText.h
// 纳秒时长可读格式化（ns / us / ms / s，截断小数）
#ifndef ASL_RUNTIME_TIMESPANTEXT_H
#define ASL_RUNTIME_TIMESPANTEXT_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Runtime
{
    /// <summary>时长文本格式化工具。</summary>
    class TimeSpanText final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TimeSpanText() = delete;

        /// <summary>格式化纳秒时长为简短文本。</summary>
        /// <param name="nanoseconds">纳秒数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Format(UInt64 nanoseconds, String& output)
        {
            output.Clear();
            UInt64 value = nanoseconds;
            const char* unit = "ns";
            if (nanoseconds >= 1000000000ull)
            {
                value = nanoseconds / 1000000000ull;
                unit = "s";
            }
            else if (nanoseconds >= 1000000ull)
            {
                value = nanoseconds / 1000000ull;
                unit = "ms";
            }
            else if (nanoseconds >= 1000ull)
            {
                value = nanoseconds / 1000ull;
                unit = "us";
            }
            char buffer[24];
            SizeType digits = 0;
            do
            {
                buffer[digits++] = static_cast<char>('0' + value % 10u);
                value /= 10u;
            } while (value != 0 && digits < 24);
            while (digits > 0) { output.PushBack(buffer[--digits]); }
            output.PushBack(' ');
            for (SizeType i = 0; unit[i] != 0; ++i) { output.PushBack(unit[i]); }
            return output.Length();
        }
    };
}  // namespace ASL::Runtime

#endif  // ASL_RUNTIME_TIMESPANTEXT_H
