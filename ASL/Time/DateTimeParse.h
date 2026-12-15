#pragma once

// ============================================================================
//  ASL/Time/DateTimeParse.h
//  DateTime 的"按格式串精确解析"（对应 .NET 的 DateTime.TryParseExact）
//
//  为什么单独一个头
//  --------------------------------------------------------------------------
//  解析是格式化的逆运算，两者共享同一张说明符表（ExpandStandard），但这里的
//  状态机比格式化复杂得多（游标推进 + 字段缺失 + 组合校验），所以单独成文；
//  它只返回"字段包"，由 DateTime 自己算出 tick，不反向依赖 DateTime.h。
//
//  接受的写法（与格式化对称）
//  --------------------------------------------------------------------------
//      y yy yyy yyyy           年份
//      M MM MMM MMMM           月（名称不分大小写）
//      d dd ddd dddd           日 / 星期名（星期必须与实际日期相符）
//      H HH h hh               24 / 12 小时制
//      m mm s ss               分秒
//      f.. ffffff              （1..7 位小数，**必须**正好这么多位）
//      F.. FFFFFF              （0..7 位小数，可以整个缺失）
//      t tt                    AM/PM（不分大小写）
//      z zz zzz                +8 / +08 / +08:00
//      K                       Z 或 +hh:mm（**必须**出现，不能为空）
//      引号字面量、反斜杠转义、任意位置的 % 前缀
//
//  三条与 .NET 不同的地方（都是为了让结果确定、不依赖系统状态）
//  --------------------------------------------------------------------------
//  1. **缺省字段不回退到"今天"**：.NET 会用当前年月日补全，本库不读系统时钟，
//     年 / 月 / 日缺任一项就返回 false（否则同一个输入在不同日期结果不同）。
//  2. **DateTime 的偏移只解析不应用**：.NET 会把 "+08:00" 换算成机器本地时间，
//     结果随时区变。这里把偏移原样放进 ParseResult，由调用方决定怎么用；
//     "Z" 仍然把 Kind 置为 Utc（这一步与时区无关）。
//  3. **不做前导/尾随空白裁剪**：.NET 的 ParseExact 在本机实测也不接受多余空白。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "CalendarMath.h"
#include "DateTimeFormat.h"

namespace ASL::Time::DateTimeExactParseDetail
{
    /// <summary>别名 <c>DateTimeFormatDetail::CountRun</c>：等价于声明中的目标类型。</summary>
    using DateTimeFormatDetail::CountRun;
    /// <summary>别名 <c>DateTimeFormatDetail::DayAbbreviations</c>：等价于声明中的目标类型。</summary>
    using DateTimeFormatDetail::DayAbbreviations;
    /// <summary>别名 <c>DateTimeFormatDetail::DayNames</c>：等价于声明中的目标类型。</summary>
    using DateTimeFormatDetail::DayNames;
    /// <summary>别名 <c>DateTimeFormatDetail::ExpandStandard</c>：等价于声明中的目标类型。</summary>
    using DateTimeFormatDetail::ExpandStandard;
    /// <summary>别名 <c>DateTimeFormatDetail::MonthAbbreviations</c>：等价于声明中的目标类型。</summary>
    using DateTimeFormatDetail::MonthAbbreviations;
    /// <summary>别名 <c>DateTimeFormatDetail::MonthNames</c>：等价于声明中的目标类型。</summary>
    using DateTimeFormatDetail::MonthNames;
    /// <summary>别名 <c>DateTimeFormatDetail::Target</c>：等价于声明中的目标类型。</summary>
    using DateTimeFormatDetail::Target;

    /// <summary>解析结果：只装字段，不装 tick（避免依赖 DateTime.h）。</summary>
    struct ParseResult
    {
        /// <summary>字段 <c>year</c>：保存所属类型的状态。</summary>
        Int64 year = 0;           ///< 年（1..9999）
        /// <summary>字段 <c>month</c>：保存所属类型的状态。</summary>
        Int32 month = 0;          ///< 月（1..12）
        /// <summary>字段 <c>day</c>：保存所属类型的状态。</summary>
        Int32 day = 0;            ///< 日（1..31）
        /// <summary>字段 <c>hour</c>：保存所属类型的状态。</summary>
        Int32 hour = 0;           ///< 时（0..23）
        /// <summary>字段 <c>minute</c>：保存所属类型的状态。</summary>
        Int32 minute = 0;         ///< 分（0..59）
        /// <summary>字段 <c>second</c>：保存所属类型的状态。</summary>
        Int32 second = 0;         ///< 秒（0..59）
        /// <summary>字段 <c>fractionTicks</c>：保存所属类型的状态。</summary>
        Int64 fractionTicks = 0;  ///< 一秒内的 tick（0..9,999,999）
        /// <summary>解析到的时区偏移（分钟）；未出现 z/K 时为 0。</summary>
        Int32 offsetMinutes = 0;
        /// <summary>是否出现了偏移说明符。</summary>
        bool hasOffset = false;
        /// <summary>是否出现了 'Z'（此时 Kind 应为 Utc）。</summary>
        bool utc = false;
    };

