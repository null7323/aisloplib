#pragma once

// ============================================================================
//  ASL/Globalization/ISOWeek.h
//  ISOWeek —— 对应 System.Globalization.ISOWeek
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. ISO 8601 的"周"定义：周一为一周第一天，含 1 月 4 日的那一周是第 1 周。
//     因此 12 月 29~31 日可能属于次年第 1 周，1 月 1~3 日也可能属于上一年
//     最后一周——GetYear 就是为这种跨年情况准备的。
//  2. 实现只用日序号与星期几做整数运算，不查表、不做区域判断。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../Time/DateTime.h"

namespace ASL::Globalization
{
    /// <summary>类型 <c>ISOWeek</c>：职责与用法见下列公开成员。</summary>
    class ISOWeek
    {
    private:
        /// <summary>ISO 星期几：周一 = 1 … 周日 = 7</summary>
        /// <param name="time">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 IsoWeekday(const Time::DateTime& time) noexcept
        {
            Int32 weekday = static_cast<Int32>(time.Weekday());   // Sunday = 0
            return weekday == 0 ? 7 : weekday;
        }

        /// <summary>该年有多少个 ISO 周（52 或 53）</summary>
        /// <param name="year">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 WeeksInYear(Int64 year) noexcept
        {
            // 1 月 1 日是周四 → 53 周；闰年且 1 月 1 日是周三 → 53 周
            Time::DateTime firstDay = Time::DateTime::FromComponents(year, 1, 1);
            Int32 weekday = static_cast<Int32>(firstDay.Weekday());
            bool leap = Time::Implementation::IsLeapYear(year);
            if (weekday == static_cast<Int32>(Time::DayOfWeek::Thursday))
            {
                return 53;
            }
            if (leap && weekday == static_cast<Int32>(Time::DayOfWeek::Wednesday))
            {
                return 53;
            }
            return 52;
        }

    public:
        /// <summary>对应 ISOWeek.GetWeekOfYear</summary>
        /// <param name="time">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 GetWeekOfYear(const Time::DateTime& time) noexcept
        {
            Int32 dayOfYear = static_cast<Int32>(
                (time.Ticks() - Time::DateTime::FromComponents(time.Year(), 1, 1).Ticks()) /
                    Time::TimeSpan::TicksPerDay) + 1;
            Int32 weekday = IsoWeekday(time);

            Int32 week = (dayOfYear - weekday + 10) / 7;
            if (week < 1)
            {
                // 属于上一年最后一周
                return WeeksInYear(time.Year() - 1);
            }
            if (week > WeeksInYear(time.Year()))
            {
                return 1;   // 属于下一年第 1 周
            }
            return week;
        }

        /// <summary>对应 ISOWeek.GetYear：返回该周所属的 ISO 年份</summary>
        /// <param name="time">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 GetYear(const Time::DateTime& time) noexcept
        {
            Int32 week = GetWeekOfYear(time);
            Int32 year = static_cast<Int32>(time.Year());
            Int32 dayOfYear = static_cast<Int32>(
                (time.Ticks() - Time::DateTime::FromComponents(year, 1, 1).Ticks()) /
                    Time::TimeSpan::TicksPerDay) + 1;

            if (week == 1 && dayOfYear > 300)
            {
                return year + 1;
            }
            if (week >= 52 && dayOfYear < 10)
            {
                return year - 1;
            }
            return year;
        }

        /// <summary>对应 ISOWeek.ToDateTime：由 ISO 年 / 周 / 星期几构造日期</summary>
        /// <param name="year">其类型与用途由方法签名决定。</param>
        /// <param name="week">其类型与用途由方法签名决定。</param>
        /// <param name="dayOfWeek">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Time::DateTime ToDateTime(Int32 year, Int32 week, Time::DayOfWeek dayOfWeek)
        {
            if (week < 1 || week > WeeksInYear(year))
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("week");
            }

            Time::DateTime january4 = Time::DateTime::FromComponents(year, 1, 4);
            Int32 january4Weekday = IsoWeekday(january4);
            // 第 1 周的周一
            Time::DateTime firstMonday = january4.AddDays(1 - january4Weekday);

            Int32 targetWeekday = (dayOfWeek == Time::DayOfWeek::Sunday)
                                      ? 7
                                      : static_cast<Int32>(dayOfWeek);
            return firstMonday.AddDays(static_cast<Int64>(week - 1) * 7 + (targetWeekday - 1));
        }

        /// <summary>该 ISO 年的最后一天</summary>
        /// <param name="year">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Time::DateTime GetYearEnd(Int32 year) noexcept
        {
            return ToDateTime(year, WeeksInYear(year), Time::DayOfWeek::Sunday);
        }

        /// <summary>该 ISO 年的第一天</summary>
        /// <param name="year">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Time::DateTime GetYearStart(Int32 year) noexcept
        {
            return ToDateTime(year, 1, Time::DayOfWeek::Monday);
        }
    };
}  // namespace ASL::Globalization
