#pragma once

// ============================================================================
//  ASL/Time/Iso8601Duration.h
//  ISO 8601 Duration —— 日历时长与固定时长的桥梁
//
//  为什么需要单独的 CalendarDuration
//  --------------------------------------------------------------------------
//  TimeSpan 表达的是**固定**时长（1 天恒等于 24 小时）；而 `P1M`（一个月）
//  不是固定长度：从 1 月 31 日加一个月是 2 月 28/29 日，从 2 月 1 日加
//  一个月是 3 月 1 日。年、月必须借助日历运算，日/周在夏令时下也未必
//  等于 24 小时。本模块把「年月周日的日历部分」与「时分秒的固定部分」
//  分开保存，再复用库里已有的 DateTime/DateOnly::AddMonths/AddDays
//  做实际加法——**不重复实现日历运算**。
//
//  语法（严格子集，ISO 8601-1:2019）
//  --------------------------------------------------------------------------
//      [-] P [nY] [nM] [nD] [T [nH] [nM] [nS]]     或      [-] P nW
//  支持小数秒（`.` 或 `,`，最多 7 位 = 100ns 精度，多余位截断），
//  允许 `PT0S`。拒绝：缺 P、空 body（`P` / `PT`）、`T` 后无字段、
//  字段倒序或重复、`H` 出现在 `T` 之前、`W` 与其它字段混用、
//  非数字、负的分量、`+` 前缀。
//
//  用法
//  --------------------------------------------------------------------------
//      auto d = Iso8601Duration::Parse(StringView("P1Y2M3DT4H5M6.5S"));
//      auto next = Iso8601Duration::AddTo(DateTime(2024, 1, 31, 0, 0, 0), d);
//      String text = Iso8601Duration::ToString(d);   // P1Y2M3DT4H5M6.5S
//
//  行为约定
//  --------------------------------------------------------------------------
//  * AddTo 顺序：先年月（AddMonths），再周/日（AddDays），最后固定时长；
//    负时长按各分量取负后按同一顺序应用（ISO 未定义精确语义，这里固定一种
//    可复现的顺序并在测试中锁定）；
//  * DateOnly 版本忽略时分秒（没有时间维度）；
//  * ToString 输出规范紧凑形式：全零为 `PT0S`，周单独为 `PnW`；
//  * TryParse 失败时把 out 复位为空时长，不留下部分结果。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "DateOnly.h"
#include "DateTime.h"
#include "TimeSpan.h"

namespace ASL::Time
{
    /// <summary>日历时长：年月周日按日历运算，时分秒按固定 tick 累加。</summary>
    struct CalendarDuration final
    {
        /// <summary>字段 <c>Years</c>：保存所属类型的状态。</summary>
        Int32 Years = 0;
        /// <summary>字段 <c>Months</c>：保存所属类型的状态。</summary>
        Int32 Months = 0;
        /// <summary>字段 <c>Weeks</c>：保存所属类型的状态。</summary>
        Int32 Weeks = 0;
        /// <summary>字段 <c>Days</c>：保存所属类型的状态。</summary>
        Int32 Days = 0;
        /// <summary>函数 <c>Zero</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        TimeSpan Time = TimeSpan::Zero();
        /// <summary>字段 <c>Negative</c>：保存所属类型的状态。</summary>
        bool Negative = false;

