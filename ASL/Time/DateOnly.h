#pragma once

// ============================================================================
//  ASL/Time/DateOnly.h
//  DateOnly / TimeOnly —— 对应 System.DateOnly / System.TimeOnly（.NET 6+）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. DateOnly 内部只存"日序号"（DayNumber = 自 0001-01-01 起的天数），
//     与 .NET 的定义完全一致，因此 DayNumber 可以跨实现互通；
//     年/月/日由 Hinnant 的 civil 算法即时换算，无查表。
//  2. TimeOnly 内部存"自午夜起的 tick 数"（0 ≤ ticks < TicksPerDay），
//     与 .NET 一致；精度仍是 100 ns。
//  3. 两者都不带时区（DateTimeKind 只在与 DateTime 互转时由调用方指定），
//     这是它们存在的意义：日期就是日期，不该被时区偏移污染。
//  4. ToString(StringView) / TryFormat 支持 .NET 标准格式（d / D / O / t / T ...）
//     与自定义格式串（yyyy-MM-dd / HH:mm:ss.fff ...），默认固定
//     InvariantCulture；实现见 DateTimeFormat.h。
// ============================================================================

#include "DateTime.h"
#include "DateTimeFormat.h"
#include "TimeSpan.h"
#include "../Runtime/Exceptions.h"
#include "../Collections/Span.h"

namespace ASL::Time
{

    /// <summary>
    /// 日期/时间解析共用的字符级助手：按索引裁剪空白、计算 C 字符串长度。
    /// </summary>
    /// <remarks>
    /// 放在这里而不是各自类里，是为了让 DateOnly 与 TimeOnly 走同一套空白口径，
    /// 也避免解析路径为了 Trim 构造临时 <see cref="String"/>。
    /// </remarks>
    struct DateTimeParseDetail
    {
        /// <summary>解析时视为空白的字符。</summary>
        /// <param name="value">待判断字符。</param>
        /// <returns>是空白时为 true。</returns>
        [[nodiscard]] static bool IsSpace(char value) noexcept
        {
            return value == ' ' || value == '\t' || value == '\r' || value == '\n'
                || value == '\v' || value == '\f';
        }

        /// <summary>计算 C 字符串长度。</summary>
        /// <param name="text">以 '\0' 结尾的文本。</param>
        /// <returns>字符数。</returns>
        [[nodiscard]] static SizeType Length(const char* text) noexcept
        {
            SizeType length = 0;
            while (text[length] != '\0') { ++length; }
            return length;
        }

        /// <summary>按索引裁剪首尾空白，返回裁剪后的区间。</summary>
        /// <param name="data">文本起始位置，至少 <paramref name="length"/> 字节可读。</param>
        /// <param name="length">待裁剪的字符数（不需要以 '\0' 结尾）。</param>
        /// <param name="begin">输出：裁剪后区间在 <paramref name="data"/> 中的起始下标。</param>
        /// <param name="count">输出：裁剪后的字符数；全为空白时为 0。</param>
        /// <remarks>
        /// 不做任何缓冲区拷贝，只回写两个下标，供解析器直接切片使用；
        /// 空白集合与 <see cref="IsSpace"/> 一致（不含垂直制表之外的其他 Unicode 空白）。
        /// </remarks>
        static void Trim(const char* data, SizeType length, SizeType& begin, SizeType& count) noexcept
        {
            begin = 0;
            SizeType end = length;
            while (begin < end && IsSpace(data[begin])) { ++begin; }
            while (end > begin && IsSpace(data[end - 1])) { --end; }
            count = end - begin;
        }
    };

    class TimeOnly;

    // ========================================================================
    //  DateOnly
    // ========================================================================
    class DateOnly
    {
    public:
        /// <summary>0001-01-01 的日序号</summary>
        /// <remarks>
        /// 数值 719162 即 1970-01-01 相对 0001-01-01 的天数，是本实现中
        /// <c>dayNumber</c> 的零点：默认构造、<see cref="FromDateTime"/> 与
        /// 与 .NET 互转时都以它为基准，改动会破坏跨实现兼容。
        /// </remarks>
        static constexpr Int32 DayNumberFromEpoch = 719162;

    private:
        Int32 dayNumber;   // 自 0001-01-01 起的天数

        /// <summary>由已算好的日序号直接构造，跳过年月日校验（内部快速路径）。</summary>
        /// <param name="number">自 0001-01-01 起的天数，合法区间为 0 ~ <c>3652058</c>；越界不会报错，但换算出的年月日无意义。</param>
        constexpr explicit DateOnly(Int32 number) noexcept
            : dayNumber(number)
        {}

    public:
        /// <summary>默认构造为 1970-01-01（Unix 纪元）。</summary>
        /// <remarks>
        /// 与 .NET 的 <c>default(DateOnly)</c>（0001-01-01）**不同**：这里选 1970-01-01
        /// 是为了让零值在日志与 JSON 中更易识别。需要 .NET 语义请显式写 <c>MinValue()</c>。
        /// </remarks>
        constexpr DateOnly() noexcept
            : dayNumber(DayNumberFromEpoch)   // 1970-01-01
        {}

        /// <summary>由公历年月日构造（对应 .NET 的 DateOnly(int, int, int)）。</summary>
        /// <param name="year">公历年，1 ~ 9999；超出范围不会单独报错，而是随日序号一起越界。</param>
        /// <param name="month">公历月，1 ~ 12。</param>
        /// <param name="day">当月第几天，1 ~ 该月实际天数（闰年 2 月为 29）。</param>
        /// <remarks>
        /// 任一分量非法时抛 <c>ArgumentOutOfRangeException</c>，参数名固定为 <c>"day"</c>
        /// （即使错在月份），排查时以异常消息为准。
        /// </remarks>
        DateOnly(Int32 year, Int32 month, Int32 day)
            : dayNumber(static_cast<Int32>(Implementation::DaysFromCivil(year,
                                                                        static_cast<UInt32>(month),
                                                                        static_cast<UInt32>(day)) +
                                           DayNumberFromEpoch))
        {
            if (month < 1 || month > 12 || day < 1 ||
                static_cast<UInt32>(day) > Implementation::DaysInMonth(year, static_cast<UInt32>(month)))
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("day");
            }
        }

        // --------------------------------------------------------------------
        // 工厂
        // --------------------------------------------------------------------
        /// <summary>用日序号构造日期（对应 .NET 的 DateOnly.FromDayNumber）。</summary>
        /// <param name="number">自 0001-01-01 起的天数，正常区间 0 ~ <c>3652058</c>。</param>
        /// <returns>对应的日期；越界值被原样接受而不抛异常。</returns>
        /// <remarks>
        /// 便于从 .NET 序列化的 DayNumber、或自算的天数差还原日期；
        /// 由于不校验，越界后 <c>Year()</c> / <c>Month()</c> 的结果没有意义，
        /// 处理外部输入时应先用 <c>0 &lt;= number &amp;&amp; number &lt;= 3652058</c> 过滤。
        /// </remarks>
        [[nodiscard]] static constexpr DateOnly FromDayNumber(Int32 number) noexcept
        {
            return DateOnly(number);
        }

