#pragma once

// ============================================================================
//  Extension/CronSchedule.h
//  CronSchedule —— 标准 5 字段 cron 表达式解析与下次触发时间
//
//  支持语法
//  --------------------------------------------------------------------------
//      minute hour day-of-month month day-of-week
//      *            任意值
//      5            单个值
//      1,3,5        列表
//      1-5          闭区间
//      */15         从最小值起按步长
//      1-10/2       区间内按步长
//      JAN..DEC / SUN..SAT 别名（大小写不敏感），周日用 0 或 7
//
//  cron 的经典 OR 规则：day-of-month 与 day-of-week **都受限**时取并集
//  （"每月 1 号或每周一"），只受限一个时按那一个判定；字段恰为 `*`
//  才算不受限（`*/2` 是受限的）。
//
//  时间运算走主库 Time/Implementation/CalendarMath.h 的纯整数公历算法，
//  不依赖本地时区 / tm / 系统日历。Next 用「月→日→时→分」分层跳跃，
//  不是逐分钟暴力扫描；遇到永不可能满足的表达式会在有限步内返回 false。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"
#include "../../ASL/Time/CalendarMath.h"

#include <utility>

namespace ASL::Utility
{
    /// <summary>一个本地时间点（不含秒、不含时区）。</summary>
    struct CronTime
    {
        /// <summary>年份（公历）。</summary>
        Int32 Year = 1970;
        /// <summary>月份 1..12。</summary>
        UInt32 Month = 1;
        /// <summary>日 1..31。</summary>
        UInt32 Day = 1;
        /// <summary>小时 0..23。</summary>
        UInt32 Hour = 0;
        /// <summary>分钟 0..59。</summary>
        UInt32 Minute = 0;
    };

    /// <summary>标准 5 字段 cron 调度表达式。</summary>
    class CronSchedule final
    {
    private:
        /// <summary>分钟位图（0..59）。</summary>
        UInt64 minuteMask_ = 0;
        /// <summary>小时位图（0..23）。</summary>
        UInt64 hourMask_ = 0;
        /// <summary>日期位图（1..31）。</summary>
        UInt64 dayMask_ = 0;
        /// <summary>月份位图（1..12）。</summary>
        UInt64 monthMask_ = 0;
        /// <summary>星期位图（0..7，7 与 0 同为周日）。</summary>
        UInt64 weekdayMask_ = 0;
        /// <summary>日期字段是否被限定。</summary>
        bool dayRestricted_ = false;
        /// <summary>星期字段是否被限定。</summary>
        bool weekdayRestricted_ = false;
        /// <summary>原始表达式。</summary>
        String source_;

        /// <summary>测试位图某一位。</summary>
        /// <param name="mask">位图。</param>
        /// <param name="bit">位下标。</param>
        /// <returns>置位时 true。</returns>
        [[nodiscard]] static bool Has(UInt64 mask, UInt32 bit) noexcept
        {
            return bit < 64 && (mask & (static_cast<UInt64>(1) << bit)) != 0;
        }

        /// <summary>把位图某一位打开。</summary>
        /// <param name="mask">位图。</param>
        /// <param name="bit">位下标。</param>
        static void Set(UInt64& mask, UInt32 bit) noexcept
        {
            if (bit < 64)
            {
                mask |= static_cast<UInt64>(1) << bit;
            }
        }

        /// <summary>把字符转成大写（仅 ASCII）。</summary>
        /// <param name="c">字符。</param>
        /// <returns>大写字符。</returns>
        [[nodiscard]] static char Upper(char c) noexcept
        {
            return (c >= 'a' && c <= 'z') ? static_cast<char>(c - 'a' + 'A') : c;
        }

        /// <summary>解析十进制非负整数。</summary>
        /// <param name="text">起始指针。</param>
        /// <param name="length">长度。</param>
        /// <param name="value">输出值。</param>
        /// <returns>全部为数字时 true。</returns>
        [[nodiscard]] static bool ParseNumber(const char* text, SizeType length, UInt32& value) noexcept
        {
            if (length == 0)
            {
                return false;
            }
            UInt32 result = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                if (text[i] < '0' || text[i] > '9')
                {
                    return false;
                }
                result = result * 10u + static_cast<UInt32>(text[i] - '0');
            }
            value = result;
            return true;
        }

