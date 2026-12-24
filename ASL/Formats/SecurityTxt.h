// ASL/Formats/SecurityTxt.h
// security.txt（RFC 9116）
#ifndef ASL_FORMATS_SECURITYTXT_H
#define ASL_FORMATS_SECURITYTXT_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>security.txt 字段。</summary>
    struct SecurityTxtField
    {
        /// <summary>字段名（小写）。</summary>
        String Name;
        /// <summary>字段值。</summary>
        String Value;
    };

    /// <summary>security.txt 解析器。</summary>
    class SecurityTxt final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SecurityTxt() = delete;
        /// <summary>解析字段列表（支持 '#' 注释与 ':' 分隔）。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="fields">输出字段（先清空）。</param>
        /// <returns>字段个数。</returns>
        static SizeType Parse(StringView text, Collections::List<SecurityTxtField>& fields)
        {
            fields.Clear();
            fields.Reserve(text.Length());
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const SizeType begin = index;
                while (index < text.Length() && text.Data()[index] != '\n' && text.Data()[index] != '\r')
                {
                    ++index;
                }
                const StringView line = text.SubString(begin, index - begin);
                while (index < text.Length()
                       && (text.Data()[index] == '\n' || text.Data()[index] == '\r'))
                {
                    ++index;
                }
                const StringView trimmed = line.Trim();
                if (trimmed.Length() == 0 || trimmed.Data()[0] == '#') { continue; }
                const SizeType colon = trimmed.IndexOf(StringView(":"));
                if (colon == InvalidIndex) { continue; }
                SecurityTxtField field;
                field.Name = ToLower(trimmed.SubString(0, colon).Trim());
                field.Value = trimmed.SubString(colon + 1).Trim().ToString();
                fields.PushBack(std::move(field));
            }
            return fields.Count();
        }
        /// <summary>取指定字段（小写名）的第一个值。</summary>
        /// <param name="fields">字段列表。</param>
        /// <param name="name">字段名（小写）。</param>
        /// <param name="value">输出值。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] static bool Find(const Collections::List<SecurityTxtField>& fields,
                                       StringView name, String& value)
        {
            for (SizeType index = 0; index < fields.Count(); ++index)
            {
                if (fields[index].Name == String(name))
                {
                    value = fields[index].Value;
                    return true;
                }
            }
            return false;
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
#endif  // ASL_FORMATS_SECURITYTXT_H
