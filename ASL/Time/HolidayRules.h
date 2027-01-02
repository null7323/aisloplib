#pragma once

/// <summary>
/// ASL/Time/HolidayRules.h —— 按法定规则生成节假日（美国联邦节假日，5 U.S.C. §6103）。
/// </summary>
/// <remarks>
/// 为什么单独成模块
/// --------------------------------------------------------------------------
/// BusinessCalendar 只负责"给定节假日表，算工作日"：它不知道"第三个星期一"
/// 这类成文规则，也不负责把落在周末的节日挪到相邻工作日。本模块只做一件事——
/// 把某一年的节日按法律"算"成具体日期，并附带一个联邦观测日。调用方拿到结果后
/// AddHoliday 进 BusinessCalendar 即可，工作日算术在库里仍然只有一份实现。
///
/// 实际日期 vs 观测日（本模块最容易出错的地方）
/// --------------------------------------------------------------------------
/// 5 U.S.C. §6103(a) 列出的是节日的"法定日期"（如 7 月 4 日、12 月 25 日）；
/// §6103(b) 另行规定：法定日期落在周六，联邦雇员于前一个周五休假；落在周日，
/// 则于后一个周一休假。前者记在 Holiday::Date，后者记在 Holiday::ObservedDate。
/// 把两者混为一谈会在 2026 年出错：2026-07-04 是周六，联邦实际放假是 07-03。
///
/// 法条依据
/// --------------------------------------------------------------------------
/// * 5 U.S.C. §6103(a)：11 个联邦节假日及其固定日期 / 第 N 个星期几规则；
/// * 5 U.S.C. §6103(b)：周末观测规则（周六→前一个周五，周日→后一个周一）；
/// * Juneteenth 由 Pub. L. 117-2 于 2021 年加入联邦节假日清单。
///
/// 清单口径：UsFederal 始终返回现行的 11 项（含 Juneteenth），不按年份裁剪历史
/// 清单。这样 2020 与 2035 的返回数量恒为 11，便于做逐年生成与回归对照。
/// </remarks>

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "DateOnly.h"

namespace ASL::Time
{
    namespace Implementation
    {
        /// <summary>一条联邦节假日规则：固定日期（Day &gt; 0）或"某月第 N 个星期几"（Nth &gt; 0）。</summary>
        struct HolidayRule final
        {
            /// <summary>字段 <c>Name</c>：保存所属类型的状态。</summary>
            const char* Name;
            /// <summary>字段 <c>Month</c>：保存所属类型的状态。</summary>
            Int32 Month;
            /// <summary>字段 <c>Day</c>：保存所属类型的状态。</summary>
            Int32 Day;
            /// <summary>字段 <c>Weekday</c>：保存所属类型的状态。</summary>
            DayOfWeek Weekday;
            /// <summary>字段 <c>Nth</c>：保存所属类型的状态。</summary>
            UInt32 Nth;
        };

        /// <summary>5 U.S.C. §6103(a) 的 11 条规则，按年内时间顺序排列。</summary>
        inline constexpr HolidayRule UsFederalRules[11] =
        {
            {"New Year's Day",                       1,  1, DayOfWeek::Sunday,    0},
            {"Birthday of Martin Luther King, Jr.",  1,  0, DayOfWeek::Monday,   3},
            {"Washington's Birthday",                2,  0, DayOfWeek::Monday,   3},
            {"Memorial Day",                         5,  0, DayOfWeek::Monday,   5},
            {"Juneteenth National Independence Day", 6, 19, DayOfWeek::Sunday,   0},
            {"Independence Day",                     7,  4, DayOfWeek::Sunday,   0},
            {"Labor Day",                            9,  0, DayOfWeek::Monday,   1},
            {"Columbus Day",                        10,  0, DayOfWeek::Monday,   2},
            {"Veterans Day",                        11, 11, DayOfWeek::Sunday,   0},
            {"Thanksgiving Day",                    11,  0, DayOfWeek::Thursday, 4},
            {"Christmas Day",                       12, 25, DayOfWeek::Sunday,   0},
        };

        /// <summary>某月最后一日：借"下月 1 日减一天"取得，免得另写一套闰年判断。</summary>
        /// <param name="year">年。</param>
        /// <param name="month">月（1..12）。</param>
        /// <returns>该月的最后一日（28..31）。</returns>
        inline Int32 HolidayLastDayOfMonth(Int32 year, UInt32 month)
        {
            const DateOnly nextMonthFirst = month == 12
                ? DateOnly(year + 1, 1, 1)
                : DateOnly(year, static_cast<Int32>(month) + 1, 1);
            return static_cast<Int32>(nextMonthFirst.AddDays(-1).Day());
        }

