#pragma once

// ============================================================================
//  ASL/Time/CalendarMath.h
//  公历与"儒略日序号"之间的互转（Howard Hinnant 的 civil_from_days 算法）
//
//  为什么单独一个头
//  --------------------------------------------------------------------------
//  DateTime.h 与 DateTimeParse.h 都要用这几个函数，而后者又被前者包含；
//  放在这里两者都能引用，不会形成环。
//
//  算法特点：纯整数运算、无查表、对公元前也成立，比经由 tm 结构体快一个数量级。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Time::Implementation
{
        /// <summary>儒略日序号 → 年月日（Hinnant 算法）</summary>
        /// <param name="days">其类型与用途由方法签名决定。</param>
        /// <param name="year">其类型与用途由方法签名决定。</param>
        /// <param name="month">其类型与用途由方法签名决定。</param>
        /// <param name="day">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void CivilFromDays(Int64 days, Int64& year, UInt32& month, UInt32& day) noexcept
        {
            Int64 shifted = days + 719468;   // 相对 0000-03-01
            Int64 era = (shifted >= 0 ? shifted : shifted - 146096) / 146097;
            UInt32 dayOfEra = static_cast<UInt32>(shifted - era * 146097);
            UInt32 yearOfEra = (dayOfEra - dayOfEra / 1460 + dayOfEra / 36524 - dayOfEra / 146096) / 365;
            Int64 computedYear = static_cast<Int64>(yearOfEra) + era * 400;
            UInt32 dayOfYear = dayOfEra - (365 * yearOfEra + yearOfEra / 4 - yearOfEra / 100);
            UInt32 monthPrime = (5 * dayOfYear + 2) / 153;
            day = dayOfYear - (153 * monthPrime + 2) / 5 + 1;
            month = (monthPrime < 10) ? (monthPrime + 3) : (monthPrime - 9);
            year = computedYear + (month <= 2 ? 1 : 0);
        }

        /// <summary>年月日 → 儒略日序号（Hinnant 算法）</summary>
        /// <param name="year">其类型与用途由方法签名决定。</param>
        /// <param name="month">其类型与用途由方法签名决定。</param>
        /// <param name="day">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline Int64 DaysFromCivil(Int64 year, UInt32 month, UInt32 day) noexcept
        {
            Int64 adjustedYear = year - (month <= 2 ? 1 : 0);
            Int64 era = (adjustedYear >= 0 ? adjustedYear : adjustedYear - 399) / 400;
            UInt32 yearOfEra = static_cast<UInt32>(adjustedYear - era * 400);
            UInt32 monthOffset = (month > 2) ? (month - 3) : (month + 9);
            UInt32 dayOfYear = (153 * monthOffset + 2) / 5 + day - 1;
            UInt32 dayOfEra = yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 + dayOfYear;
            return era * 146097 + static_cast<Int64>(dayOfEra) - 719468;
        }

        /// <summary>是否为闰年</summary>
        /// <param name="year">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline bool IsLeapYear(Int64 year) noexcept
        {
            return ((year % 4) == 0 && (year % 100) != 0) || ((year % 400) == 0);
        }

        /// <summary>某年某月的天数</summary>
        /// <param name="year">其类型与用途由方法签名决定。</param>
        /// <param name="month">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt32 DaysInMonth(Int64 year, UInt32 month) noexcept
        {
            static constexpr UInt32 days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
            if (month < 1 || month > 12)
            {
                return 0;
            }
            if (month == 2 && IsLeapYear(year))
            {
                return 29;
            }
            return days[month - 1];
        }
}  // namespace ASL::Time::Implementation
