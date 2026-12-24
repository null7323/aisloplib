// ASL/Formats/MarkdownLinkRef.h
// Markdown 引用式链接
#ifndef ASL_FORMATS_MARKDOWNLINKREF_H
#define ASL_FORMATS_MARKDOWNLINKREF_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>引用式链接定义。</summary>
    struct MarkdownLinkDefinition
    {
        /// <summary>标签（小写化）。</summary>
        String Label;
        /// <summary>目标地址。</summary>
        String Target;
        /// <summary>可选标题。</summary>
        String Title;
    };

    /// <summary>Markdown 链接定义解析器。</summary>
    class MarkdownLinkRef final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MarkdownLinkRef() = delete;
        /// <summary>收集 "[label]: target \"title\"" 形式的定义。</summary>
        /// <param name="text">Markdown 文本。</param>
        /// <param name="definitions">输出定义（先清空）。</param>
        /// <returns>定义个数。</returns>
        static SizeType Collect(StringView text,
                                Collections::List<MarkdownLinkDefinition>& definitions)
        {
            definitions.Clear();
            definitions.Reserve(text.Length());
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const SizeType begin = index;
                while (index < text.Length() && text.Data()[index] != '\n' && text.Data()[index] != '\r')
                {
                    ++index;
                }
                const StringView line = text.SubString(begin, index - begin).Trim();
                while (index < text.Length()
                       && (text.Data()[index] == '\n' || text.Data()[index] == '\r'))
                {
                    ++index;
                }
                if (line.Length() < 4 || line.Data()[0] != '[') { continue; }
                const SizeType close = line.IndexOf(StringView("]"));
                if (close == InvalidIndex) { continue; }
                if (close + 1 >= line.Length() || line.Data()[close + 1] != ':') { continue; }
                MarkdownLinkDefinition definition;
                definition.Label = ToLower(line.SubString(1, close - 1).Trim());
                StringView rest = line.SubString(close + 2).Trim();
                if (rest.Length() == 0) { continue; }
                const SizeType space = rest.IndexOf(StringView(" "));
                if (space == InvalidIndex)
                {
                    definition.Target = rest.ToString();
                }
                else
                {
                    definition.Target = rest.SubString(0, space).Trim().ToString();
                    definition.Title = TrimQuotes(rest.SubString(space).Trim());
                }
                if (definition.Label.IsEmpty() || definition.Target.IsEmpty()) { continue; }
                definitions.PushBack(std::move(definition));
            }
            return definitions.Count();
        }
        /// <summary>按标签查找定义。</summary>
        /// <param name="definitions">定义列表。</param>
        /// <param name="label">标签（大小写不敏感）。</param>
        /// <returns>命中返回指针，否则 nullptr。</returns>
        [[nodiscard]] static const MarkdownLinkDefinition* Find(
            const Collections::List<MarkdownLinkDefinition>& definitions, StringView label)
        {
            const String normalized = ToLower(label);
            for (SizeType index = 0; index < definitions.Count(); ++index)
            {
                if (definitions[index].Label == normalized) { return &definitions[index]; }
            }
            return nullptr;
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
        /// <summary>去掉包裹的引号。</summary>
        /// <param name="view">输入。</param>
        /// <returns>去引号文本。</returns>
        static String TrimQuotes(StringView view)
        {
            if (view.Length() >= 2
                && ((view.Data()[0] == '"' && view.Data()[view.Length() - 1] == '"')
                    || (view.Data()[0] == '\'' && view.Data()[view.Length() - 1] == '\'')))
            {
                return view.SubString(1, view.Length() - 2).ToString();
            }
            return view.ToString();
        }
    };
}
#endif  // ASL_FORMATS_MARKDOWNLINKREF_H
