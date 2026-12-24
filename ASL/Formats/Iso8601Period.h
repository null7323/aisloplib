// ASL/Formats/Iso8601Period.h
// ISO 8601 持续时间（PnYnMnDTnHnMnS）
#ifndef ASL_FORMATS_ISO8601PERIOD_H
#define ASL_FORMATS_ISO8601PERIOD_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ISO 8601 持续时间。</summary>
    struct Iso8601Period
    {
        /// <summary>年（按 365 天折算）。</summary>
        Int64 Years = 0;
        /// <summary>月（按 30 天折算）。</summary>
        Int64 Months = 0;
        /// <summary>日。</summary>
        Int64 Days = 0;
        /// <summary>时。</summary>
        Int64 Hours = 0;
        /// <summary>分。</summary>
        Int64 Minutes = 0;
        /// <summary>秒（可含小数，保留整数部分）。</summary>
        double Seconds = 0.0;
        /// <summary>是否带 T 段。</summary>
        bool HasTimePart = false;

        /// <summary>解析 ISO 8601 持续时间。</summary>
        /// <param name="text">文本（如 P1Y2M3DT4H5M6S）。</param>
        /// <returns>解析成功返回 true。</returns>
        static bool Parse(StringView text, Iso8601Period& period)
        {
            period = Iso8601Period();
            const StringView body = text.Trim();
            if (body.Length() < 2) { return false; }
            if (body.Data()[0] != 'P' && body.Data()[0] != 'p') { return false; }
            SizeType index = 1;
            while (index < body.Length())
            {
                if (body.Data()[index] == 'T' || body.Data()[index] == 't')
                {
                    period.HasTimePart = true;
                    ++index;
                    continue;
                }
                const SizeType begin = index;
                bool digits = false;
                while (index < body.Length()
                       && ((body.Data()[index] >= '0' && body.Data()[index] <= '9')
                           || body.Data()[index] == '.' || body.Data()[index] == ','))
                {
                    digits = true;
                    ++index;
                }
                if (!digits || index >= body.Length()) { return false; }
                const StringView number = body.SubString(begin, index - begin);
                const char unit = body.Data()[index++];
                switch (unit)
                {
                case 'Y': case 'y': period.Years = ToInt(number); break;
                case 'M': case 'm':
                    if (period.HasTimePart) { period.Minutes = ToInt(number); }
                    else { period.Months = ToInt(number); }
                    break;
                case 'W': case 'w': period.Days += ToInt(number) * 7; break;
                case 'D': case 'd': period.Days = ToInt(number); break;
                case 'H': case 'h': period.Hours = ToInt(number); break;
                case 'S': case 's': period.Seconds = ToDouble(number); break;
                default: return false;
                }
            }
            return true;
        }
        /// <summary>折算为总秒数（年 365 天、月 30 天）。</summary>
        /// <returns>秒数。</returns>
        [[nodiscard]] double TotalSeconds() const noexcept
        {
            const double days = static_cast<double>(Years) * 365.0
                + static_cast<double>(Months) * 30.0 + static_cast<double>(Days);
            return days * 86400.0 + static_cast<double>(Hours) * 3600.0
                + static_cast<double>(Minutes) * 60.0 + Seconds;
        }
    private:
        /// <summary>整数解析。</summary>
        /// <param name="text">文本。</param>
        /// <returns>值。</returns>
        static Int64 ToInt(StringView text) noexcept
        {
            Int64 value = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text.Data()[index];
                if (ch < '0' || ch > '9') { break; }
                value = value * 10 + (ch - '0');
            }
            return value;
        }
        /// <summary>小数解析。</summary>
        /// <param name="text">文本。</param>
        /// <returns>值。</returns>
        static double ToDouble(StringView text) noexcept
        {
            double value = 0.0;
            bool fraction = false;
            double scale = 1.0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text.Data()[index];
                if (ch == '.' || ch == ',')
                {
                    fraction = true;
                    continue;
                }
                if (ch < '0' || ch > '9') { break; }
                if (fraction)
                {
                    scale *= 10.0;
                    value += static_cast<double>(ch - '0') / scale;
                }
                else
                {
                    value = value * 10.0 + static_cast<double>(ch - '0');
                }
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_ISO8601PERIOD_H
