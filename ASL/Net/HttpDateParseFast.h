// ASL/Net/HttpDateParseFast.h
// HTTP 日期解析（IMF-fixdate）
#ifndef ASL_NET_HTTPDATEPARSEFAST_H
#define ASL_NET_HTTPDATEPARSEFAST_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>HTTP 日期（RFC 7231 IMF-fixdate）的定长解析。</summary>
    /// <remarks>
    /// 格式固定为 "Sun, 06 Nov 1994 08:49:37 GMT"，因此按位置取字段，
    /// 不做分词、不分配；月份走 12 项名称表，数字字段做范围校验。
    /// </remarks>
    struct HttpDateTime
    {
        /// <summary>年（如 1994）。</summary>
        Int32 Year = 0;
        /// <summary>月（1-12）。</summary>
        Int32 Month = 0;
        /// <summary>日（1-31）。</summary>
        Int32 Day = 0;
        /// <summary>时（0-23）。</summary>
        Int32 Hour = 0;
        /// <summary>分（0-59）。</summary>
        Int32 Minute = 0;
        /// <summary>秒（0-60，允许闰秒）。</summary>
        Int32 Second = 0;
    };

    /// <summary>HTTP 日期解析器。</summary>
    class HttpDateParseFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpDateParseFast() = delete;
        /// <summary>解析 IMF-fixdate。</summary>
        /// <param name="text">日期文本（29 字节）。</param>
        /// <param name="value">输出时间。</param>
        /// <returns>格式与取值合法返回 true。</returns>
        static bool Parse(StringView text, HttpDateTime& value)
        {
            value = HttpDateTime();
            if (text.Length() < 29) { return false; }
            const char* data = text.Data();
            for (SizeType i = 0; i < 3; ++i)
            {
                const char ch = data[i];
                if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z'))) { return false; }
            }
            if (data[3] != ',' || data[4] != ' ') { return false; }
            Int32 day = 0;
            if (!ReadFixed(data + 5, 2, day)) { return false; }
            if (data[7] != ' ') { return false; }
            const Int32 month = MonthOf(data + 8);
            if (month == 0 || data[11] != ' ') { return false; }
            Int32 year = 0;
            if (!ReadFixed(data + 12, 4, year)) { return false; }
            if (data[16] != ' ') { return false; }
            Int32 hour = 0;
            Int32 minute = 0;
            Int32 second = 0;
            if (!ReadFixed(data + 17, 2, hour) || data[19] != ':') { return false; }
            if (!ReadFixed(data + 20, 2, minute) || data[22] != ':') { return false; }
            if (!ReadFixed(data + 23, 2, second) || data[25] != ' ') { return false; }
            if (!(data[26] == 'G' && data[27] == 'M' && data[28] == 'T')) { return false; }
            if (day < 1 || day > 31 || hour > 23 || minute > 59 || second > 60) { return false; }
            value.Year = year;
            value.Month = month;
            value.Day = day;
            value.Hour = hour;
            value.Minute = minute;
            value.Second = second;
            return true;
        }
        /// <summary>判断文本是否像 HTTP 日期。</summary>
        /// <param name="text">日期文本。</param>
        /// <returns>格式匹配返回 true。</returns>
        static bool LooksLikeDate(StringView text) noexcept
        {
            HttpDateTime value;
            return Parse(text, value);
        }
    private:
        /// <summary>读取定长十进制数字。</summary>
        /// <param name="source">源指针。</param>
        /// <param name="digits">位数。</param>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        static bool ReadFixed(const char* source, SizeType digits, Int32& value) noexcept
        {
            Int32 result = 0;
            for (SizeType i = 0; i < digits; ++i)
            {
                const char ch = source[i];
                if (ch < '0' || ch > '9') { return false; }
                result = result * 10 + (ch - '0');
            }
            value = result;
            return true;
        }
        /// <summary>月份名称转编号。</summary>
        /// <param name="source">三字母月份。</param>
        /// <returns>1-12；未知返回 0。</returns>
        static Int32 MonthOf(const char* source) noexcept
        {
            static const char* kNames[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                             "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
            for (Int32 month = 0; month < 12; ++month)
            {
                const char* name = kNames[month];
                if (source[0] == name[0] && source[1] == name[1] && source[2] == name[2])
                {
                    return month + 1;
                }
            }
            return 0;
        }
    };
}
#endif  // ASL_NET_HTTPDATEPARSEFAST_H
