// ============================================================================
//  ASL/Formats/Phylip.h
//  PHYLIP 顺序格式序列比对读写
//
//    * 解析首行 taxa sites，随后每条记录为 名称 + 序列（可跨行）；
//    * 校验记录数、序列长度与合法字符（字母、-、?、*、.）；
//    * 写出规范顺序格式；头部/长度/字符错误报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_PHYLIP_H
#define ASL_FORMATS_PHYLIP_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>PHYLIP 序列记录。</summary>
    struct PhylipRecord final
    {
        /// <summary>分类单元名称。</summary>
        String Name;
        /// <summary>序列文本。</summary>
        String Sequence;
    };

    /// <summary>PHYLIP 比对文档。</summary>
    struct PhylipDocument final
    {
        /// <summary>位点总数。</summary>
        Int32 Sites = 0;
        /// <summary>序列记录列表。</summary>
        Collections::List<PhylipRecord> Records;
    };

    /// <summary>PHYLIP 解析与写出。</summary>
    class Phylip final
    {
    public:
        /// <summary>解析 PHYLIP 顺序格式文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, PhylipDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            const Collections::List<String> lines = Lines(text);
            SizeType line = 0;
            while (line < lines.Count() && lines[line].Trim().IsEmpty()) { ++line; }
            if (line >= lines.Count()) { return Fail(error, "empty PHYLIP"); }
            const Collections::List<String> head = Tokens(lines[line++]);
            Int32 taxa = 0;
            Int32 sites = 0;
            if (head.Count() != 2 || !ParseInt(head[0], taxa) || !ParseInt(head[1], sites) ||
                taxa <= 0 || sites <= 0)
            {
                return Fail(error, "invalid header");
            }
            PhylipDocument document;
            document.Sites = sites;
            for (Int32 t = 0; t < taxa; ++t)
            {
                while (line < lines.Count() && lines[line].Trim().IsEmpty()) { ++line; }
                if (line >= lines.Count()) { return Fail(error, "missing sequence"); }
                const SizeType space = FindSpace(lines[line]);
                if (space == InvalidIndex || space == 0)
                {
                    return Fail(error, "missing sequence name");
                }
                PhylipRecord record;
                record.Name = String(StringView(lines[line]).SubView(0, space).Trim());
                record.Sequence = StripSpaces(StringView(lines[line]).SubView(space + 1));
                ++line;
                while (record.Sequence.Length() < static_cast<SizeType>(sites) &&
                       line < lines.Count())
                {
                    record.Sequence.Append(StripSpaces(StringView(lines[line])));
                    ++line;
                }
                if (record.Sequence.Length() != static_cast<SizeType>(sites))
                {
                    return Fail(error, "sequence length mismatch");
                }
                if (!ValidSequence(StringView(record.Sequence)))
                {
                    return Fail(error, "invalid sequence character");
                }
                document.Records.PushBack(std::move(record));
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 PHYLIP 顺序格式文本。</summary>
        /// <param name="document">比对文档。</param>
        /// <returns>PHYLIP 文本；记录非法时返回空串。</returns>
        [[nodiscard]] static String Write(const PhylipDocument& document)
        {
            if (document.Records.Count() == 0 || document.Sites <= 0) { return String(); }
            String output;
            AppendInt(output, static_cast<Int32>(document.Records.Count()));
            output.PushBack(' ');
            AppendInt(output, document.Sites);
            output.PushBack('\n');
            for (const PhylipRecord& record : document.Records)
            {
                if (record.Name.IsEmpty() || record.Name.Contains(StringView(" ")) ||
                    record.Sequence.Length() != static_cast<SizeType>(document.Sites) ||
                    !ValidSequence(StringView(record.Sequence)))
                {
                    return String();
                }
                output.Append(record.Name);
                output.PushBack(' ');
                output.Append(record.Sequence);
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

        [[nodiscard]] static Collections::List<String> Lines(StringView text)
        {
            Collections::List<String> lines;
            SizeType start = 0;
            const SizeType textLength = text.Length();
            while (start < textLength)
            {
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                lines.PushBack(String(text.Data() + start, end - start));
                start = end < text.Length() && text[end] == '\r' && end + 1 < text.Length() &&
                                text[end + 1] == '\n' ? end + 2
                            : (end < text.Length() ? end + 1 : text.Length());
            }
            return lines;
        }

        [[nodiscard]] static Collections::List<String> Tokens(StringView line)
        {
            Collections::List<String> tokens;
            SizeType i = 0;
            const SizeType lineLength = line.Length();
            while (i < lineLength)
            {
                while (i < line.Length() && (line[i] == ' ' || line[i] == '\t')) { ++i; }
                if (i >= line.Length()) { break; }
                const SizeType begin = i;
                while (i < line.Length() && line[i] != ' ' && line[i] != '\t') { ++i; }
                tokens.PushBack(String(StringView(line.Data() + begin, i - begin)));
            }
            return tokens;
        }

        [[nodiscard]] static SizeType FindSpace(StringView line)
        {
            const SizeType lineLength = line.Length();
            for (SizeType i = 0; i < lineLength; ++i)
            {
                if (line[i] == ' ' || line[i] == '\t') { return i; }
            }
            return InvalidIndex;
        }

        [[nodiscard]] static String StripSpaces(StringView text)
        {
            String output;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] != ' ' && text[i] != '\t') { output.PushBack(text[i]); }
            }
            return output;
        }

        [[nodiscard]] static bool ValidSequence(StringView text)
        {
            if (text.IsEmpty()) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                      ch == '-' || ch == '?' || ch == '*' || ch == '.'))
                {
                    return false;
                }
            }
            return true;
        }

        [[nodiscard]] static bool ParseInt(StringView text, Int32& output)
        {
            const StringView trimmed = text.Trim();
            if (trimmed.IsEmpty()) { return false; }
            Int64 value = 0;
            for (SizeType i = 0; i < trimmed.Length(); ++i)
            {
                if (trimmed[i] < '0' || trimmed[i] > '9') { return false; }
                value = value * 10 + (trimmed[i] - '0');
                if (value > 2147483647LL) { return false; }
            }
            output = static_cast<Int32>(value);
            return true;
        }

        static void AppendInt(String& output, Int32 value)
        {
            char buffer[16];
            int n = 0;
            if (value == 0) { buffer[n++] = '0'; }
            while (value > 0)
            {
                buffer[n++] = static_cast<char>('0' + value % 10);
                value /= 10;
            }
            while (n > 0) { output.PushBack(buffer[--n]); }
        }
    };
}  // namespace ASL::Formats
#endif
