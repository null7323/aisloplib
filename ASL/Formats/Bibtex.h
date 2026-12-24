// ============================================================================
//  ASL/Formats/Bibtex.h
//  BibTeX 文献库读写
//
//    * 解析 @entry{key, field = value, ...} 与 @string{name = value}；
//    * 支持花括号（含嵌套）、双引号与裸数字字段；
//    * 忽略 @comment 与百分号行注释，写出规范形式，失败不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_BIBTEX_H
#define ASL_FORMATS_BIBTEX_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>BibTeX 字段。</summary>
    struct BibtexField final
    {
        /// <summary>字段名（小写）。</summary>
        String Name;
        /// <summary>字段值；宏引用已在解析时展开。</summary>
        String Value;
    };

    /// <summary>BibTeX 文献条目。</summary>
    struct BibtexEntry final
    {
        /// <summary>条目类型（小写，如 article）。</summary>
        String Type;
        /// <summary>引用键。</summary>
        String Key;
        /// <summary>字段列表。</summary>
        Collections::List<BibtexField> Fields;
    };

    /// <summary>BibTeX 文档。</summary>
    struct BibtexDocument final
    {
        /// <summary>文献条目列表。</summary>
        Collections::List<BibtexEntry> Entries;
        /// <summary>@string 宏定义（名称小写）。</summary>
        Collections::List<BibtexField> Strings;
    };

    /// <summary>BibTeX 解析与写出。</summary>
    class Bibtex final
    {
    public:
        /// <summary>解析 BibTeX 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, BibtexDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            BibtexDocument document;
            SizeType index = 0;
            while (true)
            {
                SkipSpaceAndComments(text, index);
                if (index >= text.Length()) { break; }
                if (text[index] != '@') { return Fail(error, "expected @"); }
                ++index;
                const StringView type = ReadWord(text, index);
                if (type.IsEmpty()) { return Fail(error, "missing entry type"); }
                SkipSpace(text, index);
                if (index >= text.Length()) { return Fail(error, "missing opening brace"); }
                const char open = text[index++];
                if (open != '{' && open != '(') { return Fail(error, "missing opening brace"); }
                const char close = open == '{' ? '}' : ')';
                const SizeType bodyStart = index;
                if (!FindMatching(text, index, open, close))
                {
                    return Fail(error, "unclosed entry");
                }
                const StringView body(text.Data() + bodyStart, index - bodyStart - 1);
                ++index;
                const String lowered = LowerAscii(type);
                if (lowered == String("comment")) { continue; }
                if (lowered == String("string"))
                {
                    BibtexField macro;
                    if (!ParseSingleField(body, macro, document.Strings, error))
                    {
                        return false;
                    }
                    document.Strings.PushBack(std::move(macro));
                    continue;
                }
                SizeType cursor = 0;
                const StringView key = ReadUntilComma(body, cursor);
                if (key.IsEmpty()) { return Fail(error, "empty citation key"); }
                BibtexEntry entry;
                entry.Type = lowered;
                entry.Key = String(key.Trim());
                while (cursor < body.Length())
                {
                    while (cursor < body.Length() && body[cursor] == ',') { ++cursor; }
                    SkipSpace(body, cursor);
                    if (cursor >= body.Length()) { break; }
                    BibtexField field;
                    if (!ParseField(body, cursor, field, document.Strings, error)) { return false; }
                    entry.Fields.PushBack(std::move(field));
                }
                document.Entries.PushBack(std::move(entry));
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 BibTeX 文本。</summary>
        /// <param name="document">BibTeX 文档。</param>
        /// <returns>BibTeX 文本；条目非法时返回空串。</returns>
        [[nodiscard]] static String Write(const BibtexDocument& document)
        {
            String output;
            for (const BibtexField& macro : document.Strings)
            {
                if (macro.Name.IsEmpty() || macro.Value.IsEmpty()) { return String(); }
                output.Append(String("@string{"));
                output.Append(macro.Name);
                output.Append(String(" = {"));
                output.Append(macro.Value);
                output.Append(String("}}\n"));
            }
            for (const BibtexEntry& entry : document.Entries)
            {
                if (entry.Type.IsEmpty() || entry.Key.IsEmpty()) { return String(); }
                output.Append(String("@"));
                output.Append(entry.Type);
                output.Append(String("{"));
                output.Append(entry.Key);
                for (const BibtexField& field : entry.Fields)
                {
                    if (field.Name.IsEmpty() || field.Value.IsEmpty()) { return String(); }
                    output.Append(String(",\n  "));
                    output.Append(field.Name);
                    output.Append(String(" = {"));
                    output.Append(field.Value);
                    output.Append(String("}"));
                }
                output.Append(String("\n}\n"));
            }
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        static void SkipSpace(StringView text, SizeType& index)
        {
            while (index < text.Length() && (text[index] == ' ' || text[index] == '\t' ||
                                             text[index] == '\r' || text[index] == '\n'))
            {
                ++index;
            }
        }

        static void SkipSpaceAndComments(StringView text, SizeType& index)
        {
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                SkipSpace(text, index);
                if (index < text.Length() && text[index] == '%')
                {
                    while (index < text.Length() && text[index] != '\n') { ++index; }
                    continue;
                }
                break;
            }
        }

        [[nodiscard]] static StringView ReadWord(StringView text, SizeType& index)
        {
            const SizeType start = index;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const char ch = text[index];
                if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                    (ch >= '0' && ch <= '9') || ch == '_')
                {
                    ++index;
                }
                else
                {
                    break;
                }
            }
            return StringView(text.Data() + start, index - start);
        }

        [[nodiscard]] static bool FindMatching(StringView text, SizeType& index,
                                               char open, char close)
        {
            int depth = 1;
            int braceDepth = 0;
            bool quoted = false;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const char ch = text[index++];
                if (open == '(')
                {
                    if (ch == '"') { quoted = !quoted; continue; }
                    if (quoted) { continue; }
                    if (ch == '{') { ++braceDepth; continue; }
                    if (ch == '}') { if (braceDepth > 0) { --braceDepth; } continue; }
                    if (braceDepth > 0) { continue; }
                }
                if (ch == open) { ++depth; }
                else if (ch == close)
                {
                    --depth;
                    if (depth == 0) { return true; }
                }
            }
            return false;
        }

        [[nodiscard]] static StringView ReadUntilComma(StringView text, SizeType& index)
        {
            const SizeType start = index;
            int depth = 0;
            bool quoted = false;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const char ch = text[index];
                if (ch == '"') { quoted = !quoted; }
                if (!quoted && ch == '{') { ++depth; }
                if (!quoted && ch == '}') { if (depth > 0) { --depth; } }
                if (!quoted && depth == 0 && ch == ',') { break; }
                ++index;
            }
            return StringView(text.Data() + start, index - start);
        }

        [[nodiscard]] static bool ParseSingleField(StringView body, BibtexField& field,
                                                   const Collections::List<BibtexField>& strings,
                                                   String* error)
        {
            SizeType cursor = 0;
            if (!ParseField(body, cursor, field, strings, error)) { return false; }
            SkipSpace(body, cursor);
            if (cursor != body.Length()) { return Fail(error, "invalid @string body"); }
            return true;
        }

        [[nodiscard]] static bool ParseField(StringView body, SizeType& cursor,
                                             BibtexField& field,
                                             const Collections::List<BibtexField>& strings,
                                             String* error)
        {
            SkipSpace(body, cursor);
            const StringView name = ReadWord(body, cursor);
            if (name.IsEmpty()) { return Fail(error, "missing field name"); }
            SkipSpace(body, cursor);
            if (cursor >= body.Length() || body[cursor] != '=')
            {
                return Fail(error, "missing =");
            }
            ++cursor;
            SkipSpace(body, cursor);
            if (cursor >= body.Length()) { return Fail(error, "missing field value"); }
            field.Name = LowerAscii(name);
            const char ch = body[cursor];
            if (ch == '{' || ch == '"')
            {
                const char close = ch == '{' ? '}' : '"';
                ++cursor;
                const SizeType start = cursor;
                int depth = 1;
                while (cursor < body.Length())
                {
                    const char current = body[cursor];
                    if (ch == '{' && current == '{') { ++depth; }
                    else if (current == close)
                    {
                        --depth;
                        if (depth == 0) { break; }
                    }
                    ++cursor;
                }
                if (cursor >= body.Length()) { return Fail(error, "unclosed field value"); }
                field.Value = String(StringView(body.Data() + start, cursor - start));
                ++cursor;
            }
            else
            {
                const StringView word = ReadWord(body, cursor);
                if (word.IsEmpty()) { return Fail(error, "invalid field value"); }
                field.Value = ExpandMacro(word, strings);
            }
            SkipSpace(body, cursor);
            if (cursor < body.Length() && body[cursor] != ',')
            {
                return Fail(error, "missing comma");
            }
            return true;
        }

        [[nodiscard]] static String ExpandMacro(StringView word,
                                                const Collections::List<BibtexField>& strings)
        {
            for (const BibtexField& macro : strings)
            {
                if (macro.Name.Equals(LowerAscii(word))) { return macro.Value; }
            }
            return String(word);
        }

        [[nodiscard]] static String LowerAscii(StringView text)
        {
            String output;
            output.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                char ch = text[i];
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch - 'A' + 'a'); }
                output.PushBack(ch);
            }
            return output;
        }
    };
}  // namespace ASL::Formats
#endif
