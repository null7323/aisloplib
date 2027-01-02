#pragma once

// ============================================================================
//  ASL/Time/CronExpression.h
//  CronExpression —— Cron 表达式解析与下次/上次触发时间计算
//
//  为什么按 Vixie cron 实现
//  --------------------------------------------------------------------------
//  crontab(5) 的语法来自 Vixie cron（Debian/RedHat 的 cron 均是其衍生版），
//  POSIX 只规定了 5 段形式与部分语法，未规定步长和名称，因此本模块以 Vixie
//  cron 的实现（entry.c / do_command.c 中的位图判定）为准：
//    * 5 段：分 时 日 月 周；6 段：秒 分 时 日 月 周（Quartz 风格扩展）。
//    * 字段内部用位图（bitset）表示"哪些取值命中"，匹配时只是取位，不做
//      逐值比较——这与 Vixie cron 的 bitmap 结构一致，也便于序列化回显。
//    * `*`/`?` 表示整段；`?` 仅在"日"与"周"字段被接受，语义等同 `*`。
//    * 支持 `a`、`a-b`、`*/n`、`a-b/n`、`a/n` 与逗号列表；`a/n` 从 a 起
//      到字段上界按 n 递增（cronie 的扩展写法，Vixie 4 中常见于分钟字段）。
//    * 月份名 JAN..DEC、星期名 SUN..SAT 大小写不敏感；星期的 7 与 0 都表示
//      星期日（POSIX 允许 0-6，Vixie 额外接受 7 作为 0 的别名）。
//
//  日/周的 OR 语义（关键）
//  --------------------------------------------------------------------------
//  Vixie cron 的 entry.c 里有两个标志 DOM_STAR / DOW_STAR：只有当"日"或
//  "周"字段整段就是 `*`（本模块把 `?` 也算整段）时，对应标志才置位；随后
//  判定逻辑是：
//      if (dom_star || dow_star)  day_ok = dom_match && dow_match;
//      else                       day_ok = dom_match || dow_match;
//  也就是说：两个字段都受限时是"或"（13 号或周五都触发）；只要有一个是
//  `*`，受限的那个就必须满足（`0 9 * * MON` 只在一周的周一触发）。
//  这与 POSIX 的表述一致："if both fields are restricted, the command runs
//  when either field matches"。月份字段永远与上面结果相"与"。
//
//  迭代上限
//  --------------------------------------------------------------------------
//  下一次触发采用"按天推进 + 当天内按时/分/秒位图跳转"，最坏情况是表达式
//  在日历上无解（如 4 月 31 日）或解很稀疏（2 月 29 日）。为避免死循环，
//  向前/向后最多各扫描 1500 天（约 4 年 × 366 天，足以跨过一次闰年），
//  超出即返回 false。注意公历 2100 年不是闰年，若起点落在 2096-02-29 之后，
//  下一个 2 月 29 日要等 8 年，会超出该上限而返回 false——这是有意的
//  "宁可失败也不无限扫描"的取舍。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Runtime/Exceptions.h"
#include "DateTime.h"

#include <array>
#include <bitset>
#include <vector>

namespace ASL::Time
{
    namespace Implementation
    {
        /// <summary>向前/向后搜索的最大天数（约 4 年，覆盖一次闰年周期）。</summary>
        inline constexpr Int32 CronMaxSearchDays = 1500;

        /// <summary>ASCII 字符转大写（名称匹配用，只处理 a-z）。</summary>
        /// <param name="value">输入字符。</param>
        /// <returns>大写字符。</returns>
        [[nodiscard]] inline char CronToUpper(char value) noexcept
        {
            return (value >= 'a' && value <= 'z') ? static_cast<char>(value - ('a' - 'A')) : value;
        }

        /// <summary>是否为分段用的空白字符。</summary>
        /// <param name="value">输入字符。</param>
        /// <returns>空白时为 true。</returns>
        [[nodiscard]] inline bool CronIsSpace(char value) noexcept
        {
            return value == ' ' || value == '\t' || value == '\r' || value == '\n';
        }

