// 由 tools/round180_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // ISO 周日期
    struct IsoWCase { int year; int month; int day; int isoYear; int isoWeek; int isoDay; };
    inline constexpr IsoWCase IsoWCases[] = {
        {
            2024, 1, 1, 2024, 1, 1
        },
        {
            2024, 12, 31, 2025, 1, 2
        },
        {
            2023, 1, 1, 2022, 52, 7
        },
        {
            2022, 1, 3, 2022, 1, 1
        },
        {
            2025, 6, 15, 2025, 24, 7
        },
    };

    // 儒略日
    struct JulNCase { int year; int month; int day; long long jdn; };
    inline constexpr JulNCase JulNCases[] = {
        {
            2000, 1, 1, 2451545LL
        },
        {
            1970, 1, 1, 2440588LL
        },
        {
            2024, 2, 29, 2460370LL
        },
        {
            1900, 3, 1, 2415080LL
        },
        {
            2100, 12, 31, 2488434LL
        },
    };

    // 时区偏移解析
    struct TzNCase { const char* text; int minutes; };
    inline constexpr TzNCase TzNCases[] = {
        {
            "+08:00", 480
        },
        {
            "-05:30", -330
        },
        {
            "+0000", 0
        },
        {
            "-0930", -570
        },
        {
            "Z", 0
        },
    };

    // 时长解析
    struct DurNCase { const char* text; long long seconds; };
    inline constexpr DurNCase DurNCases[] = {
        {
            "1h30m", 5400LL
        },
        {
            "2h", 7200LL
        },
        {
            "90s", 90LL
        },
        {
            "1d2h", 93600LL
        },
        {
            "45m", 2700LL
        },
        {
            "1d", 86400LL
        },
    };

    // 工作日计算
    struct WdNCase { int year; int month; int day; int addDays; int expYear; int expMonth; int expDay; };
    inline constexpr WdNCase WdNCases[] = {
        {
            2024, 3, 1, 5, 2024, 3, 8
        },
        {
            2024, 3, 1, 1, 2024, 3, 4
        },
        {
            2024, 3, 8, 3, 2024, 3, 13
        },
        {
            2024, 12, 30, 2, 2025, 1, 1
        },
        {
            2024, 6, 14, 10, 2024, 6, 28
        },
    };

    // Cron 字段匹配
    struct CrnNCase { const char* field; int minValue; int maxValue; int query; int expected; };
    inline constexpr CrnNCase CrnNCases[] = {
        {
            "*/5", 0, 59, 15, 1
        },
        {
            "*/5", 0, 59, 7, 0
        },
        {
            "*", 0, 59, 42, 1
        },
        {
            "30", 0, 59, 30, 1
        },
        {
            "30", 0, 59, 31, 0
        },
    };

}  // namespace ASL::Test
