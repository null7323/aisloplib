// ============================================================================
//  ASL/Formats/Fasta.h
//  FASTA 生物序列读写
//
//    * 解析 >header 与后续多行序列，忽略空行与 ; 注释；
//    * 校验序列字符集与记录完整性；
//    * 写出时按固定宽度折行，失败不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_FASTA_H
#define ASL_FORMATS_FASTA_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>FASTA 序列记录。</summary>
    struct FastaRecord final
    {
        /// <summary>&gt; 之后的标题文本。</summary>
        String Header;
        /// <summary>序列文本。</summary>
        String Sequence;
    };

    /// <summary>FASTA 文件。</summary>
    struct FastaFile final
    {
        /// <summary>序列记录列表。</summary>
        Collections::List<FastaRecord> Records;
    };

    /// <summary>FASTA 解析与写出。</summary>
    class Fasta final
    {
    public:
        /// <summary>解析 FASTA 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, FastaFile& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Collections::List<String> lines;
            SplitLines(text, lines);
            FastaFile file;
            FastaRecord* current = nullptr;
            for (const String& lineValue : lines)
            {
                const StringView line(lineValue.Data(), lineValue.Length());
                if (line.IsEmpty() || line[0] == ';') { continue; }
                if (line[0] == '>')
                {
                    const StringView header(line.Data() + 1, line.Length() - 1);
                    if (header.IsEmpty()) { return Fail(error, "empty FASTA header"); }
                    FastaRecord record;
                    record.Header = String(header);
                    file.Records.PushBack(std::move(record));
                    current = &file.Records[file.Records.Count() - 1];
                    continue;
                }
                if (current == nullptr) { return Fail(error, "sequence before header"); }
                if (!IsSequence(line)) { return Fail(error, "invalid sequence character"); }
                current->Sequence.Append(line);
            }
            if (file.Records.Count() == 0) { return Fail(error, "empty FASTA"); }
            for (const FastaRecord& record : file.Records)
            {
                if (record.Sequence.IsEmpty()) { return Fail(error, "record without sequence"); }
            }
            output = std::move(file);
            return true;
        }

        /// <summary>写出 FASTA 文本，序列每行最多 60 字符。</summary>
        /// <param name="file">FASTA 文件。</param>
        /// <returns>FASTA 文本；记录非法时返回空串。</returns>
        [[nodiscard]] static String Write(const FastaFile& file)
        {
            if (file.Records.Count() == 0) { return String(); }
            String output;
            for (const FastaRecord& record : file.Records)
            {
                if (record.Header.IsEmpty() || record.Sequence.IsEmpty() ||
                    !IsSequence(StringView(record.Sequence)))
                {
                    return String();
                }
                output.Append(String(">"));
                output.Append(record.Header);
                output.Append(String("\n"));
                for (SizeType i = 0; i < record.Sequence.Length(); i += 60)
                {
                    const SizeType count = record.Sequence.Length() - i < 60
                                               ? record.Sequence.Length() - i
                                               : 60;
                    output.Append(StringView(record.Sequence.Data() + i, count));
                    output.Append(String("\n"));
                }
            }
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static bool IsSequence(StringView text)
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                const bool valid = (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                                   ch == '-' || ch == '*' || ch == 'N' || ch == 'n';
                if (!valid) { return false; }
            }
            return true;
        }

        static void SplitLines(StringView text, Collections::List<String>& lines)
        {
            SizeType start = 0;
            const SizeType textLength = text.Length();
            while (start < textLength)
            {
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                lines.PushBack(String(text.Data() + start, end - start));
                if (end < text.Length() && text[end] == '\r' && end + 1 < text.Length() &&
                    text[end + 1] == '\n')
                {
                    start = end + 2;
                }
                else if (end < text.Length())
                {
                    start = end + 1;
                }
                else
                {
                    start = text.Length();
                }
            }
        }
    };
}  // namespace ASL::Formats
#endif
