// ASL/Formats/IcalendarRrule.h
// iCalendar RRULE 重复规则
#ifndef ASL_FORMATS_ICALENDARRRULE_H
#define ASL_FORMATS_ICALENDARRRULE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>RRULE 重复规则。</summary>
    struct IcalendarRule
    {
        /// <summary>频率（DAILY / WEEKLY / MONTHLY / YEARLY）。</summary>
        String Frequency;
        /// <summary>间隔倍数，缺省 1。</summary>
        UInt32 Interval = 1;
        /// <summary>重复次数，0 表示未指定。</summary>
        UInt32 Count = 0;
        /// <summary>截止时间（UNTIL 的原始文本）。</summary>
        String Until;
        /// <summary>星期列表（BYDAY 的原始文本）。</summary>
        String ByDay;
        /// <summary>每月第几号（BYMONTHDAY 的原始文本）。</summary>
        String ByMonthDay;
    };

    /// <summary>RRULE 解析器。</summary>
    /// <remarks>
    /// 规则是"分号分隔的键值对"，键名固定而值可为逗号列表；
    /// 这里只把常用键提取成字段，其余键被忽略但仍计入键值对总数，
    /// 便于调用方判断是否含有未支持的条件。
    /// </remarks>
    class IcalendarRrule final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IcalendarRrule() = delete;
        /// <summary>解析 RRULE 行。</summary>
        /// <param name="text">形如 "RRULE:FREQ=WEEKLY;INTERVAL=2" 的文本。</param>
        /// <param name="rule">输出规则。</param>
        /// <returns>解析出的键值对个数。</returns>
        static SizeType Parse(StringView text, IcalendarRule& rule)
        {
            IcalendarRule result;
            StringView body = text.Trim();
            const SizeType prefix = body.IndexOf(StringView("RRULE:"));
            if (prefix == 0) { body = body.SubString(6); }
            SizeType pairs = 0;
            const Collections::List<StringView> parts = body.Split(';');
            for (SizeType index = 0; index < parts.Count(); ++index)
            {
                const StringView part = parts[index].Trim();
                if (part.IsEmpty()) { continue; }
                const SizeType equals = part.IndexOf('=');
                if (equals == StringView::NPos) { continue; }
                const StringView key = part.SubString(0, equals).Trim();
                const StringView value = part.SubString(equals + 1).Trim();
                ++pairs;
                if (key == StringView("FREQ")) { result.Frequency = String(value); }
                else if (key == StringView("INTERVAL"))
                {
                    result.Interval = static_cast<UInt32>(ParseUInt(value));
                }
                else if (key == StringView("COUNT"))
                {
                    result.Count = static_cast<UInt32>(ParseUInt(value));
                }
                else if (key == StringView("UNTIL")) { result.Until = String(value); }
                else if (key == StringView("BYDAY")) { result.ByDay = String(value); }
                else if (key == StringView("BYMONTHDAY"))
                {
                    result.ByMonthDay = String(value);
                }
            }
            rule = std::move(result);
            return pairs;
        }
        /// <summary>判断是否为按周重复。</summary>
        /// <param name="rule">规则。</param>
        /// <returns>频率为 WEEKLY 返回 true。</returns>
        [[nodiscard]] static bool IsWeekly(const IcalendarRule& rule)
        {
            return rule.Frequency == String(StringView("WEEKLY"));
        }
    private:
        /// <summary>解析无符号整数（忽略非数字字符）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>数值。</returns>
        static UInt64 ParseUInt(StringView text) noexcept
        {
            UInt64 value = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text.Data()[index];
                if (ch < '0' || ch > '9') { continue; }
                value = value * 10 + static_cast<UInt64>(ch - '0');
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_ICALENDARRRULE_H