    /// <summary>ASCII 大小写无关地比较一段前缀。</summary>
    /// <param name="text">输入。</param>
    /// <param name="position">输入输出：比较起点，成功时推进到名字之后。</param>
    /// <param name="name">以 '\0' 结尾的候选名字。</param>
    /// <returns>匹配时为 true。</returns>
    inline bool MatchName(StringView text, SizeType& position, const char* name) noexcept
    {
        SizeType index = 0;
        for (; name[index] != '\0'; ++index)
        {
            if (position + index >= text.Length())
            {
                return false;
            }
            char left = text[position + index];
            char right = name[index];
            if (left >= 'A' && left <= 'Z') { left = static_cast<char>(left - 'A' + 'a'); }
            if (right >= 'A' && right <= 'Z') { right = static_cast<char>(right - 'A' + 'a'); }
            if (left != right)
            {
                return false;
            }
        }
        position += index;
        return true;
    }

    /// <summary>读 1..maxDigits 位十进制数（不检查位数下限）。</summary>
    /// <param name="text">输入。</param>
    /// <param name="position">输入输出：读取起点。</param>
    /// <param name="maxDigits">最多读几位。</param>
    /// <param name="minDigits">至少读几位。</param>
    /// <param name="value">输出：读到的数值。</param>
    /// <returns>读取成功时为 true。</returns>
    inline bool ReadDigits(StringView text, SizeType& position, SizeType maxDigits,
                           SizeType minDigits, Int32& value) noexcept
    {
        SizeType count = 0;
        Int32 result = 0;
        while (count < maxDigits && position < text.Length())
        {
            const char token = text[position];
            if (token < '0' || token > '9')
            {
                break;
            }
            result = result * 10 + static_cast<Int32>(token - '0');
            ++position;
            ++count;
        }
        if (count < minDigits)
        {
            return false;
        }
        value = result;
        return true;
    }

    /// <summary>两位年份按 .NET 的枢轴规则还原：小于 50 补 2000，否则补 1900。</summary>
    /// <param name="twoDigits">两位年份。</param>
    /// <returns>四位年份。</returns>
    inline Int64 ExpandTwoDigitYear(Int32 twoDigits) noexcept
    {
        return twoDigits < 50 ? static_cast<Int64>(2000 + twoDigits)
                              : static_cast<Int64>(1900 + twoDigits);
    }