        /// <summary>
        /// 向下取整的整数除法。DateTime 的 ToUnixTimeSeconds 对负数向零截断，
        /// 而这里需要"秒边界"的严格语义，故单独实现（公元前/1970 前也正确）。
        /// </summary>
        /// <param name="value">被除数。</param>
        /// <param name="divisor">除数（正数）。</param>
        /// <returns>向下取整的商。</returns>
        [[nodiscard]] inline Int64 CronFloorDivide(Int64 value, Int64 divisor) noexcept
        {
            Int64 quotient = value / divisor;
            if ((value % divisor) != 0 && ((value < 0) != (divisor < 0)))
            {
                --quotient;
            }
            return quotient;
        }

        /// <summary>解析纯十进制数字（不接受符号、空串与溢出）。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="value">输出数值。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] inline bool CronParseNumber(StringView text, UInt32& value) noexcept
        {
            if (text.IsEmpty())
            {
                return false;
            }
            UInt32 accumulated = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char character = text[index];
                if (character < '0' || character > '9')
                {
                    return false;
                }
                // 字段上界只有 59，超过 100000 必然是越界值；提前阻断乘法溢出。
                if (accumulated > 100000U)
                {
                    return false;
                }
                accumulated = accumulated * 10U + static_cast<UInt32>(character - '0');
            }
            value = accumulated;
            return true;
        }

