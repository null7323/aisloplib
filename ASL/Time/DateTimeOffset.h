#pragma once

// ============================================================================
//  ASL/Time/DateTimeOffset.h
//  DateTimeOffset —— 对应 System.DateTimeOffset
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 存储 = 本地时钟 tick（DateTime，Unspecified）+ UTC 偏移（整分钟）。
//     注意 ASL 的 DateTime tick 以 **1970-01-01T00:00:00Z** 为 0（与
//     DateTime / TimeProvider 一致），不是 .NET 的 0001-01-01；因此
//     MinValue / MaxValue / FileTime 的常量都按这个基准换算过。
//  2. 比较、相等、哈希一律按 **UTC 时间点**（clockTicks - offset），
//     与 .NET 相同：09:00+02:00 与 07:00+00:00 相等。
//     EqualsExact() 额外要求 Offset 也相同。
//  3. 偏移必须是整分钟且落在 ±14 小时；UTC 时刻与本地时钟都必须落在
//     [0001-01-01, 9999-12-31] 范围内，否则抛 ArgumentOutOfRangeException。
//  4. Parse 支持 ISO 8601：yyyy-MM-dd[Thh:mm[:ss[.fffffff]][Z|±hh[:mm]]]。
//     不带偏移时按本地时区解释（.NET 默认行为）。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Runtime/Exceptions.h"
#include "TimeSpan.h"
#include "DateTime.h"
#include "DateTimeParse.h"
#include "DateOnly.h"

#include <cmath>
#include <cstring>

namespace ASL::Time
{
    /// <summary>类型 <c>DateTimeOffset</c>：职责与用法见下列公开成员。</summary>
    class DateTimeOffset
    {
    public:
        /// <summary>每微秒的 tick 数（ASL 的 tick 为 100 纳秒，故为 10），取自 <c>TimeSpan</c>。</summary>
        static constexpr Int64 TicksPerMicrosecond = TimeSpan::TicksPerMicrosecond;
        /// <summary>每毫秒的 tick 数（10000），取自 <c>TimeSpan</c>。</summary>
        static constexpr Int64 TicksPerMillisecond = TimeSpan::TicksPerMillisecond;
        /// <summary>每秒的 tick 数（一千万），取自 <c>TimeSpan</c>。</summary>
        static constexpr Int64 TicksPerSecond      = TimeSpan::TicksPerSecond;
        /// <summary>每分钟的 tick 数（六亿），取自 <c>TimeSpan</c>。</summary>
        static constexpr Int64 TicksPerMinute      = TimeSpan::TicksPerMinute;
        /// <summary>每小时的 tick 数（三百六十亿），取自 <c>TimeSpan</c>。</summary>
        static constexpr Int64 TicksPerHour        = TimeSpan::TicksPerHour;
        /// <summary>每天的 tick 数（八千六百四十亿），取自 <c>TimeSpan</c>。</summary>
        static constexpr Int64 TicksPerDay         = TimeSpan::TicksPerDay;

        /// <summary>0001-01-01T00:00:00 相对 Unix epoch 的 tick 数（负数）</summary>
        static constexpr Int64 MinTicks = -621355968000000000LL;
        /// <summary>9999-12-31T23:59:59.9999999 相对 Unix epoch 的 tick 数</summary>
        static constexpr Int64 MaxTicks = 2534023007999999999LL;
        /// <summary>1970-01-01 相对 1601-01-01（Windows FILETIME 基准）的 tick 数</summary>
        static constexpr Int64 FileTimeEpochOffsetTicks = 116444736000000000LL;

    private:
        Int64 clockTicks = 0;      // 本地时钟读数
        Int16 offsetMinutes = 0;   // UTC 偏移（整分钟）

        /// <summary>内部构造：直接以本地时钟 tick 与 UTC 偏移分钟建值，不做范围校验。</summary>
        /// <param name="localTicks">本地时钟读数（Unix epoch 基准的 tick），调用方须保证其与换算出的 UTC 时刻均在 <c>[MinTicks, MaxTicks]</c> 内。</param>
        /// <param name="minutes">UTC 偏移，单位为整分钟，取值须在 <c>[-840, 840]</c>。</param>
        constexpr DateTimeOffset(Int64 localTicks, Int16 minutes) noexcept
            : clockTicks(localTicks)
            , offsetMinutes(minutes)
        {}

        /// <summary>把 UTC 偏移分钟换算为 tick。</summary>
        /// <returns>偏移对应的 tick 数，即分钟数 × <c>TicksPerMinute</c>。</returns>
        [[nodiscard]] constexpr Int64 OffsetTicks() const noexcept
        {
            return static_cast<Int64>(offsetMinutes) * TicksPerMinute;
        }

