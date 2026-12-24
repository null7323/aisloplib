// ASL/Net/HttpDateEpoch.h
// HTTP 日期与 Unix 时间戳转换
#ifndef ASL_NET_HTTPDATEEPOCH_H
#define ASL_NET_HTTPDATEEPOCH_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>HTTP 日期与 Unix 时间戳转换工具。</summary>
    class HttpDateEpoch final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpDateEpoch() = delete;
        /// <summary>解析 IMF-fixdate 为 Unix 秒。</summary>
        /// <param name="text">日期文本，如 Sun, 06 Nov 1994 08:49:37 GMT。</param>
        /// <param name="epochSeconds">输出 Unix 秒。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, Int64& epochSeconds) noexcept
        {
            epochSeconds = 0;
            text = Trim(text);
            if (text.Length() != 29) { return false; }
            if (text[3] != ',' || text[4] != ' ' || text[7] != ' ' || text[11] != ' ' ||
                text[16] != ' ' || text[19] != ':' || text[22] != ':' || text[25] != ' ')
            {
                return false;
            }
            if (!EqualsIgnoreCase(text.SubView(26, 3), StringView("GMT"))) { return false; }
            UInt32 day = 0, year = 0, hour = 0, minute = 0, second = 0;
            if (!ParseFixed(text.SubView(5, 2), day) || !ParseFixed(text.SubView(12, 4), year) ||
                !ParseFixed(text.SubView(17, 2), hour) || !ParseFixed(text.SubView(20, 2), minute) ||
                !ParseFixed(text.SubView(23, 2), second)) { return false; }
            const UInt32 month = MonthIndex(text.SubView(8, 3));
            if (month == 0 || day == 0 || day > DaysInMonth(year, month) ||
                hour > 23 || minute > 59 || second > 59 || year < 1970) { return false; }
            const Int64 days = DaysFromCivil(static_cast<Int64>(year), month, day);
            epochSeconds = days * 86400 + static_cast<Int64>(hour) * 3600 +
                           static_cast<Int64>(minute) * 60 + second;
            return true;
        }
        /// <summary>把 Unix 秒格式化为 IMF-fixdate。</summary>
        /// <param name="epochSeconds">Unix 秒。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数；负时间戳返回 0。</returns>
        static SizeType Format(Int64 epochSeconds, String& output)
        {
            output.Clear();
            if (epochSeconds < 0) { return 0; }
            const Int64 days = epochSeconds / 86400;
            UInt32 rem = static_cast<UInt32>(epochSeconds % 86400);
            const UInt32 hour = rem / 3600;
            rem %= 3600;
            const UInt32 minute = rem / 60;
            const UInt32 second = rem % 60;
            Int64 year = 0;
            UInt32 month = 0, day = 0;
            CivilFromDays(days, year, month, day);
            static const char* weekdays[7] = {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
            static const char* months[12] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
            const UInt32 weekday = static_cast<UInt32>(((days + 4) % 7 + 7) % 7);
            output.Append(StringView(weekdays[weekday]));
            output.Append(StringView(", "));
            output.PushBack(static_cast<char>('0' + (day / 10)));
            output.PushBack(static_cast<char>('0' + (day % 10)));
            output.PushBack(' ');
            output.Append(StringView(months[month - 1]));
            output.PushBack(' ');
            AppendFour(static_cast<UInt32>(year), output);
            output.PushBack(' ');
            AppendTwo(hour, output);
            output.PushBack(':');
            AppendTwo(minute, output);
            output.PushBack(':');
            AppendTwo(second, output);
            output.Append(StringView(" GMT"));
            return output.Length();
        }
        /// <summary>月份英文缩写转序号（1-12）。</summary>
        /// <param name="name">三字母月份名。</param>
        /// <returns>月份序号；非法返回 0。</returns>
        [[nodiscard]] static UInt32 MonthIndex(StringView name) noexcept
        {
            if (name.Length() != 3) { return 0; }
            static const char* months[12] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
            for (UInt32 i = 0; i < 12; ++i)
            {
                if (EqualsIgnoreCase(name, StringView(months[i]))) { return i + 1; }
            }
            return 0;
        }
        /// <summary>月份序号转英文缩写。</summary>
        /// <param name="month">月份（1-12）。</param>
        /// <returns>缩写；非法返回空视图。</returns>
        [[nodiscard]] static StringView MonthName(UInt32 month) noexcept
        {
            static const char* months[12] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
            if (month < 1 || month > 12) { return StringView(); }
            return StringView(months[month - 1]);
        }
    private:
        /// <summary>去除首尾空白。</summary>
        /// <param name="text">输入视图。</param>
        /// <returns>裁剪结果。</returns>
        [[nodiscard]] static StringView Trim(StringView text) noexcept
        {
            SizeType begin = 0, end = text.Length();
            while (begin < end && (text[begin] == ' ' || text[begin] == '\t')) { ++begin; }
            while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.SubView(begin, end - begin);
        }
        /// <summary>忽略大小写比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>一致返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                char a = left[i], b = right[i];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
        /// <summary>解析定宽十进制数。</summary>
        /// <param name="text">数字视图。</param>
        /// <param name="value">输出值。</param>
        /// <returns>全为数字返回 true。</returns>
        [[nodiscard]] static bool ParseFixed(StringView text, UInt32& value) noexcept
        {
            value = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return false; }
                value = value * 10 + static_cast<UInt32>(text[i] - '0');
            }
            return true;
        }
        /// <summary>判断闰年。</summary>
        /// <param name="year">年份。</param>
        /// <returns>闰年返回 true。</returns>
        [[nodiscard]] static bool IsLeap(UInt32 year) noexcept
        {
            return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
        }
        /// <summary>返回月份天数。</summary>
        /// <param name="year">年份。</param>
        /// <param name="month">月份。</param>
        /// <returns>天数；非法月份返回 0。</returns>
        [[nodiscard]] static UInt32 DaysInMonth(UInt32 year, UInt32 month) noexcept
        {
            static const UInt32 days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
            if (month < 1 || month > 12) { return 0; }
            if (month == 2 && IsLeap(year)) { return 29; }
            return days[month - 1];
        }
        /// <summary>公历日期转自 1970-01-01 的天数。</summary>
        /// <param name="year">年。</param>
        /// <param name="month">月。</param>
        /// <param name="day">日。</param>
        /// <returns>天数。</returns>
        [[nodiscard]] static Int64 DaysFromCivil(Int64 year, UInt32 month, UInt32 day) noexcept
        {
            year -= month <= 2 ? 1 : 0;
            const Int64 era = (year >= 0 ? year : year - 399) / 400;
            const UInt32 yoe = static_cast<UInt32>(year - era * 400);
            const UInt32 doy = (153u * (month + (month > 2 ? static_cast<UInt32>(-3) : 9u)) + 2u) / 5u + day - 1u;
            const UInt32 doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
            return era * 146097 + static_cast<Int64>(doe) - 719468;
        }
        /// <summary>天数转公历日期。</summary>
        /// <param name="days">自 1970-01-01 天数。</param>
        /// <param name="year">输出年。</param>
        /// <param name="month">输出月。</param>
        /// <param name="day">输出日。</param>
        /// <returns>无返回值。</returns>
        static void CivilFromDays(Int64 days, Int64& year, UInt32& month, UInt32& day) noexcept
        {
            const Int64 z = days + 719468;
            const Int64 era = (z >= 0 ? z : z - 146096) / 146097;
            const UInt32 doe = static_cast<UInt32>(z - era * 146097);
            const UInt32 yoe = (doe - doe / 1460u + doe / 36524u - doe / 146096u) / 365u;
            year = static_cast<Int64>(yoe) + era * 400;
            const UInt32 doy = doe - (365u * yoe + yoe / 4u - yoe / 100u);
            const UInt32 mp = (5u * doy + 2u) / 153u;
            day = doy - (153u * mp + 2u) / 5u + 1u;
            month = mp < 10u ? mp + 3u : mp - 9u;
            if (month <= 2u) { ++year; }
        }
        /// <summary>追加两位零填充数字。</summary>
        /// <param name="value">数值。</param>
        /// <param name="output">目标字符串。</param>
        /// <returns>无返回值。</returns>
        static void AppendTwo(UInt32 value, String& output)
        {
            output.PushBack(static_cast<char>('0' + (value / 10) % 10));
            output.PushBack(static_cast<char>('0' + value % 10));
        }
        /// <summary>追加四位零填充数字。</summary>
        /// <param name="value">数值。</param>
        /// <param name="output">目标字符串。</param>
        /// <returns>无返回值。</returns>
        static void AppendFour(UInt32 value, String& output)
        {
            output.PushBack(static_cast<char>('0' + (value / 1000) % 10));
            output.PushBack(static_cast<char>('0' + (value / 100) % 10));
            output.PushBack(static_cast<char>('0' + (value / 10) % 10));
            output.PushBack(static_cast<char>('0' + value % 10));
        }
    };
}
#endif  // ASL_NET_HTTPDATEEPOCH_H