        /// <summary>名称是否等于给定三字母缩写（大小写不敏感）。</summary>
        /// <param name="text">输入 token。</param>
        /// <param name="name">大写三字母名称。</param>
        /// <returns>相等时为 true。</returns>
        [[nodiscard]] inline bool CronNameEquals(StringView text, const char* name) noexcept
        {
            if (text.Length() != 3 || name == nullptr)
            {
                return false;
            }
            for (SizeType index = 0; index < 3; ++index)
            {
                const char expected = name[index];
                if (expected == '\0' || CronToUpper(text[index]) != expected)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>解析单个取值：数字或（可选）三字母名称。</summary>
        /// <param name="text">token。</param>
        /// <param name="minValue">字段下界。</param>
        /// <param name="maxValue">字段上界。</param>
        /// <param name="names">名称表，可为空。</param>
        /// <param name="nameCount">名称表长度。</param>
        /// <param name="nameBase">名称对应的起始数值（月份为 1，星期为 0）。</param>
        /// <param name="value">输出数值。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] inline bool CronParseValue(StringView text, UInt32 minValue, UInt32 maxValue,
                                                 const char* const* names, UInt32 nameCount,
                                                 UInt32 nameBase, UInt32& value) noexcept
        {
            if (text.IsEmpty())
            {
                return false;
            }

            const char first = text[0];
            if (first >= '0' && first <= '9')
            {
                if (!CronParseNumber(text, value))
                {
                    return false;
                }
            }
            else
            {
                bool matched = false;
                for (UInt32 index = 0; index < nameCount; ++index)
                {
                    if (CronNameEquals(text, names[index]))
                    {
                        value = nameBase + index;
                        matched = true;
                        break;
                    }
                }
                if (!matched)
                {
                    return false;
                }
            }

            return value >= minValue && value <= maxValue;
        }

        /// <summary>
        /// 解析一个完整字段（可含逗号列表），把命中值写入位图。
        /// </summary>
        /// <param name="field">字段文本（已去掉首尾空白）。</param>
        /// <param name="minValue">字段下界。</param>
        /// <param name="maxValue">字段上界。</param>
        /// <param name="names">名称表，可为空。</param>
        /// <param name="nameCount">名称表长度。</param>
        /// <param name="nameBase">名称对应的起始数值。</param>
        /// <param name="normalizeSunday">是否把星期 7 归一化为 0。</param>
        /// <param name="allowQuestion">是否接受 `?`（仅日/周字段）。</param>
        /// <param name="values">输出位图。</param>
        /// <param name="wildcard">字段整体是否为 `*`/`?`。</param>
        /// <returns>成功时为 true。</returns>
        template <SizeType N>
        [[nodiscard]] inline bool CronParseField(StringView field, UInt32 minValue, UInt32 maxValue,
                                                 const char* const* names, UInt32 nameCount,
                                                 UInt32 nameBase, bool normalizeSunday,
                                                 bool allowQuestion, std::bitset<N>& values,
                                                 bool& wildcard)
        {
            values.reset();
            wildcard = false;
            if (field.IsEmpty())
            {
                return false;
            }

            // Vixie cron 只看"整段就是 *"来置 DOM_STAR/DOW_STAR，`*/2` 不算。
            if (field.Length() == 1 && (field[0] == '*' || (allowQuestion && field[0] == '?')))
            {
                wildcard = true;
            }

            SizeType cursor = 0;
            const SizeType fieldLength = field.Length();
            while (cursor < fieldLength)
            {
                SizeType comma = cursor;
                while (comma < field.Length() && field[comma] != ',')
                {
                    ++comma;
                }

                const StringView item = field.SubView(cursor, comma - cursor);
                if (item.IsEmpty())
                {
                    return false;   // 空列表项（开头/结尾/连续逗号）
                }

                // 切出 /step。
                SizeType slash = StringView::NPos;
                for (SizeType index = 0; index < item.Length(); ++index)
                {
                    if (item[index] == '/')
                    {
                        slash = index;
                        break;
                    }
                }

                UInt32 step = 1;
                StringView rangeText = item;
                if (slash != StringView::NPos)
                {
                    rangeText = item.SubView(0, slash);
                    if (rangeText.IsEmpty())
                    {
                        return false;   // "/5" 缺基准
                    }
                    // step 部分必须是纯数字且非 0；"1/2/3" 会因含 '/' 而失败。
                    if (!CronParseNumber(item.SubView(slash + 1), step) || step == 0)
                    {
                        return false;
                    }
                }

                const bool wholeRange = rangeText.Length() == 1 &&
                                        (rangeText[0] == '*' ||
                                         (allowQuestion && rangeText[0] == '?'));

                UInt32 low = 0;
                UInt32 high = 0;
                if (wholeRange)
                {
                    low = minValue;
                    high = maxValue;
                }
                else
                {
                    SizeType dash = StringView::NPos;
                    for (SizeType index = 0; index < rangeText.Length(); ++index)
                    {
                        if (rangeText[index] == '-')
                        {
                            dash = index;
                            break;
                        }
                    }

                    if (dash != StringView::NPos)
                    {
                        const StringView leftText = rangeText.SubView(0, dash);
                        const StringView rightText = rangeText.SubView(dash + 1);
                        if (!CronParseValue(leftText, minValue, maxValue, names, nameCount, nameBase, low) ||
                            !CronParseValue(rightText, minValue, maxValue, names, nameCount, nameBase, high))
                        {
                            return false;
                        }
                        // Vixie 不支持跨上界回绕（"22-2" 这类），倒置范围直接拒绝。
                        if (low > high)
                        {
                            return false;
                        }
                    }
                    else
                    {
                        if (!CronParseValue(rangeText, minValue, maxValue, names, nameCount, nameBase, low))
                        {
                            return false;
                        }
                        // `a/n`：从 a 起按 n 递增到字段上界；单独 `a` 只命中 a。
                        high = (slash != StringView::NPos) ? maxValue : low;
                    }
                }

                for (UInt32 value = low; value <= high; value += step)
                {
                    UInt32 stored = value;
                    if (normalizeSunday && value == 7)
                    {
                        stored = 0;   // POSIX/Vixie：7 与 0 同为星期日
                    }
                    values.set(stored);
                }

                if (comma >= field.Length())
                {
                    break;
                }
                cursor = comma + 1;
            }

            return values.any();
        }

        /// <summary>把位图按"连续段压缩"写回文本（整段则写 `*`）。</summary>
        /// <param name="builder">输出构建器。</param>
        /// <param name="values">字段位图。</param>
        /// <param name="minValue">字段下界。</param>
        /// <param name="maxValue">字段上界。</param>
        template <SizeType N>
        inline void CronAppendField(StringBuilder& builder, const std::bitset<N>& values,
                                    UInt32 minValue, UInt32 maxValue)
        {
            bool full = true;
            for (UInt32 value = minValue; value <= maxValue; ++value)
            {
                if (!values.test(value))
                {
                    full = false;
                    break;
                }
            }
            if (full)
            {
                builder.Append('*');
                return;
            }

            bool firstRun = true;
            UInt32 value = minValue;
            while (value <= maxValue)
            {
                if (!values.test(value))
                {
                    ++value;
                    continue;
                }

                UInt32 runEnd = value;
                while (runEnd < maxValue && values.test(runEnd + 1))
                {
                    ++runEnd;
                }

                if (!firstRun)
                {
                    builder.Append(',');
                }
                firstRun = false;

                builder.Append(value);
                if (runEnd > value)
                {
                    builder.Append('-');
                    builder.Append(runEnd);
                }

                value = runEnd + 1;
            }
        }
    }  // namespace Implementation

