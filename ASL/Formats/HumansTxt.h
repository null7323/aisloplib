// ASL/Formats/HumansTxt.h
// humans.txt 分节内容
#ifndef ASL_FORMATS_HUMANSTXT_H
#define ASL_FORMATS_HUMANSTXT_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>humans.txt 的一条键值记录。</summary>
    struct HumansEntry
    {
        /// <summary>所属小节（如 TEAM）。</summary>
        String Section;
        /// <summary>键名（冒号之前）。</summary>
        String Key;
        /// <summary>值（冒号之后）。</summary>
        String Value;
    };

    /// <summary>humans.txt 摘要。</summary>
    struct HumansTxtDocument
    {
        /// <summary>记录列表。</summary>
        Collections::List<HumansEntry> Entries;
        /// <summary>小节列表（按出现顺序去重）。</summary>
        Collections::List<String> Sections;
    };

    /// <summary>humans.txt 解析器。</summary>
    /// <remarks>
    /// 文件由 "/ * 小节名 * /" 分段，段内是 "键: 值" 这样的行；
    /// 以 # 开头的是注释。这里把每条记录连同其所属小节一起输出，
    /// 便于按小节过滤或整体转成字典。
    /// </remarks>
    class HumansTxt final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HumansTxt() = delete;
        /// <summary>解析 humans.txt 文本。</summary>
        /// <param name="text">文本。</param>
        /// <param name="document">输出摘要。</param>
        /// <returns>记录条数。</returns>
        static SizeType Parse(StringView text, HumansTxtDocument& document)
        {
            HumansTxtDocument result;
            String current;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index].Trim();
                if (line.IsEmpty() || line.Data()[0] == '#') { continue; }
                if (line.StartsWith(StringView("/*")))
                {
                    StringView body = line.SubString(2).Trim();
                    const SizeType end = body.IndexOf(StringView("*/"));
                    if (end != StringView::NPos) { body = body.SubString(0, end).Trim(); }
                    current = String(body);
                    bool known = false;
                    for (SizeType slot = 0; slot < result.Sections.Count(); ++slot)
                    {
                        if (result.Sections[slot] == current) { known = true; }
                    }
                    if (!known) { result.Sections.PushBack(current); }
                    continue;
                }
                const SizeType colon = line.IndexOf(':');
                if (colon == StringView::NPos) { continue; }
                HumansEntry entry;
                entry.Section = current;
                entry.Key = String(line.SubString(0, colon).Trim());
                entry.Value = String(line.SubString(colon + 1).Trim());
                result.Entries.PushBack(std::move(entry));
            }
            document = std::move(result);
            return document.Entries.Count();
        }
        /// <summary>按小节统计记录条数。</summary>
        /// <param name="document">摘要。</param>
        /// <param name="section">小节名。</param>
        /// <returns>条数。</returns>
        [[nodiscard]] static SizeType CountInSection(const HumansTxtDocument& document,
                                                     StringView section)
        {
            SizeType total = 0;
            for (SizeType index = 0; index < document.Entries.Count(); ++index)
            {
                total += document.Entries[index].Section == String(section) ? 1u : 0u;
            }
            return total;
        }
    };
}
#endif  // ASL_FORMATS_HUMANSTXT_H
