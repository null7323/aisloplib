#pragma once

// ============================================================================
//  ASL/Globalization/Calendar.h
//  日历 —— 对应 System.Globalization.Calendar / GregorianCalendar
//
//  内容
//  --------------------------------------------------------------------------
//    CalendarWeekRule
//    Calendar（抽象基类：闰年/月天数/加减/周数）
//    GregorianCalendar（公历，支持四种 GregorianCalendarTypes 中的标准与
//                       “本地化”两种）
//
//  说明
//  --------------------------------------------------------------------------
//  * 内部以 Time::DateTime 的字段为准（DateTime 已是公历）；
//  * 其它历法（农历、回历、佛历）不实现——它们需要额外的历法数据表，
//    与 .NET 依赖 ICU 的做法一致，本库保持零外部数据依赖。
// ============================================================================

#include "../Core/Types.h"
#include "../Time/DateTime.h"
#include "../String.h"

namespace ASL::Globalization
{
    /// <summary>类型 <c>CalendarWeekRule</c>：职责与用法见下列公开成员。</summary>
    enum class CalendarWeekRule : UInt8
    {
        /// <summary>枚举值 <c>FirstDay</c>。</summary>
        FirstDay = 0,
        /// <summary>枚举值 <c>FirstFullWeek</c>。</summary>
        FirstFullWeek = 1,
        /// <summary>枚举值 <c>FirstFourDayWeek</c>。</summary>
        FirstFourDayWeek = 2
    };

    /// <summary>类型 <c>GregorianCalendarTypes</c>：职责与用法见下列公开成员。</summary>
    enum class GregorianCalendarTypes : UInt8
    {
        /// <summary>枚举值 <c>Localized</c>。</summary>
        Localized = 1,
        /// <summary>枚举值 <c>USEnglish</c>。</summary>
        USEnglish = 2,
        /// <summary>枚举值 <c>MiddleEastFrench</c>。</summary>
        MiddleEastFrench = 9,
        /// <summary>枚举值 <c>Arabic</c>。</summary>
        Arabic = 10,
        /// <summary>枚举值 <c>TransliteratedEnglish</c>。</summary>
        TransliteratedEnglish = 11,
        /// <summary>枚举值 <c>TransliteratedFrench</c>。</summary>
        TransliteratedFrench = 12
    };

    // ========================================================================
    //  Calendar
    // ========================================================================
    /// <summary>类型 <c>Calendar</c>：职责与用法见下列公开成员。</summary>
    class Calendar
    {
    public:
        /// <summary>提供 <c>Calendar</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Calendar() = default;
        /// <summary>提供 <c>~Calendar</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~Calendar() = default;

