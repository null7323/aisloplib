// ASL/Formats/StockholmAlignment.h
// Stockholm 多序列比对格式
#ifndef ASL_FORMATS_STOCKHOLMALIGNMENT_H
#define ASL_FORMATS_STOCKHOLMALIGNMENT_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Stockholm 比对摘要。</summary>
    struct StockholmFields
    {
        /// <summary>头行版本，如 1.0。</summary>
        String Version;
        /// <summary>序列条数（同名行按一条计）。</summary>
        SizeType SequenceCount = 0;
        /// <summary>注释行数（以 # 开头但不含头行）。</summary>
        SizeType AnnotationCount = 0;
        /// <summary>是否遇到 // 结束标记。</summary>
        bool HasTerminator = false;
    };

    /// <summary>Stockholm 比对格式解析器。</summary>
    /// <remarks>
    /// 首行固定为 # STOCKHOLM 1.0，之后每行形如 "name sequence"，按空格或制表符
    /// 分隔；以 # 开头的是注释（如 #=GC SS_cons），// 结束一条比对记录。同名序列
    /// 会在多个块里重复出现，因此序列数按名称去重统计。
    /// </remarks>
    class StockholmAlignment final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StockholmAlignment() = delete;
        /// <summary>解析 Stockholm 比对文本。</summary>
        /// <param name="text">比对文本。</param>
        /// <param name="fields">输出摘要。</param>
        /// <returns>头行合法且至少有一条序列时返回 true。</returns>
        static bool Parse(StringView text, StockholmFields& fields)
        {
            if (text.IsEmpty()) { return false; }
            StockholmFields result;
            Collections::List<StringView> names;
            bool hasHeader = false;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index].Trim();
                if (line.IsEmpty()) { continue; }
                if (line.StartsWith(StringView("# STOCKHOLM")))
                {
                    hasHeader = true;
                    result.Version = String(line.SubString(11).Trim());
                    continue;
                }
                if (!hasHeader) { return false; }
                if (line.StartsWith(StringView("//")))
                {
                    result.HasTerminator = true;
                    break;
                }
                if (line[0] == '#')
                {
                    ++result.AnnotationCount;
                    continue;
                }
                const Collections::List<StringView> parts =
                    line.SplitAny(StringView(" \t"), StringSplitOptions::RemoveEmptyEntries);
                if (parts.Count() < 2) { continue; }
                if (names.Contains(parts[0])) { continue; }
                names.PushBack(parts[0]);
            }
            result.SequenceCount = names.Count();
            fields = std::move(result);
            return hasHeader && fields.SequenceCount > 0;
        }
        /// <summary>判断比对是否带结束标记。</summary>
        /// <param name="fields">已解析的摘要。</param>
        /// <returns>出现过 // 时返回 true。</returns>
        [[nodiscard]] static bool IsComplete(const StockholmFields& fields) noexcept
        {
            return fields.HasTerminator;
        }
    };
}
#endif  // ASL_FORMATS_STOCKHOLMALIGNMENT_H
