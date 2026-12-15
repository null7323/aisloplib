// ============================================================================
//  第 180 批：日历算术（1 文件 6 能力）
//  oracle：tools/round180_oracle.py（Python datetime.isocalendar / 手算 JDN 对拍）
// ============================================================================
#include "../ASL/Time/CalendarArithmetic.h"

void TestRound180()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    CHECK_SECTION("时间180 / ISO 8601 周");
    for (const auto& c : IsoWCases)
    {
        Int32 isoYear = 0;
        Int32 isoWeek = 0;
        Int32 isoDay = 0;
        Time::CalendarArithmetic::IsoWeek(c.year, c.month, c.day, isoYear, isoWeek, isoDay);
        CHECK(isoYear == c.isoYear);
        CHECK(isoWeek == c.isoWeek);
        CHECK(isoDay == c.isoDay);
    }

    CHECK_SECTION("时间180 / 儒略日");
    for (const auto& c : JulNCases)
    {
        CHECK(Time::CalendarArithmetic::JulianDay(c.year, c.month, c.day) == c.jdn);
        Int32 year = 0;
        Int32 month = 0;
        Int32 day = 0;
        Time::CalendarArithmetic::FromJulianDay(c.jdn, year, month, day);
        CHECK(year == c.year && month == c.month && day == c.day);
    }

    CHECK_SECTION("时间180 / 时区偏移");
    for (const auto& c : TzNCases)
    {
        CHECK(Time::CalendarArithmetic::ParseTimeZoneOffset(StringView(c.text)) == c.minutes);
    }

    CHECK_SECTION("时间180 / 时长解析");
    for (const auto& c : DurNCases)
    {
        CHECK(Time::CalendarArithmetic::ParseDuration(StringView(c.text)) == c.seconds);
    }

    CHECK_SECTION("时间180 / 工作日推算");
    for (const auto& c : WdNCases)
    {
        Int32 year = 0;
        Int32 month = 0;
        Int32 day = 0;
        Time::CalendarArithmetic::AddWorkdays(c.year, c.month, c.day, c.addDays, year, month, day);
        CHECK(year == c.expYear && month == c.expMonth && day == c.expDay);
    }

    CHECK_SECTION("时间180 / Cron 字段");
    for (const auto& c : CrnNCases)
    {
        CHECK((Time::CalendarArithmetic::CronFieldMatches(
            StringView(c.field), c.minValue, c.maxValue, c.query) ? 1 : 0) == c.expected);
    }
    CHECK(Time::CalendarArithmetic::IsLeapYear(2000));
    CHECK(!Time::CalendarArithmetic::IsLeapYear(1900));
    CHECK(Time::CalendarArithmetic::DaysInMonth(2024, 2) == 29);
}