    /// <summary>
    /// 按格式串精确解析，目标类型决定合法说明符集合与必填字段。
    /// </summary>
    /// <param name="target">目标类型（DateOnly / TimeOnly / DateTime / DateTimeOffset）。</param>
    /// <param name="text">待解析文本。</param>
    /// <param name="format">格式串（标准单字符或自定义模式）。</param>
    /// <param name="result">输出：解析结果。</param>
    /// <returns>成功时为 true。</returns>
    /// <remarks>
    /// 说明符的合法性按目标收紧：DateOnly 拒绝时间与偏移说明符，TimeOnly 拒绝
    /// 日期与偏移说明符，DateTime / DateTimeOffset 接受全部（与各自 FormatPattern
    /// 的接受集对称，保证 ToString → TryParseExact 往返不会莫名失败）。
    /// </remarks>
    [[nodiscard]] inline bool ParseExact(Target target, StringView text, StringView format,
                                         ParseResult& result) noexcept
    {
        // 空格式串只有 DateTime 认（等价于 "G"）。.NET 的 DateOnly / TimeOnly /
        // DateTimeOffset 的 TryParseExact 都把空格式串判为非法。
        if (format.Length() == 0 && target != Target::DateTime)
        {
            return false;
        }

        const char* pattern = nullptr;
        SizeType length = 0;
        bool supported = true;
        ExpandStandard(target, format, pattern, length, supported);
        if (!supported || pattern == nullptr)
        {
            return false;
        }

        const bool allowsDate = (target != Target::TimeOnly);
        const bool allowsTime = (target != Target::DateOnly);
        const bool allowsOffset = (target == Target::DateTime ||
                                   target == Target::DateTimeOffset);

        struct State
        {
            Int32 year = -1;            ///< 四位年；-1 表示没出现
            Int32 twoDigitYear = -1;    ///< 两位年；-1 表示没出现
            Int32 month = -1;           ///< 月；-1 表示没出现
            Int32 day = -1;             ///< 日；-1 表示没出现
            Int32 hour = -1;            ///< 24 小时制的小时
            Int32 hour12 = -1;          ///< 12 小时制的小时
            Int32 minute = -1;          ///< 分
            Int32 second = -1;          ///< 秒
            Int32 weekday = -1;         ///< 星期名解析出的值（0 = 星期日）
            Int64 fraction = 0;         ///< 亚秒 tick
            Int32 offsetMinutes = 0;    ///< 偏移（分钟）
            bool pm = false;            ///< 是否命中 PM
            bool hasAmPm = false;       ///< 是否出现过 t/tt
            bool hasOffset = false;     ///< 是否出现过 z
            bool utc = false;           ///< 是否出现过 'Z'
        } state;

        SizeType patternPosition = 0;
        SizeType position = 0;
        bool forceSingle = false;
        auto takeRun = [&]() -> SizeType
        {
            if (forceSingle)
            {
                forceSingle = false;
                ++patternPosition;
                return 1;
            }
            return CountRun(StringView(pattern, length), patternPosition);
        };

        while (patternPosition < length)
        {
            const char token = pattern[patternPosition];
            if (token == '"' || token == '\'')
            {
                ++patternPosition;
                while (patternPosition < length && pattern[patternPosition] != token)
                {
                    if (position >= text.Length() || text[position] != pattern[patternPosition])
                    {
                        return false;
                    }
                    ++position;
                    ++patternPosition;
                }
                if (patternPosition >= length) { return false; }
                ++patternPosition;
                continue;
            }
            if (token == '\\')
            {
                ++patternPosition;
                if (patternPosition >= length) { return false; }
                if (position >= text.Length() || text[position] != pattern[patternPosition])
                {
                    return false;
                }
                ++position;
                ++patternPosition;
                continue;
            }
            if (token == '%')
            {
                ++patternPosition;
                if (patternPosition >= length) { return false; }
                forceSingle = true;
                continue;
            }

            const SizeType run = takeRun();
            switch (token)
            {
                case 'y':
                {
                    if (!allowsDate) { return false; }
                    Int32 value = 0;
                    if (run <= 2)
                    {
                        // run 1 允许 1 位；run 2 必须正好 2 位。两者都按两位年份展开
                        if (!ReadDigits(text, position, 2, run == 1 ? 1u : 2u, value)) { return false; }
                        if (state.twoDigitYear >= 0 || state.year >= 0) { return false; }
                        state.twoDigitYear = value;
                    }
                    else
                    {
                        if (!ReadDigits(text, position, run, run, value)) { return false; }
                        if (state.year >= 0 || state.twoDigitYear >= 0) { return false; }
                        state.year = value;
                    }
                    break;
                }
                case 'M':
                {
                    if (!allowsDate) { return false; }
                    if (state.month >= 0) { return false; }
                    if (run >= 4)
                    {
                        bool matched = false;
                        for (Int32 index = 0; index < 12 && !matched; ++index)
                        {
                            const SizeType probe = position;
                            if (MatchName(text, position, MonthNames[index]))
                            {
                                state.month = index + 1;
                                matched = true;
                            }
                            else
                            {
                                position = probe;
                            }
                        }
                        if (!matched) { return false; }
                    }
                    else if (run == 3)
                    {
                        bool matched = false;
                        for (Int32 index = 0; index < 12 && !matched; ++index)
                        {
                            const SizeType probe = position;
                            if (MatchName(text, position, MonthAbbreviations[index]))
                            {
                                state.month = index + 1;
                                matched = true;
                            }
                            else
                            {
                                position = probe;
                            }
                        }
                        if (!matched) { return false; }
                    }
                    else
                    {
                        Int32 value = 0;
                        if (!ReadDigits(text, position, 2, run == 1 ? 1u : 2u, value)) { return false; }
                        state.month = value;
                    }
                    break;
                }
                case 'd':
                {
                    if (!allowsDate) { return false; }
                    if (run >= 4 || run == 3)
                    {
                        bool matched = false;
                        for (Int32 index = 0; index < 7 && !matched; ++index)
                        {
                            const SizeType probe = position;
                            const char* name = (run >= 4) ? DayNames[index] : DayAbbreviations[index];
                            if (MatchName(text, position, name))
                            {
                                state.weekday = index;
                                matched = true;
                            }
                            else
                            {
                                position = probe;
                            }
                        }
                        if (!matched) { return false; }
                    }
                    else
                    {
                        if (state.day >= 0) { return false; }
                        Int32 value = 0;
                        if (!ReadDigits(text, position, 2, run == 1 ? 1u : 2u, value)) { return false; }
                        state.day = value;
                    }
                    break;
                }
                case 'H':
                case 'h':
                {
                    if (!allowsTime) { return false; }
                    if (state.hour >= 0 || state.hour12 >= 0) { return false; }
                    Int32 value = 0;
                    if (!ReadDigits(text, position, 2, run == 1 ? 1u : 2u, value)) { return false; }
                    if (token == 'H') { state.hour = value; }
                    else { state.hour12 = value; }
                    break;
                }
                case 'm':
                {
                    if (!allowsTime) { return false; }
                    if (state.minute >= 0) { return false; }
                    Int32 value = 0;
                    if (!ReadDigits(text, position, 2, run == 1 ? 1u : 2u, value)) { return false; }
                    state.minute = value;
                    break;
                }
                case 's':
                {
                    if (!allowsTime) { return false; }
                    if (state.second >= 0) { return false; }
                    Int32 value = 0;
                    if (!ReadDigits(text, position, 2, run == 1 ? 1u : 2u, value)) { return false; }
                    state.second = value;
                    break;
                }
                case 'f':
                {
                    if (!allowsTime) { return false; }
                    if (run > 7) { return false; }
                    // f 必须正好 run 位；不足时按低位数右侧补零（"03.1" 对 "f" 是 1000000）
                    Int32 value = 0;
                    if (!ReadDigits(text, position, run, run, value)) { return false; }
                    Int64 scaled = value;
                    for (SizeType index = run; index < 7; ++index) { scaled *= 10; }
                    state.fraction = scaled;
                    break;
                }
                case 'F':
                {
                    if (!allowsTime) { return false; }
                    // F 段缺失时 .NET 不校验 run 是否超过 7（只在实际有数字时才受限），
                    // 所以这里截到 7 而不是直接判非法
                    const SizeType maximum = run < 7 ? run : 7;
                    // F 可以整段缺失：能读几位读几位，最多 maximum 位
                    Int32 value = 0;
                    SizeType digits = 0;
                    {
                        const SizeType start = position;
                        Int32 probe = 0;
                        while (digits < maximum && position < text.Length() &&
                               text[position] >= '0' && text[position] <= '9')
                        {
                            probe = probe * 10 + static_cast<Int32>(text[position] - '0');
                            ++position;
                            ++digits;
                        }
                        value = probe;
                        if (position < start) { return false; }
                    }
                    // run 超过 7 时 .NET 只在"确实读到数字"的情况下报错
                    if (run > 7 && digits > 0) { return false; }
                    Int64 scaled = value;
                    for (SizeType index = digits; index < 7; ++index) { scaled *= 10; }
                    state.fraction = scaled;
                    break;
                }
                case 't':
                {
                    if (!allowsTime) { return false; }
                    if (state.hasAmPm) { return false; }
                    if (position >= text.Length()) { return false; }
                    char designator = text[position];
                    if (designator >= 'a' && designator <= 'z')
                    {
                        designator = static_cast<char>(designator - 'a' + 'A');
                    }
                    if (designator != 'A' && designator != 'P') { return false; }
                    ++position;
                    if (run >= 2)
                    {
                        if (position >= text.Length()) { return false; }
                        char meridiem = text[position];
                        if (meridiem >= 'a' && meridiem <= 'z')
                        {
                            meridiem = static_cast<char>(meridiem - 'a' + 'A');
                        }
                        if (meridiem != 'M') { return false; }
                        ++position;
                    }
                    state.pm = (designator == 'P');
                    state.hasAmPm = true;
                    break;
                }
                case 'z':
                {
                    if (!allowsOffset) { return false; }
                    if (state.hasOffset) { return false; }
                    if (position >= text.Length()) { return false; }
                    const char sign = text[position];
                    if (sign != '+' && sign != '-') { return false; }
                    ++position;
                    Int32 hoursPart = 0;
                    const SizeType minimum = (run >= 2) ? 2u : 1u;
                    const SizeType maximum = 2u;
                    if (!ReadDigits(text, position, maximum, minimum, hoursPart)) { return false; }
                    Int32 minutesPart = 0;
                    if (run >= 3)
                    {
                        if (position >= text.Length() || text[position] != ':') { return false; }
                        ++position;
                        if (!ReadDigits(text, position, 2, 2, minutesPart)) { return false; }
                    }
                    Int32 total = hoursPart * 60 + minutesPart;
                    if (sign == '-') { total = -total; }
                    state.offsetMinutes = total;
                    state.hasOffset = true;
                    break;
                }
                case 'K':
                {
                    if (!allowsOffset) { return false; }
                    if (state.hasOffset || state.utc) { return false; }
                    if (position < text.Length() && text[position] == 'Z')
                    {
                        ++position;
                        state.utc = true;
                        break;
                    }
                    // 既没有 'Z' 也没有偏移时，K 匹配空串（对应 Kind = Unspecified）
                    if (position >= text.Length())
                    {
                        break;
                    }
                    const char sign = text[position];
                    if (sign != '+' && sign != '-') { return false; }
                    ++position;
                    Int32 hoursPart = 0;
                    if (!ReadDigits(text, position, 2, 2, hoursPart)) { return false; }
                    if (position >= text.Length() || text[position] != ':') { return false; }
                    ++position;
                    Int32 minutesPart = 0;
                    if (!ReadDigits(text, position, 2, 2, minutesPart)) { return false; }
                    Int32 total = hoursPart * 60 + minutesPart;
                    if (sign == '-') { total = -total; }
                    state.offsetMinutes = total;
                    state.hasOffset = true;
                    break;
                }
                default:
                {
                    // 格式化时"小数全零"会把小数点一起省掉，所以解析时
                    // '.' 后面紧跟 F 段的话，这个点号是可选的
                    if (token == '.' && patternPosition < length && pattern[patternPosition] == 'F' &&
                        (position >= text.Length() || text[position] != '.'))
                    {
                        break;
                    }
                    // 其它字面量：必须逐字符相同
                    for (SizeType index = 0; index < run; ++index)
                    {
                        if (position >= text.Length() || text[position] != token)
                        {
                            return false;
                        }
                        ++position;
                    }
                    break;
                }
            }
        }

        if (position != text.Length())
        {
            return false;
        }

        // 日期字段必须齐全（不回退到"今天"，见文件头说明）；
        // TimeOnly 没有日期，落在 0001-01-01，交给调用方忽略。
        Int64 year = 1;
        Int32 month = 1;
        Int32 day = 1;
        if (allowsDate)
        {
            if (state.month < 0 || state.day < 0) { return false; }
            if (state.year >= 0) { year = state.year; }
            else if (state.twoDigitYear >= 0) { year = ExpandTwoDigitYear(state.twoDigitYear); }
            else { return false; }

            if (year < 1 || year > 9999) { return false; }
            if (state.month < 1 || state.month > 12) { return false; }
            if (state.day < 1 ||
                state.day > static_cast<Int32>(Implementation::DaysInMonth(year, static_cast<UInt32>(state.month))))
            {
                return false;
            }
            month = state.month;
            day = state.day;
        }

        Int32 hour = 0;
        if (state.hour >= 0)
        {
            hour = state.hour;
            if (state.hasAmPm) { return false; }
        }
        else if (state.hour12 >= 0)
        {
            if (state.hour12 < 1 || state.hour12 > 12) { return false; }
            hour = state.hour12 % 12;
            if (state.hasAmPm && state.pm) { hour += 12; }
        }
        if (hour < 0 || hour > 23) { return false; }

        const Int32 minute = state.minute < 0 ? 0 : state.minute;
        const Int32 second = state.second < 0 ? 0 : state.second;
        if (minute < 0 || minute > 59) { return false; }
        if (second < 0 || second > 59) { return false; }

        // 星期名必须与实际日期相符
        if (state.weekday >= 0)
        {
            const Int64 days = Implementation::DaysFromCivil(year, static_cast<UInt32>(state.month),
                                                            static_cast<UInt32>(state.day));
            Int64 actual = (days + 4) % 7;
            if (actual < 0) { actual += 7; }
            if (actual != state.weekday) { return false; }
        }

        result.year = year;
        result.month = month;
        result.day = day;
        result.hour = hour;
        result.minute = minute;
        result.second = second;
        result.fractionTicks = state.fraction;
        result.offsetMinutes = state.offsetMinutes;
        result.hasOffset = state.hasOffset;
        result.utc = state.utc;
        return true;
    }
    /// <summary>按格式串精确解析 DateTime（等价于 <c>ParseExact(Target::DateTime, ...)</c>）。</summary>
    /// <param name="text">待解析文本。</param>
    /// <param name="format">格式串。</param>
    /// <param name="result">输出：解析结果。</param>
    /// <returns>成功时为 true。</returns>
    [[nodiscard]] inline bool ParseDateTimeExact(StringView text, StringView format,
                                                 ParseResult& result) noexcept
    {
        return ParseExact(Target::DateTime, text, format, result);
    }
    // ========================================================================
    //  TimeSpan 精确解析
    // ========================================================================
    /// <summary>TimeSpan 精确解析结果（未展开成 tick，避免依赖 TimeSpan.h）。</summary>
    struct TimeSpanParseResult
    {
        /// <summary>字段 <c>days</c>：保存所属类型的状态。</summary>
        Int64 days = 0;            ///< 天数（非负）
        /// <summary>字段 <c>hours</c>：保存所属类型的状态。</summary>
        Int32 hours = 0;           ///< 小时（0..23）
        /// <summary>字段 <c>minutes</c>：保存所属类型的状态。</summary>
        Int32 minutes = 0;         ///< 分钟（0..59）
        /// <summary>字段 <c>seconds</c>：保存所属类型的状态。</summary>
        Int32 seconds = 0;         ///< 秒（0..59）
        /// <summary>字段 <c>fractionTicks</c>：保存所属类型的状态。</summary>
        Int64 fractionTicks = 0;   ///< 亚秒 tick（0..9,999,999）
        /// <summary>字段 <c>negative</c>：保存所属类型的状态。</summary>
        bool negative = false;     ///< 是否为负
    };

