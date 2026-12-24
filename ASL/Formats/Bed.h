// ============================================================================
//  ASL/Formats/Bed.h
//  BED（Browser Extensible Data）基因组区间读写
//
//    * 解析制表符分隔 3–12 列：chrom/start/end/name/score/strand/扩展列；
//    * 忽略 # 注释、track 与 browser 行；
//    * 写出规范列；列不足/坐标非法/链方向非法报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_BED_H
#define ASL_FORMATS_BED_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>BED 区间记录。</summary>
    struct BedRecord final
    {
        /// <summary>染色体或序列名（第 1 列）。</summary>
        String Chrom;
        /// <summary>起始坐标（0 起始，含）。</summary>
        UInt32 Start = 0;
        /// <summary>结束坐标（不含）。</summary>
        UInt32 End = 0;
        /// <summary>特征名（第 4 列，可空）。</summary>
        String Name;
        /// <summary>得分（第 5 列，可空）。</summary>
        String Score;
        /// <summary>链方向（+、-、. 或空）。</summary>
        String Strand;
        /// <summary>第 7 列起的扩展字段。</summary>
        Collections::List<String> Extra;
    };

    /// <summary>BED 文档。</summary>
    struct BedDocument final
    {
        /// <summary>区间记录列表。</summary>
        Collections::List<BedRecord> Records;
    };

    /// <summary>BED 解析与写出。</summary>
    class Bed final
    {
    public:
        /// <summary>解析 BED 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, BedDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            BedDocument document;
            SizeType start = 0;
            Int32 line = 0;
            const SizeType textLength = text.Length();
            while (start < textLength)
            {
                ++line;
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                const StringView content(text.Data() + start, end - start);
                start = end < text.Length() && text[end] == '\r' && end + 1 < text.Length() &&
                                text[end + 1] == '\n' ? end + 2
                            : (end < text.Length() ? end + 1 : text.Length());
                if (content.IsEmpty() || content[0] == '#') { continue; }
                if (content.StartsWith(StringView("track")) ||
                    content.StartsWith(StringView("browser")))
                {
                    continue;
                }
                const Collections::List<String> columns = SplitTabs(content);
                if (columns.Count() < 3 || columns.Count() > 12)
                {
                    return Fail(error, line, "expected 3-12 columns");
                }
                UInt32 startPos = 0;
                UInt32 endPos = 0;
                if (!ParseUInt(columns[1], startPos) || !ParseUInt(columns[2], endPos) ||
                    endPos <= startPos)
                {
                    return Fail(error, line, "invalid interval");
                }
                BedRecord record;
                record.Chrom = columns[0];
                record.Start = startPos;
                record.End = endPos;
                if (columns.Count() >= 4) { record.Name = columns[3]; }
                if (columns.Count() >= 5) { record.Score = columns[4]; }
                if (columns.Count() >= 6)
                {
                    record.Strand = columns[5];
                    if (record.Strand != String("+") && record.Strand != String("-") &&
                        record.Strand != String(".") && !record.Strand.IsEmpty())
                    {
                        return Fail(error, line, "invalid strand");
                    }
                }
                for (SizeType i = 6; i < columns.Count(); ++i)
                {
                    record.Extra.PushBack(columns[i]);
                }
                document.Records.PushBack(std::move(record));
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 BED 文本。</summary>
        /// <param name="document">BED 文档。</param>
        /// <returns>BED 文本；记录非法时返回空串。</returns>
        [[nodiscard]] static String Write(const BedDocument& document)
        {
            String output;
            for (const BedRecord& record : document.Records)
            {
                if (record.Chrom.IsEmpty() || record.End <= record.Start) { return String(); }
                if (record.Strand != String("+") && record.Strand != String("-") &&
                    record.Strand != String(".") && !record.Strand.IsEmpty())
                {
                    return String();
                }
                if (record.Extra.Count() > 0 &&
                    (record.Name.IsEmpty() || record.Score.IsEmpty()))
                {
                    return String();
                }
                output.Append(record.Chrom);
                output.PushBack('\t');
                AppendUInt(output, record.Start);
                output.PushBack('\t');
                AppendUInt(output, record.End);
                if (!record.Name.IsEmpty() || !record.Score.IsEmpty() || !record.Strand.IsEmpty() ||
                    record.Extra.Count() > 0)
                {
                    output.PushBack('\t');
                    output.Append(record.Name);
                }
                if (!record.Score.IsEmpty() || !record.Strand.IsEmpty() || record.Extra.Count() > 0)
                {
                    output.PushBack('\t');
                    output.Append(record.Score);
                }
                if (!record.Strand.IsEmpty() || record.Extra.Count() > 0)
                {
                    output.PushBack('\t');
                    output.Append(record.Strand);
                }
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
        static bool Fail(String* error, Int32 line, const char* message)
        {
            if (error == nullptr) { return false; }
            String text("line ");
            char buffer[16];
            int n = 0;
            Int32 value = line;
            do { buffer[n++] = static_cast<char>('0' + value % 10); value /= 10; } while (value > 0);
            while (n > 0) { text.PushBack(buffer[--n]); }
            text.Append(String(": "));
            text.Append(String(message));
            *error = std::move(text);
            return false;
        }

        [[nodiscard]] static Collections::List<String> SplitTabs(StringView line)
        {
            Collections::List<String> parts;
            SizeType begin = 0;
            for (SizeType i = 0; i <= line.Length(); ++i)
            {
                if (i == line.Length() || line[i] == '\t')
                {
                    parts.PushBack(String(StringView(line.Data() + begin, i - begin)));
                    begin = i + 1;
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
