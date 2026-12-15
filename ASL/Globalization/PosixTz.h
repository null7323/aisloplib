#pragma once

// ============================================================================
//  ASL/Globalization/PosixTz.h
//  POSIX TZ 字符串解析与求值（POSIX IEEE Std 1003.1 §8.3，第 143 轮）
//
//  定位
//  --------------------------------------------------------------------------
//  TZif 文件（RFC 8536）v2+ 的尾部携带 POSIX TZ 串（footer）——现代 tzdata
//  的转换表只覆盖到"最后一个已知转换"，其后的规则全部由尾串表达。第 142 轮
//  的 Tzif.h 只把尾串原样解出；本头负责**解析与求值**，两者组合即得到完整
//  的本地时间偏移计算：
//
//      TzifResult tzif; TzifLayout::Parse(bytes, tzif);
//      PosixTimeZone footer;
//      PosixTimeZone::TryParse(tzif.FooterPosix, footer);
//      // 最后一个转换之前：TzifLayout::OffsetAt(tzif, t)
//      // 之后：footer.OffsetAt(t)
//
//  语法（POSIX §8.3）
//  --------------------------------------------------------------------------
//      std offset [dst [offset] [,start[/time],end[/time]]]
//  * 缩写：字母串（≥1 字符；规范的 ≥3 由调用方自检）；<...> 引用形式不支持；
//  * offset：[+-]hh[:mm[:ss]]，**西半球为正**（EST5 = UTC-5）——本类对外
//    统一为"加到 UTC 得本地时间"的东正表示（EST5 → -18000），与 Tzif 的
//    utoff 同向；
//  * DST 缺省偏移 = 标准偏移 + 1 小时；
//  * 规则缺省 = 美国规则 M3.2.0/2 与 M11.1.0/2；
//  * 日期三种形式：Jn（1-365，不计 2 月 29）/ n（0-365，计 2 月 29）/
//    Mm.w.d（m 月第 w 个星期 d；w=5 表最后一个）；时间 /hh[:mm[:ss]] 缺省 2 点。
//
//  模型边界
//  --------------------------------------------------------------------------
//  * 规则按"UTC 年"取年参数并检查三年窗口（前一年/当年/后一年）的区间，
//    覆盖南半球（startUtc > endUtc 的环绕）——不再回溯更远的年份；
//  * 缩写不做 ≥3 字符强制（宽容解析，调用方需要严格语义自行校验）；
//  * <...> 引用缩写与 !修饰的 TZif 扩展（v3）不支持。
//
//  民用日历算术（DaysFromCivil 等）自含一份 Hinnant 算法实现——本头刻意
//  不依赖 Time 门类（Globalization 与 Time 的分层边界，与 CronBridge 需要
//  显式包含同理）。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Globalization
{
    /// <summary>DST 切换日的三种形式（POSIX §8.3）。</summary>
    enum class PosixDayKind : UInt8
    {
        /// <summary>Jn：1-365，2 月 29 日从不计数（J60 永远是 3 月 1 日）。</summary>
        JulianNoLeap = 0,
        /// <summary>n：0-365，闰年计 2 月 29 日。</summary>
        ZeroBasedDay = 1,
        /// <summary>Mm.w.d：m 月第 w 个星期 d（w=5 表最后一个）。</summary>
        MonthWeekDay = 2,
    };

    /// <summary>一条切换日期规则 + 当日时刻（秒）。</summary>
    struct PosixDayRule final
    {
        /// <summary>日期形式。</summary>
        PosixDayKind Kind = PosixDayKind::MonthWeekDay;
        /// <summary>M 形式的月（1-12）。</summary>
        UInt32 Month = 3;
        /// <summary>M 形式的第几周（1-5，5 = 最后一个）。</summary>
        UInt32 Week = 2;
        /// <summary>M 形式的星期（0 = 周日）。</summary>
        UInt32 DayOfWeek = 0;
        /// <summary>Jn / n 形式的年内天数。</summary>
        UInt32 DayOfYear = 0;
        /// <summary>当地墙钟时刻（秒，0 起算；缺省 2 点 = 7200）。</summary>
        Int32 TimeSeconds = 7200;
    };

    /// <summary>POSIX TZ 串的解析结果。</summary>
    struct PosixTzResult final
    {
        /// <summary>解析成功。</summary>
        bool Valid = false;

        /// <summary>标准时缩写（如 "EST"）。</summary>
        String StandardName;

        /// <summary>标准时 UTC 偏移秒（东正西负；EST5 → -18000）。</summary>
        Int32 StandardOffset = 0;

        /// <summary>是否有夏令时。</summary>
        bool HasDst = false;

        /// <summary>夏令时缩写（如 "EDT"）。</summary>
        String DstName;

        /// <summary>夏令时 UTC 偏移秒（缺省 = 标准 + 3600）。</summary>
        Int32 DstOffset = 0;

        /// <summary>进入夏令时的规则。</summary>
        PosixDayRule Start;

        /// <summary>退出夏令时的规则。</summary>
        PosixDayRule End;

        /// <summary>错误说明（Valid=false 时非空）。</summary>
        String Error;
    };

    /// <summary>
    /// POSIX TZ 串的解析与求值（静态门面）。
    /// </summary>
    class PosixTimeZone final
    {
    public:
        /// <summary>禁用实例化。</summary>
        PosixTimeZone() = delete;

        // ------------------------------------------------------------------
        //  解析
        // ------------------------------------------------------------------

        /// <summary>解析 POSIX TZ 串。</summary>
        /// <param name="text">TZ 串（不含两侧换行）。</param>
        /// <param name="result">解析结果；失败时 Valid=false 且 Error 说明。</param>
        /// <returns>解析成功返回 true。</returns>
        /// <remarks>
        /// DST 出现但没有规则段时，按 POSIX 惯例采用美国规则
        /// （M3.2.0/2 与 M11.1.0/2）。缩写仅接受字母；&lt;...&gt; 引用形式拒绝。
        /// </remarks>
        [[nodiscard]] static bool TryParse(const StringView& text, PosixTzResult& result)
        {
            result.Valid = false;
            result.StandardName.Clear();
            result.StandardOffset = 0;
            result.HasDst = false;
            result.DstName.Clear();
            result.DstOffset = 0;
            result.Start = PosixDayRule{};
            result.End = PosixDayRule{};
            result.Error.Clear();

            SizeType cursor = 0;
            const SizeType length = text.Length();

            // ---- 标准时缩写 ----
            if (!ReadName(text, cursor, result.StandardName))
            {
                result.Error = String("缺少标准时缩写");
                return false;
            }

            // ---- 标准时偏移（必填）----
            if (!ReadOffset(text, cursor, result.StandardOffset))
            {
                result.Error = String("缺少标准时偏移");
                return false;
            }

            // ---- 可选 DST 段 ----
            SizeType save = cursor;
            String dstName;
            if (!ReadName(text, cursor, dstName) || cursor == save)
            {
                cursor = save;
                return FinalizeNoDst(result);  // 没有 DST 缩写：收工
            }
            result.HasDst = true;
            result.DstName = dstName;

            // DST 偏移可选（缺省 = 标准偏移 + 1 小时）
            save = cursor;
            Int32 dstOffset = 0;
            if (!ReadOffset(text, cursor, dstOffset))
            {
                cursor = save;
                dstOffset = result.StandardOffset + 3600;
            }
            result.DstOffset = dstOffset;

            // ---- 可选规则段（缺省 = 美国规则）----
            result.Start = MakeUsStart();
            result.End = MakeUsEnd();
            if (cursor < length && text[cursor] == ',')
            {
                ++cursor;
                if (!ReadDayRule(text, cursor, result.Start))
                {
                    result.Error = String("进入规则非法");
                    return false;
                }
                if (cursor >= length || text[cursor] != ',')
                {
                    result.Error = String("缺少退出规则分隔符");
                    return false;
                }
                ++cursor;
                if (!ReadDayRule(text, cursor, result.End))
                {
                    result.Error = String("退出规则非法");
                    return false;
                }
            }
            if (cursor != length)
            {
                result.Error = String("TZ 串有残余字符");
                return false;
            }
            result.Valid = true;
            return true;
        }

        // ------------------------------------------------------------------
        //  求值
        // ------------------------------------------------------------------

        /// <summary>某 Unix 时点是否处于夏令时。</summary>
        /// <param name="tz">已解析的 TZ。</param>
        /// <param name="unixSeconds">Unix 时点。</param>
        /// <returns>处于夏令时返回 true（无 DST 恒为 false）。</returns>
        /// <remarks>
        /// 对时点所在 UTC 年及其前后一年的切换区间各查一次，覆盖南半球
        /// 的区间环绕（startUtc > endUtc）。
        /// </remarks>
        [[nodiscard]] static bool IsDstAt(const PosixTzResult& tz, Int64 unixSeconds)
        {
            if (!tz.HasDst)
            {
                return false;
            }
            const Int64 year = YearOfUtc(unixSeconds);
            for (const Int64 candidateYear : {year - 1, year, year + 1})
            {
                // S(Y)：该年的进入时刻；E(Y)：该年的退出时刻
                Int64 startUtc = 0;
                Int64 endSameYear = 0;
                TransitionsForYear(tz, candidateYear, startUtc, endSameYear);
                Int64 endNextYear = 0;
                Int64 ignoredStart = 0;
                TransitionsForYear(tz, candidateYear + 1, ignoredStart, endNextYear);

                // S(Y) 之后最近的退出：优先同年，否则次年（南半球循环
                // 从 10 月跨到次年 4 月，按年份硬配会错位半年）
                Int64 endAfter = 0;
                bool hasEnd = false;
                if (endSameYear > startUtc)
                {
                    endAfter = endSameYear;
                    hasEnd = true;
                }
                else if (endNextYear > startUtc)
                {
                    endAfter = endNextYear;
                    hasEnd = true;
                }
                if (hasEnd && unixSeconds >= startUtc && unixSeconds < endAfter)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>某 Unix 时点的 UTC 偏移秒（东正西负）。</summary>
        /// <param name="tz">已解析的 TZ。</param>
        /// <param name="unixSeconds">Unix 时点。</param>
        /// <returns>生效偏移秒。</returns>
        [[nodiscard]] static Int32 OffsetAt(const PosixTzResult& tz, Int64 unixSeconds)
        {
            if (!tz.HasDst)
            {
                return tz.StandardOffset;
            }
            return IsDstAt(tz, unixSeconds) ? tz.DstOffset : tz.StandardOffset;
        }

        /// <summary>计算某年的两个切换时刻（Unix 秒）。</summary>
        /// <param name="tz">已解析的 TZ。</param>
        /// <param name="year">民用年（规则在该年的当地墙上时间生效）。</param>
        /// <param name="startUtc">输出：进入夏令时的 UTC 时点。</param>
        /// <param name="endUtc">输出：退出夏令时的 UTC 时点。</param>
        /// <returns>有 DST 规则返回 true。</returns>
        /// <remarks>
        /// 进入时刻的墙钟按**标准时**解释（startUtc = local - 标准偏移），
        /// 退出时刻按**夏令时**解释（endUtc = local - 夏令时偏移）——POSIX
        /// 的规定，两个偏移不同向时会出现"先退出再进入"的怪年（南半球）。
        /// </remarks>
        static void TransitionsForYear(const PosixTzResult& tz, Int64 year,
                                       Int64& startUtc, Int64& endUtc)
        {
            const Int64 startLocal = DayRuleToUnixLocal(tz.Start, year);
            const Int64 endLocal = DayRuleToUnixLocal(tz.End, year);
            startUtc = startLocal - static_cast<Int64>(tz.StandardOffset);
            endUtc = endLocal - static_cast<Int64>(tz.DstOffset);
        }

    private:
        // ------------------------------------------------------------------
        //  民用日历算术（自含 Hinnant 算法；不依赖 Time 门类）
        // ------------------------------------------------------------------

        /// <summary>年月日 → 自纪元日数（1970-01-01 = 0；Hinnant 算法）。</summary>
        [[nodiscard]] static Int64 DaysFromCivil(Int64 year, UInt32 month, UInt32 day) noexcept
        {
            const Int64 adjustedYear = year - (month <= 2 ? 1 : 0);
            const Int64 era = (adjustedYear >= 0 ? adjustedYear : adjustedYear - 399) / 400;
            const UInt32 yearOfEra = static_cast<UInt32>(adjustedYear - era * 400);
            const UInt32 monthOffset = (month > 2) ? (month - 3) : (month + 9);
            const UInt32 dayOfYear = (153 * monthOffset + 2) / 5 + day - 1;
            const UInt32 dayOfEra = yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 +
                                    dayOfYear;
            return era * 146097 + static_cast<Int64>(dayOfEra) - 719468;
        }

        /// <summary>是否闰年。</summary>
        [[nodiscard]] static bool IsLeapYear(Int64 year) noexcept
        {
            return ((year % 4) == 0 && (year % 100) != 0) || ((year % 400) == 0);
        }

        /// <summary>自纪元日数 → 星期（0 = 周日；纪元日 0 是周四）。</summary>
        [[nodiscard]] static UInt32 WeekdayFromDays(Int64 days) noexcept
        {
            return static_cast<UInt32>((days + 4) % 7);
        }

        /// <summary>非闰年计数的年内累计天数表（1 月起）。</summary>
        [[nodiscard]] static UInt32 CumulativeDaysNoLeap(UInt32 month) noexcept
        {
            static const UInt32 table[13] = {0, 0, 31, 59, 90, 120, 151, 181,
                                             212, 243, 273, 304, 334};
            return table[month > 12 ? 12 : month];
        }

        /// <summary>某月的天数。</summary>
        [[nodiscard]] static UInt32 DaysInMonth(Int64 year, UInt32 month) noexcept
        {
            static const UInt32 table[13] = {0, 31, 28, 31, 30, 31, 30, 31,
                                             31, 30, 31, 30, 31};
            if (month == 2 && IsLeapYear(year))
            {
                return 29;
            }
            return table[month > 12 ? 12 : month];
        }

        // ------------------------------------------------------------------
        //  解析助手
        // ------------------------------------------------------------------

        /// <summary>读字母缩写到 name；至少 1 字符才推进游标。</summary>
        static bool ReadName(const StringView& text, SizeType& cursor, String& name)
        {
            SizeType begin = cursor;
            while (cursor < text.Length() &&
                   ((text[cursor] >= 'A' && text[cursor] <= 'Z') ||
                    (text[cursor] >= 'a' && text[cursor] <= 'z')))
            {
                ++cursor;
            }
            if (cursor == begin)
            {
                return false;
            }
            name = String(text.Data() + begin, cursor - begin);
            return true;
        }

        /// <summary>读 [+-]hh[:mm[:ss]] 偏移；返回"加到 UTC 得本地"的秒数。</summary>
        static bool ReadOffset(const StringView& text, SizeType& cursor, Int32& utcOffset)
        {
            const SizeType length = text.Length();
            if (cursor >= length)
            {
                return false;
            }
            Int32 sign = 1;  // 缺省正（POSIX：西正，即本地 = UTC - 值）
            if (text[cursor] == '+')
            {
                ++cursor;
            }
            else if (text[cursor] == '-')
            {
                sign = -1;
                ++cursor;
            }
            Int32 hours = 0;
            Int32 minutes = 0;
            Int32 seconds = 0;
            if (!ReadDigits(text, cursor, 2, hours))
            {
                return false;
            }
            if (cursor < length && text[cursor] == ':')
            {
                ++cursor;
                if (!ReadDigits(text, cursor, 2, minutes))
                {
                    return false;
                }
                if (cursor < length && text[cursor] == ':')
                {
                    ++cursor;
                    if (!ReadDigits(text, cursor, 2, seconds))
                    {
                        return false;
                    }
                }
            }
            // POSIX 偏移是西正：本地 = UTC - 值 → 东正表示取负
            const Int32 magnitude = hours * 3600 + minutes * 60 + seconds;
            utcOffset = static_cast<Int32>(sign * magnitude * -1);
            return true;
        }

        /// <summary>读最多 width 位的十进制数（1-2 位，不足允许）。</summary>
        static bool ReadDigits(const StringView& text, SizeType& cursor, SizeType maxWidth,
                               Int32& value)
        {
            SizeType count = 0;
            Int32 parsed = 0;
            while (count < maxWidth && cursor < text.Length() &&
                   text[cursor] >= '0' && text[cursor] <= '9')
            {
                parsed = parsed * 10 + static_cast<Int32>(text[cursor] - '0');
                ++cursor;
                ++count;
            }
            if (count == 0)
            {
                return false;
            }
            value = parsed;
            return true;
        }

        /// <summary>读一条切换规则（日形式 [/时间]）；时间缺省 2 点。</summary>
        static bool ReadDayRule(const StringView& text, SizeType& cursor, PosixDayRule& rule)
        {
            const SizeType length = text.Length();
            if (cursor >= length)
            {
                return false;
            }
            if (text[cursor] == 'J')
            {
                ++cursor;
                rule.Kind = PosixDayKind::JulianNoLeap;
                Int32 day = 0;
                if (!ReadDigits(text, cursor, 3, day) || day < 1 || day > 365)
                {
                    return false;
                }
                rule.DayOfYear = static_cast<UInt32>(day);
            }
            else if (text[cursor] == 'M')
            {
                ++cursor;
                rule.Kind = PosixDayKind::MonthWeekDay;
                Int32 month = 0;
                Int32 week = 0;
                Int32 weekday = 0;
                if (!ReadDigits(text, cursor, 2, month) || month < 1 || month > 12)
                {
                    return false;
                }
                if (cursor >= length || text[cursor] != '.')
                {
                    return false;
                }
                ++cursor;
                if (!ReadDigits(text, cursor, 1, week) || week < 1 || week > 5)
                {
                    return false;
                }
                if (cursor >= length || text[cursor] != '.')
                {
                    return false;
                }
                ++cursor;
                if (!ReadDigits(text, cursor, 1, weekday) || weekday > 6)
                {
                    return false;
                }
                rule.Month = static_cast<UInt32>(month);
                rule.Week = static_cast<UInt32>(week);
                rule.DayOfWeek = static_cast<UInt32>(weekday);
            }
            else
            {
                rule.Kind = PosixDayKind::ZeroBasedDay;
                Int32 day = 0;
                if (!ReadDigits(text, cursor, 3, day) || day < 0 || day > 365)
                {
                    return false;
                }
                rule.DayOfYear = static_cast<UInt32>(day);
            }
            // 可选时间：/hh[:mm[:ss]]（缺省 2 点）；符号按 POSIX 同偏移约定
            if (cursor < length && text[cursor] == '/')
            {
                ++cursor;
                Int32 sign = 1;
                if (cursor < length && (text[cursor] == '+' || text[cursor] == '-'))
                {
                    sign = text[cursor] == '-' ? -1 : 1;
                    ++cursor;
                }
                Int32 hours = 0;
                Int32 minutes = 0;
                Int32 seconds = 0;
                if (!ReadDigits(text, cursor, 2, hours))
                {
                    return false;
                }
                if (cursor < length && text[cursor] == ':')
                {
                    ++cursor;
                    if (!ReadDigits(text, cursor, 2, minutes))
                    {
                        return false;
                    }
                    if (cursor < length && text[cursor] == ':')
                    {
                        ++cursor;
                        if (!ReadDigits(text, cursor, 2, seconds))
                        {
                            return false;
                        }
                    }
                }
                rule.TimeSeconds = sign * (hours * 3600 + minutes * 60 + seconds);
            }
            return true;
        }

        /// <summary>Mm.w.d 规则 → 当地墙钟 Unix 秒（把规则日换算成日期）。</summary>
        [[nodiscard]] static Int64 DayRuleToUnixLocal(const PosixDayRule& rule, Int64 year)
        {
            UInt64 dayOfYear = 0;  // 0 起算的年内天序
            if (rule.Kind == PosixDayKind::MonthWeekDay)
            {
                const Int64 monthStart = DaysFromCivil(year, rule.Month, 1);
                const UInt32 firstWeekday = WeekdayFromDays(monthStart);
                UInt32 target = 1 + (rule.DayOfWeek + 7u - firstWeekday) % 7u;
                target += (rule.Week - 1u) * 7u;
                const UInt32 daysInMonth = DaysInMonth(year, rule.Month);
                if (rule.Week >= 5u || target > daysInMonth)
                {
                    // w=5（或溢出）取最后一个
                    while (target > daysInMonth)
                    {
                        target -= 7u;
                    }
                }
                dayOfYear = static_cast<UInt64>(DaysFromCivil(year, rule.Month, target) -
                                                DaysFromCivil(year, 1, 1));
            }
            else if (rule.Kind == PosixDayKind::JulianNoLeap)
            {
                // Jn 不计 2 月 29：n ≤ 59 原样；n > 59 在闰年 +1 天
                dayOfYear = static_cast<UInt64>(rule.DayOfYear - 1u);
                if (rule.DayOfYear > 59u && IsLeapYear(year))
                {
                    ++dayOfYear;
                }
            }
            else
            {
                dayOfYear = static_cast<UInt64>(rule.DayOfYear);  // n：0 起算含 2/29
            }
            const Int64 dayStart = DaysFromCivil(year, 1, 1) + static_cast<Int64>(dayOfYear);
            return dayStart * 86400 + static_cast<Int64>(rule.TimeSeconds);
        }

        /// <summary>美国缺省规则：3 月第 2 个周日 2 点进、11 月第 1 个周日 2 点出。</summary>
        [[nodiscard]] static PosixDayRule MakeUsStart()
        {
            PosixDayRule rule;
            rule.Kind = PosixDayKind::MonthWeekDay;
            rule.Month = 3;
            rule.Week = 2;
            rule.DayOfWeek = 0;
            rule.TimeSeconds = 7200;
            return rule;
        }

        /// <summary>美国缺省退出规则。</summary>
        [[nodiscard]] static PosixDayRule MakeUsEnd()
        {
            PosixDayRule rule;
            rule.Kind = PosixDayKind::MonthWeekDay;
            rule.Month = 11;
            rule.Week = 1;
            rule.DayOfWeek = 0;
            rule.TimeSeconds = 7200;
            return rule;
        }

        /// <summary>无 DST 的收尾：填 US 规则占位并置 Valid。</summary>
        static bool FinalizeNoDst(PosixTzResult& result)
        {
            result.HasDst = false;
            result.DstOffset = result.StandardOffset;
            result.Start = MakeUsStart();
            result.End = MakeUsEnd();
            result.Valid = true;
            return true;
        }

        /// <summary>Unix 时点所在的 UTC 年。</summary>
        [[nodiscard]] static Int64 YearOfUtc(Int64 unixSeconds) noexcept
        {
            // 以均摊 365.25 天粗定位，再向两侧校正（跨闰年边界安全）
            Int64 year = 1970 + static_cast<Int64>(unixSeconds / 31556952.0);
            while (DaysFromCivil(year + 1, 1, 1) * 86400 <= unixSeconds)
            {
                ++year;
            }
            while (year > 0 && DaysFromCivil(year, 1, 1) * 86400 > unixSeconds)
            {
                --year;
            }
            return year;
        }
    };
}  // namespace ASL::Globalization
