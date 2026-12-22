// ASL/Formats/VcfHeader.h
// VCF 4.x 变异文件的文本头
#ifndef ASL_FORMATS_VCFHEADER_H
#define ASL_FORMATS_VCFHEADER_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>VCF 文本头摘要。</summary>
    struct VcfHeaderInfo
    {
        /// <summary>文件格式版本，如 4.2。</summary>
        String Version;
        /// <summary>## 元信息行数。</summary>
        SizeType MetaCount = 0;
        /// <summary>样本列数（表头行 FORMAT 之后的列数）。</summary>
        SizeType SampleCount = 0;
        /// <summary>是否出现 #CHROM 表头行。</summary>
        bool HasColumnHeader = false;
    };

    /// <summary>VCF 文本头解析器。</summary>
    /// <remarks>
    /// 首部由若干 ## 元信息行组成，其中 ##fileformat=VCFv4.2 给出格式版本；
    /// 之后是制表符分隔的 #CHROM 表头行。表头固定 8 列固定字段，出现 FORMAT
    /// 列（第 9 列）时其后的每一列都是一个样本。
    /// </remarks>
    class VcfHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VcfHeader() = delete;
        /// <summary>解析 VCF 文本头。</summary>
        /// <param name="text">文件文本（可只含头部）。</param>
        /// <param name="info">输出摘要。</param>
        /// <returns>同时找到版本与 #CHROM 表头行时返回 true。</returns>
        static bool Parse(StringView text, VcfHeaderInfo& info)
        {
            if (text.IsEmpty()) { return false; }
            VcfHeaderInfo result;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index].TrimEnd();
                if (line.IsEmpty()) { continue; }
                if (line.StartsWith(StringView("##")))
                {
                    ++result.MetaCount;
                    if (line.StartsWith(StringView("##fileformat=VCFv")))
                    {
                        result.Version = String(line.SubString(17).Trim());
                    }
                    continue;
                }
                if (line.StartsWith(StringView("#CHROM")))
                {
                    result.HasColumnHeader = true;
                    result.SampleCount = CountSamples(line);
                }
            }
            info = std::move(result);
            return info.HasColumnHeader && !info.Version.IsEmpty();
        }
        /// <summary>判断版本号是否属于 4.x 系列。</summary>
        /// <param name="info">已解析的头摘要。</param>
        /// <returns>版本以 "4." 开头时返回 true。</returns>
        [[nodiscard]] static bool IsVersion4(const VcfHeaderInfo& info) noexcept
        {
            return info.Version.Length() >= 2 && info.Version[0] == '4' && info.Version[1] == '.';
        }
    private:
        /// <summary>统计表头行的样本列数。</summary>
        /// <param name="line">#CHROM 表头行。</param>
        /// <returns>第 9 列之后剩余的列数。</returns>
        static SizeType CountSamples(StringView line)
        {
            const SizeType columns = line.Split('\t').Count();
            return columns > 9 ? columns - 9 : 0;
        }
    };
}
#endif  // ASL_FORMATS_VCFHEADER_H
