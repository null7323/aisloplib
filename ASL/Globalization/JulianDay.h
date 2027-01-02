#pragma once

// ============================================================================
//  ASL/Globalization/JulianDay.h
//  JulianDay —— 儒略日（Julian Day Number / Julian Date）与公历 / 儒略历互转
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 儒略日以"中午 12:00 UT"为整数边界：日历日 D 对应的儒略日数 JDN 是
//     该日**中午**的整数值，故任一 UT 瞬时的儒略日为
//         JD = JDN - 0.5 + fraction        (fraction ∈ [0,1)，当日 UT 小数)
//     这保证 Meeus 算例 1957-10-04.81 UT → JD 2436116.31 精确成立，
//     且 J2000.0（2000-01-01 12:00 UT）恰为 2451545.0。
//  2. 年份采用"天文年编号"：1 BC 记作 year 0，2 BC 记作 -1，依此类推；
//     This is the convention used by Meeus Ch.7 and by the JDN formulas.
//     因此 from JD 反推时年份可以是 0 或负数。
//  3. 整数公式取 Fliegel & Van Flandern (1968) 的 400 年 / 146097 日
//     （公历）与 4 年 / 1461 日（儒略历）循环分解，但用 era 平移 + floor
//     除法实现，避免 C++ 整除向零截断在负年份上的语义陷阱；结果与
//     Fliegel-Van Flandern 的 -32075 / -32083 形式逐日一致。
//  4. 逆变换用闭式整数式（Hinnant civil_from_days 及其儒略历对应式），
//     而非浮点 floor(365.25*y)，因此全程无舍入误差。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"

#include <cmath>

namespace ASL::Globalization
{
    /// <summary>
    /// 儒略日的分解结果：日历年月日 + 日内 UT 小数部分。
    /// </summary>
    /// <remarks>
    /// 对应一次 ToGregorian / ToJulian 调用的返回值。Fraction 与 Year/Month/Day
    /// 同属一个 JD 瞬时，关系恒为 JD = JDN(Year,Month,Day) - 0.5 + Fraction。
    /// </remarks>
    struct JulianDayParts final
    {
        /// <summary>天文年编号的年份（1 BC = 0，更早为负数）。</summary>
        Int32 Year;

        /// <summary>月份（1..12）与日（1..该月天数）。</summary>
        UInt8 Month, Day;

        /// <summary>日内 UT 小数部分，取值 [0,1)；0 为当日 00:00 UT。</summary>
        Float64 Fraction;
    };

    namespace Implementation
    {
        /// <summary>对正除数做数学上的向下取整除法（floor division）。</summary>
        /// <param name="dividend">被除数，可为负。</param>
        /// <param name="divisor">除数，必须为正。</param>
        /// <returns>不大于 dividend/divisor 的最大整数。</returns>
        /// <remarks>
        /// C++ 的整数除法向零截断，而 era 分解需要 floor 语义；负余数时把商
        /// 再减一即可。这是让公历 / 儒略历公式在公元前年份仍然正确的关键。
        /// </remarks>
        [[nodiscard]] inline Int64 FloorDiv(Int64 dividend, Int64 divisor) noexcept
        {
            Int64 quotient = dividend / divisor;
            if (dividend % divisor < 0)
            {
                --quotient;
            }
            return quotient;
        }

        /// <summary>判断天文年份是否为公历闰年（proleptic Gregorian）。</summary>
        /// <param name="year">天文年编号的年份。</param>
        /// <returns>是闰年返回 true。</returns>
        /// <remarks>
        /// 能被 4 整除且（不能被 100 整除，或能被 400 整除）。year 为负数时
        /// C++ 的 % 所得余数为负，但判零不受影响，故无需特殊处理。
        /// </remarks>
        [[nodiscard]] inline bool IsGregorianLeapYear(Int64 year) noexcept
        {
            return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
        }

