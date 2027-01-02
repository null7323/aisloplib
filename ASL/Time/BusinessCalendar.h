#pragma once

// ============================================================================
//  ASL/Time/BusinessCalendar.h
//  工作日日历（周末规则 + 节假日 + 工作日运算）
//
//  为什么不用"天数直接加减"
//  --------------------------------------------------------------------------
//  合同到期、账期、SLA 计时这类场景要的是"第 N 个工作日"，而不是"第 N 天"：
//  周五 + 1 个工作日 = 周一；碰上春节/国庆还要继续往后跳。本模块把"哪几天
//  不上班"抽成可配置的规则，再提供工作日口径的加减与计数。
//
//  内容
//  --------------------------------------------------------------------------
//    BusinessCalendar
//      * SetWeekend / AddHoliday / AddAnnualHoliday —— 周末规则与节假日表
//      * IsWeekend / IsHoliday / IsBusinessDay      —— 单日判定
//      * NextBusinessDay / PreviousBusinessDay      —— 前后第 N 个工作日
//      * AddBusinessDays                            —— 工作日加减（n 可为负）
//      * CountBusinessDays                          —— 区间内工作日数（含头不含尾）
//      * NthBusinessDayOfMonth / BusinessDaysInMonth —— 月度口径
//
//  约定
//  --------------------------------------------------------------------------
//  * 周末默认周六 + 周日，可整组替换（例如中东地区周五 + 周六）；
//  * 节假日分两类：具体日期（一次性）与"每年重复的月/日"（元旦、圣诞）；
//    2 月 29 日只在闰年命中；
//  * 周末与节假日重叠不会重复扣减；
//  * AddBusinessDays 的起点不计入步数：周五 + 1 → 下周一；
//  * 所有日期按 DateOnly 处理，不涉及时区；需要时刻语义请先转 DateOnly。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "DateOnly.h"
#include "DateTime.h"

#include <initializer_list>
#include <utility>
#include <vector>

namespace ASL::Time
{
    /// <summary>工作日日历。</summary>
    class BusinessCalendar final
    {
    private:
        /// <summary>周末标记，下标为 DayOfWeek 的数值（周日 0）。</summary>
        bool weekend_[7] = {true, false, false, false, false, false, true};
        /// <summary>一次性节假日。</summary>
        std::vector<Int32> holidays_;
        /// <summary>每年重复的节假日（月, 日）。</summary>
        std::vector<std::pair<UInt32, UInt32>> annualHolidays_;
        /// <summary>周末天数缓存。</summary>
        Int32 weekendCount_ = 2;

        /// <summary>重算周末天数。</summary>
        void RefreshWeekendCount() noexcept
        {
            Int32 count = 0;
            for (Int32 i = 0; i < 7; ++i)
            {
                if (weekend_[i]) { ++count; }
            }
            weekendCount_ = count;
        }

        /// <summary>仅按周末规则判断（不考虑节假日）。</summary>
        /// <param name="date">日期。</param>
        /// <returns>是周末时 true。</returns>
        [[nodiscard]] bool IsWeekendDay(const DateOnly& date) const noexcept
        {
            return weekend_[static_cast<SizeType>(date.Weekday())];
        }

        /// <summary>是否命中"每年重复"的节假日。</summary>
        /// <param name="date">日期。</param>
        /// <returns>命中时 true。</returns>
        [[nodiscard]] bool IsAnnualHoliday(const DateOnly& date) const noexcept
        {
            const UInt32 month = date.Month();
            const UInt32 day = date.Day();
            for (const std::pair<UInt32, UInt32>& entry : annualHolidays_)
            {
                if (entry.first == month && entry.second == day) { return true; }
            }
            return false;
        }

    public:
        /// <summary>构造默认日历（周六、周日休息）。</summary>
        BusinessCalendar() = default;

        /// <summary>整组替换周末规则。</summary>
        /// <param name="days">休息日集合（至少 1 天、至多 6 天）。</param>
        void SetWeekend(std::initializer_list<DayOfWeek> days)
        {
            if (days.size() == 0 || days.size() >= 7)
            {
                Runtime::ThrowHelpers::ThrowArgument(
                    "weekend must contain 1..6 days", "days");
            }
            for (Int32 i = 0; i < 7; ++i) { weekend_[i] = false; }
            for (DayOfWeek day : days)
            {
                weekend_[static_cast<SizeType>(day)] = true;
            }
            RefreshWeekendCount();
        }

        /// <summary>添加一次性节假日。</summary>
        /// <param name="date">日期。</param>
        void AddHoliday(const DateOnly& date)
        {
            holidays_.push_back(date.DayNumber());
        }

        /// <summary>添加每年重复的节假日（如 1 月 1 日）。</summary>
        /// <param name="month">月（1..12）。</param>
        /// <param name="day">日（1..31）。</param>
        void AddAnnualHoliday(Int32 month, Int32 day)
        {
            if (month < 1 || month > 12 || day < 1 || day > 31)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("month/day");
            }
            annualHolidays_.emplace_back(static_cast<UInt32>(month), static_cast<UInt32>(day));
        }

