#pragma once

// ============================================================================
//  ASL/Runtime/TimeZoneInfo.h
//  TimeZoneInfo —— 对应 System.TimeZoneInfo
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 本库不内置 IANA / Windows 时区数据库（那是几 MB 的数据，且需要同步更新）。
//     因此支持三档：
//       * Utc()            —— 偏移恒为 0；
//       * Local()          —— 偏移按"给定时刻"向操作系统查询（含夏令时）；
//       * CreateCustomTimeZone —— 固定偏移的具名时区，行为完全确定。
//  2. GetUtcOffset / ConvertTime 系列的语义与 .NET 一致：
//       输入 DateTime 的 Kind 决定它被当作哪个时区的墙钟时间。
//  3. FindSystemTimeZoneById 只认识 "UTC"、"UTC+08:00" 这类形式，
//     其它 id 会抛 TimeZoneNotFoundException —— 明确失败好过静默给错值。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Time/DateTime.h"
#include "../Time/TimeSpan.h"
#include "../Runtime/Exceptions.h"

#include <ctime>

namespace ASL
{
    /// <summary>类型 <c>TimeZoneInfo</c>：职责与用法见下列公开成员。</summary>
    class TimeZoneInfo
    {
    private:
        /// <summary>保存 <c>id</c> 的状态；类型与取值范围见声明。</summary>
        String id;
        /// <summary>保存 <c>displayName</c> 的状态；类型与取值范围见声明。</summary>
        String displayName;
        /// <summary>保存 <c>standardName</c> 的状态；类型与取值范围见声明。</summary>
        String standardName;
        /// <summary>保存 <c>baseUtcOffsetTicks</c> 的状态；类型与取值范围见声明。</summary>
        Int64 baseUtcOffsetTicks;
        bool systemLocal;      // true 表示"每次查询都问操作系统"

        /// <summary>提供 <c>TimeZoneInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="zoneId">其类型与用途由方法签名决定。</param>
        /// <param name="display">其类型与用途由方法签名决定。</param>
        /// <param name="standard">其类型与用途由方法签名决定。</param>
        /// <param name="offsetTicks">其类型与用途由方法签名决定。</param>
        /// <param name="trackLocal">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TimeZoneInfo(String zoneId, String display, String standard, Int64 offsetTicks, bool trackLocal)
            : id(std::move(zoneId))
            , displayName(std::move(display))
            , standardName(std::move(standard))
            , baseUtcOffsetTicks(offsetTicks)
            , systemLocal(trackLocal)
        {}

        /// <summary>
        /// 某个 UTC 时刻的本地偏移（tick）。用 gmtime → mktime 的经典写法，
        /// mktime 会按本地时区（含夏令时）解释"当作本地时间的 tm"。
        /// </summary>
        /// <param name="utcTicks">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int64 LocalOffsetTicksAt(Int64 utcTicks) noexcept
        {
            std::time_t seconds = static_cast<std::time_t>(utcTicks / TimeSpan::TicksPerSecond);
            std::tm utcTime{};
#if defined(_WIN32)
            if (gmtime_s(&utcTime, &seconds) != 0)
            {
                return 0;
            }
#else
            if (gmtime_r(&seconds, &utcTime) == nullptr)
            {
                return 0;
            }
#endif
            utcTime.tm_isdst = 0;
            std::time_t asLocal = std::mktime(&utcTime);
            if (asLocal == static_cast<std::time_t>(-1))
            {
                return 0;
            }
            return static_cast<Int64>(asLocal - seconds) * TimeSpan::TicksPerSecond;
        }

    public:
        /// <summary>提供 <c>TimeZoneInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TimeZoneInfo() = default;

        // --------------------------------------------------------------------
        // 预置实例
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Utc</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const TimeZoneInfo& Utc()
        {
            static const TimeZoneInfo instance(String("UTC"), String("(UTC) Coordinated Universal Time"),
                                               String("Coordinated Universal Time"), 0, false);
            return instance;
        }

        /// <summary>提供 <c>Local</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const TimeZoneInfo& Local()
        {
            static const TimeZoneInfo instance(String("Local"), String("(Local) Local Time Zone"),
                                               String("Local Standard Time"), 0, true);
            return instance;
        }

