#pragma once

// ============================================================================
//  ASL/Time/DateTime.h
//  DateTime —— 日历时间点
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 内部用"自 1970-01-01T00:00:00Z 起的 tick 数"表示（1 tick = 100 ns），
//     与 DateTime::UtcNow 的天文秒对齐，负数区间同样正确。
//  2. 年月日与"儒略日序号"的互转使用 Howard Hinnant 的 civil_from_days /
//     days_from_civil 算法：纯整数运算、无查表、对公元前也成立，
//     比经由 tm 结构体快一个数量级。
//  3. Kind（Utc / Local）只是"这个 tick 值代表哪个时区"的标记，
//     比较与算术只看 tick；跨时区比较请先调用 ToUniversalTime。
//  4. 本地时区偏移按"当前时刻"查询（不维护历史夏令时表）。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "TimeSpan.h"
#include "DateTimeFormat.h"
#include "CalendarMath.h"
#include "DateTimeParse.h"

#include <cstdio>
#include <ctime>

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #include "../Internal/WindowsAnsiMapping.h"
#endif

namespace ASL::Time
{
    /// <summary>时间点所属时区</summary>
    enum class DateTimeKind : UInt8
    {
        /// <summary>枚举值 <c>Unspecified</c>。</summary>
        Unspecified = 0,
        /// <summary>枚举值 <c>Utc</c>。</summary>
        Utc = 1,
        /// <summary>枚举值 <c>Local</c>。</summary>
        Local = 2
    };

    /// <summary>星期（与 .NET 一致：星期日 = 0）</summary>
    enum class DayOfWeek : UInt8
    {
        /// <summary>枚举值 <c>Sunday</c>。</summary>
        Sunday = 0,
        /// <summary>枚举值 <c>Monday</c>。</summary>
        Monday = 1,
        /// <summary>枚举值 <c>Tuesday</c>。</summary>
        Tuesday = 2,
        /// <summary>枚举值 <c>Wednesday</c>。</summary>
        Wednesday = 3,
        /// <summary>枚举值 <c>Thursday</c>。</summary>
        Thursday = 4,
        /// <summary>枚举值 <c>Friday</c>。</summary>
        Friday = 5,
        /// <summary>枚举值 <c>Saturday</c>。</summary>
        Saturday = 6
    };

    namespace Implementation
    {

        /// <summary>当前本地时区相对 UTC 的偏移（以 tick 计）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline Int64 LocalOffsetTicks() noexcept
        {
            std::time_t now = std::time(nullptr);
            std::tm localTime{};
            std::tm utcTime{};
#if defined(_WIN32)
            localtime_s(&localTime, &now);
            gmtime_s(&utcTime, &now);
#else
            localtime_r(&now, &localTime);
            gmtime_r(&now, &utcTime);
#endif
            Int64 localSeconds = static_cast<Int64>(localTime.tm_hour) * 3600 +
                                 static_cast<Int64>(localTime.tm_min) * 60 +
                                 localTime.tm_sec;
            Int64 utcSeconds = static_cast<Int64>(utcTime.tm_hour) * 3600 +
                               static_cast<Int64>(utcTime.tm_min) * 60 +
                               utcTime.tm_sec;

            Int64 difference = localSeconds - utcSeconds;
            Int64 dayDifference = static_cast<Int64>(localTime.tm_yday) - static_cast<Int64>(utcTime.tm_yday);
            if (dayDifference > 0)
            {
                difference += 86400;
            }
            else if (dayDifference < 0)
            {
                difference -= 86400;
            }
            return difference * TimeSpan::TicksPerSecond;
        }
    }  // namespace Implementation

    /// <summary>类型 <c>DateTime</c>：职责与用法见下列公开成员。</summary>
    class DateTime
    {
    public:
        /// <summary>保存 <c>TicksPerMicrosecond</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Int64 TicksPerMicrosecond = TimeSpan::TicksPerMicrosecond;
        /// <summary>保存 <c>TicksPerMillisecond</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Int64 TicksPerMillisecond = TimeSpan::TicksPerMillisecond;
        /// <summary>保存 <c>TicksPerSecond</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Int64 TicksPerSecond = TimeSpan::TicksPerSecond;
        /// <summary>保存 <c>TicksPerMinute</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Int64 TicksPerMinute = TimeSpan::TicksPerMinute;
        /// <summary>保存 <c>TicksPerHour</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Int64 TicksPerHour = TimeSpan::TicksPerHour;
        /// <summary>保存 <c>TicksPerDay</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Int64 TicksPerDay = TimeSpan::TicksPerDay;

