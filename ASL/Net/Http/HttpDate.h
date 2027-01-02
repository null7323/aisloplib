#pragma once

// ============================================================================
//  ASL/Net/Http/HttpDate.h
//  HTTP-date 解析与生成（RFC 9110 §5.6.7）
//
//  为什么独立成头
//  --------------------------------------------------------------------------
//    Retry-After、If-Modified-Since、Last-Modified、Expires、Date、Set-Cookie
//    的 expires 都用同一套日期格式；把解析器塞在某一个头里，其它头只能复制。
//    本头提供双向转换，RetryAfter.h 已改为委托这里。
//
//  支持的三种格式
//  --------------------------------------------------------------------------
//    IMF-fixdate   Sun, 06 Nov 1994 08:49:37 GMT   （首选，也是 Format 的输出）
//    RFC 850       Sunday, 06-Nov-94 08:49:37 GMT （历史）
//    asctime       Sun Nov  6 08:49:37 1994       （历史）
//
//  语义约定
//  --------------------------------------------------------------------------
//    * 一律按 GMT/UTC 解释；星期名只做格式容错，不校验与日期是否吻合；
//    * 两位年份 50..99 → 19xx，00..49 → 20xx；
//    * 非法日期（2 月 30 日等）、越界时分秒、非 GMT 时区都返回 false；
//    * 用 DateOnly 的 DayNumber 计算 Unix 天数，不自己实现闰年公式。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"
#include "../../Time/DateOnly.h"
#include "../../Time/DateTime.h"

#include <cstdio>
#include <limits>
#include <string>
#include <vector>

namespace ASL::Net::Http
{
    /// <summary>HTTP-date 解析与格式化。</summary>
    class HttpDate final
    {
    private:
        /// <summary>字符是否为空白。</summary>
        /// <param name="c">字符。</param>
        /// <returns>是空白时 true。</returns>
        [[nodiscard]] static bool IsSpace(char c) noexcept
        {
            return c == ' ' || c == '\t' || c == '\r' || c == '\n';
        }

        /// <summary>字符是否为数字。</summary>
        /// <param name="c">字符。</param>
        /// <returns>是数字时 true。</returns>
        [[nodiscard]] static bool IsDigit(char c) noexcept
        {
            return c >= '0' && c <= '9';
        }

        /// <summary>去掉首尾空白。</summary>
        /// <param name="data">字节串。</param>
        /// <param name="length">长度。</param>
        /// <param name="start">输出起点。</param>
        /// <param name="end">输出终点（开区间）。</param>
        static void Trim(const char* data, SizeType length, SizeType& start,
                         SizeType& end) noexcept
        {
            start = 0;
            end = length;
            while (start < end && IsSpace(data[start])) { ++start; }
            while (end > start && IsSpace(data[end - 1])) { --end; }
        }

        /// <summary>解析无符号十进制整数。</summary>
        /// <param name="token">数字串。</param>
        /// <param name="value">输出值。</param>
        /// <param name="limit">上限。</param>
        /// <returns>全为数字且未溢出时 true。</returns>
        [[nodiscard]] static bool ParseUnsigned(const std::string& token, UInt64& value,
                                                UInt64 limit) noexcept
        {
            if (token.empty()) { return false; }
            UInt64 result = 0;
            for (const char c : token)
            {
                if (!IsDigit(c)) { return false; }
                const UInt64 digit = static_cast<UInt64>(c - '0');
                if (result > (limit - digit) / 10u) { return false; }
                result = result * 10u + digit;
            }
            value = result;
            return true;
        }

        /// <summary>按空格 / 逗号 / 连字符 / 冒号分词。</summary>
        /// <param name="data">字节串。</param>
        /// <param name="start">起点。</param>
        /// <param name="end">终点（开区间）。</param>
        /// <returns>词列表。</returns>
        [[nodiscard]] static std::vector<std::string> Tokenize(const char* data,
                                                               SizeType start,
                                                               SizeType end)
        {
            std::vector<std::string> tokens;
            std::string current;
            for (SizeType i = start; i < end; ++i)
            {
                const char c = data[i];
                if (IsSpace(c) || c == ',' || c == '-' || c == ':')
                {
                    if (!current.empty())
                    {
                        tokens.push_back(current);
                        current.clear();
                    }
                }
                else
                {
                    current.push_back(c);
                }
            }
            if (!current.empty()) { tokens.push_back(current); }
            return tokens;
        }

