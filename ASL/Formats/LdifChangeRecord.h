// ASL/Formats/LdifChangeRecord.h
// LDIF 变更记录
#ifndef ASL_FORMATS_LDIFCHANGERECORD_H
#define ASL_FORMATS_LDIFCHANGERECORD_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>LDIF 记录字段。</summary>
    struct LdifChangeRecordInfo
    {
        /// <summary>dn 行的值。</summary>
        String Dn;
        /// <summary>changetype 行的值（add、delete、modify、modrdn）。</summary>
        String ChangeType;
        /// <summary>属性（"attr: value"）行数。</summary>
        SizeType AttributeCount = 0;
        /// <summary>是否为 modify 变更记录。</summary>
        bool IsModify = false;
    };

    /// <summary>LDIF 变更记录解析器。</summary>
    /// <remarks>
    /// 逐行扫描：空行与 '#' 注释行跳过，"dn:" 与 "changetype:" 取出值，"add:"、
    /// "delete:"、"replace:" 是修改操作关键字不计入属性，"version:" 与 "control:"
    /// 也是元数据；其余 "名: 值" 行计入属性条数，单行 "-" 为记录分隔符。
    /// </remarks>
    class LdifChangeRecord final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LdifChangeRecord() = delete;

        /// <summary>解析一条 LDIF 记录。</summary>
        /// <param name="text">文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>存在 dn 行返回 true。</returns>
        static bool Parse(StringView text, LdifChangeRecordInfo& info)
        {
            info = LdifChangeRecordInfo();
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const SizeType start = index;
                while (index < text.Length() && text.Data()[index] != '\n' && text.Data()[index] != '\r')
                {
                    ++index;
                }
                const StringView line = text.SubString(start, index - start).Trim();
                while (index < text.Length()
                       && (text.Data()[index] == '\n' || text.Data()[index] == '\r'))
                {
                    ++index;
                }
                if (line.IsEmpty() || line.Data()[0] == '#') { continue; }
                const SizeType separator = line.IndexOf(':');
                if (separator == StringView::NPos || separator == 0) { continue; }
                const StringView name = line.SubView(0, separator);
                const StringView value = line.SubView(separator + 1).Trim();
                if (name == StringView("dn")) { info.Dn = value.ToString(); continue; }
                if (name == StringView("changetype")) { info.ChangeType = value.ToString(); continue; }
                if (name == StringView("version") || name == StringView("control")) { continue; }
                if (name == StringView("add") || name == StringView("delete")
                    || name == StringView("replace"))
                {
                    continue;
                }
                ++info.AttributeCount;
            }
            info.IsModify = info.ChangeType == String("modify");
            return !info.Dn.IsEmpty();
        }

        /// <summary>判断文本是否为变更记录。</summary>
        /// <param name="text">文本。</param>
        /// <returns>含 changetype 行返回 true。</returns>
        [[nodiscard]] static bool IsChangeRecord(StringView text) noexcept
        {
            return text.Contains(StringView("changetype:"));
        }
    };
}
#endif  // ASL_FORMATS_LDIFCHANGERECORD_H
