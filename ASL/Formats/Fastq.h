// ============================================================================
//  ASL/Formats/Fastq.h
//  FASTQ 测序 reads 读写
//
//    * 解析 @header、序列行、+ 分隔与质量行；
//    * 支持多行序列/质量拼接，校验质量长度与序列一致；
//    * 写出规范四行形式，失败不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_FASTQ_H
#define ASL_FORMATS_FASTQ_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>FASTQ read 记录。</summary>
    struct FastqRecord final
    {
        /// <summary>@ 之后的标题文本。</summary>
        String Header;
        /// <summary>碱基序列。</summary>
        String Sequence;
        /// <summary>+ 行上的可选附加说明。</summary>
        String PlusExtra;
        /// <summary>质量字符串；长度须与 Sequence 相同。</summary>
        String Quality;
    };

    /// <summary>FASTQ 文件。</summary>
    struct FastqFile final
    {
        /// <summary>read 记录列表。</summary>
        Collections::List<FastqRecord> Records;
    };

    /// <summary>FASTQ 解析与写出。</summary>
    class Fastq final
    {
    public:
        /// <summary>解析 FASTQ 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, FastqFile& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Collections::List<String> lines;
            if (!SplitLines(text, lines)) { return Fail(error, "line split failed"); }
            FastqFile file;
            SizeType index = 0;
            while (index < lines.Count())
            {
                StringView header = StringView(String(lines[index]));
                if (header.IsEmpty() || header[0] != '@')
                {
                    return Fail(error, "expected @header");
                }
                FastqRecord record;
                record.Header = String(StringView(header.Data() + 1, header.Length() - 1));
                ++index;
                String sequence;
                while (index < lines.Count())
                {
                    const StringView line = StringView(String(lines[index]));
                    if (!line.IsEmpty() && line[0] == '+') { break; }
                    if (!line.IsEmpty() && line[0] == '@') { return Fail(error, "missing + separator"); }
                    sequence.Append(line);
                    ++index;
                }
                if (sequence.IsEmpty()) { return Fail(error, "empty sequence"); }
                if (index >= lines.Count()) { return Fail(error, "missing + separator"); }
                const StringView plus = StringView(String(lines[index]));
                record.PlusExtra = String(StringView(plus.Data() + 1, plus.Length() - 1));
                ++index;
                String quality;
                while (index < lines.Count() && quality.Length() < sequence.Length())
                {
                    quality.Append(String(lines[index]));
                    ++index;
                }
                if (quality.Length() != sequence.Length())
                {
                    return Fail(error, "quality length mismatch");
                }
                record.Sequence = std::move(sequence);
                record.Quality = std::move(quality);
                file.Records.PushBack(std::move(record));
            }
            if (file.Records.Count() == 0) { return Fail(error, "empty FASTQ"); }
            output = std::move(file);
            return true;
        }

        /// <summary>写出 FASTQ 文本。</summary>
        /// <param name="file">FASTQ 文件。</param>
        /// <returns>FASTQ 文本；记录非法时返回空串。</returns>
        [[nodiscard]] static String Write(const FastqFile& file)
        {
            if (file.Records.Count() == 0) { return String(); }
            String output;
            for (const FastqRecord& record : file.Records)
            {
                if (record.Header.IsEmpty() || record.Sequence.IsEmpty() ||
                    record.Sequence.Length() != record.Quality.Length())
                {
                    return String();
                }
                output.Append(String("@"));
                output.Append(record.Header);
                output.Append(String("\n"));
                output.Append(record.Sequence);
                output.Append(String("\n+"));
                output.Append(record.PlusExtra);
                output.Append(String("\n"));
                output.Append(record.Quality);
                output.Append(String("\n"));
            }
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static bool SplitLines(StringView text, Collections::List<String>& lines)
        {
            SizeType start = 0;
            const SizeType textLength = text.Length();
            while (start < textLength)
            {
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                String line(text.Data() + start, end - start);
                if (!line.IsEmpty() && line[line.Length() - 1] == ' ')
                {
                    line = line.TrimEnd(' ');
                }
                lines.PushBack(std::move(line));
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
            return true;
        }
    };
}  // namespace ASL::Formats
#endif