        /// <summary>解析月份 / 星期别名。</summary>
        /// <param name="text">词（大小写不敏感）。</param>
        /// <param name="length">词长度。</param>
        /// <param name="isMonth">为 true 解析月份，否则解析星期。</param>
        /// <param name="value">输出值。</param>
        /// <returns>识别成功时 true。</returns>
        [[nodiscard]] static bool ParseName(const char* text, SizeType length,
                                            bool isMonth, UInt32& value) noexcept
        {
            static const char* const monthNames[12] = {
                "JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                "JUL", "AUG", "SEP", "OCT", "NOV", "DEC" };
            static const char* const weekdayNames[7] = {
                "SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT" };
            if (length != 3)
            {
                return false;
            }
            char buffer[3] = { Upper(text[0]), Upper(text[1]), Upper(text[2]) };
            const UInt32 count = isMonth ? 12u : 7u;
            for (UInt32 i = 0; i < count; ++i)
            {
                const char* candidate = isMonth ? monthNames[i] : weekdayNames[i];
                if (buffer[0] == candidate[0] && buffer[1] == candidate[1] &&
                    buffer[2] == candidate[2])
                {
                    value = isMonth ? i + 1u : i;
                    return true;
                }
            }
            return false;
        }

        /// <summary>解析单个值（数字或别名）。</summary>
        /// <param name="text">词。</param>
        /// <param name="isMonth">是否月份字段。</param>
        /// <param name="isWeekday">是否星期字段。</param>
        /// <param name="value">输出值。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool ParseAtom(StringView text, bool isMonth,
                                            bool isWeekday, UInt32& value) noexcept
        {
            if (ParseNumber(text.Data(), text.Length(), value))
            {
                return true;
            }
            if (isMonth || isWeekday)
            {
                return ParseName(text.Data(), text.Length(), isMonth, value);
            }
            return false;
        }

