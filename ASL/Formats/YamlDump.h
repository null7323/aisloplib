// ASL/Formats/YamlDump.h
// YAML 扁平键值扫描
#ifndef ASL_FORMATS_YAMLDUMP_H
#define ASL_FORMATS_YAMLDUMP_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>YAML 中的一条扁平行。</summary>
    struct YamlEntry
    {
        /// <summary>键；列表项为空。</summary>
        String Key;
        /// <summary>值（已去引号）。</summary>
        String Value;
        /// <summary>行首缩进空格数。</summary>
        SizeType Indent = 0;
    };

    /// <summary>YAML 扁平键值扫描器。</summary>
    /// <remarks>
    /// 只处理最常见的两层：缩进决定层级、一行一个键值、以 "- " 开头的是列表项、
    /// 引号包裹的值去掉引号。"---" 与 "..." 文档分隔、注释行被跳过。
    /// 不做锚点、块标量与多行折叠，因此适合读配置而不是完整 YAML。
    /// </remarks>
    class YamlDump final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        YamlDump() = delete;
        /// <summary>解析 YAML 文本。</summary>
        /// <param name="text">文本。</param>
        /// <param name="entries">输出条目列表（追加写入）。</param>
        /// <returns>新增条目个数。</returns>
        static SizeType Parse(StringView text, Collections::List<YamlEntry>& entries)
        {
            const SizeType before = entries.Count();
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                StringView line = lines[index];
                while (!line.IsEmpty() && (line.Data()[line.Length() - 1] == '\r'))
                {
                    line = line.SubString(0, line.Length() - 1);
                }
                SizeType indent = 0;
                while (indent < line.Length() && line.Data()[indent] == ' ') { ++indent; }
                const StringView body = line.SubString(indent);
                if (body.IsEmpty() || body.Data()[0] == '#') { continue; }
                if (body == StringView("---") || body == StringView("...")) { continue; }
                YamlEntry entry;
                entry.Indent = indent;
                if (body.StartsWith(StringView("- ")))
                {
                    entry.Value = Unquote(body.SubString(2).Trim());
                }
                else if (body == StringView("-"))
                {
                    continue;
                }
                else
                {
                    const SizeType colon = body.IndexOf(':');
                    if (colon == StringView::NPos) { continue; }
                    entry.Key = String(body.SubString(0, colon).Trim());
                    entry.Value = Unquote(body.SubString(colon + 1).Trim());
                }
                entries.PushBack(std::move(entry));
            }
            return entries.Count() - before;
        }
    private:
        /// <summary>去掉包裹的引号。</summary>
        /// <param name="text">文本。</param>
        /// <returns>去引号后的文本。</returns>
        static String Unquote(StringView text)
        {
            if (text.Length() >= 2)
            {
                const char first = text.Data()[0];
                const char last = text.Data()[text.Length() - 1];
                if ((first == '"' && last == '"') || (first == '\'' && last == '\''))
                {
                    return String(text.SubString(1, text.Length() - 2));
                }
            }
            return String(text);
        }
    };
}
#endif  // ASL_FORMATS_YAMLDUMP_H