    /// <summary>
    /// Cron 表达式（Vixie cron 语义），支持 5 段（分 时 日 月 周）与
    /// 6 段（秒 分 时 日 月 周）形式。
    /// </summary>
    class CronExpression final
    {
    private:
        /// <summary>秒位图（5 段表达式只置 0）。</summary>
        std::bitset<60> seconds_;
        /// <summary>分钟位图。</summary>
        std::bitset<60> minutes_;
        /// <summary>小时位图。</summary>
        std::bitset<24> hours_;
        /// <summary>日位图（下标 1-31）。</summary>
        std::bitset<32> daysOfMonth_;
        /// <summary>月位图（下标 1-12）。</summary>
        std::bitset<13> months_;
        /// <summary>星期位图（下标 0-6，7 在解析时归一化为 0）。</summary>
        std::bitset<7> daysOfWeek_;
        /// <summary>是否带秒字段（6 段）。</summary>
        bool hasSecondsField_ = false;
        /// <summary>"日"字段是否整段为 `*`/`?`（决定 OR/AND 语义）。</summary>
        bool dayOfMonthWildcard_ = true;
        /// <summary>"周"字段是否整段为 `*`/`?`（决定 OR/AND 语义）。</summary>
        bool dayOfWeekWildcard_ = true;
        /// <summary>是否已成功解析（默认构造的对象不参与匹配）。</summary>
        bool valid_ = false;

        /// <summary>由日历分量构造结果，并保留起点的时间类型标记。</summary>
        /// <param name="year">年。</param>
        /// <param name="month">月。</param>
        /// <param name="day">日。</param>
        /// <param name="hour">时。</param>
        /// <param name="minute">分。</param>
        /// <param name="second">秒。</param>
        /// <param name="kind">时间类型。</param>
        /// <returns>构造出的时间点。</returns>
        [[nodiscard]] static DateTime MakeDateTime(Int64 year, UInt32 month, UInt32 day,
                                                   UInt32 hour, UInt32 minute, UInt32 second,
                                                   DateTimeKind kind) noexcept
        {
            const DateTime value = DateTime::FromComponents(year, month, day, hour, minute, second, 0);
            return DateTime::FromTicks(value.Ticks(), kind);
        }

        /// <summary>
        /// 日期是否命中：月份总是"与"；日/周按 Vixie 的 OR/AND 规则组合。
        /// </summary>
        /// <param name="value">待判定日期。</param>
        /// <returns>命中时为 true。</returns>
        [[nodiscard]] bool MatchesDate(const DateTime& value) const noexcept
        {
            const UInt32 month = value.Month();
            if (!months_.test(month))
            {
                return false;
            }

            const bool dayOfMonthMatches = daysOfMonth_.test(value.Day());
            const bool dayOfWeekMatches = daysOfWeek_.test(static_cast<UInt32>(value.Weekday()));

            // 两个字段都受限 → 满足其一即可；否则两者都须满足（受限字段 + `*`）。
            if (!dayOfMonthWildcard_ && !dayOfWeekWildcard_)
            {
                return dayOfMonthMatches || dayOfWeekMatches;
            }
            return dayOfMonthMatches && dayOfWeekMatches;
        }

