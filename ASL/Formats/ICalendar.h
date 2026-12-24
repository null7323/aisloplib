#pragma once

// ============================================================================
//  ASL/Formats/ICalendar.h
//  iCalendar（RFC 5545）：RRULE 递归规则解析/展开 + 最小可用的 .ics 文档读写
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  库里有完整的 Cron 引擎（Time/CronExpression.h、Time/CronScheduler.h），但 cron 只能
//  表达"等间隔 + 星期几/几号"，而真实的日历文件（.ics）里装的是 iCalendar RRULE：
//  "每个月最后一个工作日"（BYDAY=MO..FR;BYSETPOS=-1）、"每个第 2 个星期二"
//  （BYDAY=2TU）、"每年 3 月第 2 个星期日"（BYMONTH=3;BYDAY=2SU）、带 COUNT/UNTIL 的
//  有限序列、按周号定位（BYWEEKNO）……这些 cron 一个都写不出来：cron 的日/周是 OR
//  语义，也没有"第 n 个星期几"和"从本期候选集合里挑第 n 个"的概念。Formats 下同样没有
//  任何 .ics 读写能力，调用方只能自己对字符串 Split，一遇到折行、TEXT 转义或属性参数
//  就静默错位。本模块补上这两块：RRULE 解析 + 展开引擎，以及 VCALENDAR/VEVENT 的读写。
//
//  【时区：本模块一律按"朴素时间 / UTC 字面值"处理，不做任何时区换算】
//  --------------------------------------------------------------------------
//  RFC 5545 的时间语义依赖 VTIMEZONE 组件与 TZID 参数：同一串数字在不同时区、不同
//  历史规则下代表不同的绝对时刻，夏令时还会让"每天 09:00"在切换日变成 08:00/10:00。
//  本模块**不解析 VTIMEZONE、不查夏令时表**，因此：
//    * 任何本模块会消费的时间属性（DTSTART/DTEND）若带 TZID= 参数，一律**报错拒绝**
//      ——宁可拒绝，绝不猜时区；
//    * 带 Z 后缀的值标为 UTC，不带 Z 的值标为浮动时间；两者都只做字面 tick 比较，
//      绝不因为标签不同而平移；
//    * VTIMEZONE 组件整体跳过（不解析其 STANDARD/DAYLIGHT 规则），只在 Warnings() 里
//      记一条提示；其内部属性不会被误当成事件属性；
//    * 展开结果与 DTSTART 共享同一个 DateTimeKind 标记。
//  换言之，"跨时区/跨夏令时的绝对时刻正确性"不在本模块能力范围内。需要时请调用方先用
//  TimeZoneInfo 把值折算成 UTC 再喂进来。
//
//  RRULE 支持范围（RFC 5545 §3.3.10）
//  --------------------------------------------------------------------------
//  * FREQ：SECONDLY / MINUTELY / HOURLY / DAILY / WEEKLY / MONTHLY / YEARLY 全部支持；
//  * INTERVAL、COUNT（从 DTSTART 起算且包含 DTSTART）、UNTIL（闭区间）、WKST；
//  * BYMONTH / BYWEEKNO / BYYEARDAY / BYMONTHDAY / BYDAY（允许 ±n 序号）/
//    BYHOUR / BYMINUTE / BYSECOND / BYSETPOS；
//  * 展开语义按 RFC 的 expand-or-limit 表实现：
//      - FREQ <= DAILY（DAILY/WEEKLY/MONTHLY/YEARLY）：以"期间"（日/周/月/年）为单位
//        枚举日期，BYMONTH/BYWEEKNO/BYYEARDAY/BYMONTHDAY/BYDAY 作为过滤（Limit），
//        BYHOUR/BYMINUTE/BYSECOND 在期间内交叉展开（Expand），BYSETPOS 在"本期升序
//        实例表"上按 ±n 取位；
//      - FREQ >= HOURLY（HOURLY/MINUTELY/SECONDLY）：以频率单位步进，同级及更高级的
//        BY* 作为 Limit，低一级的 BY* 作为 Expand（HOURLY 的 BYMINUTE×BYSECOND、
//        MINUTELY 的 BYSECOND、SECONDLY 无下级）。
//  * **明确拒绝**（返回 false + 具体 error，绝不静默忽略）：
//      - 未知部件名：BYEASTER / RSCALE / SKIP / X-* 等 RFC 5545 之外的扩展一律拒绝；
//      - BY* 取值里出现范围写法（如 BYMONTHDAY=1-5）：RFC 的 BY* 只允许逗号列表，
//        范围是某些实现的方言，本模块拒绝而不是猜语义；
//      - RFC 表中标为 N/A 的组合：BYWEEKNO 只配 YEARLY；BYYEARDAY 不配 WEEKLY/
//        MONTHLY；BYMONTHDAY 不配 WEEKLY；带序号 BYDAY 配 FREQ <= WEEKLY
//        （RFC 原文：MUST NOT be specified with a numeric value when FREQ is not
//        MONTHLY or YEARLY）；
//      - BYWEEKNO 与带序号 BYDAY 同时出现：RFC 要求在周内展开序号，而主流实现按全年
//        展开，语义有分歧，本模块拒绝；
//      - BYDAY 里同时出现带序号与不带序号的星期（如 MO,2TU）：RFC 把序号项按
//        Expand、普通项按 Limit 处理（并集），而 dateutil 取交（结果恒为空），两种语义
//        互相冲突，本模块拒绝；
//      - BYSETPOS 配 FREQ <= HOURLY：实现未覆盖，拒绝而不是给出错误日期；
//      - COUNT 与 UNTIL 同时出现（RFC 二者互斥）、COUNT/INTERVAL < 1、
//        BYSECOND=60（闰秒，DateTime 无法表达）等越界值。
//  * 从 DTSTART 派生的隐式部件（RFC 5545 §3.3.10）：四个日期级 BY*
//    （BYWEEKNO/BYYEARDAY/BYMONTHDAY/BYDAY）全部缺席时，FREQ=YEARLY 取 DTSTART 的
//    月与日，FREQ=MONTHLY 取 DTSTART 的日，FREQ=WEEKLY 取 DTSTART 的星期。缺这一步
//    的话 FREQ=MONTHLY;COUNT=5 会把整月每一天都展开出来（dateutil 同样如此处理）。
//  实现说明：MINUTELY/HOURLY 的 BYMINUTE/BYHOUR 不做 dateutil 那种"可达性预筛"
//  （interval 与 60/24 不互素时某些取值永远到不了）。本模块按步进 + 过滤实现，到不了的
//  取值自然不会出现；若整个取值集合都不可达，结果是空序列而不是异常。
//
//  迭代上限（防止病态规则挂死）
//  --------------------------------------------------------------------------
//  无解或极稀疏的规则必须在有限步内失败，而不是把线程转死。三个预算都在
//  RecurrenceOptions 里可调，超限时返回 false 并写 error（不返回半截结果）：
//    * MaxDayVisits（默认 200000 天 ≈ 547 年）：日期级枚举累计访问的天数；
//    * MaxInstantSteps（默认 500000）：HOURLY/MINUTELY/SECONDLY 的步进循环次数；
//    * MaxPeriods（默认 4000000）：期间推进次数（同时兜住"整段早于窗口"的空转）。
//  例：FREQ=YEARLY;BYMONTH=2;BYMONTHDAY=30 永远不会命中，预算耗尽后返回
//  "超过迭代上限"错误。整段早于窗口的期间会被直接跳过（COUNT 未给出时），因此"窗口在
//  很久以后"不会变慢。
//
//  失败语义
//  --------------------------------------------------------------------------
//  全部入口都是"bool 返回 + error 字符串"，不抛异常。解析失败时输出参数保持原值
//  （值语义，与 CronExpression::TryParse 同款）；展开失败时清空输出列表，避免调用方
//  误用半截结果。
//
//  用法
//  --------------------------------------------------------------------------
//      using namespace ASL;
//      Formats::RecurrenceRule rule;
//      String error;
//      if (!Formats::RecurrenceRule::TryParse(StringView("FREQ=MONTHLY;BYDAY=-1FR;COUNT=6"),
//                                             Time::DateTime::FromComponents(2026, 1, 1, 9, 0, 0),
//                                             rule, error)) { /* error 说明原因 */ }
//      auto dates = rule.Expand(Time::DateTime::FromComponents(2026, 1, 1),
//                               Time::DateTime::FromComponents(2027, 1, 1), 100);
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "../Time/DateTime.h"
#include "../Time/TimeSpan.h"

#include <limits>
#include <utility>

namespace ASL::Formats
{
    /// <summary>RRULE 的 FREQ（RFC 5545 §3.3.10）；枚举顺序即"周期从细到粗"。</summary>
    enum class RecurrenceFrequency : UInt8
    {
        /// <summary>每秒一次。</summary>
        Secondly = 0,
        /// <summary>每分钟一次。</summary>
        Minutely = 1,
        /// <summary>每小时一次。</summary>
        Hourly = 2,
        /// <summary>每天一次。</summary>
        Daily = 3,
        /// <summary>每周一次（以 WKST 为周起点）。</summary>
        Weekly = 4,
        /// <summary>每月一次。</summary>
        Monthly = 5,
        /// <summary>每年一次。</summary>
        Yearly = 6
    };

    namespace Implementation
    {
        /// <summary>ASCII 转大写（只处理 a-z，其余原样返回）。</summary>
        /// <param name="value">输入字符。</param>
        /// <returns>大写字符。</returns>
        [[nodiscard]] inline char IcalToUpper(char value) noexcept
        {
            return (value >= 'a' && value <= 'z') ? static_cast<char>(value - ('a' - 'A')) : value;
        }

        /// <summary>向下取整的整数除法（负数区间同样正确）。</summary>
        /// <param name="value">被除数。</param>
        /// <param name="divisor">除数，调用方保证非零。</param>
        /// <returns>向下取整的商。</returns>
        [[nodiscard]] inline Int64 IcalFloorDiv(Int64 value, Int64 divisor) noexcept
        {
            Int64 quotient = value / divisor;
            if ((value % divisor) != 0 && ((value < 0) != (divisor < 0)))
            {
                --quotient;
            }
            return quotient;
        }

        /// <summary>向下取整的整数取模（结果符号与除数一致）。</summary>
        /// <param name="value">被除数。</param>
        /// <param name="divisor">除数，调用方保证非零。</param>
        /// <returns>落在 [0, divisor) 的余数。</returns>
        [[nodiscard]] inline Int64 IcalFloorMod(Int64 value, Int64 divisor) noexcept
        {
            const Int64 remainder = value % divisor;
            return (remainder != 0 && ((remainder < 0) != (divisor < 0))) ? remainder + divisor : remainder;
        }

