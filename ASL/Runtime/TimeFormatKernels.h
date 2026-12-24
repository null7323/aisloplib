// ASL/Runtime/TimeFormatKernels.h
// 时长与日期计算内核
#ifndef ASL_RUNTIME_TIMEFORMATKERNELS_H
#define ASL_RUNTIME_TIMEFORMATKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>时长与日期计算内核工具。</summary>
    class TimeFormatKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TimeFormatKernels() = delete;
        /// <summary>把秒数格式化为紧凑时长（如 1d1h1m1s）。</summary>
        /// <param name="seconds">秒数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType FormatDuration(UInt64 seconds, String& output)
        {
            output.Clear();
            const UInt64 days = seconds / 86400u;
            const UInt64 hours = (seconds % 86400u) / 3600u;
            const UInt64 minutes = (seconds % 3600u) / 60u;
            const UInt64 secs = seconds % 60u;
            if (days > 0) { AppendUInt(days, output); output.PushBack('d'); }
            if (hours > 0) { AppendUInt(hours, output); output.PushBack('h'); }
            if (minutes > 0) { AppendUInt(minutes, output); output.PushBack('m'); }
            if (secs > 0 || output.IsEmpty()) { AppendUInt(secs, output); output.PushBack('s'); }
            return output.Length();
        }
        /// <summary>解析由 d/h/m/s 组成的紧凑时长。</summary>
        /// <param name="text">时长文本。</param>
        /// <param name="seconds">输出秒数。</param>
        /// <returns>合法且无溢出返回 true。</returns>
        [[nodiscard]] static bool ParseDuration(StringView text, UInt64& seconds) noexcept
        {
            seconds = 0;
            if (text.IsEmpty()) { return false; }
            SizeType index = 0;
            UInt64 total = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                if (text[index] < '0' || text[index] > '9') { return false; }
                UInt64 value = 0;
                while (index < text.Length() && text[index] >= '0' && text[index] <= '9')
                {
                    const UInt64 digit = static_cast<UInt64>(text[index] - '0');
                    if (value > (0xFFFFFFFFFFFFFFFFull - digit) / 10ull) { return false; }
                    value = value * 10ull + digit;
                    ++index;
                }
                if (index >= text.Length()) { return false; }
                UInt64 factor = 0;
                const char unit = text[index++];
                if (unit == 'd' || unit == 'D') { factor = 86400ull; }
                else if (unit == 'h' || unit == 'H') { factor = 3600ull; }
                else if (unit == 'm' || unit == 'M') { factor = 60ull; }
                else if (unit == 's' || unit == 'S') { factor = 1ull; }
                else { return false; }
                if (value > (0xFFFFFFFFFFFFFFFFull - total) / factor) { return false; }
                total += value * factor;
            }
            seconds = total;
            return true;
        }
        /// <summary>判断公历闰年。</summary>
        /// <param name="year">年份。</param>
        /// <returns>闰年返回 true。</returns>
        [[nodiscard]] static bool IsLeapYear(UInt32 year) noexcept
        {
            return (year % 4u == 0 && year % 100u != 0) || year % 400u == 0;
        }
        /// <summary>返回给定年月的天数。</summary>
        /// <param name="year">年份。</param>
        /// <param name="month">月份（1-12）。</param>
        /// <returns>天数；月份非法返回 0。</returns>
        [[nodiscard]] static UInt32 DaysInMonth(UInt32 year, UInt32 month) noexcept
        {
            static const UInt32 days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
            if (month < 1 || month > 12) { return 0; }
            if (month == 2 && IsLeapYear(year)) { return 29; }
            return days[month - 1];
        }
        /// <summary>计算公历日期的星期（0 为星期日）。</summary>
        /// <param name="year">年份。</param>
        /// <param name="month">月份。</param>
        /// <param name="day">日。</param>
        /// <returns>星期下标；日期非法返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType DayOfWeek(UInt32 year, UInt32 month, UInt32 day) noexcept
        {
            if (month < 1 || month > 12 || day < 1 || day > DaysInMonth(year, month))
            {
                return InvalidIndex;
            }
            static const UInt32 table[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
            UInt32 adjusted = year;
            if (month < 3) { adjusted -= 1; }
            return static_cast<SizeType>((adjusted + adjusted / 4 - adjusted / 100 +
                    adjusted / 400 + table[month - 1] + day) % 7u);
        }
    private:
        /// <summary>追加无符号十进制整数。</summary>
        /// <param name="value">待输出数值。</param>
        /// <param name="output">目标字符串。</param>
        /// <returns>无返回值。</returns>
        static void AppendUInt(UInt64 value, String& output)
        {
            char digits[24] = {};
            SizeType count = 0;
            do { digits[count++] = static_cast<char>('0' + (value % 10ull)); value /= 10ull; }
            while (value > 0);
            while (count > 0) { output.PushBack(digits[--count]); }
        }
    };
}
#endif  // ASL_RUNTIME_TIMEFORMATKERNELS_H
