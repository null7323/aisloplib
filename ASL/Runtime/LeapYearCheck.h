// ASL/Runtime/LeapYearCheck.h
// 闰年与月份天数
#ifndef ASL_RUNTIME_LEAPYEARCHECK_H
#define ASL_RUNTIME_LEAPYEARCHECK_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>闰年与月份天数工具。</summary>
    class LeapYearCheck final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LeapYearCheck() = delete;
        /// <summary>判断给定年份是否为公历闰年。</summary>
        /// <param name="year">年份。</param>
        /// <returns>闰年返回 true。</returns>
        [[nodiscard]] static bool IsLeap(UInt32 year)
        {
            return (year % 4u == 0 && year % 100u != 0) || (year % 400u == 0);
        }
        /// <summary>返回给定年月的天数。</summary>
        /// <param name="year">年份。</param>
        /// <param name="month">月份（1-12）。</param>
        /// <returns>天数；月份非法返回 0。</returns>
        [[nodiscard]] static UInt32 DaysInMonth(UInt32 year, UInt32 month)
        {
            static const UInt32 days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
            if (month < 1 || month > 12) { return 0; }
            if (month == 2 && IsLeap(year)) { return 29; }
            return days[month - 1];
        }
    };
}
#endif  // ASL_RUNTIME_LEAPYEARCHECK_H
