// ASL/Formats/VcardContact.h
// vCard 3.0/4.0 联系卡片
#ifndef ASL_FORMATS_VCARDCONTACT_H
#define ASL_FORMATS_VCARDCONTACT_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>联系卡片摘要。</summary>
    struct VcardContact
    {
        /// <summary>格式化姓名（FN）。</summary>
        String FullName;
        /// <summary>结构化姓名的姓（N 的第一段）。</summary>
        String FamilyName;
        /// <summary>组织（ORG 的第一段）。</summary>
        String Organization;
        /// <summary>电子邮箱列表。</summary>
        Collections::List<String> Emails;
        /// <summary>电话号码列表。</summary>
        Collections::List<String> Phones;
    };

    /// <summary>vCard 解析器。</summary>
    /// <remarks>
    /// 每行形如 "属性;参数:值"，属性名可能带 "item1." 这样的分组前缀，
    /// 大小写不敏感。只抽取常用字段，忽略 BASE64 折行与其他属性。
    /// </remarks>
    class VcardContactParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VcardContactParser() = delete;
        /// <summary>解析 vCard 文本。</summary>
        /// <param name="text">vCard 文本。</param>
        /// <param name="contact">输出联系人。</param>
        /// <returns>识别出的属性行数。</returns>
        static SizeType Parse(StringView text, VcardContact& contact)
        {
            VcardContact result;
            SizeType recognized = 0;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                StringView line = lines[index].Trim();
                if (line.IsEmpty()) { continue; }
                const SizeType colon = line.IndexOf(':');
                if (colon == StringView::NPos) { continue; }
                StringView name = line.SubString(0, colon);
                const SizeType dot = name.LastIndexOf('.');
                if (dot != StringView::NPos) { name = name.SubString(dot + 1); }
                const SizeType semicolon = name.IndexOf(';');
                if (semicolon != StringView::NPos) { name = name.SubString(0, semicolon); }
                const StringView value = line.SubString(colon + 1).Trim();
                if (name == StringView("FN"))
                {
                    result.FullName = String(value);
                    ++recognized;
                }
                else if (name == StringView("N"))
                {
                    const SizeType split = value.IndexOf(';');
                    result.FamilyName = String(split == StringView::NPos
                                                   ? value
                                                   : value.SubString(0, split));
                    ++recognized;
                }
                else if (name == StringView("ORG"))
                {
                    const SizeType split = value.IndexOf(';');
                    result.Organization = String(split == StringView::NPos
                                                     ? value
                                                     : value.SubString(0, split));
                    ++recognized;
                }
                else if (name == StringView("EMAIL"))
                {
                    result.Emails.PushBack(String(value));
                    ++recognized;
                }
                else if (name == StringView("TEL"))
                {
                    result.Phones.PushBack(String(value));
                    ++recognized;
                }
            }
            contact = std::move(result);
            return recognized;
        }
    };
}
#endif  // ASL_FORMATS_VCARDCONTACT_H
