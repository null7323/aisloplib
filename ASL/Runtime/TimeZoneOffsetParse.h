// ASL/Runtime/TimeZoneOffsetParse.h
// 时区偏移解析与格式化
#ifndef ASL_RUNTIME_TIMEZONEOFFSETPARSE_H
#define ASL_RUNTIME_TIMEZONEOFFSETPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>时区偏移解析与格式化工具。</summary>
    class TimeZoneOffsetParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TimeZoneOffsetParse() = delete;
        /// <summary>解析时区偏移（Z、±HH:MM、±HHMM）。</summary>
        /// <param name="text">偏移文本。</param>
        /// <param name="offsetMinutes">输出相对 UTC 的分钟数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, Int32& offsetMinutes) noexcept
        {
            offsetMinutes = 0;
            text = Trim(text);
            if (text.IsEmpty()) { return false; }
            if (text.Length() == 1 && (text[0] == 'Z' || text[0] == 'z')) { return true; }
            if (text[0] != '+' && text[0] != '-') { return false; }
            const bool negative = text[0] == '-';
            const StringView body = text.SubView(1);
            if (body.Length() != 5 && body.Length() != 4) { return false; }
            SizeType hourEnd = 2;
            if (body.Length() == 5 && body[2] != ':') { return false; }
            if (body.Length() == 4 && !IsDigit(body[0])) { return false; }
            const SizeType minuteStart = body.Length() == 5 ? 3 : 2;
            UInt32 hour = 0, minute = 0;
            if (!ParseDigits(body.SubView(0, hourEnd), hour) ||
                !ParseDigits(body.SubView(minuteStart, 2), minute)) { return false; }
            if (minute > 59) { return false; }
            const UInt32 total = hour * 60 + minute;
            if (total > 840) { return false; }
            offsetMinutes = negative ? -static_cast<Int32>(total) : static_cast<Int32>(total);
            return true;
        }
        /// <summary>格式化时区偏移为 Z 或 ±HH:MM。</summary>
        /// <param name="offsetMinutes">偏移分钟数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数；越界返回 0。</returns>
        static SizeType Format(Int32 offsetMinutes, String& output)
        {
            output.Clear();
            if (!IsValidOffset(offsetMinutes)) { return 0; }
            if (offsetMinutes == 0)
            {
                output.PushBack('Z');
                return 1;
            }
            output.PushBack(offsetMinutes < 0 ? '-' : '+');
            const UInt32 absolute = static_cast<UInt32>(offsetMinutes < 0 ? -offsetMinutes : offsetMinutes);
            AppendTwo(absolute / 60, output);
            output.PushBack(':');
            AppendTwo(absolute % 60, output);
            return output.Length();
        }
        /// <summary>判断偏移分钟数是否在合法范围（±14 小时）。</summary>
        /// <param name="offsetMinutes">偏移分钟数。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidOffset(Int32 offsetMinutes) noexcept
        {
            return offsetMinutes >= -840 && offsetMinutes <= 840;
        }
        /// <summary>把按旧时区记录的 Unix 秒调整到新时区。</summary>
        /// <param name="epochSeconds">原 Unix 秒。</param>
        /// <param name="fromOffsetMinutes">原偏移分钟。</param>
        /// <param name="toOffsetMinutes">新偏移分钟。</param>
        /// <returns>调整后 Unix 秒。</returns>
        [[nodiscard]] static Int64 AdjustEpoch(Int64 epochSeconds, Int32 fromOffsetMinutes,
                                                 Int32 toOffsetMinutes) noexcept
        {
            return epochSeconds + (static_cast<Int64>(toOffsetMinutes) - fromOffsetMinutes) * 60;
        }
    private:
        /// <summary>去除首尾空白的视图裁剪。</summary>
        /// <param name="text">输入视图。</param>
        /// <returns>裁剪结果。</returns>
        [[nodiscard]] static StringView Trim(StringView text) noexcept
        {
            SizeType begin = 0, end = text.Length();
            while (begin < end && (text[begin] == ' ' || text[begin] == '\t')) { ++begin; }
            while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.SubView(begin, end - begin);
        }
        /// <summary>判断是否为数字字符。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>数字返回 true。</returns>
        [[nodiscard]] static bool IsDigit(char ch) noexcept { return ch >= '0' && ch <= '9'; }
        /// <summary>解析定宽数字。</summary>
        /// <param name="text">数字文本。</param>
        /// <param name="value">输出值。</param>
        /// <returns>全数字返回 true。</returns>
        [[nodiscard]] static bool ParseDigits(StringView text, UInt32& value) noexcept
        {
            value = 0;
            if (text.IsEmpty()) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (!IsDigit(text[i])) { return false; }
                value = value * 10u + static_cast<UInt32>(text[i] - '0');
            }
            return true;
        }
        /// <summary>追加两位零填充数字。</summary>
        /// <param name="value">数值。</param>
        /// <param name="output">目标字符串。</param>
        /// <returns>无返回值。</returns>
        static void AppendTwo(UInt32 value, String& output)
        {
            output.PushBack(static_cast<char>('0' + (value / 10u) % 10u));
            output.PushBack(static_cast<char>('0' + value % 10u));
        }
    };
}
#endif  // ASL_RUNTIME_TIMEZONEOFFSETPARSE_H