        /// <summary>在当天内找不早于 (startHour, startMinute, startSecond) 的最近时刻。</summary>
        /// <param name="startHour">起始小时。</param>
        /// <param name="startMinute">起始分钟。</param>
        /// <param name="startSecond">起始秒。</param>
        /// <param name="foundHour">输出小时。</param>
        /// <param name="foundMinute">输出分钟。</param>
        /// <param name="foundSecond">输出秒。</param>
        /// <returns>找到时为 true。</returns>
        [[nodiscard]] bool FindTimeForward(UInt32 startHour, UInt32 startMinute, UInt32 startSecond,
                                           UInt32& foundHour, UInt32& foundMinute,
                                           UInt32& foundSecond) const noexcept
        {
            for (UInt32 hour = startHour; hour < 24; ++hour)
            {
                if (!hours_.test(hour))
                {
                    continue;
                }

                const UInt32 firstMinute = (hour == startHour) ? startMinute : 0;
                for (UInt32 minute = firstMinute; minute < 60; ++minute)
                {
                    if (!minutes_.test(minute))
                    {
                        continue;
                    }

                    const UInt32 firstSecond =
                        (hour == startHour && minute == startMinute) ? startSecond : 0;
                    for (UInt32 second = firstSecond; second < 60; ++second)
                    {
                        if (seconds_.test(second))
                        {
                            foundHour = hour;
                            foundMinute = minute;
                            foundSecond = second;
                            return true;
                        }
                    }
                }
            }
            return false;
        }

        /// <summary>在当天内找不晚于 (startHour, startMinute, startSecond) 的最近时刻。</summary>
        /// <param name="startHour">起始小时。</param>
        /// <param name="startMinute">起始分钟。</param>
        /// <param name="startSecond">起始秒。</param>
        /// <param name="foundHour">输出小时。</param>
        /// <param name="foundMinute">输出分钟。</param>
        /// <param name="foundSecond">输出秒。</param>
        /// <returns>找到时为 true。</returns>
        [[nodiscard]] bool FindTimeBackward(UInt32 startHour, UInt32 startMinute, UInt32 startSecond,
                                            UInt32& foundHour, UInt32& foundMinute,
                                            UInt32& foundSecond) const noexcept
        {
            const Int32 hourStart = static_cast<Int32>(startHour);
            for (Int32 hour = hourStart; hour >= 0; --hour)
            {
                if (!hours_.test(static_cast<SizeType>(hour)))
                {
                    continue;
                }

                const Int32 firstMinute =
                    (hour == hourStart) ? static_cast<Int32>(startMinute) : 59;
                for (Int32 minute = firstMinute; minute >= 0; --minute)
                {
                    if (!minutes_.test(static_cast<SizeType>(minute)))
                    {
                        continue;
                    }

                    const bool sameMinute =
                        hour == hourStart && minute == static_cast<Int32>(startMinute);
                    const Int32 firstSecond = sameMinute ? static_cast<Int32>(startSecond) : 59;
                    for (Int32 second = firstSecond; second >= 0; --second)
                    {
                        if (seconds_.test(static_cast<SizeType>(second)))
                        {
                            foundHour = static_cast<UInt32>(hour);
                            foundMinute = static_cast<UInt32>(minute);
                            foundSecond = static_cast<UInt32>(second);
                            return true;
                        }
                    }
                }
            }
            return false;
        }

    public:
        /// <summary>构造未解析的空表达式（TryGetNextAfter/TryGetPreviousBefore 返回 false）。</summary>
        CronExpression() noexcept = default;

