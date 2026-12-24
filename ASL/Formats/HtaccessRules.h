// ASL/Formats/HtaccessRules.h
// .htaccess 指令
#ifndef ASL_FORMATS_HTACCESSRULES_H
#define ASL_FORMATS_HTACCESSRULES_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>.htaccess 指令行。</summary>
    struct HtaccessDirective
    {
        /// <summary>指令名（大小写不敏感比较，保留原样）。</summary>
        String Name;
        /// <summary>参数原文。</summary>
        String Argument;
        /// <summary>所在区块（如 IfModule mod_rewrite.c）。</summary>
        String Scope;
    };

    /// <summary>.htaccess 解析器。</summary>
    class HtaccessRules final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HtaccessRules() = delete;
        /// <summary>解析指令列表。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="directives">输出指令（先清空）。</param>
        /// <returns>指令个数。</returns>
        static SizeType Parse(StringView text, Collections::List<HtaccessDirective>& directives)
        {
            directives.Clear();
            directives.Reserve(text.Length());
            Collections::List<String> scopes;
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
                if (trimmed.StartsWith(StringView("</")))
                {
                    if (scopes.Count() > 0) { scopes.PopBack(); }
                    continue;
                }
                if (trimmed.Data()[0] == '<')
                {
                    scopes.PushBack(trimmed.ToString());
                    continue;
                }
                HtaccessDirective directive;
                SizeType space = 0;
                while (space < trimmed.Length() && trimmed.Data()[space] != ' '
                       && trimmed.Data()[space] != '\t')
                {
                    ++space;
                }
                directive.Name = trimmed.SubString(0, space).ToString();
                directive.Argument = trimmed.SubString(space).Trim().ToString();
                if (scopes.Count() > 0) { directive.Scope = scopes[scopes.Count() - 1]; }
                directives.PushBack(std::move(directive));
            }
            return directives.Count();
        }
        /// <summary>统计指定指令出现次数（大小写不敏感）。</summary>
        /// <param name="directives">指令列表。</param>
        /// <param name="name">指令名。</param>
        /// <returns>次数。</returns>
        [[nodiscard]] static SizeType CountOf(const Collections::List<HtaccessDirective>& directives,
                                              StringView name)
        {
            SizeType total = 0;
            for (SizeType index = 0; index < directives.Count(); ++index)
            {
                if (EqualsIgnoreCase(StringView(directives[index].Name), name)) { ++total; }
            }
            return total;
        }
    private:
        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>相同返回 true。</returns>
        static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType index = 0; index < leftLength; ++index)
            {
                char a = left.Data()[index];
                char b = right.Data()[index];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_FORMATS_HTACCESSRULES_H
