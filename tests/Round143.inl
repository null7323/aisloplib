// ============================================================================
//  第 143 轮：POSIX TZ 串解析与求值（IANA 时区子集的第二块）
//  期望值按 POSIX §8.3 语义手工推演：偏移"西正"转"东正"、规则日期的
//  星期换算（纪元日 0 = 周四）、南半球环绕、闰年 Jn/n 差异。
//  2026 年基准日（星期已核）：03-08 周日、04-05 周日、10-03 周日、11-01 周日。
// ============================================================================
#include "../ASL/Globalization/PosixTz.h"
#include "../ASL/Globalization/Tzif.h"

namespace Round143Detail
{
    namespace GL = ASL::Globalization;
    /// <summary>TZif 镜像构建器（与第 142 轮同款，供 footer 组合用例）。</summary>
    struct TzMirror final
    {
        Collections::List<Byte> Buffer;

        void Put8(Byte value) { Buffer.PushBack(value); }
        void Put32(UInt32 value)
        {
            Put8(static_cast<Byte>(value >> 24));
            Put8(static_cast<Byte>((value >> 16) & 0xFFu));
            Put8(static_cast<Byte>((value >> 8) & 0xFFu));
            Put8(static_cast<Byte>(value & 0xFFu));
        }
        void Put64(UInt64 value)
        {
            for (int i = 7; i >= 0; --i)
            {
                Put8(static_cast<Byte>((value >> (8 * i)) & 0xFFu));
            }
        }
        void PutText(const char* text)
        {
            for (const char* p = text; *p != '\0'; ++p)
            {
                Put8(static_cast<Byte>(*p));
            }
            Put8(0x00);
        }
        void PutHeader(GL::TzifVersion version, UInt32 isUtc, UInt32 isStd, UInt32 leap,
                       UInt32 time, UInt32 type, UInt32 chars)
        {
            Put8('T');
            Put8('Z');
            Put8('i');
            Put8('f');
            Put8(static_cast<Byte>(version));
            for (int i = 0; i < 15; ++i)
            {
                Put8(0x00);
            }
            Put32(isUtc);
            Put32(isStd);
            Put32(leap);
            Put32(time);
            Put32(type);
            Put32(chars);
        }
        [[nodiscard]] Collections::Span<const Byte> AsSpan() const
        {
            return Collections::Span<const Byte>(Buffer.Data(), Buffer.Count());
        }
    };

    namespace GL = Globalization;
    using GL::PosixTimeZone;
    using GL::PosixTzResult;

    /// <summary>解析 TZ 串（失败直接终止用例）。</summary>
    [[nodiscard]] inline PosixTzResult ParseTz(const char* text)
    {
        PosixTzResult result;
        CHECK(PosixTimeZone::TryParse(StringView(text), result));
        CHECK(result.Valid);
        return result;
    }

    // ------------------------------------------------------------------
    //  偏移符号：POSIX 西正 → 东正表示
    // ------------------------------------------------------------------

    inline void TestPosixOffsets()
    {
        const PosixTzResult utc = ParseTz("UTC0");
        CHECK(!utc.HasDst);
        CHECK(utc.StandardOffset == 0);
        CHECK(utc.StandardName == String("UTC"));
        CHECK(GL::PosixTimeZone::OffsetAt(utc, 0) == 0);

        const PosixTzResult cst = ParseTz("CST-8");
        CHECK(cst.StandardOffset == 28800);
        CHECK(cst.StandardName == String("CST"));
        CHECK(!cst.HasDst);
        CHECK(GL::PosixTimeZone::OffsetAt(cst, 1772928000) == 28800);

        // EST5 与 EST+5 同语义 → 东正 -18000
        const PosixTzResult est = ParseTz("EST5");
        const PosixTzResult estPlus = ParseTz("EST+5");
        CHECK(est.StandardOffset == -18000);
        CHECK(estPlus.StandardOffset == -18000);
        CHECK(GL::PosixTimeZone::OffsetAt(est, 0) == -18000);

        const PosixTzResult jst = ParseTz("JST-9");
        CHECK(jst.StandardOffset == 32400);
    }

    // ------------------------------------------------------------------
    //  美国规则 2026：进入 = 03-08 07:00Z、退出 = 11-01 06:00Z（手工推演）
    // ------------------------------------------------------------------