        /// <summary>大小写不敏感比较。</summary>
        /// <param name="left">左串。</param>
        /// <param name="right">右串（小写）。</param>
        /// <returns>相等时 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(const std::string& left,
                                                   const char* right) noexcept
        {
            SizeType index = 0;
            for (; right[index] != '\0'; ++index)
            {
                if (index >= left.size()) { return false; }
                char a = left[index];
                char b = right[index];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return index == left.size();
        }

        /// <summary>月份名前三个字母转 1..12。</summary>
        /// <param name="token">月份名。</param>
        /// <param name="month">输出月份。</param>
        /// <returns>识别成功时 true。</returns>
        [[nodiscard]] static bool TryParseMonth(const std::string& token,
                                                Int32& month) noexcept
        {
            static const char* const names[12] = {
                "jan", "feb", "mar", "apr", "may", "jun",
                "jul", "aug", "sep", "oct", "nov", "dec"
            };
            if (token.size() < 3) { return false; }
            const std::string prefix = token.substr(0, 3);
            for (Int32 i = 0; i < 12; ++i)
            {
                if (EqualsIgnoreCase(prefix, names[i]))
                {
                    month = i + 1;
                    return true;
                }
            }
            return false;
        }

        /// <summary>解析分词后的三种 HTTP-date。</summary>
        /// <param name="tokens">词列表。</param>
        /// <param name="atUnixSeconds">输出 Unix 秒。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool TryParseTokens(const std::vector<std::string>& tokens,
                                                 Int64& atUnixSeconds)
        {
            std::string dayToken;
            std::string monthToken;
            std::string yearToken;
            std::string hourToken;
            std::string minuteToken;
            std::string secondToken;
            if (tokens.size() == 8 &&
                (EqualsIgnoreCase(tokens[7], "gmt") || EqualsIgnoreCase(tokens[7], "utc")))
            {
                dayToken = tokens[1];
                monthToken = tokens[2];
                yearToken = tokens[3];
                hourToken = tokens[4];
                minuteToken = tokens[5];
                secondToken = tokens[6];
            }
            else if (tokens.size() == 7)
            {
                monthToken = tokens[1];
                dayToken = tokens[2];
                hourToken = tokens[3];
                minuteToken = tokens[4];
                secondToken = tokens[5];
                yearToken = tokens[6];
            }
            else
            {
                return false;
            }

            UInt64 rawDay = 0;
            UInt64 rawYear = 0;
            UInt64 rawHour = 0;
            UInt64 rawMinute = 0;
            UInt64 rawSecond = 0;
            Int32 month = 0;
            if (!ParseUnsigned(dayToken, rawDay, 31) ||
                !ParseUnsigned(yearToken, rawYear, 9999) ||
                !ParseUnsigned(hourToken, rawHour, 23) ||
                !ParseUnsigned(minuteToken, rawMinute, 59) ||
                !ParseUnsigned(secondToken, rawSecond, 59) ||
                !TryParseMonth(monthToken, month))
            {
                return false;
            }
            Int32 year = static_cast<Int32>(rawYear);
            if (yearToken.size() == 2)
            {
                year = rawYear >= 50 ? 1900 + year : 2000 + year;
            }
            else if (year < 1601 || year > 9999)
            {
                return false;
            }
            const Int32 day = static_cast<Int32>(rawDay);
            if (day < 1) { return false; }
            try
            {
                const Time::DateOnly date(year, month, day);
                const Time::DateOnly epoch(1970, 1, 1);
                const Int64 days = static_cast<Int64>(date.DayNumber()) -
                                   static_cast<Int64>(epoch.DayNumber());
                atUnixSeconds = days * 86400 +
                                static_cast<Int64>(rawHour) * 3600 +
                                static_cast<Int64>(rawMinute) * 60 +
                                static_cast<Int64>(rawSecond);
            }
            catch (...)
            {
                return false;
            }
            return true;
        }