        /// <summary>
        /// 解析 5 段或 6 段 Cron 表达式。失败时不改动 <paramref name="result"/>。
        /// </summary>
        /// <param name="text">表达式文本，允许首尾空白。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParse(StringView text, CronExpression& result)
        {
            std::vector<StringView> fields;
            SizeType cursor = 0;
            const SizeType textLength = text.Length();
            while (cursor < textLength)
            {
                while (cursor < text.Length() && Implementation::CronIsSpace(text[cursor]))
                {
                    ++cursor;
                }
                if (cursor >= text.Length())
                {
                    break;
                }

                const SizeType begin = cursor;
                while (cursor < text.Length() && !Implementation::CronIsSpace(text[cursor]))
                {
                    ++cursor;
                }
                fields.push_back(text.SubView(begin, cursor - begin));
            }

            if (fields.size() != 5 && fields.size() != 6)
            {
                return false;
            }

            CronExpression parsed;
            SizeType index = 0;
            bool ignoredWildcard = false;

            if (fields.size() == 6)
            {
                parsed.hasSecondsField_ = true;
                if (!Implementation::CronParseField(fields[index], 0, 59, nullptr, 0, 0,
                                                    false, false, parsed.seconds_, ignoredWildcard))
                {
                    return false;
                }
                ++index;
            }
            else
            {
                // 5 段表达式没有秒字段：固定在每分钟的第 0 秒触发。
                parsed.seconds_.set(0);
            }

            if (!Implementation::CronParseField(fields[index], 0, 59, nullptr, 0, 0,
                                                false, false, parsed.minutes_, ignoredWildcard))
            {
                return false;
            }
            ++index;

            if (!Implementation::CronParseField(fields[index], 0, 23, nullptr, 0, 0,
                                                false, false, parsed.hours_, ignoredWildcard))
            {
                return false;
            }
            ++index;

            if (!Implementation::CronParseField(fields[index], 1, 31, nullptr, 0, 0,
                                                false, true, parsed.daysOfMonth_,
                                                parsed.dayOfMonthWildcard_))
            {
                return false;
            }
            ++index;

            static constexpr std::array<const char*, 12> monthNames = {
                "JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
            if (!Implementation::CronParseField(fields[index], 1, 12, monthNames.data(), 12, 1,
                                                false, false, parsed.months_, ignoredWildcard))
            {
                return false;
            }
            ++index;

            static constexpr std::array<const char*, 7> weekdayNames = {
                "SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
            if (!Implementation::CronParseField(fields[index], 0, 7, weekdayNames.data(), 7, 0,
                                                true, true, parsed.daysOfWeek_,
                                                parsed.dayOfWeekWildcard_))
            {
                return false;
            }

            parsed.valid_ = true;
            result = parsed;
            return true;
        }

        /// <summary>解析表达式；失败抛出 ArgumentException。</summary>
        /// <param name="text">表达式文本。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static CronExpression Parse(StringView text)
        {
            CronExpression parsed;
            if (!TryParse(text, parsed))
            {
                Runtime::ThrowHelpers::ThrowArgument(
                    "Cron 表达式非法：段数须为 5 或 6，字段取值/范围/步长必须在允许区间内", "text");
            }
            return parsed;
        }

        /// <summary>
        /// 从 <paramref name="after"/> 之后（严格大于）找下一个满足表达式的时间点。
        /// </summary>
        /// <param name="after">起点（不包含）。</param>
        /// <param name="next">输出时间点。</param>
        /// <returns>找到时为 true；1500 天内无解返回 false。</returns>
        [[nodiscard]] bool TryGetNextAfter(const DateTime& after, DateTime& next) const
        {
            if (!valid_)
            {
                return false;
            }

            // 匹配时刻的毫秒/微秒恒为 0：先把起点向上取整到"下一整秒"，
            // 这样对带亚秒的起点也能保证结果严格大于 after。
            const Int64 startSecondValue =
                Implementation::CronFloorDivide(after.Ticks(), DateTime::TicksPerSecond) + 1;
            DateTime dayCursor =
                DateTime::FromTicks(startSecondValue * DateTime::TicksPerSecond, after.Kind());

            UInt32 startHour = dayCursor.Hour();
            UInt32 startMinute = dayCursor.Minute();
            UInt32 startSecond = dayCursor.Second();

            for (Int32 dayOffset = 0; dayOffset < Implementation::CronMaxSearchDays; ++dayOffset)
            {
                if (MatchesDate(dayCursor))
                {
                    UInt32 foundHour = 0;
                    UInt32 foundMinute = 0;
                    UInt32 foundSecond = 0;
                    if (FindTimeForward(startHour, startMinute, startSecond,
                                        foundHour, foundMinute, foundSecond))
                    {
                        next = MakeDateTime(dayCursor.Year(), dayCursor.Month(), dayCursor.Day(),
                                            foundHour, foundMinute, foundSecond, after.Kind());
                        return true;
                    }
                }

                // 当天没有可用时刻（或日期不匹配）：推进到次日零点重新开始。
                dayCursor = dayCursor.AddDays(1);
                startHour = 0;
                startMinute = 0;
                startSecond = 0;
            }

            return false;
        }

        /// <summary>
        /// 从 <paramref name="before"/> 之前（严格小于）找上一个满足表达式的时间点。
        /// </summary>
        /// <param name="before">起点（不包含）。</param>
        /// <param name="previous">输出时间点。</param>
        /// <returns>找到时为 true；1500 天内无解返回 false。</returns>
        [[nodiscard]] bool TryGetPreviousBefore(const DateTime& before, DateTime& previous) const
        {
            if (!valid_)
            {
                return false;
            }

            // 起点带亚秒时，所在整秒本身仍严格小于 before；否则要退一秒。
            const Int64 floorSecond =
                Implementation::CronFloorDivide(before.Ticks(), DateTime::TicksPerSecond);
            const bool exactSecond = before.Ticks() == floorSecond * DateTime::TicksPerSecond;
            const Int64 startSecond = exactSecond ? floorSecond - 1 : floorSecond;
            DateTime dayCursor =
                DateTime::FromTicks(startSecond * DateTime::TicksPerSecond, before.Kind());

            UInt32 startHour = dayCursor.Hour();
            UInt32 startMinute = dayCursor.Minute();
            UInt32 startSecondValue = dayCursor.Second();

            for (Int32 dayOffset = 0; dayOffset < Implementation::CronMaxSearchDays; ++dayOffset)
            {
                if (MatchesDate(dayCursor))
                {
                    UInt32 foundHour = 0;
                    UInt32 foundMinute = 0;
                    UInt32 foundSecond = 0;
                    if (FindTimeBackward(startHour, startMinute, startSecondValue,
                                         foundHour, foundMinute, foundSecond))
                    {
                        previous = MakeDateTime(dayCursor.Year(), dayCursor.Month(), dayCursor.Day(),
                                                foundHour, foundMinute, foundSecond, before.Kind());
                        return true;
                    }
                }

                dayCursor = dayCursor.AddDays(-1);
                startHour = 23;
                startMinute = 59;
                startSecondValue = 59;
            }

            return false;
        }

        /// <summary>表达式是否带秒字段（6 段形式）。</summary>
        /// <returns>带秒字段时为 true。</returns>
        [[nodiscard]] bool HasSecondsField() const noexcept
        {
            return hasSecondsField_;
        }

        /// <summary>
        /// 规范化回显：整段写 `*`，其余按连续段压缩为 `a`、`a-b` 或 `a,b,c`
        /// （不还原 `*/n` 简写，但结果与原表达式等价且可再次解析）。
        /// </summary>
        /// <returns>规范化文本；未解析的对象返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            if (!valid_)
            {
                return String();
            }

            StringBuilder builder;
            bool firstField = true;
            const auto separate = [&builder, &firstField]()
            {
                if (!firstField)
                {
                    builder.Append(' ');
                }
                firstField = false;
            };

            if (hasSecondsField_)
            {
                separate();
                Implementation::CronAppendField(builder, seconds_, 0, 59);
            }

            separate();
            Implementation::CronAppendField(builder, minutes_, 0, 59);
            separate();
            Implementation::CronAppendField(builder, hours_, 0, 23);
            separate();
            Implementation::CronAppendField(builder, daysOfMonth_, 1, 31);
            separate();
            Implementation::CronAppendField(builder, months_, 1, 12);
            separate();
            Implementation::CronAppendField(builder, daysOfWeek_, 0, 6);

            return builder.ToStringMove();
        }

        public:
        /// <summary>以 2 为底的对数近似（位提取 + 3 项 atanh 级数，相对误差约 1e-6）。</summary>
        /// <param name="x">正实数。</param>
        /// <returns>log2(x)；x 非正返回 -1e300。</returns>
        [[nodiscard]] static double ApproxLog2(double x) noexcept
        {
            if (!(x > 0.0)) { return -1.0e300; }
            union { double asDouble; UInt64 asBits; } value;
            value.asDouble = x;
            const int exponent = static_cast<int>((value.asBits >> 52) & 0x7FFull) - 1023;
            value.asBits = (value.asBits & 0x000FFFFFFFFFFFFFull) | (1023ull << 52);
            const double mantissa = value.asDouble;
            const double s = (mantissa - 1.0) / (mantissa + 1.0);
            const double s2 = s * s;
            return static_cast<double>(exponent) + 2.8853900817779268 * s * (1.0 + s2 / 3.0 + s2 * s2 / 5.0);
        }

        /// <summary>2 的 x 次幂近似（就近指数归约 + 3 阶多项式，相对误差约 1e-5）。</summary>
        /// <param name="x">指数。</param>
        /// <returns>2^x；溢出返回极大值，下溢返回 0。</returns>
        [[nodiscard]] static double ApproxExp2(double x) noexcept
        {
            if (x > 1023.0) { return 1.0e308; }
            if (x < -1074.0) { return 0.0; }
            const double kd = x >= 0.0
                ? static_cast<double>(static_cast<long long>(x + 0.5))
                : static_cast<double>(static_cast<long long>(x - 0.5));
            const double r = x - kd;
            const double poly = 1.0 + r * (0.6931471805599453 +
                                          r * (0.2402265069591007 + r * 0.05550410866482158));
            const int k = static_cast<int>(kd);
            if (k > 1023) { return 1.0e308; }
            if (k < -1074) { return 0.0; }
            union { double asDouble; UInt64 asBits; } power;
            power.asBits = static_cast<UInt64>(k + 1023) << 52;
            return poly * power.asDouble;
        }

        /// <summary>魔数初值 + 一次牛顿迭代的倒数平方根近似（相对误差约 1e-3）。</summary>
        /// <param name="x">正实数。</param>
        /// <returns>1/sqrt(x)；x 非正返回 0。</returns>
        [[nodiscard]] static double ApproxInvSqrt(double x) noexcept
        {
            if (!(x > 0.0)) { return 0.0; }
            union { double asDouble; UInt64 asBits; } value;
            value.asDouble = x;
            value.asBits = 0x5FE6EB50C7B537A9ull - (value.asBits >> 1);
            const double guess = value.asDouble;
            return guess * (1.5 - 0.5 * x * guess * guess);
        }

        /// <summary>基于倒数平方根的平方根近似（相对误差约 2e-3）。</summary>
        /// <param name="x">非负数。</param>
        /// <returns>sqrt(x)；x 非正返回 0。</returns>
        [[nodiscard]] static double ApproxSqrt(double x) noexcept
        {
            return x > 0.0 ? x * ApproxInvSqrt(x) : 0.0;
        }

        /// <summary>无开方的二维欧氏范数近似（较大分量乘二次多项式，误差约 2%）。</summary>
        /// <param name="a">第一分量。</param>
        /// <param name="b">第二分量。</param>
        /// <returns>近似 sqrt(a*a + b*b)。</returns>
        [[nodiscard]] static double ApproxHypot(double a, double b) noexcept
        {
            double hi = a > b ? a : b;
            double lo = a > b ? b : a;
            if (hi < 0.0) { hi = -hi; }
            if (lo < 0.0) { lo = -lo; }
            if (hi == 0.0) { return 0.0; }
            const double t = lo / hi;
            return hi * (1.0 + 0.41421356 * t * t);
        }

    };
}  // namespace ASL::Time
