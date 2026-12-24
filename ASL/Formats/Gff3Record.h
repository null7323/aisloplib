// ASL/Formats/Gff3Record.h
// GFF3 九列特征记录
#ifndef ASL_FORMATS_GFF3RECORD_H
#define ASL_FORMATS_GFF3RECORD_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>GFF3 记录字段。</summary>
    struct Gff3RecordFields
    {
        /// <summary>第 1 列：序列编号。</summary>
        String SeqId;
        /// <summary>第 2 列：来源。</summary>
        String Source;
        /// <summary>第 3 列：特征类型。</summary>
        String Type;
        /// <summary>第 4 列：起始位置，1 基。</summary>
        SizeType Start = 0;
        /// <summary>第 5 列：结束位置。</summary>
        SizeType End = 0;
        /// <summary>第 6 列：得分文本。</summary>
        String Score;
        /// <summary>第 7 列：链方向。</summary>
        char Strand = '.';
        /// <summary>第 8 列：相位。</summary>
        UInt8 Phase = 0;
        /// <summary>第 9 列：属性原文。</summary>
        String Attributes;
        /// <summary>属性条数，按分号切分。</summary>
        SizeType AttributeCount = 0;
    };

    /// <summary>GFF3 记录解析器。</summary>
    /// <remarks>
    /// 一行必须由制表符分隔出 9 列，少于 9 列或注释行一律判为无效。
    /// 属性列以分号分隔键值对，空属性列计 0 条。
    /// </remarks>
    class Gff3Record final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Gff3Record() = delete;
        /// <summary>解析单行记录。</summary>
        /// <param name="line">一行文本。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>列数足够且非注释行时返回 true。</returns>
        static bool Parse(StringView line, Gff3RecordFields& fields)
        {
            if (IsComment(line)) { return false; }
            const Collections::List<StringView> columns = line.Split('\t');
            if (columns.Count() < 9) { return false; }
            Gff3RecordFields result;
            result.SeqId = String(columns[0]);
            result.Source = String(columns[1]);
            result.Type = String(columns[2]);
            result.Start = ToNumber(columns[3]);
            result.End = ToNumber(columns[4]);
            result.Score = String(columns[5]);
            result.Strand = columns[6].IsEmpty() ? '.' : columns[6][0];
            result.Phase = static_cast<UInt8>(ToNumber(columns[7]));
            result.Attributes = String(columns[8]);
            result.AttributeCount = CountAttributes(columns[8]);
            fields = std::move(result);
            return true;
        }
        /// <summary>统计属性条数。</summary>
        /// <param name="attributes">属性列文本。</param>
        /// <returns>分号分隔的键值对条数。</returns>
        [[nodiscard]] static SizeType CountAttributes(StringView attributes) noexcept
        {
            if (attributes.Trim().IsEmpty()) { return 0; }
            SizeType count = 1;
            const SizeType attributesLength = attributes.Length();
            for (SizeType index = 0; index < attributesLength; ++index)
            {
                if (attributes[index] == ';') { ++count; }
            }
            return count;
        }
        /// <summary>判断是否为注释行。</summary>
        /// <param name="line">一行文本。</param>
        /// <returns>以 # 开头时返回 true。</returns>
        [[nodiscard]] static bool IsComment(StringView line) noexcept
        {
            return line.StartsWith(StringView("#"));
        }
    private:
        /// <summary>取文本中的数字。</summary>
        /// <param name="text">文本。</param>
        /// <returns>数值；没有数字返回 0。</returns>
        static SizeType ToNumber(StringView text) noexcept
        {
            SizeType value = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text[index];
                if (ch < '0' || ch > '9') { continue; }
                value = value * 10 + static_cast<SizeType>(ch - '0');
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_GFF3RECORD_H
