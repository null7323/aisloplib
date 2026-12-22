// ASL/Formats/ClustalAlignment.h
// Clustal 多序列比对格式
#ifndef ASL_FORMATS_CLUSTALALIGNMENT_H
#define ASL_FORMATS_CLUSTALALIGNMENT_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Clustal 比对摘要。</summary>
    struct ClustalFields
    {
        /// <summary>首行声明，如 CLUSTAL W (1.83) multiple sequence alignment。</summary>
        String Header;
        /// <summary>序列条数（同名行按一条计）。</summary>
        SizeType SequenceCount = 0;
        /// <summary>比对块数（空行分隔的组数）。</summary>
        SizeType BlockCount = 0;
    };

    /// <summary>Clustal 比对解析器。</summary>
    /// <remarks>
    /// 首行以 CLUSTAL 开头声明版本，随后是若干比对块；每块内每行形如
    /// "name 大写序列"，块之间用空行分隔，块尾还可能跟一行以 * : . 组成的
    /// 一致性标记。序列名在每块里重复出现，因此按名称去重统计条数。
    /// </remarks>
    class ClustalAlignment final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ClustalAlignment() = delete;
        /// <summary>解析 Clustal 比对文本。</summary>
        /// <param name="text">比对文本。</param>
        /// <param name="fields">输出摘要。</param>
        /// <returns>首行合法且至少有一条序列时返回 true。</returns>
        static bool Parse(StringView text, ClustalFields& fields)
        {
            if (text.IsEmpty()) { return false; }
            const Collections::List<StringView> lines = text.Split('\n');
            SizeType cursor = 0;
            while (cursor < lines.Count() && lines[cursor].Trim().IsEmpty()) { ++cursor; }
            if (cursor >= lines.Count()) { return false; }
            const StringView head = lines[cursor].Trim();
            if (!head.StartsWith(StringView("CLUSTAL"))) { return false; }
            ClustalFields result;
            result.Header = String(head);
            Collections::List<StringView> names;
            bool inBlock = false;
            for (++cursor; cursor < lines.Count(); ++cursor)
            {
                const StringView line = lines[cursor].Trim();
                if (line.IsEmpty())
                {
                    inBlock = false;
                    continue;
                }
                const Collections::List<StringView> parts =
                    line.SplitAny(StringView(" \t"), StringSplitOptions::RemoveEmptyEntries);
                if (parts.Count() < 2) { continue; }
                if (parts[0] == "*") { continue; }
                if (!inBlock)
                {
                    ++result.BlockCount;
                    inBlock = true;
                }
                if (!names.Contains(parts[0])) { names.PushBack(parts[0]); }
            }
            result.SequenceCount = names.Count();
            fields = std::move(result);
            return fields.SequenceCount > 0;
        }
        /// <summary>判断是否为 Clustal Omega 头。</summary>
        /// <param name="fields">已解析的摘要。</param>
        /// <returns>首行含 "CLUSTAL O" 时返回 true。</returns>
        [[nodiscard]] static bool IsClustalOmega(const ClustalFields& fields) noexcept
        {
            return fields.Header.View().StartsWith(StringView("CLUSTAL O"));
        }
    };
}
#endif  // ASL_FORMATS_CLUSTALALIGNMENT_H