        /// <summary>函数 <c>IsEmpty</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return Years == 0 && Months == 0 && Weeks == 0 && Days == 0 &&
                   Time.Ticks() == 0;
        }
    };

    /// <summary>ISO 8601 时长文本 ↔ 日历分量 ↔ 日历加法。</summary>
    class Iso8601Duration final
    {
    public:
        /// <summary>解析时长文本；失败返回 false 并复位 out。</summary>
        [[nodiscard]] static bool TryParse(StringView text, CalendarDuration& out) noexcept
        {
            out = CalendarDuration{};
            CalendarDuration parsed{};
            const SizeType length = text.Length();
            if (length == 0)
            {
                return false;
            }

            SizeType position = 0;
            if (text[0] == '-')
            {
                parsed.Negative = true;
                position = 1;
            }
            if (position >= length || (text[position] != 'P' && text[position] != 'p'))
            {
                return false;
            }
            ++position;
            if (position >= length)
            {
                return false;
            }

            bool inTimePart = false;
            bool sawAnyField = false;
            bool sawTimeField = false;
            bool sawWeek = false;
            Int32 lastUnit = 0;   // 1=Y 2=M(date) 3=W 4=D 5=T 6=H 7=M(time) 8=S
            Int64 seconds = 0;
            Int64 fractionTicks = 0;

            while (position < length)
            {
                const char unitCharacter = text[position];
                if (unitCharacter == 'T' || unitCharacter == 't')
                {
                    if (inTimePart || lastUnit >= 5)
                    {
                        return false;
                    }
                    inTimePart = true;
                    lastUnit = 5;
                    ++position;
                    if (position >= length)
                    {
                        return false;   // 拒绝 "P1DT"
                    }
                    continue;
                }

                SizeType digits = 0;
                Int64 whole = 0;
                while (position < length && text[position] >= '0' && text[position] <= '9')
                {
                    if (whole > (std::numeric_limits<Int64>::max() - 9) / 10)
                    {
                        return false;   // 溢出
                    }
                    whole = whole * 10 + (text[position] - '0');
                    ++position;
                    ++digits;
                }
                if (digits == 0 || position >= length)
                {
                    return false;
                }

                Int64 fractional = 0;
                SizeType fractionDigits = 0;
                if (text[position] == '.' || text[position] == ',')
                {
                    ++position;
                    while (position < length && text[position] >= '0' && text[position] <= '9')
                    {
                        if (fractionDigits < 7)
                        {
                            fractional = fractional * 10 + (text[position] - '0');
                            ++fractionDigits;
                        }
                        ++position;
                    }
                    if (fractionDigits == 0 || position >= length)
                    {
                        return false;
                    }
                    for (SizeType i = fractionDigits; i < 7; ++i)
                    {
                        fractional *= 10;
                    }
                }

                const char unit = text[position];
                ++position;
                if (fractionDigits != 0 && unit != 'S' && unit != 's')
                {
                    return false;   // 只有秒允许小数
                }

                Int32 rank = 0;
                switch (unit)
                {
                case 'Y': case 'y': rank = 1; break;
                case 'M': case 'm': rank = inTimePart ? 7 : 2; break;
                case 'W': case 'w': rank = 3; break;
                case 'D': case 'd': rank = 4; break;
                case 'H': case 'h': rank = 6; break;
                case 'S': case 's': rank = 8; break;
                default: return false;
                }
                if (rank <= lastUnit)
                {
                    return false;   // 倒序或重复
                }
                if (!inTimePart && rank >= 6)
                {
                    return false;   // H 出现在 T 之前
                }
                if (inTimePart && rank <= 4)
                {
                    return false;   // T 之后不允许日期字段
                }
                if (rank == 3 && sawAnyField)
                {
                    return false;   // W 只能单独出现
                }
                if (rank != 3 && sawWeek)
                {
                    return false;
                }
                lastUnit = rank;
                sawAnyField = true;
                if (rank == 3) { sawWeek = true; }
                if (inTimePart) { sawTimeField = true; }
                if (!AssignField(parsed, rank, whole, seconds, fractionTicks, fractional))
                {
                    return false;
                }
            }

            if (!sawAnyField || (inTimePart && !sawTimeField))
            {
                return false;
            }
            parsed.Time = TimeSpan(seconds * TimeSpan::TicksPerSecond + fractionTicks);
            out = parsed;
            return true;
        }

        /// <summary>解析时长文本；格式错误抛 FormatException。</summary>
        [[nodiscard]] static CalendarDuration Parse(StringView text)
        {
            CalendarDuration result;
            if (!TryParse(text, result))
            {
                Runtime::ThrowHelper::Throw<Runtime::FormatException>(
                    String("Invalid ISO 8601 duration: ") + String(text.Data(), text.Length()));
            }
            return result;
        }

        /// <summary>规范化为 ISO 8601 文本。</summary>
        [[nodiscard]] static String ToString(const CalendarDuration& value)
        {
            String result;
            if (value.Negative && !value.IsEmpty())
            {
                result += String("-");
            }
            result += String("P");
            if (value.Weeks != 0)
            {
                result += FormatUInt64(static_cast<UInt64>(value.Weeks)) + String("W");
                return result;
            }
            if (value.Years != 0) { result += FormatUInt64(static_cast<UInt64>(value.Years)) + String("Y"); }
            if (value.Months != 0) { result += FormatUInt64(static_cast<UInt64>(value.Months)) + String("M"); }
            if (value.Days != 0) { result += FormatUInt64(static_cast<UInt64>(value.Days)) + String("D"); }

            Int64 ticks = value.Time.Ticks();
            if (ticks < 0) { ticks = -ticks; }
            const Int64 totalSeconds = ticks / TimeSpan::TicksPerSecond;
            Int64 fraction = ticks % TimeSpan::TicksPerSecond;
            const Int64 hours = totalSeconds / 3600;
            const Int64 minutes = (totalSeconds % 3600) / 60;
            const Int64 seconds = totalSeconds % 60;

            if (hours != 0 || minutes != 0 || seconds != 0 || fraction != 0)
            {
                result += String("T");
                if (hours != 0) { result += FormatInt64(hours) + String("H"); }
                if (minutes != 0) { result += FormatInt64(minutes) + String("M"); }
                if (seconds != 0 || fraction != 0)
                {
                    result += FormatInt64(seconds);
                    if (fraction != 0)
                    {
                        String digits = FormatInt64(fraction);
                        // 补齐到 7 位再去掉尾部 0
                        while (digits.Length() < 7) { digits = String("0") + digits; }
                        while (digits.Length() > 0 && digits[digits.Length() - 1] == '0')
                        {
                            digits = String(digits.Data(), digits.Length() - 1);
                        }
                        result += String(".") + digits;
                    }
                    result += String("S");
                }
            }
            if (result == String("P"))
            {
                return String("PT0S");
            }
            return result;
        }

        /// <summary>把日历时长加到 DateTime（先年月、再周日、最后固定时长）。</summary>
        [[nodiscard]] static DateTime AddTo(const DateTime& base,
                                            const CalendarDuration& value) noexcept
        {
            const Int64 sign = value.Negative ? -1 : 1;
            const Int64 months = sign * (static_cast<Int64>(value.Years) * 12 + value.Months);
            const Int64 days = sign * (static_cast<Int64>(value.Weeks) * 7 + value.Days);
            const Int64 ticks = sign * value.Time.Ticks();
            return base.AddMonths(months).AddDays(days) + TimeSpan(ticks);
        }

        /// <summary>把日历时长加到 DateOnly（忽略时分秒）。</summary>
        [[nodiscard]] static DateOnly AddTo(const DateOnly& base,
                                            const CalendarDuration& value) noexcept
        {
            const Int32 sign = value.Negative ? -1 : 1;
            const Int64 months = sign * (static_cast<Int64>(value.Years) * 12 + value.Months);
            const Int64 days = sign * (static_cast<Int64>(value.Weeks) * 7 + value.Days);
            return base.AddMonths(static_cast<Int32>(months)).AddDays(static_cast<Int32>(days));
        }

        /// <summary>固定时长部分（不含年月周日）。</summary>
        [[nodiscard]] static TimeSpan FixedTime(const CalendarDuration& value) noexcept
        {
            return value.Negative ? TimeSpan(-value.Time.Ticks()) : value.Time;
        }

    private:
        /// <summary>整数 → 十进制文本（自包含，不依赖复合格式化实现）。</summary>
        [[nodiscard]] static String FormatUInt64(UInt64 value)
        {
            if (value == 0)
            {
                return String("0");
            }
            char digits[24];
            SizeType count = 0;
            while (value != 0)
            {
                digits[count++] = static_cast<char>('0' + (value % 10));
                value /= 10;
            }
            String result;
            for (SizeType i = count; i > 0; --i)
            {
                result += String(digits[i - 1], 1);
            }
            return result;
        }

        [[nodiscard]] static String FormatInt64(Int64 value)
        {
            if (value < 0)
            {
                return String("-") + FormatUInt64(static_cast<UInt64>(-(value + 1)) + 1);
            }
            return FormatUInt64(static_cast<UInt64>(value));
        }

        [[nodiscard]] static bool AssignField(CalendarDuration& out, Int32 rank,
                                              Int64 whole, Int64& seconds,
                                              Int64& fractionTicks,
                                              Int64 fractional) noexcept
        {
            constexpr Int64 Limit = 2000000000LL;
            if (whole > Limit)
            {
                return false;
            }
            switch (rank)
            {
            case 1: out.Years = static_cast<Int32>(whole); break;
            case 2: out.Months = static_cast<Int32>(whole); break;
            case 3: out.Weeks = static_cast<Int32>(whole); break;
            case 4: out.Days = static_cast<Int32>(whole); break;
            case 6:
                if (whole > (std::numeric_limits<Int64>::max() / 3600) - seconds / 3600)
                {
                    return false;
                }
                seconds += whole * 3600;
                break;
            case 7:
                if (whole > (std::numeric_limits<Int64>::max() / 60) - seconds / 60)
                {
                    return false;
                }
                seconds += whole * 60;
                break;
            case 8:
                seconds += whole;
                fractionTicks = fractional;
                break;
            default: return false;
            }
            return true;
        }
    };
}