        /// <summary>两个字符视图是否忽略 ASCII 大小写相等。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>相等时为 true。</returns>
        [[nodiscard]] inline bool IcalEqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length())
            {
                return false;
            }
            const SizeType leftLength = left.Length();
            for (SizeType index = 0; index < leftLength; ++index)
            {
                if (IcalToUpper(left[index]) != IcalToUpper(right[index]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>字符视图是否以给定的大写字面量为前缀（忽略大小写）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="prefix">C 字符串前缀，必须全大写。</param>
        /// <returns>是前缀时为 true。</returns>
        [[nodiscard]] inline bool IcalStartsWithIgnoreCase(StringView text, const char* prefix) noexcept
        {
            SizeType index = 0;
            while (prefix[index] != '\0')
            {
                if (index >= text.Length() || IcalToUpper(text[index]) != prefix[index])
                {
                    return false;
                }
                ++index;
            }
            return true;
        }

        /// <summary>把两个视图拼成一个新字符串（String 之间没有便捷的 + 重载可用时使用）。</summary>
        /// <param name="left">前缀。</param>
        /// <param name="right">后缀。</param>
        /// <returns>拼接结果。</returns>
        [[nodiscard]] inline String IcalConcat(StringView left, StringView right)
        {
            String result(left);
            result.Append(right);
            return result;
        }

        /// <summary>把三个视图依次拼成一个新字符串。</summary>
        /// <param name="first">第一段。</param>
        /// <param name="second">第二段。</param>
        /// <param name="third">第三段。</param>
        /// <returns>拼接结果。</returns>
        [[nodiscard]] inline String IcalConcat(StringView first, StringView second, StringView third)
        {
            String result(first);
            result.Append(second);
            result.Append(third);
            return result;
        }

        /// <summary>
        /// 解析带可选符号的十进制整数并做区间校验。非数字与越界合并为同一种失败，
        /// 由调用方在 error 里补上允许范围，避免为错误分类引入枚举。
        /// </summary>
        /// <param name="text">待解析文本（不允许首尾空白，调用方先 Trim）。</param>
        /// <param name="minimum">允许的最小值。</param>
        /// <param name="maximum">允许的最大值。</param>
        /// <param name="value">输出数值，仅成功时写入。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] inline bool IcalParseInteger(StringView text, Int32 minimum, Int32 maximum,
                                                    Int32& value) noexcept
        {
            if (text.IsEmpty())
            {
                return false;
            }
            SizeType index = 0;
            Int64 sign = 1;
            if (text[0] == '+' || text[0] == '-')
            {
                sign = (text[0] == '-') ? -1 : 1;
                index = 1;
            }
            if (index >= text.Length())
            {
                return false;
            }
            Int64 accumulated = 0;
            for (; index < text.Length(); ++index)
            {
                const char character = text[index];
                if (character < '0' || character > '9')
                {
                    return false;
                }
                accumulated = accumulated * 10 + static_cast<Int64>(character - '0');
                // 字段上界最大 366：超过 100000 必然是越界值，提前阻断乘法溢出。
                if (accumulated > 100000)
                {
                    return false;
                }
            }
            accumulated *= sign;
            if (accumulated < static_cast<Int64>(minimum) || accumulated > static_cast<Int64>(maximum))
            {
                return false;
            }
            value = static_cast<Int32>(accumulated);
            return true;
        }

        /// <summary>两字母星期名（SU/MO/TU/WE/TH/FR/SA）转 DayOfWeek，忽略大小写。</summary>
        /// <param name="text">长度必须恰好为 2 的视图。</param>
        /// <param name="day">输出的星期。</param>
        /// <returns>识别成功时为 true。</returns>
        [[nodiscard]] inline bool IcalParseWeekdayName(StringView text, Time::DayOfWeek& day) noexcept
        {
            if (text.Length() != 2)
            {
                return false;
            }
            static constexpr const char* names[7] = {"SU", "MO", "TU", "WE", "TH", "FR", "SA"};
            for (Int32 index = 0; index < 7; ++index)
            {
                if (IcalToUpper(text[0]) == names[index][0] && IcalToUpper(text[1]) == names[index][1])
                {
                    day = static_cast<Time::DayOfWeek>(index);
                    return true;
                }
            }
            return false;
        }

        /// <summary>把 DayOfWeek 写成两字母大写名。</summary>
        /// <param name="day">星期。</param>
        /// <returns>静态存储的两字符名称（越界时回退为 MO）。</returns>
        [[nodiscard]] inline const char* IcalWeekdayName(Time::DayOfWeek day) noexcept
        {
            static constexpr const char* names[7] = {"SU", "MO", "TU", "WE", "TH", "FR", "SA"};
            const Int32 index = static_cast<Int32>(day);
            return (index >= 0 && index < 7) ? names[index] : "MO";
        }

        /// <summary>日号（自 1970-01-01 起的天数）转星期索引（星期日 = 0）。</summary>
        /// <param name="dayNumber">日号。</param>
        /// <returns>0..6，星期日为 0。</returns>
        [[nodiscard]] inline Int32 IcalWeekdayIndex(Int64 dayNumber) noexcept
        {
            // 1970-01-01 是星期四；以星期日为 0 计即 4。
            return static_cast<Int32>(IcalFloorMod(dayNumber + 4, 7));
        }

        /// <summary>某公历年有多少天（365 或 366）。</summary>
        /// <param name="year">公历年。</param>
        /// <returns>365 或 366。</returns>
        [[nodiscard]] inline Int64 IcalYearLength(Int64 year) noexcept
        {
            return Time::Implementation::IsLeapYear(year) ? 366 : 365;
        }

        /// <summary>
        /// 某年按 <paramref name="weekStart"/> 计的"第 1 周"起始日号：第 1 周是包含至少
        /// 4 天本年日期的那个周（ISO 8601 规则的 WKST 通用化）。
        /// </summary>
        /// <param name="year">公历年。</param>
        /// <param name="weekStart">周首日索引（星期日 = 0）。</param>
        /// <returns>第 1 周首日的日号，可能落在上一年。</returns>
        [[nodiscard]] inline Int64 IcalFirstWeekStart(Int64 year, Int32 weekStart) noexcept
        {
            const Int64 januaryFirst = Time::Implementation::DaysFromCivil(year, 1, 1);
            const Int32 offset = static_cast<Int32>(IcalFloorMod(
                static_cast<Int64>(IcalWeekdayIndex(januaryFirst)) - weekStart, 7));
            return offset <= 3 ? januaryFirst - offset : januaryFirst - offset + 7;
        }

        /// <summary>某年按给定周首日计的总周数（52 或 53）。</summary>
        /// <param name="year">公历年。</param>
        /// <param name="weekStart">周首日索引（星期日 = 0）。</param>
        /// <returns>该年的周总数。</returns>
        [[nodiscard]] inline Int32 IcalWeeksInYear(Int64 year, Int32 weekStart) noexcept
        {
            const Int64 current = IcalFirstWeekStart(year, weekStart);
            const Int64 next = IcalFirstWeekStart(year + 1, weekStart);
            return static_cast<Int32>((next - current) / 7);
        }

        /// <summary>
        /// 求日号所属的"周编号年 + 周序号"。跨年周按归属规则折算：1 月初可能属于上一年
        /// 的最后一周，12 月末可能属于下一年的第 1 周。
        /// </summary>
        /// <param name="dayNumber">日号。</param>
        /// <param name="weekStart">周首日索引（星期日 = 0）。</param>
        /// <param name="weekYear">输出周编号所属年份。</param>
        /// <param name="weekNumber">输出周序号（1 起）。</param>
        inline void IcalWeekInfo(Int64 dayNumber, Int32 weekStart, Int64& weekYear,
                                 Int32& weekNumber) noexcept
        {
            Int64 year = 0;
            UInt32 month = 0;
            UInt32 day = 0;
            Time::Implementation::CivilFromDays(dayNumber, year, month, day);

            const Int64 firstStart = IcalFirstWeekStart(year, weekStart);
            if (dayNumber < firstStart)
            {
                weekYear = year - 1;
                weekNumber = IcalWeeksInYear(year - 1, weekStart);
                return;
            }
            const Int32 number = static_cast<Int32>((dayNumber - firstStart) / 7) + 1;
            const Int32 total = IcalWeeksInYear(year, weekStart);
            if (number > total)
            {
                weekYear = year + 1;
                weekNumber = number - total;
                return;
            }
            weekYear = year;
            weekNumber = number;
        }

        /// <summary>整数列表是否包含某个值（列表规模只有个位到几十个元素，线性扫描最快）。</summary>
        /// <param name="values">待搜索列表。</param>
        /// <param name="target">目标值。</param>
        /// <returns>包含时为 true。</returns>
        [[nodiscard]] inline bool IcalContainsValue(const Collections::List<Int32>& values,
                                                     Int32 target) noexcept
        {
            for (SizeType index = 0; index < values.Count(); ++index)
            {
                if (values[index] == target)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>升序排序并去重（RFC 的 BY* 列表是集合，顺序与重复都不承载语义）。</summary>
        /// <param name="values">原地修改的列表。</param>
        inline void IcalNormalizeValues(Collections::List<Int32>& values)
        {
            if (values.Count() < 2)
            {
                return;
            }
            values.Sort();
            SizeType write = 1;
            for (SizeType read = 1; read < values.Count(); ++read)
            {
                if (values[read] != values[write - 1])
                {
                    values[write] = values[read];
                    ++write;
                }
            }
            while (values.Count() > write)
            {
                values.RemoveAt(static_cast<Int32>(values.Count() - 1));
            }
        }

        /// <summary>向构建器追加两位零填充的十进制数（0..99，越界时钳位）。</summary>
        /// <param name="builder">目标构建器。</param>
        /// <param name="value">数值。</param>
        inline void IcalAppendPadded2(StringBuilder& builder, Int64 value)
        {
            const Int64 clamped = (value < 0) ? 0 : ((value > 99) ? 99 : value);
            builder.Append(static_cast<char>('0' + clamped / 10));
            builder.Append(static_cast<char>('0' + clamped % 10));
        }

        /// <summary>
        /// 解析 RFC 5545 的 DATE / DATE-TIME 字面量：<c>yyyymmdd</c>、
        /// <c>yyyymmddThhmmss</c>、<c>yyyymmddThhmmssZ</c>。不接受小数秒与 ±hhmm 偏移
        /// （本模块不做时区换算）。
        /// </summary>
        /// <param name="text">待解析文本（已裁剪空白）。</param>
        /// <param name="value">输出时间点；带 Z 时 Kind 置为 Utc，否则 Unspecified。</param>
        /// <param name="dateOnly">输出：原文是否只有日期部分。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] inline bool IcalParseDateTimeValue(StringView text, Time::DateTime& value,
                                                          bool& dateOnly) noexcept
        {
            dateOnly = false;
            if (text.Length() != 8 && text.Length() != 15 && text.Length() != 16)
            {
                return false;
            }
            for (SizeType index = 0; index < 8; ++index)
            {
                if (text[index] < '0' || text[index] > '9')
                {
                    return false;
                }
            }
            const Int64 year = static_cast<Int64>(text[0] - '0') * 1000 +
                               static_cast<Int64>(text[1] - '0') * 100 +
                               static_cast<Int64>(text[2] - '0') * 10 +
                               static_cast<Int64>(text[3] - '0');
            const UInt32 month = static_cast<UInt32>((text[4] - '0') * 10 + (text[5] - '0'));
            const UInt32 day = static_cast<UInt32>((text[6] - '0') * 10 + (text[7] - '0'));
            if (month < 1 || month > 12 || day < 1)
            {
                return false;
            }
            if (day > Time::Implementation::DaysInMonth(year, month))
            {
                return false;
            }

            if (text.Length() == 8)
            {
                value = Time::DateTime::FromComponents(year, month, day, 0, 0, 0);
                dateOnly = true;
                return true;
            }

            if (IcalToUpper(text[8]) != 'T')
            {
                return false;
            }
            for (SizeType index = 9; index < 15; ++index)
            {
                if (text[index] < '0' || text[index] > '9')
                {
                    return false;
                }
            }
            const UInt32 hour = static_cast<UInt32>((text[9] - '0') * 10 + (text[10] - '0'));
            const UInt32 minute = static_cast<UInt32>((text[11] - '0') * 10 + (text[12] - '0'));
            const UInt32 second = static_cast<UInt32>((text[13] - '0') * 10 + (text[14] - '0'));
            if (hour > 23 || minute > 59 || second > 59)
            {
                return false;
            }
            bool utc = false;
            if (text.Length() == 16)
            {
                if (IcalToUpper(text[15]) != 'Z')
                {
                    return false;
                }
                utc = true;
            }
            const Time::DateTime naive =
                Time::DateTime::FromComponents(year, month, day, hour, minute, second);
            value = utc ? Time::DateTime::FromTicks(naive.Ticks(), Time::DateTimeKind::Utc) : naive;
            return true;
        }

        /// <summary>把时间点写成 RFC 5545 的 DATE / DATE-TIME 字面量。</summary>
        /// <param name="value">时间点。</param>
        /// <param name="dateOnly">只写日期部分。</param>
        /// <param name="utc">追加 Z 后缀（仅 DATE-TIME 有意义）。</param>
        /// <returns>8 或 15/16 个字符的文本。</returns>
        [[nodiscard]] inline String IcalFormatDateTimeValue(const Time::DateTime& value, bool dateOnly,
                                                             bool utc)
        {
            StringBuilder builder;
            const Int64 year = value.Year();
            IcalAppendPadded2(builder, static_cast<Int64>(year / 100));
            IcalAppendPadded2(builder, static_cast<Int64>(year % 100));
            IcalAppendPadded2(builder, static_cast<Int64>(value.Month()));
            IcalAppendPadded2(builder, static_cast<Int64>(value.Day()));
            if (!dateOnly)
            {
                builder.Append('T');
                IcalAppendPadded2(builder, static_cast<Int64>(value.Hour()));
                IcalAppendPadded2(builder, static_cast<Int64>(value.Minute()));
                IcalAppendPadded2(builder, static_cast<Int64>(value.Second()));
                if (utc)
                {
                    builder.Append('Z');
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>
        /// 解析 RFC 5545 的 dur-value（DURATION 的属性值）：<c>P[n]W</c>、
        /// <c>P[n]D[T[n]H[n]M[n]S]</c>、<c>PT[n]H[n]M[n]S</c>，允许前导 + / -。
        /// 不接受小数秒（dur-value 没有小数），也不接受字段乱序或重复。
        /// </summary>
        /// <param name="text">待解析文本（已裁剪空白）。</param>
        /// <param name="value">输出时长（负号体现在 tick 符号上）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] inline bool IcalParseDurationValue(StringView text, Time::TimeSpan& value) noexcept
        {
            if (text.IsEmpty())
            {
                return false;
            }
            SizeType cursor = 0;
            Int64 sign = 1;
            if (text[0] == '+' || text[0] == '-')
            {
                sign = (text[0] == '-') ? -1 : 1;
                cursor = 1;
            }
            if (cursor >= text.Length() || IcalToUpper(text[cursor]) != 'P')
            {
                return false;
            }
            ++cursor;
            if (cursor >= text.Length())
            {
                return false;
            }

            // 字段等级：1 = W/D（日期部分），3 = H，4 = M，5 = S；只允许严格递增。
            Int32 lastRank = 0;
            bool sawField = false;
            bool inTime = false;
            Int64 totalTicks = 0;

            const SizeType textLength = text.Length();
            while (cursor < textLength)
            {
                if (IcalToUpper(text[cursor]) == 'T')
                {
                    if (inTime)
                    {
                        return false;
                    }
                    inTime = true;
                    lastRank = 2;
                    ++cursor;
                    if (cursor >= text.Length())
                    {
                        return false;   // 拒绝 "P1DT"
                    }
                    continue;
                }

                SizeType digits = 0;
                Int64 amount = 0;
                while (cursor < text.Length() && text[cursor] >= '0' && text[cursor] <= '9')
                {
                    if (amount > (std::numeric_limits<Int64>::max() / 1000))
                    {
                        return false;   // 溢出
                    }
                    amount = amount * 10 + static_cast<Int64>(text[cursor] - '0');
                    ++cursor;
                    ++digits;
                }
                if (digits == 0 || cursor >= text.Length())
                {
                    return false;
                }

                Int32 rank = 0;
                Int64 scale = 0;
                switch (IcalToUpper(text[cursor]))
                {
                case 'W':
                    rank = 1;
                    scale = Time::TimeSpan::TicksPerDay * 7;
                    break;
                case 'D':
                    rank = 1;
                    scale = Time::TimeSpan::TicksPerDay;
                    break;
                case 'H':
                    rank = 3;
                    scale = Time::TimeSpan::TicksPerHour;
                    break;
                case 'M':
                    // 'M' 在 T 之前表示"月"，dur-value 没有月份字段。
                    if (!inTime)
                    {
                        return false;
                    }
                    rank = 4;
                    scale = Time::TimeSpan::TicksPerMinute;
                    break;
                case 'S':
                    rank = 5;
                    scale = Time::TimeSpan::TicksPerSecond;
                    break;
                default:
                    return false;
                }
                if (rank <= lastRank)
                {
                    return false;
                }
                if (amount > (std::numeric_limits<Int64>::max() / scale))
                {
                    return false;
                }
                lastRank = rank;
                sawField = true;
                totalTicks += amount * scale;
                ++cursor;
            }

            if (!sawField)
            {
                return false;
            }
            value = Time::TimeSpan(sign * totalTicks);
            return true;
        }

        /// <summary>把时长写成 RFC 5545 的 dur-value（秒以下 tick 被丢弃，格式不含小数秒）。</summary>
        /// <param name="value">时长。</param>
        /// <returns>形如 <c>P1DT2H30M</c> 的文本；零时长为 <c>PT0S</c>。</returns>
        [[nodiscard]] inline String IcalFormatDurationValue(Time::TimeSpan value)
        {
            Int64 ticks = value.Ticks();
            const bool negative = ticks < 0;
            if (negative)
            {
                ticks = -ticks;
            }
            const Int64 totalSeconds = ticks / Time::TimeSpan::TicksPerSecond;
            const Int64 days = totalSeconds / 86400;
            const Int64 hours = (totalSeconds % 86400) / 3600;
            const Int64 minutes = (totalSeconds % 3600) / 60;
            const Int64 seconds = totalSeconds % 60;

            StringBuilder builder;
            if (negative)
            {
                builder.Append('-');
            }
            builder.Append('P');
            if (days != 0)
            {
                builder.Append(days);
                builder.Append('D');
            }
            if (hours != 0 || minutes != 0 || seconds != 0)
            {
                builder.Append('T');
                if (hours != 0)
                {
                    builder.Append(hours);
                    builder.Append('H');
                }
                if (minutes != 0)
                {
                    builder.Append(minutes);
                    builder.Append('M');
                }
                if (seconds != 0)
                {
                    builder.Append(seconds);
                    builder.Append('S');
                }
            }
            if (days == 0 && hours == 0 && minutes == 0 && seconds == 0)
            {
                builder.Append('T');
                builder.Append(static_cast<Int64>(0));
                builder.Append('S');
            }
            return builder.ToStringMove();
        }

        /// <summary>
        /// 反解 RFC 5545 TEXT 值的转义：<c>\n</c> <c>\N</c> <c>\,</c> <c>\;</c> <c>\\</c>。
        /// 未识别的转义序列按原文保留（对损坏输入保持宽容，不丢字节）。
        /// </summary>
        /// <param name="text">原样文本。</param>
        /// <returns>反转义后的文本。</returns>
        [[nodiscard]] inline String IcalUnescapeText(StringView text)
        {
            if (text.IndexOf('\\') == StringView::NPos)
            {
                return String(text);
            }
            StringBuilder builder;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char character = text[index];
                if (character != '\\' || index + 1 >= text.Length())
                {
                    builder.Append(character);
                    continue;
                }
                const char escaped = text[index + 1];
                switch (escaped)
                {
                case 'n':
                case 'N':
                    builder.Append('\n');
                    break;
                case ',':
                    builder.Append(',');
                    break;
                case ';':
                    builder.Append(';');
                    break;
                case '\\':
                    builder.Append('\\');
                    break;
                default:
                    builder.Append(character);
                    builder.Append(escaped);
                    break;
                }
                ++index;
            }
            return builder.ToStringMove();
        }

        /// <summary>把文本按 RFC 5545 TEXT 规则转义。</summary>
        /// <param name="text">原始文本。</param>
        /// <returns>转义后的文本（CR 被丢弃，换行写成 <c>\n</c>）。</returns>
        [[nodiscard]] inline String IcalEscapeText(StringView text)
        {
            StringBuilder builder;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char character = text[index];
                switch (character)
                {
                case '\\':
                    builder.Append("\\\\");
                    break;
                case ';':
                    builder.Append("\\;");
                    break;
                case ',':
                    builder.Append("\\,");
                    break;
                case '\n':
                    builder.Append("\\n");
                    break;
                case '\r':
                    break;
                default:
                    builder.Append(character);
                    break;
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>一条展开后的逻辑行（折行已拼接）及其在原文里的起始行号。</summary>
        struct IcalLogicalLine final
        {
            /// <summary>拼接后的整行内容（不含行尾）。</summary>
            String Text;
            /// <summary>该逻辑行首个物理行的行号（1 起），用于报错定位。</summary>
            Int32 LineNumber = 1;
        };

        /// <summary>
        /// 把 .ics 文本切成逻辑行：识别并拼接 RFC 5545 折行（以空格或 TAB 开头的物理行
        /// 续到上一行），跳过空物理行，容忍 UTF-8 BOM 与只有 LF 的行尾。行号按物理行计。
        /// </summary>
        /// <param name="text">完整文件内容。</param>
        /// <param name="lines">输出逻辑行列表；进入时先被清空。</param>
        inline void IcalUnfoldLines(const String& text, Collections::List<IcalLogicalLine>& lines)
        {
            lines.Clear();
            lines.Reserve(text.Length());
            SizeType position = 0;
            const SizeType length = text.Length();
            if (length >= 3 && static_cast<UInt8>(text[0]) == 0xEFu &&
                static_cast<UInt8>(text[1]) == 0xBBu && static_cast<UInt8>(text[2]) == 0xBFu)
            {
                position = 3;
            }

            Int32 lineNumber = 1;
            while (position < length)
            {
                SizeType end = position;
                while (end < length && text[end] != '\n' && text[end] != '\r')
                {
                    ++end;
                }
                SizeType nextStart = end;
                if (nextStart < length && text[nextStart] == '\r')
                {
                    ++nextStart;
                }
                if (nextStart < length && text[nextStart] == '\n')
                {
                    ++nextStart;
                }

                const StringView physical = text.SubView(position, end - position);
                if (!physical.IsEmpty() && (physical[0] == ' ' || physical[0] == '\t'))
                {
                    if (!lines.IsEmpty())
                    {
                        lines[lines.Count() - 1].Text.Append(physical.SubView(1));
                    }
                }
                else if (!physical.IsEmpty())
                {
                    IcalLogicalLine line;
                    line.Text = String(physical);
                    line.LineNumber = lineNumber;
                    lines.Add(std::move(line));
                }
                ++lineNumber;
                position = nextStart;
            }
        }

        /// <summary>UTF-8 首字节对应的码点字节数（1..4）；非法首字节按 1 处理。</summary>
        /// <param name="lead">首字节。</param>
        /// <returns>1..4。</returns>
        [[nodiscard]] inline SizeType IcalUtf8Length(UInt8 lead) noexcept
        {
            if (lead < 0x80u)
            {
                return 1;
            }
            if ((lead & 0xE0u) == 0xC0u)
            {
                return 2;
            }
            if ((lead & 0xF0u) == 0xE0u)
            {
                return 3;
            }
            if ((lead & 0xF8u) == 0xF0u)
            {
                return 4;
            }
            return 1;
        }

        /// <summary>
        /// 追加一行并做 RFC 5545 折行：物理行不超过 75 个八位组（不含 CRLF），续行以单个
        /// 空格开头，绝不在多字节 UTF-8 序列中间断开。
        /// </summary>
        /// <param name="builder">目标构建器。</param>
        /// <param name="line">逻辑行内容（不含行尾）。</param>
        inline void IcalAppendFoldedLine(StringBuilder& builder, StringView line)
        {
            constexpr SizeType MaxOctets = 75;
            SizeType index = 0;
            SizeType budget = MaxOctets;
            const SizeType lineLength = line.Length();
            while (index < lineLength)
            {
                const SizeType sequence = IcalUtf8Length(static_cast<UInt8>(line[index]));
                const SizeType available = line.Length() - index;
                const SizeType take = (sequence < available) ? sequence : available;
                if (take > budget)
                {
                    builder.Append("\r\n ");
                    budget = MaxOctets - 1;
                    continue;
                }
                builder.Append(line.SubView(index, take));
                index += take;
                budget -= take;
            }
            builder.Append("\r\n");
        }

        /// <summary>
        /// 把一行拆成"属性名 / 参数串 / 属性值"。分隔冒号取第一个不在双引号内的冒号；
        /// 参数串是属性名之后、冒号之前的那一段（可能为空）。
        /// </summary>
        /// <param name="line">逻辑行。</param>
        /// <param name="name">输出属性名视图。</param>
        /// <param name="parameters">输出参数串视图（不含分号）。</param>
        /// <param name="value">输出属性值视图。</param>
        /// <returns>存在未加引号的冒号且属性名非空时为 true。</returns>
        [[nodiscard]] inline bool IcalSplitProperty(StringView line, StringView& name,
                                                     StringView& parameters, StringView& value) noexcept
        {
            bool quoted = false;
            bool sawSemicolon = false;
            SizeType semicolon = 0;
            const SizeType lineLength = line.Length();
            for (SizeType index = 0; index < lineLength; ++index)
            {
                const char character = line[index];
                if (character == '"')
                {
                    quoted = !quoted;
                    continue;
                }
                if (quoted)
                {
                    continue;
                }
                if (character == ';')
                {
                    if (!sawSemicolon)
                    {
                        sawSemicolon = true;
                        semicolon = index;
                    }
                    continue;
                }
                if (character != ':')
                {
                    continue;
                }
                if (sawSemicolon)
                {
                    name = line.SubView(0, semicolon);
                    parameters = line.SubView(semicolon + 1, index - semicolon - 1);
                }
                else
                {
                    name = line.SubView(0, index);
                    parameters = StringView();
                }
                value = line.SubView(index + 1);
                return !name.IsEmpty();
            }
            return false;
        }

        /// <summary>
        /// 在参数串里按名字查找参数值（忽略大小写、跳过引号内的分隔符），多值参数取第一项。
        /// </summary>
        /// <param name="parameters">参数串（形如 <c>A=1;B=2</c>）。</param>
        /// <param name="name">要查找的参数名（大写）。</param>
        /// <param name="value">输出参数值视图。</param>
        /// <returns>找到时为 true。</returns>
        [[nodiscard]] inline bool IcalFindParameter(StringView parameters, const char* name,
                                                     StringView& value) noexcept
        {
            if (parameters.IsEmpty())
            {
                return false;
            }
            bool quoted = false;
            SizeType segmentStart = 0;
            for (SizeType index = 0; index <= parameters.Length(); ++index)
            {
                const bool atEnd = index == parameters.Length();
                const char character = atEnd ? ';' : parameters[index];
                if (!atEnd && character == '"')
                {
                    quoted = !quoted;
                    continue;
                }
                if (quoted || character != ';')
                {
                    continue;
                }

                const StringView segment = parameters.SubView(segmentStart, index - segmentStart);
                segmentStart = index + 1;
                const SizeType equals = segment.IndexOf('=');
                if (equals == StringView::NPos)
                {
                    continue;
                }
                if (!IcalEqualsIgnoreCase(segment.SubView(0, equals).Trim(), StringView(name)))
                {
                    continue;
                }
                StringView raw = segment.SubView(equals + 1).Trim();
                if (raw.Length() >= 2 && raw[0] == '"' && raw[raw.Length() - 1] == '"')
                {
                    raw = raw.SubView(1, raw.Length() - 2);
                }
                const SizeType comma = raw.IndexOf(',');
                value = (comma == StringView::NPos) ? raw : raw.SubView(0, comma);
                return true;
            }
            return false;
        }

        /// <summary>构造"第 N 行：原因"格式的错误文本。</summary>
        /// <param name="lineNumber">行号（1 起）。</param>
        /// <param name="message">错误描述。</param>
        /// <returns>拼好的错误文本。</returns>
        [[nodiscard]] inline String IcalLineError(Int32 lineNumber, StringView message)
        {
            StringBuilder builder;
            builder.Append("第 ");
            builder.Append(lineNumber);
            builder.Append(" 行：");
            builder.Append(message);
            return builder.ToStringMove();
        }
    }  // namespace Implementation

    namespace Implementation
    {
        /// <summary>频率名（大写，用于序列化与错误信息）。</summary>
        /// <param name="frequency">频率。</param>
        /// <returns>静态存储的名称；越界值回退为 DAILY。</returns>
        [[nodiscard]] inline const char* IcalFrequencyName(RecurrenceFrequency frequency) noexcept
        {
            static constexpr const char* names[7] = {
                "SECONDLY", "MINUTELY", "HOURLY", "DAILY", "WEEKLY", "MONTHLY", "YEARLY"};
            const Int32 index = static_cast<Int32>(frequency);
            return (index >= 0 && index < 7) ? names[index] : "DAILY";
        }
    }  // namespace Implementation

    /// <summary>BYDAY 的一项：星期几，外加可选的第 n 个（<c>-1FR</c> = 当月最后一个星期五）。</summary>
    struct RecurrenceWeekday final
    {
        /// <summary>序号：0 表示无前缀，正数表示第 n 个，负数表示倒数第 n 个。</summary>
        Int32 Ordinal = 0;
        /// <summary>星期几。</summary>
        Time::DayOfWeek Day = Time::DayOfWeek::Monday;
    };

    /// <summary>
    /// RRULE 解析与展开的行为选项。默认值与 RFC 的推荐值一致，只在需要收紧/放宽迭代预算
    /// 时才需要改。
    /// </summary>
    struct RecurrenceOptions final
    {
        /// <summary>未给出 WKST 时使用的周首日；RFC 5545 的推荐值是 MO。</summary>
        Time::DayOfWeek DefaultWeekStart = Time::DayOfWeek::Monday;
        /// <summary>日期级枚举允许访问的最大天数，超过即判定"规则无解或过于稀疏"。</summary>
        Int32 MaxDayVisits = 200000;
        /// <summary>HOURLY/MINUTELY/SECONDLY 允许的最大步进次数，超过即判定"规则无解"。</summary>
        Int32 MaxInstantSteps = 500000;
        /// <summary>允许推进的最大期间数（日/周/月/年），兜住"整段早于窗口"的空转。</summary>
        Int32 MaxPeriods = 4000000;
    };

    /// <summary>
    /// 一条 RRULE 属性值的解析结果（纯数据）。解析入口是 <c>RRule::TryParse</c>，
    /// 展开引擎是 <c>RecurrenceRule</c>。
    /// </summary>
    struct RRule final
    {
        /// <summary>FREQ；<c>HasFrequency</c> 为假时该值没有意义。</summary>
        RecurrenceFrequency Frequency = RecurrenceFrequency::Daily;
        /// <summary>是否给出了 FREQ（RFC 要求必须有；缺 FREQ 的文本不可能解析成功）。</summary>
        bool HasFrequency = false;
        /// <summary>INTERVAL，默认 1（每个周期都命中）。</summary>
        Int32 Interval = 1;
        /// <summary>COUNT（实例总数，从 DTSTART 起算且含 DTSTART）；0 表示未给出。</summary>
        Int32 Count = 0;
        /// <summary>UNTIL 的边界值（日期形式时是该日 00:00:00）。</summary>
        Time::DateTime Until{};
        /// <summary>是否给出了 UNTIL。</summary>
        bool HasUntil = false;
        /// <summary>UNTIL 是否为纯日期形式（影响回写，不影响比较：边界始终闭区间）。</summary>
        bool UntilIsDateOnly = false;
        /// <summary>WKST 的取值；<c>HasWeekStart</c> 为假时用 RecurrenceOptions 的默认值。</summary>
        Time::DayOfWeek WeekStart = Time::DayOfWeek::Monday;
        /// <summary>是否显式给出了 WKST（影响 ToString 的回写）。</summary>
        bool HasWeekStart = false;
        /// <summary>BYMONTH：1..12 的升序去重列表。</summary>
        Collections::List<Int32> ByMonth;
        /// <summary>BYWEEKNO：±1..53 的升序去重列表（负数自年末倒数）。</summary>
        Collections::List<Int32> ByWeekNo;
        /// <summary>BYYEARDAY：±1..366 的升序去重列表（负数自年末倒数）。</summary>
        Collections::List<Int32> ByYearDay;
        /// <summary>BYMONTHDAY：±1..31 的升序去重列表（负数自月末倒数）。</summary>
        Collections::List<Int32> ByMonthDay;
        /// <summary>BYDAY：保序去重的星期列表，可带 ±n 序号。</summary>
        Collections::List<RecurrenceWeekday> ByDay;
        /// <summary>BYHOUR：0..23 的升序去重列表。</summary>
        Collections::List<Int32> ByHour;
        /// <summary>BYMINUTE：0..59 的升序去重列表。</summary>
        Collections::List<Int32> ByMinute;
        /// <summary>BYSECOND：0..59 的升序去重列表（闰秒 60 被拒绝）。</summary>
        Collections::List<Int32> BySecond;
        /// <summary>BYSETPOS：±1..366 的升序去重列表。</summary>
        Collections::List<Int32> BySetPos;

        /// <summary>用默认选项解析 RRULE 属性值。</summary>
        /// <param name="text">属性值，允许带 <c>RRULE:</c> 前缀与首尾空白。</param>
        /// <param name="out">解析结果；失败时保持原值。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParse(StringView text, RRule& out, String& error)
        {
            return TryParse(text, RecurrenceOptions(), out, error);
        }

        /// <summary>
        /// 按 RFC 5545 §3.3.10 解析 RRULE 属性值。部件名与取值都忽略大小写；未知部件、
        /// 与 FREQ 冲突的组合、越界取值、范围写法一律报错而不忽略。
        /// </summary>
        /// <param name="text">属性值，允许带 <c>RRULE:</c> 前缀与首尾空白。</param>
        /// <param name="options">行为选项（此处只用默认周首日）。</param>
        /// <param name="out">解析结果；失败时保持原值。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParse(StringView text, const RecurrenceOptions& options, RRule& out,
                                          String& error)
        {
            error.Clear();
            StringView body = text.Trim();
            if (Implementation::IcalStartsWithIgnoreCase(body, "RRULE:"))
            {
                body = body.SubView(6).Trim();
            }
            if (body.IsEmpty())
            {
                error = String("RRULE 属性值为空");
                return false;
            }

            RRule parsed;
            parsed.WeekStart = options.DefaultWeekStart;
            bool sawInterval = false;
            bool sawCount = false;
            bool sawUntil = false;
            bool sawWeekStart = false;

            SizeType cursor = 0;
            for (;;)
            {
                SizeType partEnd = cursor;
                while (partEnd < body.Length() && body[partEnd] != ';')
                {
                    ++partEnd;
                }
                const StringView part = body.SubView(cursor, partEnd - cursor).Trim();
                const bool lastPart = partEnd >= body.Length();
                cursor = partEnd + 1;

                if (part.IsEmpty())
                {
                    error = String("RRULE 里存在空部件（多余的分号？）");
                    return false;
                }
                const SizeType equals = part.IndexOf('=');
                if (equals == StringView::NPos)
                {
                    error = Implementation::IcalConcat(StringView("RRULE 部件缺少 '='："), part);
                    return false;
                }
                const StringView name = part.SubView(0, equals).Trim();
                const StringView value = part.SubView(equals + 1).Trim();
                if (value.IsEmpty())
                {
                    error = Implementation::IcalConcat(StringView("RRULE 部件取值为空："), name);
                    return false;
                }

                if (Implementation::IcalEqualsIgnoreCase(name, StringView("FREQ")))
                {
                    if (parsed.HasFrequency)
                    {
                        error = String("RRULE 里 FREQ 重复出现");
                        return false;
                    }
                    static constexpr const char* names[7] = {
                        "SECONDLY", "MINUTELY", "HOURLY", "DAILY", "WEEKLY", "MONTHLY", "YEARLY"};
                    bool known = false;
                    for (Int32 index = 0; index < 7; ++index)
                    {
                        if (Implementation::IcalEqualsIgnoreCase(value, StringView(names[index])))
                        {
                            parsed.Frequency = static_cast<RecurrenceFrequency>(index);
                            known = true;
                            break;
                        }
                    }
                    if (!known)
                    {
                        error = Implementation::IcalConcat(StringView("FREQ 取值非法（只允许 SECONDLY/MINUTELY/HOURLY/"
                                                      "DAILY/WEEKLY/MONTHLY/YEARLY）："),
                                           value);
                        return false;
                    }
                    parsed.HasFrequency = true;
                }
                else if (Implementation::IcalEqualsIgnoreCase(name, StringView("INTERVAL")))
                {
                    if (sawInterval)
                    {
                        error = String("RRULE 里 INTERVAL 重复出现");
                        return false;
                    }
                    sawInterval = true;
                    if (!Implementation::IcalParseInteger(value, 1, 1000000, parsed.Interval))
                    {
                        error = Implementation::IcalConcat(StringView("INTERVAL 必须是 1..1000000 的整数："), value);
                        return false;
                    }
                }
                else if (Implementation::IcalEqualsIgnoreCase(name, StringView("COUNT")))
                {
                    if (sawCount)
                    {
                        error = String("RRULE 里 COUNT 重复出现");
                        return false;
                    }
                    sawCount = true;
                    if (!Implementation::IcalParseInteger(value, 1, 1000000, parsed.Count))
                    {
                        error = Implementation::IcalConcat(StringView("COUNT 必须是 1..1000000 的整数："), value);
                        return false;
                    }
                }
                else if (Implementation::IcalEqualsIgnoreCase(name, StringView("UNTIL")))
                {
                    if (sawUntil)
                    {
                        error = String("RRULE 里 UNTIL 重复出现");
                        return false;
                    }
                    sawUntil = true;
                    bool dateOnly = false;
                    if (!Implementation::IcalParseDateTimeValue(value, parsed.Until, dateOnly))
                    {
                        error = Implementation::IcalConcat(StringView("UNTIL 时间值非法（只接受 yyyymmdd / "
                                                      "yyyymmddThhmmss[Z]，不接受小数秒与 ±hhmm 偏移）："),
                                           value);
                        return false;
                    }
                    parsed.HasUntil = true;
                    parsed.UntilIsDateOnly = dateOnly;
                }
                else if (Implementation::IcalEqualsIgnoreCase(name, StringView("WKST")))
                {
                    if (sawWeekStart)
                    {
                        error = String("RRULE 里 WKST 重复出现");
                        return false;
                    }
                    sawWeekStart = true;
                    if (!Implementation::IcalParseWeekdayName(value, parsed.WeekStart))
                    {
                        error = Implementation::IcalConcat(StringView("WKST 不是两字母星期名（SU/MO/TU/WE/TH/FR/SA）："),
                                           value);
                        return false;
                    }
                    parsed.HasWeekStart = true;
                }
                else if (Implementation::IcalEqualsIgnoreCase(name, StringView("BYMONTH")))
                {
                    if (!ParseIntegerList(value, 1, 12, parsed.ByMonth, true,
                                          StringView("BYMONTH 取值非法（允许 1..12）"), error))
                    {
                        return false;
                    }
                }
                else if (Implementation::IcalEqualsIgnoreCase(name, StringView("BYWEEKNO")))
                {
                    if (!ParseIntegerList(value, -53, 53, parsed.ByWeekNo, false,
                                          StringView("BYWEEKNO 取值非法（允许 ±1..53，0 不允许）"), error))
                    {
                        return false;
                    }
                }
                else if (Implementation::IcalEqualsIgnoreCase(name, StringView("BYYEARDAY")))
                {
                    if (!ParseIntegerList(value, -366, 366, parsed.ByYearDay, false,
                                          StringView("BYYEARDAY 取值非法（允许 ±1..366，0 不允许）"), error))
                    {
                        return false;
                    }
                }
                else if (Implementation::IcalEqualsIgnoreCase(name, StringView("BYMONTHDAY")))
                {
                    if (!ParseIntegerList(value, -31, 31, parsed.ByMonthDay, false,
                                          StringView("BYMONTHDAY 取值非法（允许 ±1..31，0 不允许）"), error))
                    {
                        return false;
                    }
                }
                else if (Implementation::IcalEqualsIgnoreCase(name, StringView("BYDAY")))
                {
                    if (!ParseWeekdayList(value, parsed.ByDay, error))
                    {
                        return false;
                    }
                }
                else if (Implementation::IcalEqualsIgnoreCase(name, StringView("BYHOUR")))
                {
                    if (!ParseIntegerList(value, 0, 23, parsed.ByHour, true,
                                          StringView("BYHOUR 取值非法（允许 0..23）"), error))
                    {
                        return false;
                    }
                }
                else if (Implementation::IcalEqualsIgnoreCase(name, StringView("BYMINUTE")))
                {
                    if (!ParseIntegerList(value, 0, 59, parsed.ByMinute, true,
                                          StringView("BYMINUTE 取值非法（允许 0..59）"), error))
                    {
                        return false;
                    }
                }
                else if (Implementation::IcalEqualsIgnoreCase(name, StringView("BYSECOND")))
                {
                    if (!ParseIntegerList(value, 0, 59, parsed.BySecond, true,
                                          StringView("BYSECOND 取值非法（允许 0..59；闰秒 60 无法用 "
                                                     "DateTime 表达，本模块不支持）"),
                                          error))
                    {
                        return false;
                    }
                }
                else if (Implementation::IcalEqualsIgnoreCase(name, StringView("BYSETPOS")))
                {
                    if (!ParseIntegerList(value, -366, 366, parsed.BySetPos, false,
                                          StringView("BYSETPOS 取值非法（允许 ±1..366，0 不允许）"), error))
                    {
                        return false;
                    }
                }
                else
                {
                    error = Implementation::IcalConcat(StringView("不支持的 RRULE 部件（RFC 5545 未定义，本模块不会"
                                                  "静默忽略）："),
                                       name);
                    return false;
                }

                if (lastPart)
                {
                    break;
                }
            }

            if (!parsed.HasFrequency)
            {
                error = String("RRULE 缺少必需的 FREQ 部件");
                return false;
            }
            if (parsed.Count > 0 && parsed.HasUntil)
            {
                error = String("RRULE 不能同时给出 COUNT 与 UNTIL（RFC 5545 二者互斥）");
                return false;
            }
            if (!ValidateCombination(parsed, error))
            {
                return false;
            }

            out = std::move(parsed);
            return true;
        }

        /// <summary>列表里是否存在带序号的 BYDAY 项（<c>2TU</c>、<c>-1FR</c> 之类）。</summary>
        /// <returns>存在时为 true。</returns>
        [[nodiscard]] bool HasOrdinalByDay() const noexcept
        {
            const SizeType ByDayCount = ByDay.Count();
            for (SizeType index = 0; index < ByDayCount; ++index)
            {
                if (ByDay[index].Ordinal != 0)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>列表里是否存在不带序号的 BYDAY 项（<c>MO</c>、<c>FR</c> 之类）。</summary>
        /// <returns>存在时为 true。</returns>
        [[nodiscard]] bool HasPlainByDay() const noexcept
        {
            const SizeType ByDayCount = ByDay.Count();
            for (SizeType index = 0; index < ByDayCount; ++index)
            {
                if (ByDay[index].Ordinal == 0)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>是否给出了任何一个 BY* 部件（BYSETPOS 除外）。</summary>
        /// <returns>至少存在一个过滤/展开部件时为 true。</returns>
        [[nodiscard]] bool HasByPart() const noexcept
        {
            return !ByMonth.IsEmpty() || !ByWeekNo.IsEmpty() || !ByYearDay.IsEmpty() ||
                   !ByMonthDay.IsEmpty() || !ByDay.IsEmpty() || !ByHour.IsEmpty() ||
                   !ByMinute.IsEmpty() || !BySecond.IsEmpty();
        }

        /// <summary>把解析结果按 RFC 5545 的规范顺序重写成 RRULE 属性值。</summary>
        /// <returns>形如 <c>FREQ=MONTHLY;INTERVAL=2;BYDAY=-1FR</c> 的文本。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append("FREQ=");
            builder.Append(Implementation::IcalFrequencyName(Frequency));
            if (Interval != 1)
            {
                builder.Append(";INTERVAL=");
                builder.Append(Interval);
            }
            if (Count > 0)
            {
                builder.Append(";COUNT=");
                builder.Append(Count);
            }
            if (HasUntil)
            {
                builder.Append(";UNTIL=");
                builder.Append(Implementation::IcalFormatDateTimeValue(Until, UntilIsDateOnly, false));
            }
            if (HasWeekStart)
            {
                builder.Append(";WKST=");
                builder.Append(Implementation::IcalWeekdayName(WeekStart));
            }
            AppendIntegerList(builder, "BYMONTH", ByMonth);
            AppendIntegerList(builder, "BYWEEKNO", ByWeekNo);
            AppendIntegerList(builder, "BYYEARDAY", ByYearDay);
            AppendIntegerList(builder, "BYMONTHDAY", ByMonthDay);
            if (!ByDay.IsEmpty())
            {
                builder.Append(";BYDAY=");
                const SizeType ByDayCount = ByDay.Count();
                for (SizeType index = 0; index < ByDayCount; ++index)
                {
                    if (index != 0)
                    {
                        builder.Append(',');
                    }
                    if (ByDay[index].Ordinal != 0)
                    {
                        builder.Append(ByDay[index].Ordinal);
                    }
                    builder.Append(Implementation::IcalWeekdayName(ByDay[index].Day));
                }
            }
            AppendIntegerList(builder, "BYHOUR", ByHour);
            AppendIntegerList(builder, "BYMINUTE", ByMinute);
            AppendIntegerList(builder, "BYSECOND", BySecond);
            AppendIntegerList(builder, "BYSETPOS", BySetPos);
            return builder.ToStringMove();
        }

    private:
        /// <summary>把整数列表追加成 <c>;NAME=a,b,c</c>（空列表不追加任何内容）。</summary>
        /// <param name="builder">目标构建器。</param>
        /// <param name="name">部件名（大写）。</param>
        /// <param name="values">取值列表。</param>
        static void AppendIntegerList(StringBuilder& builder, const char* name,
                                      const Collections::List<Int32>& values)
        {
            if (values.IsEmpty())
            {
                return;
            }
            builder.Append(';');
            builder.Append(name);
            builder.Append('=');
            for (SizeType index = 0; index < values.Count(); ++index)
            {
                if (index != 0)
                {
                    builder.Append(',');
                }
                builder.Append(values[index]);
            }
        }

        /// <summary>
        /// 解析逗号分隔的整数列表：拒绝空元素与范围写法（RFC 的 BY* 只允许逗号列表），
        /// <paramref name="allowZero"/> 为假时拒绝 0。
        /// </summary>
        /// <param name="value">部件取值。</param>
        /// <param name="minimum">允许的最小值。</param>
        /// <param name="maximum">允许的最大值。</param>
        /// <param name="target">输出列表（排序去重后替换原值）。</param>
        /// <param name="allowZero">是否允许取 0。</param>
        /// <param name="message">越界/非法元素时的错误前缀。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>成功时为 true。</returns>
        static bool ParseIntegerList(StringView value, Int32 minimum, Int32 maximum,
                                     Collections::List<Int32>& target, bool allowZero,
                                     StringView message, String& error)
        {
            if (!target.IsEmpty())
            {
                error = String("RRULE 里同一个 BY* 部件重复出现");
                return false;
            }
            Collections::List<Int32> parsed;
            SizeType start = 0;
            for (;;)
            {
                const SizeType comma = value.SubView(start).IndexOf(',');
                const SizeType end = (comma == StringView::NPos) ? value.Length() : start + comma;
                const StringView element = value.SubView(start, end - start).Trim();
                if (element.IsEmpty())
                {
                    error = Implementation::IcalConcat(message, StringView("；且不接受空元素"));
                    return false;
                }
                if (element.Length() > 1 && element.SubView(1).IndexOf('-') != StringView::NPos)
                {
                    error = Implementation::IcalConcat(StringView("BY* 取值不支持范围写法（RFC 5545 只允许逗号列表）："),
                                       element);
                    return false;
                }
                Int32 number = 0;
                if (!Implementation::IcalParseInteger(element, minimum, maximum, number))
                {
                    error = Implementation::IcalConcat(message, StringView("："), element);
                    return false;
                }
                if (!allowZero && number == 0)
                {
                    error = Implementation::IcalConcat(message, StringView("：不允许取 0"));
                    return false;
                }
                parsed.Add(number);
                if (comma == StringView::NPos)
                {
                    break;
                }
                start = end + 1;
            }
            Implementation::IcalNormalizeValues(parsed);
            target = std::move(parsed);
            return true;
        }

        /// <summary>解析 BYDAY 列表：<c>[±n]XX</c>，序号绝对值 1..53，0 不允许。</summary>
        /// <param name="value">部件取值。</param>
        /// <param name="target">输出列表（保序去重）。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>成功时为 true。</returns>
        static bool ParseWeekdayList(StringView value, Collections::List<RecurrenceWeekday>& target,
                                     String& error)
        {
            if (!target.IsEmpty())
            {
                error = String("RRULE 里 BYDAY 重复出现");
                return false;
            }
            Collections::List<RecurrenceWeekday> parsed;
            SizeType start = 0;
            for (;;)
            {
                const SizeType comma = value.SubView(start).IndexOf(',');
                const SizeType end = (comma == StringView::NPos) ? value.Length() : start + comma;
                const StringView element = value.SubView(start, end - start).Trim();
                if (element.Length() < 2)
                {
                    error = Implementation::IcalConcat(StringView("BYDAY 元素非法（应为 [±n]SU/MO/TU/WE/TH/FR/SA）："),
                                       element);
                    return false;
                }
                RecurrenceWeekday entry;
                if (!Implementation::IcalParseWeekdayName(element.SubView(element.Length() - 2),
                                                           entry.Day))
                {
                    error = Implementation::IcalConcat(StringView("BYDAY 的星期名非法（只允许 SU/MO/TU/WE/TH/FR/SA）："),
                                       element);
                    return false;
                }
                if (element.Length() > 2)
                {
                    const StringView ordinalPart = element.SubView(0, element.Length() - 2);
                    if (!Implementation::IcalParseInteger(ordinalPart, -53, 53, entry.Ordinal) ||
                        entry.Ordinal == 0)
                    {
                        error = Implementation::IcalConcat(StringView("BYDAY 的序号非法（只允许 ±1..53，0 不允许）："),
                                           element);
                        return false;
                    }
                }
                bool duplicate = false;
                for (SizeType index = 0; index < parsed.Count(); ++index)
                {
                    if (parsed[index].Ordinal == entry.Ordinal && parsed[index].Day == entry.Day)
                    {
                        duplicate = true;
                        break;
                    }
                }
                if (!duplicate)
                {
                    parsed.Add(entry);
                }
                if (comma == StringView::NPos)
                {
                    break;
                }
                start = end + 1;
            }
            target = std::move(parsed);
            return true;
        }

        /// <summary>
        /// 校验"部件与 FREQ 的组合"是否符合 RFC 的 expand-or-limit 表；N/A 组合、实现未
        /// 覆盖的组合、以及 RFC 与主流实现语义冲突的组合都在这里被拒绝。
        /// </summary>
        /// <param name="rule">已解析的规则。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>组合受支持时为 true。</returns>
        static bool ValidateCombination(const RRule& rule, String& error)
        {
            const RecurrenceFrequency frequency = rule.Frequency;
            const char* name = Implementation::IcalFrequencyName(frequency);

            if (!rule.ByWeekNo.IsEmpty() && frequency != RecurrenceFrequency::Yearly)
            {
                error = Implementation::IcalConcat(StringView("BYWEEKNO 只允许与 FREQ=YEARLY 搭配（RFC 5545 对其他"
                                              "频率标为 N/A），当前 FREQ="),
                                   StringView(name));
                return false;
            }
            if (!rule.ByYearDay.IsEmpty() && (frequency == RecurrenceFrequency::Weekly ||
                                              frequency == RecurrenceFrequency::Monthly))
            {
                error = Implementation::IcalConcat(StringView("BYYEARDAY 不能与 FREQ="), StringView(name),
                                   StringView(" 搭配（RFC 5545 标为 N/A）"));
                return false;
            }
            if (!rule.ByMonthDay.IsEmpty() && frequency == RecurrenceFrequency::Weekly)
            {
                error = String("BYMONTHDAY 不能与 FREQ=WEEKLY 搭配（RFC 5545 标为 N/A）");
                return false;
            }
            if (rule.HasOrdinalByDay() && frequency <= RecurrenceFrequency::Weekly)
            {
                error = Implementation::IcalConcat(StringView("带序号的 BYDAY（如 2TU/-1FR）只能与 FREQ=MONTHLY 或 "
                                              "FREQ=YEARLY 搭配，当前 FREQ="),
                                   StringView(name));
                return false;
            }
            if (rule.HasOrdinalByDay() && rule.HasPlainByDay())
            {
                error = String("BYDAY 里同时出现带序号与不带序号的星期（如 MO,2TU）未实现：RFC 5545 "
                               "把序号项按 Expand、普通项按 Limit 处理，主流实现则把两者取交（结果为"
                               "空），语义互相冲突，本模块拒绝");
                return false;
            }
            if (rule.HasOrdinalByDay() && !rule.ByWeekNo.IsEmpty())
            {
                error = String("BYWEEKNO 与带序号 BYDAY 的组合未实现：RFC 5545 要求在周内展开序号，"
                               "而主流实现按全年展开，两种语义互相冲突，本模块拒绝");
                return false;
            }
            if (!rule.BySetPos.IsEmpty() && frequency <= RecurrenceFrequency::Hourly)
            {
                error = Implementation::IcalConcat(StringView("BYSETPOS 与 FREQ="), StringView(name),
                                   StringView(" 的组合未实现（RFC 允许 Limit，但本模块只在 "
                                              "DAILY/WEEKLY/MONTHLY/YEARLY 上支持 BYSETPOS）"));
                return false;
            }
            return true;
        }
    };

    /// <summary>
    /// 展开引擎：DTSTART + RRULE → 一串时间点。值语义，构造后只读。
    /// </summary>
    /// <remarks>
    /// 展开永远从 DTSTART 起算（COUNT 也从 DTSTART 起算并含 DTSTART 本身）。未给出 COUNT
    /// 时整段早于窗口的期间被直接跳过，因此"窗口在很久以后"不会变慢；给出 COUNT 时不能
    /// 跳（被跳过的实例同样占用 COUNT 配额），此时按步枚举。
    /// </remarks>
    class RecurrenceRule final
    {
    private:
        /// <summary>一次展开过程中的共享状态（不放进对象，保持值语义与只读性）。</summary>
        struct ExpansionContext final
        {
            /// <summary>收集结果的目标列表。</summary>
            Collections::List<Time::DateTime>* Output = nullptr;
            /// <summary>DTSTART 的 tick（COUNT 起点，也是产出下界）。</summary>
            Int64 StartTicks = 0;
            /// <summary>窗口下界 tick（含）。</summary>
            Int64 LowerTicks = 0;
            /// <summary>窗口上界 tick（含）。</summary>
            Int64 UpperTicks = 0;
            /// <summary>UNTIL 的有效上界 tick（含）。</summary>
            Int64 UntilTicks = 0;
            /// <summary>已产生（且不早于 DTSTART）的实例数，用于 COUNT。</summary>
            Int64 Emitted = 0;
            /// <summary>已访问的天数（预算）。</summary>
            Int64 DayVisits = 0;
            /// <summary>已执行的步进循环次数（预算）。</summary>
            Int64 InstantSteps = 0;
            /// <summary>已推进的期间数（预算）。</summary>
            Int64 Periods = 0;
            /// <summary>调用方要求的最多返回条数。</summary>
            SizeType MaxResults = 0;
            /// <summary>是否受 COUNT 约束（受约束时不允许跳过任何期间）。</summary>
            bool LimitedByCount = false;
            /// <summary>是否允许整段跳跃（未给出 COUNT 时为真）。</summary>
            bool CanSkip = false;
            /// <summary>是否已满足终止条件（窗口上界、COUNT、UNTIL 或已够条数）。</summary>
            bool Stop = false;
            /// <summary>是否遇到致命错误（预算耗尽等）。</summary>
            bool Failed = false;
            /// <summary>致命错误的描述。</summary>
            String Error;
        };

        /// <summary>DTSTART（已截断到秒）。</summary>
        Time::DateTime start_;
        /// <summary>解析后的 RRULE。</summary>
        RRule rule_;
        /// <summary>行为选项。</summary>
        RecurrenceOptions options_;
        /// <summary>是否已成功解析。</summary>
        bool valid_ = false;

        /// <summary>生效的周首日索引（星期日 = 0）。</summary>
        /// <returns>0..6。</returns>
        [[nodiscard]] Int32 WeekStartIndex() const noexcept
        {
            const Time::DayOfWeek day = rule_.HasWeekStart ? rule_.WeekStart : options_.DefaultWeekStart;
            return static_cast<Int32>(day);
        }

        /// <summary>
        /// 按 RFC 5545 §3.3.10 的"从 DTSTART 派生"规则补全日期部件：规则里没有给出任何
        /// 日期级 BY*（BYWEEKNO/BYYEARDAY/BYMONTHDAY/BYDAY）时，日/星期取自 DTSTART，
        /// 否则 "FREQ=MONTHLY;COUNT=5" 这种写法会把整月的每一天都展开出来。
        /// 与 dateutil 一致：只有这四个日期级 BY* 全部缺席时才补默认值。
        /// </summary>
        void ApplyImplicitDefaults()
        {
            if (!rule_.ByWeekNo.IsEmpty() || !rule_.ByYearDay.IsEmpty() ||
                !rule_.ByMonthDay.IsEmpty() || !rule_.ByDay.IsEmpty())
            {
                return;
            }
            switch (rule_.Frequency)
            {
            case RecurrenceFrequency::Yearly:
                if (rule_.ByMonth.IsEmpty())
                {
                    rule_.ByMonth.Add(static_cast<Int32>(start_.Month()));
                }
                rule_.ByMonthDay.Add(static_cast<Int32>(start_.Day()));
                break;
            case RecurrenceFrequency::Monthly:
                rule_.ByMonthDay.Add(static_cast<Int32>(start_.Day()));
                break;
            case RecurrenceFrequency::Weekly:
            {
                RecurrenceWeekday entry;
                entry.Ordinal = 0;
                entry.Day = start_.Weekday();
                rule_.ByDay.Add(entry);
                break;
            }
            default:
                break;
            }
        }

        /// <summary>取列表第 <paramref name="index"/> 项，空列表时回退到默认值。</summary>
        /// <param name="values">取值列表。</param>
        /// <param name="index">下标。</param>
        /// <param name="fallback">空列表时的默认值。</param>
        /// <returns>本次要用的取值。</returns>
        [[nodiscard]] static Int32 ValueAt(const Collections::List<Int32>& values, SizeType index,
                                           Int32 fallback) noexcept
        {
            return values.IsEmpty() ? fallback : values[index];
        }

        /// <summary>列表长度；空列表视为 1（只有默认值那一项）。</summary>
        /// <param name="values">取值列表。</param>
        /// <returns>至少为 1。</returns>
        [[nodiscard]] static SizeType CountOr(const Collections::List<Int32>& values) noexcept
        {
            return values.IsEmpty() ? 1 : values.Count();
        }

        /// <summary>
        /// 构造"一天之内"的时间偏移集合：BYHOUR/BYMINUTE/BYSECOND 的交叉相乘，缺省项取
        /// DTSTART 的对应分量。结果升序、至少 1 项。
        /// </summary>
        /// <param name="times">输出偏移列表（相对当日 0 点的 tick）。</param>
        void BuildTimesOfDay(Collections::List<Int64>& times) const
        {
            times.Clear();
            const Int32 defaultHour = static_cast<Int32>(start_.Hour());
            const Int32 defaultMinute = static_cast<Int32>(start_.Minute());
            const Int32 defaultSecond = static_cast<Int32>(start_.Second());
            for (SizeType h = 0; h < CountOr(rule_.ByHour); ++h)
            {
                const Int64 hour = ValueAt(rule_.ByHour, h, defaultHour);
                for (SizeType m = 0; m < CountOr(rule_.ByMinute); ++m)
                {
                    const Int64 minute = ValueAt(rule_.ByMinute, m, defaultMinute);
                    for (SizeType s = 0; s < CountOr(rule_.BySecond); ++s)
                    {
                        const Int64 second = ValueAt(rule_.BySecond, s, defaultSecond);
                        times.Add(hour * Time::TimeSpan::TicksPerHour +
                                  minute * Time::TimeSpan::TicksPerMinute +
                                  second * Time::TimeSpan::TicksPerSecond);
                    }
                }
            }
        }

        /// <summary>BYMONTHDAY 是否命中（正数按"当月起第 n 天"，负数按"自月末倒数"）。</summary>
        /// <param name="dayOfMonth">当月第几天（1 起）。</param>
        /// <param name="daysInMonth">当月天数。</param>
        /// <returns>命中时为 true。</returns>
        [[nodiscard]] bool MatchesMonthDay(UInt32 dayOfMonth, UInt32 daysInMonth) const noexcept
        {
            for (SizeType index = 0; index < rule_.ByMonthDay.Count(); ++index)
            {
                const Int32 candidate = rule_.ByMonthDay[index];
                if (candidate > 0 && static_cast<UInt32>(candidate) == dayOfMonth)
                {
                    return true;
                }
                if (candidate < 0 &&
                    static_cast<Int64>(daysInMonth) - static_cast<Int64>(dayOfMonth) + 1 ==
                        -static_cast<Int64>(candidate))
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>BYYEARDAY 是否命中（正数按"当年起第 n 天"，负数按"自年末倒数"）。</summary>
        /// <param name="dayOfYear">当年第几天（1 起）。</param>
        /// <param name="yearLength">当年天数。</param>
        /// <returns>命中时为 true。</returns>
        [[nodiscard]] bool MatchesYearDay(Int64 dayOfYear, Int64 yearLength) const noexcept
        {
            for (SizeType index = 0; index < rule_.ByYearDay.Count(); ++index)
            {
                const Int32 candidate = rule_.ByYearDay[index];
                if (candidate > 0 && static_cast<Int64>(candidate) == dayOfYear)
                {
                    return true;
                }
                if (candidate < 0 && yearLength - dayOfYear + 1 == -static_cast<Int64>(candidate))
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>BYWEEKNO 是否命中（按 WKST 计周，负数自年末倒数）。</summary>
        /// <param name="dayNumber">日号。</param>
        /// <returns>命中时为 true。</returns>
        [[nodiscard]] bool MatchesWeekNumber(Int64 dayNumber) const noexcept
        {
            const Int32 weekStart = WeekStartIndex();
            Int64 weekYear = 0;
            Int32 weekNumber = 0;
            Implementation::IcalWeekInfo(dayNumber, weekStart, weekYear, weekNumber);
            const Int32 total = Implementation::IcalWeeksInYear(weekYear, weekStart);
            for (SizeType index = 0; index < rule_.ByWeekNo.Count(); ++index)
            {
                const Int32 candidate = rule_.ByWeekNo[index];
                if (candidate > 0 && candidate == weekNumber)
                {
                    return true;
                }
                if (candidate < 0 && total + 1 + candidate == weekNumber)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>
        /// 带序号 BYDAY 的"容器"：FREQ=MONTHLY 与"FREQ=YEARLY 且给了 BYMONTH"按所在月计；
        /// FREQ=YEARLY 且没有 BYMONTH 时按全年计（与主流实现一致）。
        /// </summary>
        /// <returns>按月份计时为 true。</returns>
        [[nodiscard]] bool OrdinalScopedToMonth() const noexcept
        {
            if (rule_.Frequency == RecurrenceFrequency::Monthly)
            {
                return true;
            }
            return rule_.Frequency == RecurrenceFrequency::Yearly && !rule_.ByMonth.IsEmpty();
        }

        /// <summary>某个日号在"当月"或"当年"里是第几个同星期几（负数自末尾计）。</summary>
        /// <param name="dayNumber">日号。</param>
        /// <param name="ordinal">BYDAY 的序号（非 0）。</param>
        /// <returns>命中时为 true。</returns>
        [[nodiscard]] bool MatchesOrdinalWeekday(Int64 dayNumber, Int32 ordinal) const noexcept
        {
            Int64 year = 0;
            UInt32 month = 0;
            UInt32 day = 0;
            Time::Implementation::CivilFromDays(dayNumber, year, month, day);

            Int64 position = 0;
            Int64 length = 0;
            if (OrdinalScopedToMonth())
            {
                length = static_cast<Int64>(Time::Implementation::DaysInMonth(year, month));
                position = static_cast<Int64>(day);
            }
            else
            {
                length = Implementation::IcalYearLength(year);
                position = dayNumber - Time::Implementation::DaysFromCivil(year, 1, 1) + 1;
            }
            if (position < 1 || position > length)
            {
                return false;
            }
            if (ordinal > 0)
            {
                return (position - 1) / 7 + 1 == static_cast<Int64>(ordinal);
            }
            return (length - position) / 7 + 1 == -static_cast<Int64>(ordinal);
        }

        /// <summary>BYDAY 是否命中。任一带序号项存在时只认序号（与主流实现一致）。</summary>
        /// <param name="dayNumber">日号。</param>
        /// <returns>命中时为 true。</returns>
        [[nodiscard]] bool MatchesWeekDay(Int64 dayNumber) const noexcept
        {
            const Int32 weekday = Implementation::IcalWeekdayIndex(dayNumber);
            const bool ordinalOnly = rule_.HasOrdinalByDay();
            for (SizeType index = 0; index < rule_.ByDay.Count(); ++index)
            {
                const RecurrenceWeekday& entry = rule_.ByDay[index];
                if (static_cast<Int32>(entry.Day) != weekday)
                {
                    continue;
                }
                if (entry.Ordinal == 0)
                {
                    if (!ordinalOnly)
                    {
                        return true;
                    }
                    continue;
                }
                if (MatchesOrdinalWeekday(dayNumber, entry.Ordinal))
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>日期级的全部过滤（BYMONTH/BYWEEKNO/BYYEARDAY/BYMONTHDAY/BYDAY）。</summary>
        /// <param name="dayNumber">日号。</param>
        /// <returns>全部通过时为 true。</returns>
        [[nodiscard]] bool MatchesDay(Int64 dayNumber) const noexcept
        {
            Int64 year = 0;
            UInt32 month = 0;
            UInt32 day = 0;
            Time::Implementation::CivilFromDays(dayNumber, year, month, day);

            if (!rule_.ByMonth.IsEmpty() &&
                !Implementation::IcalContainsValue(rule_.ByMonth, static_cast<Int32>(month)))
            {
                return false;
            }
            if (!rule_.ByWeekNo.IsEmpty() && !MatchesWeekNumber(dayNumber))
            {
                return false;
            }
            if (!rule_.ByYearDay.IsEmpty())
            {
                const Int64 dayOfYear =
                    dayNumber - Time::Implementation::DaysFromCivil(year, 1, 1) + 1;
                if (!MatchesYearDay(dayOfYear, Implementation::IcalYearLength(year)))
                {
                    return false;
                }
            }
            if (!rule_.ByMonthDay.IsEmpty() &&
                !MatchesMonthDay(day, Time::Implementation::DaysInMonth(year, month)))
            {
                return false;
            }
            if (!rule_.ByDay.IsEmpty() && !MatchesWeekDay(dayNumber))
            {
                return false;
            }
            return true;
        }

        /// <summary>
        /// 接收一个候选实例：按 DTSTART / COUNT / UNTIL / 窗口决定产出或终止。候选必须按
        /// 时间升序传入（两个展开循环都满足这一点）。
        /// </summary>
        /// <param name="context">展开状态。</param>
        /// <param name="ticks">候选实例的 tick。</param>
        void AcceptOccurrence(ExpansionContext& context, Int64 ticks) const
        {
            if (context.Stop)
            {
                return;
            }
            if (ticks < context.StartTicks)
            {
                return;   // 首个期间里早于 DTSTART 的候选不产出、也不计入 COUNT
            }
            if (context.LimitedByCount && context.Emitted >= static_cast<Int64>(rule_.Count))
            {
                context.Stop = true;
                return;
            }
            if (ticks > context.UntilTicks)
            {
                context.Stop = true;
                return;
            }
            ++context.Emitted;
            if (ticks > context.UpperTicks)
            {
                context.Stop = true;
                return;
            }
            if (ticks >= context.LowerTicks)
            {
                context.Output->Add(Time::DateTime::FromTicks(ticks, start_.Kind()));
                if (context.Output->Count() >= context.MaxResults)
                {
                    context.Stop = true;
                }
            }
            if (context.LimitedByCount && context.Emitted >= static_cast<Int64>(rule_.Count))
            {
                context.Stop = true;
            }
        }

        /// <summary>
        /// 展开 FREQ &lt;= DAILY 的四种频率：以"期间"（日/周/月/年）为单位枚举日期，
        /// 期间内的候选日先按 BY* 过滤，再按时间维度展开，最后（可选）按 BYSETPOS 取位产出。
        /// </summary>
        /// <param name="context">展开状态。</param>
        /// <returns>未触发预算上限时为 true。</returns>
        [[nodiscard]] bool RunCalendarPeriods(ExpansionContext& context) const
        {
            constexpr Int64 DayTicks = Time::DateTime::TicksPerDay;
            constexpr Int64 SafeLimit = std::numeric_limits<Int64>::max() / 4;
            Collections::List<Int64> times;
            BuildTimesOfDay(times);
            const Int64 firstTime = times[0];

            const Int64 startDay = Implementation::IcalFloorDiv(context.StartTicks, DayTicks);
            const Int64 lowerDay = Implementation::IcalFloorDiv(context.LowerTicks, DayTicks);
            const Int64 upperDay = (context.UpperTicks >= SafeLimit)
                                       ? SafeLimit / DayTicks
                                       : Implementation::IcalFloorDiv(context.UpperTicks, DayTicks);
            const Int64 interval = static_cast<Int64>(rule_.Interval);

            Collections::List<Int64> candidateDays;
            Collections::List<Int64> periodInstants;
            Collections::List<Int64> selected;

            // 处理一个期间 [beginDay, endDay]（闭区间）：过滤 → 按时间展开 → 取位 → 产出。
            auto emitPeriod = [&](Int64 beginDay, Int64 endDay) -> void
            {
                const Int64 first = (beginDay < startDay) ? startDay : beginDay;
                candidateDays.Clear();
                for (Int64 day = first; day <= endDay; ++day)
                {
                    ++context.DayVisits;
                    if (context.DayVisits > static_cast<Int64>(options_.MaxDayVisits))
                    {
                        context.Failed = true;
                        context.Error = String(
                            "超过迭代上限：日期级枚举访问天数超过 RecurrenceOptions::MaxDayVisits，"
                            "规则可能无解或过于稀疏");
                        return;
                    }
                    if (MatchesDay(day))
                    {
                        candidateDays.Add(day);
                    }
                }
                if (candidateDays.IsEmpty())
                {
                    return;
                }

                if (rule_.BySetPos.IsEmpty())
                {
                    for (SizeType d = 0; d < candidateDays.Count() && !context.Stop; ++d)
                    {
                        const Int64 base = candidateDays[d] * DayTicks;
                        for (SizeType t = 0; t < times.Count() && !context.Stop; ++t)
                        {
                            AcceptOccurrence(context, base + times[t]);
                        }
                    }
                    return;
                }

                periodInstants.Clear();
                for (SizeType d = 0; d < candidateDays.Count(); ++d)
                {
                    const Int64 base = candidateDays[d] * DayTicks;
                    for (SizeType t = 0; t < times.Count(); ++t)
                    {
                        periodInstants.Add(base + times[t]);
                    }
                }
                selected.Clear();
                const Int64 total = static_cast<Int64>(periodInstants.Count());
                for (SizeType p = 0; p < rule_.BySetPos.Count(); ++p)
                {
                    const Int64 position = rule_.BySetPos[p];
                    const Int64 index = (position > 0) ? (position - 1) : (total + position);
                    if (index < 0 || index >= total)
                    {
                        continue;
                    }
                    const Int64 chosen = periodInstants[static_cast<SizeType>(index)];
                    if (!selected.Contains(chosen))
                    {
                        selected.Add(chosen);
                    }
                }
                selected.Sort();
                for (SizeType index = 0; index < selected.Count() && !context.Stop; ++index)
                {
                    AcceptOccurrence(context, selected[index]);
                }
            };

            // 期间游标：YEARLY/MONTHLY 按年月推进，WEEKLY 按周首日推进，DAILY 按天推进。
            Int64 year = 0;
            UInt32 month = 0;
            UInt32 day = 0;
            Time::Implementation::CivilFromDays(startDay, year, month, day);
            Int64 weekStart =
                startDay - ((Implementation::IcalWeekdayIndex(startDay) - WeekStartIndex() + 7) % 7);
            Int64 dayCursor = startDay;

            while (!context.Stop && !context.Failed)
            {
                ++context.Periods;
                if (context.Periods > static_cast<Int64>(options_.MaxPeriods))
                {
                    context.Failed = true;
                    context.Error =
                        String("超过迭代上限：期间推进次数超过 RecurrenceOptions::MaxPeriods");
                    break;
                }

                Int64 beginDay = 0;
                Int64 endDay = 0;
                switch (rule_.Frequency)
                {
                case RecurrenceFrequency::Yearly:
                {
                    beginDay = Time::Implementation::DaysFromCivil(year, 1, 1);
                    endDay = beginDay + Implementation::IcalYearLength(year) - 1;
                    if (beginDay > upperDay || beginDay * DayTicks + firstTime > context.UntilTicks)
                    {
                        context.Stop = true;
                        break;
                    }
                    if (endDay >= lowerDay || !context.CanSkip)
                    {
                        emitPeriod(beginDay, endDay);
                    }
                    year += interval;
                    break;
                }
                case RecurrenceFrequency::Monthly:
                {
                    beginDay = Time::Implementation::DaysFromCivil(year, month, 1);
                    endDay = beginDay +
                             static_cast<Int64>(Time::Implementation::DaysInMonth(year, month)) - 1;
                    if (beginDay > upperDay || beginDay * DayTicks + firstTime > context.UntilTicks)
                    {
                        context.Stop = true;
                        break;
                    }
                    if (endDay >= lowerDay || !context.CanSkip)
                    {
                        emitPeriod(beginDay, endDay);
                    }
                    const Int64 monthIndex = static_cast<Int64>(year) * 12 +
                                             static_cast<Int64>(month) - 1 + interval;
                    year = monthIndex / 12;
                    month = static_cast<UInt32>(monthIndex % 12) + 1;
                    break;
                }
                case RecurrenceFrequency::Weekly:
                {
                    endDay = weekStart + 6;
                    if (weekStart > upperDay ||
                        weekStart * DayTicks + firstTime > context.UntilTicks)
                    {
                        context.Stop = true;
                        break;
                    }
                    if (endDay >= lowerDay || !context.CanSkip)
                    {
                        emitPeriod(weekStart, endDay);
                    }
                    if (interval > (SafeLimit - weekStart) / 7)
                    {
                        context.Stop = true;
                        break;
                    }
                    weekStart += interval * 7;
                    break;
                }
                case RecurrenceFrequency::Daily:
                {
                    beginDay = dayCursor;
                    endDay = dayCursor;
                    if (beginDay > upperDay || beginDay * DayTicks + firstTime > context.UntilTicks)
                    {
                        context.Stop = true;
                        break;
                    }
                    if (beginDay < lowerDay && context.CanSkip)
                    {
                        // 整段早于窗口：一步跳到窗口内的第一个命中日（INTERVAL 的相位不变）。
                        const Int64 steps = (lowerDay - beginDay + interval - 1) / interval;
                        if (steps > (SafeLimit - dayCursor) / interval)
                        {
                            context.Stop = true;
                            break;
                        }
                        dayCursor += steps * interval;
                        context.Periods += steps;
                        continue;
                    }
                    emitPeriod(beginDay, endDay);
                    if (interval > SafeLimit - dayCursor)
                    {
                        context.Stop = true;
                        break;
                    }
                    dayCursor += interval;
                    break;
                }
                default:
                    context.Stop = true;
                    break;
                }
            }
            return !context.Failed;
        }

        /// <summary>
        /// 展开 FREQ &gt;= HOURLY 的三种频率：以频率单位步进，同级 BY* 作 Limit，低一级
        /// BY* 作 Expand（交叉相乘）。
        /// </summary>
        /// <param name="context">展开状态。</param>
        /// <returns>未触发预算上限时为 true。</returns>
        [[nodiscard]] bool RunTimeSteps(ExpansionContext& context) const
        {
            Int64 unitTicks = Time::TimeSpan::TicksPerSecond;
            if (rule_.Frequency == RecurrenceFrequency::Hourly)
            {
                unitTicks = Time::TimeSpan::TicksPerHour;
            }
            else if (rule_.Frequency == RecurrenceFrequency::Minutely)
            {
                unitTicks = Time::TimeSpan::TicksPerMinute;
            }
            const Int64 periodTicks = unitTicks * static_cast<Int64>(rule_.Interval);

            // 频率单位内部的展开偏移（升序、去重后的候选里最小的一项用于判断终止）。
            Collections::List<Int64> subOffsets;
            if (rule_.Frequency == RecurrenceFrequency::Hourly)
            {
                for (SizeType m = 0; m < CountOr(rule_.ByMinute); ++m)
                {
                    const Int64 minute =
                        ValueAt(rule_.ByMinute, m, static_cast<Int32>(start_.Minute()));
                    for (SizeType s = 0; s < CountOr(rule_.BySecond); ++s)
                    {
                        const Int64 second =
                            ValueAt(rule_.BySecond, s, static_cast<Int32>(start_.Second()));
                        const Int64 offset = minute * Time::TimeSpan::TicksPerMinute +
                                             second * Time::TimeSpan::TicksPerSecond;
                        if (!subOffsets.Contains(offset))
                        {
                            subOffsets.Add(offset);
                        }
                    }
                }
            }
            else if (rule_.Frequency == RecurrenceFrequency::Minutely)
            {
                for (SizeType s = 0; s < CountOr(rule_.BySecond); ++s)
                {
                    const Int64 second = ValueAt(rule_.BySecond, s, static_cast<Int32>(start_.Second()));
                    const Int64 offset = second * Time::TimeSpan::TicksPerSecond;
                    if (!subOffsets.Contains(offset))
                    {
                        subOffsets.Add(offset);
                    }
                }
            }
            else
            {
                subOffsets.Add(0);
            }
            subOffsets.Sort();

            constexpr Int64 DayTicks = Time::DateTime::TicksPerDay;
            Int64 cursor = Implementation::IcalFloorDiv(context.StartTicks, unitTicks) * unitTicks;
            const Int64 untilLimit = context.UntilTicks;

            while (!context.Stop && !context.Failed)
            {
                ++context.InstantSteps;
                if (context.InstantSteps > static_cast<Int64>(options_.MaxInstantSteps))
                {
                    context.Failed = true;
                    context.Error = String(
                        "超过迭代上限：单位步进次数超过 RecurrenceOptions::MaxInstantSteps，"
                        "规则可能无解或过于稀疏");
                    return false;
                }

                // 窗口起点还很远：一次跳到窗口内（无 COUNT 约束时才允许）。
                if (context.CanSkip && cursor + subOffsets[0] < context.LowerTicks)
                {
                    const Int64 gap = context.LowerTicks - (cursor + subOffsets[0]);
                    const Int64 steps = (gap + periodTicks - 1) / periodTicks;
                    const Int64 safeLimit = std::numeric_limits<Int64>::max() / 2;
                    if (steps > (safeLimit - cursor) / periodTicks)
                    {
                        cursor = safeLimit;
                    }
                    else
                    {
                        cursor += steps * periodTicks;
                    }
                    continue;
                }

                const Int64 dayNumber = Implementation::IcalFloorDiv(cursor, DayTicks);
                if (!MatchesDay(dayNumber))
                {
                    if (context.CanSkip)
                    {
                        const Int64 nextDay = (dayNumber + 1) * DayTicks;
                        const Int64 gap = nextDay - cursor;
                        const Int64 steps = (gap + periodTicks - 1) / periodTicks;
                        const Int64 safeLimit = std::numeric_limits<Int64>::max() / 2;
                        if (steps > (safeLimit - cursor) / periodTicks)
                        {
                            cursor = safeLimit;
                        }
                        else
                        {
                            cursor += steps * periodTicks;
                        }
                    }
                    else
                    {
                        cursor += periodTicks;
                    }
                    continue;
                }

                const Int64 hour =
                    Implementation::IcalFloorMod(cursor / Time::TimeSpan::TicksPerHour, 24);
                const Int64 minute =
                    Implementation::IcalFloorMod(cursor / Time::TimeSpan::TicksPerMinute, 60);
                const Int64 second =
                    Implementation::IcalFloorMod(cursor / Time::TimeSpan::TicksPerSecond, 60);
                bool limited = false;
                if (!rule_.ByHour.IsEmpty() &&
                    !Implementation::IcalContainsValue(rule_.ByHour, static_cast<Int32>(hour)))
                {
                    limited = true;
                }
                if (!limited && rule_.Frequency != RecurrenceFrequency::Hourly &&
                    !rule_.ByMinute.IsEmpty() &&
                    !Implementation::IcalContainsValue(rule_.ByMinute, static_cast<Int32>(minute)))
                {
                    limited = true;
                }
                if (!limited && rule_.Frequency == RecurrenceFrequency::Secondly &&
                    !rule_.BySecond.IsEmpty() &&
                    !Implementation::IcalContainsValue(rule_.BySecond, static_cast<Int32>(second)))
                {
                    limited = true;
                }
                if (limited)
                {
                    cursor += periodTicks;
                    continue;
                }

                // 首个候选已晚于 UNTIL 时不可能再有命中：直接收工，避免把预算耗光。
                if (cursor + subOffsets[0] > untilLimit)
                {
                    context.Stop = true;
                    break;
                }
                for (SizeType index = 0; index < subOffsets.Count() && !context.Stop; ++index)
                {
                    AcceptOccurrence(context, cursor + subOffsets[index]);
                }
                cursor += periodTicks;
            }
            return !context.Failed;
        }

        /// <summary>枚举全部实例，把落在 [lower, upper] 内的收集到 out。</summary>
        /// <param name="lower">窗口下界（含）。</param>
        /// <param name="upper">窗口上界（含）。</param>
        /// <param name="maxCount">最多返回条数；0 表示不返回任何实例。</param>
        /// <param name="out">输出列表；失败时被清空。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功时为 true；预算耗尽时为 false。</returns>
        [[nodiscard]] bool Run(const Time::DateTime& lower, const Time::DateTime& upper, SizeType maxCount,
                               Collections::List<Time::DateTime>& out, String& error) const
        {
            out.Clear();
            error.Clear();
            if (!valid_)
            {
                error = String("递归规则尚未成功解析（先调用 RecurrenceRule::TryParse）");
                return false;
            }
            if (maxCount == 0)
            {
                return true;
            }
            if (upper.Ticks() < lower.Ticks())
            {
                error = String("窗口上界早于下界");
                return false;
            }

            ExpansionContext context;
            context.Output = &out;
            context.MaxResults = maxCount;
            context.StartTicks = start_.Ticks();
            context.LowerTicks = lower.Ticks();
            context.UpperTicks = upper.Ticks();
            context.LimitedByCount = rule_.Count > 0;
            context.CanSkip = !context.LimitedByCount;
            // UNTIL 是字面边界（闭区间）：纯日期形式按当日 00:00:00 比较，与 RFC/主流实现一致。
            context.UntilTicks =
                rule_.HasUntil ? rule_.Until.Ticks() : std::numeric_limits<Int64>::max();
            if (context.LowerTicks > context.UntilTicks)
            {
                return true;   // 窗口整体晚于 UNTIL：空结果不是错误
            }

            const bool finished = (rule_.Frequency >= RecurrenceFrequency::Daily)
                                      ? RunCalendarPeriods(context)
                                      : RunTimeSteps(context);
            if (!finished || context.Failed)
            {
                error = context.Error;
                out.Clear();
                return false;
            }
            return true;
        }

    public:
        /// <summary>构造空规则（未成功调用 TryParse 前展开会失败）。</summary>
        RecurrenceRule() noexcept = default;

        /// <summary>
        /// 用默认选项解析 <c>RRULE</c> 属性值并绑定 DTSTART。DTSTART 的亚秒部分被丢弃
        /// （RRULE 的精度到秒）。失败时不修改 <paramref name="out"/>。
        /// </summary>
        /// <param name="rrule">RRULE 属性值，允许带 <c>RRULE:</c> 前缀与首尾空白。</param>
        /// <param name="dtStart">DTSTART，作为 COUNT 起点与产出下界。</param>
        /// <param name="out">输出规则。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParse(StringView rrule, const Time::DateTime& dtStart,
                                          RecurrenceRule& out, String& error)
        {
            return TryParse(rrule, dtStart, RecurrenceOptions(), out, error);
        }

        /// <summary>按给定选项解析 <c>RRULE</c> 属性值并绑定 DTSTART。</summary>
        /// <param name="rrule">RRULE 属性值。</param>
        /// <param name="dtStart">DTSTART。</param>
        /// <param name="options">解析与迭代预算选项。</param>
        /// <param name="out">输出规则；失败时保持原值。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParse(StringView rrule, const Time::DateTime& dtStart,
                                          const RecurrenceOptions& options, RecurrenceRule& out,
                                          String& error)
        {
            RRule parsedRule;
            if (!RRule::TryParse(rrule, options, parsedRule, error))
            {
                return false;
            }

            RecurrenceRule result;
            const Int64 trimmed =
                Implementation::IcalFloorDiv(dtStart.Ticks(), Time::DateTime::TicksPerSecond) *
                Time::DateTime::TicksPerSecond;
            result.start_ = Time::DateTime::FromTicks(trimmed, dtStart.Kind());
            result.rule_ = std::move(parsedRule);
            result.options_ = options;
            result.ApplyImplicitDefaults();
            result.valid_ = true;
            out = std::move(result);
            error.Clear();
            return true;
        }

        /// <summary>解析得到的 RRULE（未解析时是全零值）。</summary>
        /// <returns>规则常量引用。</returns>
        [[nodiscard]] const RRule& Rule() const noexcept
        {
            return rule_;
        }

        /// <summary>绑定的 DTSTART（已截断到秒）。</summary>
        /// <returns>时间点常量引用。</returns>
        [[nodiscard]] const Time::DateTime& Start() const noexcept
        {
            return start_;
        }

        /// <summary>是否已成功解析（未解析的规则不能展开）。</summary>
        /// <returns>可展开时为 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return valid_;
        }

        /// <summary>
        /// 取出窗口 <paramref name="windowStart"/>..<paramref name="windowEnd"/>（两端皆含）
        /// 内的全部实例，最多 <paramref name="maxCount"/> 条。
        /// </summary>
        /// <param name="windowStart">窗口下界（含）。</param>
        /// <param name="windowEnd">窗口上界（含）。</param>
        /// <param name="maxCount">最多返回条数；0 表示返回空列表。</param>
        /// <returns>升序实例列表。预算耗尽或窗口非法时返回空列表——要区分"没有实例"与
        /// "迭代超限"请改用 TryExpand。</returns>
        [[nodiscard]] Collections::List<Time::DateTime> Expand(const Time::DateTime& windowStart,
                                                               const Time::DateTime& windowEnd,
                                                               SizeType maxCount) const
        {
            Collections::List<Time::DateTime> result;
            String ignored;
            (void)Run(windowStart, windowEnd, maxCount, result, ignored);
            return result;
        }

        /// <summary>带错误信息的 <c>Expand</c>。</summary>
        /// <param name="windowStart">窗口下界（含）。</param>
        /// <param name="windowEnd">窗口上界（含）。</param>
        /// <param name="maxCount">最多返回条数；0 表示返回空列表。</param>
        /// <param name="out">输出列表；失败时被清空。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] bool TryExpand(const Time::DateTime& windowStart, const Time::DateTime& windowEnd,
                                     SizeType maxCount, Collections::List<Time::DateTime>& out,
                                     String& error) const
        {
            return Run(windowStart, windowEnd, maxCount, out, error);
        }

        /// <summary>严格晚于 <paramref name="after"/> 的下一个实例。</summary>
        /// <param name="after">起点（不含）。</param>
        /// <param name="next">输出实例；失败时保持原值。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>存在下一个实例时为 true；已过 UNTIL/COUNT 或超出迭代上限时为 false。</returns>
        [[nodiscard]] bool TryNext(const Time::DateTime& after, Time::DateTime& next, String& error) const
        {
            Collections::List<Time::DateTime> found;
            const Time::DateTime lower = Time::DateTime::FromTicks(after.Ticks() + 1, after.Kind());
            const Time::DateTime upper =
                Time::DateTime::FromTicks(std::numeric_limits<Int64>::max(), after.Kind());
            if (!Run(lower, upper, 1, found, error))
            {
                return false;
            }
            if (found.IsEmpty())
            {
                error = String("在 DTSTART/COUNT/UNTIL 允许的范围内没有更晚的实例");
                return false;
            }
            next = found[0];
            return true;
        }
    };

    /// <summary>
    /// 事件里的一个时间值：时间点 + 原文的写法标签（DATE / 浮动 / UTC）。保留标签是为了让
    /// "解析 → 写出 → 再解析"完全等价。
    /// </summary>
    struct CalendarDateTime final
    {
        /// <summary>时间点（永远按朴素时间理解，不做时区换算）。</summary>
        Time::DateTime Value{};
        /// <summary>原文是纯日期（<c>DTSTART;VALUE=DATE:20260101</c> 或 <c>DTSTART:20260101</c>）。</summary>
        bool IsDateOnly = false;
        /// <summary>原文带 Z 后缀（UTC）。</summary>
        bool IsUtc = false;

        /// <summary>两个时间值是否等价（比较 tick 与两个写法标签）。</summary>
        /// <param name="other">右操作数。</param>
        /// <returns>等价时为 true。</returns>
        [[nodiscard]] bool Equals(const CalendarDateTime& other) const noexcept
        {
            return Value.Ticks() == other.Value.Ticks() && IsDateOnly == other.IsDateOnly &&
                   IsUtc == other.IsUtc;
        }
    };

    /// <summary>
    /// 一个 VEVENT。只建模最常用的属性；其余属性（ATTENDEE/ORGANIZER/STATUS/EXDATE/…）在
    /// 解析时被忽略且不保留。
    /// </summary>
    struct CalendarEvent final
    {
        /// <summary>UID 属性（TEXT，已反转义）；缺失时为空串。</summary>
        String UID;
        /// <summary>DTSTART。</summary>
        CalendarDateTime DTStart{};
        /// <summary>DTEND。</summary>
        CalendarDateTime DTEnd{};
        /// <summary>DURATION（与 DTEND 互斥）。</summary>
        Time::TimeSpan Duration{};
        /// <summary>是否给出了 DTSTART。</summary>
        bool HasStart = false;
        /// <summary>是否给出了 DTEND。</summary>
        bool HasEnd = false;
        /// <summary>是否给出了 DURATION。</summary>
        bool HasDuration = false;
        /// <summary>SUMMARY（TEXT，已反转义）。</summary>
        String Summary;
        /// <summary>DESCRIPTION（TEXT，已反转义）。</summary>
        String Description;
        /// <summary>LOCATION（TEXT，已反转义）。</summary>
        String Location;
        /// <summary>第一条 RRULE 的属性值原文；没有时为空串。</summary>
        String RRule;
        /// <summary>全部 RRULE 的属性值原文，按出现顺序；<c>RRule</c> 是其中第一项。</summary>
        Collections::List<String> RRules;

        /// <summary>是否存在任何递归规则。</summary>
        /// <returns><c>RRule</c> 非空时为 true。</returns>
        [[nodiscard]] bool HasRecurrence() const noexcept
        {
            return !RRule.IsEmpty();
        }

        /// <summary>
        /// 两个事件是否承载同样的信息。时间点只比较 tick（Kind 只是标签，本模块不做时区
        /// 换算），写法标签（DATE / UTC）与各文本字段逐项比较。
        /// </summary>
        /// <param name="other">右操作数。</param>
        /// <returns>逐字段相等时为 true。</returns>
        [[nodiscard]] bool Equals(const CalendarEvent& other) const noexcept
        {
            if (!(UID == other.UID) || !(Summary == other.Summary) ||
                !(Description == other.Description) || !(Location == other.Location))
            {
                return false;
            }
            if (!DTStart.Equals(other.DTStart) || !DTEnd.Equals(other.DTEnd))
            {
                return false;
            }
            if (Duration.Ticks() != other.Duration.Ticks())
            {
                return false;
            }
            if (HasStart != other.HasStart || HasEnd != other.HasEnd ||
                HasDuration != other.HasDuration)
            {
                return false;
            }
            if (RRules.Count() != other.RRules.Count())
            {
                return false;
            }
            const SizeType RRulesCount = RRules.Count();
            for (SizeType index = 0; index < RRulesCount; ++index)
            {
                if (!(RRules[index] == other.RRules[index]))
                {
                    return false;
                }
            }
            return true;
        }
    };

    /// <summary>一个 VCALENDAR 文档：版本、PRODID、CALSCALE 与事件列表。</summary>
    /// <remarks>
    /// 解析对折行、LF 行尾、属性名大小写、未知属性都宽容；但对"需要时区信息才能正确表达"
    /// 的输入（TZID 参数）直接报错，对结构错误（BEGIN/END 不配对、END 与 BEGIN 名称不符、
    /// VERSION 不是 2.0、DTEND 与 DURATION 同时出现、DTEND 早于 DTSTART）也报错。
    /// </remarks>
    class CalendarDocument final
    {
    private:
        /// <summary>字符串常量：序列化时 PRODID 为空则写这个。</summary>
        static constexpr const char* DefaultProductId = "-//ASL//ICalendar//EN";

        /// <summary>VERSION 属性值。</summary>
        String version_ = String("2.0");
        /// <summary>PRODID 属性值；空串表示序列化时使用默认值。</summary>
        String productId_;
        /// <summary>CALSCALE 属性值；空串表示未给出。</summary>
        String calendarScale_;
        /// <summary>事件列表。</summary>
        Collections::List<CalendarEvent> events_;
        /// <summary>上次解析产生的非致命提示。</summary>
        Collections::List<String> warnings_;
        /// <summary>文件里是否出现过 VTIMEZONE 组件。</summary>
        bool hasTimeZones_ = false;

        /// <summary>处理一条 VCALENDAR 级属性。</summary>
        /// <param name="name">属性名。</param>
        /// <param name="value">属性值。</param>
        /// <param name="lineNumber">行号。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] bool ApplyCalendarProperty(StringView name, StringView value, Int32 lineNumber,
                                                  String& error)
        {
            if (Implementation::IcalEqualsIgnoreCase(name, StringView("VERSION")))
            {
                if (!Implementation::IcalEqualsIgnoreCase(value.Trim(), StringView("2.0")))
                {
                    error = Implementation::IcalLineError(
                        lineNumber, Implementation::IcalConcat(StringView("只支持 VERSION:2.0，遇到："),
                                                               value.Trim()));
                    return false;
                }
                version_ = String(value.Trim());
                return true;
            }
            if (Implementation::IcalEqualsIgnoreCase(name, StringView("PRODID")))
            {
                productId_ = Implementation::IcalUnescapeText(value);
                return true;
            }
            if (Implementation::IcalEqualsIgnoreCase(name, StringView("CALSCALE")))
            {
                calendarScale_ = String(value.Trim());
                return true;
            }
            if (Implementation::IcalEqualsIgnoreCase(name, StringView("METHOD")))
            {
                warnings_.Add(String("忽略了 METHOD 属性（本模块不做 iTIP 处理）"));
                return true;
            }
            // 其余属性（X-* 等）在 VCALENDAR 层级不承载本模块建模的信息：忽略。
            return true;
        }

        /// <summary>处理一条 VEVENT 级属性。</summary>
        /// <param name="event">目标事件。</param>
        /// <param name="name">属性名。</param>
        /// <param name="parameters">参数串。</param>
        /// <param name="value">属性值。</param>
        /// <param name="lineNumber">行号。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool ApplyEventProperty(CalendarEvent& event, StringView name,
                                                      StringView parameters, StringView value,
                                                      Int32 lineNumber, String& error)
        {
            if (Implementation::IcalEqualsIgnoreCase(name, StringView("UID")))
            {
                event.UID = Implementation::IcalUnescapeText(value);
                return true;
            }
            if (Implementation::IcalEqualsIgnoreCase(name, StringView("SUMMARY")))
            {
                event.Summary = Implementation::IcalUnescapeText(value);
                return true;
            }
            if (Implementation::IcalEqualsIgnoreCase(name, StringView("DESCRIPTION")))
            {
                event.Description = Implementation::IcalUnescapeText(value);
                return true;
            }
            if (Implementation::IcalEqualsIgnoreCase(name, StringView("LOCATION")))
            {
                event.Location = Implementation::IcalUnescapeText(value);
                return true;
            }
            if (Implementation::IcalEqualsIgnoreCase(name, StringView("RRULE")))
            {
                const String raw(value.Trim());
                if (event.RRules.IsEmpty())
                {
                    event.RRule = raw;
                }
                event.RRules.Add(raw);
                return true;
            }
            if (Implementation::IcalEqualsIgnoreCase(name, StringView("DTSTART")) ||
                Implementation::IcalEqualsIgnoreCase(name, StringView("DTEND")))
            {
                const bool isStart =
                    Implementation::IcalEqualsIgnoreCase(name, StringView("DTSTART"));
                StringView timeZone;
                if (Implementation::IcalFindParameter(parameters, "TZID", timeZone))
                {
                    error = Implementation::IcalLineError(
                        lineNumber,
                        Implementation::IcalConcat(StringView("不支持带 TZID 参数的时间属性"
                                                              "（本模块不做时区解析）：TZID="),
                                                   timeZone));
                    return false;
                }
                const StringView trimmed = value.Trim();
                CalendarDateTime parsed;
                if (!Implementation::IcalParseDateTimeValue(trimmed, parsed.Value, parsed.IsDateOnly))
                {
                    error = Implementation::IcalLineError(
                        lineNumber,
                        Implementation::IcalConcat(StringView("时间值非法（只接受 yyyymmdd / "
                                                              "yyyymmddThhmmss[Z]）："),
                                                   trimmed));
                    return false;
                }
                parsed.IsUtc = !parsed.IsDateOnly &&
                               Implementation::IcalToUpper(trimmed[trimmed.Length() - 1]) == 'Z';
                StringView valueType;
                if (Implementation::IcalFindParameter(parameters, "VALUE", valueType) &&
                    Implementation::IcalEqualsIgnoreCase(valueType, StringView("DATE")) &&
                    !parsed.IsDateOnly)
                {
                    error = Implementation::IcalLineError(
                        lineNumber, Implementation::IcalConcat(StringView("VALUE=DATE 但属性值带"
                                                                         "时间部分："),
                                                               trimmed));
                    return false;
                }
                if (isStart)
                {
                    event.DTStart = parsed;
                    event.HasStart = true;
                }
                else
                {
                    event.DTEnd = parsed;
                    event.HasEnd = true;
                }
                return true;
            }
            if (Implementation::IcalEqualsIgnoreCase(name, StringView("DURATION")))
            {
                if (!Implementation::IcalParseDurationValue(value.Trim(), event.Duration))
                {
                    error = Implementation::IcalLineError(
                        lineNumber, Implementation::IcalConcat(StringView("DURATION 值非法"
                                                                         "（RFC 5545 dur-value）："),
                                                               value.Trim()));
                    return false;
                }
                event.HasDuration = true;
                return true;
            }
            // 其余属性（DTSTAMP/CLASS/TRANSP/ATTENDEE/EXDATE/RDATE/X-* 等）不建模：忽略。
            return true;
        }

        /// <summary>把时间值写成完整的属性行（不含行尾）。</summary>
        /// <param name="name">属性名。</param>
        /// <param name="value">时间值。</param>
        /// <returns>形如 <c>DTSTART;VALUE=DATE:20260101</c> 的文本。</returns>
        [[nodiscard]] static String FormatTimeProperty(StringView name, const CalendarDateTime& value)
        {
            StringBuilder builder;
            builder.Append(name);
            if (value.IsDateOnly)
            {
                builder.Append(";VALUE=DATE");
            }
            builder.Append(':');
            builder.Append(Implementation::IcalFormatDateTimeValue(value.Value, value.IsDateOnly,
                                                                   value.IsUtc));
            return builder.ToStringMove();
        }

    public:
        /// <summary>构造空文档（VERSION 预置为 2.0）。</summary>
        CalendarDocument() = default;

        /// <summary>
        /// 解析 .ics 文本。成功时整体替换文档内容；失败时除 <paramref name="error"/> 外不
        /// 修改任何已有状态（内部先解析到临时对象）。
        /// </summary>
        /// <param name="text">完整文件内容（UTF-8 字节，允许 BOM 与只有 LF 的行尾）。</param>
        /// <param name="error">失败原因（带行号）；成功时被清空。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] bool Parse(const String& text, String& error)
        {
            error.Clear();
            error.Reserve(text.Length());
            Collections::List<Implementation::IcalLogicalLine> lines;
            Implementation::IcalUnfoldLines(text, lines);
            if (lines.IsEmpty())
            {
                error = String("输入为空：没有可解析的 iCalendar 内容行");
                return false;
            }

            CalendarDocument parsed;
            Collections::List<String> stack;
            CalendarEvent currentEvent;
            bool inEvent = false;
            Int32 eventLine = 0;

            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const String& raw = lines[index].Text;
                const Int32 lineNumber = lines[index].LineNumber;
                StringView name;
                StringView parameters;
                StringView value;
                if (!Implementation::IcalSplitProperty(StringView(raw), name, parameters, value))
                {
                    error = Implementation::IcalLineError(
                        lineNumber, Implementation::IcalConcat(StringView("内容行缺少未加引号的"
                                                                         " ':' 分隔符："),
                                                               StringView(raw)));
                    return false;
                }

                if (Implementation::IcalEqualsIgnoreCase(name, StringView("BEGIN")))
                {
                    const StringView component = value.Trim();
                    stack.Add(String(component));
                    if (stack.Count() == 1)
                    {
                        if (!Implementation::IcalEqualsIgnoreCase(component, StringView("VCALENDAR")))
                        {
                            error = Implementation::IcalLineError(
                                lineNumber,
                                Implementation::IcalConcat(StringView("首个组件必须是 "
                                                                      "BEGIN:VCALENDAR，遇到：BEGIN:"),
                                                           component));
                            return false;
                        }
                    }
                    else if (stack.Count() == 2 &&
                             Implementation::IcalEqualsIgnoreCase(component, StringView("VEVENT")))
                    {
                        currentEvent = CalendarEvent();
                        inEvent = true;
                        eventLine = lineNumber;
                    }
                    else if (Implementation::IcalEqualsIgnoreCase(component, StringView("VTIMEZONE")))
                    {
                        parsed.hasTimeZones_ = true;
                        parsed.warnings_.Add(Implementation::IcalLineError(
                            lineNumber,
                            String("忽略了 VTIMEZONE 组件：本模块不做时区解析，时间值一律按浮动"
                                   "时间/UTC 字面处理")));
                    }
                    else if (stack.Count() == 2)
                    {
                        parsed.warnings_.Add(Implementation::IcalLineError(
                            lineNumber,
                            Implementation::IcalConcat(StringView("忽略了不建模的组件：BEGIN:"),
                                                       component)));
                    }
                    continue;
                }

                if (Implementation::IcalEqualsIgnoreCase(name, StringView("END")))
                {
                    const StringView component = value.Trim();
                    if (stack.IsEmpty())
                    {
                        error = Implementation::IcalLineError(
                            lineNumber,
                            Implementation::IcalConcat(StringView("END:"), component,
                                                       StringView(" 没有对应的 BEGIN")));
                        return false;
                    }
                    const String& expected = stack[stack.Count() - 1];
                    if (!Implementation::IcalEqualsIgnoreCase(expected, component))
                    {
                        error = Implementation::IcalLineError(
                            lineNumber,
                            Implementation::IcalConcat(StringView("END:"), component,
                                                       Implementation::IcalConcat(StringView(" 与未闭合的 BEGIN:"),
                                                                  StringView(expected))));
                        return false;
                    }
                    if (stack.Count() == 2 && inEvent &&
                        Implementation::IcalEqualsIgnoreCase(expected, StringView("VEVENT")))
                    {
                        if (currentEvent.HasEnd && currentEvent.HasDuration)
                        {
                            error = Implementation::IcalLineError(
                                eventLine,
                                String("VEVENT 不能同时出现 DTEND 与 DURATION（RFC 5545）"));
                            return false;
                        }
                        if (currentEvent.HasStart && currentEvent.HasEnd &&
                            currentEvent.DTEnd.Value.Ticks() < currentEvent.DTStart.Value.Ticks())
                        {
                            error = Implementation::IcalLineError(eventLine,
                                                                  String("DTEND 早于 DTSTART"));
                            return false;
                        }
                        if (currentEvent.UID.IsEmpty())
                        {
                            parsed.warnings_.Add(Implementation::IcalLineError(
                                eventLine, String("VEVENT 缺少 UID（RFC 5545 要求必须有）")));
                        }
                        parsed.events_.Add(std::move(currentEvent));
                        currentEvent = CalendarEvent();
                        inEvent = false;
                    }
                    stack.RemoveAt(static_cast<Int32>(stack.Count() - 1));
                    continue;
                }

                if (stack.IsEmpty())
                {
                    error = Implementation::IcalLineError(
                        lineNumber,
                        Implementation::IcalConcat(StringView("属性出现在任何组件之外（缺少 "
                                                              "BEGIN:VCALENDAR）："),
                                                   StringView(raw)));
                    return false;
                }

                if (stack.Count() == 1)
                {
                    if (!parsed.ApplyCalendarProperty(name, value, lineNumber, error))
                    {
                        return false;
                    }
                    continue;
                }

                if (stack.Count() == 2 && inEvent &&
                    Implementation::IcalEqualsIgnoreCase(stack[1], StringView("VEVENT")))
                {
                    if (!ApplyEventProperty(currentEvent, name, parameters, value, lineNumber, error))
                    {
                        return false;
                    }
                }
                // 更深层（VALARM/STANDARD/DAYLIGHT/…）的属性一律忽略：那里的 DTSTART 属于闹钟
                // 或时区规则，误当成事件的 DTSTART 会得到完全错误的日期。
            }

            if (!stack.IsEmpty())
            {
                error = Implementation::IcalLineError(
                    lines[lines.Count() - 1].LineNumber,
                    Implementation::IcalConcat(StringView("组件未闭合：BEGIN:"),
                                               StringView(stack[stack.Count() - 1]),
                                               StringView(" 缺少对应的 END")));
                return false;
            }

            version_ = std::move(parsed.version_);
            productId_ = std::move(parsed.productId_);
            calendarScale_ = std::move(parsed.calendarScale_);
            events_ = std::move(parsed.events_);
            warnings_ = std::move(parsed.warnings_);
            hasTimeZones_ = parsed.hasTimeZones_;
            return true;
        }

        /// <summary>
        /// 序列化为 .ics 文本：CRLF 行尾、按 75 个八位组折行、TEXT 值转义、DATE 值补
        /// <c>VALUE=DATE</c> 参数。
        /// </summary>
        /// <returns>完整文件内容（以 CRLF 结尾）。</returns>
        [[nodiscard]] String Serialize() const
        {
            StringBuilder builder;
            Implementation::IcalAppendFoldedLine(builder, StringView("BEGIN:VCALENDAR"));
            Implementation::IcalAppendFoldedLine(
                builder, Implementation::IcalConcat(StringView("VERSION:"),
                                                    version_.IsEmpty() ? StringView("2.0")
                                                                       : StringView(version_)));
            Implementation::IcalAppendFoldedLine(
                builder, Implementation::IcalConcat(StringView("PRODID:"),
                                                    productId_.IsEmpty()
                                                        ? StringView(DefaultProductId)
                                                        : StringView(productId_)));
            if (!calendarScale_.IsEmpty())
            {
                Implementation::IcalAppendFoldedLine(
                    builder, Implementation::IcalConcat(StringView("CALSCALE:"),
                                                        StringView(calendarScale_)));
            }

            const SizeType events_Count = events_.Count();
            for (SizeType index = 0; index < events_Count; ++index)
            {
                const CalendarEvent& event = events_[index];
                Implementation::IcalAppendFoldedLine(builder, StringView("BEGIN:VEVENT"));
                if (!event.UID.IsEmpty())
                {
                    const String escaped = Implementation::IcalEscapeText(StringView(event.UID));
                    Implementation::IcalAppendFoldedLine(
                        builder, Implementation::IcalConcat(StringView("UID:"), StringView(escaped)));
                }
                if (event.HasStart)
                {
                    Implementation::IcalAppendFoldedLine(builder, FormatTimeProperty(
                                                                       StringView("DTSTART"),
                                                                       event.DTStart));
                }
                if (event.HasEnd)
                {
                    Implementation::IcalAppendFoldedLine(
                        builder, FormatTimeProperty(StringView("DTEND"), event.DTEnd));
                }
                if (event.HasDuration)
                {
                    Implementation::IcalAppendFoldedLine(
                        builder,
                        Implementation::IcalConcat(
                            StringView("DURATION:"),
                            StringView(Implementation::IcalFormatDurationValue(event.Duration))));
                }
                if (!event.Summary.IsEmpty())
                {
                    const String escaped = Implementation::IcalEscapeText(StringView(event.Summary));
                    Implementation::IcalAppendFoldedLine(
                        builder, Implementation::IcalConcat(StringView("SUMMARY:"),
                                                            StringView(escaped)));
                }
                if (!event.Description.IsEmpty())
                {
                    const String escaped =
                        Implementation::IcalEscapeText(StringView(event.Description));
                    Implementation::IcalAppendFoldedLine(
                        builder, Implementation::IcalConcat(StringView("DESCRIPTION:"),
                                                            StringView(escaped)));
                }
                if (!event.Location.IsEmpty())
                {
                    const String escaped = Implementation::IcalEscapeText(StringView(event.Location));
                    Implementation::IcalAppendFoldedLine(
                        builder, Implementation::IcalConcat(StringView("LOCATION:"),
                                                            StringView(escaped)));
                }
                for (SizeType ruleIndex = 0; ruleIndex < event.RRules.Count(); ++ruleIndex)
                {
                    Implementation::IcalAppendFoldedLine(
                        builder, Implementation::IcalConcat(
                                     StringView("RRULE:"), StringView(event.RRules[ruleIndex])));
                }
                Implementation::IcalAppendFoldedLine(builder, StringView("END:VEVENT"));
            }

            Implementation::IcalAppendFoldedLine(builder, StringView("END:VCALENDAR"));
            return builder.ToStringMove();
        }

        /// <summary>事件列表（可写，用于程序化构造文档）。</summary>
        /// <returns>事件列表引用。</returns>
        [[nodiscard]] Collections::List<CalendarEvent>& Events() noexcept
        {
            return events_;
        }

        /// <summary>事件列表（只读）。</summary>
        /// <returns>事件列表常量引用。</returns>
        [[nodiscard]] const Collections::List<CalendarEvent>& Events() const noexcept
        {
            return events_;
        }

        /// <summary>VERSION 属性值（默认 2.0）。</summary>
        /// <returns>版本文本。</returns>
        [[nodiscard]] const String& Version() const noexcept
        {
            return version_;
        }

        /// <summary>PRODID 属性值；为空时序列化会写入默认值。</summary>
        /// <returns>PRODID 文本。</returns>
        [[nodiscard]] const String& ProductId() const noexcept
        {
            return productId_;
        }

        /// <summary>设置 PRODID（序列化时写 <c>PRODID:</c> 行）。</summary>
        /// <param name="value">新的 PRODID。</param>
        void SetProductId(StringView value)
        {
            productId_ = String(value);
        }

        /// <summary>CALSCALE 属性值（空串表示未给出，序列化时不写该行）。</summary>
        /// <returns>CALSCALE 文本。</returns>
        [[nodiscard]] const String& CalendarScale() const noexcept
        {
            return calendarScale_;
        }

        /// <summary>设置 CALSCALE（例如 <c>GREGORIAN</c>）。</summary>
        /// <param name="value">新的 CALSCALE。</param>
        void SetCalendarScale(StringView value)
        {
            calendarScale_ = String(value);
        }

        /// <summary>文件里是否出现过 VTIMEZONE 组件（出现过也仍按浮动/UTC 处理）。</summary>
        /// <returns>出现过时为 true。</returns>
        [[nodiscard]] bool HasTimeZoneDefinitions() const noexcept
        {
            return hasTimeZones_;
        }

        /// <summary>上次 Parse 产生的非致命提示（忽略的组件、缺少 UID 等）。</summary>
        /// <returns>提示列表。</returns>
        [[nodiscard]] const Collections::List<String>& Warnings() const noexcept
        {
            return warnings_;
        }

        /// <summary>
        /// 展开一个事件的递归规则（要求 <c>event.HasStart</c>）。事件没有 RRULE 时返回
        /// DTSTART 本身（若落在窗口内）。多条 RRULE 的并集会被合并、排序、去重。
        /// </summary>
        /// <param name="event">事件。</param>
        /// <param name="windowStart">窗口下界（含）。</param>
        /// <param name="windowEnd">窗口上界（含）。</param>
        /// <param name="maxCount">最多返回条数。</param>
        /// <param name="out">输出列表；失败时被清空。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功时为 true（"窗口内没有实例"也返回 true）。</returns>
        [[nodiscard]] static bool ExpandEvent(const CalendarEvent& event,
                                               const Time::DateTime& windowStart,
                                               const Time::DateTime& windowEnd, SizeType maxCount,
                                               Collections::List<Time::DateTime>& out, String& error)
        {
            out.Clear();
            error.Clear();
            if (!event.HasStart)
            {
                error = String("事件没有 DTSTART，无法展开递归规则");
                return false;
            }
            if (event.RRules.IsEmpty())
            {
                const Int64 ticks = event.DTStart.Value.Ticks();
                if (maxCount > 0 && ticks >= windowStart.Ticks() && ticks <= windowEnd.Ticks())
                {
                    out.Add(event.DTStart.Value);
                }
                return true;
            }

            Collections::List<Time::DateTime> merged;
            for (SizeType index = 0; index < event.RRules.Count(); ++index)
            {
                RecurrenceRule rule;
                if (!RecurrenceRule::TryParse(StringView(event.RRules[index]), event.DTStart.Value,
                                              rule, error))
                {
                    out.Clear();
                    return false;
                }
                Collections::List<Time::DateTime> produced;
                if (!rule.TryExpand(windowStart, windowEnd, maxCount, produced, error))
                {
                    out.Clear();
                    return false;
                }
                for (SizeType inner = 0; inner < produced.Count(); ++inner)
                {
                    merged.Add(produced[inner]);
                }
            }
            merged.Sort([](const Time::DateTime& left, const Time::DateTime& right)
                        { return left.Ticks() < right.Ticks(); });
            for (SizeType index = 0; index < merged.Count() && out.Count() < maxCount; ++index)
            {
                if (index != 0 && merged[index].Ticks() == merged[index - 1].Ticks())
                {
                    continue;   // 多条 RRULE 可能命中同一时刻
                }
                out.Add(merged[index]);
            }
            return true;
        }
    };
}  // namespace ASL::Formats
