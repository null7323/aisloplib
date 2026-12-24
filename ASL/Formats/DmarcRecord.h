// ASL/Formats/DmarcRecord.h
// DMARC 策略记录
#ifndef ASL_FORMATS_DMARCRECORD_H
#define ASL_FORMATS_DMARCRECORD_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>DMARC 标签。</summary>
    struct DmarcTag
    {
        /// <summary>标签名（小写，如 p、rua）。</summary>
        String Name;
        /// <summary>标签值。</summary>
        String Value;
    };

    /// <summary>DMARC 记录摘要。</summary>
    struct DmarcRecord
    {
        /// <summary>是否以 v=DMARC1 开头。</summary>
        bool Valid = false;
        /// <summary>标签列表。</summary>
        Collections::List<DmarcTag> Tags;

        /// <summary>解析 DMARC 记录。</summary>
        /// <param name="text">记录文本。</param>
        /// <returns>解析结果。</returns>
        static DmarcRecord Parse(StringView text)
        {
            DmarcRecord record;
            const StringView body = text.Trim();
            SizeType index = 0;
            while (index < body.Length())
            {
                SizeType end = index;
                while (end < body.Length() && body.Data()[end] != ';') { ++end; }
                const StringView segment = body.SubString(index, end - index).Trim();
                index = end + 1;
                if (segment.Length() == 0) { continue; }
                const SizeType equals = segment.IndexOf(StringView("="));
                if (equals == InvalidIndex) { continue; }
                DmarcTag tag;
                tag.Name = ToLower(segment.SubString(0, equals).Trim());
                tag.Value = segment.SubString(equals + 1).Trim().ToString();
                record.Tags.PushBack(std::move(tag));
            }
            if (record.Tags.Count() > 0 && record.Tags[0].Name == String("v")
                && record.Tags[0].Value == String("DMARC1"))
            {
                record.Valid = true;
            }
            return record;
        }
        /// <summary>取标签值。</summary>
        /// <param name="name">标签名（小写）。</param>
        /// <param name="value">输出值。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] bool Get(StringView name, String& value) const
        {
            const SizeType TagsCount = Tags.Count();
            for (SizeType index = 0; index < TagsCount; ++index)
            {
                if (Tags[index].Name == String(name))
                {
                    value = Tags[index].Value;
                    return true;
                }
            }
            return false;
        }
        /// <summary>策略（p 标签）。</summary>
        /// <returns>none/quarantine/reject；缺省返回空串。</returns>
        [[nodiscard]] String Policy() const
        {
            String value;
            return Get(StringView("p"), value) ? value : String();
        }
    private:
        /// <summary>转小写。</summary>
        /// <param name="view">输入。</param>
        /// <returns>小写字符串。</returns>
        static String ToLower(StringView view)
        {
            String result;
            const SizeType viewLength = view.Length();
            for (SizeType index = 0; index < viewLength; ++index)
            {
                char ch = view.Data()[index];
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch - 'A' + 'a'); }
                result.PushBack(ch);
            }
            return result;
        }
    };
}
#endif  // ASL_FORMATS_DMARCRECORD_H