        /// <summary>清空全部节假日。</summary>
        void ClearHolidays() noexcept
        {
            holidays_.clear();
            annualHolidays_.clear();
        }

        /// <summary>是否为周末。</summary>
        /// <param name="date">日期。</param>
        /// <returns>周末时 true。</returns>
        [[nodiscard]] bool IsWeekend(const DateOnly& date) const noexcept
        {
            return IsWeekendDay(date);
        }

        /// <summary>是否为节假日（不含周末规则）。</summary>
        /// <param name="date">日期。</param>
        /// <returns>节假日时 true。</returns>
        [[nodiscard]] bool IsHoliday(const DateOnly& date) const noexcept
        {
            const Int32 number = date.DayNumber();
            for (Int32 value : holidays_)
            {
                if (value == number) { return true; }
            }
            return IsAnnualHoliday(date);
        }

        /// <summary>是否为工作日（非周末且非节假日）。</summary>
        /// <param name="date">日期。</param>
        /// <returns>工作日时 true。</returns>
        [[nodiscard]] bool IsBusinessDay(const DateOnly& date) const noexcept
        {
            return !IsWeekendDay(date) && !IsHoliday(date);
        }

        /// <summary>向后第 N 个工作日（不含起点）。</summary>
        /// <param name="start">起点。</param>
        /// <param name="steps">步数（≥1）。</param>
        /// <returns>目标日期。</returns>
        [[nodiscard]] DateOnly NextBusinessDay(const DateOnly& start, Int32 steps = 1) const
        {
            if (steps <= 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("steps");
            }
            DateOnly cursor = start;
            Int32 remaining = steps;
            Int32 guard = 0;
            while (remaining > 0)
            {
                cursor = cursor.AddDays(1);
                if (IsBusinessDay(cursor)) { --remaining; }
                if (++guard > 400000)
                {
                    Runtime::ThrowHelpers::ThrowInvalidOperation(
                        "calendar has no business days within range");
                }
            }
            return cursor;
        }

        /// <summary>向前第 N 个工作日（不含起点）。</summary>
        /// <param name="start">起点。</param>
        /// <param name="steps">步数（≥1）。</param>
        /// <returns>目标日期。</returns>
        [[nodiscard]] DateOnly PreviousBusinessDay(const DateOnly& start, Int32 steps = 1) const
        {
            if (steps <= 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("steps");
            }
            DateOnly cursor = start;
            Int32 remaining = steps;
            Int32 guard = 0;
            while (remaining > 0)
            {
                cursor = cursor.AddDays(-1);
                if (IsBusinessDay(cursor)) { --remaining; }
                if (++guard > 400000)
                {
                    Runtime::ThrowHelpers::ThrowInvalidOperation(
                        "calendar has no business days within range");
                }
            }
            return cursor;
        }

        /// <summary>
        /// 工作日加减：days &gt; 0 向后数，days &lt; 0 向前数，0 表示"把起点对齐到
        /// 最近的工作日（向后）"。起点本身不计入步数。
        /// </summary>
        /// <param name="start">起点。</param>
        /// <param name="days">工作日天数。</param>
        /// <returns>目标日期。</returns>
        [[nodiscard]] DateOnly AddBusinessDays(const DateOnly& start, Int32 days) const
        {
            if (days == 0)
            {
                return IsBusinessDay(start) ? start : NextBusinessDay(start, 1);
            }
            return days > 0 ? NextBusinessDay(start, days) : PreviousBusinessDay(start, -days);
        }

        /// <summary>区间内工作日数量（含 first、不含 last）。</summary>
        /// <param name="first">起始日期。</param>
        /// <param name="last">结束日期（不含）。</param>
        /// <returns>工作日数量；last 早于 first 时返回负数。</returns>
        [[nodiscard]] Int32 CountBusinessDays(const DateOnly& first, const DateOnly& last) const
        {
            const Int32 total = last.DayNumber() - first.DayNumber();
            if (total == 0) { return 0; }
            if (total < 0) { return -CountBusinessDays(last, first); }

            const Int32 businessPerWeek = 7 - weekendCount_;
            Int32 count = (total / 7) * businessPerWeek;
            const Int32 remainder = total % 7;
            DateOnly cursor = first.AddDays((total / 7) * 7);
            for (Int32 i = 0; i < remainder; ++i)
            {
                if (!IsWeekendDay(cursor)) { ++count; }
                cursor = cursor.AddDays(1);
            }
            // 落在区间内的一次性节假日若是工作日，需要扣掉
            for (Int32 holiday : holidays_)
            {
                if (holiday < first.DayNumber() || holiday >= last.DayNumber()) { continue; }
                const DateOnly date = DateOnly::FromDayNumber(holiday);
                if (!IsWeekendDay(date)) { --count; }
            }
            // 每年重复的节假日：按年遍历（区间通常不超过几年）
            for (Int32 year = static_cast<Int32>(first.Year());
                 year <= static_cast<Int32>(last.Year()); ++year)
            {
                for (const std::pair<UInt32, UInt32>& entry : annualHolidays_)
                {
                    DateOnly date(year, static_cast<Int32>(entry.first),
                                  static_cast<Int32>(entry.second));
                    if (date.DayNumber() < first.DayNumber() || date.DayNumber() >= last.DayNumber())
                    {
                        continue;
                    }
                    if (!IsWeekendDay(date)) { --count; }
                }
            }
            return count;
        }