        /// <summary>校验偏移符合 .NET 约束：必须是整分钟，且落在 ±14 小时之内。</summary>
        /// <param name="offset">待校验的 UTC 偏移；含非零秒/亚秒部分或超出 ±14 小时会抛 <c>ArgumentException</c> / <c>ArgumentOutOfRangeException</c>。</param>
        /// <returns>合法的 UTC 偏移，以整分钟表示。</returns>
        [[nodiscard]] static Int16 ValidateOffset(const TimeSpan& offset)
        {
            const Int64 ticks = offset.Ticks();
            if (ticks % TicksPerMinute != 0)
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("DateTimeOffset: offset must be specified in whole minutes."));
            }
            const Int64 minutes = ticks / TicksPerMinute;
            if (minutes < -14 * 60 || minutes > 14 * 60)
            {
                ASL_THROW(Runtime::ArgumentOutOfRangeException,
                          String("DateTimeOffset: offset must be within +/- 14 hours."));
            }
            return static_cast<Int16>(minutes);
        }

        /// <summary>校验本地时钟与换算出的 UTC 时刻都落在 [0001-01-01, 9999-12-31]。</summary>
        /// <param name="localTicks">本地时钟 tick。</param>
        /// <param name="minutes">UTC 偏移（整分钟），用于换算 UTC 时刻。</param>
        /// <remarks>越界抛 <c>ArgumentOutOfRangeException</c>；Unix epoch 基准见文件头部说明。</remarks>
        static void ValidateRange(Int64 localTicks, Int16 minutes)
        {
            const Int64 utc = localTicks - static_cast<Int64>(minutes) * TicksPerMinute;
            if (localTicks < MinTicks || localTicks > MaxTicks || utc < MinTicks || utc > MaxTicks)
            {
                ASL_THROW(Runtime::ArgumentOutOfRangeException,
                          String("DateTimeOffset: local or UTC time is out of range."));
            }
        }

        /// <summary>在保持 UTC 偏移不变的前提下替换为新的本地时钟 tick。</summary>
        /// <param name="newTicks">新的本地时钟 tick；其本身或换算出的 UTC 时刻越界时抛 <c>ArgumentOutOfRangeException</c>。</param>
        /// <returns>偏移不变、时钟读数为 <c>newTicks</c> 的新实例。</returns>
        [[nodiscard]] DateTimeOffset WithClockTicks(Int64 newTicks) const
        {
            ValidateRange(newTicks, offsetMinutes);
            return DateTimeOffset(newTicks, offsetMinutes);
        }

        /// <summary>取以 <c>Unspecified</c> kind 表示的本地时钟读数。</summary>
        /// <returns>分量取自本地时钟、Kind 为 Unspecified 的 <c>DateTime</c>。</returns>
        [[nodiscard]] DateTime LocalClock() const noexcept
        {
            return DateTime::FromTicks(clockTicks, DateTimeKind::Unspecified);
        }

        /// <summary>读取本机时区相对 UTC 的偏移。</summary>
        /// <returns>本机时区偏移的 tick 数，供 <c>Now</c> / <c>LocalDateTime</c> / <c>ToLocalTime</c> 换算使用。</returns>
        [[nodiscard]] static Int64 LocalOffsetTicks() noexcept
        {
            return Implementation::LocalOffsetTicks();
        }

        /// <summary>把整数按固定宽度左侧补零写入缓冲区，供时间戳与偏移拼接使用。</summary>
        /// <param name="builder">目标字符串构造器，追加写入。</param>
        /// <param name="value">待写入的非负整数；若位数超过 <c>width</c>，高位会被丢弃。</param>
        /// <param name="width">固定输出位数。</param>
        static void AppendFixed(StringBuilder& builder, Int64 value, int width) noexcept
        {
            char buffer[24];
            Int64 remaining = value;
            for (int i = width - 1; i >= 0; --i)
            {
                buffer[i] = static_cast<char>('0' + (remaining % 10));
                remaining /= 10;
            }
            builder.Append(buffer, static_cast<SizeType>(width));
        }

        /// <summary>把 tick 写成 ISO 8601 的日期时间主体 <c>yyyy-MM-ddTHH:mm:ss[.fffffff]</c>（不含偏移）。</summary>
        /// <param name="builder">目标字符串构造器，追加写入。</param>
        /// <param name="tickValue">Unix epoch 基准的本地时钟 tick。</param>
        static void AppendTimestamp(StringBuilder& builder, Int64 tickValue) noexcept
        {
            const Int64 days = tickValue >= 0
                ? tickValue / TicksPerDay
                : -((-tickValue + TicksPerDay - 1) / TicksPerDay);
            Int64 remainder = tickValue - days * TicksPerDay;

            Int64 year = 0;
            UInt32 month = 0;
            UInt32 day = 0;
            Implementation::CivilFromDays(days, year, month, day);

            AppendFixed(builder, year, 4);
            builder.Append('-');
            AppendFixed(builder, static_cast<Int64>(month), 2);
            builder.Append('-');
            AppendFixed(builder, static_cast<Int64>(day), 2);
            builder.Append('T');
            AppendFixed(builder, remainder / TicksPerHour, 2);
            builder.Append(':');
            AppendFixed(builder, (remainder % TicksPerHour) / TicksPerMinute, 2);
            builder.Append(':');
            AppendFixed(builder, (remainder % TicksPerMinute) / TicksPerSecond, 2);

            const Int64 fraction = remainder % TicksPerSecond;
            if (fraction != 0)
            {
                builder.Append('.');
                AppendFixed(builder, fraction, 7);
            }
        }

        /// <summary>
        /// 把当前值拆成格式引擎需要的字段。
        /// <paramref name="useUtc"/> 为 true 时用 UTC 时钟（"u" / "U" / "R" 要求）。
        /// </summary>
        /// <param name="useUtc">是否用 UTC 时钟。</param>
        /// <returns>字段集合。</returns>
        [[nodiscard]] DateTimeFormatDetail::Components BuildComponents(bool useUtc) const noexcept
        {
            const DateTime value = useUtc ? UtcDateTime() : LocalClock();
            DateTimeFormatDetail::Components parts;
            parts.year = value.Year();
            parts.month = static_cast<Int32>(value.Month());
            parts.day = static_cast<Int32>(value.Day());
            parts.weekday = static_cast<Int32>(value.Weekday());
            parts.hour = static_cast<Int32>(value.Hour());
            parts.minute = static_cast<Int32>(value.Minute());
            parts.second = static_cast<Int32>(value.Second());
            const Int64 remainder = value.Ticks() % TicksPerSecond;
            parts.fractionTicks = remainder < 0 ? remainder + TicksPerSecond : remainder;
            // DateTimeOffset 的 K / zzz 永远输出显式偏移
            parts.kind = 3;
            parts.offsetMinutes = useUtc ? 0 : static_cast<Int32>(offsetMinutes);
            return parts;
        }

        /// <summary>把当前值按格式串写进缓冲区。</summary>
        /// <param name="buffer">输出缓冲区。</param>
        /// <param name="format">格式串。</param>
        /// <returns>格式串合法且未溢出时为 true。</returns>
        [[nodiscard]] bool FormatInto(DateTimeFormatDetail::FormatBuffer& buffer,
                                      StringView format) const noexcept
        {
            const bool useUtc = DateTimeFormatDetail::StandardNeedsUtc(
                DateTimeFormatDetail::Target::DateTimeOffset, format);
            return DateTimeFormatDetail::FormatDateTimeOffset(buffer, format, BuildComponents(useUtc));
        }

    public:
        /// <summary>默认构造为 Unix epoch：1970-01-01T00:00:00+00:00（tick 为 0、偏移为 0）。</summary>
        /// <remarks>与 .NET 默认的 0001-01-01T00:00:00+00:00 不同，因为 ASL 的 tick 以 Unix epoch 为 0。</remarks>
        constexpr DateTimeOffset() noexcept = default;

        /// <summary>ticks 是本地时钟读数；offset 是它与 UTC 的差</summary>
        /// <param name="ticks">本地时钟 tick（Unix epoch 基准）；其与换算出的 UTC 时刻须在有效范围内。</param>
        /// <param name="offset">UTC 偏移，必须为整分钟且在 ±14 小时内，否则抛异常。</param>
        DateTimeOffset(Int64 ticks, const TimeSpan& offset)
            : clockTicks(ticks)
            , offsetMinutes(ValidateOffset(offset))
        {
            ValidateRange(clockTicks, offsetMinutes);
        }

        /// <summary>.NET 语义：Utc → +00:00；Local / Unspecified → 本机偏移</summary>
        /// <param name="value">源 <c>DateTime</c>；Kind=Utc 时偏移取 0，其余取本机时区偏移。</param>
        explicit DateTimeOffset(const DateTime& value)
            : clockTicks(value.Ticks())
            , offsetMinutes(0)
        {
            if (value.Kind() != DateTimeKind::Utc)
            {
                offsetMinutes = static_cast<Int16>(LocalOffsetTicks() / TicksPerMinute);
            }
            ValidateRange(clockTicks, offsetMinutes);
        }

        /// <summary>由 <c>DateTime</c> 与显式 UTC 偏移构造；Kind 非 Unspecified 时偏移须与之一致。</summary>
        /// <param name="value">时钟读数来源；Kind=Unspecified 时不校验偏移一致性。</param>
        /// <param name="offset">UTC 偏移，须为整分钟、±14 小时内；Kind=Utc 时须为 0、Kind=Local 时须等于本机偏移，否则抛 <c>ArgumentException</c>。</param>
        DateTimeOffset(const DateTime& value, const TimeSpan& offset)
            : clockTicks(value.Ticks())
            , offsetMinutes(ValidateOffset(offset))
        {
            const Int64 expected = value.Kind() == DateTimeKind::Utc ? 0 : LocalOffsetTicks();
            if (value.Kind() != DateTimeKind::Unspecified && OffsetTicks() != expected)
            {
                ASL_THROW(Runtime::ArgumentException,
                          String("DateTimeOffset: offset does not match the DateTime kind."));
            }
            ValidateRange(clockTicks, offsetMinutes);
        }

        /// <summary>构造 <c>DateTimeOffset</c>：按参数初始化实例。</summary>
        /// <param name="year">输入参数 <c>year</c>。</param>
        /// <param name="month">输入参数 <c>month</c>。</param>
        /// <param name="day">输入参数 <c>day</c>。</param>
        /// <param name="hour">输入参数 <c>hour</c>。</param>
        /// <param name="minute">输入参数 <c>minute</c>。</param>
        /// <param name="second">输入参数 <c>second</c>。</param>
        /// <param name="offset">输入参数 <c>offset</c>。</param>
        DateTimeOffset(Int64 year, UInt32 month, UInt32 day,
                       UInt32 hour, UInt32 minute, UInt32 second,
                       const TimeSpan& offset)
            : DateTimeOffset(DateTime::FromComponents(year, month, day, hour, minute, second).Ticks(),
                             offset)
        {}

        /// <summary>由日期、时间与 UTC 偏移组合构造，等价于以组合出的 <c>DateTime</c> 和偏移构造。</summary>
        /// <param name="date">本地日历日期。</param>
        /// <param name="time">本地时钟时间。</param>
        /// <param name="offset">UTC 偏移，约束同 <c>DateTimeOffset(DateTime, TimeSpan)</c>。</param>
        DateTimeOffset(const DateOnly& date, const TimeOnly& time, const TimeSpan& offset)
            : DateTimeOffset(date.ToDateTime(time).Ticks(), offset)
        {}

        // ---- 常量与当前时间 ----
        /// <summary>最小可表示时刻 <c>0001-01-01T00:00:00+00:00</c>（tick 为 <c>MinTicks</c>，偏移为 0）。</summary>
        /// <returns>偏移为零、本地时钟取 <c>MinTicks</c> 的实例。</returns>
        [[nodiscard]] static constexpr DateTimeOffset MinValue() noexcept
        {
            return DateTimeOffset(MinTicks, 0);
        }
        /// <summary>最大可表示时刻 <c>9999-12-31T23:59:59.9999999+00:00</c>（tick 为 <c>MaxTicks</c>，偏移为 0）。</summary>
        /// <returns>偏移为零、本地时钟取 <c>MaxTicks</c> 的实例。</returns>
        [[nodiscard]] static constexpr DateTimeOffset MaxValue() noexcept
        {
            return DateTimeOffset(MaxTicks, 0);
        }
        /// <summary>Unix 纪元 <c>1970-01-01T00:00:00+00:00</c>，即 tick 为 0、偏移为 0。</summary>
        /// <returns>与默认构造等价的实例。</returns>
        [[nodiscard]] static constexpr DateTimeOffset UnixEpoch() noexcept
        {
            return DateTimeOffset(0, 0);
        }

        /// <summary>取系统当前 UTC 时刻，偏移固定为 <c>+00:00</c>。</summary>
        /// <returns>以 UTC 时钟读数构造的实例，分辨率取决于 <c>DateTime::UtcNow</c>。</returns>
        [[nodiscard]] static DateTimeOffset UtcNow()
        {
            return DateTimeOffset(DateTime::UtcNow().Ticks(), TimeSpan::Zero());
        }
        /// <summary>取系统当前时刻并按本机时区偏移表示。</summary>
        /// <returns>本地时钟读数加上本机时区偏移、且偏移为该时区的实例。</returns>
        [[nodiscard]] static DateTimeOffset Now()
        {
            const Int64 utc = DateTime::UtcNow().Ticks();
            const Int64 minutes = LocalOffsetTicks() / TicksPerMinute;
            return DateTimeOffset(utc + minutes * TicksPerMinute, TimeSpan::FromMinutes(minutes));
        }

        /// <summary>把 Unix 时间戳（自 1970-01-01T00:00:00Z 起的秒数）转为偏移为零的时刻。</summary>
        /// <param name="seconds">Unix 秒数，可为负数；乘以 tick 换算系数时不做溢出检查，超出有效范围会抛异常。</param>
        /// <returns>偏移为 <c>+00:00</c>、时钟为对应 UTC 时刻的实例。</returns>
        [[nodiscard]] static DateTimeOffset FromUnixTimeSeconds(Int64 seconds)
        {
            return DateTimeOffset(seconds * TicksPerSecond, TimeSpan::Zero());
        }
        /// <summary>把 Unix 时间戳（自 1970-01-01T00:00:00Z 起的毫秒数）转为偏移为零的时刻。</summary>
        /// <param name="milliseconds">Unix 毫秒数，可为负数；亚毫秒精度被丢弃，乘积溢出会导致范围错误。</param>
        /// <returns>偏移为 <c>+00:00</c>、时钟为对应 UTC 时刻的实例。</returns>
        [[nodiscard]] static DateTimeOffset FromUnixTimeMilliseconds(Int64 milliseconds)
        {
            return DateTimeOffset(milliseconds * TicksPerMillisecond, TimeSpan::Zero());
        }
        /// <summary>把 Windows FILETIME（自 1601-01-01 起的 100 纳秒数）转为本地时区时刻。</summary>
        /// <param name="fileTime">FILETIME 值；先减去 <c>FileTimeEpochOffsetTicks</c> 换成 UTC，再叠加本机时区偏移。</param>
        /// <returns>以本机时区偏移表示的实例。</returns>
        [[nodiscard]] static DateTimeOffset FromFileTime(Int64 fileTime)
        {
            const Int64 utc = fileTime - FileTimeEpochOffsetTicks;
            const Int64 minutes = LocalOffsetTicks() / TicksPerMinute;
            return DateTimeOffset(utc + minutes * TicksPerMinute, TimeSpan::FromMinutes(minutes));
        }

        // ---- 属性 ----
        /// <summary>本地时钟读数（Unix epoch 基准的 tick），未扣除偏移，故不同于 <c>UtcTicks</c>。</summary>
        /// <returns>存储的内部 tick 值，精度为 100 纳秒。</returns>
        [[nodiscard]] constexpr Int64 Ticks() const noexcept { return clockTicks; }
        /// <summary>对应的 UTC 时刻 tick，即本地时钟减去 UTC 偏移。</summary>
        /// <returns>用于相等判断、比较与哈希的统一时间点口径。</returns>
        [[nodiscard]] constexpr Int64 UtcTicks() const noexcept
        {
            return clockTicks - OffsetTicks();
        }
        /// <summary>UTC 偏移，以 <c>TimeSpan</c> 表示（整分钟）。</summary>
        /// <returns>取值在 ±14 小时之间且为整分钟的偏移。</returns>
        [[nodiscard]] TimeSpan Offset() const noexcept
        {
            return TimeSpan::FromTicks(OffsetTicks());
        }
        /// <summary>UTC 偏移的整分钟数。</summary>
        /// <returns>范围 <c>[-840, 840]</c> 的整数；负值表示本地时钟落后于 UTC。</returns>
        [[nodiscard]] constexpr Int32 OffsetMinutes() const noexcept
        {
            return static_cast<Int32>(offsetMinutes);
        }
        /// <summary>UTC 偏移的分钟数，以浮点表示以贴合 .NET 的同名属性。</summary>
        /// <returns>与 <c>OffsetMinutes</c> 相同的数值，因存储为整分钟故无小数部分。</returns>
        [[nodiscard]] Float64 TotalOffsetMinutes() const noexcept
        {
            return static_cast<Float64>(offsetMinutes);
        }
        /// <summary>
        /// 对应 .NET 的 .DateTime 属性；C++ 里不能与 DateTime 类型同名，
        /// 所以叫 DateTimeValue()。ClockDateTime() 是同一含义的直观别名。
        /// </summary>
        /// <returns>以本地时钟表示、Kind 为 Unspecified 的 <c>DateTime</c>。</returns>
        [[nodiscard]] DateTime DateTimeValue() const noexcept { return LocalClock(); }
        /// <summary>取本地时钟读数，等价于 <c>DateTimeValue</c>。</summary>
        /// <returns>Kind 为 Unspecified 的本地时钟 <c>DateTime</c>。</returns>
        [[nodiscard]] DateTime ClockDateTime() const noexcept { return LocalClock(); }
        /// <summary>把当前值换算为 UTC 时刻，保持同一时间点不变。</summary>
        /// <returns>Kind 为 Utc、tick 为 <c>UtcTicks</c> 的 <c>DateTime</c>。</returns>
        [[nodiscard]] DateTime UtcDateTime() const noexcept
        {
            return DateTime::FromTicks(UtcTicks(), DateTimeKind::Utc);
        }
        /// <summary>按本机时区偏移把 UTC 时刻换算为本地时间。</summary>
        /// <returns>Kind 为 Local 的 <c>DateTime</c>，tick 已叠加本机时区偏移。</returns>
        [[nodiscard]] DateTime LocalDateTime() const noexcept
        {
            return DateTime::FromTicks(UtcTicks() + LocalOffsetTicks(), DateTimeKind::Local);
        }
        /// <summary>取本地时钟读数中的日历日期部分。</summary>
        /// <returns>时间部分归零的本地日期 <c>DateTime</c>。</returns>
        [[nodiscard]] DateTime Date() const noexcept { return LocalClock().Date(); }
        /// <summary>取本地时钟读数中自当日 00:00 起经过的时间。</summary>
        /// <returns>当日时间部分的 <c>TimeSpan</c>。</returns>
        [[nodiscard]] TimeSpan TimeOfDay() const noexcept { return LocalClock().TimeOfDay(); }

        /// <summary>本地时钟读数中的年份。</summary>
        /// <returns>范围 <c>[1, 9999]</c> 的年份。</returns>
        [[nodiscard]] Int64 Year() const noexcept { return LocalClock().Year(); }
        /// <summary>本地时钟读数中的月份。</summary>
        /// <returns>范围 <c>[1, 12]</c> 的月份。</returns>
        [[nodiscard]] UInt32 Month() const noexcept { return LocalClock().Month(); }
        /// <summary>本地时钟读数中的日号。</summary>
        /// <returns>范围 <c>[1, 当月天数]</c> 的日号。</returns>
        [[nodiscard]] UInt32 Day() const noexcept { return LocalClock().Day(); }
        /// <summary>本地时钟读数中的小时分量（24 小时制）。</summary>
        /// <returns>范围 <c>[0, 23]</c> 的小时。</returns>
        [[nodiscard]] UInt32 Hour() const noexcept { return LocalClock().Hour(); }
        /// <summary>本地时钟读数中的分钟分量。</summary>
        /// <returns>范围 <c>[0, 59]</c> 的分钟。</returns>
        [[nodiscard]] UInt32 Minute() const noexcept { return LocalClock().Minute(); }
        /// <summary>本地时钟读数中的秒分量。</summary>
        /// <returns>范围 <c>[0, 59]</c> 的秒，不含闰秒。</returns>
        [[nodiscard]] UInt32 Second() const noexcept { return LocalClock().Second(); }
        /// <summary>本地时钟读数中的毫秒分量。</summary>
        /// <returns>范围 <c>[0, 999]</c> 的毫秒。</returns>
        [[nodiscard]] UInt32 Millisecond() const noexcept { return LocalClock().Millisecond(); }
        /// <summary>本地时钟读数中的微秒分量。</summary>
        /// <returns>微秒部分的数值，受 100 纳秒 tick 精度限制。</returns>
        [[nodiscard]] UInt32 Microsecond() const noexcept { return LocalClock().Microsecond(); }
        /// <summary>本地时钟 tick 中不足 1 微秒的纳秒余数。</summary>
        /// <returns><c>[0, 900]</c> 内以 100 为步长的数值，反映 100 纳秒 tick 精度。</returns>
        [[nodiscard]] UInt32 Nanosecond() const noexcept
        {
            Int64 remainder = clockTicks % TicksPerMicrosecond;
            if (remainder < 0) { remainder += TicksPerMicrosecond; }
            return static_cast<UInt32>(remainder * 100);
        }
        /// <summary>本地时钟读数对应的星期几。</summary>
        /// <returns>对应的 <c>DayOfWeek</c> 枚举值。</returns>
        [[nodiscard]] DayOfWeek Weekday() const noexcept { return LocalClock().Weekday(); }
        /// <summary>本地时钟读数中当天在一年内的序号。</summary>
        /// <returns>范围 <c>[1, 366]</c>，闰年最大为 366。</returns>
        [[nodiscard]] UInt32 DayOfYear() const noexcept { return LocalClock().DayOfYear(); }

        // ---- 转换 ----
        /// <summary>把当前值换算为偏移 <c>+00:00</c> 的 UTC 时刻，时间点不变。</summary>
        /// <returns>偏移为 0、tick 为 <c>UtcTicks</c> 的实例。</returns>
        [[nodiscard]] DateTimeOffset ToUniversalTime() const
        {
            return DateTimeOffset(UtcTicks(), 0);
        }
        /// <summary>把当前值换算为本机时区表示，时间点不变。</summary>
        /// <returns>偏移为本机时区、时钟为 UTC 时刻加上该偏移的实例。</returns>
        [[nodiscard]] DateTimeOffset ToLocalTime() const
        {
            const Int64 minutes = LocalOffsetTicks() / TicksPerMinute;
            return DateTimeOffset(UtcTicks() + minutes * TicksPerMinute,
                                  TimeSpan::FromMinutes(minutes));
        }
        /// <summary>把当前值换算为指定 UTC 偏移表示，时间点不变。</summary>
        /// <param name="offset">目标 UTC 偏移，须为整分钟且在 ±14 小时内；若换算后本地时钟越界则抛异常。</param>
        /// <returns>偏移为 <c>offset</c>、tick 为 UTC 时刻加上该偏移的实例。</returns>
        [[nodiscard]] DateTimeOffset ToOffset(const TimeSpan& offset) const
        {
            const Int16 minutes = ValidateOffset(offset);
            const Int64 local = UtcTicks() + static_cast<Int64>(minutes) * TicksPerMinute;
            ValidateRange(local, minutes);
            return DateTimeOffset(local, minutes);
        }
        /// <summary>取对应 UTC 时刻的 Unix 秒数。</summary>
        /// <returns>自 1970-01-01T00:00:00Z 起的秒数；亚秒部分按整数除法截断。</returns>
        [[nodiscard]] constexpr Int64 ToUnixTimeSeconds() const noexcept
        {
            return UtcTicks() / TicksPerSecond;
        }
        /// <summary>取对应 UTC 时刻的 Unix 毫秒数。</summary>
        /// <returns>自 1970-01-01T00:00:00Z 起的毫秒数；亚毫秒部分按整数除法截断。</returns>
        [[nodiscard]] constexpr Int64 ToUnixTimeMilliseconds() const noexcept
        {
            return UtcTicks() / TicksPerMillisecond;
        }
        /// <summary>把 UTC 时刻换算为 Windows FILETIME。</summary>
        /// <returns>自 1601-01-01 起的 100 纳秒数，即 UTC tick 加上 <c>FileTimeEpochOffsetTicks</c>。</returns>
        [[nodiscard]] constexpr Int64 ToFileTime() const noexcept
        {
            return UtcTicks() + FileTimeEpochOffsetTicks;
        }

        // ---- 算术 ----
        /// <summary>在本地时钟上增减 tick，UTC 偏移保持不变。</summary>
        /// <param name="value">增减的 tick 数，可为负值；结果越界时抛 <c>ArgumentOutOfRangeException</c>。</param>
        /// <returns>时钟为原值加 <c>value</c>、偏移不变的新实例。</returns>
        [[nodiscard]] DateTimeOffset AddTicks(Int64 value) const { return WithClockTicks(clockTicks + value); }
        /// <summary>在本地时钟上增减一个时间间隔，等价于 <c>AddTicks(value.Ticks())</c>。</summary>
        /// <param name="value">增减的时间间隔，可为负值。</param>
        /// <returns>时钟已平移、偏移不变的新实例。</returns>
        [[nodiscard]] DateTimeOffset Add(const TimeSpan& value) const { return AddTicks(value.Ticks()); }
        /// <summary>增减以浮点表示的微秒数，按 100 纳秒 tick 截断小数。</summary>
        /// <param name="value">微秒数，可为负；非整数部分会被舍去。</param>
        /// <returns>时钟已平移、偏移不变的新实例。</returns>
        [[nodiscard]] DateTimeOffset AddMicroseconds(Float64 value) const
        {
            return AddTicks(static_cast<Int64>(value * static_cast<Float64>(TicksPerMicrosecond)));
        }
        /// <summary>增减以浮点表示的毫秒数，按 100 纳秒 tick 截断小数。</summary>
        /// <param name="value">毫秒数，可为负；非整数部分会被舍去。</param>
        /// <returns>时钟已平移、偏移不变的新实例。</returns>
        [[nodiscard]] DateTimeOffset AddMilliseconds(Float64 value) const
        {
            return AddTicks(static_cast<Int64>(value * static_cast<Float64>(TicksPerMillisecond)));
        }
        /// <summary>增减以浮点表示的秒数。</summary>
        /// <param name="value">秒数，可为负；不足一个 tick 的部分会被舍去。</param>
        /// <returns>时钟已平移、偏移不变的新实例。</returns>
        [[nodiscard]] DateTimeOffset AddSeconds(Float64 value) const
        {
            return AddTicks(static_cast<Int64>(value * static_cast<Float64>(TicksPerSecond)));
        }
        /// <summary>增减以浮点表示的分钟数。</summary>
        /// <param name="value">分钟数，可为负；不足一个 tick 的部分会被舍去。</param>
        /// <returns>时钟已平移、偏移不变的新实例。</returns>
        [[nodiscard]] DateTimeOffset AddMinutes(Float64 value) const
        {
            return AddTicks(static_cast<Int64>(value * static_cast<Float64>(TicksPerMinute)));
        }
        /// <summary>增减以浮点表示的小时数。</summary>
        /// <param name="value">小时数，可为负；不足一个 tick 的部分会被舍去。</param>
        /// <returns>时钟已平移、偏移不变的新实例。</returns>
        [[nodiscard]] DateTimeOffset AddHours(Float64 value) const
        {
            return AddTicks(static_cast<Int64>(value * static_cast<Float64>(TicksPerHour)));
        }
        /// <summary>增减以浮点表示的天数。</summary>
        /// <param name="value">天数，可为负；不足一个 tick 的部分会被舍去。</param>
        /// <returns>时钟已平移、偏移不变的新实例。</returns>
        [[nodiscard]] DateTimeOffset AddDays(Float64 value) const
        {
            return AddTicks(static_cast<Int64>(value * static_cast<Float64>(TicksPerDay)));
        }
        /// <summary>按本地日历增减月份，日号在原月份不存在时由 <c>DateTime</c> 归一化。</summary>
        /// <param name="months">增减的月数，可为负；结果越界时抛异常。</param>
        /// <returns>偏移不变、日期已调整的新实例。</returns>
        [[nodiscard]] DateTimeOffset AddMonths(Int32 months) const
        {
            return WithClockTicks(LocalClock().AddMonths(months).Ticks());
        }
        /// <summary>按本地日历增减年份，闰日会被归一化。</summary>
        /// <param name="years">增减的年数，可为负；结果越界时抛异常。</param>
        /// <returns>偏移不变、日期已调整的新实例。</returns>
        [[nodiscard]] DateTimeOffset AddYears(Int32 years) const
        {
            return WithClockTicks(LocalClock().AddYears(years).Ticks());
        }
        /// <summary>计算两个时刻的时间差，统一按 UTC 口径，忽略偏移差异。</summary>
        /// <param name="other">被减数时刻；偏移不同的两个值仍按同一时间点相减。</param>
        /// <returns>本值 UTC 时刻减去 <c>other</c> UTC 时刻的 <c>TimeSpan</c>，可为正或负。</returns>
        [[nodiscard]] TimeSpan Subtract(const DateTimeOffset& other) const noexcept
        {
            return TimeSpan::FromTicks(UtcTicks() - other.UtcTicks());
        }
        /// <summary>从本地时钟减去一个时间间隔，等价于 <c>AddTicks(-value.Ticks())</c>。</summary>
        /// <param name="value">要减去的时间间隔，可为负（此时相当于相加）。</param>
        /// <returns>时钟已回退、偏移不变的新实例。</returns>
        [[nodiscard]] DateTimeOffset Subtract(const TimeSpan& value) const
        {
            return AddTicks(-value.Ticks());
        }

        // ---- 比较 ----
        /// <summary>函数 <c>Compare</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static int Compare(const DateTimeOffset& left,
                                         const DateTimeOffset& right) noexcept
        {
            const Int64 a = left.UtcTicks();
            const Int64 b = right.UtcTicks();
            return a < b ? -1 : (a > b ? 1 : 0);
        }
        /// <summary>按 UTC 时刻比较两个值，偏移差异不影响结果。</summary>
        /// <param name="other">与之比较的时刻。</param>
        /// <returns>本值 UTC 时刻小于/等于/大于 <c>other</c> 时分别返回 -1/0/1。</returns>
        [[nodiscard]] constexpr int CompareTo(const DateTimeOffset& other) const noexcept
        {
            return UtcTicks() < other.UtcTicks() ? -1 : (UtcTicks() > other.UtcTicks() ? 1 : 0);
        }
        /// <summary>按 UTC 时刻判等，与 .NET 一致：偏移不同但指向同一时间点视为相等。</summary>
        /// <param name="other">与之比较的时刻。</param>
        /// <returns>两值 <c>UtcTicks</c> 相同时为 true，否则为 false。</returns>
        [[nodiscard]] constexpr bool Equals(const DateTimeOffset& other) const noexcept
        {
            return UtcTicks() == other.UtcTicks();
        }
        /// <summary>函数 <c>Equals</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool Equals(const DateTimeOffset& left,
                                         const DateTimeOffset& right) noexcept
        {
            return left.Equals(right);
        }
        /// <summary>除 UTC 时刻外还要求 Offset 相同</summary>
        /// <param name="other">与之比较的时刻。</param>
        /// <returns>本地时钟 tick 与 UTC 偏移分钟完全一致时为 true；用于需要区分表示形式的场合。</returns>
        [[nodiscard]] constexpr bool EqualsExact(const DateTimeOffset& other) const noexcept
        {
            return clockTicks == other.clockTicks && offsetMinutes == other.offsetMinutes;
        }
        /// <summary>按 UTC 时刻计算哈希，保证与 <c>Equals</c> 一致的相等口径。</summary>
        /// <returns>由 <c>UtcTicks</c> 经 FNV 风格混合得到的哈希值；相同时间点偏移不同也得到相同哈希。</returns>
        [[nodiscard]] SizeType GetHashCode() const noexcept
        {
            const UInt64 value = static_cast<UInt64>(UtcTicks());
            UInt64 hash = 1469598103934665603ull;
            for (int i = 0; i < 8; ++i)
            {
                hash = (hash ^ ((value >> (i * 8)) & 0xFFull)) * 1099511628211ull;
            }
            return static_cast<SizeType>(hash ^ (hash >> 32));
        }

        /// <summary>把当前值拆分为本地日历日期、本地时间与 UTC 偏移，供结构化绑定使用。</summary>
        /// <param name="date">输出：本地时钟对应的日期。</param>
        /// <param name="time">输出：本地时钟对应的时间。</param>
        /// <param name="offset">输出：UTC 偏移。</param>
        void Deconstruct(DateOnly& date, TimeOnly& time, TimeSpan& offset) const noexcept
        {
            const DateTime value = LocalClock();
            date = DateOnly::FromDateTime(value);
            time = TimeOnly::FromDateTime(value);
            offset = Offset();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator==(const DateTimeOffset& other) const noexcept { return Equals(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator!=(const DateTimeOffset& other) const noexcept { return !Equals(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator<(const DateTimeOffset& other) const noexcept { return UtcTicks() < other.UtcTicks(); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator>(const DateTimeOffset& other) const noexcept { return UtcTicks() > other.UtcTicks(); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator<=(const DateTimeOffset& other) const noexcept { return UtcTicks() <= other.UtcTicks(); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator>=(const DateTimeOffset& other) const noexcept { return UtcTicks() >= other.UtcTicks(); }

        // ---- 文本 ----
        /// <summary>按 .NET 标准/自定义格式串输出（InvariantCulture，详见 DateTimeFormat.h）。</summary>
        /// <param name="format">格式串，例如 "O" / "zzz" / "yyyy-MM-dd HH:mm:ss zzz"。空串等价于 "G"。</param>
        /// <returns>格式化后的字符串。</returns>
        [[nodiscard]] String ToString(StringView format) const
        {
            DateTimeFormatDetail::FormatBuffer buffer;
            if (!FormatInto(buffer, format))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return String(buffer.Data(), buffer.Length());
        }

        /// <summary>把格式化结果写入调用方缓冲区；空间不足或格式串非法时返回 false。</summary>
        /// <param name="destination">目标字符视图。</param>
        /// <param name="written">输出：实际写入字符数。</param>
        /// <param name="format">格式串。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] bool TryFormat(Collections::Span<char> destination, SizeType& written,
                                     StringView format) const noexcept
        {
            DateTimeFormatDetail::FormatBuffer buffer;
            if (!FormatInto(buffer, format))
            {
                written = 0;
                return false;
            }
            return DateTimeFormatDetail::TryCopyTo(buffer, destination, written);
        }

        /// <summary>
        /// 按格式串精确解析（对应 .NET 的 <c>DateTimeOffset.TryParseExact</c>）。
        /// </summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="format">格式串，标准单字符或自定义模式。</param>
        /// <param name="out">输出：解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        /// <remarks>
        /// 格式串里没有偏移说明符时，偏移取 <b>0</b>（等价于 UTC）。
        /// 这是与 .NET 的一处有意差异：.NET 会取本机时区偏移，那样同一个字符串
        /// 在不同机器上会解析出不同结果，本库不读系统时区。带 <c>zzz</c> / <c>K</c>
        /// 的格式（以及标准格式 <c>"O"</c>）行为与 .NET 一致。
        /// </remarks>
        [[nodiscard]] static bool TryParseExact(StringView text, StringView format,
                                                DateTimeOffset& out) noexcept
        {
            DateTimeExactParseDetail::ParseResult parsed;
            if (!DateTimeExactParseDetail::ParseExact(
                    DateTimeFormatDetail::Target::DateTimeOffset, text, format, parsed))
            {
                return false;
            }
            const Int64 days = Implementation::DaysFromCivil(
                parsed.year, static_cast<UInt32>(parsed.month), static_cast<UInt32>(parsed.day));
            const Int64 clock = days * TimeSpan::TicksPerDay +
                static_cast<Int64>(parsed.hour) * TimeSpan::TicksPerHour +
                static_cast<Int64>(parsed.minute) * TimeSpan::TicksPerMinute +
                static_cast<Int64>(parsed.second) * TimeSpan::TicksPerSecond +
                parsed.fractionTicks;
            if (clock < MinTicks || clock > MaxTicks)
            {
                return false;
            }
            const Int32 minutes = parsed.hasOffset ? parsed.offsetMinutes : 0;
            if (minutes < -14 * 60 || minutes > 14 * 60)
            {
                return false;
            }
            out = DateTimeOffset(clock, static_cast<Int16>(minutes));
            return true;
        }

        /// <summary>按格式串精确解析，失败抛 <c>Runtime::FormatException</c>。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="format">格式串。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static DateTimeOffset ParseExact(StringView text, StringView format)
        {
            DateTimeOffset value;
            if (!TryParseExact(text, format, value))
            {
                ASL_THROW(Runtime::FormatException,
                          String("String was not recognized as a valid DateTimeOffset."));
            }
            return value;
        }

        /// <summary>按 ISO 8601 输出本地时钟与显式偏移，形如 <c>yyyy-MM-ddTHH:mm:ss[.fffffff]±HH:mm</c>。</summary>
        /// <returns>格式化字符串；零偏移写作 <c>+00:00</c>，小数秒仅在非零时输出。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            AppendTimestamp(builder, clockTicks);
            const Int64 minutes = offsetMinutes;
            builder.Append(minutes < 0 ? '-' : '+');
            const Int64 absolute = minutes < 0 ? -minutes : minutes;
            AppendFixed(builder, absolute / 60, 2);
            builder.Append(':');
            AppendFixed(builder, absolute % 60, 2);
            return builder.ToStringMove();
        }

        /// <summary>按 ISO 8601 解析日期时间；支持 <c>Z</c>、<c>±hh:mm</c> 偏移，不带偏移时按本机时区解释。</summary>
        /// <param name="text">待解析文本，不可为空；格式为 <c>yyyy-MM-dd[Thh:mm[:ss[.fffffff]][Z|±hh[:mm]]]</c>。</param>
        /// <returns>解析出的时刻；格式非法或超出有效范围时抛 <c>Runtime::FormatException</c>。</returns>
        [[nodiscard]] static DateTimeOffset Parse(const String& text)
        {
            DateTimeOffset result;
            if (!TryParse(text.CStr(), result))
            {
                ASL_THROW(Runtime::FormatException,
                          String("DateTimeOffset: invalid input string."));
            }
            return result;
        }

        /// <summary>按 ISO 8601 解析 C 字符串，语义与 <c>Parse(const String&amp;)</c> 相同。</summary>
        /// <param name="text">以 NUL 结尾的待解析文本；为 null、格式非法或越界均视为失败。</param>
        /// <returns>解析出的时刻；失败时抛 <c>Runtime::FormatException</c>。</returns>
        [[nodiscard]] static DateTimeOffset Parse(const char* text)
        {
            DateTimeOffset result;
            if (!TryParse(text, result))
            {
                ASL_THROW(Runtime::FormatException,
                          String("DateTimeOffset: invalid input string."));
            }
            return result;
        }

        /// <summary>按 ISO 8601 解析 C 字符串，失败不抛异常。</summary>
        /// <param name="text">以 NUL 结尾的文本，可为 null（返回 false）；支持 <c>Z</c> 与 <c>±hh[:mm]</c> 偏移，无偏移时按本机时区解释。</param>
        /// <param name="result">输出：解析成功时写入结果，失败时保持不变。</param>
        /// <returns>解析成功为 true；null、格式非法、日期时间越界或偏移超出 ±14 小时为 false。</returns>
        /// <remarks>小数秒最多取 7 位，多余位舍弃，对应 100 纳秒 tick 精度。</remarks>
        [[nodiscard]] static bool TryParse(const char* text, DateTimeOffset& result) noexcept
        {
            if (text == nullptr) { return false; }
            const char* cursor = text;

            auto readDigits = [&cursor](int count, Int64& value) -> bool
            {
                value = 0;
                for (int i = 0; i < count; ++i)
                {
                    if (cursor[i] < '0' || cursor[i] > '9') { return false; }
                    value = value * 10 + (cursor[i] - '0');
                }
                cursor += count;
                return true;
            };
            auto readSeparator = [&cursor](char expected) -> bool
            {
                if (*cursor != expected) { return false; }
                ++cursor;
                return true;
            };

            Int64 year = 0;
            Int64 month = 0;
            Int64 day = 0;
            if (!readDigits(4, year) || !readSeparator('-') ||
                !readDigits(2, month) || !readSeparator('-') || !readDigits(2, day))
            {
                return false;
            }
            if (month < 1 || month > 12 || day < 1 ||
                day > static_cast<Int64>(Implementation::DaysInMonth(year, static_cast<UInt32>(month))))
            {
                return false;
            }

            Int64 hour = 0;
            Int64 minute = 0;
            Int64 second = 0;
            Int64 fraction = 0;
            if (*cursor == 'T' || *cursor == 't' || *cursor == ' ')
            {
                ++cursor;
                if (!readDigits(2, hour) || !readSeparator(':') || !readDigits(2, minute))
                {
                    return false;
                }
                if (*cursor == ':')
                {
                    ++cursor;
                    if (!readDigits(2, second)) { return false; }
                }
                if (*cursor == '.' || *cursor == ',')
                {
                    ++cursor;
                    int digits = 0;
                    while (*cursor >= '0' && *cursor <= '9' && digits < 7)
                    {
                        fraction = fraction * 10 + (*cursor - '0');
                        ++cursor;
                        ++digits;
                    }
                    if (digits == 0) { return false; }
                    while (digits < 7) { fraction *= 10; ++digits; }
                    while (*cursor >= '0' && *cursor <= '9') { ++cursor; }
                }
                if (hour > 23 || minute > 59 || second > 59) { return false; }
            }

            bool offsetSpecified = false;
            Int64 offsetMinutesValue = 0;
            if (*cursor == 'Z' || *cursor == 'z')
            {
                ++cursor;
                offsetSpecified = true;
            }
            else if (*cursor == '+' || *cursor == '-')
            {
                const Int64 sign = (*cursor == '-') ? -1 : 1;
                ++cursor;
                Int64 offsetHour = 0;
                Int64 offsetMinute = 0;
                if (!readDigits(2, offsetHour)) { return false; }
                if (*cursor == ':')
                {
                    ++cursor;
                    if (!readDigits(2, offsetMinute)) { return false; }
                }
                else if (*cursor >= '0' && *cursor <= '9')
                {
                    if (!readDigits(2, offsetMinute)) { return false; }
                }
                if (offsetHour > 14 || offsetMinute > 59) { return false; }
                offsetMinutesValue = sign * (offsetHour * 60 + offsetMinute);
                if (offsetMinutesValue < -840 || offsetMinutesValue > 840) { return false; }
                offsetSpecified = true;
            }

            while (*cursor == ' ') { ++cursor; }
            if (*cursor != '\0') { return false; }

            const Int64 days = Implementation::DaysFromCivil(year, static_cast<UInt32>(month),
                                                            static_cast<UInt32>(day));
            const Int64 localTicks = days * TicksPerDay + hour * TicksPerHour
                                   + minute * TicksPerMinute + second * TicksPerSecond
                                   + fraction;

            if (!offsetSpecified)
            {
                // .NET 默认把不带偏移的文本按本地时区解释
                offsetMinutesValue = LocalOffsetTicks() / TicksPerMinute;
            }
            const Int16 minutes = static_cast<Int16>(offsetMinutesValue);
            const Int64 utc = localTicks - static_cast<Int64>(minutes) * TicksPerMinute;
            if (localTicks < MinTicks || localTicks > MaxTicks || utc < MinTicks || utc > MaxTicks)
            {
                return false;
            }

            result = DateTimeOffset(localTicks, minutes);
            return true;
        }

        /// <summary>把 <c>String</c> 转为 C 字符串后调用对应的 <c>TryParse</c> 重载。</summary>
        /// <param name="text">待解析文本，可为空串（解析失败）。</param>
        /// <param name="result">输出：解析成功时写入结果，失败时保持不变。</param>
        /// <returns>解析成功为 true，格式非法或越界为 false。</returns>
        [[nodiscard]] static bool TryParse(const String& text, DateTimeOffset& result) noexcept
        {
            return TryParse(text.CStr(), result);
        }
    };

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <param name="span">输入参数 <c>span</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline DateTimeOffset operator+(const DateTimeOffset& value,
                                                  const TimeSpan& span)
    {
        return value.Add(span);
    }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <param name="span">输入参数 <c>span</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline DateTimeOffset operator-(const DateTimeOffset& value,
                                                  const TimeSpan& span)
    {
        return value.Subtract(span);
    }
    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline TimeSpan operator-(const DateTimeOffset& left,
                                            const DateTimeOffset& right) noexcept
    {
        return left.Subtract(right);
    }
}  // namespace ASL::Time

namespace ASL
{
    // 与 System.DateTimeOffset 对齐：类型同时以 ASL::DateTimeOffset 可见
    /// <summary>别名 <c>Time::DateTimeOffset</c>：等价于声明中的目标类型。</summary>
    using Time::DateTimeOffset;
}  // namespace ASL
