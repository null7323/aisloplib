// ============================================================================
//  ASL/Formats/Vcf.h
//  VCF（Variant Call Format）变异文件读写
//
//    * 解析 ## 元信息、#CHROM 表头与制表符分隔记录；
//    * 记录需至少 8 列（CHROM..INFO），其余列保存在 Extra；
//    * 写出规范表头与记录；非法位置/列数报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_VCF_H
#define ASL_FORMATS_VCF_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>VCF 变异记录。</summary>
    struct VcfRecord final
    {
        /// <summary>染色体。</summary>
        String Chrom;
        /// <summary>位置（1 起始）。</summary>
        UInt32 Position = 0;
        /// <summary>变异 ID。</summary>
        String Id;
        /// <summary>参考等位基因。</summary>
        String Ref;
        /// <summary>替代等位基因。</summary>
        String Alt;
        /// <summary>质量值。</summary>
        String Qual;
        /// <summary>过滤状态。</summary>
        String Filter;
        /// <summary>附加信息字段。</summary>
        String Info;
        /// <summary>第 9 列起的 FORMAT 与样本列。</summary>
        Collections::List<String> Extra;
    };

    /// <summary>VCF 文件。</summary>
    struct VcfDocument final
    {
        /// <summary>## 元信息行（含 ##）。</summary>
        Collections::List<String> Meta;
        /// <summary>## 之后是否还有非标准表头列记录。</summary>
        Collections::List<String> HeaderColumns;
        /// <summary>变异记录列表。</summary>
        Collections::List<VcfRecord> Records;
    };

    /// <summary>VCF 解析与写出。</summary>
    class Vcf final
    {
    public:
        /// <summary>解析 VCF 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, VcfDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            VcfDocument document;
            bool sawHeader = false;
            SizeType start = 0;
            const SizeType textLength = text.Length();
            while (start < textLength)
            {
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                const StringView line(text.Data() + start, end - start);
                start = end < text.Length() && text[end] == '\r' && end + 1 < text.Length() &&
                                text[end + 1] == '\n'
                            ? end + 2
                            : (end < text.Length() ? end + 1 : text.Length());
                if (line.IsEmpty()) { continue; }
                if (line.StartsWith(StringView("##")))
                {
                    document.Meta.PushBack(String(line));
                    continue;
                }
                if (line.StartsWith(StringView("#")))
                {
                    const Collections::List<String> columns = SplitTabs(line);
                    if (columns.Count() < 8 || columns[0] != String("#CHROM"))
                    {
                        return Fail(error, "invalid #CHROM header");
                    }
                    document.HeaderColumns = columns;
                    sawHeader = true;
                    continue;
                }
                if (!sawHeader) { return Fail(error, "record before header"); }
                const Collections::List<String> columns = SplitTabs(line);
                if (columns.Count() < 8) { return Fail(error, "record has fewer than 8 columns"); }
                VcfRecord record;
                UInt32 position = 0;
                if (!ParseUInt(columns[1], position) || position == 0)
                {
                    return Fail(error, "invalid position");
                }
                record.Chrom = columns[0];
                record.Position = position;
                record.Id = columns[2];
                record.Ref = columns[3];
                record.Alt = columns[4];
                record.Qual = columns[5];
                record.Filter = columns[6];
                record.Info = columns[7];
                for (SizeType i = 8; i < columns.Count(); ++i)
                {
                    record.Extra.PushBack(columns[i]);
                }
                document.Records.PushBack(std::move(record));
            }
            if (!sawHeader) { return Fail(error, "missing #CHROM header"); }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 VCF 文本。</summary>
        /// <param name="document">VCF 文件。</param>
        /// <returns>VCF 文本；记录非法时返回空串。</returns>
        [[nodiscard]] static String Write(const VcfDocument& document)
        {
            String output;
            for (const String& meta : document.Meta)
            {
                if (!meta.StartsWith(StringView("##"))) { return String(); }
                output.Append(meta);
                output.PushBack('\n');
            }
            if (document.HeaderColumns.Count() > 0)
            {
                for (SizeType i = 0; i < document.HeaderColumns.Count(); ++i)
                {
                    if (i > 0) { output.PushBack('\t'); }
                    output.Append(document.HeaderColumns[i]);
                }
                output.PushBack('\n');
            }
            else
            {
                output.Append(String("#CHROM\tPOS\tID\tREF\tALT\tQUAL\tFILTER\tINFO\n"));
            }
            for (const VcfRecord& record : document.Records)
            {
                if (record.Chrom.IsEmpty() || record.Position == 0 || record.Ref.IsEmpty() ||
                    record.Alt.IsEmpty())
                {
                    return String();
                }
                output.Append(record.Chrom); output.PushBack('\t');
                AppendUInt(output, record.Position); output.PushBack('\t');
                output.Append(record.Id); output.PushBack('\t');
                output.Append(record.Ref); output.PushBack('\t');
                output.Append(record.Alt); output.PushBack('\t');
                output.Append(record.Qual); output.PushBack('\t');
                output.Append(record.Filter); output.PushBack('\t');
                output.Append(record.Info);
                for (const String& extra : record.Extra)
                {
                    output.PushBack('\t');
                    output.Append(extra);
                }
                output.PushBack('\n');
            }
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static Collections::List<String> SplitTabs(StringView line)
        {
            Collections::List<String> parts;
            SizeType start = 0;
            for (SizeType i = 0; i <= line.Length(); ++i)
            {
                if (i == line.Length() || line[i] == '\t')
                {
                    parts.PushBack(String(StringView(line.Data() + start, i - start)));
                    start = i + 1;
                }
            }
            return parts;
        }

        [[nodiscard]] static bool ParseUInt(StringView text, UInt32& output)
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return false; }
                value = value * 10ull + static_cast<UInt64>(text[i] - '0');
                if (value > 4294967295ull) { return false; }
            }
            output = static_cast<UInt32>(value);
            return true;
        }

        static void AppendUInt(String& output, UInt32 value)
        {
            char buffer[16];
            int n = 0;
            if (value == 0) { buffer[n++] = '0'; }
            while (value > 0) { buffer[n++] = static_cast<char>('0' + value % 10u); value /= 10u; }
            while (n > 0) { output.PushBack(buffer[--n]); }
        }
    };
}  // namespace ASL::Formats
#endif