        /// <summary>构造 <c>Calendar</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Calendar&amp;</c>。</param>
        Calendar(const Calendar&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Calendar& operator=(const Calendar&) = delete;

        // ---- 基本属性 ------------------------------------------------------
        /// <summary>提供 <c>Era</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual Int32 Era() const noexcept { return 1; }

        /// <summary>判断 <c>IsLeapYear</c> 描述的条件是否成立。</summary>
        /// <param name="year">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] virtual bool IsLeapYear(Int32 year) const = 0;
        /// <summary>提供 <c>DaysInMonth</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="year">其类型与用途由方法签名决定。</param>
        /// <param name="month">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual Int32 DaysInMonth(Int32 year, Int32 month) const = 0;
        /// <summary>提供 <c>DaysInYear</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="year">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual Int32 DaysInYear(Int32 year) const = 0;

        /// <summary>获取 <c>GetYear</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="time">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] virtual Int32 GetYear(const DateTime& time) const { return static_cast<Int32>(time.Year()); }
        /// <summary>获取 <c>GetMonth</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="time">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] virtual Int32 GetMonth(const DateTime& time) const { return static_cast<Int32>(time.Month()); }
        /// <summary>获取 <c>GetDayOfMonth</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="time">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] virtual Int32 GetDayOfMonth(const DateTime& time) const { return static_cast<Int32>(time.Day()); }
        /// <summary>获取 <c>GetDayOfWeek</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="time">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] virtual Int32 GetDayOfWeek(const DateTime& time) const
        {
            return static_cast<Int32>(time.Weekday());
        }

        // ---- 加减 ----------------------------------------------------------
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="time">其类型与用途由方法签名决定。</param>
        /// <param name="days">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual DateTime AddDays(const DateTime& time, Int32 days) const
        {
            return DateTime::FromTicks(time.Ticks() + static_cast<Int64>(days) * DateTime::TicksPerDay,
                                       time.Kind());
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="time">其类型与用途由方法签名决定。</param>
        /// <param name="hours">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual DateTime AddHours(const DateTime& time, Int32 hours) const
        {
            return DateTime::FromTicks(time.Ticks() + static_cast<Int64>(hours) * DateTime::TicksPerHour,
                                       time.Kind());
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="time">其类型与用途由方法签名决定。</param>
        /// <param name="minutes">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual DateTime AddMinutes(const DateTime& time, Int32 minutes) const
        {
            return DateTime::FromTicks(time.Ticks() + static_cast<Int64>(minutes) * DateTime::TicksPerMinute,
                                       time.Kind());
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="time">其类型与用途由方法签名决定。</param>
        /// <param name="months">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual DateTime AddMonths(const DateTime& time, Int32 months) const
        {
            Int64 totalMonths = static_cast<Int64>(time.Year()) * 12 + (time.Month() - 1) + months;
            Int32 year = static_cast<Int32>(totalMonths / 12);
            Int32 month = static_cast<Int32>(totalMonths % 12);
            if (month < 0)
            {
                month += 12;
                --year;
            }
            ++month;
            Int32 day = GetDayOfMonth(time);
            const Int32 limit = DaysInMonth(year, month);
            if (day > limit)
            {
                day = limit;
            }
            return ToDateTime(year, month, day, static_cast<Int32>(time.Hour()),
                              static_cast<Int32>(time.Minute()), static_cast<Int32>(time.Second()),
                              static_cast<Int32>(time.Millisecond()));
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="time">其类型与用途由方法签名决定。</param>
        /// <param name="years">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual DateTime AddYears(const DateTime& time, Int32 years) const
        {
            return AddMonths(time, years * 12);
        }

        // ---- 周数 ----------------------------------------------------------
        /// <summary>函数 <c>GetWeekOfYear</c>：按参数完成对应操作。</summary>
        /// <param name="time">输入参数 <c>time</c>。</param>
        /// <param name="rule">输入参数 <c>rule</c>。</param>
        /// <param name="firstDayOfWeek">输入参数 <c>firstDayOfWeek</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Int32 GetWeekOfYear(const DateTime& time, CalendarWeekRule rule,
                                          ASL::Time::DayOfWeek firstDayOfWeek) const
        {
            const DateTime firstOfYear = ToDateTime(GetYear(time), 1, 1, 0, 0, 0, 0);
            Int32 firstDay = static_cast<Int32>(firstOfYear.Weekday());
            Int32 offset = (firstDay - static_cast<Int32>(firstDayOfWeek) + 7) % 7;
            Int32 dayOfYear = static_cast<Int32>((time.Ticks() - firstOfYear.Ticks()) /
                                                 DateTime::TicksPerDay) + 1;
            Int32 week = (dayOfYear + offset - 1) / 7 + 1;

            if (rule == CalendarWeekRule::FirstFullWeek && offset != 0)
            {
                // 第一周必须是完整周：如果 1 月 1 日不是起始日，则第一周从下一个起始日开始
                week = (dayOfYear - (7 - offset)) / 7 + 2;
                if (dayOfYear <= 7 - offset)
                {
                    week = 1;
                }
            }
            else if (rule == CalendarWeekRule::FirstFourDayWeek)
            {
                if (offset > 3)
                {
                    week = (dayOfYear - (7 - offset)) / 7 + 2;
                    if (dayOfYear <= 7 - offset)
                    {
                        week = 1;
                    }
                }
            }
            return week < 1 ? 1 : week;
        }

        // ---- 构造 ----------------------------------------------------------
        /// <summary>函数 <c>ToDateTime</c>：按参数完成对应操作。</summary>
        /// <param name="year">输入参数 <c>year</c>。</param>
        /// <param name="month">输入参数 <c>month</c>。</param>
        /// <param name="day">输入参数 <c>day</c>。</param>
        /// <param name="hour">输入参数 <c>hour</c>。</param>
        /// <param name="minute">输入参数 <c>minute</c>。</param>
        /// <param name="second">输入参数 <c>second</c>。</param>
        /// <param name="millisecond">输入参数 <c>millisecond</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] virtual DateTime ToDateTime(Int32 year, Int32 month, Int32 day, Int32 hour,
                                                  Int32 minute, Int32 second,
                                                  Int32 millisecond = 0) const
        {
            return DateTime::FromComponents(static_cast<Int64>(year),
                                            static_cast<UInt32>(month),
                                            static_cast<UInt32>(day),
                                            static_cast<UInt32>(hour),
                                            static_cast<UInt32>(minute),
                                            static_cast<UInt32>(second),
                                            static_cast<UInt32>(millisecond));
        }

        /// <summary>提供 <c>Eras</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual Collections::List<Int32> Eras() const
        {
            Collections::List<Int32> eras;
            eras.PushBack(1);
            return eras;
        }

    protected:
        /// <summary>判断 <c>IsGregorianLeapYear</c> 描述的条件是否成立。</summary>
        /// <param name="year">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsGregorianLeapYear(Int32 year) noexcept
        {
            return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
        }

        /// <summary>提供 <c>GregorianDaysInMonth</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="year">其类型与用途由方法签名决定。</param>
        /// <param name="month">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 GregorianDaysInMonth(Int32 year, Int32 month) noexcept
        {
            static const Int32 days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
            if (month < 1 || month > 12)
            {
                return 0;
            }
            if (month == 2 && IsGregorianLeapYear(year))
            {
                return 29;
            }
            return days[month - 1];
        }
    };

    // ========================================================================
    //  GregorianCalendar
    // ========================================================================
    /// <summary>类型 <c>GregorianCalendar</c>：职责与用法见下列公开成员。</summary>
    class GregorianCalendar final : public Calendar
    {
    public:
        /// <summary>提供 <c>GregorianCalendar</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        GregorianCalendar() = default;

        /// <summary>提供 <c>GregorianCalendar</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="types">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit GregorianCalendar(GregorianCalendarTypes types) : calendarType(types) {}

        /// <summary>提供 <c>CalendarType</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] GregorianCalendarTypes CalendarType() const noexcept { return calendarType; }
        /// <summary>设置 <c>SetCalendarType</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="types">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetCalendarType(GregorianCalendarTypes types) noexcept { calendarType = types; }

        /// <summary>判断 <c>IsLeapYear</c> 描述的条件是否成立。</summary>
        /// <param name="year">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsLeapYear(Int32 year) const override
        {
            return IsGregorianLeapYear(year);
        }

        /// <summary>提供 <c>DaysInMonth</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="year">其类型与用途由方法签名决定。</param>
        /// <param name="month">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 DaysInMonth(Int32 year, Int32 month) const override
        {
            return GregorianDaysInMonth(year, month);
        }

        /// <summary>提供 <c>DaysInYear</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="year">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 DaysInYear(Int32 year) const override
        {
            return IsGregorianLeapYear(year) ? 366 : 365;
        }

        /// <summary>提供 <c>Default</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static GregorianCalendar& Default()
        {
            static GregorianCalendar instance;
            return instance;
        }

    private:
        /// <summary>保存 <c>calendarType</c> 的状态；类型与取值范围见声明。</summary>
        GregorianCalendarTypes calendarType = GregorianCalendarTypes::Localized;
    };

}  // namespace ASL::Globalization
