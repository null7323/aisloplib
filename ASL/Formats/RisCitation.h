// ASL/Formats/RisCitation.h
// RIS 参考文献
#ifndef ASL_FORMATS_RISCITATION_H
#define ASL_FORMATS_RISCITATION_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>一条 RIS 标签。</summary>
    struct RisEntry
    {
        /// <summary>两字符标签（TY、AU、TI、PY、ER ...）。</summary>
        String Tag;
        /// <summary>标签值（去掉前导空格与尾随空白）。</summary>
        String Value;
    };

    /// <summary>RIS 文献摘要。</summary>
    struct RisCitationDocument
    {
        /// <summary>按出现顺序保存的标签列表。</summary>
        Collections::List<RisEntry> Entries;
    };

    /// <summary>RIS 参考文献解析器。</summary>
    /// <remarks>
    /// RIS 每行形如 "TY  - JOUR"：前两字符是标签，第 5 字符固定为连字符，
    /// 其后的内容为值。一条记录以 TY 开始、ER 结束，AU、KW 等标签可重复。
    /// 本类只把每行拆成标签与值，不合并记录、不解码转义。
    /// </remarks>
    class RisCitation final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RisCitation() = delete;
        /// <summary>解析 RIS 文本。</summary>
        /// <param name="text">文件全文。</param>
        /// <param name="document">输出摘要。</param>
        /// <returns>识别到的标签行数。</returns>
        static SizeType Parse(StringView text, RisCitationDocument& document)
        {
            RisCitationDocument result;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index].Trim();
                if (line.Length() < 5 || line.Data()[4] != '-') { continue; }
                RisEntry entry;
                entry.Tag = String(line.SubView(0, 2).Trim());
                entry.Value = String(line.SubView(5).Trim());
                if (entry.Tag.IsEmpty()) { continue; }
                result.Entries.PushBack(std::move(entry));
            }
            document = std::move(result);
            return document.Entries.Count();
        }
        /// <summary>取指定标签的第一个值。</summary>
        /// <param name="document">摘要。</param>
        /// <param name="tag">标签名。</param>
        /// <returns>标签值；不存在返回空串。</returns>
        static String ValueOf(const RisCitationDocument& document, StringView tag)
        {
            for (SizeType index = 0; index < document.Entries.Count(); ++index)
            {
                if (document.Entries[index].Tag.Equals(tag)) { return document.Entries[index].Value; }
            }
            return String();
        }
        /// <summary>判断是否含记录类型行。</summary>
        /// <param name="document">摘要。</param>
        /// <returns>存在 TY 标签返回 true。</returns>
        [[nodiscard]] static bool HasReference(const RisCitationDocument& document) noexcept
        {
            for (SizeType index = 0; index < document.Entries.Count(); ++index)
            {
                if (document.Entries[index].Tag.Equals(StringView("TY"))) { return true; }
            }
            return false;
        }
    };
}
#endif  // ASL_FORMATS_RISCITATION_H
