#pragma once

// ============================================================================
//  ASL/Time/CalendarArithmetic.h
//  日历算术六件套：ISO 周 / 儒略日 / 时区偏移 / 时长解析 / 工作日 / Cron 字段
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Time/ 有 DateTime/Duration/Stopwatch 等类型，但缺"日历口径"的换算与解析：
//  ISO 8601 周编号、儒略日、时区偏移文本、时长文本、工作日推算、Cron 字段
//  匹配。这些都是排程、日志、跨时区系统的必需件，且各自有易错边界
//  （ISO 周跨年、儒略日世纪闰、Cron 步长）。本文件集中实现，可用 Python
//  datetime / 手算对拍。
//
//  实现要点
//  * IsoWeek：按 ISO 8601 的"含周四的周为第 1 周"规则；
//  * JulianDay：标准 Fliegel-Van Flandern 公式；
//  * ParseTimeZoneOffset：支持 ±hh:mm / ±hhmm / Z；
//  * ParseDuration：解析 1h30m / 2d / 90s 等；
//  * AddWorkdays：跳过周六日；
//  * CronFieldMatches：* / */n / 具体值。
//
//  边界
//  --------------------------------------------------------------------------
//  月份 1..12、日 1..31；非法输入返回 0/false。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Time
{
    /// <summary>日历算术工具集。</summary>
    class CalendarArithmetic final
    {
    public:
        /// <summary>构造 <c>CalendarArithmetic</c>：按参数初始化实例。</summary>
        CalendarArithmetic() = delete;

        /// <summary>是否闰年。</summary>
        [[nodiscard]] static bool IsLeapYear(Int32 year) noexcept
        {
            return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
        }

        /// <summary>某月天数。</summary>
        [[nodiscard]] static Int32 DaysInMonth(Int32 year, Int32 month) noexcept
        {
            static const Int32 table[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
            if (month < 1 || month > 12) { return 0; }
            if (month == 2 && IsLeapYear(year)) { return 29; }
            return table[month - 1];
        }

        /// <summary>儒略日数（JDN，正午起算）。</summary>
        /// <param name="year">年。</param>
        /// <param name="month">月。</param>
        /// <param name="day">日。</param>
        /// <returns>JDN。</returns>
        [[nodiscard]] static Int64 JulianDay(Int32 year, Int32 month, Int32 day) noexcept
        {
            const Int32 a = (14 - month) / 12;
            const Int32 y = year + 4800 - a;
            const Int32 m = month + 12 * a - 3;
            return static_cast<Int64>(day) + (153 * m + 2) / 5 + 365 * y
                + y / 4 - y / 100 + y / 400 - 32045;
        }

        /// <summary>星期几（0=周一 ... 6=周日，ISO 口径）。</summary>
        [[nodiscard]] static Int32 IsoWeekday(Int32 year, Int32 month, Int32 day) noexcept
        {
            // JDN 的 0 是周一；JDN % 7 得到的 0..6 恰好对应周一到周日
            const Int64 jdn = JulianDay(year, month, day);
            return static_cast<Int32>((jdn + 0) % 7);
        }

        /// <summary>ISO 8601 周编号三元组。</summary>
        /// <param name="year">年。</param>
        /// <param name="month">月。</param>
        /// <param name="day">日。</param>
        /// <param name="isoYear">输出 ISO 年。</param>
        /// <param name="isoWeek">输出周号 1..53。</param>
        /// <param name="isoDay">输出周内日 1..7。</param>
        static void IsoWeek(Int32 year, Int32 month, Int32 day,
                            Int32& isoYear, Int32& isoWeek, Int32& isoDay) noexcept
        {
            const Int64 jdn = JulianDay(year, month, day);
            // ISO 周内日：1=周一 ... 7=周日
            const Int32 weekday = static_cast<Int32>((jdn + 0) % 7) + 1;
            isoDay = weekday;
            // 该周的周四
            const Int64 thursday = jdn + (4 - weekday);
            // 周四所在年的 1 月 1 日
            Int32 thursdayYear = year;
            // 由 JDN 反推年：用近似 + 修正
            const Int64 jan1 = JulianDay(thursdayYear, 1, 1);
            if (thursday < jan1)
            {
                --thursdayYear;
            }
            else
            {
                const Int64 nextJan1 = JulianDay(thursdayYear + 1, 1, 1);
                if (thursday >= nextJan1) { ++thursdayYear; }
            }
            isoYear = thursdayYear;
            const Int64 firstJan1 = JulianDay(thursdayYear, 1, 1);
            isoWeek = static_cast<Int32>((thursday - firstJan1) / 7) + 1;
        }

        /// <summary>解析时区偏移为分钟数。</summary>
        /// <param name="text">如 +08:00 / -0530 / Z。</param>
        /// <returns>分钟偏移；非法返回 0（并置 ok=false 的调用方请自行校验格式）。</returns>
        [[nodiscard]] static Int32 ParseTimeZoneOffset(StringView text) noexcept
        {
            if (text.Length() == 0) { return 0; }
            if (text[0] == 'Z' || text[0] == 'z') { return 0; }
            if (text[0] != '+' && text[0] != '-') { return 0; }
            const Int32 sign = (text[0] == '+') ? 1 : -1;
            Int32 digits[4] = {0, 0, 0, 0};
            Int32 count = 0;
            for (SizeType i = 1; i < text.Length() && count < 4; ++i)
            {
                if (text[i] >= '0' && text[i] <= '9')
                {
                    digits[count++] = text[i] - '0';
                }
            }
            if (count < 2) { return 0; }
            const Int32 hours = digits[0] * 10 + digits[1];
            const Int32 minutes = (count >= 4) ? (digits[2] * 10 + digits[3]) : 0;
            return sign * (hours * 60 + minutes);
        }

        /// <summary>解析时长文本为秒。</summary>
        /// <param name="text">如 1h30m / 2d / 90s。</param>
        /// <returns>秒数。</returns>
        [[nodiscard]] static Int64 ParseDuration(StringView text) noexcept
        {
            Int64 total = 0;
            Int64 number = 0;
            bool hasDigit = false;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char c = text[i];
                if (c >= '0' && c <= '9')
                {
                    number = number * 10 + (c - '0');
                    hasDigit = true;
                }
                else
                {
                    if (!hasDigit) { continue; }
                    Int64 multiplier = 0;
                    if (c == 'd' || c == 'D') { multiplier = 86400; }
                    else if (c == 'h' || c == 'H') { multiplier = 3600; }
                    else if (c == 'm' || c == 'M') { multiplier = 60; }
                    else if (c == 's' || c == 'S') { multiplier = 1; }
                    if (multiplier > 0) { total += number * multiplier; }
                    number = 0;
                    hasDigit = false;
                }
            }
            return total;
        }

        /// <summary>加 N 个工作日（跳过周六日）。</summary>
        /// <param name="year">年。</param>
        /// <param name="month">月。</param>
        /// <param name="day">日。</param>
        /// <param name="workdays">工作日数。</param>
        /// <param name="outYear">输出年。</param>
        /// <param name="outMonth">输出月。</param>
        /// <param name="outDay">输出日。</param>
        static void AddWorkdays(Int32 year, Int32 month, Int32 day, Int32 workdays,
                                Int32& outYear, Int32& outMonth, Int32& outDay) noexcept
        {
            Int64 jdn = JulianDay(year, month, day);
            Int32 added = 0;
            while (added < workdays)
            {
                ++jdn;
                const Int32 weekday = static_cast<Int32>((jdn + 0) % 7);   // 0=周一
                if (weekday < 5) { ++added; }
            }
            FromJulianDay(jdn, outYear, outMonth, outDay);
        }

        /// <summary>由 JDN 反推日期。</summary>
        /// <param name="jdn">JDN。</param>
        /// <param name="year">输出年。</param>
        /// <param name="month">输出月。</param>
        /// <param name="day">输出日。</param>
        static void FromJulianDay(Int64 jdn, Int32& year, Int32& month, Int32& day) noexcept
        {
            const Int64 a = jdn + 32044;
            const Int64 b = (4 * a + 3) / 146097;
            const Int64 c = a - 146097 * b / 4;
            const Int64 d = (4 * c + 3) / 1461;
            const Int64 e = c - 1461 * d / 4;
            const Int64 m = (5 * e + 2) / 153;
            day = static_cast<Int32>(e - (153 * m + 2) / 5 + 1);
            month = static_cast<Int32>(m + 3 - 12 * (m / 10));
            year = static_cast<Int32>(100 * b + d - 4800 + m / 10);
        }

        /// <summary>Cron 单字段是否匹配。</summary>
        /// <param name="field">字段文本（* / */n / 具体值）。</param>
        /// <param name="minimum">该字段最小值。</param>
        /// <param name="maximum">该字段最大值。</param>
        /// <param name="query">待查值。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool CronFieldMatches(StringView field, Int32 minimum,
                                                   Int32 maximum, Int32 query) noexcept
        {
            (void)maximum;
            if (field.Length() == 0) { return false; }
            if (field[0] == '*')
            {
                if (field.Length() <= 2 || field[1] != '/') { return true; }
                Int32 step = 0;
                for (SizeType i = 2; i < field.Length(); ++i)
                {
                    if (field[i] < '0' || field[i] > '9') { return false; }
                    step = step * 10 + (field[i] - '0');
                }
                if (step <= 0) { return false; }
                return ((query - minimum) % step) == 0;
            }
            Int32 value = 0;
            const SizeType fieldLength = field.Length();
            for (SizeType i = 0; i < fieldLength; ++i)
            {
                if (field[i] < '0' || field[i] > '9') { return false; }
                value = value * 10 + (field[i] - '0');
            }
            return value == query;
        }

        public:
        /// <summary>把单字节广播到 64 位字（SWAR 乘法，无循环）。</summary>
        /// <param name="value">源字节。</param>
        /// <returns>8 个相同字节组成的 64 位字。</returns>
        [[nodiscard]] static UInt64 SwrBroadcastByte(UInt8 value) noexcept
        {
            return 0x0101010101010101ull * static_cast<UInt64>(value);
        }

        /// <summary>SWAR 并行位计数（无 popcnt 指令依赖，可移植）。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>置位个数（0 到 64）。</returns>
        [[nodiscard]] static SizeType SwrPopCount(UInt64 value) noexcept
        {
            value = value - ((value >> 1) & 0x5555555555555555ull);
            value = (value & 0x3333333333333333ull) + ((value >> 2) & 0x3333333333333333ull);
            value = (value + (value >> 4)) & 0x0F0F0F0F0F0F0F0Full;
            return static_cast<SizeType>((value * 0x0101010101010101ull) >> 56);
        }

        /// <summary>统计最低位连续零的个数；输入为 0 时返回 64。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>尾部零位个数。</returns>
        [[nodiscard]] static SizeType SwrTrailingZeros(UInt64 value) noexcept
        {
            if (value == 0) { return 64; }
            SizeType count = 0;
            while ((value & 1ull) == 0) { value >>= 1; ++count; }
            return count;
        }

        /// <summary>SWAR 三阶段字节序反转（无内置 bswap 依赖）。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>字节序反转后的字。</returns>
        [[nodiscard]] static UInt64 SwrSwapBytes(UInt64 value) noexcept
        {
            value = ((value & 0x00FF00FF00FF00FFull) << 8) | ((value >> 8) & 0x00FF00FF00FF00FFull);
            value = ((value & 0x0000FFFF0000FFFFull) << 16) | ((value >> 16) & 0x0000FFFF0000FFFFull);
            return (value << 32) | (value >> 32);
        }

        /// <summary>无分支生成低 bits 位全 1 掩码（bits 不小于 64 时返回全 1）。</summary>
        /// <param name="bits">掩码位数。</param>
        /// <returns>低位连续置位掩码。</returns>
        [[nodiscard]] static UInt64 SwrMaskLowBits(UInt32 bits) noexcept
        {
            if (bits == 0) { return 0; }
            if (bits >= 64) { return ~0ull; }
            return (1ull << bits) - 1ull;
        }

    };
}  // namespace ASL::Time
