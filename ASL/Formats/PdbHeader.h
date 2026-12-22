// ASL/Formats/PdbHeader.h
// PDB 结构统计（ATOM / HETATM 记录与 HEADER、TITLE）
#ifndef ASL_FORMATS_PDBHEADER_H
#define ASL_FORMATS_PDBHEADER_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>PDB 文件统计字段。</summary>
    struct PdbHeaderInfo
    {
        /// <summary>ATOM 记录数。</summary>
        SizeType AtomCount = 0;
        /// <summary>HETATM 记录数。</summary>
        SizeType HetAtomCount = 0;
        /// <summary>HEADER 记录的分子分类。</summary>
        String Classification;
        /// <summary>TITLE 记录拼接出的标题。</summary>
        String Title;
    };

    /// <summary>PDB 文件解析器。</summary>
    /// <remarks>
    /// 逐行判断记录名：ATOM 与 HETATM 只计数，HEADER 取第 11 到 50 列作为
    /// 分类，TITLE 取第 11 列之后的内容并按空格拼接。
    /// </remarks>
    class PdbHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PdbHeader() = delete;
        /// <summary>统计结构记录。</summary>
        /// <param name="text">PDB 文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>原子与杂原子记录数之和。</returns>
        static SizeType Parse(StringView text, PdbHeaderInfo& info)
        {
            PdbHeaderInfo result;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index];
                if (line.StartsWith(StringView("ATOM")))
                {
                    ++result.AtomCount;
                    continue;
                }
                if (line.StartsWith(StringView("HETATM")))
                {
                    ++result.HetAtomCount;
                    continue;
                }
                if (line.StartsWith(StringView("HEADER")))
                {
                    result.Classification = String(line.SubView(10, 40).Trim());
                    continue;
                }
                if (line.StartsWith(StringView("TITLE")))
                {
                    const StringView part = line.SubView(10).Trim();
                    if (part.IsEmpty()) { continue; }
                    if (!result.Title.IsEmpty()) { result.Title.PushBack(' '); }
                    result.Title.Append(part);
                }
            }
            info = std::move(result);
            return info.AtomCount + info.HetAtomCount;
        }
        /// <summary>取关键字之后的内容。</summary>
        /// <param name="line">行文本。</param>
        /// <param name="keyword">记录关键字。</param>
        /// <returns>关键字之后的内容；不匹配返回空视图。</returns>
        [[nodiscard]] static StringView RecordBody(StringView line, StringView keyword) noexcept
        {
            if (!line.StartsWith(keyword)) { return StringView(); }
            return line.SubView(keyword.Length());
        }
    };
}
#endif  // ASL_FORMATS_PDBHEADER_H
