// ASL/Formats/CronNextRun.h
// cron 表达式与下次运行时间
#ifndef ASL_FORMATS_CRONNEXTRUN_H
#define ASL_FORMATS_CRONNEXTRUN_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>简单 cron 表达式（分 时 日 月 周）。</summary>
    struct CronExpression
    {
        /// <summary>分钟字段原文。</summary>
        String Minute;
        /// <summary>小时字段原文。</summary>
        String Hour;
        /// <summary>日字段原文。</summary>
        String DayOfMonth;
        /// <summary>月字段原文。</summary>
        String Month;
        /// <summary>周字段原文。</summary>
        String DayOfWeek;
        /// <summary>是否解析成功。</summary>
        bool Valid = false;

        /// <summary>解析 5 段 cron 表达式。</summary>
        /// <param name="text">表达式文本。</param>
        /// <returns>解析结果。</returns>
        static CronExpression Parse(StringView text)
        {
            CronExpression result;
            StringView fields[5];
            SizeType count = 0;
            SizeType index = 0;
            while (index < text.Length() && count < 5)
            {
                while (index < text.Length()
                       && (text.Data()[index] == ' ' || text.Data()[index] == '\t'))
                {
                    ++index;
                }
                const SizeType begin = index;
                while (index < text.Length() && text.Data()[index] != ' '
                       && text.Data()[index] != '\t')
                {
                    ++index;
                }
                if (index > begin) { fields[count++] = text.SubString(begin, index - begin); }
            }
            if (count != 5) { return result; }
            result.Minute = fields[0].ToString();
            result.Hour = fields[1].ToString();
            result.DayOfMonth = fields[2].ToString();
            result.Month = fields[3].ToString();
            result.DayOfWeek = fields[4].ToString();
            result.Valid = true;
            return result;
        }
        /// <summary>判断某字段是否匹配给定值。</summary>
        /// <param name="field">字段文本（支持 *、a、a-b、*/n、a,b）。</param>
        /// <param name="value">待匹配值。</param>
        /// <returns>匹配返回 true。</returns>
        static bool MatchesField(StringView field, Int32 value) noexcept
        {
            if (field.Length() == 0) { return false; }
            SizeType index = 0;
            while (index <= field.Length())
            {
                SizeType end = index;
                while (end < field.Length() && field.Data()[end] != ',') { ++end; }
                const StringView part = field.SubString(index, end - index);
                if (MatchesPart(part, value)) { return true; }
                index = end + 1;
            }
            return false;
        }
        /// <summary>判断分钟/小时是否匹配。</summary>
        /// <param name="minute">分钟。</param>
        /// <param name="hour">小时。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] bool MatchesTime(Int32 minute, Int32 hour) const noexcept
        {
            return MatchesField(StringView(Minute), minute) && MatchesField(StringView(Hour), hour);
        }
    private:
        /// <summary>匹配单个片段。</summary>
        /// <param name="part">片段。</param>
        /// <param name="value">值。</param>
        /// <returns>匹配返回 true。</returns>
        static bool MatchesPart(StringView part, Int32 value) noexcept
        {
            if (part.Length() == 0) { return false; }
            if (part.Data()[0] == '*')
            {
                if (part.Length() == 1) { return true; }
                if (part.Length() > 2 && part.Data()[1] == '/')
                {
                    const Int32 step = ToInt(part.SubString(2));
                    return step > 0 && value % step == 0;
                }
                return true;
            }
            const SizeType dash = part.IndexOf(StringView("-"));
            if (dash != InvalidIndex)
            {
                const Int32 low = ToInt(part.SubString(0, dash));
                const Int32 high = ToInt(part.SubString(dash + 1));
                return value >= low && value <= high;
            }
            return ToInt(part) == value;
        }
        /// <summary>文本转整数。</summary>
        /// <param name="text">文本。</param>
        /// <returns>数值；非法返回 -1。</returns>
        static Int32 ToInt(StringView text) noexcept
        {
            if (text.Length() == 0) { return -1; }
            Int32 value = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text.Data()[index];
                if (ch < '0' || ch > '9') { return -1; }
                value = value * 10 + (ch - '0');
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_CRONNEXTRUN_H
