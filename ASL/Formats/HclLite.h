// ASL/Formats/HclLite.h
// HCL 属性与块头提取
#ifndef ASL_FORMATS_HCLLITE_H
#define ASL_FORMATS_HCLLITE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>HCL 条目。</summary>
    struct HclEntry
    {
        /// <summary>键名（块类型或属性名）。</summary>
        String Key;
        /// <summary>标签串（块头引号标签以空格连接）。</summary>
        String Labels;
        /// <summary>属性值（字符串去引号；其它原样）。</summary>
        String Value;
        /// <summary>嵌套深度。</summary>
        Int32 Depth = 0;
        /// <summary>是否为块头。</summary>
        bool IsBlock = false;
    };

    /// <summary>HCL 轻量解析器（块头与字符串/数字属性）。</summary>
    class HclLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HclLite() = delete;
        /// <summary>提取块头与简单属性。</summary>
        /// <param name="text">HCL 文本。</param>
        /// <param name="entries">输出条目（先清空）。</param>
        /// <returns>条目个数。</returns>
        static SizeType Parse(StringView text, Collections::List<HclEntry>& entries)
        {
            entries.Clear();
            entries.Reserve(text.Length());
            Int32 depth = 0;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const char ch = text.Data()[index];
                if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == ',')
                {
                    ++index;
                    continue;
                }
                if (ch == '#')
                {
                    while (index < text.Length() && text.Data()[index] != '\n') { ++index; }
                    continue;
                }
                if (ch == '/' && index + 1 < text.Length() && text.Data()[index + 1] == '/')
                {
                    while (index < text.Length() && text.Data()[index] != '\n') { ++index; }
                    continue;
                }
                if (ch == '}')
                {
                    if (depth > 0) { --depth; }
                    ++index;
                    continue;
                }
                const SizeType keyBegin = index;
                while (index < text.Length() && IsNameChar(text.Data()[index])) { ++index; }
                if (index == keyBegin)
                {
                    ++index;
                    continue;
                }
                HclEntry entry;
                entry.Key = text.SubString(keyBegin, index - keyBegin).ToString();
                entry.Depth = depth;
                while (index < text.Length()
                       && (text.Data()[index] == ' ' || text.Data()[index] == '\t'))
                {
                    ++index;
                }
                if (index < text.Length() && text.Data()[index] == '=')
                {
                    ++index;
                    while (index < text.Length()
                           && (text.Data()[index] == ' ' || text.Data()[index] == '\t'))
                    {
                        ++index;
                    }
                    entry.Value = ReadValue(text, index);
                    entries.PushBack(std::move(entry));
                    continue;
                }
                // 块头：读取后续引号标签直到 '{'。
                while (index < text.Length() && text.Data()[index] == '"')
                {
                    ++index;
                    const SizeType labelBegin = index;
                    while (index < text.Length() && text.Data()[index] != '"') { ++index; }
                    if (!entry.Labels.IsEmpty()) { entry.Labels.Append(StringView(" ")); }
                    entry.Labels.Append(text.SubString(labelBegin, index - labelBegin));
                    if (index < text.Length()) { ++index; }
                    while (index < text.Length()
                           && (text.Data()[index] == ' ' || text.Data()[index] == '\t'))
                    {
                        ++index;
                    }
                }
                if (index < text.Length() && text.Data()[index] == '{')
                {
                    ++index;
                    entry.IsBlock = true;
                    ++depth;
                    entries.PushBack(std::move(entry));
                }
            }
            return entries.Count();
        }
        /// <summary>按键名查找第一个条目。</summary>
        /// <param name="entries">条目列表。</param>
        /// <param name="key">键名。</param>
        /// <returns>命中返回指针，否则 nullptr。</returns>
        [[nodiscard]] static const HclEntry* Find(const Collections::List<HclEntry>& entries,
                                                  StringView key)
        {
            for (SizeType index = 0; index < entries.Count(); ++index)
            {
                if (entries[index].Key == String(key)) { return &entries[index]; }
            }
            return nullptr;
        }
    private:
        /// <summary>键名字符。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsNameChar(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z')
                || (ch >= '0' && ch <= '9') || ch == '_' || ch == '-' || ch == '.';
        }
        /// <summary>读取一个属性值（字符串/数字/裸词）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="index">游标（就地推进）。</param>
        /// <returns>值的字符串形式。</returns>
        static String ReadValue(StringView text, SizeType& index)
        {
            if (index < text.Length() && text.Data()[index] == '"')
            {
                ++index;
                const SizeType begin = index;
                while (index < text.Length() && text.Data()[index] != '"') { ++index; }
                const String value = text.SubString(begin, index - begin).ToString();
                if (index < text.Length()) { ++index; }
                return value;
            }
            const SizeType begin = index;
            while (index < text.Length() && text.Data()[index] != '\n' && text.Data()[index] != '\r'
                   && text.Data()[index] != '#')
            {
                ++index;
            }
            return text.SubString(begin, index - begin).Trim().ToString();
        }
    };
}
#endif  // ASL_FORMATS_HCLLITE_H