        /// <summary>固定偏移的具名时区（对应 TimeZoneInfo.CreateCustomTimeZone）</summary>
        [[nodiscard]] static TimeZoneInfo CreateCustomTimeZone(const String& zoneId,
                                                              const TimeSpan& baseUtcOffset,
                                                              const String& display,
                                                              const String& standard)
        {
            if (zoneId.IsEmpty())
            {
                Runtime::ThrowHelpers::ThrowArgumentNull("id");
            }
            if (baseUtcOffset.Ticks() <= -TimeSpan::TicksPerDay ||
                baseUtcOffset.Ticks() >= TimeSpan::TicksPerDay)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("baseUtcOffset");
            }
            return TimeZoneInfo(zoneId, display, standard, baseUtcOffset.Ticks(), false);
        }

        /// <summary>只识别 "UTC" 与 "UTC+HH:MM" / "UTC-HH:MM"</summary>
        /// <param name="zoneId">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static TimeZoneInfo FindSystemTimeZoneById(const String& zoneId)
        {
            if (zoneId == String("UTC") || zoneId == String("Etc/UTC") || zoneId == String("GMT"))
            {
                return Utc();
            }

            if (zoneId.Length() >= 6 && zoneId.SubString(0, 3) == String("UTC") &&
                (zoneId[3] == '+' || zoneId[3] == '-'))
            {
                Int32 sign = (zoneId[3] == '-') ? -1 : 1;
                Int32 hour = 0;
                Int32 minute = 0;
                if (zoneId.Length() >= 6)
                {
                    hour = (zoneId[4] - '0') * 10 + (zoneId[5] - '0');
                    if (zoneId.Length() >= 9 && zoneId[6] == ':')
                    {
                        minute = (zoneId[7] - '0') * 10 + (zoneId[8] - '0');
                    }
                }
                Int64 offset = static_cast<Int64>(sign) * (hour * TimeSpan::TicksPerHour +
                                                           minute * TimeSpan::TicksPerMinute);
                return CreateCustomTimeZone(zoneId, TimeSpan::FromTicks(offset),
                                            String("(UTC) Custom Offset"),
                                            String("Custom Standard Time"));
            }

            Runtime::ThrowHelpers::ThrowArgument("The time zone ID was not found on the local computer.", "id");
        }

        /// <summary>系统时区列表：本实现只提供 UTC 与带固定偏移的 UTC±HH:MM 全集</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<TimeZoneInfo> GetSystemTimeZones()
        {
            Collections::List<TimeZoneInfo> zones;
            zones.PushBack(Utc());
            for (Int32 offsetHours = -12; offsetHours <= 14; ++offsetHours)
            {
                if (offsetHours == 0)
                {
                    continue;
                }
                StringBuilder builder;
                builder.Append("UTC");
                builder.Append(offsetHours > 0 ? "+" : "-");
                Int32 magnitude = offsetHours > 0 ? offsetHours : -offsetHours;
                builder.Append(static_cast<char>('0' + magnitude / 10));
                builder.Append(static_cast<char>('0' + magnitude % 10));
                builder.Append(":00");

                String zoneId = builder.ToString();
                zones.PushBack(CreateCustomTimeZone(zoneId,
                                                    TimeSpan::FromHours(offsetHours),
                                                    String("(UTC) Custom Offset"),
                                                    String("Custom Standard Time")));
            }
            return zones;
        }

        // --------------------------------------------------------------------
        // 属性
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Id</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Id() const noexcept { return id; }
        /// <summary>提供 <c>DisplayName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& DisplayName() const noexcept { return displayName; }
        /// <summary>提供 <c>StandardName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& StandardName() const noexcept { return standardName; }

        /// <summary>提供 <c>BaseUtcOffset</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] TimeSpan BaseUtcOffset() const noexcept
        {
            return TimeSpan::FromTicks(baseUtcOffsetTicks);
        }

        /// <summary>系统本地时区可能带夏令时；固定偏移时区没有</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool SupportsDaylightSavingTime() const noexcept
        {
            return systemLocal;
        }

        // --------------------------------------------------------------------
        // 偏移与判定
        // --------------------------------------------------------------------
        /// <summary>对应 TimeZoneInfo.GetUtcOffset(DateTime)</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] TimeSpan GetUtcOffset(const DateTime& value) const noexcept
        {
            if (systemLocal)
            {
                return TimeSpan::FromTicks(LocalOffsetTicksAt(value.ToUniversalTime().Ticks()));
            }
            return TimeSpan::FromTicks(baseUtcOffsetTicks);
        }