    private:
        Int64 ticks;              // 自 1970-01-01T00:00:00Z 起
        /// <summary>保存 <c>kind</c> 的状态；类型与取值范围见声明。</summary>
        DateTimeKind kind;

        /// <summary>提供 <c>DateTime</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="tickCount">其类型与用途由方法签名决定。</param>
        /// <param name="dateTimeKind">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr DateTime(Int64 tickCount, DateTimeKind dateTimeKind) noexcept
            : ticks(tickCount)
            , kind(dateTimeKind)
        {}

    public:
        /// <summary>提供 <c>DateTime</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr DateTime() noexcept
            : ticks(0)
            , kind(DateTimeKind::Unspecified)
        {}

        // --------------------------------------------------------------------
        // 构造
        // --------------------------------------------------------------------
        /// <summary>函数 <c>FromTicks</c>：按参数完成对应操作。</summary>
        /// <param name="tickCount">输入参数 <c>tickCount</c>。</param>
        /// <param name="dateTimeKind">输入参数 <c>dateTimeKind</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static constexpr DateTime FromTicks(Int64 tickCount,
                                                          DateTimeKind dateTimeKind = DateTimeKind::Utc) noexcept
        {
            return DateTime(tickCount, dateTimeKind);
        }

        /// <summary>从输入构造或解析出 <c>FromUnixTimeSeconds</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="seconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr DateTime FromUnixTimeSeconds(Int64 seconds) noexcept
        {
            return DateTime(seconds * TicksPerSecond, DateTimeKind::Utc);
        }

        /// <summary>从输入构造或解析出 <c>FromUnixTimeMilliseconds</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="milliseconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr DateTime FromUnixTimeMilliseconds(Int64 milliseconds) noexcept
        {
            return DateTime(milliseconds * TicksPerMillisecond, DateTimeKind::Utc);
        }

        /// <summary>从输入构造或解析出 <c>FromUnixTimeMicroseconds</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="microseconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr DateTime FromUnixTimeMicroseconds(Int64 microseconds) noexcept
        {
            return DateTime(microseconds * TicksPerMicrosecond, DateTimeKind::Utc);
        }

        /// <summary>由年月日时分秒构造（超出范围的取值按进位处理）</summary>
        [[nodiscard]] static DateTime FromComponents(Int64 year, UInt32 month, UInt32 day,
                                                     UInt32 hour = 0, UInt32 minute = 0, UInt32 second = 0,
                                                     UInt32 millisecond = 0) noexcept
        {
            Int64 days = Implementation::DaysFromCivil(year, month, day);
            Int64 dayTicks = static_cast<Int64>(hour) * TicksPerHour +
                             static_cast<Int64>(minute) * TicksPerMinute +
                             static_cast<Int64>(second) * TicksPerSecond +
                             static_cast<Int64>(millisecond) * TicksPerMillisecond;
            return DateTime(days * TicksPerDay + dayTicks, DateTimeKind::Unspecified);
        }

        // --------------------------------------------------------------------
        // 当前时间
        // --------------------------------------------------------------------
        /// <summary>提供 <c>UtcNow</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static DateTime UtcNow() noexcept;
        /// <summary>提供 <c>Now</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static DateTime Now() noexcept;

        /// <summary>提供 <c>UnixEpoch</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr DateTime UnixEpoch() noexcept
        {
            return DateTime(0, DateTimeKind::Utc);
        }

        // --------------------------------------------------------------------
        // 基本属性
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Ticks</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Int64 Ticks() const noexcept
        {
            return ticks;
        }

        /// <summary>提供 <c>Kind</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr DateTimeKind Kind() const noexcept
        {
            return kind;
        }

        /// <summary>提供 <c>ToUnixTimeSeconds</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] constexpr Int64 ToUnixTimeSeconds() const noexcept
        {
            return ticks >= 0 ? ticks / TicksPerSecond : -((-ticks + TicksPerSecond - 1) / TicksPerSecond);
        }

        /// <summary>提供 <c>ToUnixTimeMilliseconds</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] constexpr Int64 ToUnixTimeMilliseconds() const noexcept
        {
            return ticks >= 0 ? ticks / TicksPerMillisecond
                              : -((-ticks + TicksPerMillisecond - 1) / TicksPerMillisecond);
        }

