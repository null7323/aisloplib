#pragma once

// ============================================================================
//  Extension/RecurrenceRule.h
//  iCalendar RRULE 子集解析与发生日期生成
//
//  与现有模块的分工
//  --------------------------------------------------------------------------
//    CronSchedule 描述「按分钟字段匹配时刻」，BusinessCalendar 描述「哪些天
//    是工作日」；两者都不能表达「每月最后一个周五」「每隔 2 周的周一和周三」
//    这类日历重复规则。本头实现 RFC 5545 RRULE 的常用日期子集，用于日程、
//    账单周期、订阅续费等本地（非网络）场景。
//
//  支持字段
//  --------------------------------------------------------------------------
//    FREQ=DAILY/WEEKLY/MONTHLY/YEARLY（必需）、INTERVAL、COUNT、UNTIL、
//    WKST、BYMONTH、BYMONTHDAY（含负数倒数）、BYDAY（含 1MO / -1FR 序数）、
//    BYSETPOS、EXDATE。COUNT 与 UNTIL 互斥，未知字段一律拒绝。
//
//  明确的实现约定（有意收窄，避免 RFC 的歧义组合）
//  --------------------------------------------------------------------------
//    * 同时给出多个 BY* 时按**交集**过滤；BYDAY 序数一律按「月内第几个 /
//      倒数第几个」计算（RFC 在 YEARLY 无 BYMONTH 时按年计算，此处不支持）；
//    * 未给任何 BY* 时，按 DTSTART 在该周期内的对应日展开；
//    * 无效日期（2 月 30 日等）静默跳过；UNTIL 按日期包含；
//    * 结果按日期升序、去重，受 COUNT 与 maxResults 双重截断；
//    * 每次生成都从当前规则现场计算，不缓存跨调用状态，因此同一规则可复用于
//      不同起始日。
//
//  命名空间按功能命名为 ASL::Time，不带 Extension 层。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"
#include "../../ASL/Time/DateOnly.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace ASL::Time
{
    /// <summary>重复频率。</summary>
    enum class RecurrenceFrequency : UInt8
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

    /// <summary>iCalendar 重复规则（日期子集）。</summary>
    class RecurrenceRule final
    {
    private:
        /// <summary>BYDAY 条目；Ordinal 为 0 表示不带序数。</summary>
        struct ByDayEntry
        {
            /// <summary>序数（1..5 或 -5..-1）；0 表示每周的该星期几。</summary>
            Int32 Ordinal = 0;
            /// <summary>星期（0=星期日，与 DayOfWeek 一致）。</summary>
            UInt8 Weekday = 0;
        };

        /// <summary>频率。</summary>
        RecurrenceFrequency frequency_ = RecurrenceFrequency::Daily;
        /// <summary>周期步长。</summary>
        UInt32 interval_ = 1;
        /// <summary>发生次数上限；0 表示不限。</summary>
        UInt32 count_ = 0;
        /// <summary>是否设置 UNTIL。</summary>
        bool hasUntil_ = false;
        /// <summary>UNTIL 日期。</summary>
        DateOnly until_;
        /// <summary>周起始日（0=星期日）。</summary>
        UInt8 weekStart_ = 1;
        /// <summary>BYMONTH 集合。</summary>
        std::vector<UInt32> byMonths_;
        /// <summary>BYMONTHDAY 集合（含负数）。</summary>
        std::vector<Int32> byMonthDays_;
        /// <summary>BYDAY 集合。</summary>
        std::vector<ByDayEntry> byDays_;
        /// <summary>BYSETPOS 集合（含负数，非 0）。</summary>
        std::vector<Int32> bySetPos_;
        /// <summary>EXDATE 的 DayNumber 集合。</summary>
        std::vector<Int32> excluded_;
        /// <summary>生成时最多推进的周期数，防止无终止规则失控。</summary>
        static constexpr Int32 MaxPeriods = 12000;

        /// <summary>String 转 std::string。</summary>
        /// <param name="text">文本。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStd(const String& text)
        {
            return std::string(text.Data(), text.Length());
        }

        /// <summary>去掉首尾空白。</summary>
        /// <param name="text">文本。</param>
        /// <returns>修剪结果。</returns>
        [[nodiscard]] static std::string Trim(const std::string& text)
        {
            std::string::size_type begin = 0;
            std::string::size_type end = text.size();
            while (begin < end && (text[begin] == ' ' || text[begin] == '\t')) { ++begin; }
            while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.substr(begin, end - begin);
        }

        /// <summary>ASCII 大写化。</summary>
        /// <param name="text">文本。</param>
        /// <returns>大写文本。</returns>
        [[nodiscard]] static std::string Upper(const std::string& text)
        {
            std::string result = text;
            for (char& c : result)
            {
                if (c >= 'a' && c <= 'z') { c = static_cast<char>(c - 'a' + 'A'); }
            }
            return result;
        }

        /// <summary>按分隔符切分。</summary>
        /// <param name="text">文本。</param>
        /// <param name="separator">分隔符。</param>
        /// <returns>片段列表（不含空片段）。</returns>
        [[nodiscard]] static std::vector<std::string> Split(const std::string& text,
                                                            char separator)
        {
            std::vector<std::string> result;
            std::string current;
            for (const char c : text)
            {
                if (c == separator)
                {
                    if (!current.empty()) { result.push_back(current); }
                    current.clear();
                }
                else { current += c; }
            }
            if (!current.empty()) { result.push_back(current); }
            return result;
        }

        /// <summary>严格解析十进制整数（整串）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="value">解析结果。</param>
        /// <returns>整串可解析时 true。</returns>
        [[nodiscard]] static bool ParseInt(const std::string& text, Int32& value)
        {
            const std::string trimmed = Trim(text);
            if (trimmed.empty()) { return false; }
            char* end = nullptr;
            const long parsed = std::strtol(trimmed.c_str(), &end, 10);
            if (end != trimmed.c_str() + trimmed.size()) { return false; }
            value = static_cast<Int32>(parsed);
            return true;
        }

        /// <summary>某年某月的天数。</summary>
        /// <param name="year">年份。</param>
        /// <param name="month">月份（1..12）。</param>
        /// <returns>天数；非法月份返回 0。</returns>
        [[nodiscard]] static UInt32 DaysInMonth(Int64 year, UInt32 month) noexcept
        {
            static constexpr UInt32 days[12] = {
                31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
            if (month < 1 || month > 12) { return 0; }
            const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
            if (month == 2 && leap) { return 29; }
            return days[month - 1];
        }

        /// <summary>解析 YYYYMMDD / YYYY-MM-DD（忽略后续时间部分）。</summary>
        /// <param name="text">日期文本。</param>
        /// <param name="date">解析结果。</param>
        /// <returns>合法日期时 true。</returns>
        [[nodiscard]] static bool TryParseDate(const std::string& text, DateOnly& date)
        {
            std::string digits;
            for (const char c : text)
            {
                if (c == '-') { continue; }
                if (c < '0' || c > '9') { break; }
                digits += c;
            }
            if (digits.size() < 8) { return false; }
            const Int32 year = static_cast<Int32>(std::strtol(digits.substr(0, 4).c_str(), nullptr, 10));
            const Int32 month = static_cast<Int32>(std::strtol(digits.substr(4, 2).c_str(), nullptr, 10));
            const Int32 day = static_cast<Int32>(std::strtol(digits.substr(6, 2).c_str(), nullptr, 10));
            if (year < 1 || year > 9999 || month < 1 || month > 12) { return false; }
            if (day < 1 || day > static_cast<Int32>(DaysInMonth(year, static_cast<UInt32>(month))))
            {
                return false;
            }
            date = DateOnly(year, month, day);
            return true;
        }

        /// <summary>两字母星期名转索引（0=星期日）。</summary>
        /// <param name="name">大写星期名。</param>
        /// <param name="weekday">索引。</param>
        /// <returns>识别时 true。</returns>
        [[nodiscard]] static bool TryWeekday(const std::string& name, UInt8& weekday)
        {
            static const char* const names[7] = {"SU", "MO", "TU", "WE", "TH", "FR", "SA"};
            for (UInt8 i = 0; i < 7; ++i)
            {
                if (name == names[i]) { weekday = i; return true; }
            }
            return false;
        }

        /// <summary>包含 start 的那一周的起始日。</summary>
        /// <param name="start">起始日期。</param>
        /// <returns>周起始日。</returns>
        [[nodiscard]] DateOnly WeekStartContaining(const DateOnly& start) const noexcept
        {
            const Int32 current = static_cast<Int32>(start.Weekday());
            const Int32 delta = (current - static_cast<Int32>(weekStart_) + 7) % 7;
            return start.AddDays(-delta);
        }

        /// <summary>计算第 index 个周期的起止日（含端点）。</summary>
        /// <param name="start">DTSTART。</param>
        /// <param name="index">周期序号（从 0 开始）。</param>
        /// <param name="begin">周期首日。</param>
        /// <param name="end">周期末日。</param>
        void ComputePeriod(const DateOnly& start, Int32 index, DateOnly& begin,
                           DateOnly& end) const
        {
            switch (frequency_)
            {
                case RecurrenceFrequency::Daily:
                    begin = start.AddDays(index);
                    end = begin;
                    break;
                case RecurrenceFrequency::Weekly:
                    begin = WeekStartContaining(start).AddDays(7 * index);
                    end = begin.AddDays(6);
                    break;
                case RecurrenceFrequency::Monthly:
                {
                    const DateOnly first(static_cast<Int32>(start.Year()),
                                         static_cast<Int32>(start.Month()), 1);
                    begin = first.AddMonths(index);
                    end = begin.AddMonths(1).AddDays(-1);
                    break;
                }
                case RecurrenceFrequency::Yearly:
                default:
                {
                    const Int32 year = static_cast<Int32>(start.Year()) + index;
                    begin = DateOnly(year, 1, 1);
                    end = DateOnly(year, 12, 31);
                    break;
                }
            }
        }

        /// <summary>日期是否在 EXDATE 中。</summary>
        /// <param name="date">日期。</param>
        /// <returns>被排除时 true。</returns>
        [[nodiscard]] bool IsExcluded(const DateOnly& date) const
        {
            return std::find(excluded_.begin(), excluded_.end(), date.DayNumber()) !=
                   excluded_.end();
        }

        /// <summary>判断日期是否符合 BY* 规则（多条件取交集）。</summary>
        /// <param name="date">待判日期。</param>
        /// <param name="start">DTSTART。</param>
        /// <returns>命中时 true。</returns>
        [[nodiscard]] bool Matches(const DateOnly& date, const DateOnly& start) const
        {
            const bool hasBy = !byMonths_.empty() || !byMonthDays_.empty() || !byDays_.empty();
            const UInt32 weekday = static_cast<UInt32>(date.Weekday());
            const UInt32 month = date.Month();
            const UInt32 day = date.Day();
            if (!hasBy)
            {
                switch (frequency_)
                {
                    case RecurrenceFrequency::Daily: return true;
                    case RecurrenceFrequency::Weekly:
                        return weekday == static_cast<UInt32>(start.Weekday());
                    case RecurrenceFrequency::Monthly: return day == start.Day();
                    case RecurrenceFrequency::Yearly:
                    default:
                        return month == start.Month() && day == start.Day();
                }
            }
            if (!byMonths_.empty() &&
                std::find(byMonths_.begin(), byMonths_.end(), month) == byMonths_.end())
            {
                return false;
            }
            const UInt32 daysInMonth = DaysInMonth(date.Year(), month);
            if (!byMonthDays_.empty())
            {
                bool hit = false;
                for (const Int32 entry : byMonthDays_)
                {
                    const Int32 target = entry > 0
                                             ? entry
                                             : static_cast<Int32>(daysInMonth) + entry + 1;
                    if (target >= 1 && static_cast<UInt32>(target) == day) { hit = true; break; }
                }
                if (!hit) { return false; }
            }
            if (!byDays_.empty())
            {
                bool hit = false;
                for (const ByDayEntry& entry : byDays_)
                {
                    if (weekday != entry.Weekday) { continue; }
                    if (entry.Ordinal == 0) { hit = true; break; }
                    const Int32 positive = static_cast<Int32>((day - 1) / 7) + 1;
                    const Int32 negative = -(static_cast<Int32>((daysInMonth - day) / 7) + 1);
                    if (entry.Ordinal == positive || entry.Ordinal == negative)
                    {
                        hit = true;
                        break;
                    }
                }
                if (!hit) { return false; }
            }
            return true;
        }

        /// <summary>频率名。</summary>
        /// <param name="frequency">频率。</param>
        /// <returns>名称。</returns>
        [[nodiscard]] static const char* FrequencyName(RecurrenceFrequency frequency) noexcept
        {
            switch (frequency)
            {
                case RecurrenceFrequency::Daily: return "DAILY";
                case RecurrenceFrequency::Weekly: return "WEEKLY";
                case RecurrenceFrequency::Monthly: return "MONTHLY";
                case RecurrenceFrequency::Yearly: return "YEARLY";
                default: return "DAILY";
            }
        }

    public:
        /// <summary>构造默认的每日规则。</summary>
        RecurrenceRule() = default;

        /// <summary>解析 RRULE 文本。</summary>
        /// <param name="text">规则文本，可带 RRULE: 前缀。</param>
        /// <param name="result">解析成功时写入规则。</param>
        /// <returns>全部字段合法时 true；失败时不改动 result。</returns>
        [[nodiscard]] static bool TryParse(const String& text, RecurrenceRule& result)
        {
            RecurrenceRule parsed;
            std::string source = Upper(Trim(ToStd(text)));
            const std::string prefix = "RRULE:";
            if (source.compare(0, prefix.size(), prefix) == 0)
            {
                source = source.substr(prefix.size());
            }
            if (source.empty()) { return false; }
            bool hasFrequency = false;
            bool hasCount = false;
            bool hasUntil = false;
            for (const std::string& part : Split(source, ';'))
            {
                const std::string::size_type equal = part.find('=');
                if (equal == std::string::npos) { return false; }
                const std::string key = Trim(part.substr(0, equal));
                const std::string value = Trim(part.substr(equal + 1));
                if (value.empty()) { return false; }
                if (key == "FREQ")
                {
                    if (value == "DAILY") { parsed.frequency_ = RecurrenceFrequency::Daily; }
                    else if (value == "WEEKLY") { parsed.frequency_ = RecurrenceFrequency::Weekly; }
                    else if (value == "MONTHLY") { parsed.frequency_ = RecurrenceFrequency::Monthly; }
                    else if (value == "YEARLY") { parsed.frequency_ = RecurrenceFrequency::Yearly; }
                    else { return false; }
                    hasFrequency = true;
                }
                else if (key == "INTERVAL")
                {
                    Int32 number = 0;
                    if (!ParseInt(value, number) || number < 1 || number > 10000) { return false; }
                    parsed.interval_ = static_cast<UInt32>(number);
                }
                else if (key == "COUNT")
                {
                    Int32 number = 0;
                    if (!ParseInt(value, number) || number < 1 || number > 100000) { return false; }
                    parsed.count_ = static_cast<UInt32>(number);
                    hasCount = true;
                }
                else if (key == "UNTIL")
                {
                    DateOnly date;
                    if (!TryParseDate(value, date)) { return false; }
                    parsed.hasUntil_ = true;
                    parsed.until_ = date;
                    hasUntil = true;
                }
                else if (key == "WKST")
                {
                    UInt8 weekday = 0;
                    if (!TryWeekday(value, weekday)) { return false; }
                    parsed.weekStart_ = weekday;
                }
                else if (key == "BYMONTH")
                {
                    for (const std::string& item : Split(value, ','))
                    {
                        Int32 number = 0;
                        if (!ParseInt(item, number) || number < 1 || number > 12) { return false; }
                        parsed.byMonths_.push_back(static_cast<UInt32>(number));
                    }
                }
                else if (key == "BYMONTHDAY")
                {
                    for (const std::string& item : Split(value, ','))
                    {
                        Int32 number = 0;
                        if (!ParseInt(item, number) || number == 0 || number < -31 || number > 31)
                        {
                            return false;
                        }
                        parsed.byMonthDays_.push_back(number);
                    }
                }
                else if (key == "BYDAY")
                {
                    for (const std::string& item : Split(value, ','))
                    {
                        if (item.size() < 2) { return false; }
                        const std::string weekdayName = item.substr(item.size() - 2);
                        UInt8 weekday = 0;
                        if (!TryWeekday(weekdayName, weekday)) { return false; }
                        ByDayEntry entry;
                        entry.Weekday = weekday;
                        const std::string ordinalText = item.substr(0, item.size() - 2);
                        if (!ordinalText.empty())
                        {
                            Int32 ordinal = 0;
                            if (!ParseInt(ordinalText, ordinal) || ordinal == 0 ||
                                ordinal < -5 || ordinal > 5) { return false; }
                            entry.Ordinal = ordinal;
                        }
                        parsed.byDays_.push_back(entry);
                    }
                }
                else if (key == "BYSETPOS")
                {
                    for (const std::string& item : Split(value, ','))
                    {
                        Int32 number = 0;
                        if (!ParseInt(item, number) || number == 0 || number < -366 || number > 366)
                        {
                            return false;
                        }
                        parsed.bySetPos_.push_back(number);
                    }
                }
                else if (key == "EXDATE")
                {
                    for (const std::string& item : Split(value, ','))
                    {
                        DateOnly date;
                        if (!TryParseDate(item, date)) { return false; }
                        parsed.excluded_.push_back(date.DayNumber());
                    }
                }
                else { return false; }
            }
            if (!hasFrequency || (hasCount && hasUntil)) { return false; }
            std::sort(parsed.byMonths_.begin(), parsed.byMonths_.end());
            std::sort(parsed.byMonthDays_.begin(), parsed.byMonthDays_.end());
            std::sort(parsed.bySetPos_.begin(), parsed.bySetPos_.end());
            std::sort(parsed.excluded_.begin(), parsed.excluded_.end());
            result = parsed;
            return true;
        }

        /// <summary>生成从 start 开始的发生日期。</summary>
        /// <param name="start">DTSTART（本身也是一个候选发生日）。</param>
        /// <param name="maxResults">最多返回多少个结果。</param>
        /// <returns>按日期升序的结果列表。</returns>
        [[nodiscard]] Collections::List<DateOnly> Occurrences(
            const DateOnly& start, SizeType maxResults = 1000) const
        {
            Collections::List<DateOnly> result;
            if (maxResults == 0) { return result; }
            const Int32 limitDay = DateOnly::MaxValue().DayNumber();
            const Int32 step = static_cast<Int32>(interval_);
            for (Int32 index = 0; index < MaxPeriods; ++index)
            {
                if (step > 1 && index % step != 0) { continue; }
                DateOnly periodBegin;
                DateOnly periodEnd;
                ComputePeriod(start, index, periodBegin, periodEnd);
                if (periodBegin.DayNumber() > limitDay) { break; }
                const Int32 firstDay = std::max(periodBegin.DayNumber(), start.DayNumber());
                const Int32 lastDay = std::min(periodEnd.DayNumber(), limitDay);
                std::vector<Int32> candidates;
                for (Int32 dayNumber = firstDay; dayNumber <= lastDay; ++dayNumber)
                {
                    const DateOnly date = DateOnly::FromDayNumber(dayNumber);
                    if (hasUntil_ && date.DayNumber() > until_.DayNumber()) { return result; }
                    if (IsExcluded(date) || !Matches(date, start)) { continue; }
                    candidates.push_back(dayNumber);
                }
                std::vector<Int32> selected;
                if (bySetPos_.empty())
                {
                    selected = candidates;
                }
                else
                {
                    for (const Int32 position : bySetPos_)
                    {
                        const Int32 offset = position > 0
                                                ? position - 1
                                                : static_cast<Int32>(candidates.size()) + position;
                        if (offset >= 0 && offset < static_cast<Int32>(candidates.size()))
                        {
                            selected.push_back(candidates[static_cast<SizeType>(offset)]);
                        }
                    }
                    std::sort(selected.begin(), selected.end());
                    selected.erase(std::unique(selected.begin(), selected.end()), selected.end());
                }
                for (const Int32 dayNumber : selected)
                {
                    result.Add(DateOnly::FromDayNumber(dayNumber));
                    if (count_ > 0 && result.Count() >= count_) { return result; }
                    if (result.Count() >= maxResults) { return result; }
                }
            }
            return result;
        }

        /// <summary>求严格晚于 after 的下一个发生日。</summary>
        /// <param name="after">基准日期。</param>
        /// <param name="next">找到时写入下一个发生日。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool NextAfter(const DateOnly& after, DateOnly& next) const
        {
            const Collections::List<DateOnly> found = Occurrences(after.AddDays(1), 1);
            if (found.IsEmpty()) { return false; }
            next = found[0];
            return true;
        }

        /// <summary>频率。</summary>
        /// <returns>频率。</returns>
        [[nodiscard]] RecurrenceFrequency Frequency() const noexcept { return frequency_; }

        /// <summary>周期步长。</summary>
        /// <returns>步长。</returns>
        [[nodiscard]] UInt32 Interval() const noexcept { return interval_; }

        /// <summary>发生次数上限；0 表示不限。</summary>
        /// <returns>次数上限。</returns>
        [[nodiscard]] UInt32 Count() const noexcept { return count_; }

        /// <summary>是否设置了 UNTIL。</summary>
        /// <returns>是时 true。</returns>
        [[nodiscard]] bool HasUntil() const noexcept { return hasUntil_; }

        /// <summary>UNTIL 日期。</summary>
        /// <returns>日期。</returns>
        [[nodiscard]] DateOnly Until() const noexcept { return until_; }

        /// <summary>周起始日（0=星期日）。</summary>
        /// <returns>星期索引。</returns>
        [[nodiscard]] UInt8 WeekStart() const noexcept { return weekStart_; }

        /// <summary>BYDAY 条目数。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType ByDayCount() const noexcept
        {
            return static_cast<SizeType>(byDays_.size());
        }

        /// <summary>BYMONTHDAY 条目数。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType ByMonthDayCount() const noexcept
        {
            return static_cast<SizeType>(byMonthDays_.size());
        }

        /// <summary>BYMONTH 条目数。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType ByMonthCount() const noexcept
        {
            return static_cast<SizeType>(byMonths_.size());
        }

        /// <summary>BYSETPOS 条目数。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType BySetPosCount() const noexcept
        {
            return static_cast<SizeType>(bySetPos_.size());
        }

        /// <summary>EXDATE 条目数。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType ExcludedDateCount() const noexcept
        {
            return static_cast<SizeType>(excluded_.size());
        }

        /// <summary>规范化回写（固定字段顺序）。</summary>
        /// <returns>规则文本。</returns>
        [[nodiscard]] String ToString() const
        {
            std::string text = std::string("FREQ=") + FrequencyName(frequency_);
            if (interval_ != 1) { text += ";INTERVAL=" + std::to_string(interval_); }
            if (count_ > 0) { text += ";COUNT=" + std::to_string(count_); }
            if (hasUntil_)
            {
                char buffer[32];
                std::snprintf(buffer, sizeof(buffer), "%04d-%02u-%02u",
                              static_cast<int>(until_.Year()),
                              static_cast<unsigned>(until_.Month()),
                              static_cast<unsigned>(until_.Day()));
                text += std::string(";UNTIL=") + buffer;
            }
            if (weekStart_ != 1)
            {
                static const char* const names[7] = {"SU", "MO", "TU", "WE", "TH", "FR", "SA"};
                text += std::string(";WKST=") + names[weekStart_];
            }
            auto appendNumbers = [&text](const char* key, const std::vector<Int32>& values)
            {
                if (values.empty()) { return; }
                text += ";";
                text += key;
                text += "=";
                for (SizeType i = 0; i < values.size(); ++i)
                {
                    if (i != 0) { text += ","; }
                    text += std::to_string(values[i]);
                }
            };
            if (!byMonths_.empty())
            {
                std::vector<Int32> values;
                for (const UInt32 value : byMonths_) { values.push_back(static_cast<Int32>(value)); }
                appendNumbers("BYMONTH", values);
            }
            appendNumbers("BYMONTHDAY", byMonthDays_);
            appendNumbers("BYSETPOS", bySetPos_);
            if (!byDays_.empty())
            {
                static const char* const names[7] = {"SU", "MO", "TU", "WE", "TH", "FR", "SA"};
                text += ";BYDAY=";
                for (SizeType i = 0; i < byDays_.size(); ++i)
                {
                    if (i != 0) { text += ","; }
                    if (byDays_[i].Ordinal != 0)
                    {
                        text += std::to_string(byDays_[i].Ordinal);
                    }
                    text += names[byDays_[i].Weekday];
                }
            }
            if (!excluded_.empty())
            {
                text += ";EXDATE=";
                for (SizeType i = 0; i < excluded_.size(); ++i)
                {
                    if (i != 0) { text += ","; }
                    const DateOnly date = DateOnly::FromDayNumber(excluded_[i]);
                    char buffer[32];
                    std::snprintf(buffer, sizeof(buffer), "%04d-%02u-%02u",
                                  static_cast<int>(date.Year()),
                                  static_cast<unsigned>(date.Month()),
                                  static_cast<unsigned>(date.Day()));
                    text += buffer;
                }
            }
            return String(text.data(), text.size());
        }
    };
}  // namespace ASL::Time