        /// <summary>对应 TimeZoneInfo.IsDaylightSavingTime(DateTime)</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsDaylightSavingTime(const DateTime& value) const noexcept
        {
            if (!systemLocal)
            {
                return false;
            }
            return LocalOffsetTicksAt(value.ToUniversalTime().Ticks()) != baseUtcOffsetTicks &&
                   GetUtcOffset(value).Ticks() != LocalOffsetTicksAt(value.ToUniversalTime().Ticks());
        }

        /// <summary>对应 TimeZoneInfo.IsInvalidTime(DateTime)：夏令时跳变被跳过的那段时间</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsInvalidTime(const DateTime& value) const noexcept
        {
            if (!systemLocal)
            {
                return false;
            }
            // 把"当作本时区墙钟"的时刻换算成 UTC 后再回算，若不一致说明这段时间不存在
            Int64 wallTicks = value.Ticks();
            Int64 offset = LocalOffsetTicksAt(wallTicks - GetUtcOffset(value).Ticks());
            return wallTicks - offset != wallTicks - GetUtcOffset(value).Ticks();
        }

        // --------------------------------------------------------------------
        // 换算
        // --------------------------------------------------------------------
        /// <summary>对应 TimeZoneInfo.ConvertTimeFromUtc</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static DateTime ConvertTimeFromUtc(const DateTime& value, const TimeZoneInfo& destination)
        {
            if (value.Kind() == DateTimeKind::Local)
            {
                Runtime::ThrowHelpers::ThrowArgument("The UTC time zone cannot be converted.", "dateTime");
            }
            Int64 utcTicks = value.Ticks();
            Int64 offset = destination.systemLocal ? LocalOffsetTicksAt(utcTicks)
                                                   : destination.baseUtcOffsetTicks;
            return DateTime::FromTicks(utcTicks + offset,
                                       destination.systemLocal ? DateTimeKind::Local : DateTimeKind::Unspecified);
        }

        /// <summary>对应 TimeZoneInfo.ConvertTimeToUtc(DateTime, TimeZoneInfo)</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static DateTime ConvertTimeToUtc(const DateTime& value, const TimeZoneInfo& source)
        {
            if (value.Kind() == DateTimeKind::Utc)
            {
                Runtime::ThrowHelpers::ThrowArgument("The UTC time zone cannot be converted.", "dateTime");
            }
            Int64 offset = source.systemLocal ? LocalOffsetTicksAt(value.Ticks())
                                              : source.baseUtcOffsetTicks;
            return DateTime::FromTicks(value.Ticks() - offset, DateTimeKind::Utc);
        }

        /// <summary>对应 TimeZoneInfo.ConvertTime(DateTime, TimeZoneInfo)</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static DateTime ConvertTime(const DateTime& value, const TimeZoneInfo& destination)
        {
            if (value.Kind() == DateTimeKind::Utc)
            {
                return ConvertTimeFromUtc(value, destination);
            }
            return ConvertTimeFromUtc(ConvertTimeToUtc(value, Local()), destination);
        }

        /// <summary>对应 TimeZoneInfo.ConvertTime(DateTime, TimeZoneInfo, TimeZoneInfo)</summary>
        [[nodiscard]] static DateTime ConvertTime(const DateTime& value,
                                                  const TimeZoneInfo& source,
                                                  const TimeZoneInfo& destination)
        {
            // Kind 已是 Utc 时忽略 source（与 .NET 一致）
            if (value.Kind() == DateTimeKind::Utc)
            {
                return ConvertTimeFromUtc(value, destination);
            }
            return ConvertTimeFromUtc(ConvertTimeToUtc(value, source), destination);
        }

        // --------------------------------------------------------------------
        // 比较 / 文本
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Equals(const TimeZoneInfo& other) const noexcept
        {
            return id == other.id && baseUtcOffsetTicks == other.baseUtcOffsetTicks &&
                   systemLocal == other.systemLocal;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const TimeZoneInfo& other) const noexcept { return Equals(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const TimeZoneInfo& other) const noexcept { return !Equals(other); }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            return id;
        }
    };
}  // namespace ASL
