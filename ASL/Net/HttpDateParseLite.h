// ASL/Net/HttpDateParseLite.h
// HTTP 日期解析与 IMF-fixdate 格式化工具
#ifndef ASL_NET_HTTPDATEPARSELITE_H
#define ASL_NET_HTTPDATEPARSELITE_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
namespace ASL::Net
{
    /// <summary>HTTP 日期解析与 IMF-fixdate 格式化工具。</summary>
    class HttpDateParseLite final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        HttpDateParseLite() = delete;

        /// <summary>解析 IMF-fixdate 文本为 Unix 秒时间戳。</summary>
        /// <param name="text">形如 Sun, 06 Nov 1994 08:49:37 GMT 的日期。</param>
        /// <param name="epoch">输出 Unix 秒。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseImfFixdate(StringView text, Int64& epoch) noexcept
        {
            if (text.Length() < 29) { return false; }
            SizeType space = text.IndexOf(' ');
            if (space == InvalidIndex || space + 1 >= text.Length()) { return false; }
            StringView rest = text.SubView(space + 1);
            const SizeType s2 = rest.IndexOf(' ');
            if (s2 == InvalidIndex || s2 != 2) { return false; }
            UInt32 day = 0;
            for (SizeType i = 0; i < 2; ++i) { if (rest[i] < '0' || rest[i] > '9') { return false; } day = day * 10 + static_cast<UInt32>(rest[i] - '0'); }
            rest = rest.SubView(3);
            if (rest.Length() < 21) { return false; }
            static const char* kMonths[12] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
            Int32 month = 0;
            for (Int32 m = 0; m < 12; ++m) { if (rest.SubView(0, 3) == StringView(kMonths[m])) { month = m + 1; break; } }
            if (month == 0 || rest[3] != ' ') { return false; }
            UInt32 year = 0;
            for (SizeType i = 4; i < 8; ++i) { if (rest[i] < '0' || rest[i] > '9') { return false; } year = year * 10 + static_cast<UInt32>(rest[i] - '0'); }
            if (rest[8] != ' ' || rest[11] != ':' || rest[14] != ':' || rest[17] != ' ') { return false; }
            auto two = [&](SizeType at) -> Int32 { return (rest[at] - '0') * 10 + (rest[at + 1] - '0'); };
            const Int32 hour = two(9), minute = two(12), second = two(15);
            if (hour > 23 || minute > 59 || second > 60 || rest.SubView(18, 3) != StringView("GMT")) { return false; }
            epoch = DaysFromCivil(static_cast<Int32>(year), month, static_cast<Int32>(day)) * 86400 +
                    hour * 3600 + minute * 60 + second;
            return true;
        }

        /// <summary>将公历年月日转换为自 1970-01-01 起的天数。</summary>
        /// <param name="year">年份。</param>
        /// <param name="month">月份（1-12）。</param>
        /// <param name="day">日期（1-31）。</param>
        /// <returns>天数；可含负值。</returns>
        [[nodiscard]] static Int64 DaysFromCivil(Int32 year, Int32 month, Int32 day) noexcept
        {
            year -= month <= 2 ? 1 : 0;
            const Int32 era = (year >= 0 ? year : year - 399) / 400;
            const Int32 yoe = year - era * 400;
            const Int32 mp = month + (month > 2 ? -3 : 9);
            const Int32 doy = (153 * mp + 2) / 5 + day - 1;
            const Int32 doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
            return static_cast<Int64>(era) * 146097 + doe - 719468;
        }

        /// <summary>将 Unix 秒格式化为 IMF-fixdate 文本。</summary>
        /// <param name="epoch">Unix 秒时间戳。</param>
        /// <returns>形如 Sun, 06 Nov 1994 08:49:37 GMT 的文本。</returns>
        [[nodiscard]] static String FormatImfFixdate(Int64 epoch) noexcept
        {
            static const char* kDays[7] = {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
            static const char* kMonths[12] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
            Int64 days = epoch / 86400;
            Int32 sec = static_cast<Int32>(epoch % 86400);
            if (sec < 0) { sec += 86400; --days; }
            const Int32 hour = sec / 3600, minute = (sec % 3600) / 60, second = sec % 60;
            const Int32 dow = static_cast<Int32>((days + 4) % 7);
            Int32 z = static_cast<Int32>(days + 719468);
            const Int32 era = (z >= 0 ? z : z - 146096) / 146097;
            const Int32 doe = z - era * 146097;
            const Int32 yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
            const Int32 year = yoe + era * 400;
            const Int32 doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
            const Int32 mp = (5 * doy + 2) / 153;
            const Int32 day = doy - (153 * mp + 2) / 5 + 1;
            const Int32 month = mp + (mp < 10 ? 3 : -9);
            const Int32 y = year + (month <= 2 ? 1 : 0);
            char buf[64];
            const int n = std::snprintf(buf, sizeof(buf), "%s, %02d %s %04d %02d:%02d:%02d GMT",
                                        kDays[dow], day, kMonths[month - 1], y, hour, minute, second);
            return String(buf, static_cast<SizeType>(n));
        }

        /// <summary>判断文本是否为合法 IMF-fixdate。</summary>
        /// <param name="text">日期文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsHttpDate(StringView text) noexcept
        {
            Int64 epoch = 0;
            return ParseImfFixdate(text, epoch);
        }

        /// <summary>判断日期时间戳是否已过期。</summary>
        /// <param name="epoch">目标时间戳。</param>
        /// <param name="nowEpoch">当前时间戳。</param>
        /// <returns>已过期返回 true。</returns>
        [[nodiscard]] static bool IsExpired(Int64 epoch, Int64 nowEpoch) noexcept
        {
            return epoch <= nowEpoch;
        }

    };
}
#endif  // ASL_NET_HTTPDATEPARSELITE_H