        /// <summary>取 <see cref="DateTime"/> 的日期部分，丢弃时刻。</summary>
        /// <param name="value">来源时间；其 <c>Kind</c>（Local/Utc/Unspecified）被忽略，不做时区换算。</param>
        /// <returns>与 <paramref name="value"/> 同日期的 DateOnly。</returns>
        /// <remarks>纯截断而非四舍五入：23:59:59 仍属于当天；负数 tick 不存在，故无需处理借位。</remarks>
        [[nodiscard]] static DateOnly FromDateTime(const DateTime& value) noexcept
        {
            return DateOnly(static_cast<Int32>(value.Ticks() / TimeSpan::TicksPerDay) + DayNumberFromEpoch);
        }

        /// <summary>可表示的最小日期 0001-01-01。</summary>
        /// <returns>日序号为 0 的日期。</returns>
        [[nodiscard]] static DateOnly MinValue() noexcept { return DateOnly(0); }
        /// <summary>可表示的最大日期 9999-12-31。</summary>
        /// <returns>日序号为 3652058 的日期。</returns>
        [[nodiscard]] static DateOnly MaxValue() noexcept { return DateOnly(3652058); }

        /// <summary>取本机当前日期（对应 .NET 的 DateOnly.Today）。</summary>
        /// <returns>本地时区下的"今天"；与 <c>UtcNow</c> 的日期可能相差一天。</returns>
        /// <remarks>依赖系统时钟与本地时区设置，不适合做跨时区一致性的判定；需要 UTC 日期请用 <c>FromDateTime(DateTime::UtcNow())</c>。</remarks>
        [[nodiscard]] static DateOnly Today() noexcept
        {
            return FromDateTime(DateTime::Now());
        }

        // --------------------------------------------------------------------
        // 属性
        // --------------------------------------------------------------------
        /// <summary>取日序号（与 .NET 的 DayNumber 同义，可互操作）。</summary>
        /// <returns>自 0001-01-01 起的天数，正常范围 0 ~ 3652058；默认构造为 719162。</returns>
        [[nodiscard]] constexpr Int32 DayNumber() const noexcept { return dayNumber; }

        /// <summary>取公历年。</summary>
        /// <returns>1 ~ 9999 的年份；日序号越界时结果无意义。</returns>
        /// <remarks>由 civil 算法即时反算，无查表也无缓存；单次调用为常数时间但比直接读字段贵。</remarks>
        [[nodiscard]] Int64 Year() const noexcept
        {
            Int64 year = 0;
            UInt32 month = 0;
            UInt32 day = 0;
            Implementation::CivilFromDays(static_cast<Int64>(dayNumber) - DayNumberFromEpoch, year, month, day);
            return year;
        }

        /// <summary>取公历月。</summary>
        /// <returns>1 ~ 12；日序号越界时结果无意义。</returns>
        [[nodiscard]] UInt32 Month() const noexcept
        {
            Int64 year = 0;
            UInt32 month = 0;
            UInt32 day = 0;
            Implementation::CivilFromDays(static_cast<Int64>(dayNumber) - DayNumberFromEpoch, year, month, day);
            return month;
        }

        /// <summary>取当月第几天。</summary>
        /// <returns>1 ~ 31（随月份与闰年变化）；日序号越界时结果无意义。</returns>
        [[nodiscard]] UInt32 Day() const noexcept
        {
            Int64 year = 0;
            UInt32 month = 0;
            UInt32 day = 0;
            Implementation::CivilFromDays(static_cast<Int64>(dayNumber) - DayNumberFromEpoch, year, month, day);
            return day;
        }

        /// <summary>与 .NET 一致：0001-01-01 是 Monday</summary>
        /// <returns>星期几；由 <c>(dayNumber + 1) % 7</c> 得到，与 .NET 的 <c>DayOfWeek</c> 编号一致（Sunday = 0）。</returns>
        [[nodiscard]] DayOfWeek Weekday() const noexcept
        {
            return static_cast<DayOfWeek>((dayNumber + 1) % 7);
        }

        /// <summary>取一年中的第几天。</summary>
        /// <returns>1 ~ 365（闰年 366）；1 月 1 日返回 1。</returns>
        /// <remarks>为 1 基而非 0 基，与 .NET 的 DayOfYear 一致；内部会先反算年份再求年初日序号。</remarks>
        [[nodiscard]] Int32 DayOfYear() const noexcept
        {
            Int64 year = 0;
            UInt32 month = 0;
            UInt32 day = 0;
            Implementation::CivilFromDays(static_cast<Int64>(dayNumber) - DayNumberFromEpoch, year, month, day);
            Int64 startOfYear = Implementation::DaysFromCivil(year, 1, 1);
            Int64 current = static_cast<Int64>(dayNumber) - DayNumberFromEpoch;
            return static_cast<Int32>(current - startOfYear + 1);
        }

        /// <summary>判断本年是否为闰年。</summary>
        /// <returns>该日期所在年份是闰年（2 月 29 天）时为 true。</returns>
        [[nodiscard]] bool IsLeapYear() const noexcept
        {
            return Implementation::IsLeapYear(Year());
        }

        // --------------------------------------------------------------------
        // 运算
        // --------------------------------------------------------------------
        /// <summary>按天平移（对应 .NET 的 AddDays）。</summary>
        /// <param name="value">偏移天数，可为负；整数天，不含时分秒。</param>
        /// <returns>平移后的日期。</returns>
        /// <remarks>
        /// 只做整数加法，**不检查溢出也不检查 1 ~ 9999 边界**，越界结果需要调用方自行约束；
        /// 与 .NET 不同（.NET 越界抛 <c>ArgumentOutOfRangeException</c>）。
        /// </remarks>
        [[nodiscard]] DateOnly AddDays(Int32 value) const noexcept
        {
            return DateOnly(dayNumber + value);
        }

        /// <summary>按月平移，月末日自动收敛（对应 .NET 的 AddMonths）。</summary>
        /// <param name="value">偏移月数，可为负；0 返回同一天。</param>
        /// <returns>平移后的日期；若原日期在该月不存在（如 1-31 加 1 个月），取该月最后一天。</returns>
        /// <remarks>
        /// 先换算成"总月序"再拆回年月，因此跨年、负向平移都正确；边界钳制只作用于"日"，
        /// 不校验结果年份是否仍在 1 ~ 9999 内。
        /// </remarks>
        [[nodiscard]] DateOnly AddMonths(Int32 value) const noexcept
        {
            Int64 year = Year();
            Int32 totalMonths = static_cast<Int32>(year) * 12 + static_cast<Int32>(Month()) - 1 + value;
            Int64 newYear = totalMonths / 12;
            Int32 newMonth = totalMonths % 12;
            if (newMonth < 0)
            {
                newMonth += 12;
                --newYear;
            }
            UInt32 day = Day();
            UInt32 limit = Implementation::DaysInMonth(newYear, static_cast<UInt32>(newMonth + 1));
            if (day > limit)
            {
                day = limit;
            }
            return DateOnly(static_cast<Int32>(newYear), newMonth + 1, static_cast<Int32>(day));
        }