        /// <summary>提供 <c>ToUnixTimeMicroseconds</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] constexpr Int64 ToUnixTimeMicroseconds() const noexcept
        {
            return ticks >= 0 ? ticks / TicksPerMicrosecond
                              : -((-ticks + TicksPerMicrosecond - 1) / TicksPerMicrosecond);
        }

        /// <summary>儒略日序号（自 1970-01-01 起的天数，向下取整）</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] constexpr Int64 DaysSinceEpoch() const noexcept
        {
            return ticks >= 0 ? ticks / TicksPerDay : -((-ticks + TicksPerDay - 1) / TicksPerDay);
        }

        // --------------------------------------------------------------------
        // 日历字段
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Year</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 Year() const noexcept
        {
            Int64 year = 0;
            UInt32 month = 0;
            UInt32 day = 0;
            Implementation::CivilFromDays(DaysSinceEpoch(), year, month, day);
            return year;
        }

        /// <summary>提供 <c>Month</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 Month() const noexcept
        {
            Int64 year = 0;
            UInt32 month = 0;
            UInt32 day = 0;
            Implementation::CivilFromDays(DaysSinceEpoch(), year, month, day);
            return month;
        }

        /// <summary>提供 <c>Day</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 Day() const noexcept
        {
            Int64 year = 0;
            UInt32 month = 0;
            UInt32 day = 0;
            Implementation::CivilFromDays(DaysSinceEpoch(), year, month, day);
            return day;
        }

        /// <summary>提供 <c>Hour</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 Hour() const noexcept
        {
            return static_cast<UInt32>(TicksOfDay() / TicksPerHour);
        }

        /// <summary>提供 <c>Minute</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 Minute() const noexcept
        {
            return static_cast<UInt32>((TicksOfDay() % TicksPerHour) / TicksPerMinute);
        }

        /// <summary>提供 <c>Second</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 Second() const noexcept
        {
            return static_cast<UInt32>((TicksOfDay() % TicksPerMinute) / TicksPerSecond);
        }

        /// <summary>提供 <c>Millisecond</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 Millisecond() const noexcept
        {
            return static_cast<UInt32>((TicksOfDay() % TicksPerSecond) / TicksPerMillisecond);
        }

        /// <summary>提供 <c>Microsecond</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 Microsecond() const noexcept
        {
            return static_cast<UInt32>((TicksOfDay() % TicksPerMillisecond) / TicksPerMicrosecond);
        }

        /// <summary>当年的第几天（1 起）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 DayOfYear() const noexcept
        {
            Int64 year = 0;
            UInt32 month = 0;
            UInt32 day = 0;
            Implementation::CivilFromDays(DaysSinceEpoch(), year, month, day);
            Int64 firstDay = Implementation::DaysFromCivil(year, 1, 1);
            return static_cast<UInt32>(DaysSinceEpoch() - firstDay + 1);
        }

        /// <summary>提供 <c>Weekday</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DayOfWeek Weekday() const noexcept
        {
            // 1970-01-01 是星期四
            Int64 index = (DaysSinceEpoch() + 4) % 7;
            if (index < 0)
            {
                index += 7;
            }
            return static_cast<DayOfWeek>(index);
        }

        /// <summary>判断 <c>IsLeapYear</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsLeapYear() const noexcept
        {
            return Implementation::IsLeapYear(Year());
        }

        /// <summary>当天零点</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] DateTime Date() const noexcept
        {
            return DateTime(DaysSinceEpoch() * TicksPerDay, kind);
        }

        /// <summary>当天已过去的时间</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] TimeSpan TimeOfDay() const noexcept
        {
            return TimeSpan(TicksOfDay());
        }

        // --------------------------------------------------------------------
        // 时区
        // --------------------------------------------------------------------
        /// <summary>提供 <c>ToUniversalTime</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] DateTime ToUniversalTime() const noexcept
        {
            if (kind == DateTimeKind::Local)
            {
                return DateTime(ticks - Implementation::LocalOffsetTicks(), DateTimeKind::Utc);
            }
            return DateTime(ticks, DateTimeKind::Utc);
        }

        /// <summary>提供 <c>ToLocalTime</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] DateTime ToLocalTime() const noexcept
        {
            if (kind == DateTimeKind::Utc || kind == DateTimeKind::Unspecified)
            {
                return DateTime(ticks + Implementation::LocalOffsetTicks(), DateTimeKind::Local);
            }
            return *this;
        }