        /// <summary>解析一个字段，生成位图。</summary>
        /// <param name="field">字段文本。</param>
        /// <param name="minimum">最小值。</param>
        /// <param name="maximum">最大值。</param>
        /// <param name="isMonth">是否月份字段。</param>
        /// <param name="isWeekday">是否星期字段。</param>
        /// <param name="mask">输出位图。</param>
        /// <param name="restricted">输出：是否受限（恰为 * 时 false）。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool ParseField(StringView field, UInt32 minimum, UInt32 maximum,
                                             bool isMonth, bool isWeekday,
                                             UInt64& mask, bool& restricted)
        {
            mask = 0;
            restricted = !(field.Length() == 1 && field[0] == '*');
            if (field.IsEmpty())
            {
                return false;
            }
            SizeType start = 0;
            for (SizeType i = 0; i <= field.Length(); ++i)
            {
                if (i != field.Length() && field[i] != ',')
                {
                    continue;
                }
                StringView item = field.SubString(start, i - start);
                if (!ParseItem(item, minimum, maximum, isMonth, isWeekday, mask))
                {
                    return false;
                }
                start = i + 1;
            }
            return mask != 0;
        }

        /// <summary>解析逗号列表中的一项。</summary>
        /// <param name="item">项文本。</param>
        /// <param name="minimum">最小值。</param>
        /// <param name="maximum">最大值。</param>
        /// <param name="isMonth">是否月份字段。</param>
        /// <param name="isWeekday">是否星期字段。</param>
        /// <param name="mask">输出位图。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool ParseItem(StringView item, UInt32 minimum, UInt32 maximum,
                                            bool isMonth, bool isWeekday, UInt64& mask)
        {
            if (item.IsEmpty())
            {
                return false;
            }
            // 拆出可选的 /step
            SizeType slash = item.Length();
            for (SizeType i = 0; i < item.Length(); ++i)
            {
                if (item[i] == '/') { slash = i; break; }
            }
            StringView range = item.SubString(0, slash);
            UInt32 step = 1;
            if (slash < item.Length())
            {
                StringView stepText = item.SubString(slash + 1, item.Length() - slash - 1);
                if (!ParseNumber(stepText.Data(), stepText.Length(), step) || step == 0)
                {
                    return false;
                }
            }

            UInt32 low = minimum;
            UInt32 high = maximum;
            if (!(range.Length() == 1 && range[0] == '*'))
            {
                SizeType dash = range.Length();
                for (SizeType i = 0; i < range.Length(); ++i)
                {
                    if (range[i] == '-') { dash = i; break; }
                }
                StringView lowText = range.SubString(0, dash);
                if (!ParseAtom(lowText, isMonth, isWeekday, low))
                {
                    return false;
                }
                high = low;
                if (dash < range.Length())
                {
                    StringView highText = range.SubString(dash + 1, range.Length() - dash - 1);
                    if (!ParseAtom(highText, isMonth, isWeekday, high))
                    {
                        return false;
                    }
                }
            }
            if (low < minimum || high > maximum || low > high)
            {
                return false;
            }
            UInt32 value = low;
            while (value <= high)
            {
                Set(mask, value);
                if (isWeekday && value == 0)
                {
                    Set(mask, 7);          // 7 与 0 同为周日
                }
                if (step > high - value)
                {
                    break;                 // 避免无符号溢出
                }
                value += step;
            }
            return true;
        }

        /// <summary>年月日 → 当天 0 点对应的总分钟数。</summary>
        /// <param name="year">年。</param>
        /// <param name="month">月。</param>
        /// <param name="day">日。</param>
        /// <returns>自 1970-01-01 起的分钟数。</returns>
        [[nodiscard]] static Int64 MinutesAtMidnight(Int32 year, UInt32 month, UInt32 day) noexcept
        {
            return Time::Implementation::DaysFromCivil(year, month, day) * 1440;
        }

        /// <summary>总分钟数 → 时间点。</summary>
        /// <param name="totalMinutes">自 1970-01-01 起的分钟数。</param>
        /// <returns>时间点。</returns>
        [[nodiscard]] static CronTime FromMinutes(Int64 totalMinutes) noexcept
        {
            Int64 days = totalMinutes / 1440;
            Int64 remainder = totalMinutes - days * 1440;
            if (remainder < 0) { --days; remainder += 1440; }
            Int64 year = 0;
            UInt32 month = 0;
            UInt32 day = 0;
            Time::Implementation::CivilFromDays(days, year, month, day);
            CronTime result;
            result.Year = static_cast<Int32>(year);
            result.Month = month;
            result.Day = day;
            result.Hour = static_cast<UInt32>(remainder / 60);
            result.Minute = static_cast<UInt32>(remainder % 60);
            return result;
        }

        /// <summary>时间点 → 总分钟数。</summary>
        /// <param name="time">时间点。</param>
        /// <returns>分钟数。</returns>
        [[nodiscard]] static Int64 ToMinutes(const CronTime& time) noexcept
        {
            return MinutesAtMidnight(time.Year, time.Month, time.Day) +
                   static_cast<Int64>(time.Hour) * 60 + static_cast<Int64>(time.Minute);
        }

        /// <summary>计算某个日期的星期（0 = 周日）。</summary>
        /// <param name="year">年。</param>
        /// <param name="month">月。</param>
        /// <param name="day">日。</param>
        /// <returns>0..6。</returns>
        [[nodiscard]] static UInt32 WeekdayOf(Int32 year, UInt32 month, UInt32 day) noexcept
        {
            const Int64 days = Time::Implementation::DaysFromCivil(year, month, day);
            Int64 weekday = (days + 4) % 7;      // 1970-01-01 是周四
            if (weekday < 0) { weekday += 7; }
            return static_cast<UInt32>(weekday);
        }

        /// <summary>判断月份 / 日期 / 星期层面的匹配。</summary>
        /// <param name="month">月。</param>
        /// <param name="day">日。</param>
        /// <param name="weekday">星期（0 = 周日）。</param>
        /// <returns>匹配时 true。</returns>
        [[nodiscard]] bool DayMatches(UInt32 month, UInt32 day, UInt32 weekday) const noexcept
        {
            if (!Has(monthMask_, month))
            {
                return false;
            }
            const bool byDay = Has(dayMask_, day);
            const bool byWeekday = Has(weekdayMask_, weekday) ||
                                   (weekday == 0 && Has(weekdayMask_, 7));
            if (dayRestricted_ && weekdayRestricted_)
            {
                return byDay || byWeekday;
            }
            if (dayRestricted_)
            {
                return byDay;
            }
            if (weekdayRestricted_)
            {
                return byWeekday;
            }
            return true;
        }

    public:
        /// <summary>构造未初始化的调度（字段全空，Matches 恒为 false）。</summary>
        CronSchedule() = default;

        /// <summary>解析 5 字段 cron 表达式。</summary>
        /// <param name="expression">表达式文本。</param>
        /// <param name="result">解析结果（成功时覆写）。</param>
        /// <returns>合法时 true。</returns>
        [[nodiscard]] static bool TryParse(StringView expression, CronSchedule& result)
        {
            const char* data = expression.Data();
            const SizeType length = expression.Length();
            StringView fields[5];
            SizeType fieldCount = 0;
            SizeType start = 0;
            for (SizeType i = 0; i <= length; ++i)
            {
                const bool separator = (i == length || data[i] == ' ' || data[i] == '\t');
                if (!separator)
                {
                    continue;
                }
                if (i > start)
                {
                    if (fieldCount >= 5)
                    {
                        return false;
                    }
                    fields[fieldCount++] = StringView(data + start, i - start);
                }
                start = i + 1;
            }
            if (fieldCount != 5)
            {
                return false;
            }

            CronSchedule parsed;
            bool ignored = false;
            bool dayRestricted = false;
            bool weekdayRestricted = false;
            if (!ParseField(fields[0], 0, 59, false, false, parsed.minuteMask_, ignored) ||
                !ParseField(fields[1], 0, 23, false, false, parsed.hourMask_, ignored) ||
                !ParseField(fields[2], 1, 31, false, false, parsed.dayMask_, dayRestricted) ||
                !ParseField(fields[3], 1, 12, true, false, parsed.monthMask_, ignored) ||
                !ParseField(fields[4], 0, 7, false, true, parsed.weekdayMask_, weekdayRestricted))
            {
                return false;
            }
            parsed.dayRestricted_ = dayRestricted;
            parsed.weekdayRestricted_ = weekdayRestricted;
            parsed.source_ = String(expression.Data(), expression.Length());
            result = std::move(parsed);
            return true;
        }

        /// <summary>判断某个时间点是否符合调度。</summary>
        /// <param name="time">时间点（星期由本函数计算）。</param>
        /// <returns>匹配时 true。</returns>
        [[nodiscard]] bool Matches(const CronTime& time) const noexcept
        {
            if (time.Month < 1 || time.Month > 12 || time.Day < 1 || time.Day > 31 ||
                time.Hour > 23 || time.Minute > 59)
            {
                return false;
            }
            const UInt32 weekday = WeekdayOf(time.Year, time.Month, time.Day);
            return Has(minuteMask_, time.Minute) && Has(hourMask_, time.Hour) &&
                   DayMatches(time.Month, time.Day, weekday);
        }

        /// <summary>求 after 之后（严格大于）的第一个匹配时间点。</summary>
        /// <param name="after">起点。</param>
        /// <param name="result">下一个匹配时间点。</param>
        /// <returns>找到时 true；表达式永不可能满足或超出上限时 false。</returns>
        [[nodiscard]] bool Next(const CronTime& after, CronTime& result) const noexcept
        {
            Int64 cursor = ToMinutes(after) + 1;
            for (SizeType iteration = 0; iteration < 2000000u; ++iteration)
            {
                const CronTime candidate = FromMinutes(cursor);
                if (candidate.Year > 9999)
                {
                    return false;
                }
                if (!Has(monthMask_, candidate.Month))
                {
                    const UInt32 nextMonth = candidate.Month == 12 ? 1u : candidate.Month + 1u;
                    const Int32 nextYear = candidate.Month == 12 ? candidate.Year + 1 : candidate.Year;
                    cursor = MinutesAtMidnight(nextYear, nextMonth, 1);
                    continue;
                }
                const UInt32 weekday = WeekdayOf(candidate.Year, candidate.Month, candidate.Day);
                if (!DayMatches(candidate.Month, candidate.Day, weekday))
                {
                    const Int64 startOfDay = MinutesAtMidnight(candidate.Year, candidate.Month, candidate.Day);
                    cursor = startOfDay + 1440;
                    continue;
                }
                if (!Has(hourMask_, candidate.Hour))
                {
                    cursor += 60 - static_cast<Int64>(candidate.Minute);
                    continue;
                }
                if (!Has(minuteMask_, candidate.Minute))
                {
                    ++cursor;
                    continue;
                }
                result = candidate;
                return true;
            }
            return false;
        }

        /// <summary>查询某个日期的星期（0 = 周日）。</summary>
        /// <param name="time">时间点（只用年月日）。</param>
        /// <returns>0..6。</returns>
        [[nodiscard]] static UInt32 Weekday(const CronTime& time) noexcept
        {
            return WeekdayOf(time.Year, time.Month, time.Day);
        }

        /// <summary>原始表达式文本。</summary>
        /// <returns>表达式。</returns>
        [[nodiscard]] const String& Expression() const noexcept
        {
            return source_;
        }
    };
}
