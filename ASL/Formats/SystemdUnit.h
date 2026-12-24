// ============================================================================
//  ASL/Formats/SystemdUnit.h
//  systemd unit 配置读写
//
//    * 解析 [Section] 与 key=value，反斜杠续行合并为单个值；
//    * 支持 #/; 注释、引号取值与转义字符；
//    * 同一 section 内的重复键报错，写出规范形式，失败不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_SYSTEMDUNIT_H
#define ASL_FORMATS_SYSTEMDUNIT_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>systemd unit 配置项。</summary>
    struct SystemdUnitField final
    {
        /// <summary>键名。</summary>
        String Key;
        /// <summary>值文本（已合并续行并解析转义）。</summary>
        String Value;
    };

    /// <summary>systemd unit 配置段。</summary>
    struct SystemdUnitSection final
    {
        /// <summary>段名。</summary>
        String Name;
        /// <summary>配置项列表。</summary>
        Collections::List<SystemdUnitField> Fields;
    };

    /// <summary>systemd unit 文档。</summary>
    struct SystemdUnitDocument final
    {
        /// <summary>段列表。</summary>
        Collections::List<SystemdUnitSection> Sections;
    };

    /// <summary>systemd unit 解析与写出。</summary>
    class SystemdUnit final
    {
    public:
        /// <summary>解析 unit 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, SystemdUnitDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            SystemdUnitDocument document;
            SystemdUnitSection* current = nullptr;
            SizeType start = 0;
            String pending;
            SizeType pendingLine = 0;
            while (start <= text.Length())
            {
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                const SizeType lineNumber = LineNumber(text, start);
                StringView line(text.Data() + start, end - start);
                start = end < text.Length() ? AdvanceLine(text, end) : text.Length() + 1;
                const SizeType comment = FindComment(line);
                if (comment != InvalidIndex) { line = StringView(line.Data(), comment); }
                const StringView trimmed = line.TrimEnd();
                const bool continuation = trimmed.Length() > 0 &&
                                          trimmed[trimmed.Length() - 1] == '\\';
                if (continuation)
                {
                    StringView piece = StringView(trimmed.Data(), trimmed.Length() - 1);
                    if (pending.IsEmpty() && pendingLine == 0) { pendingLine = lineNumber; }
                    pending.Append(piece);
                    continue;
                }
                if (!pending.IsEmpty() && trimmed.IsEmpty()) { continue; }
                String merged;
                if (!pending.IsEmpty())
                {
                    pending.Append(trimmed);
                    merged = std::move(pending);
                    line = StringView(merged);
                    pendingLine = 0;
                }
                const StringView content = line.Trim();
                if (content.IsEmpty()) { continue; }
                if (content[0] == '[')
                {
                    if (!content.EndsWith(StringView("]")) || content.Length() < 3)
                    {
                        return Fail(error, lineNumber, "invalid section header");
                    }
                    const StringView name = StringView(content.Data() + 1, content.Length() - 2);
                    SystemdUnitSection section;
                    section.Name = String(name.Trim());
                    if (section.Name.IsEmpty()) { return Fail(error, lineNumber, "empty section"); }
                    document.Sections.PushBack(std::move(section));
                    current = &document.Sections[document.Sections.Count() - 1];
                    continue;
                }
                if (current == nullptr) { return Fail(error, lineNumber, "key outside section"); }
                const SizeType equals = FindUnquoted(content, '=');
                if (equals == InvalidIndex || equals == 0)
                {
                    return Fail(error, lineNumber, "missing key=value");
                }
                const StringView key = StringView(content.Data(), equals).Trim();
                if (key.IsEmpty()) { return Fail(error, lineNumber, "empty key"); }
                for (const SystemdUnitField& field : current->Fields)
                {
                    if (field.Key.Equals(key))
                    {
                        return Fail(error, lineNumber, "duplicate key");
                    }
                }
                StringView value = StringView(content.Data() + equals + 1,
                                              content.Length() - equals - 1).Trim();
                if (value.Length() >= 2 && value[0] == '"' && value[value.Length() - 1] == '"')
                {
                    value = StringView(value.Data() + 1, value.Length() - 2);
                }
                String decoded;
                if (!Unescape(value, decoded))
                {
                    return Fail(error, lineNumber, "invalid escape");
                }
                SystemdUnitField field;
                field.Key = String(key);
                field.Value = std::move(decoded);
                current->Fields.PushBack(std::move(field));
            }
            if (!pending.IsEmpty()) { return Fail(error, pendingLine, "dangling continuation"); }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 unit 文本。</summary>
        /// <param name="document">unit 文档。</param>
        /// <returns>unit 文本；段或键非法时返回空串。</returns>
        [[nodiscard]] static String Write(const SystemdUnitDocument& document)
        {
            String output;
            for (const SystemdUnitSection& section : document.Sections)
            {
                if (section.Name.IsEmpty()) { return String(); }
                output.Append(String("["));
                output.Append(section.Name);
                output.Append(String("]\n"));
                for (const SystemdUnitField& field : section.Fields)
                {
                    if (field.Key.IsEmpty() || field.Key.Contains(StringView("=")))
                    {
                        return String();
                    }
                    output.Append(field.Key);
                    output.Append(String("="));
                    AppendEscaped(output, field.Value);
                    output.Append(String("\n"));
                }
                output.Append(String("\n"));
            }
            return output;
        }

    private:
        static bool Fail(String* error, SizeType line, const char* message)
        {
            if (error == nullptr) { return false; }
            String text("line ");
            AppendUInt(text, static_cast<UInt32>(line));
            text.Append(String(": "));
            text.Append(String(message));
            *error = std::move(text);
            return false;
        }

        [[nodiscard]] static SizeType LineNumber(StringView text, SizeType position)
        {
            SizeType line = 1;
            for (SizeType i = 0; i < position; ++i)
            {
                if (text[i] == '\n') { ++line; }
            }
            return line;
        }

        [[nodiscard]] static SizeType AdvanceLine(StringView text, SizeType end)
        {
            if (text[end] == '\r' && end + 1 < text.Length() && text[end + 1] == '\n')
            {
                return end + 2;
            }
            return end + 1;
        }

        [[nodiscard]] static SizeType FindComment(StringView line)
        {
            bool quoted = false;
            const SizeType lineLength = line.Length();
            for (SizeType i = 0; i < lineLength; ++i)
            {
                if (line[i] == '\\') { ++i; continue; }
                if (line[i] == '"') { quoted = !quoted; continue; }
                if (!quoted && (line[i] == '#' || line[i] == ';')) { return i; }
            }
            return InvalidIndex;
        }

        [[nodiscard]] static SizeType FindUnquoted(StringView line, char needle)
        {
            bool quoted = false;
            const SizeType lineLength = line.Length();
            for (SizeType i = 0; i < lineLength; ++i)
            {
                if (line[i] == '\\') { ++i; continue; }
                if (line[i] == '"') { quoted = !quoted; continue; }
                if (!quoted && line[i] == needle) { return i; }
            }
            return InvalidIndex;
        }

        [[nodiscard]] static bool Unescape(StringView text, String& output)
        {
            String value;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch != '\\')
                {
                    value.PushBack(ch);
                    continue;
                }
                if (++i >= text.Length()) { return false; }
                const char escaped = text[i];
                if (escaped == 'n') { value.PushBack('\n'); }
                else if (escaped == 't') { value.PushBack('\t'); }
                else if (escaped == 'r') { value.PushBack('\r'); }
                else if (escaped == '"') { value.PushBack('"'); }
                else if (escaped == '\\') { value.PushBack('\\'); }
                else { value.PushBack(escaped); }
            }
            output = std::move(value);
            return true;
        }

        static void AppendEscaped(String& output, StringView value)
        {
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                const char ch = value[i];
                if (ch == '\\') { output.Append(String("\\\\")); }
                else if (ch == '\n') { output.Append(String("\\n")); }
                else if (ch == '\t') { output.Append(String("\\t")); }
                else if (ch == '\r') { output.Append(String("\\r")); }
                else { output.PushBack(ch); }
            }
        }

        static void AppendUInt(String& output, UInt32 value)
        {
            char buffer[16];
            int length = 0;
            if (value == 0) { buffer[length++] = '0'; }
            while (value > 0)
            {
                buffer[length++] = static_cast<char>('0' + value % 10u);
                value /= 10u;
            }
            while (length > 0) { output.PushBack(buffer[--length]); }
        }
    };
}  // namespace ASL::Formats
#endif
