// ASL/Formats/Rfc3339Time.h
// RFC 3339 时间戳
#ifndef ASL_FORMATS_RFC3339TIME_H
#define ASL_FORMATS_RFC3339TIME_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>RFC 3339 时间。</summary>
    struct Rfc3339Time
    {
        /// <summary>年。</summary>
        Int32 Year = 0;
        /// <summary>月（1-12）。</summary>
        Int32 Month = 0;
        /// <summary>日（1-31）。</summary>
        Int32 Day = 0;
        /// <summary>时（0-23）。</summary>
        Int32 Hour = 0;
        /// <summary>分（0-59）。</summary>
        Int32 Minute = 0;
        /// <summary>秒（0-60）。</summary>
        Int32 Second = 0;
        /// <summary>时区偏移分钟数（东正西负）。</summary>
        Int32 OffsetMinutes = 0;
        /// <summary>是否为 UTC（Z 结尾）。</summary>
        bool Utc = false;

        /// <summary>解析 RFC 3339 时间戳。</summary>
        /// <param name="text">文本。</param>
        /// <param name="value">输出时间。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, Rfc3339Time& value)
        {
            value = Rfc3339Time();
            if (text.Length() < 20) { return false; }
            const char* data = text.Data();
            Int32 fields[6] = {0, 0, 0, 0, 0, 0};
            const SizeType offsets[6] = {0, 5, 8, 11, 14, 17};
            const SizeType widths[6] = {4, 2, 2, 2, 2, 2};
            for (SizeType index = 0; index < 6; ++index)
            {
                if (!ReadFixed(data + offsets[index], widths[index], fields[index])) { return false; }
            }
            if (data[4] != '-' || data[7] != '-' || data[10] != 'T' || data[13] != ':'
                || data[16] != ':')
            {
                return false;
            }
            SizeType index = 19;
            while (index < text.Length() && text.Data()[index] == '.') { ++index; }
            while (index < text.Length() && text.Data()[index] >= '0' && text.Data()[index] <= '9')
            {
                ++index;
            }
            if (index >= text.Length()) { return false; }
            if (text.Data()[index] == 'Z' || text.Data()[index] == 'z')
            {
                value.Utc = true;
                index += 1;
            }
            else if (text.Data()[index] == '+' || text.Data()[index] == '-')
            {
                const bool negative = text.Data()[index] == '-';
                if (index + 6 > text.Length()) { return false; }
                if (text.Data()[index + 3] != ':') { return false; }
                Int32 hours = 0;
                Int32 minutes = 0;
                if (!ReadFixed(text.Data() + index + 1, 2, hours)) { return false; }
                if (!ReadFixed(text.Data() + index + 4, 2, minutes)) { return false; }
                value.OffsetMinutes = hours * 60 + minutes;
                if (negative) { value.OffsetMinutes = -value.OffsetMinutes; }
                index += 6;
            }
            else
            {
                return false;
            }
            if (index != text.Length()) { return false; }
            if (fields[1] < 1 || fields[1] > 12 || fields[2] < 1 || fields[2] > 31) { return false; }
            if (fields[3] > 23 || fields[4] > 59 || fields[5] > 60) { return false; }
            value.Year = fields[0];
            value.Month = fields[1];
            value.Day = fields[2];
            value.Hour = fields[3];
            value.Minute = fields[4];
            value.Second = fields[5];
            return true;
        }
    private:
        /// <summary>定长数字读取。</summary>
        /// <param name="source">源指针。</param>
        /// <param name="width">位数。</param>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        static bool ReadFixed(const char* source, SizeType width, Int32& value) noexcept
        {
            Int32 result = 0;
            for (SizeType index = 0; index < width; ++index)
            {
                const char ch = source[index];
                if (ch < '0' || ch > '9') { return false; }
                result = result * 10 + (ch - '0');
            }
            value = result;
            return true;
        }
    };
}
#endif  // ASL_FORMATS_RFC3339TIME_H
