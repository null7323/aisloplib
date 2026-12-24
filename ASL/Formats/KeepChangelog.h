// ASL/Formats/KeepChangelog.h
// Keep a Changelog 结构
#ifndef ASL_FORMATS_KEEPCHANGELOG_H
#define ASL_FORMATS_KEEPCHANGELOG_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>变更条目。</summary>
    struct ChangelogEntry
    {
        /// <summary>分类（Added / Changed / Fixed 等）。</summary>
        String Category;
        /// <summary>条目文本（去掉前导 "- "）。</summary>
        String Text;
    };

    /// <summary>版本段。</summary>
    struct ChangelogVersion
    {
        /// <summary>版本标题原文（如 "## [1.2.0] - 2024-01-01"）。</summary>
        String Heading;
        /// <summary>版本号（方括号内；无则取标题剩余部分）。</summary>
        String Version;
        /// <summary>发布日期。</summary>
        String Date;
        /// <summary>条目列表。</summary>
        Collections::List<ChangelogEntry> Entries;
    };

    /// <summary>Keep a Changelog 解析器。</summary>
    class KeepChangelog final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        KeepChangelog() = delete;
        /// <summary>解析版本段与条目。</summary>
        /// <param name="text">Markdown 文本。</param>
        /// <param name="versions">输出版本段（先清空）。</param>
        /// <returns>版本段个数。</returns>
        static SizeType Parse(StringView text, Collections::List<ChangelogVersion>& versions)
        {
            versions.Clear();
            versions.Reserve(text.Length());
            ChangelogVersion current;
            bool hasCurrent = false;
            String category;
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
                if (trimmed.StartsWith(StringView("## ")))
                {
                    if (hasCurrent) { versions.PushBack(std::move(current)); }
                    current = ChangelogVersion();
                    current.Heading = trimmed.ToString();
                    ExtractVersion(current);
                    hasCurrent = true;
                    category.Clear();
                    continue;
                }
                if (!hasCurrent) { continue; }
                if (trimmed.StartsWith(StringView("### ")))
                {
                    category = trimmed.SubString(4).Trim().ToString();
                    continue;
                }
                if (trimmed.StartsWith(StringView("- ")) || trimmed.StartsWith(StringView("* ")))
                {
                    ChangelogEntry entry;
                    entry.Category = category;
                    entry.Text = trimmed.SubString(2).Trim().ToString();
                    current.Entries.PushBack(std::move(entry));
                }
            }
            if (hasCurrent) { versions.PushBack(std::move(current)); }
            return versions.Count();
        }
        /// <summary>统计条目总数。</summary>
        /// <param name="versions">版本段。</param>
        /// <returns>条目数。</returns>
        [[nodiscard]] static SizeType EntryCount(const Collections::List<ChangelogVersion>& versions)
        {
            SizeType total = 0;
            for (SizeType index = 0; index < versions.Count(); ++index)
            {
                total += versions[index].Entries.Count();
            }
            return total;
        }
    private:
        /// <summary>从标题提取版本号与日期。</summary>
        /// <param name="version">版本段。</param>
        static void ExtractVersion(ChangelogVersion& version)
        {
            const StringView heading(version.Heading);
            const SizeType open = heading.IndexOf(StringView("["));
            const SizeType close = heading.IndexOf(StringView("]"));
            if (open != InvalidIndex && close != InvalidIndex && close > open)
            {
                version.Version = heading.SubString(open + 1, close - open - 1).ToString();
            }
            const SizeType dash = heading.LastIndexOf(StringView(" - "));
            if (dash != InvalidIndex)
            {
                version.Date = heading.SubString(dash + 3).Trim().ToString();
            }
            if (version.Version.IsEmpty())
            {
                version.Version = heading.SubString(3).Trim().ToString();
            }
        }
    };
}
#endif  // ASL_FORMATS_KEEPCHANGELOG_H