        /// <summary>某月第一个指定星期几；用 DateOnly::Weekday() 求与 1 日的偏移。</summary>
        /// <param name="year">年。</param>
        /// <param name="month">月（1..12）。</param>
        /// <param name="weekday">目标星期几（0=Sunday，与 .NET 一致）。</param>
        /// <returns>该月第一个目标星期几。</returns>
        inline DateOnly HolidayFirstWeekdayOfMonth(Int32 year, UInt32 month, DayOfWeek weekday)
        {
            const DateOnly first(year, static_cast<Int32>(month), 1);
            const Int32 shift = (static_cast<Int32>(weekday) - static_cast<Int32>(first.Weekday()) + 7) % 7;
            return first.AddDays(shift);
        }

        /// <summary>第 n 个星期几的公共实现；n=5 按"最后一个"处理。</summary>
        /// <param name="year">年。</param>
        /// <param name="month">月（1..12）。</param>
        /// <param name="weekday">目标星期几。</param>
        /// <param name="nth">序号（1..5，5 表示最后一个）。</param>
        /// <returns>目标日期。</returns>
        inline DateOnly HolidayNthWeekdayCore(Int32 year, UInt32 month, DayOfWeek weekday, UInt32 nth)
        {
            if (month < 1 || month > 12 || nth < 1 || nth > 5)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("month/nth");
            }

            const DateOnly first = HolidayFirstWeekdayOfMonth(year, month, weekday);
            if (nth == 5)
            {
                // "最后一个"：取仍落在该月内的最大 7 天步长。
                // 该星期几出现 5 次时，最后一次就是第 5 个；只出现 4 次时退回第 4 个。
                // 2026 年 2 月只有 4 个周一，故 nth=5 得到 02-23（也是最后一个）。
                const Int32 lastDay = HolidayLastDayOfMonth(year, month);
                const Int32 steps = (lastDay - static_cast<Int32>(first.Day())) / 7;
                return first.AddDays(steps * 7);
            }