        /// <summary>判断天文年份是否为儒略历闰年。</summary>
        /// <param name="year">天文年编号的年份。</param>
        /// <returns>是闰年返回 true。</returns>
        /// <remarks>
        /// 儒略历每 4 年一闰（无百年例外），这正是它与公历渐行渐远的原因，
        /// 也是 CalendarGap 每过一个公历百年（1700/1800/1900...）加一的根源。
        /// </remarks>
        [[nodiscard]] inline bool IsJulianLeapYear(Int64 year) noexcept
        {
            return year % 4 == 0;
        }

        /// <summary>返回指定历法下某年某月的天数。</summary>
        /// <param name="year">天文年编号的年份。</param>
        /// <param name="month">月份，必须已在 [1,12] 内（由 ValidateDate 保证）。</param>
        /// <param name="gregorian">true 用公历闰年规则，false 用儒略历。</param>
        /// <returns>该月的天数（28/29/30/31）。</returns>
        /// <remarks>供 ValidateDate 做日边界检查使用，避免越界访问月份表。</remarks>
        [[nodiscard]] inline UInt8 DaysInMonth(Int64 year, UInt8 month, bool gregorian) noexcept
        {
            constexpr UInt8 lengths[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
            if (month == 2)
            {
                bool leap = gregorian ? IsGregorianLeapYear(year)
                                      : IsJulianLeapYear(year);
                if (leap)
                {
                    return 29;
                }
            }
            return lengths[month - 1];
        }

        /// <summary>校验日历日期的月份与日是否合法。</summary>
        /// <param name="year">天文年编号的年份（任意 Int32 均合法）。</param>
        /// <param name="month">月份，必须在 [1,12]。</param>
        /// <param name="day">日，必须在 [1, 该月天数]。</param>
        /// <param name="gregorian">用哪种历法的闰年规则检查 2 月。</param>
        /// <returns>无返回值；非法时抛出 Runtime::ArgumentOutOfRangeException。</returns>
        /// <remarks>
        /// 年份不设边界：天文年编号允许 0 与负数。月份 / 日的越界统一走
        /// ThrowHelper 的冷路径抛出，不污染正常转换的热路径代码尺寸。
        /// </remarks>
        inline void ValidateDate(Int32 year, UInt8 month, UInt8 day, bool gregorian)
        {
            (void)year;
            if (month < 1 || month > 12)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("month");
            }
            UInt8 maximum = DaysInMonth(static_cast<Int64>(year), month, gregorian);
            if (day < 1 || day > maximum)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("day");
            }
        }