        // --------------------------------------------------------------------
        // 加减
        // --------------------------------------------------------------------
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DateTime AddTicks(Int64 count) const noexcept
        {
            return DateTime(ticks + count, kind);
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DateTime AddMicroseconds(Int64 count) const noexcept
        {
            return AddTicks(count * TicksPerMicrosecond);
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DateTime AddMilliseconds(Int64 count) const noexcept
        {
            return AddTicks(count * TicksPerMillisecond);
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DateTime AddSeconds(Int64 count) const noexcept
        {
            return AddTicks(count * TicksPerSecond);
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DateTime AddMinutes(Int64 count) const noexcept
        {
            return AddTicks(count * TicksPerMinute);
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DateTime AddHours(Int64 count) const noexcept
        {
            return AddTicks(count * TicksPerHour);
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DateTime AddDays(Int64 count) const noexcept
        {
            return AddTicks(count * TicksPerDay);
        }

        /// <summary>加月份：按日历推进，目标月天数不足时取月末</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DateTime AddMonths(Int64 count) const noexcept
        {
            Int64 year = Year();
            Int64 monthIndex = static_cast<Int64>(Month()) - 1 + count;
            Int64 newYear = year + (monthIndex >= 0 ? monthIndex / 12 : (monthIndex - 11) / 12);
            Int64 newMonth = monthIndex - (newYear - year) * 12 + 1;

            UInt32 daysInTarget = Implementation::DaysInMonth(newYear, static_cast<UInt32>(newMonth));
            UInt32 day = Day();
            if (day > daysInTarget)
            {
                day = daysInTarget;
            }
            DateTime date = FromComponents(newYear, static_cast<UInt32>(newMonth), day, 0, 0, 0, 0);
            return DateTime(date.ticks + TicksOfDay(), kind);
        }

        /// <summary>加年份：2 月 29 日在平年退到 2 月 28 日</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] DateTime AddYears(Int64 count) const noexcept
        {
            return AddMonths(count * 12);
        }

        // --------------------------------------------------------------------
        // 运算与比较
        // --------------------------------------------------------------------
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] TimeSpan operator-(const DateTime& other) const noexcept
        {
            return TimeSpan(ticks - other.ticks);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="span">输入参数 <c>span</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] DateTime operator+(const TimeSpan& span) const noexcept
        {
            return DateTime(ticks + span.Ticks(), kind);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="span">输入参数 <c>span</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] DateTime operator-(const TimeSpan& span) const noexcept
        {
            return DateTime(ticks - span.Ticks(), kind);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator==(const DateTime& other) const noexcept
        {
            return ticks == other.ticks;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator!=(const DateTime& other) const noexcept
        {
            return ticks != other.ticks;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator<(const DateTime& other) const noexcept
        {
            return ticks < other.ticks;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator<=(const DateTime& other) const noexcept
        {
            return ticks <= other.ticks;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator>(const DateTime& other) const noexcept
        {
            return ticks > other.ticks;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator>=(const DateTime& other) const noexcept
        {
            return ticks >= other.ticks;
        }

        // --------------------------------------------------------------------
        // 格式化
        // --------------------------------------------------------------------
        /// <summary>ISO 8601：yyyy-MM-ddTHH:mm:ss.fffffff（Utc 时追加 'Z'，秒以下为 0 时省略）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            AppendDateTime(builder, ticks);
            if (kind == DateTimeKind::Utc)
            {
                builder.Append('Z');
            }
            return builder.ToStringMove();
        }

        /// <summary>
        /// 按 .NET 标准/自定义格式串输出（InvariantCulture，详见 DateTimeFormat.h）。
        /// </summary>
        /// <param name="format">
        /// 格式串，例如 "d" / "O" / "yyyy-MM-dd HH:mm:ss"。空串等价于 "G"。
        /// </param>
        /// <returns>格式化后的字符串。</returns>
        [[nodiscard]] String ToString(StringView format) const
        {
            DateTimeFormatDetail::FormatBuffer buffer;
            if (!FormatInto(buffer, format))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return String(buffer.Data(), buffer.Length());
        }

        /// <summary>把格式化结果写入调用方缓冲区；空间不足或格式串非法时返回 false。</summary>
        /// <param name="destination">目标字符视图。</param>
        /// <param name="written">输出：实际写入字符数。</param>
        /// <param name="format">格式串。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] bool TryFormat(Collections::Span<char> destination, SizeType& written,
                                     StringView format) const noexcept
        {
            DateTimeFormatDetail::FormatBuffer buffer;
            if (!FormatInto(buffer, format))
            {
                written = 0;
                return false;
            }
            return DateTimeFormatDetail::TryCopyTo(buffer, destination, written);
        }

        /// <summary>只输出日期部分：yyyy-MM-dd</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String ToDateString() const
        {
            StringBuilder builder;
            Int64 days = DaysSinceEpoch();
            Int64 year = 0;
            UInt32 month = 0;
            UInt32 day = 0;
            Implementation::CivilFromDays(days, year, month, day);
            AppendNumber(builder, year, 4);
            builder.Append('-');
            AppendNumber(builder, month, 2);
            builder.Append('-');
            AppendNumber(builder, day, 2);
            return builder.ToStringMove();
        }

        /// <summary>解析 ISO 8601；失败返回 false 且不修改 out</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="out">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool TryParse(const char* text, DateTime& out) noexcept;

        /// <summary>解析 ISO 8601（指针 + 长度：视图落在长串中间也安全）。</summary>
        /// <param name="data">字符起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <param name="out">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        static bool TryParse(const char* data, SizeType length, DateTime& out) noexcept;

        /// <summary>解析 ISO 8601（零拷贝视图）。</summary>
        /// <param name="text">日期文本。</param>
        /// <param name="out">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        static bool TryParse(StringView text, DateTime& out) noexcept;

        /// <summary>解析 ISO 8601（String）。</summary>
        /// <param name="text">日期文本。</param>
        /// <param name="out">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        static bool TryParse(const String& text, DateTime& out) noexcept;

        /// <summary>解析 ISO 8601，失败抛 <c>Runtime::FormatException</c>。</summary>
        /// <param name="text">日期文本。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static DateTime Parse(StringView text);

        /// <summary>解析 ISO 8601，失败抛 <c>Runtime::FormatException</c>。</summary>
        /// <param name="text">日期文本。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static DateTime Parse(const char* text);

        /// <summary>解析 ISO 8601，失败抛 <c>Runtime::FormatException</c>。</summary>
        /// <param name="text">日期文本。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static DateTime Parse(const String& text);

        /// <summary>
        /// 按格式串精确解析（对应 .NET 的 <c>DateTime.TryParseExact</c>）。
        /// </summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="format">格式串，标准单字符或自定义模式。</param>
        /// <param name="out">输出：解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        /// <remarks>
        /// 与 .NET 的差异见 DateTimeParse.h：缺省的年月日不回退到"今天"，
        /// 偏移只解析不应用（"Z" 仍会把 Kind 置为 Utc）。
        /// </remarks>
        [[nodiscard]] static bool TryParseExact(StringView text, StringView format,
                                                DateTime& out) noexcept
        {
            DateTimeExactParseDetail::ParseResult parsed;
            if (!DateTimeExactParseDetail::ParseDateTimeExact(text, format, parsed))
            {
                return false;
            }
            const Int64 days = Implementation::DaysFromCivil(
                parsed.year, static_cast<UInt32>(parsed.month), static_cast<UInt32>(parsed.day));
            const Int64 ticksWithFraction = days * TicksPerDay +
                static_cast<Int64>(parsed.hour) * TicksPerHour +
                static_cast<Int64>(parsed.minute) * TicksPerMinute +
                static_cast<Int64>(parsed.second) * TicksPerSecond +
                parsed.fractionTicks;
            out = FromTicks(ticksWithFraction,
                            parsed.utc ? DateTimeKind::Utc : DateTimeKind::Unspecified);
            return true;
        }

        /// <summary>按格式串精确解析，失败抛 <c>Runtime::FormatException</c>。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="format">格式串。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static DateTime ParseExact(StringView text, StringView format)
        {
            DateTime value;
            if (!TryParseExact(text, format, value))
            {
                ASL_THROW(Runtime::FormatException,
                          String("String was not recognized as a valid DateTime."));
            }
            return value;
        }

    private:
        /// <summary>
        /// 把当前值拆成格式引擎需要的字段。
        /// <paramref name="useUtc"/> 为 true 时先转 UTC（"u" / "U" / "R" 这类标准格式要求）。
        /// </summary>
        /// <param name="useUtc">是否先转成 UTC。</param>
        /// <returns>字段集合。</returns>
        [[nodiscard]] DateTimeFormatDetail::Components BuildComponents(bool useUtc) const noexcept
        {
            const DateTime value = useUtc ? ToUniversalTime() : *this;
            DateTimeFormatDetail::Components parts;
            parts.year = value.Year();
            parts.month = static_cast<Int32>(value.Month());
            parts.day = static_cast<Int32>(value.Day());
            parts.weekday = static_cast<Int32>(value.Weekday());
            parts.hour = static_cast<Int32>(value.Hour());
            parts.minute = static_cast<Int32>(value.Minute());
            parts.second = static_cast<Int32>(value.Second());
            const Int64 remainder = value.Ticks() % TicksPerSecond;
            parts.fractionTicks = remainder < 0 ? remainder + TicksPerSecond : remainder;

            // .NET 口径：Utc 的 K 输出 'Z'、偏移为 0；Local 输出实际偏移；
            // Unspecified 的 K 为空串，但 z / zzz 仍按本地偏移输出。
            if (value.kind == DateTimeKind::Utc)
            {
                parts.kind = 1;
                parts.offsetMinutes = 0;
            }
            else
            {
                parts.kind = (value.kind == DateTimeKind::Local) ? 2 : 0;
                parts.offsetMinutes = static_cast<Int32>(
                    Implementation::LocalOffsetTicks() / TicksPerMinute);
            }
            return parts;
        }

        /// <summary>把当前值按格式串写进缓冲区。</summary>
        /// <param name="buffer">输出缓冲区。</param>
        /// <param name="format">格式串。</param>
        /// <returns>格式串合法且未溢出时为 true。</returns>
        [[nodiscard]] bool FormatInto(DateTimeFormatDetail::FormatBuffer& buffer,
                                      StringView format) const noexcept
        {
            const bool useUtc = DateTimeFormatDetail::StandardNeedsUtc(
                DateTimeFormatDetail::Target::DateTime, format);
            return DateTimeFormatDetail::FormatDateTime(buffer, format, BuildComponents(useUtc));
        }

        /// <summary>提供 <c>TicksOfDay</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Int64 TicksOfDay() const noexcept
        {
            Int64 remainder = ticks % TicksPerDay;
            return remainder < 0 ? remainder + TicksPerDay : remainder;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="width">宽度（元素或像素列数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void AppendNumber(StringBuilder& builder, Int64 value, int width)
        {
            char buffer[24];
            int length = 0;
            Int64 remaining = value;
            do
            {
                buffer[length++] = static_cast<char>('0' + (remaining % 10));
                remaining /= 10;
            } while (remaining != 0);

            for (int i = length; i < width; ++i)
            {
                builder.Append('0');
            }
            while (length > 0)
            {
                builder.Append(buffer[--length]);
            }
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="tickValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void AppendDateTime(StringBuilder& builder, Int64 tickValue)
        {
            Int64 days = tickValue >= 0 ? tickValue / TicksPerDay
                                        : -((-tickValue + TicksPerDay - 1) / TicksPerDay);
            Int64 remainder = tickValue - days * TicksPerDay;

            Int64 year = 0;
            UInt32 month = 0;
            UInt32 day = 0;
            Implementation::CivilFromDays(days, year, month, day);

            AppendNumber(builder, year, 4);
            builder.Append('-');
            AppendNumber(builder, month, 2);
            builder.Append('-');
            AppendNumber(builder, day, 2);
            builder.Append('T');
            AppendNumber(builder, remainder / TicksPerHour, 2);
            builder.Append(':');
            AppendNumber(builder, (remainder % TicksPerHour) / TicksPerMinute, 2);
            builder.Append(':');
            AppendNumber(builder, (remainder % TicksPerMinute) / TicksPerSecond, 2);

            Int64 fraction = remainder % TicksPerSecond;
            if (fraction != 0)
            {
                builder.Append('.');
                char digits[7];
                for (int i = 6; i >= 0; --i)
                {
                    digits[i] = static_cast<char>('0' + (fraction % 10));
                    fraction /= 10;
                }
                int length = 7;
                while (length > 0 && digits[length - 1] == '0')
                {
                    --length;
                }
                for (int i = 0; i < length; ++i)
                {
                    builder.Append(digits[i]);
                }
            }
        }
    };

    // ------------------------------------------------------------------------
    // 内联实现：现在时刻（依赖平台时钟）
    // ------------------------------------------------------------------------
    /// <summary>函数 <c>UtcNow</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline DateTime DateTime::UtcNow() noexcept
    {
#if defined(_WIN32)
        FILETIME fileTime;
        GetSystemTimeAsFileTime(&fileTime);
        UInt64 value = (static_cast<UInt64>(fileTime.dwHighDateTime) << 32) | fileTime.dwLowDateTime;
        // FILETIME 从 1601-01-01 起、单位 100ns；换算到 1970 需要减去 11644473600 秒
        constexpr UInt64 epochDifference = 116444736000000000ull;
        Int64 epochTicks = static_cast<Int64>(value) - static_cast<Int64>(epochDifference);
        return DateTime(epochTicks, DateTimeKind::Utc);
#else
        timespec now{};
        clock_gettime(CLOCK_REALTIME, &now);
        Int64 epochTicks = static_cast<Int64>(now.tv_sec) * TicksPerSecond +
                           static_cast<Int64>(now.tv_nsec) / 100;
        return DateTime(epochTicks, DateTimeKind::Utc);
#endif
    }

    /// <summary>函数 <c>Now</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline DateTime DateTime::Now() noexcept
    {
        DateTime utc = UtcNow();
        return DateTime(utc.ticks + Implementation::LocalOffsetTicks(), DateTimeKind::Local);
    }

    // ------------------------------------------------------------------------
    // ISO 8601 解析
    //   支持：yyyy-MM-dd[Thh:mm[:ss[.fffffff]][Z|±hh:mm]]
    //   分隔符同时接受 'T' 与空格；不接受两位年份、周日期等扩展写法。
    // ------------------------------------------------------------------------
    /// <summary>函数 <c>TryParse</c>：按参数完成对应操作。</summary>
    /// <param name="text">输入参数 <c>text</c>。</param>
    /// <param name="out">输入参数 <c>out</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool DateTime::TryParse(const char* text, DateTime& out) noexcept
    {
        if (text == nullptr)
        {
            return false;
        }

        const char* cursor = text;
        auto readDigits = [&cursor](int count, Int64& value) -> bool
        {
            value = 0;
            for (int i = 0; i < count; ++i)
            {
                if (cursor[i] < '0' || cursor[i] > '9')
                {
                    return false;
                }
                value = value * 10 + (cursor[i] - '0');
            }
            cursor += count;
            return true;
        };
        auto readFixed = [&cursor](char expected) -> bool
        {
            if (*cursor != expected)
            {
                return false;
            }
            ++cursor;
            return true;
        };

        Int64 year = 0;
        Int64 month = 0;
        Int64 day = 0;
        if (!readDigits(4, year) || !readFixed('-') ||
            !readDigits(2, month) || !readFixed('-') ||
            !readDigits(2, day))
        {
            return false;
        }
        if (month < 1 || month > 12 || day < 1 ||
            day > static_cast<Int64>(Implementation::DaysInMonth(year, static_cast<UInt32>(month))))
        {
            return false;
        }

        Int64 hour = 0;
        Int64 minute = 0;
        Int64 second = 0;
        Int64 fractionTicks = 0;
        bool hasTime = false;

        if (*cursor == 'T' || *cursor == 't' || *cursor == ' ')
        {
            ++cursor;
            if (!readDigits(2, hour) || !readFixed(':') || !readDigits(2, minute))
            {
                return false;
            }
            if (*cursor == ':')
            {
                ++cursor;
                if (!readDigits(2, second))
                {
                    return false;
                }
            }
            if (*cursor == '.' || *cursor == ',')
            {
                ++cursor;
                int digits = 0;
                while (*cursor >= '0' && *cursor <= '9' && digits < 7)
                {
                    fractionTicks = fractionTicks * 10 + (*cursor - '0');
                    ++cursor;
                    ++digits;
                }
                if (digits == 0)
                {
                    return false;
                }
                while (digits < 7)
                {
                    fractionTicks *= 10;
                    ++digits;
                }
            }
            if (hour > 23 || minute > 59 || second > 60)
            {
                return false;
            }
            hasTime = true;
        }

        Int64 offsetTicks = 0;
        DateTimeKind kind = DateTimeKind::Unspecified;
        if (*cursor == 'Z' || *cursor == 'z')
        {
            ++cursor;
            kind = DateTimeKind::Utc;
        }
        else if (*cursor == '+' || *cursor == '-')
        {
            int sign = (*cursor == '-') ? -1 : 1;
            ++cursor;
            Int64 offsetHour = 0;
            Int64 offsetMinute = 0;
            if (!readDigits(2, offsetHour))
            {
                return false;
            }
            if (*cursor == ':')
            {
                ++cursor;
                if (!readDigits(2, offsetMinute))
                {
                    return false;
                }
            }
            offsetTicks = sign * (offsetHour * TicksPerHour + offsetMinute * TicksPerMinute);
            kind = DateTimeKind::Utc;
        }

        while (*cursor == ' ')
        {
            ++cursor;
        }
        if (*cursor != '\0')
        {
            return false;
        }

        Int64 days = Implementation::DaysFromCivil(year, static_cast<UInt32>(month), static_cast<UInt32>(day));
        Int64 tickValue = days * TicksPerDay +
                          hour * TicksPerHour +
                          minute * TicksPerMinute +
                          second * TicksPerSecond +
                          fractionTicks;
        tickValue -= offsetTicks;

        out = DateTime(tickValue, hasTime ? kind : DateTimeKind::Unspecified);
        return true;
    }

    // ------------------------------------------------------------------------
    //  (指针, 长度) / StringView / String 入口
    //
    //  上面的核心按 C 字符串扫描（靠 '\0' 判结束），因此这里先把视图内容搬到
    //  以 '\0' 结尾的临时缓冲——否则视图落在长串中间时会把后面的字符当输入。
    // ------------------------------------------------------------------------
    /// <summary>函数 <c>TryParse</c>：按参数完成对应操作。</summary>
    /// <param name="data">输入参数 <c>data</c>。</param>
    /// <param name="length">输入参数 <c>length</c>。</param>
    /// <param name="out">输入参数 <c>out</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool DateTime::TryParse(const char* data, SizeType length, DateTime& out) noexcept
    {
        if (data == nullptr)
        {
            return false;
        }
        char stackBuffer[64];
        String heapBuffer;
        const char* text = stackBuffer;
        if (length < sizeof(stackBuffer))
        {
            std::memcpy(static_cast<void*>(stackBuffer), static_cast<const void*>(data), length);
            stackBuffer[length] = '\0';
        }
        else
        {
            heapBuffer = String(data, length);
            text = heapBuffer.CStr();
        }
        return TryParse(text, out);
    }

    /// <summary>函数 <c>TryParse</c>：按参数完成对应操作。</summary>
    /// <param name="text">输入参数 <c>text</c>。</param>
    /// <param name="out">输入参数 <c>out</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool DateTime::TryParse(StringView text, DateTime& out) noexcept
    {
        return TryParse(text.Data(), text.Length(), out);
    }

    /// <summary>函数 <c>TryParse</c>：按参数完成对应操作。</summary>
    /// <param name="text">输入参数 <c>text</c>。</param>
    /// <param name="out">输入参数 <c>out</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool DateTime::TryParse(const String& text, DateTime& out) noexcept
    {
        return TryParse(text.Data(), text.Length(), out);
    }

    /// <summary>函数 <c>Parse</c>：按参数完成对应操作。</summary>
    /// <param name="text">输入参数 <c>text</c>。</param>
    /// <returns>操作结果。</returns>
    inline DateTime DateTime::Parse(StringView text)
    {
        DateTime result;
        if (!TryParse(text, result))
        {
            ASL_THROW(Runtime::FormatException, String("String was not recognized as a valid DateTime."));
        }
        return result;
    }

    /// <summary>函数 <c>Parse</c>：按参数完成对应操作。</summary>
    /// <param name="text">输入参数 <c>text</c>。</param>
    /// <returns>操作结果。</returns>
    inline DateTime DateTime::Parse(const char* text)
    {
        DateTime result;
        if (!TryParse(text, result))
        {
            ASL_THROW(Runtime::FormatException, String("String was not recognized as a valid DateTime."));
        }
        return result;
    }

    /// <summary>函数 <c>Parse</c>：按参数完成对应操作。</summary>
    /// <param name="text">输入参数 <c>text</c>。</param>
    /// <returns>操作结果。</returns>
    inline DateTime DateTime::Parse(const String& text)
    {
        return Parse(text.View());
    }

}  // namespace ASL::Time

namespace ASL
{
    // 与 System.DateTime 对齐：类型同时以 ASL::DateTime 可见
    /// <summary>别名 <c>Time::DateTime</c>：等价于声明中的目标类型。</summary>
    using Time::DateTime;
    /// <summary>别名 <c>Time::DateTimeKind</c>：等价于声明中的目标类型。</summary>
    using Time::DateTimeKind;
}  // namespace ASL
