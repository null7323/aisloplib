// ASL/Formats/TomlTable.h
// TOML 表与键值扫描
#ifndef ASL_FORMATS_TOMLTABLE_H
#define ASL_FORMATS_TOMLTABLE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>TOML 中的一条键值。</summary>
    struct TomlKeyValue
    {
        /// <summary>所属表名（点号分隔的路径），顶层为空。</summary>
        String Table;
        /// <summary>键名。</summary>
        String Key;
        /// <summary>值的原始文本（已去空白）。</summary>
        String Value;
    };

    /// <summary>TOML 表与键值扫描器。</summary>
    /// <remarks>
    /// 只识别 "[table]" 与 "key = value" 两种行，数组表 "[[table]]" 记成同名表。
    /// '#' 之后是注释（引号内除外），因此值里含 '#' 时不会被截断。
    /// 值保持原始文本，类型解释留给调用方。
    /// </remarks>
    class TomlTable final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TomlTable() = delete;
        /// <summary>解析 TOML 文本。</summary>
        /// <param name="text">文本。</param>
        /// <param name="entries">输出条目列表（追加写入）。</param>
        /// <returns>新增条目个数。</returns>
        static SizeType Parse(StringView text, Collections::List<TomlKeyValue>& entries)
        {
            const SizeType before = entries.Count();
            String table;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = StripComment(lines[index]).Trim();
                if (line.IsEmpty()) { continue; }
                if (line.Data()[0] == '[')
                {
                    StringView name = line;
                    while (!name.IsEmpty() && (name.Data()[0] == '[')) { name = name.SubString(1); }
                    while (!name.IsEmpty() &&
                           (name.Data()[name.Length() - 1] == ']'))
                    {
                        name = name.SubString(0, name.Length() - 1);
                    }
                    table = String(name.Trim());
                    continue;
                }
                const SizeType equals = line.IndexOf('=');
                if (equals == StringView::NPos) { continue; }
                TomlKeyValue entry;
                entry.Table = table;
                entry.Key = String(line.SubString(0, equals).Trim());
                entry.Value = String(line.SubString(equals + 1).Trim());
                entries.PushBack(std::move(entry));
            }
            return entries.Count() - before;
        }
        /// <summary>按表名与键名取第一个匹配值。</summary>
        /// <param name="entries">条目列表。</param>
        /// <param name="table">表名。</param>
        /// <param name="key">键名。</param>
        /// <returns>值；缺失返回空串。</returns>
        [[nodiscard]] static String Get(const Collections::List<TomlKeyValue>& entries,
                                        StringView table, StringView key)
        {
            for (SizeType index = 0; index < entries.Count(); ++index)
            {
                if (entries[index].Table == String(table) && entries[index].Key == String(key))
                {
                    return entries[index].Value;
                }
            }
            return String();
        }
    private:
        /// <summary>去掉行内注释（引号内的 # 保留）。</summary>
        /// <param name="line">行文本。</param>
        /// <returns>去掉注释后的行。</returns>
        static StringView StripComment(StringView line) noexcept
        {
            char quote = 0;
            const SizeType lineLength = line.Length();
            for (SizeType index = 0; index < lineLength; ++index)
            {
                const char ch = line.Data()[index];
                if (quote != 0)
                {
                    if (ch == quote) { quote = 0; }
                    continue;
                }
                if (ch == '"' || ch == '\'')
                {
                    quote = ch;
                    continue;
                }
                if (ch == '#') { return line.SubString(0, index); }
            }
            return line;
        }
    };
}
#endif  // ASL_FORMATS_TOMLTABLE_H
