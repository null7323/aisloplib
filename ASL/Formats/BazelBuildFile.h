// ASL/Formats/BazelBuildFile.h
// BUILD / BUILD.bazel 规则
#ifndef ASL_FORMATS_BAZELBUILDFILE_H
#define ASL_FORMATS_BAZELBUILDFILE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Bazel 规则。</summary>
    struct BazelRule
    {
        /// <summary>规则类型（cc_library、py_binary 等）。</summary>
        String Kind;
        /// <summary>规则名（name = "..."）。</summary>
        String Name;
        /// <summary>规则体原文（括号内）。</summary>
        String Body;
    };

    /// <summary>BUILD 文件规则提取器。</summary>
    class BazelBuildFile final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BazelBuildFile() = delete;
        /// <summary>提取规则列表。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="rules">输出规则（先清空）。</param>
        /// <returns>规则个数。</returns>
        static SizeType Parse(StringView text, Collections::List<BazelRule>& rules)
        {
            rules.Clear();
            rules.Reserve(text.Length());
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const char ch = text.Data()[index];
                if (ch == '#')
                {
                    while (index < text.Length() && text.Data()[index] != '\n') { ++index; }
                    continue;
                }
                if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_'))
                {
                    ++index;
                    continue;
                }
                const SizeType kindBegin = index;
                while (index < text.Length() && (IsNameChar(text.Data()[index]))) { ++index; }
                const StringView kind = text.SubString(kindBegin, index - kindBegin);
                SizeType cursor = index;
                while (cursor < text.Length()
                       && (text.Data()[cursor] == ' ' || text.Data()[cursor] == '\t'
                           || text.Data()[cursor] == '\n' || text.Data()[cursor] == '\r'))
                {
                    ++cursor;
                }
                if (cursor >= text.Length() || text.Data()[cursor] != '(') { continue; }
                SizeType depth = 0;
                bool inString = false;
                const SizeType bodyBegin = cursor + 1;
                SizeType bodyEnd = bodyBegin;
                while (cursor < text.Length())
                {
                    const char current = text.Data()[cursor];
                    if (current == '"') { inString = !inString; }
                    else if (!inString && current == '(') { ++depth; }
                    else if (!inString && current == ')')
                    {
                        --depth;
                        if (depth == 0) { break; }
                    }
                    ++cursor;
                }
                if (cursor < text.Length()) { bodyEnd = cursor; }
                BazelRule rule;
                rule.Kind = kind.ToString();
                rule.Body = text.SubString(bodyBegin, bodyEnd - bodyBegin).ToString();
                rule.Name = ExtractName(rule.Body);
                rules.PushBack(std::move(rule));
                index = cursor < text.Length() ? cursor + 1 : text.Length();
            }
            return rules.Count();
        }
        /// <summary>按名字查找规则。</summary>
        /// <param name="rules">规则列表。</param>
        /// <param name="name">规则名。</param>
        /// <returns>命中返回指针，否则 nullptr。</returns>
        [[nodiscard]] static const BazelRule* Find(const Collections::List<BazelRule>& rules,
                                                   StringView name)
        {
            for (SizeType index = 0; index < rules.Count(); ++index)
            {
                if (rules[index].Name == String(name)) { return &rules[index]; }
            }
            return nullptr;
        }
    private:
        /// <summary>名称字符。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsNameChar(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z')
                || (ch >= '0' && ch <= '9') || ch == '_';
        }
        /// <summary>从规则体提取 name 值。</summary>
        /// <param name="body">规则体。</param>
        /// <returns>名称；未找到返回空串。</returns>
        static String ExtractName(const String& body)
        {
            const StringView view(body);
            const SizeType keyword = view.IndexOf(StringView("name"));
            if (keyword == InvalidIndex) { return String(); }
            const SizeType equals = view.SubString(keyword).IndexOf(StringView("="));
            if (equals == InvalidIndex) { return String(); }
            const SizeType open = view.SubString(keyword + equals).IndexOf(StringView("\""));
            if (open == InvalidIndex) { return String(); }
            const SizeType begin = keyword + equals + open + 1;
            const SizeType close = view.SubString(begin).IndexOf(StringView("\""));
            if (close == InvalidIndex) { return String(); }
            return view.SubString(begin, close).ToString();
        }
    };
}
#endif  // ASL_FORMATS_BAZELBUILDFILE_H