        /// <summary>校验日内小数是否位于 [0,1)。</summary>
        /// <param name="fraction">待校验的日内 UT 小数。</param>
        /// <returns>无返回值；非法时抛出 Runtime::ArgumentOutOfRangeException。</returns>
        /// <remarks>
        /// 用 !(fraction &gt;= 0 &amp;&amp; fraction &lt; 1) 而非 fraction &lt; 0 ||
        /// fraction &gt;= 1，这样 NaN 也会被判为非法，避免把 NaN 传进 JDN 计算。
        /// </remarks>
        inline void ValidateFraction(Float64 fraction)
        {
            if (!(fraction >= 0.0 && fraction < 1.0))
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("fraction");
            }
        }

        /// <summary>公历日期 → 整数儒略日数 JDN。</summary>
        /// <param name="year">天文年编号的年份。</param>
        /// <param name="month">月份 [1,12]。</param>
        /// <param name="day">日 [1, 该月天数]。</param>
        /// <returns>该公历日中午对应的整数 JDN。</returns>
        /// <remarks>
        /// 采用 Fliegel &amp; Van Flandern (1968) 的 400 年 = 146097 日循环分解，
        /// 但以 era = floor(y/400) 平移得到恒为正的年内序号，从而对负年份也
        /// 成立。常数 1721120 = 2440588（1970-01-01 的 JDN） - 719468。
        /// </remarks>
        [[nodiscard]] inline Int64 GregorianJdn(Int32 year, UInt8 month, UInt8 day) noexcept
        {
            Int64 y = static_cast<Int64>(year);
            Int64 m = static_cast<Int64>(month);

            // 1、2 月视作上一年的 13、14 月，使闰日落在年末。
            y -= (m <= 2) ? 1 : 0;

            Int64 era = (y >= 0 ? y : y - 399) / 400;   // floor(y / 400)
            Int64 yearOfEra = y - era * 400;            // [0, 399]
            Int64 shiftedMonth = m + (m > 2 ? -3 : 9);  // 3月=0 ... 2月=11
            Int64 dayOfYear = (153 * shiftedMonth + 2) / 5
                            + static_cast<Int64>(day) - 1;               // [0, 365]
            Int64 dayOfEra = yearOfEra * 365 + yearOfEra / 4
                           - yearOfEra / 100 + dayOfYear;                // [0, 146096]
            return era * 146097 + dayOfEra + 1721120;
        }

        /// <summary>儒略历日期 → 整数儒略日数 JDN。</summary>
        /// <param name="year">天文年编号的年份。</param>
        /// <param name="month">月份 [1,12]。</param>
        /// <param name="day">日 [1, 该月天数]。</param>
        /// <returns>该儒略历日中午对应的整数 JDN。</returns>
        /// <remarks>
        /// 与公历同构，但循环是 4 年 = 1461 日（儒略历每 4 年一闰）。
        /// 常数 1721118 由 Fliegel-Van Flandern 儒略历形式（-32083）等价推出，
        /// 使儒略历 1582-10-05 与公历 1582-10-15 同得 JDN 2299161。
        /// </remarks>
        [[nodiscard]] inline Int64 JulianJdn(Int32 year, UInt8 month, UInt8 day) noexcept
        {
            Int64 y = static_cast<Int64>(year);
            Int64 m = static_cast<Int64>(month);

            y -= (m <= 2) ? 1 : 0;

            Int64 era = (y >= 0 ? y : y - 3) / 4;       // floor(y / 4)
            Int64 yearOfEra = y - era * 4;              // [0, 3]
            Int64 shiftedMonth = m + (m > 2 ? -3 : 9);  // 3月=0 ... 2月=11
            Int64 dayOfYear = (153 * shiftedMonth + 2) / 5
                            + static_cast<Int64>(day) - 1;               // [0, 365]
            Int64 dayOfEra = yearOfEra * 365 + yearOfEra / 4 + dayOfYear; // [0, 1460]
            return era * 1461 + dayOfEra + 1721118;
        }

        /// <summary>整数 JDN → 公历日期（不含日内小数）。</summary>
        /// <param name="jdn">整数儒略日数。</param>
        /// <returns>分解出的年月日，Fraction 置 0。</returns>
        /// <remarks>
        /// Hinnant civil_from_days 的闭式逆变换，是 GregorianJdn 的严格逆运算。
        /// 全程整数运算，不用 Meeus 的 floor(365.25*y) 浮点式，故无舍入误差。
        /// </remarks>
        [[nodiscard]] inline JulianDayParts GregorianFromJdn(Int64 jdn) noexcept
        {
            Int64 z = jdn - 2440588;   // 转为"距 1970-01-01 的天数"
            z += 719468;               // 平移到正数，便于 era 分解
            Int64 era = (z >= 0 ? z : z - 146096) / 146097;   // floor(z / 146097)
            Int64 dayOfEra = z - era * 146097;                          // [0, 146096]
            Int64 yearOfEra = (dayOfEra - dayOfEra / 1460
                                        + dayOfEra / 36524
                                        - dayOfEra / 146096) / 365;    // [0, 399]
            Int64 y = yearOfEra + era * 400;
            Int64 dayOfYear = dayOfEra - (365 * yearOfEra
                                          + yearOfEra / 4
                                          - yearOfEra / 100);            // [0, 365]
            Int64 monthPrime = (5 * dayOfYear + 2) / 153;                // [0, 11]
            Int64 d = dayOfYear - (153 * monthPrime + 2) / 5 + 1;        // [1, 31]
            Int64 m = monthPrime + (monthPrime < 10 ? 3 : -9);           // [1, 12]
            y += (m <= 2) ? 1 : 0;                                       // 还原 1、2 月

            JulianDayParts result{};
            result.Year = static_cast<Int32>(y);
            result.Month = static_cast<UInt8>(m);
            result.Day = static_cast<UInt8>(d);
            result.Fraction = 0.0;
            return result;
        }

        /// <summary>整数 JDN → 儒略历日期（不含日内小数）。</summary>
        /// <param name="jdn">整数儒略日数。</param>
        /// <returns>分解出的年月日，Fraction 置 0。</returns>
        /// <remarks>
        /// 经典 JDN→儒略历闭式逆式（先平移 +32082 再做 1461/153 分解），
        /// 除法改用 FloorDiv 以覆盖公元前年份；是 JulianJdn 的严格逆运算。
        /// </remarks>
        [[nodiscard]] inline JulianDayParts JulianFromJdn(Int64 jdn) noexcept
        {
            Int64 c = jdn + 32082;
            Int64 d = FloorDiv(4 * c + 3, 1461);
            Int64 e = c - FloorDiv(1461 * d, 4);
            Int64 m = FloorDiv(5 * e + 2, 153);          // [0, 11]
            Int64 day = e - FloorDiv(153 * m + 2, 5) + 1;
            Int64 month = m + 3 - 12 * FloorDiv(m, 10);
            Int64 year = d - 4800 + FloorDiv(m, 10);

            JulianDayParts result{};
            result.Year = static_cast<Int32>(year);
            result.Month = static_cast<UInt8>(month);
            result.Day = static_cast<UInt8>(day);
            result.Fraction = 0.0;
            return result;
        }
    }  // namespace Implementation

    /// <summary>
    /// 儒略日工具类：公历 / 儒略历与儒略日（JD / JDN）之间的静态互转。
    /// </summary>
    /// <remarks>
    /// 全部函数为 static，类不可实例化。年份一律使用天文年编号（1 BC = 0）。
    /// 算法依据 Meeus《Astronomical Algorithms》Ch.7 与 Fliegel &amp; Van
    /// Flandern (1968) 的整数 JDN 公式；内部以 era + floor 除法实现以覆盖负年份。
    /// </remarks>
    class JulianDay final
    {
    public:
        /// <summary>公历日期（可含日内小数）→ 儒略日 JD。</summary>
        /// <param name="year">天文年编号的年份（1 BC = 0，可为负）。</param>
        /// <param name="month">月份 [1,12]。</param>
        /// <param name="day">日 [1, 该月天数]。</param>
        /// <param name="fraction">日内 UT 小数 [0,1)，0 为当日 00:00 UT。</param>
        /// <returns>对应的儒略日 JD，例如 2000-01-01 12:00 UT → 2451545.0。</returns>
        /// <remarks>
        /// JD = JDN - 0.5 + fraction。JDN 用 Fliegel-Van Flandern 的 400 年循环
        /// 整数式求得，故 1957-10-04.81 UT 精确得到 Meeus 的 2436116.31。
        /// 月份 / 日越界或 fraction 不在 [0,1) 抛 Runtime::ArgumentException。
        /// </remarks>
        [[nodiscard]] static Float64 FromGregorian(Int32 year, UInt8 month, UInt8 day,
                                                   Float64 fraction = 0.0)
        {
            Implementation::ValidateDate(year, month, day, true);
            Implementation::ValidateFraction(fraction);
            return static_cast<Float64>(Implementation::GregorianJdn(year, month, day))
                 - 0.5 + fraction;
        }

        /// <summary>儒略日 JD → 公历日期 + 日内 UT 小数。</summary>
        /// <param name="jd">儒略日（有限值，且落在可表示的 JDN 范围内）。</param>
        /// <returns>公历年月日与 Fraction，满足 FromGregorian(结果) == jd。</returns>
        /// <remarks>
        /// 令 shifted = jd + 0.5，JDN = floor(shifted)，Fraction = shifted - JDN，
        /// 再用闭式逆变换求年月日。有限性 / 范围检查防止 NaN 或超大值把
        /// 浮点转成 Int64 时产生未定义行为；非法 jd 抛 Runtime::ArgumentException。
        /// </remarks>
        [[nodiscard]] static JulianDayParts ToGregorian(Float64 jd)
        {
            if (!std::isfinite(jd) || jd < -9.0e15 || jd > 9.0e15)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("jd");
            }

            Float64 shifted = jd + 0.5;
            Int64 jdn = static_cast<Int64>(std::floor(shifted));
            Float64 fraction = shifted - static_cast<Float64>(jdn);

            JulianDayParts result = Implementation::GregorianFromJdn(jdn);
            result.Fraction = fraction;
            return result;
        }

        /// <summary>儒略历日期（可含日内小数）→ 儒略日 JD。</summary>
        /// <param name="year">天文年编号的年份（1 BC = 0，可为负）。</param>
        /// <param name="month">月份 [1,12]。</param>
        /// <param name="day">日 [1, 该月天数]。</param>
        /// <param name="fraction">日内 UT 小数 [0,1)。</param>
        /// <returns>对应的儒略日 JD。</returns>
        /// <remarks>
        /// 与 FromGregorian 同构，仅 JDN 改由 4 年 = 1461 日的儒略历循环式求得。
        /// 儒略历 1582-10-05 与公历 1582-10-15 因此得到相同的 JDN 2299161。
        /// 非法月份 / 日 / fraction 抛 Runtime::ArgumentException。
        /// </remarks>
        [[nodiscard]] static Float64 FromJulian(Int32 year, UInt8 month, UInt8 day,
                                                Float64 fraction = 0.0)
        {
            Implementation::ValidateDate(year, month, day, false);
            Implementation::ValidateFraction(fraction);
            return static_cast<Float64>(Implementation::JulianJdn(year, month, day))
                 - 0.5 + fraction;
        }

        /// <summary>儒略日 JD → 儒略历日期 + 日内 UT 小数。</summary>
        /// <param name="jd">儒略日（有限值，且落在可表示的 JDN 范围内）。</param>
        /// <returns>儒略历年月日与 Fraction，满足 FromJulian(结果) == jd。</returns>
        /// <remarks>
        /// 拆分 JD 的方式与 ToGregorian 完全相同，仅日期逆变换换成儒略历
        /// 闭式式（+32082 平移 + FloorDiv），保障正负年份都能精确往返。
        /// 非法 jd 抛 Runtime::ArgumentException。
        /// </remarks>
        [[nodiscard]] static JulianDayParts ToJulian(Float64 jd)
        {
            if (!std::isfinite(jd) || jd < -9.0e15 || jd > 9.0e15)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("jd");
            }

            Float64 shifted = jd + 0.5;
            Int64 jdn = static_cast<Int64>(std::floor(shifted));
            Float64 fraction = shifted - static_cast<Float64>(jdn);

            JulianDayParts result = Implementation::JulianFromJdn(jdn);
            result.Fraction = fraction;
            return result;
        }

        /// <summary>某公历日期所处历法下，儒略历比公历超前（落后）的天数差。</summary>
        /// <param name="year">公历年份（天文年编号）。</param>
        /// <param name="month">公历月份 [1,12]。</param>
        /// <param name="day">公历日 [1, 该月天数]。</param>
        /// <returns>1582-10-15 之前返回 0；之后返回 10/11/12/13/...</returns>
        /// <remarks>
        /// 1582-10-15 之前通行儒略历、无改历差，故返回 0。改历后按 Meeus Ch.7
        /// 的修正式 floor(Y/100) - floor(Y/400) - 2：1582 年为 10 天，1900 年起
        /// 为 13 天（每遇一个公历平百年 1700/1800/1900/2100... 再加一）。
        /// 非法日期抛 Runtime::ArgumentException。
        /// </remarks>
        [[nodiscard]] static Int32 CalendarGap(Int32 year, UInt8 month, UInt8 day)
        {
            Implementation::ValidateDate(year, month, day, true);

            // 1582-10-15 为公历启用日；此前的日期仍属儒略历，差为 0。
            if (year < 1582 || (year == 1582 && (month < 10 || (month == 10 && day < 15))))
            {
                return 0;
            }

            Int64 y = static_cast<Int64>(year);
            return static_cast<Int32>(y / 100 - y / 400 - 2);
        }
    };
}  // namespace ASL::Globalization