        /// <summary>核心解析（字节层面）。</summary>
        /// <param name="data">字节串。</param>
        /// <param name="length">长度。</param>
        /// <param name="atUnixSeconds">输出 Unix 秒。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool ParseBytes(const char* data, SizeType length,
                                            Int64& atUnixSeconds)
        {
            atUnixSeconds = 0;
            if (data == nullptr || length == 0) { return false; }
            SizeType start = 0;
            SizeType end = 0;
            Trim(data, length, start, end);
            if (start == end) { return false; }
            const std::vector<std::string> tokens = Tokenize(data, start, end);
            return TryParseTokens(tokens, atUnixSeconds);
        }

    public:
        /// <summary>解析 HTTP-date 为 Unix 秒（UTC）。</summary>
        /// <param name="text">日期文本。</param>
        /// <param name="seconds">输出 Unix 秒。</param>
        /// <returns>解析成功时 true。</returns>
        [[nodiscard]] static bool TryParseUnixSeconds(StringView text, Int64& seconds)
        {
            return ParseBytes(text.Data(), text.Length(), seconds);
        }

        /// <summary>解析 HTTP-date 为 Unix 秒（UTC）。</summary>
        /// <param name="text">日期文本。</param>
        /// <param name="seconds">输出 Unix 秒。</param>
        /// <returns>解析成功时 true。</returns>
        [[nodiscard]] static bool TryParseUnixSeconds(const String& text, Int64& seconds)
        {
            return ParseBytes(text.Data(), text.Length(), seconds);
        }

        /// <summary>解析 HTTP-date 为 DateTime。</summary>
        /// <param name="text">日期文本。</param>
        /// <param name="value">输出 UTC 时刻。</param>
        /// <returns>解析成功时 true。</returns>
        [[nodiscard]] static bool TryParse(StringView text, Time::DateTime& value)
        {
            Int64 seconds = 0;
            if (!TryParseUnixSeconds(text, seconds)) { return false; }
            value = Time::DateTime::FromUnixTimeSeconds(seconds);
            return true;
        }

        /// <summary>解析 HTTP-date 为 DateTime。</summary>
        /// <param name="text">日期文本。</param>
        /// <param name="value">输出 UTC 时刻。</param>
        /// <returns>解析成功时 true。</returns>
        [[nodiscard]] static bool TryParse(const String& text, Time::DateTime& value)
        {
            Int64 seconds = 0;
            if (!TryParseUnixSeconds(text, seconds)) { return false; }
            value = Time::DateTime::FromUnixTimeSeconds(seconds);
            return true;
        }

        /// <summary>解析 HTTP-date，失败抛 ArgumentException。</summary>
        /// <param name="text">日期文本。</param>
        /// <returns>UTC 时刻。</returns>
        [[nodiscard]] static Time::DateTime Parse(StringView text)
        {
            Time::DateTime value;
            if (!TryParse(text, value))
            {
                Runtime::ThrowHelpers::ThrowArgument("invalid HTTP-date", "text");
            }
            return value;
        }

        /// <summary>按 IMF-fixdate 格式化 UTC 时刻。</summary>
        /// <param name="utc">UTC 时刻。</param>
        /// <returns>形如 Sun, 06 Nov 1994 08:49:37 GMT 的字符串。</returns>
        [[nodiscard]] static String Format(const Time::DateTime& utc)
        {
            static const char* const weekdays[7] = {
                "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"
            };
            static const char* const months[12] = {
                "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
            };
            const UInt32 weekday = static_cast<UInt32>(utc.Weekday());
            const UInt32 month = utc.Month();
            char buffer[64] = {0};
            std::snprintf(buffer, sizeof(buffer),
                          "%s, %02u %s %04lld %02u:%02u:%02u GMT",
                          weekdays[weekday > 6 ? 0 : weekday],
                          utc.Day(), months[(month >= 1 && month <= 12) ? month - 1 : 0],
                          static_cast<long long>(utc.Year()),
                          utc.Hour(), utc.Minute(), utc.Second());
            return String(buffer);
        }

        /// <summary>按 IMF-fixdate 格式化 Unix 秒。</summary>
        /// <param name="unixSeconds">Unix 秒。</param>
        /// <returns>日期字符串。</returns>
        [[nodiscard]] static String FormatUnixSeconds(Int64 unixSeconds)
        {
            return Format(Time::DateTime::FromUnixTimeSeconds(unixSeconds));
        }
    };
}