    /// <summary>TimeSpan.MaxValue 对应的整天数（10675199.02:48:05.4775807）。</summary>
    inline constexpr Int64 MaxTimeSpanDays = 10675199;

    /// <summary>TimeSpan 解析接受的空白字符。</summary>
    /// <param name="value">字符。</param>
    /// <returns>是空白时为 true。</returns>
    [[nodiscard]] inline bool IsTimeSpanSpace(char value) noexcept
    {
        return value == ' ' || value == '\t' || value == '\n' || value == '\r' ||
               value == '\v' || value == '\f';
    }

    /// <summary>跳过一串空白。</summary>
    /// <param name="text">输入。</param>
    /// <param name="position">输入输出：当前位置。</param>
    inline void SkipTimeSpanSpaces(StringView text, SizeType& position) noexcept
    {
        while (position < text.Length() && IsTimeSpanSpace(text[position]))
        {
            ++position;
        }
    }

    /// <summary>读 minDigits..maxDigits 位十进制数到 UInt64。</summary>
    /// <param name="text">输入。</param>
    /// <param name="position">输入输出：读取起点。</param>
    /// <param name="maxDigits">最多读几位。</param>
    /// <param name="minDigits">至少读几位。</param>
    /// <param name="value">输出：读到的数值。</param>
    /// <returns>读取成功时为 true。</returns>
    [[nodiscard]] inline bool ReadUnsignedDigits(StringView text, SizeType& position,
                                                 SizeType maxDigits, SizeType minDigits,
                                                 UInt64& value) noexcept
    {
        UInt64 accumulated = 0;
        SizeType count = 0;
        while (count < maxDigits && position < text.Length())
        {
            const char token = text[position];
            if (token < '0' || token > '9')
            {
                break;
            }
            accumulated = accumulated * 10 + static_cast<UInt64>(token - '0');
            ++position;
            ++count;
        }
        if (count < minDigits)
        {
            return false;
        }
        value = accumulated;
        return true;
    }