        /// <summary>按年平移（等价于 <c>AddMonths(value * 12)</c>）。</summary>
        /// <param name="value">偏移年数，可为负；闰日 2-29 落到平年会收敛为 2-28。</param>
        /// <returns>平移后的日期。</returns>
        /// <remarks><paramref name="value"/> 绝对值过大时 <c>value * 12</c> 可能溢出 Int32，需调用方保证范围合理。</remarks>
        [[nodiscard]] DateOnly AddYears(Int32 value) const noexcept
        {
            return AddMonths(value * 12);
        }

        /// <summary>与另一日期相差的天数（this - other）</summary>
        /// <param name="other">被减日期。</param>
        /// <returns>正数表示 <c>this</c> 更晚，负数表示更早，0 表示同一天。</returns>
        /// <remarks>只做日序号相减，不受时区或夏令时影响；结果范围可覆盖整个 Int32。</remarks>
        [[nodiscard]] constexpr Int32 DaysSince(const DateOnly& other) const noexcept
        {
            return dayNumber - other.dayNumber;
        }

        /// <summary>与本日的某个时刻组合成 <see cref="DateTime"/>。</summary>
        /// <param name="time">当天的时刻（不含日期）。</param>
        /// <returns><c>Kind</c> 为 <c>Unspecified</c> 的 DateTime。</returns>
        /// <remarks>不做时区换算；与 .NET 的 <c>DateOnly.ToDateTime(TimeOnly)</c> 一致。</remarks>
        [[nodiscard]] DateTime ToDateTime(TimeOnly time) const noexcept;
        /// <summary>与本日的某个时刻组合成 <see cref="DateTime"/>，并显式指定 <c>Kind</c>。</summary>
        /// <param name="time">当天的时刻（不含日期）。</param>
        /// <param name="kind">写入结果的 <see cref="DateTimeKind"/>，只做标注，不做偏移换算。</param>
        /// <returns>日期取自本对象、时刻取自 <paramref name="time"/> 的 DateTime。</returns>
        /// <remarks>传入 <c>Local</c>/<c>Utc</c> 不会改变 tick 数值，仅影响后续格式化与比较语义。</remarks>
        [[nodiscard]] DateTime ToDateTime(TimeOnly time, DateTimeKind kind) const noexcept;

        // --------------------------------------------------------------------
        // 比较
        // --------------------------------------------------------------------
        /// <summary>按时间先后比较两个日期。</summary>
        /// <param name="other">对比对象。</param>
        /// <returns>本对象更早为 -1，更晚为 1，同日为 0。</returns>
        /// <remarks>直接比较日序号，等价于比较年月日；可用于排序与 <c>std::set</c> 类容器。</remarks>
        [[nodiscard]] constexpr Int32 CompareTo(const DateOnly& other) const noexcept
        {
            return dayNumber < other.dayNumber ? -1 : (dayNumber > other.dayNumber ? 1 : 0);
        }

        /// <summary>判断是否为同一日期。</summary>
        /// <param name="other">对比对象。</param>
        /// <returns>日序号相同时为 true。</returns>
        [[nodiscard]] constexpr bool Equals(const DateOnly& other) const noexcept
        {
            return dayNumber == other.dayNumber;
        }

