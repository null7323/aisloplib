#pragma once

// ============================================================================
//  ASL/Formats/Rrule.h
//  RFC 5545 RRULE 重复规则解析、写出与日期匹配
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法规则返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>RRULE 重复频率。</summary>
    enum class RruleFrequency
    {
        /// <summary>每天。</summary>
        Daily,
        /// <summary>每周。</summary>
        Weekly,
        /// <summary>每月。</summary>
        Monthly,
        /// <summary>每年。</summary>
        Yearly
    };

    /// <summary>RFC 5545 重复规则。</summary>
    struct Rrule
    {
        /// <summary>重复频率。</summary>
        RruleFrequency Frequency = RruleFrequency::Daily;
        /// <summary>重复步长（至少 1）。</summary>
        Int32 Interval = 1;
        /// <summary>最大发生次数（0 表示不限）。</summary>
        Int32 Count = 0;
        /// <summary>终止日期文本（YYYYMMDD 或 YYYYMMDDTHHMMSSZ）。</summary>
        String Until;
        /// <summary>BYDAY 列表（MO、+1SU 等）。</summary>
        Collections::List<String> ByDay;
        /// <summary>BYMONTH 列表（1–12）。</summary>
        Collections::List<Int32> ByMonth;
        /// <summary>BYMONTHDAY 列表（-31..31，不含 0）。</summary>
        Collections::List<Int32> ByMonthDay;
        /// <summary>BYSETPOS 列表（非零整数）。</summary>
        Collections::List<Int32> BySetPos;
        /// <summary>周起始日（MO..SU）。</summary>
        String WeekStart = String("MO");
        /// <summary>规则起始日期（用于频率与序号对齐，YYYY-MM-DD）。</summary>
        String StartDate;
    };

    /// <summary>RRULE 编解码与匹配器。</summary>
    class RruleCodec final
    {
    public:
        /// <summary>解析 RRULE 文本（可带可选 "RRULE:" 前缀）；失败不改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, Rrule& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            StringView text = input.Trim();
            if (text.StartsWith(StringView("RRULE:"))) { text = text.SubView(6); }
            if (text.IsEmpty()) { return Fail(error, "empty rule"); }
            Rrule rule;
            bool hasFreq = false;
            bool hasCount = false;
            bool hasUntil = false;
            SizeType start = 0;
            while (start <= text.Length())
            {
                const SizeType end = text.IndexOf(';', start);
                const StringView part = end == InvalidIndex
                    ? text.SubView(start) : text.SubView(start, end - start);
                const SizeType equals = part.IndexOf('=');
                if (equals == InvalidIndex || equals == 0)
                {
                    return Fail(error, "invalid rule part");
                }
                const StringView key = part.SubView(0, equals);
                const StringView value = part.SubView(equals + 1);
                if (value.IsEmpty()) { return Fail(error, "empty rule value"); }
                if (key.Equals(StringView("FREQ")))
                {
                    if (hasFreq) { return Fail(error, "duplicate FREQ"); }
                    if (value.Equals(StringView("DAILY"))) { rule.Frequency = RruleFrequency::Daily; }
                    else if (value.Equals(StringView("WEEKLY"))) { rule.Frequency = RruleFrequency::Weekly; }
                    else if (value.Equals(StringView("MONTHLY"))) { rule.Frequency = RruleFrequency::Monthly; }
                    else if (value.Equals(StringView("YEARLY"))) { rule.Frequency = RruleFrequency::Yearly; }
                    else { return Fail(error, "unknown FREQ"); }
                    hasFreq = true;
                }
                else if (key.Equals(StringView("INTERVAL")))
                {
                    if (!ParseInt(value, rule.Interval) || rule.Interval < 1)
                    {
                        return Fail(error, "invalid INTERVAL");
                    }
                }
                else if (key.Equals(StringView("COUNT")))
                {
                    if (hasCount || hasUntil) { return Fail(error, "invalid COUNT"); }
                    if (!ParseInt(value, rule.Count) || rule.Count < 1)
                    {
                        return Fail(error, "invalid COUNT");
                    }
                    hasCount = true;
                }
                else if (key.Equals(StringView("UNTIL")))
                {
                    if (hasUntil || hasCount) { return Fail(error, "invalid UNTIL"); }
                    if (!ValidUntil(value)) { return Fail(error, "invalid UNTIL"); }
                    rule.Until = String(value);
                    hasUntil = true;
                }
                else if (key.Equals(StringView("BYDAY")))
                {
                    if (!AppendByDay(value, rule.ByDay)) { return Fail(error, "invalid BYDAY"); }
                }
                else if (key.Equals(StringView("WKST")))
                {
                    if (!ValidWeekday(value)) { return Fail(error, "invalid WKST"); }
                    rule.WeekStart = String(value);
                }
                else if (key.Equals(StringView("BYMONTH")))
                {
                    if (!AppendNumbers(value, rule.ByMonth, 1, 12)) { return Fail(error, "invalid BYMONTH"); }
                }
                else if (key.Equals(StringView("BYMONTHDAY")))
                {
                    if (!AppendNumbers(value, rule.ByMonthDay, -31, 31, true))
                    {
                        return Fail(error, "invalid BYMONTHDAY");
                    }
                }
                else if (key.Equals(StringView("BYSETPOS")))
                {
                    if (!AppendNumbers(value, rule.BySetPos, -366, 366, true))
                    {
                        return Fail(error, "invalid BYSETPOS");
                    }
                }
                else if (key.Equals(StringView("DTSTART")))
                {
                    if (!ValidStartDate(value)) { return Fail(error, "invalid DTSTART"); }
                    rule.StartDate = String(value);
                }
                else
                {
                    return Fail(error, "unknown rule part");
                }
                if (end == InvalidIndex) { break; }
                start = end + 1;
            }
            if (!hasFreq) { return Fail(error, "missing FREQ"); }
            output = std::move(rule);
            return true;
        }

        /// <summary>写出规范 RRULE 文本；规则非法返回空串。</summary>
        [[nodiscard]] static String Write(const Rrule& rule)
        {
            if (rule.Interval < 1 || (rule.Count > 0 && !rule.Until.IsEmpty()))
            {
                return String();
            }
            String output;
            switch (rule.Frequency)
            {
            case RruleFrequency::Daily: output.Append(String("FREQ=DAILY")); break;
            case RruleFrequency::Weekly: output.Append(String("FREQ=WEEKLY")); break;
            case RruleFrequency::Monthly: output.Append(String("FREQ=MONTHLY")); break;
            case RruleFrequency::Yearly: output.Append(String("FREQ=YEARLY")); break;
            default: return String();
            }
            if (rule.Interval != 1) { output.Append(String(";INTERVAL=") + String(std::to_string(rule.Interval).c_str())); }
            if (rule.Count > 0) { output.Append(String(";COUNT=") + String(std::to_string(rule.Count).c_str())); }
            if (!rule.Until.IsEmpty()) { output.Append(String(";UNTIL=") + rule.Until); }
            if (!rule.ByMonth.IsEmpty()) { output.Append(String(";BYMONTH=") + JoinNumbers(rule.ByMonth)); }
            if (!rule.ByDay.IsEmpty()) { output.Append(String(";BYDAY=") + JoinStrings(rule.ByDay)); }
            if (!rule.ByMonthDay.IsEmpty()) { output.Append(String(";BYMONTHDAY=") + JoinNumbers(rule.ByMonthDay)); }
            if (!rule.BySetPos.IsEmpty()) { output.Append(String(";BYSETPOS=") + JoinNumbers(rule.BySetPos)); }
            if (!rule.WeekStart.Equals(StringView("MO")))
            {
                output.Append(String(";WKST=") + rule.WeekStart);
            }
            if (!rule.StartDate.IsEmpty()) { output.Append(String(";DTSTART=") + rule.StartDate); }
            return output;
        }

        /// <summary>判断给定公历日期与星期（1=周一..7=周日）是否命中规则。</summary>
        [[nodiscard]] static bool Matches(const Rrule& rule, Int32 year, Int32 month,
                                          Int32 day, Int32 weekday)
        {
            if (year < 1900 || month < 1 || month > 12 || day < 1 || day > 31 ||
                weekday < 1 || weekday > 7 || rule.Interval < 1)
            {
                return false;
            }
            Int32 startYear = year, startMonth = month, startDay = day;
            if (!rule.StartDate.IsEmpty() &&
                !ParseStartDate(rule.StartDate, startYear, startMonth, startDay))
            {
                return false;
            }
            if (year < startYear || (year == startYear && month < startMonth) ||
                (year == startYear && month == startMonth && day < startDay))
            {
                return false;
            }
            if (!rule.Until.IsEmpty() && DateKey(year, month, day) > UntilKey(rule.Until))
            {
                return false;
            }
            bool aligned = false;
            switch (rule.Frequency)
            {
            case RruleFrequency::Daily:
                aligned = (DaysBetween(startYear, startMonth, startDay, year, month, day) %
                           rule.Interval) == 0;
                break;
            case RruleFrequency::Weekly:
                aligned = (DaysBetween(startYear, startMonth, startDay, year, month, day) / 7 %
                           rule.Interval) == 0;
                break;
            case RruleFrequency::Monthly:
                aligned = ((year * 12 + month) - (startYear * 12 + startMonth)) %
                          rule.Interval == 0;
                break;
            case RruleFrequency::Yearly:
                aligned = (year - startYear) % rule.Interval == 0;
                break;
            default:
                return false;
            }
            if (!aligned) { return false; }
            if (!rule.ByMonth.IsEmpty() && !ContainsInt(rule.ByMonth, month)) { return false; }
            if (!rule.ByDay.IsEmpty() && !MatchByDay(rule.ByDay, weekday, year, month, day))
            {
                return false;
            }
            if (!rule.ByMonthDay.IsEmpty())
            {
                const Int32 lastDay = DaysInMonth(year, month);
                const Int32 negative = day - lastDay - 1;
                if (!ContainsInt(rule.ByMonthDay, day) &&
                    !ContainsInt(rule.ByMonthDay, negative))
                {
                    return false;
                }
            }
            return true;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static bool ParseInt(StringView text, Int32& value)
        {
            if (text.IsEmpty()) { return false; }
            SizeType i = 0;
            bool negative = false;
            if (text[i] == '-' || text[i] == '+') { negative = text[i] == '-'; ++i; }
            if (i == text.Length()) { return false; }
            Int32 result = 0;
            for (; i < text.Length(); ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return false; }
                result = result * 10 + (text[i] - '0');
                if (result > 100000) { return false; }
            }
            value = negative ? -result : result;
            return true;
        }

        [[nodiscard]] static bool ValidWeekday(StringView text)
        {
            if (text.Length() != 2) { return false; }
            return text.Equals(StringView("MO")) || text.Equals(StringView("TU")) ||
                   text.Equals(StringView("WE")) || text.Equals(StringView("TH")) ||
                   text.Equals(StringView("FR")) || text.Equals(StringView("SA")) ||
                   text.Equals(StringView("SU"));
        }

        [[nodiscard]] static bool ValidUntil(StringView text)
        {
            if (text.Length() == 8)
            {
                for (SizeType i = 0; i < 8; ++i)
                {
                    if (text[i] < '0' || text[i] > '9') { return false; }
                }
                return true;
            }
            if (text.Length() == 15 &&
                text.SubView(8).Equals(StringView("T000000Z")))
            {
                for (SizeType i = 0; i < 8; ++i)
                {
                    if (text[i] < '0' || text[i] > '9') { return false; }
                }
                return true;
            }
            return false;
        }

        [[nodiscard]] static bool ValidStartDate(StringView text)
        {
            Int32 y = 0, m = 0, d = 0;
            return ParseStartDate(text, y, m, d);
        }

        [[nodiscard]] static bool ParseStartDate(StringView text, Int32& y, Int32& m,
                                                 Int32& d)
        {
            if (text.Length() != 10 || text[4] != '-' || text[7] != '-') { return false; }
            if (!ParseInt(text.SubView(0, 4), y) || !ParseInt(text.SubView(5, 2), m) ||
                !ParseInt(text.SubView(8, 2), d))
            {
                return false;
            }
            return y >= 1900 && m >= 1 && m <= 12 && d >= 1 && d <= DaysInMonth(y, m);
        }

        [[nodiscard]] static bool AppendByDay(StringView value,
                                              Collections::List<String>& output)
        {
            SizeType start = 0;
            while (start <= value.Length())
            {
                const SizeType comma = value.IndexOf(',', start);
                const StringView token = comma == InvalidIndex
                    ? value.SubView(start) : value.SubView(start, comma - start);
                const SizeType len = token.Length();
                const bool ordinal = len > 2 && ((token[0] == '+' || token[0] == '-') ||
                                                 (token[0] >= '0' && token[0] <= '9'));
                if ((ordinal && (len < 3 || len > 4)) || (!ordinal && len != 2))
                {
                    return false;
                }
                if (!ValidWeekday(token.SubView(len - 2))) { return false; }
                output.PushBack(String(token));
                if (comma == InvalidIndex) { break; }
                start = comma + 1;
            }
            return !output.IsEmpty();
        }

        [[nodiscard]] static bool AppendNumbers(StringView value,
                                                Collections::List<Int32>& output,
                                                Int32 minValue, Int32 maxValue,
                                                bool allowNegative = false)
        {
            SizeType start = 0;
            while (start <= value.Length())
            {
                const SizeType comma = value.IndexOf(',', start);
                const StringView token = comma == InvalidIndex
                    ? value.SubView(start) : value.SubView(start, comma - start);
                Int32 number = 0;
                if (!ParseInt(token, number) || number < minValue || number > maxValue ||
                    (!allowNegative && number < 0))
                {
                    return false;
                }
                output.PushBack(number);
                if (comma == InvalidIndex) { break; }
                start = comma + 1;
            }
            return !output.IsEmpty();
        }

        [[nodiscard]] static String JoinNumbers(const Collections::List<Int32>& values)
        {
            String output;
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                if (i > 0) { output.PushBack(','); }
                output.Append(String(std::to_string(values[i]).c_str()));
            }
            return output;
        }

        [[nodiscard]] static String JoinStrings(const Collections::List<String>& values)
        {
            String output;
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                if (i > 0) { output.PushBack(','); }
                output.Append(values[i]);
            }
            return output;
        }

        [[nodiscard]] static bool ContainsInt(const Collections::List<Int32>& values,
                                              Int32 target)
        {
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                if (values[i] == target) { return true; }
            }
            return false;
        }

        [[nodiscard]] static bool MatchByDay(const Collections::List<String>& days,
                                             Int32 weekday, Int32 year, Int32 month,
                                             Int32 day)
        {
            static const char* names[7] = {"MO", "TU", "WE", "TH", "FR", "SA", "SU"};
            for (SizeType i = 0; i < days.Count(); ++i)
            {
                const StringView token = StringView(days[i]);
                if (!token.SubView(token.Length() - 2).Equals(StringView(names[weekday - 1])))
                {
                    continue;
                }
                if (token.Length() == 2) { return true; }
                Int32 ordinal = 0;
                if (!ParseInt(token.SubView(0, token.Length() - 2), ordinal)) { return false; }
                const Int32 weekOfMonth = (day - 1) / 7 + 1;
                const Int32 fromEnd = -((DaysInMonth(year, month) - day) / 7 + 1);
                if (ordinal == weekOfMonth || ordinal == fromEnd) { return true; }
            }
            return false;
        }

        [[nodiscard]] static Int64 DaysFromCivil(Int32 y, Int32 m, Int32 d)
        {
            y -= m <= 2 ? 1 : 0;
            const Int32 era = (y >= 0 ? y : y - 399) / 400;
            const Int32 yoe = y - era * 400;
            const Int32 doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
            const Int32 doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
            return static_cast<Int64>(era) * 146097 + doe - 719468;
        }

        [[nodiscard]] static Int64 DaysBetween(Int32 y1, Int32 m1, Int32 d1,
                                               Int32 y2, Int32 m2, Int32 d2)
        {
            return DaysFromCivil(y2, m2, d2) - DaysFromCivil(y1, m1, d1);
        }

        [[nodiscard]] static Int32 DaysInMonth(Int32 year, Int32 month)
        {
            static const Int32 days[12] = {31, 28, 31, 30, 31, 30,
                                           31, 31, 30, 31, 30, 31};
            if (month == 2 && ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0))
            {
                return 29;
            }
            return days[month - 1];
        }

        [[nodiscard]] static Int64 DateKey(Int32 year, Int32 month, Int32 day)
        {
            return static_cast<Int64>(year) * 10000 + month * 100 + day;
        }

        [[nodiscard]] static Int64 UntilKey(StringView until)
        {
            Int32 y = 0, m = 0, d = 0;
            if (!ParseInt(until.SubView(0, 4), y) ||
                !ParseInt(until.SubView(4, 2), m) ||
                !ParseInt(until.SubView(6, 2), d))
            {
                return 0;
            }
            return DateKey(y, m, d);
        }

    };
}  // namespace ASL::Formats