    /// <summary>
    /// 解析 <c>g</c> / <c>G</c> 标准格式。
    /// </summary>
    /// <param name="text">待解析文本。</param>
    /// <param name="strict">true 按 <c>G</c> 的严格规则，false 按 <c>g</c>。</param>
    /// <param name="result">输出：解析结果。</param>
    /// <returns>成功时为 true。</returns>
    /// <remarks>
    /// 两条实测出来的 .NET 口径：
    /// <list type="number">
    /// <item><c>g</c> 的段数决定语义：2 段 = h:m，3 段 = h:m:s，4 段 = d:h:m:s。
    ///   但 3 段时若首段 ≥ 24，.NET 会改按 d:h:m 解释（<c>"99:00:00"</c> 得到 99 天
    ///   而不是 99 小时），这是历史行为，这里照抄。</item>
    /// <item><c>G</c> 要求天段存在、时/分/秒各两位、小数段至少一位；
    ///   <c>g</c> 则允许 2 段、允许省略秒与小数。</item>
    /// </list>
    /// </remarks>
    [[nodiscard]] inline bool ParseTimeSpanGeneral(StringView text, bool strict,
                                                   TimeSpanParseResult& result) noexcept
    {
        SizeType position = 0;
        SkipTimeSpanSpaces(text, position);

        bool negative = false;
        if (position < text.Length() && text[position] == '-')
        {
            negative = true;
            ++position;
        }
        else if (position < text.Length() && text[position] == '+')
        {
            // 与 TimeSpan.Parse 一致：不接受前导 '+'
            return false;
        }

        UInt64 segments[4] = { 0, 0, 0, 0 };
        SizeType segmentCount = 0;
        while (true)
        {
            if (segmentCount >= 4)
            {
                return false;
            }
            const SizeType minDigits = (segmentCount == 0) ? 1u : (strict ? 2u : 1u);
            const SizeType maxDigits = (segmentCount == 0) ? 8u : 2u;
            UInt64 value = 0;
            if (!ReadUnsignedDigits(text, position, maxDigits, minDigits, value))
            {
                return false;
            }
            segments[segmentCount] = value;
            ++segmentCount;
            if (position >= text.Length() || text[position] != ':')
            {
                break;
            }
            ++position;
        }

        Int64 fraction = 0;
        if (position < text.Length() && text[position] == '.')
        {
            ++position;
            UInt64 value = 0;
            SizeType digits = 0;
            while (digits < 7 && position < text.Length() &&
                   text[position] >= '0' && text[position] <= '9')
            {
                value = value * 10 + static_cast<UInt64>(text[position] - '0');
                ++position;
                ++digits;
            }
            // 超过 7 位就是非法（"5:04:03.12345678" 应失败）
            if (position < text.Length() && text[position] >= '0' && text[position] <= '9')
            {
                return false;
            }
            // G 的小数段至少一位；g 允许 "." 后什么都不跟
            if (strict && digits == 0)
            {
                return false;
            }
            for (SizeType index = digits; index < 7; ++index)
            {
                value *= 10;
            }
            fraction = static_cast<Int64>(value);
        }
        else if (strict)
        {
            return false;
        }

        SkipTimeSpanSpaces(text, position);
        if (position != text.Length())
        {
            return false;
        }

        if (strict && segmentCount != 4)
        {
            return false;
        }
        if (segmentCount < 2)
        {
            return false;
        }

        Int64 days = 0;
        UInt64 hours = 0;
        UInt64 minutes = 0;
        UInt64 seconds = 0;
        if (segmentCount == 2)
        {
            hours = segments[0];
            minutes = segments[1];
        }
        else if (segmentCount == 3)
        {
            if (segments[0] <= 23)
            {
                hours = segments[0];
                minutes = segments[1];
                seconds = segments[2];
            }
            else
            {
                // .NET 的历史行为：3 段且首段 ≥ 24 时按 d:h:m 解释
                days = static_cast<Int64>(segments[0]);
                hours = segments[1];
                minutes = segments[2];
            }
        }
        else
        {
            days = static_cast<Int64>(segments[0]);
            hours = segments[1];
            minutes = segments[2];
            seconds = segments[3];
        }

        if (hours > 23 || minutes > 59 || seconds > 59)
        {
            return false;
        }
        if (days < 0 || days > MaxTimeSpanDays)
        {
            return false;
        }

        result.days = days;
        result.hours = static_cast<Int32>(hours);
        result.minutes = static_cast<Int32>(minutes);
        result.seconds = static_cast<Int32>(seconds);
        result.fractionTicks = fraction;
        result.negative = negative;
        return true;
    }