        /// <summary>取哈希值，供哈希容器使用。</summary>
        /// <returns>日序号按 32 位无符号重解释后的值；负数日序号会回绕成很大的数。</returns>
        /// <remarks>与 <see cref="Equals"/> 自洽：同日期必同哈希；不承诺与 .NET 的 GetHashCode 相同。</remarks>
        [[nodiscard]] constexpr SizeType GetHashCode() const noexcept
        {
            return static_cast<SizeType>(static_cast<UInt32>(dayNumber));
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator==(const DateOnly& other) const noexcept { return Equals(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator!=(const DateOnly& other) const noexcept { return !Equals(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator<(const DateOnly& other) const noexcept { return dayNumber < other.dayNumber; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator>(const DateOnly& other) const noexcept { return dayNumber > other.dayNumber; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator<=(const DateOnly& other) const noexcept { return dayNumber <= other.dayNumber; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator>=(const DateOnly& other) const noexcept { return dayNumber >= other.dayNumber; }

        // --------------------------------------------------------------------
        // 文本（yyyy-MM-dd）
        // --------------------------------------------------------------------
        /// <summary>输出固定 <c>yyyy-MM-dd</c> 形式（对应 .NET 的默认 "d" 短日期）。</summary>
        /// <returns>如 <c>2024-03-07</c>；年份固定补足 4 位，月日固定 2 位。</returns>
        /// <remarks>与文化无关（等价 InvariantCulture），适合做键、日志与文件名；需要其他排布请用带格式串的重载。</remarks>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            Int64 year = Year();
            for (Int32 divisor = 1000; divisor >= 1; divisor /= 10)
            {
                builder.Append(static_cast<char>('0' + (year / divisor) % 10));
            }
            builder.Append('-');
            UInt32 month = Month();
            builder.Append(static_cast<char>('0' + month / 10));
            builder.Append(static_cast<char>('0' + month % 10));
            builder.Append('-');
            UInt32 day = Day();
            builder.Append(static_cast<char>('0' + day / 10));
            builder.Append(static_cast<char>('0' + day % 10));
            return builder.ToStringMove();
        }

        /// <summary>按 .NET 标准/自定义格式串输出（InvariantCulture，详见 DateTimeFormat.h）。</summary>
        /// <param name="format">格式串，例如 "d" / "D" / "O" / "yyyy-MM-dd"。</param>
        /// <returns>格式化后的字符串。</returns>
        /// <remarks>格式串非法或含时间/偏移说明符时抛 <c>FormatException</c>；实现先写入栈上缓冲，无堆分配。</remarks>
        [[nodiscard]] String ToString(StringView format) const
        {
            DateTimeFormatDetail::FormatBuffer buffer;
            if (!DateTimeFormatDetail::FormatDate(
                    buffer, format, Year(), static_cast<Int32>(Month()),
                    static_cast<Int32>(Day()), static_cast<Int32>(Weekday())))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return String(buffer.Data(), buffer.Length());
        }

        /// <summary>把格式化结果写入调用方缓冲区；空间不足或格式非法时返回 false。</summary>
        /// <param name="destination">目标字符视图。</param>
        /// <param name="written">输出：实际写入字符数。</param>
        /// <param name="format">格式串。</param>
        /// <returns>成功时为 true。</returns>
        /// <remarks>
        /// 失败时 <paramref name="written"/> 被置 0，<paramref name="destination"/> 内容不保证可用；
        /// <c>noexcept</c>，因此可直接用在不可抛异常的格式化路径上。
        /// </remarks>
        [[nodiscard]] bool TryFormat(Collections::Span<char> destination, SizeType& written,
                                     StringView format) const noexcept
        {
            DateTimeFormatDetail::FormatBuffer buffer;
            if (!DateTimeFormatDetail::FormatDate(
                    buffer, format, Year(), static_cast<Int32>(Month()),
                    static_cast<Int32>(Day()), static_cast<Int32>(Weekday())))
            {
                written = 0;
                return false;
            }
            return DateTimeFormatDetail::TryCopyTo(buffer, destination, written);
        }

        /// <summary>
        /// 按格式串精确解析（对应 .NET 的 <c>DateOnly.TryParseExact</c>）。
        /// </summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="format">格式串，标准单字符或自定义模式。</param>
        /// <param name="out">输出：解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        /// <remarks>
        /// 年月日必须全部出现（本库不读系统时钟，不做"缺项补今天"）。
        /// 出现任何时间或偏移说明符都判失败——与 <c>ToString(format)</c> 的接受集对称。
        /// </remarks>
        [[nodiscard]] static bool TryParseExact(StringView text, StringView format,
                                                DateOnly& out) noexcept
        {
            DateTimeExactParseDetail::ParseResult parsed;
            if (!DateTimeExactParseDetail::ParseExact(
                    DateTimeFormatDetail::Target::DateOnly, text, format, parsed))
            {
                return false;
            }
            const Int64 days = Implementation::DaysFromCivil(
                parsed.year, static_cast<UInt32>(parsed.month), static_cast<UInt32>(parsed.day));
            const Int64 dayNumber = days + DayNumberFromEpoch;
            if (dayNumber < 0 || dayNumber > 3652058)
            {
                return false;
            }
            out = FromDayNumber(static_cast<Int32>(dayNumber));
            return true;
        }

        /// <summary>按格式串精确解析，失败抛 <c>Runtime::FormatException</c>。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="format">格式串。</param>
        /// <returns>解析结果。</returns>
        /// <remarks>属于"输入不可信就用 Try 版本"的包装：任何不符合格式或日期非法都会抛异常。</remarks>
        [[nodiscard]] static DateOnly ParseExact(StringView text, StringView format)
        {
            DateOnly value;
            if (!TryParseExact(text, format, value))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return value;
        }

        /// <summary>解析 <c>"YYYY-MM-DD"</c>（<see cref="String"/> 版），失败抛 <c>FormatException</c>。</summary>
        /// <param name="text">待解析文本。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static DateOnly Parse(const String& text)
        {
            DateOnly result;
            if (!TryParse(text, result))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return result;
        }

        /// <summary>解析 "YYYY-MM-DD"（C 字符串版，不构造 <see cref="String"/>）。</summary>
        /// <param name="text">以 '\0' 结尾的日期文本。</param>
        /// <returns>解析结果。</returns>
        /// <remarks><paramref name="text"/> 为 nullptr 时抛 <c>FormatException</c>（而非崩溃）。</remarks>
        [[nodiscard]] static DateOnly Parse(const char* text)
        {
            DateOnly result;
            if (!TryParse(text, result))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return result;
        }

        /// <summary>解析 "YYYY-MM-DD"（视图版，零拷贝）。</summary>
        /// <param name="text">日期视图。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static DateOnly Parse(StringView text)
        {
            DateOnly result;
            if (!TryParse(text, result))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return result;
        }

        /// <summary>解析 "YYYY-MM-DD"（指针 + 长度版，零拷贝；失败抛 FormatException）。</summary>
        /// <param name="data">文本起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static DateOnly Parse(const char* data, SizeType length)
        {
            DateOnly result;
            if (!TryParse(data, length, result))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return result;
        }

        /// <summary>解析 <c>"YYYY-MM-DD"</c>（<see cref="String"/> 版），失败不抛异常。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="result">输出：解析结果；失败时保持不变。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParse(const String& text, DateOnly& result)
        {
            return TryParse(text.Data(), text.Length(), result);
        }

        /// <summary>解析 "YYYY-MM-DD"（C 字符串版）。</summary>
        /// <param name="text">以 '\0' 结尾的日期文本。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        /// <remarks><paramref name="text"/> 为 nullptr 时返回 false，不抛异常。</remarks>
        [[nodiscard]] static bool TryParse(const char* text, DateOnly& result)
        {
            return text == nullptr ? false : TryParse(text, StdLength(text), result);
        }

        /// <summary>解析 "YYYY-MM-DD"（视图版，零拷贝）。</summary>
        /// <param name="text">日期视图。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParse(StringView text, DateOnly& result)
        {
            return TryParse(text.Data(), text.Length(), result);
        }

        /// <summary>
        /// 指针 + 长度核心：按索引裁剪空白，不再 Trim 出临时串。
        /// </summary>
        /// <param name="data">文本起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        /// <remarks>
        /// 接受的最短长度为 8，但真正读到的位置是 0~3（年）、5~6（月）、8~9（日），
        /// 因此长度为 8 或 9 的输入必然失败。<c>text[4]</c> 与 <c>text[7]</c> 的
        /// 分隔符**不做校验**（任意字符均可），末尾多余字符也会被忽略；
        /// 严格校验请改用 <see cref="TryParseExact(StringView, StringView, DateOnly&amp;)"/>。
        /// </remarks>
        [[nodiscard]] static bool TryParse(const char* data, SizeType length, DateOnly& result)
        {
            if (data == nullptr)
            {
                return false;
            }
            SizeType begin = 0;
            SizeType end = length;
            while (begin < end && IsParseSpace(data[begin])) { ++begin; }
            while (end > begin && IsParseSpace(data[end - 1])) { --end; }
            const char* text = data + begin;
            const SizeType count = end - begin;
            if (count < 8)
            {
                return false;
            }
            const Int32 year = ParseFixed(text, count, 0, 4);
            const Int32 month = ParseFixed(text, count, 5, 2);
            const Int32 day = ParseFixed(text, count, 8, 2);
            if (year < 1 || month < 1 || month > 12 || day < 1 || day > 31)
            {
                return false;
            }
            if (static_cast<UInt32>(day) > Implementation::DaysInMonth(year, static_cast<UInt32>(month)))
            {
                return false;
            }
            result = DateOnly(year, month, day);
            return true;
        }

    private:
        /// <summary>解析时视为空白的字符。</summary>
        /// <param name="value">待判断字符。</param>
        /// <returns>是空白时为 true。</returns>
        /// <remarks>转发到 <see cref="DateTimeParseDetail::IsSpace"/>，保证与 TimeOnly 的裁剪口径一致。</remarks>
        [[nodiscard]] static bool IsParseSpace(char value) noexcept
        {
            return DateTimeParseDetail::IsSpace(value);
        }

        /// <summary>计算 C 字符串长度（避免依赖 &lt;cstring&gt; 的可见性）。</summary>
        /// <param name="text">以 '\0' 结尾的文本。</param>
        /// <returns>字符数。</returns>
        [[nodiscard]] static SizeType StdLength(const char* text) noexcept
        {
            return DateTimeParseDetail::Length(text);
        }

        /// <summary>读取固定宽度的十进制数字段。</summary>
        /// <param name="text">文本起始位置。</param>
        /// <param name="textLength">文本总长度，用于越界检查。</param>
        /// <param name="offset">字段起始下标。</param>
        /// <param name="count">字段宽度（位数）。</param>
        /// <returns>解析出的非负整数；越界、出现非数字字符、或 4 位年份以 '-' 开头时返回 -1。</returns>
        [[nodiscard]] static Int32 ParseFixed(const char* text, SizeType textLength,
                                              SizeType offset, SizeType count)
        {
            if (offset + count > textLength)
            {
                return -1;
            }
            Int32 value = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                char character = text[offset + i];
                if (i == 0 && count == 4 && character == '-')
                {
                    return -1;
                }
                if (character < '0' || character > '9')
                {
                    // 允许负号出现在最前面（公元前年份用不到，直接拒绝）
                    return -1;
                }
                value = value * 10 + (character - '0');
            }
            return value;
        }
    };

    // ========================================================================
    //  TimeOnly
    // ========================================================================
    /// <summary>类型 <c>TimeOnly</c>：职责与用法见下列公开成员。</summary>
    class TimeOnly
    {
    public:
        /// <summary>一小时的 tick 数（3600 亿），与 <see cref="TimeSpan"/> 共用同一常量。</summary>
        static constexpr Int64 TicksPerHour = TimeSpan::TicksPerHour;
        /// <summary>一分钟的 tick 数（60 亿）。</summary>
        static constexpr Int64 TicksPerMinute = TimeSpan::TicksPerMinute;
        /// <summary>一秒的 tick 数（1000 万），即 1 tick = 100 ns。</summary>
        static constexpr Int64 TicksPerSecond = TimeSpan::TicksPerSecond;
        /// <summary>一毫秒的 tick 数（1 万）。</summary>
        static constexpr Int64 TicksPerMillisecond = TimeSpan::TicksPerMillisecond;

    private:
        Int64 ticks;   // 自午夜起，0 ≤ ticks < TicksPerDay

        /// <summary>由已算好的 tick 数直接构造，跳过范围校验（内部快速路径）。</summary>
        /// <param name="tickCount">自午夜起的 tick 数，合法区间为 0 ~ <c>TicksPerDay - 1</c>；越界不报错，但时分秒字段会失真。</param>
        constexpr explicit TimeOnly(Int64 tickCount) noexcept
            : ticks(tickCount)
        {}

    public:
        /// <summary>默认构造为 00:00:00.000（午夜），与 .NET 的 <c>default(TimeOnly)</c> 一致。</summary>
        constexpr TimeOnly() noexcept
            : ticks(0)
        {}

        /// <summary>由时、分构造（对应 .NET 的 TimeOnly(int, int)），秒与毫秒为 0。</summary>
        /// <param name="hour">小时，0 ~ 23。</param>
        /// <param name="minute">分钟，0 ~ 59。</param>
        /// <remarks>任一分量越界抛 <c>ArgumentOutOfRangeException</c>，参数名指向越界的那一个。</remarks>
        TimeOnly(Int32 hour, Int32 minute)
            : ticks(Validate(hour, minute, 0) * TicksPerHour + static_cast<Int64>(minute) * TicksPerMinute)
        {}

        /// <summary>由时、分、秒构造，毫秒为 0。</summary>
        /// <param name="hour">小时，0 ~ 23。</param>
        /// <param name="minute">分钟，0 ~ 59。</param>
        /// <param name="second">秒，0 ~ 59（不支持闰秒 60）。</param>
        TimeOnly(Int32 hour, Int32 minute, Int32 second)
            : TimeOnly(hour, minute, second, 0)
        {}

        /// <summary>由时、分、秒、毫秒构造（最完整的显式构造）。</summary>
        /// <param name="hour">小时，0 ~ 23。</param>
        /// <param name="minute">分钟，0 ~ 59。</param>
        /// <param name="second">秒，0 ~ 59（不支持闰秒 60）。</param>
        /// <param name="millisecond">毫秒，0 ~ 999；更细的精度请用 <see cref="FromTicks"/>。</param>
        /// <remarks>任一分量越界抛 <c>ArgumentOutOfRangeException</c>；构造后 ticks 必然小于一天的 tick 数。</remarks>
        TimeOnly(Int32 hour, Int32 minute, Int32 second, Int32 millisecond)
            : ticks(Validate(hour, minute, second) * TicksPerHour +
                    static_cast<Int64>(minute) * TicksPerMinute +
                    static_cast<Int64>(second) * TicksPerSecond +
                    static_cast<Int64>(millisecond) * TicksPerMillisecond)
        {
            if (millisecond < 0 || millisecond > 999)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("millisecond");
            }
            if (ticks >= TimeSpan::TicksPerDay)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("hour");
            }
        }

        // --------------------------------------------------------------------
        // 工厂
        // --------------------------------------------------------------------
        /// <summary>用自午夜起的 tick 数构造时刻。</summary>
        /// <param name="tickCount">tick 数（1 tick = 100 ns），正常区间 0 ~ <c>TicksPerDay - 1</c>。</param>
        /// <returns>对应的时刻；越界值被原样接受而不抛异常。</returns>
        /// <remarks>
        /// 与 .NET 的 <c>TimeOnly.FromTimeSpan</c> 不同，这里不做校验，用于序列化还原等已知合法的场合；
        /// 处理外部输入请改用会校验的 <see cref="FromTimeSpan"/>。
        /// </remarks>
        [[nodiscard]] static constexpr TimeOnly FromTicks(Int64 tickCount) noexcept
        {
            return TimeOnly(tickCount);
        }

        /// <summary>用 <see cref="TimeSpan"/> 构造时刻（对应 .NET 的 TimeOnly.FromTimeSpan）。</summary>
        /// <param name="value">时长；必须落在 [0, 1 天) 内，表示自午夜起的偏移。</param>
        /// <returns>对应的时刻。</returns>
        /// <remarks>负数或 ≥ 1 天时抛 <c>ArgumentOutOfRangeException</c>（参数名 <c>"value"</c>），不做取模归一。</remarks>
        [[nodiscard]] static TimeOnly FromTimeSpan(const TimeSpan& value)
        {
            Int64 value2 = value.Ticks();
            if (value2 < 0 || value2 >= TimeSpan::TicksPerDay)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("value");
            }
            return TimeOnly(value2);
        }

        /// <summary>取 <see cref="DateTime"/> 的时刻部分，丢弃日期。</summary>
        /// <param name="value">来源时间；其 <c>Kind</c> 被忽略，不做时区换算。</param>
        /// <returns>同一天内的时刻；毫秒以下的精度完整保留。</returns>
        [[nodiscard]] static TimeOnly FromDateTime(const DateTime& value) noexcept
        {
            return TimeOnly(value.Ticks() % TimeSpan::TicksPerDay);
        }

        /// <summary>最小可表示时刻 00:00:00.0000000。</summary>
        /// <returns>tick 数为 0 的时刻。</returns>
        [[nodiscard]] static constexpr TimeOnly MinValue() noexcept { return TimeOnly(0); }
        /// <summary>最大可表示时刻 23:59:59.9999999。</summary>
        /// <returns>tick 数为 <c>TicksPerDay - 1</c> 的时刻（比次日零点少 1 tick）。</returns>
        [[nodiscard]] static constexpr TimeOnly MaxValue() noexcept { return TimeOnly(TimeSpan::TicksPerDay - 1); }

        // --------------------------------------------------------------------
        // 属性
        // --------------------------------------------------------------------
        /// <summary>取自午夜起的 tick 数。</summary>
        /// <returns>0 ~ <c>TicksPerDay - 1</c>（1 tick = 100 ns）；可用于序列化或与其他时间类型互转。</returns>
        [[nodiscard]] constexpr Int64 Ticks() const noexcept { return ticks; }
        /// <summary>取小时。</summary>
        /// <returns>0 ~ 23。</returns>
        [[nodiscard]] constexpr Int32 Hour() const noexcept { return static_cast<Int32>(ticks / TicksPerHour); }
        /// <summary>取分钟。</summary>
        /// <returns>0 ~ 59（小时内偏移）。</returns>
        [[nodiscard]] constexpr Int32 Minute() const noexcept
        {
            return static_cast<Int32>((ticks % TicksPerHour) / TicksPerMinute);
        }
        /// <summary>取秒。</summary>
        /// <returns>0 ~ 59（分钟内偏移），不含闰秒。</returns>
        [[nodiscard]] constexpr Int32 Second() const noexcept
        {
            return static_cast<Int32>((ticks % TicksPerMinute) / TicksPerSecond);
        }
        /// <summary>取毫秒。</summary>
        /// <returns>0 ~ 999；更细的部分（亚毫秒）被截断，需用 <see cref="Ticks"/> 获取。</returns>
        [[nodiscard]] constexpr Int32 Millisecond() const noexcept
        {
            return static_cast<Int32>((ticks % TicksPerSecond) / TicksPerMillisecond);
        }

        /// <summary>转成表示"自午夜起时长"的 <see cref="TimeSpan"/>。</summary>
        /// <returns>tick 数与原时刻相同的 TimeSpan，取值恒为非负且小于 1 天。</returns>
        [[nodiscard]] constexpr TimeSpan ToTimeSpan() const noexcept
        {
            return TimeSpan::FromTicks(ticks);
        }

        // --------------------------------------------------------------------
        // 运算
        // --------------------------------------------------------------------
        /// <summary>加上或减去一段时长，结果在一天内回绕（对应 .NET 的 TimeOnly.Add）。</summary>
        /// <param name="value">偏移时长，可为负、可超过一天。</param>
        /// <returns>回绕到 [00:00, 24:00) 内的时刻；23:00 加 2 小时得到 01:00。</returns>
        /// <remarks>取模而非溢出报错，因此损失了"跨天"信息；需要保留跨天语义请用 <see cref="DateTime"/>。</remarks>
        [[nodiscard]] TimeOnly Add(const TimeSpan& value) const noexcept
        {
            Int64 result = (ticks + value.Ticks()) % TimeSpan::TicksPerDay;
            if (result < 0)
            {
                result += TimeSpan::TicksPerDay;
            }
            return TimeOnly(result);
        }

        /// <summary>按小时平移，支持小数并跨午夜回绕（对应 .NET 的 AddHours）。</summary>
        /// <param name="value">偏移小时数，可为负、可带小数（如 1.5 表示 90 分钟）。</param>
        /// <returns>回绕到一天内的时刻。</returns>
        /// <remarks>内部按 tick 换算，小数不会像 <c>TimeSpan::FromHours</c> 那样被截断成整数小时。</remarks>
        [[nodiscard]] TimeOnly AddHours(Float64 value) const noexcept
        {
            // 参数是 double，而 TimeSpan::FromHours 只收 Int64 —— 直接喂进去
            // 会把 1.5 小时截成 1 小时。按 tick 换算才对。
            return Add(TimeSpan(static_cast<Int64>(value * static_cast<Float64>(TimeSpan::TicksPerHour))));
        }

        /// <summary>按分钟平移，支持小数并跨午夜回绕（对应 .NET 的 AddMinutes）。</summary>
        /// <param name="value">偏移分钟数，可为负、可带小数。</param>
        /// <returns>回绕到一天内的时刻。</returns>
        [[nodiscard]] TimeOnly AddMinutes(Float64 value) const noexcept
        {
            return Add(TimeSpan(static_cast<Int64>(value * static_cast<Float64>(TimeSpan::TicksPerMinute))));
        }

        /// <summary>是否位于 [start, end]（支持跨午夜区间）</summary>
        /// <param name="start">区间起点（含）。</param>
        /// <param name="end">区间终点（含）。</param>
        /// <returns>落在区间内为 true。</returns>
        /// <remarks>
        /// 两端都是闭区间；当 <paramref name="start"/> 晚于 <paramref name="end"/> 时视为跨午夜区间
        /// （如 22:00 ~ 06:00），此时判断改为"≥ start 或 ≤ end"。
        /// 端点相等时只匹配该时刻本身，而非整天。
        /// </remarks>
        [[nodiscard]] bool IsBetween(TimeOnly start, TimeOnly end) const noexcept
        {
            if (start.ticks <= end.ticks)
            {
                return ticks >= start.ticks && ticks <= end.ticks;
            }
            return ticks >= start.ticks || ticks <= end.ticks;
        }

        // --------------------------------------------------------------------
        // 比较
        // --------------------------------------------------------------------
        /// <summary>按一天内的先后比较两个时刻。</summary>
        /// <param name="other">对比对象。</param>
        /// <returns>本对象更早为 -1，更晚为 1，相同时刻为 0。</returns>
        /// <remarks>比较的是 tick 而非时分秒字段，因此连亚毫秒精度一起参与排序。</remarks>
        [[nodiscard]] constexpr Int32 CompareTo(const TimeOnly& other) const noexcept
        {
            return ticks < other.ticks ? -1 : (ticks > other.ticks ? 1 : 0);
        }

        /// <summary>判断是否为同一时刻（tick 级相等）。</summary>
        /// <param name="other">对比对象。</param>
        /// <returns>tick 数相同时为 true；01:00:00.000 与 01:00:00.0001 视为不同。</returns>
        [[nodiscard]] constexpr bool Equals(const TimeOnly& other) const noexcept { return ticks == other.ticks; }
        /// <summary>取哈希值，供哈希容器使用。</summary>
        /// <returns>tick 数转成的 <c>SizeType</c>；与 <see cref="Equals"/> 自洽。</returns>
        [[nodiscard]] constexpr SizeType GetHashCode() const noexcept { return static_cast<SizeType>(ticks); }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator==(const TimeOnly& other) const noexcept { return ticks == other.ticks; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator!=(const TimeOnly& other) const noexcept { return ticks != other.ticks; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator<(const TimeOnly& other) const noexcept { return ticks < other.ticks; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator>(const TimeOnly& other) const noexcept { return ticks > other.ticks; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator<=(const TimeOnly& other) const noexcept { return ticks <= other.ticks; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator>=(const TimeOnly& other) const noexcept { return ticks >= other.ticks; }

        // --------------------------------------------------------------------
        // 文本（HH:mm / HH:mm:ss）
        // --------------------------------------------------------------------
        /// <summary>输出可读时刻：整秒时只到秒，有亚秒部分才追加小数。</summary>
        /// <returns>tick 为整秒倍数时形如 <c>09:30:15</c>，否则形如 <c>09:30:15.5</c>。</returns>
        /// <remarks>
        /// 按"是否有亚秒部分"在 <c>format = 2</c> 与 <c>3</c> 之间自动选择，
        /// 因此同一类型可能产出不同长度的文本；需要稳定宽度请用带格式串的重载。
        /// 也等价于 .NET 的 <c>TimeOnly.ToString()</c>（短时间模式，InvariantCulture）。
        /// </remarks>
        [[nodiscard]] String ToString() const
        {
            return ToString(ticks % TicksPerSecond == 0 ? 2 : 3);
        }

        /// <summary>
        /// format 同 .NET：0 = hh:mm tt 语义之外，这里用段数表示
        /// 1 → HH:mm；2 → HH:mm:ss；3 → HH:mm:ss.fffffff
        /// </summary>
        /// <param name="format">段数：≤1 输出 <c>HH:mm</c>，2 输出 <c>HH:mm:ss</c>，≥3 再附加小数部分。</param>
        /// <returns>按段数拼出的时刻文本。</returns>
        /// <remarks>
        /// 实际与注释略有出入：<c>format ≥ 3</c> 时小数部分会**去掉尾部零**，且恰好为零时
        /// 连小数点一起省略；因此 <c>format = 3</c> 可能输出 <c>09:30:00</c> 而非固定 7 位小数。
        /// 这不是 .NET 的 <c>"fffffff"</c> 语义，需要固定宽度请用字符串格式重载。
        /// </remarks>
        [[nodiscard]] String ToString(Int32 format) const
        {
            StringBuilder builder;
            AppendFixed(builder, Hour(), 2);
            builder.Append(':');
            AppendFixed(builder, Minute(), 2);
            if (format >= 2)
            {
                builder.Append(':');
                AppendFixed(builder, Second(), 2);
            }
            if (format >= 3)
            {
                Int64 fraction = ticks % TicksPerSecond;
                if (fraction != 0)
                {
                    builder.Append('.');
                    Int32 divisor = 1000000;
                    bool started = false;
                    for (; divisor >= 1; divisor /= 10)
                    {
                        Int32 digit = static_cast<Int32>((fraction / divisor) % 10);
                        if (!started && digit == 0 && divisor > 1)
                        {
                            continue;
                        }
                        started = true;
                        builder.Append(static_cast<char>('0' + digit));
                    }
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>按 .NET 标准/自定义格式串输出（InvariantCulture，详见 DateTimeFormat.h）。</summary>
        /// <param name="format">格式串，例如 "t" / "T" / "O" / "HH:mm:ss.fff"。</param>
        /// <returns>格式化后的字符串。</returns>
        /// <remarks>格式串非法或含日期/偏移说明符时抛 <c>FormatException</c>。</remarks>
        [[nodiscard]] String ToString(StringView format) const
        {
            DateTimeFormatDetail::FormatBuffer buffer;
            if (!DateTimeFormatDetail::FormatTime(
                    buffer, format, Hour(), Minute(), Second(),
                    ticks % TicksPerSecond))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return String(buffer.Data(), buffer.Length());
        }

        /// <summary>把格式化结果写入调用方缓冲区；空间不足或格式非法时返回 false。</summary>
        /// <param name="destination">目标字符视图。</param>
        /// <param name="written">输出：实际写入字符数。</param>
        /// <param name="format">格式串。</param>
        /// <returns>成功时为 true。</returns>
        /// <remarks>失败时 <paramref name="written"/> 被置 0；<c>noexcept</c>，适合热路径的免分配格式化。</remarks>
        [[nodiscard]] bool TryFormat(Collections::Span<char> destination, SizeType& written,
                                     StringView format) const noexcept
        {
            DateTimeFormatDetail::FormatBuffer buffer;
            if (!DateTimeFormatDetail::FormatTime(
                    buffer, format, Hour(), Minute(), Second(),
                    ticks % TicksPerSecond))
            {
                written = 0;
                return false;
            }
            return DateTimeFormatDetail::TryCopyTo(buffer, destination, written);
        }

        /// <summary>
        /// 按格式串精确解析（对应 .NET 的 <c>TimeOnly.TryParseExact</c>）。
        /// </summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="format">格式串，标准单字符或自定义模式。</param>
        /// <param name="out">输出：解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        /// <remarks>
        /// 未出现的时间分量按 0 处理（<c>"HH"</c> 解析 <c>"09"</c> 得到 09:00:00）。
        /// 出现任何日期或偏移说明符都判失败。
        /// </remarks>
        [[nodiscard]] static bool TryParseExact(StringView text, StringView format,
                                                TimeOnly& out) noexcept
        {
            DateTimeExactParseDetail::ParseResult parsed;
            if (!DateTimeExactParseDetail::ParseExact(
                    DateTimeFormatDetail::Target::TimeOnly, text, format, parsed))
            {
                return false;
            }
            const Int64 tickCount = static_cast<Int64>(parsed.hour) * TicksPerHour +
                static_cast<Int64>(parsed.minute) * TicksPerMinute +
                static_cast<Int64>(parsed.second) * TicksPerSecond +
                parsed.fractionTicks;
            if (tickCount < 0 || tickCount >= TimeSpan::TicksPerDay)
            {
                return false;
            }
            out = TimeOnly(tickCount);
            return true;
        }

        /// <summary>按格式串精确解析，失败抛 <c>Runtime::FormatException</c>。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="format">格式串。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static TimeOnly ParseExact(StringView text, StringView format)
        {
            TimeOnly value;
            if (!TryParseExact(text, format, value))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return value;
        }

        /// <summary>解析 "HH:MM[:SS[.fff]]"（指针 + 长度版，零拷贝；失败抛 FormatException）。</summary>
        /// <param name="data">文本起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static TimeOnly Parse(const char* data, SizeType length)
        {
            TimeOnly result;
            if (!TryParse(data, length, result))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return result;
        }

        /// <summary>解析 <c>"HH:MM[:SS[.fff]]"</c>（<see cref="String"/> 版），失败抛 <c>FormatException</c>。</summary>
        /// <param name="text">待解析文本。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static TimeOnly Parse(const String& text)
        {
            TimeOnly result;
            if (!TryParse(text, result))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return result;
        }

        /// <summary>解析 "HH:MM[:SS[.fff]]"（C 字符串版）。</summary>
        /// <param name="text">以 '\0' 结尾的时间文本。</param>
        /// <returns>解析结果。</returns>
        /// <remarks><paramref name="text"/> 为 nullptr 时抛 <c>FormatException</c>（而非崩溃）。</remarks>
        [[nodiscard]] static TimeOnly Parse(const char* text)
        {
            TimeOnly result;
            if (!TryParse(text, result))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return result;
        }

        /// <summary>解析 "HH:MM[:SS[.fff]]"（视图版，零拷贝）。</summary>
        /// <param name="text">时间视图。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static TimeOnly Parse(StringView text)
        {
            TimeOnly result;
            if (!TryParse(text, result))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return result;
        }

        /// <summary>解析 <c>"HH:MM[:SS[.fff]]"</c>（<see cref="String"/> 版），失败不抛异常。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="result">输出：解析结果；失败时保持不变。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParse(const String& text, TimeOnly& result)
        {
            return TryParse(text.Data(), text.Length(), result);
        }

        /// <summary>解析 "HH:MM[:SS[.fff]]"（C 字符串版）。</summary>
        /// <param name="text">以 '\0' 结尾的时间文本。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        /// <remarks><paramref name="text"/> 为 nullptr 时返回 false。</remarks>
        [[nodiscard]] static bool TryParse(const char* text, TimeOnly& result)
        {
            return text == nullptr
                       ? false
                       : TryParse(text, DateTimeParseDetail::Length(text), result);
        }

        /// <summary>解析 "HH:MM[:SS[.fff]]"（视图版，零拷贝）。</summary>
        /// <param name="text">时间视图。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParse(StringView text, TimeOnly& result)
        {
            return TryParse(text.Data(), text.Length(), result);
        }

        /// <summary>指针 + 长度核心：按索引裁剪空白，不构造临时串。</summary>
        /// <param name="data">文本起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        /// <remarks>
        /// 接受 <c>HH:MM</c>、<c>HH:MM:SS</c>、<c>HH:MM:SS.fff</c>，秒与小数可省略。
        /// 宽松之处：<c>text[2]</c>、<c>text[5]</c> 的分隔符**不校验**；小数部分要求总长至少 12
        /// （即 <c>.fff</c> 三位），长度不足时小数被**静默忽略**；三位以后的字符（含尾部垃圾）
        /// 一律不读。需要严格校验请用 <see cref="TryParseExact(StringView, StringView, TimeOnly&amp;)"/>。
        /// </remarks>
        [[nodiscard]] static bool TryParse(const char* data, SizeType length, TimeOnly& result)
        {
            if (data == nullptr)
            {
                return false;
            }
            SizeType begin = 0;
            SizeType count = 0;
            DateTimeParseDetail::Trim(data, length, begin, count);
            const char* text = data + begin;
            if (count < 5)
            {
                return false;
            }
            const Int32 hour = ReadDigits(text, count, 0, 2);
            const Int32 minute = ReadDigits(text, count, 3, 2);
            if (hour < 0 || minute < 0 || hour > 23 || minute > 59)
            {
                return false;
            }
            Int32 second = 0;
            Int32 millisecond = 0;
            if (count >= 8)
            {
                second = ReadDigits(text, count, 6, 2);
                if (second < 0 || second > 59)
                {
                    return false;
                }
            }
            if (count >= 12 && text[8] == '.')
            {
                Int32 fraction = 0;
                Int32 digits = 0;
                for (SizeType i = 9; i < count && digits < 3; ++i, ++digits)
                {
                    const char character = text[i];
                    if (character < '0' || character > '9')
                    {
                        return false;
                    }
                    fraction = fraction * 10 + (character - '0');
                }
                while (digits < 3)
                {
                    fraction *= 10;
                    ++digits;
                }
                millisecond = fraction;
            }
            result = TimeOnly(hour, minute, second, millisecond);
            return true;
        }

    private:
        /// <summary>检查时分秒范围，越界即抛异常。</summary>
        /// <param name="hour">小时，须为 0 ~ 23。</param>
        /// <param name="minute">分钟，须为 0 ~ 59。</param>
        /// <param name="second">秒，须为 0 ~ 59。</param>
        /// <returns>校验通过的 <paramref name="hour"/>，便于在成员初始化列表里链式复用。</returns>
        [[nodiscard]] static Int32 Validate(Int32 hour, Int32 minute, Int32 second)
        {
            if (hour < 0 || hour > 23)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("hour");
            }
            if (minute < 0 || minute > 59)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("minute");
            }
            if (second < 0 || second > 59)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("second");
            }
            return hour;
        }

        /// <summary>读取固定宽度的十进制数字段（不做任何分隔符检查）。</summary>
        /// <param name="text">文本起始位置。</param>
        /// <param name="textLength">文本总长度，用于越界检查。</param>
        /// <param name="offset">字段起始下标。</param>
        /// <param name="count">字段宽度（位数）。</param>
        /// <returns>解析出的非负整数；越界或含非数字字符时返回 -1。</returns>
        [[nodiscard]] static Int32 ReadDigits(const char* text, SizeType textLength,
                                              SizeType offset, SizeType count)
        {
            if (offset + count > textLength)
            {
                return -1;
            }
            Int32 value = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                char character = text[offset + i];
                if (character < '0' || character > '9')
                {
                    return -1;
                }
                value = value * 10 + (character - '0');
            }
            return value;
        }

        /// <summary>把整数以固定宽度补零追加到构建器。</summary>
        /// <param name="builder">目标构建器。</param>
        /// <param name="value">非负整数（时分秒，0 ~ 99）。</param>
        /// <param name="width">位宽；传 2 输出两位，其他值只输出末位。</param>
        /// <remarks>不做范围检查，<paramref name="value"/> 超过位宽时高位被丢弃。</remarks>
        static void AppendFixed(StringBuilder& builder, Int32 value, Int32 width)
        {
            for (Int32 divisor = (width == 2 ? 10 : 1); divisor >= 1; divisor /= 10)
            {
                builder.Append(static_cast<char>('0' + (value / divisor) % 10));
            }
        }
    };

    // ------------------------------------------------------------------------
    // DateOnly ↔ DateTime
    // ------------------------------------------------------------------------
    /// <summary>函数 <c>ToDateTime</c>：按参数完成对应操作。</summary>
    /// <param name="time">输入参数 <c>time</c>。</param>
    /// <returns>操作结果。</returns>
    inline DateTime DateOnly::ToDateTime(TimeOnly time) const noexcept
    {
        return ToDateTime(time, DateTimeKind::Unspecified);
    }

    /// <summary>函数 <c>ToDateTime</c>：按参数完成对应操作。</summary>
    /// <param name="time">输入参数 <c>time</c>。</param>
    /// <param name="kind">输入参数 <c>kind</c>。</param>
    /// <returns>操作结果。</returns>
    inline DateTime DateOnly::ToDateTime(TimeOnly time, DateTimeKind kind) const noexcept
    {
        Int64 days = static_cast<Int64>(dayNumber) - DayNumberFromEpoch;
        return DateTime::FromTicks(days * TimeSpan::TicksPerDay + time.Ticks(), kind);
    }
}  // namespace ASL::Time

namespace ASL
{
    // 与 System.DateOnly / System.TimeOnly 对齐
    /// <summary>别名 <c>Time::DateOnly</c>：等价于声明中的目标类型。</summary>
    using Time::DateOnly;
    /// <summary>别名 <c>Time::TimeOnly</c>：等价于声明中的目标类型。</summary>
    using Time::TimeOnly;
}  // namespace ASL
