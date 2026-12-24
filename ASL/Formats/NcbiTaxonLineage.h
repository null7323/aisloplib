// ASL/Formats/NcbiTaxonLineage.h
// NCBI taxonomy 的 names.dmp 记录
#ifndef ASL_FORMATS_NCBITAXONLINEAGE_H
#define ASL_FORMATS_NCBITAXONLINEAGE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>一条 NCBI 分类名称记录。</summary>
    struct NcbiTaxonFields
    {
        /// <summary>分类号（tax_id）。</summary>
        UInt64 TaxId = 0;
        /// <summary>名称文本（name_txt）。</summary>
        String ScientificName;
        /// <summary>唯一名（unique name），常与名称相同。</summary>
        String UniqueName;
        /// <summary>名称类别（name class），如 scientific name。</summary>
        String NameClass;
    };

    /// <summary>NCBI taxonomy names.dmp 解析器。</summary>
    /// <remarks>
    /// names.dmp 每行由制表符与竖线分隔成 8 列：tax_id | name_txt | unique name |
    /// name class |。竖线本身也占一列，因此字段位于第 0、2、4、6 列。本解析取第一条
    /// 合法记录（常见用法是取首行的科学名）。
    /// </remarks>
    class NcbiTaxonLineage final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NcbiTaxonLineage() = delete;
        /// <summary>解析一条 names.dmp 记录。</summary>
        /// <param name="text">单行记录文本。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>tax_id 为数字且列数足够时返回 true。</returns>
        static bool Parse(StringView text, NcbiTaxonFields& fields)
        {
            const StringView line = text.Trim();
            if (line.IsEmpty()) { return false; }
            const Collections::List<StringView> parts = line.Split('\t');
            if (parts.Count() < 7) { return false; }
            const StringView taxId = parts[0].Trim();
            if (!IsDigits(taxId)) { return false; }
            NcbiTaxonFields result;
            result.TaxId = ToNumber(taxId);
            result.ScientificName = String(parts[2].Trim());
            result.UniqueName = String(parts[4].Trim());
            result.NameClass = String(parts[6].Trim());
            fields = std::move(result);
            return true;
        }
        /// <summary>判断记录名称类别是否为科学名。</summary>
        /// <param name="fields">字段。</param>
        /// <returns>name class 等于 scientific name 时返回 true。</returns>
        [[nodiscard]] static bool IsScientificName(const NcbiTaxonFields& fields) noexcept
        {
            return fields.NameClass == "scientific name";
        }
    private:
        /// <summary>判断是否全为数字。</summary>
        /// <param name="text">文本。</param>
        /// <returns>非空且全为数字返回 true。</returns>
        static bool IsDigits(StringView text) noexcept
        {
            if (text.IsEmpty()) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text[index];
                if (ch < '0' || ch > '9') { return false; }
            }
            return true;
        }
        /// <summary>把纯数字文本转成整数。</summary>
        /// <param name="text">纯数字文本。</param>
        /// <returns>数值。</returns>
        static UInt64 ToNumber(StringView text) noexcept
        {
            UInt64 value = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                value = value * 10 + static_cast<UInt64>(text[index] - '0');
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_NCBITAXONLINEAGE_H