            // n=1..4：首次出现不晚于 7 日，加 21 天不超过 28 日，必然仍在当月。
            return first.AddDays(static_cast<Int32>(nth - 1) * 7);
        }
    }  // namespace Implementation

    /// <summary>
    /// 按成文法计算节假日日期的工具类；只产出日期，不碰工作日算术。
    /// </summary>
    /// <remarks>
    /// 与 BusinessCalendar 的分工：本类的 UsFederal 生成 Holiday 列表，调用方把
    /// ObservedDate 交给 BusinessCalendar::AddHoliday，即可参与 IsBusinessDay /
    /// AddBusinessDays 的计算。这样"哪天放假"（法律事实）与"第 N 个工作日"（日历
    /// 运算）互不污染。
    /// </remarks>
    class HolidayRules final
    {
    public:
        /// <summary>
        /// 一个节日的两个日期：法定实际日期与联邦观测日。
        /// </summary>
        /// <remarks>
        /// Date 是 §6103(a) 写明的日子；ObservedDate 是 §6103(b) 真正放假的日子。
        /// 工作日为周六/周日时两者相同，否则相差一天。例如 2026 年独立日：
        /// Date = 07-04（Sat），ObservedDate = 07-03（Fri）。
        /// </remarks>
        struct Holiday final
        {
            /// <summary>节日名称（与 §6103(a) 的措辞一致）。</summary>
            String Name;
            /// <summary>法定实际日期。</summary>
            DateOnly Date;
            /// <summary>联邦观测日（周末顺延后）。</summary>
            DateOnly ObservedDate;
        };

        /// <summary>
        /// 返回指定年份的全部 11 个美国联邦节假日（5 U.S.C. §6103(a)）。
        /// </summary>
        /// <param name="year">年份。</param>
        /// <returns>按年内时间顺序排列的 11 项；每项都带实际日期与观测日。</returns>
        /// <remarks>
        /// 固定日期（元旦、Juneteenth、独立日、退伍军人节、圣诞）直接由 DateOnly 构造；
        /// 第 N 个星期几（MLK、华盛顿诞辰、阵亡将士纪念日、劳动节、哥伦布日、感恩节）
        /// 走 NthWeekdayOfMonth，其中"最后一个月一"用 nth=5 表达。
        /// 所有 Date 都落在 year 内；ObservedDate 因 §6103(b) 的顺延可能跨年
        /// （例如元旦落在周六时观测日为前一年 12 月 31 日），这是法定规则本身的结果。
        /// 清单固定为现行的 11 项，不随年份裁剪（含 2021 年才加入的 Juneteenth）。
        /// </remarks>
        [[nodiscard]] static Collections::List<Holiday> UsFederal(Int32 year)
        {
            Collections::List<Holiday> result;
            for (const Implementation::HolidayRule& rule : Implementation::UsFederalRules)
            {
                const DateOnly date = rule.Day > 0
                    ? DateOnly(year, rule.Month, rule.Day)
                    : NthWeekdayOfMonth(year, static_cast<UInt32>(rule.Month), rule.Weekday, rule.Nth);
                result.PushBack(Holiday{String(rule.Name), date, FederalObserved(date)});
            }
            return result;
        }

        /// <summary>
        /// 某月第 n 个星期几；n=1..5，5 表示"最后一个"。
        /// </summary>
        /// <param name="year">年。</param>
        /// <param name="month">月（1..12）。</param>
        /// <param name="weekday">星期几（0=Sunday）。</param>
        /// <param name="nth">序号（1..5）；5 表示最后一个。</param>
        /// <returns>目标日期。</returns>
        /// <remarks>
        /// nth=5 的语义选择：采用"最后一个"——该星期几出现 5 次时就是第 5 个，
        /// 只出现 4 次时取第 4 个。这与 API 注释"5 表示最后一个"一致，也让
        /// NthWeekdayOfMonth(2026, 2, Monday, 5) 得到 02-23（2026 年 2 月只有
        /// 4 个周一，最后一个即 02-23）。§6103(a) 的"最后一个周一"规则直接依赖此语义。
        /// </remarks>
        [[nodiscard]] static DateOnly NthWeekdayOfMonth(Int32 year, UInt32 month,
                                                        DayOfWeek weekday, UInt32 nth)
        {
            return Implementation::HolidayNthWeekdayCore(year, month, weekday, nth);
        }

        /// <summary>
        /// 某月最后一个指定星期几。
        /// </summary>
        /// <param name="year">年。</param>
        /// <param name="month">月（1..12）。</param>
        /// <param name="weekday">星期几（0=Sunday）。</param>
        /// <returns>目标日期。</returns>
        /// <remarks>
        /// 等价于 NthWeekdayOfMonth(year, month, weekday, 5)，是阵亡将士纪念日等
        /// "最后一个周一"规则的便捷入口。
        /// </remarks>
        [[nodiscard]] static DateOnly LastWeekdayOfMonth(Int32 year, UInt32 month, DayOfWeek weekday)
        {
            return NthWeekdayOfMonth(year, month, weekday, 5);
        }

        /// <summary>
        /// 联邦观测规则（5 U.S.C. §6103(b)）：周六→前一个周五，周日→后一个周一，否则不变。
        /// </summary>
        /// <param name="date">法定实际日期。</param>
        /// <returns>联邦观测日。</returns>
        /// <remarks>
        /// 只按星期几判断，不改月份以外的任何日历语义；AddDays 本身是纯日序号运算。
        /// 例：2026-07-04（Sat）→ 2026-07-03；2027-07-04（Sun）→ 2027-07-05；
        /// 2022-12-25（Sun）→ 2022-12-26。工作日日期保持原值。
        /// </remarks>
        [[nodiscard]] static DateOnly FederalObserved(const DateOnly& date)
        {
            switch (date.Weekday())
            {
                case DayOfWeek::Saturday:
                    return date.AddDays(-1);
                case DayOfWeek::Sunday:
                    return date.AddDays(1);
                default:
                    return date;
            }
        }

        /// <summary>
        /// 便捷判定：date 是否为 year 年的某个联邦"观测节假日"。
        /// </summary>
        /// <param name="year">年。</param>
        /// <param name="date">待判定日期。</param>
        /// <param name="name">命中时写入节日名称；未命中时不修改。</param>
        /// <returns>命中时 true。</returns>
        /// <remarks>
        /// 刻意只比对 ObservedDate——那是联邦雇员真正休假的日子。以 2026 年独立日
        /// 为例，07-03 命中返回 true，而 07-04（法定日期、周六）不命中；需要按实际
        /// 日期查表时请直接使用 UsFederal 返回的 Holiday::Date。
        /// </remarks>
        [[nodiscard]] static bool IsUsFederalObserved(Int32 year, const DateOnly& date, String& name)
        {
            const Collections::List<Holiday> holidays = UsFederal(year);
            for (const Holiday& holiday : holidays)
            {
                if (holiday.ObservedDate == date)
                {
                    name = holiday.Name;
                    return true;
                }
            }
            return false;
        }
    };
}  // namespace ASL::Time