        /// <summary>某月第 N 个工作日（N 从 1 起）。</summary>
        /// <param name="year">年。</param>
        /// <param name="month">月（1..12）。</param>
        /// <param name="n">序号（≥1）。</param>
        /// <returns>日期。</returns>
        [[nodiscard]] DateOnly NthBusinessDayOfMonth(Int32 year, Int32 month, Int32 n) const
        {
            if (month < 1 || month > 12 || n <= 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("month/n");
            }
            DateOnly cursor(year, month, 1);
            Int32 remaining = n;
            while (true)
            {
                if (static_cast<Int32>(cursor.Month()) != month)
                {
                    Runtime::ThrowHelpers::ThrowArgumentOutOfRange("n");
                }
                if (IsBusinessDay(cursor) && --remaining == 0) { return cursor; }
                cursor = cursor.AddDays(1);
            }
        }

        /// <summary>某月工作日总数。</summary>
        /// <param name="year">年。</param>
        /// <param name="month">月（1..12）。</param>
        /// <returns>工作日数量。</returns>
        [[nodiscard]] Int32 BusinessDaysInMonth(Int32 year, Int32 month) const
        {
            if (month < 1 || month > 12)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("month");
            }
            const DateOnly first(year, month, 1);
            const DateOnly next = first.AddMonths(1);
            return CountBusinessDays(first, next);
        }

        /// <summary>当前周末规则下每周的工作日天数。</summary>
        /// <returns>1..6。</returns>
        [[nodiscard]] Int32 BusinessDaysPerWeek() const noexcept { return 7 - weekendCount_; }

        /// <summary>已登记的一次性节假日数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType HolidayCount() const noexcept { return holidays_.size(); }

        /// <summary>已登记的年度节假日规则数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType AnnualHolidayCount() const noexcept
        {
            return annualHolidays_.size();
        }

        public:
        /// <summary>将 8 位通道量化到 16 级近似色阶（损失色深）。</summary>
        /// <param name="value">输入通道值。</param>
        /// <returns>量化后的通道值。</returns>
        [[nodiscard]] static UInt8 Quantize4(UInt8 value) noexcept
        {
            const UInt32 q = (static_cast<UInt32>(value) + 8u) / 17u * 17u; return static_cast<UInt8>(q > 255u ? 255u : q);
        }

        /// <summary>将 8 位通道量化到 32 级近似色阶（损失色深）。</summary>
        /// <param name="value">输入通道值。</param>
        /// <returns>量化后的通道值。</returns>
        [[nodiscard]] static UInt8 Quantize5(UInt8 value) noexcept
        {
            const UInt32 q = (static_cast<UInt32>(value) + 4u) / 9u * 9u; return static_cast<UInt8>(q > 255u ? 255u : q);
        }

        /// <summary>定点近似感知亮度（77R + 150G + 29B 右移 8 位）。</summary>
        /// <param name="red">红通道。</param>
        /// <param name="green">绿通道。</param>
        /// <param name="blue">蓝通道。</param>
        /// <returns>近似亮度（0 到 255）。</returns>
        [[nodiscard]] static UInt8 ApproxSrgbLuma(UInt8 red, UInt8 green, UInt8 blue) noexcept
        {
            return static_cast<UInt8>((77u * red + 150u * green + 29u * blue) >> 8);
        }

        /// <summary>无溢出取平均（适合 16 位通道或深度值）。</summary>
        /// <param name="left">左侧值。</param>
        /// <param name="right">右侧值。</param>
        /// <returns>平均值。</returns>
        [[nodiscard]] static UInt16 BlendHalf(UInt16 left, UInt16 right) noexcept
        {
            return static_cast<UInt16>((static_cast<UInt32>(left) + right) >> 1);
        }

        /// <summary>基于 2 的对数近似分贝值（20*log10(ratio)，约 1e-3 误差）。</summary>
        /// <param name="ratio">正幅值比。</param>
        /// <returns>近似分贝值；非正数返回 -300。</returns>
        [[nodiscard]] static double ApproxDecibel(double ratio) noexcept
        {
            if (!(ratio > 0.0)) { return -300.0; }
            union { double asDouble; UInt64 asBits; } value;
            value.asDouble = ratio;
            const int exponent = static_cast<int>((value.asBits >> 52) & 0x7FFull) - 1023;
            value.asBits = (value.asBits & 0x000FFFFFFFFFFFFFull) | (1023ull << 52);
            const double m = value.asDouble;
            const double s = (m - 1.0) / (m + 1.0);
            const double s2 = s * s;
            const double log2 = static_cast<double>(exponent) + 2.8853900817779268 * s * (1.0 + s2 / 3.0 + s2 * s2 / 5.0);
            return 6.020599913279624 * log2;
        }

    };
}
