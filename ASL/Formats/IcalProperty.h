// ASL/Formats/IcalProperty.h
// iCalendar 事件统计
#ifndef ASL_FORMATS_ICALPROPERTY_H
#define ASL_FORMATS_ICALPROPERTY_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>iCalendar 统计字段。</summary>
    struct IcalPropertyInfo
    {
        /// <summary>VEVENT 块数量。</summary>
        SizeType EventCount = 0;
        /// <summary>首个 DTSTART 的值。</summary>
        String FirstStart;
        /// <summary>是否含 BEGIN:VCALENDAR。</summary>
        bool IsCalendar = false;
        /// <summary>是否含 END:VCALENDAR。</summary>
        bool HasCalendarEnd = false;
    };

    /// <summary>iCalendar 属性解析器。</summary>
    /// <remarks>
    /// 只做文本级统计：按 CRLF 或 LF 分行，"BEGIN:VEVENT" 计数即事件数，首个
    /// "DTSTART" 之后的冒号到行尾为该事件的开始时间（带 TZID 等参数时同样适用）。
    /// </remarks>
    class IcalProperty final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IcalProperty() = delete;

        /// <summary>统计日历内容。</summary>
        /// <param name="text">文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>至少含一个 VEVENT 块返回 true。</returns>
        static bool Parse(StringView text, IcalPropertyInfo& info)
        {
            info = IcalPropertyInfo();
            if (text.IsEmpty()) { return false; }
            info.EventCount = CountOccurrences(text, StringView("BEGIN:VEVENT"));
            info.IsCalendar = text.Contains(StringView("BEGIN:VCALENDAR"));
            info.HasCalendarEnd = text.Contains(StringView("END:VCALENDAR"));
            const SizeType start = text.IndexOf(StringView("DTSTART"));
            if (start != StringView::NPos)
            {
                const SizeType colon = text.IndexOf(':', start);
                if (colon != StringView::NPos)
                {
                    const SizeType lineEnd = text.IndexOf('\n', colon);
                    const SizeType length = (lineEnd == StringView::NPos ? text.Length() : lineEnd)
                                          - colon - 1;
                    info.FirstStart = text.SubString(colon + 1, length).TrimEnd('\r').ToString();
                }
            }
            return info.EventCount > 0;
        }

        /// <summary>统计子串出现次数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="needle">子串。</param>
        /// <returns>出现次数；子串为空返回 0。</returns>
        [[nodiscard]] static SizeType CountOccurrences(StringView text, StringView needle) noexcept
        {
            if (needle.IsEmpty()) { return 0; }
            SizeType count = 0;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const SizeType found = text.IndexOf(needle, index);
                if (found == StringView::NPos) { break; }
                ++count;
                index = found + needle.Length();
            }
            return count;
        }
    };
}
#endif  // ASL_FORMATS_ICALPROPERTY_H