    inline void TestPosixUsRules2026()
    {
        const PosixTzResult est = ParseTz("EST5EDT,M3.2.0,M11.1.0");
        CHECK(est.HasDst);
        CHECK(est.StandardOffset == -18000);
        CHECK(est.DstOffset == -14400);  // 缺省 = 标准 + 3600
        CHECK(est.DstName == String("EDT"));

        constexpr Int64 startUtc = 1772953200;  // 2026-03-08T07:00:00Z
        constexpr Int64 endUtc = 1793512800;    // 2026-11-01T06:00:00Z

        Int64 start = 0;
        Int64 end = 0;
        GL::PosixTimeZone::TransitionsForYear(est, 2026, start, end);
        CHECK(start == startUtc);
        CHECK(end == endUtc);

        CHECK(GL::PosixTimeZone::IsDstAt(est, startUtc));
        CHECK(GL::PosixTimeZone::IsDstAt(est, startUtc + 1));
        CHECK(!GL::PosixTimeZone::IsDstAt(est, startUtc - 1));
        CHECK(!GL::PosixTimeZone::IsDstAt(est, endUtc));
        CHECK(GL::PosixTimeZone::IsDstAt(est, endUtc - 1));

        CHECK(GL::PosixTimeZone::OffsetAt(est, startUtc) == -14400);
        CHECK(GL::PosixTimeZone::OffsetAt(est, endUtc) == -18000);
        CHECK(GL::PosixTimeZone::OffsetAt(est, 1767225600) == -18000);  // 2026-01-01
    }

    // ------------------------------------------------------------------
    //  南半球环绕：AEST-10AEDT,M10.1.0,M4.1.0/3
    //  2026：进入 = 10-03（10 月第 1 个周日）02:00 AEST = 10-02T16:00Z
    //        退出 = 04-05（4 月第 1 个周日）03:00 AEDT = 04-04T16:00Z
    //  startUtc(1791036000) > endUtc(1775307600) → 环绕区间
    // ------------------------------------------------------------------

    inline void TestPosixSouthernWrap()
    {
        const PosixTzResult aest = ParseTz("AEST-10AEDT,M10.1.0,M4.1.0/3");
        CHECK(aest.HasDst);
        CHECK(aest.StandardOffset == 36000);
        CHECK(aest.DstOffset == 39600);

        Int64 start = 0;
        Int64 end = 0;
        GL::PosixTimeZone::TransitionsForYear(aest, 2026, start, end);
        CHECK(start == 1791043200);
        CHECK(end == 1775318400);
        CHECK(start > end);

        // 南半球夏季（12 月，落在 start 之后）→ DST
        const Int64 december = 1796083200;  // 2026-12-01T00:00Z
        CHECK(GL::PosixTimeZone::IsDstAt(aest, december));
        CHECK(GL::PosixTimeZone::OffsetAt(aest, december) == 39600);
        // 南半球冬季（7 月，落在 end 与下一次 start 之间）→ 标准
        const Int64 july = 1782854400;  // 2026-07-01T00:00Z
        CHECK(!GL::PosixTimeZone::IsDstAt(aest, july));
        CHECK(GL::PosixTimeZone::OffsetAt(aest, july) == 36000);
    }

    // ------------------------------------------------------------------
    //  三种日期形式：Jn / n（闰年差异）/ M5.5.0（最后一个周日）
    // ------------------------------------------------------------------

    inline void TestPosixDayForms()
    {
        // J60 永远是 3 月 1 日（不计 2/29）；n59 在闰年 2024 是 2 月 29 日
        const PosixTzResult jForm = ParseTz("EST5EDT,J60/0,J300/0");
        const PosixTzResult nForm = ParseTz("EST5EDT,59/0,300/0");

        Int64 jStart = 0;
        Int64 jEnd = 0;
        GL::PosixTimeZone::TransitionsForYear(jForm, 2024, jStart, jEnd);
        // J60 = 2024-03-01 00:00 EST = 06:00 UTC
        constexpr Int64 mar1Utc2024 = 1709251200 + 5 * 3600;
        CHECK(jStart == mar1Utc2024);

        Int64 nStart = 0;
        Int64 nEnd = 0;
        GL::PosixTimeZone::TransitionsForYear(nForm, 2024, nStart, nEnd);
        // n59（0 起）在闰年 = 2-29 00:00 EST = 05:00 UTC，比 J60 早一天
        constexpr Int64 feb29Utc2024 = 1709164800 + 5 * 3600;
        CHECK(nStart == feb29Utc2024);

        // 非闰年 2025：n59 = 3-01，与 J60 相同
        Int64 jStart2025 = 0;
        Int64 nStart2025 = 0;
        GL::PosixTimeZone::TransitionsForYear(jForm, 2025, jStart2025, jEnd);
        GL::PosixTimeZone::TransitionsForYear(nForm, 2025, nStart2025, nEnd);
        CHECK(jStart2025 == nStart2025);

        // M5.5.0 = 5 月最后一个周日 = 2026-05-31（周日），00:00 EST = 05:00Z
        const PosixTzResult lastSunday = ParseTz("EST5EDT,M5.5.0/0,M11.1.0/0");
        Int64 lastMay = 0;
        Int64 lastMayEnd = 0;
        GL::PosixTimeZone::TransitionsForYear(lastSunday, 2026, lastMay, lastMayEnd);
        constexpr Int64 may31Utc2026 = 1780203600;
        CHECK(lastMay == may31Utc2026);

        // 规则时间可带分秒：J1/1:30 → 1-01 01:30 EST = 06:30 UTC
        const PosixTzResult withTime = ParseTz("EST5EDT,J1/1:30,J365/2:15");
        Int64 timeStart = 0;
        Int64 timeEnd = 0;
        GL::PosixTimeZone::TransitionsForYear(withTime, 2026, timeStart, timeEnd);
        CHECK(timeStart == 1767225600 + 6 * 3600 + 1800);
    }