    /// <summary>
    /// 按自定义模式解析 TimeSpan。
    /// </summary>
    /// <param name="text">待解析文本。</param>
    /// <param name="pattern">已展开的自定义模式。</param>
    /// <param name="result">输出：解析结果。</param>
    /// <returns>成功时为 true。</returns>
    /// <remarks>
    /// TimeSpan 的自定义模式与 DateTime 差异很大，以下都按 .NET 实测实现：
    /// 只认小写 <c>d</c> / <c>h</c> / <c>m</c> / <c>s</c> / <c>f</c> / <c>F</c>；
    /// 单字符必须写成 <c>%d</c>；<b>任何未转义的字面量都非法</b>（<c>"hh:mm"</c>
    /// 直接失败，必须写 <c>"hh\:mm"</c>）；同一分量出现两次非法；
    /// <c>d</c> 最多 8 位、<c>h</c>/<c>m</c>/<c>s</c> 最多 2 位、<c>f</c>/<c>F</c> 最多 7 位；
    /// 不接受前后空白，也不接受负号（负号只能出现在标准格式里）。
    /// </remarks>
    [[nodiscard]] inline bool ParseTimeSpanCustom(StringView text, StringView pattern,
                                                  TimeSpanParseResult& result) noexcept
    {
        SizeType position = 0;
        SizeType patternPosition = 0;
        bool seenDay = false;
        bool seenHour = false;
        bool seenMinute = false;
        bool seenSecond = false;
        bool seenFraction = false;
        bool forceSingle = false;
        bool anySpecifier = false;

        while (patternPosition < pattern.Length())
        {
            const char token = pattern[patternPosition];
            if (token == '\'' || token == '"')
            {
                ++patternPosition;
                while (patternPosition < pattern.Length() && pattern[patternPosition] != token)
                {
                    if (position >= text.Length() || text[position] != pattern[patternPosition])
                    {
                        return false;
                    }
                    ++position;
                    ++patternPosition;
                }
                if (patternPosition >= pattern.Length())
                {
                    return false;   // 引号没有闭合
                }
                ++patternPosition;
                continue;
            }
            if (token == '\\')
            {
                ++patternPosition;
                if (patternPosition >= pattern.Length())
                {
                    return false;
                }
                if (position >= text.Length() || text[position] != pattern[patternPosition])
                {
                    return false;
                }
                ++position;
                ++patternPosition;
                continue;
            }
            if (token == '%')
            {
                ++patternPosition;
                if (patternPosition >= pattern.Length())
                {
                    return false;
                }
                forceSingle = true;
                continue;
            }

            SizeType run = 0;
            if (forceSingle)
            {
                forceSingle = false;
                run = 1;
                ++patternPosition;
            }
            else
            {
                run = CountRun(pattern, patternPosition);
            }
            anySpecifier = true;

            switch (token)
            {
                case 'd':
                {
                    if (seenDay) { return false; }
                    seenDay = true;
                    UInt64 value = 0;
                    const SizeType limit = (run == 1) ? 8u : run;
                    if (!ReadUnsignedDigits(text, position, limit, (run == 1) ? 1u : run, value))
                    {
                        return false;
                    }
                    if (value > static_cast<UInt64>(MaxTimeSpanDays))
                    {
                        return false;
                    }
                    result.days = static_cast<Int64>(value);
                    break;
                }
                case 'h':
                {
                    if (seenHour) { return false; }
                    seenHour = true;
                    Int32 value = 0;
                    if (!ReadDigits(text, position, 2, (run == 1) ? 1u : 2u, value))
                    {
                        return false;
                    }
                    if (value > 23) { return false; }
                    result.hours = value;
                    break;
                }
                case 'm':
                {
                    if (seenMinute) { return false; }
                    seenMinute = true;
                    Int32 value = 0;
                    if (!ReadDigits(text, position, 2, (run == 1) ? 1u : 2u, value))
                    {
                        return false;
                    }
                    if (value > 59) { return false; }
                    result.minutes = value;
                    break;
                }
                case 's':
                {
                    if (seenSecond) { return false; }
                    seenSecond = true;
                    Int32 value = 0;
                    if (!ReadDigits(text, position, 2, (run == 1) ? 1u : 2u, value))
                    {
                        return false;
                    }
                    if (value > 59) { return false; }
                    result.seconds = value;
                    break;
                }
                case 'f':
                {
                    if (seenFraction || run > 7) { return false; }
                    seenFraction = true;
                    UInt64 value = 0;
                    if (!ReadUnsignedDigits(text, position, run, run, value))
                    {
                        return false;
                    }
                    for (SizeType index = run; index < 7; ++index)
                    {
                        value *= 10;
                    }
                    result.fractionTicks = static_cast<Int64>(value);
                    break;
                }
                case 'F':
                {
                    if (seenFraction || run > 7) { return false; }
                    seenFraction = true;
                    UInt64 value = 0;
                    SizeType digits = 0;
                    while (digits < run && position < text.Length() &&
                           text[position] >= '0' && text[position] <= '9')
                    {
                        value = value * 10 + static_cast<UInt64>(text[position] - '0');
                        ++position;
                        ++digits;
                    }
                    for (SizeType index = digits; index < 7; ++index)
                    {
                        value *= 10;
                    }
                    result.fractionTicks = static_cast<Int64>(value);
                    break;
                }
                default:
                {
                    // TimeSpan 的自定义模式不接受任何未转义字面量
                    return false;
                }
            }
        }

        if (position != text.Length())
        {
            return false;
        }
        // 纯字面量的格式（"abc"、"::"）在 .NET 里对 TimeSpan 是非法的
        if (!anySpecifier)
        {
            return false;
        }
        return true;
    }

    /// <summary>
    /// 按自定义模式精确解析 TimeSpan。
    /// </summary>
    /// <param name="text">待解析文本。</param>
    /// <param name="format">格式串（调用方需先排除 <c>c</c> / <c>t</c> / <c>T</c> / <c>g</c> / <c>G</c>）。</param>
    /// <param name="result">输出：解析结果。</param>
    /// <returns>成功时为 true。</returns>
    [[nodiscard]] inline bool ParseTimeSpanExact(StringView text, StringView format,
                                                 TimeSpanParseResult& result) noexcept
    {
        if (format.Length() == 0)
        {
            return false;
        }
        if (format.Length() == 1)
        {
            if (format[0] == 'g')
            {
                return ParseTimeSpanGeneral(text, false, result);
            }
            if (format[0] == 'G')
            {
                return ParseTimeSpanGeneral(text, true, result);
            }
            // 单字符只允许 c / t / T / g / G，其余一律非法（与 ToString 一致）
            return false;
        }
        return ParseTimeSpanCustom(text, format, result);
    }

}  // namespace ASL::Time::DateTimeExactParseDetail
