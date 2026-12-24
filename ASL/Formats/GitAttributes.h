// ASL/Formats/GitAttributes.h
// .gitattributes 规则
#ifndef ASL_FORMATS_GITATTRIBUTES_H
#define ASL_FORMATS_GITATTRIBUTES_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>一条属性规则。</summary>
    struct GitAttributeRule
    {
        /// <summary>匹配模式。</summary>
        String Pattern;
        /// <summary>属性串（原样，空格分隔）。</summary>
        String Attributes;
        /// <summary>是否为否定规则（以 '!' 开头）。</summary>
        bool Negated = false;
    };

    /// <summary>.gitattributes 解析器。</summary>
    class GitAttributes final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GitAttributes() = delete;
        /// <summary>解析规则列表。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="rules">输出规则（先清空）。</param>
        /// <returns>规则个数。</returns>
        static SizeType Parse(StringView text, Collections::List<GitAttributeRule>& rules)
        {
            rules.Clear();
            rules.Reserve(text.Length());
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
                GitAttributeRule rule;
                SizeType space = 0;
                while (space < trimmed.Length() && trimmed.Data()[space] != ' '
                       && trimmed.Data()[space] != '\t')
                {
                    ++space;
                }
                rule.Pattern = trimmed.SubString(0, space).ToString();
                if (!rule.Pattern.IsEmpty() && rule.Pattern[0] == '!')
                {
                    rule.Negated = true;
                }
                rule.Attributes = trimmed.SubString(space).Trim().ToString();
                rules.PushBack(std::move(rule));
            }
            return rules.Count();
        }
        /// <summary>查找匹配给定文件名的最后一条规则。</summary>
        /// <param name="rules">规则列表。</param>
        /// <param name="fileName">文件名。</param>
        /// <returns>命中返回指针，否则 nullptr。</returns>
        [[nodiscard]] static const GitAttributeRule* MatchLast(
            const Collections::List<GitAttributeRule>& rules, StringView fileName)
        {
            const GitAttributeRule* result = nullptr;
            for (SizeType index = 0; index < rules.Count(); ++index)
            {
                if (Matches(rules[index].Pattern, fileName)) { result = &rules[index]; }
            }
            return result;
        }
        /// <summary>判断属性串中是否包含指定属性。</summary>
        /// <param name="attributes">属性串。</param>
        /// <param name="name">属性名。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] static bool HasAttribute(StringView attributes, StringView name)
        {
            SizeType index = 0;
            const SizeType attributesLength = attributes.Length();
            while (index < attributesLength)
            {
                while (index < attributes.Length()
                       && (attributes.Data()[index] == ' ' || attributes.Data()[index] == '\t'))
                {
                    ++index;
                }
                const SizeType begin = index;
                while (index < attributes.Length() && attributes.Data()[index] != ' '
                       && attributes.Data()[index] != '\t')
                {
                    ++index;
                }
                if (attributes.SubString(begin, index - begin) == name) { return true; }
            }
            return false;
        }
    private:
        /// <summary>通配匹配（只支持 '*' 与 '?'）。</summary>
        /// <param name="pattern">模式。</param>
        /// <param name="text">文件名。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool Matches(StringView pattern, StringView text)
        {
            // 否定规则的模式以 '!' 开头，匹配时忽略该前缀。
            const SizeType start = (!pattern.IsEmpty() && pattern.Data()[0] == '!') ? 1 : 0;
            pattern = pattern.SubString(start);
            SizeType p = 0;
            SizeType t = 0;
            SizeType starP = InvalidIndex;
            SizeType starT = 0;
            const SizeType textLength = text.Length();
            while (t < textLength)
            {
                if (p < pattern.Length()
                    && (pattern.Data()[p] == '?' || pattern.Data()[p] == text.Data()[t]))
                {
                    ++p;
                    ++t;
                    continue;
                }
                if (p < pattern.Length() && pattern.Data()[p] == '*')
                {
                    starP = p++;
                    starT = t;
                    continue;
                }
                if (starP != InvalidIndex)
                {
                    p = starP + 1;
                    t = ++starT;
                    continue;
                }
                return false;
            }
            while (p < pattern.Length() && pattern.Data()[p] == '*') { ++p; }
            return p == pattern.Length();
        }
    };
}
#endif  // ASL_FORMATS_GITATTRIBUTES_H