    // ------------------------------------------------------------------
    //  与 Tzif footer 组合：转换表之后由 footer 接管
    // ------------------------------------------------------------------

    inline void TestPosixWithTzifFooter()
    {
        TzMirror builder;
        // v1 兼容块（1 类型 4 字符，无转换）
        builder.PutHeader(GL::TzifVersion::V2, 0, 0, 0, 0, 1, 4);
        builder.Put32(28800u);
        builder.Put8(0u);
        builder.Put8(0u);
        builder.PutText("CST");
        // 64 位块：一条转换（2020-01-01 → +8）
        builder.PutHeader(GL::TzifVersion::V2, 0, 0, 0, 1, 1, 4);
        builder.Put64(1577836800ull);
        builder.Put8(0u);
        builder.Put32(28800u);
        builder.Put8(0u);
        builder.Put8(0u);
        builder.PutText("CST");
        // footer：美国东部规则
        builder.Put8('\n');
        for (const char* p = "EST5EDT,M3.2.0,M11.1.0"; *p != '\0'; ++p)
        {
            builder.Put8(static_cast<Byte>(*p));
        }
        builder.Put8('\n');

        GL::TzifResult result;
        CHECK(GL::TzifLayout::Parse(builder.AsSpan(), result));
        CHECK(result.Valid);
        CHECK(result.FooterPosix == String("EST5EDT,M3.2.0,M11.1.0"));

        // 转换表覆盖到 2020 → 2020-06 用转换表 +8
        CHECK(GL::TzifLayout::OffsetAt(result, 1590969600) == 28800);

        // 转换表之后由 footer 接管（美国东部）
        const PosixTzResult footer = ParseTz("EST5EDT,M3.2.0,M11.1.0");
        CHECK(GL::PosixTimeZone::OffsetAt(footer, 1772953200) == -14400);  // 2026 夏
        CHECK(GL::PosixTimeZone::OffsetAt(footer, 1767225600) == -18000);  // 2026 冬
    }

    // ------------------------------------------------------------------
    //  失败路径
    // ------------------------------------------------------------------

    inline void TestPosixFailures()
    {
        PosixTzResult result;
        CHECK(!PosixTimeZone::TryParse(StringView(""), result));
        CHECK(!PosixTimeZone::TryParse(StringView("5"), result));          // 无缩写
        CHECK(!PosixTimeZone::TryParse(StringView("EST"), result));        // 无偏移
        CHECK(!PosixTimeZone::TryParse(StringView("EST5EDT,M13.1.0,M11.1.0"), result));
        CHECK(!PosixTimeZone::TryParse(StringView("EST5EDT,M3.6.0,M11.1.0"), result));
        CHECK(!PosixTimeZone::TryParse(StringView("EST5EDT,M3.2.7,M11.1.0"), result));
        CHECK(PosixTimeZone::TryParse(StringView("EST5xyz"), result));    // xyz 是合法 DST 缩写
        CHECK(result.HasDst);
        CHECK(result.DstName == String("xyz"));
        CHECK(!PosixTimeZone::TryParse(StringView("<+05>5"), result));     // 引用形式拒绝
    }

}

/// <summary>
/// 第 143 轮测试入口：POSIX TZ 解析/求值（偏移符号、美国规则、南半球环绕、
/// 三种日期形式、Tzif footer 组合、失败路径）。
/// </summary>
inline void TestRound143()
{
    CHECK_SECTION("全球化143 / POSIX TZ 串解析与求值");
    Round143Detail::TestPosixOffsets();
    Round143Detail::TestPosixUsRules2026();
    Round143Detail::TestPosixSouthernWrap();
    Round143Detail::TestPosixDayForms();
    Round143Detail::TestPosixWithTzifFooter();
    Round143Detail::TestPosixFailures();
}
