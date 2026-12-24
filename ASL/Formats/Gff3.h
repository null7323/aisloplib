// ============================================================================
//  ASL/Formats/Gff3.h
//  GFF3 基因组注释文件读写
//
//    * 解析 ## 元信息、# 注释与 9 列制表符特征行；
//    * 校验起止坐标为 1 起始整数且 start <= end，strand 为 +/-/./?；
//    * 写出规范 9 列形式，失败不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_GFF3_H
#define ASL_FORMATS_GFF3_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>GFF3 特征行。</summary>
    struct Gff3Feature final
    {
        /// <summary>序列标识（第 1 列）。</summary>
        String SeqId;
        /// <summary>来源（第 2 列）。</summary>
        String Source;
        /// <summary>特征类型（第 3 列）。</summary>
        String Type;
        /// <summary>起始坐标（1 起始）。</summary>
        UInt32 Start = 0;
        /// <summary>结束坐标（含）。</summary>
        UInt32 End = 0;
        /// <summary>得分（. 或数值）。</summary>
        String Score;
        /// <summary>链方向（+、-、. 或 ?）。</summary>
        String Strand;
        /// <summary>相位（0/1/2 或 .）。</summary>
        String Phase;
        /// <summary>属性串（分号分隔 key=value）。</summary>
        String Attributes;
    };

    /// <summary>GFF3 文件。</summary>
    struct Gff3Document final
    {
        /// <summary>## 元信息行（含 ##）。</summary>
        Collections::List<String> Meta;
        /// <summary>特征列表。</summary>
        Collections::List<Gff3Feature> Features;
    };

    /// <summary>GFF3 解析与写出。</summary>
    class Gff3 final
    {
    public:
        /// <summary>解析 GFF3 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, Gff3Document& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Gff3Document document;
            SizeType start = 0;
            bool sawVersion = false;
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
                    if (line.StartsWith(StringView("##gff-version")))
                    {
                        if (!line.StartsWith(StringView("##gff-version 3")))
                        {
                            return Fail(error, "unsupported GFF version");
                        }
                        sawVersion = true;
                    }
                    document.Meta.PushBack(String(line));
                    continue;
                }
                if (line.StartsWith(StringView("##FASTA"))) { break; }
                if (line[0] == '#') { continue; }
                const Collections::List<String> columns = SplitTabs(line);
                if (columns.Count() != 9) { return Fail(error, "expected 9 columns"); }
                Gff3Feature feature;
                UInt32 startPos = 0;
                UInt32 endPos = 0;
                if (!ParseUInt(columns[3], startPos) || !ParseUInt(columns[4], endPos) ||
                    startPos == 0 || endPos < startPos)
                {
                    return Fail(error, "invalid coordinates");
                }
                if (columns[6] != String("+") && columns[6] != String("-") &&
                    columns[6] != String(".") && columns[6] != String("?"))
                {
                    return Fail(error, "invalid strand");
                }
                if (columns[7] != String("0") && columns[7] != String("1") &&
                    columns[7] != String("2") && columns[7] != String("."))
                {
                    return Fail(error, "invalid phase");
                }
                feature.SeqId = columns[0];
                feature.Source = columns[1];
                feature.Type = columns[2];
                feature.Start = startPos;
                feature.End = endPos;
                feature.Score = columns[5];
                feature.Strand = columns[6];
                feature.Phase = columns[7];
                feature.Attributes = columns[8];
                document.Features.PushBack(std::move(feature));
            }
            if (!sawVersion) { return Fail(error, "missing ##gff-version 3"); }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 GFF3 文本。</summary>
        /// <param name="document">GFF3 文件。</param>
        /// <returns>GFF3 文本；特征非法时返回空串。</returns>
        [[nodiscard]] static String Write(const Gff3Document& document)
        {
            String output;
            bool hasVersion = false;
            for (const String& meta : document.Meta)
            {
                if (!meta.StartsWith(StringView("##"))) { return String(); }
                if (meta.StartsWith(StringView("##gff-version"))) { hasVersion = true; }
                output.Append(meta);
                output.PushBack('\n');
            }
            if (!hasVersion) { output.Append(String("##gff-version 3\n")); }
            for (const Gff3Feature& f : document.Features)
            {
                if (f.SeqId.IsEmpty() || f.Type.IsEmpty() || f.Start == 0 ||
                    f.End < f.Start || f.Strand.IsEmpty() || f.Phase.IsEmpty())
                {
                    return String();
                }
                output.Append(f.SeqId); output.PushBack('\t');
                output.Append(f.Source); output.PushBack('\t');
                output.Append(f.Type); output.PushBack('\t');
                AppendUInt(output, f.Start); output.PushBack('\t');
                AppendUInt(output, f.End); output.PushBack('\t');
                output.Append(f.Score.IsEmpty() ? String(".") : f.Score); output.PushBack('\t');
                output.Append(f.Strand); output.PushBack('\t');
                output.Append(f.Phase); output.PushBack('\t');
                output.Append(f.Attributes);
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
