// ============================================================================
//  ASL/Formats/Arff.h
//  Weka ARFF（Attribute-Relation File Format）读写
//
//    * 解析 @RELATION / @ATTRIBUTE / @DATA，支持 numeric/real/integer/string/date
//      与 {category,...} 名义属性；
//    * 数据行支持稠密逗号分隔、稀疏 {index value,...} 与 ? 缺失值；
//    * 注释（%）与 CRLF 可忽略，写出为规范稠密形式，失败不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_ARFF_H
#define ASL_FORMATS_ARFF_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>ARFF 数据单元格；缺失值单独标记，不与空字符串混淆。</summary>
    struct ArffCell final
    {
        /// <summary>是否表示 ARFF 的 ? 缺失值。</summary>
        bool Missing = false;
        /// <summary>单元格文本；缺失时为空。</summary>
        String Value;
    };

    /// <summary>ARFF 属性声明。</summary>
    struct ArffAttribute final
    {
        /// <summary>属性名。</summary>
        String Name;
        /// <summary>规范类型名：numeric/real/integer/string/date/nominal。</summary>
        String Type;
        /// <summary>名义属性的合法取值；其他类型为空。</summary>
        Collections::List<String> Categories;
    };

    /// <summary>ARFF 文档。</summary>
    struct ArffDocument final
    {
        /// <summary>关系名。</summary>
        String Relation;
        /// <summary>属性声明列表。</summary>
        Collections::List<ArffAttribute> Attributes;
        /// <summary>数据行；每行单元格数与 Attributes 一致。</summary>
        Collections::List<Collections::List<ArffCell>> Rows;
    };

    /// <summary>ARFF 解析与写出。</summary>
    class Arff final
    {
    public:
        /// <summary>解析 ARFF 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, ArffDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            ArffDocument document;
            bool sawRelation = false;
            bool sawData = false;
            Int32 lineNumber = 0;
            SizeType start = 0;
            while (start <= text.Length())
            {
                ++lineNumber;
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                StringView line(text.Data() + start, end - start);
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
                    start = text.Length() + 1;
                }
                StringView content = line.Trim();
                if (content.IsEmpty() || content[0] == '%') { continue; }
                if (sawData)
                {
                    Collections::List<ArffCell> cells;
                    if (!ParseDataLine(content, cellCountOf(document), cells, lineNumber, error))
                    {
                        return false;
                    }
                    document.Rows.PushBack(std::move(cells));
                    continue;
                }
                const Collections::List<String> tokens = Tokenize(content);
                if (tokens.Count() == 0) { continue; }
                const String directive = LowerAscii(tokens[0]);
                if (directive == String("@relation"))
                {
                    if (tokens.Count() < 2 || sawRelation)
                    {
                        SetError(error, lineNumber, "invalid @RELATION");
                        return false;
                    }
                    document.Relation = Unquote(tokens[1]);
                    sawRelation = true;
                    continue;
                }
                if (directive == String("@attribute"))
                {
                    if (!sawRelation || tokens.Count() < 3)
                    {
                        SetError(error, lineNumber, "invalid @ATTRIBUTE");
                        return false;
                    }
                    ArffAttribute attribute;
                    attribute.Name = Unquote(tokens[1]);
                    if (!ParseAttributeSpec(StringView(tokens[2]), attribute, lineNumber, error))
                    {
                        return false;
                    }
                    document.Attributes.PushBack(std::move(attribute));
                    continue;
                }
                if (directive == String("@data"))
                {
                    if (!sawRelation || document.Attributes.Count() == 0)
                    {
                        SetError(error, lineNumber, "@DATA without attributes");
                        return false;
                    }
                    sawData = true;
                    continue;
                }
                SetError(error, lineNumber, "unknown directive");
                return false;
            }
            if (!sawRelation || !sawData)
            {
                SetError(error, 0, "missing @RELATION or @DATA");
                return false;
            }
            for (SizeType row = 0; row < document.Rows.Count(); ++row)
            {
                if (!ValidateRow(document, document.Rows[row], error)) { return false; }
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出规范 ARFF 文本（稠密数据行）。</summary>
        /// <param name="document">ARFF 文档。</param>
        /// <returns>ARFF 文本；文档非法时返回空串。</returns>
        [[nodiscard]] static String Write(const ArffDocument& document)
        {
            if (document.Relation.IsEmpty() || document.Attributes.Count() == 0) { return String(); }
            for (const ArffAttribute& attribute : document.Attributes)
            {
                if (attribute.Name.IsEmpty() || attribute.Type.IsEmpty()) { return String(); }
            }
            String output;
            output.Append(String("@RELATION "));
            output.Append(Quote(document.Relation));
            output.Append(String("\n"));
            for (const ArffAttribute& attribute : document.Attributes)
            {
                output.Append(String("@ATTRIBUTE "));
                output.Append(Quote(attribute.Name));
                output.Append(String(" "));
                if (attribute.Type == String("nominal"))
                {
                    output.Append(String("{"));
                    for (SizeType i = 0; i < attribute.Categories.Count(); ++i)
                    {
                        if (i != 0) { output.Append(String(",")); }
                        output.Append(Quote(attribute.Categories[i]));
                    }
                    output.Append(String("}"));
                }
                else
                {
                    output.Append(attribute.Type);
                }
                output.Append(String("\n"));
            }
            output.Append(String("@DATA\n"));
            for (const auto& row : document.Rows)
            {
                if (row.Count() != document.Attributes.Count()) { return String(); }
                for (SizeType i = 0; i < row.Count(); ++i)
                {
                    if (i != 0) { output.Append(String(",")); }
                    if (row[i].Missing)
                    {
                        output.Append(String("?"));
                        continue;
                    }
                    if (!ValidateCell(document.Attributes[i], row[i])) { return String(); }
                    output.Append(Quote(row[i].Value));
                }
                output.Append(String("\n"));
            }
            return output;
        }

    private:
        static bool Fail(String* error, Int32 line, const char* message)
        {
            SetError(error, line, message);
            return false;
        }

        static SizeType cellCountOf(const ArffDocument& document)
        {
            return document.Attributes.Count();
        }

        [[nodiscard]] static bool ParseAttributeSpec(StringView spec, ArffAttribute& attribute,
                                                      Int32 line, String* error)
        {
            StringView type = spec.Trim();
            if (type.Length() >= 2 && type[0] == '{' && type[type.Length() - 1] == '}')
            {
                const StringView inside(type.Data() + 1, type.Length() - 2);
                const Collections::List<String> parts = SplitTopLevel(inside, ',');
                attribute.Type = String("nominal");
                for (const String& part : parts)
                {
                    const String value = Unquote(StringView(part).Trim());
                    if (value.IsEmpty())
                    {
                        SetError(error, line, "empty nominal category");
                        return false;
                    }
                    attribute.Categories.PushBack(value);
                }
                if (attribute.Categories.Count() == 0)
                {
                    SetError(error, line, "empty nominal attribute");
                    return false;
                }
                return true;
            }
            String lowered = LowerAscii(type);
            if (lowered == String("numeric") || lowered == String("real") ||
                lowered == String("integer") || lowered == String("string") ||
                lowered == String("date"))
            {
                attribute.Type = lowered;
                return true;
            }
            SetError(error, line, "unsupported attribute type");
            return false;
        }

        [[nodiscard]] static bool ParseDataLine(StringView line, SizeType expected,
                                                Collections::List<ArffCell>& cells,
                                                Int32 lineNumber, String* error)
        {
            const StringView trimmed = line.Trim();
            if (trimmed.Length() >= 2 && trimmed[0] == '{' && trimmed[trimmed.Length() - 1] == '}')
            {
                cells.Reserve(expected);
                for (SizeType i = 0; i < expected; ++i)
                {
                    ArffCell empty;
                    empty.Missing = true;
                    cells.PushBack(std::move(empty));
                }
                const StringView inside(trimmed.Data() + 1, trimmed.Length() - 2);
                const Collections::List<String> pairs = SplitTopLevel(inside, ',');
                Collections::List<bool> seen;
                for (SizeType i = 0; i < expected; ++i) { seen.PushBack(false); }
                for (const String& pairText : pairs)
                {
                    const StringView pair(pairText);
                    SizeType split = InvalidIndex;
                    bool quoted = false;
                    char quote = '\0';
                    SizeType depth = 0;
                    for (SizeType i = 0; i < pair.Length(); ++i)
                    {
                        const char ch = pair[i];
                        if (quoted)
                        {
                            if (ch == '\\') { ++i; continue; }
                            if (ch == quote) { quoted = false; }
                            continue;
                        }
                        if (ch == '\'' || ch == '"') { quoted = true; quote = ch; continue; }
                        if (ch == '{' || ch == '[') { ++depth; continue; }
                        if (ch == '}' || ch == ']') { if (depth > 0) { --depth; } continue; }
                        if (depth == 0 && (ch == ' ' || ch == '\t')) { split = i; break; }
                    }
                    if (split == InvalidIndex)
                    {
                        SetError(error, lineNumber, "invalid sparse pair");
                        return false;
                    }
                    Int32 index = 0;
                    if (!ParseInt(StringView(pair.Data(), split), index) || index < 0 ||
                        static_cast<SizeType>(index) >= expected)
                    {
                        SetError(error, lineNumber, "sparse index out of range");
                        return false;
                    }
                    if (seen[static_cast<SizeType>(index)])
                    {
                        SetError(error, lineNumber, "duplicate sparse index");
                        return false;
                    }
                    seen[static_cast<SizeType>(index)] = true;
                    if (!MakeCell(StringView(pair.Data() + split, pair.Length() - split).Trim(),
                                  cells[static_cast<SizeType>(index)]))
                    {
                        SetError(error, lineNumber, "invalid sparse value");
                        return false;
                    }
                }
                return true;
            }
            const Collections::List<String> values = SplitTopLevel(line, ',');
            if (values.Count() != expected)
            {
                SetError(error, lineNumber, "row/attribute count mismatch");
                return false;
            }
            for (const String& value : values)
            {
                ArffCell cell;
                if (!MakeCell(StringView(value).Trim(), cell))
                {
                    SetError(error, lineNumber, "invalid cell");
                    return false;
                }
                cells.PushBack(std::move(cell));
            }
            return true;
        }

        [[nodiscard]] static bool MakeCell(StringView text, ArffCell& cell)
        {
            if (text.IsEmpty()) { return false; }
            if (text == StringView("?"))
            {
                cell.Missing = true;
                cell.Value = String();
                return true;
            }
            cell.Missing = false;
            cell.Value = Unquote(text);
            return !cell.Value.IsEmpty();
        }

        [[nodiscard]] static bool ValidateCell(const ArffAttribute& attribute, const ArffCell& cell)
        {
            if (cell.Missing) { return true; }
            if (attribute.Type == String("numeric") || attribute.Type == String("real") ||
                attribute.Type == String("integer"))
            {
                return IsNumber(cell.Value);
            }
            if (attribute.Type == String("nominal"))
            {
                for (const String& value : attribute.Categories)
                {
                    if (value == cell.Value) { return true; }
                }
                return false;
            }
            return true;
        }

        [[nodiscard]] static bool ValidateRow(const ArffDocument& document,
                                              const Collections::List<ArffCell>& row,
                                              String* error)
        {
            if (row.Count() != document.Attributes.Count())
            {
                SetError(error, 0, "row/attribute count mismatch");
                return false;
            }
            for (SizeType i = 0; i < row.Count(); ++i)
            {
                if (!ValidateCell(document.Attributes[i], row[i]))
                {
                    SetError(error, 0, "cell does not match attribute type");
                    return false;
                }
            }
            return true;
        }

        [[nodiscard]] static bool IsNumber(StringView text)
        {
            if (text.IsEmpty()) { return false; }
            SizeType i = 0;
            if (text[i] == '+' || text[i] == '-') { ++i; }
            bool digit = false;
            while (i < text.Length() && text[i] >= '0' && text[i] <= '9') { ++i; digit = true; }
            if (i < text.Length() && text[i] == '.')
            {
                ++i;
                while (i < text.Length() && text[i] >= '0' && text[i] <= '9') { ++i; digit = true; }
            }
            if (!digit) { return false; }
            if (i < text.Length() && (text[i] == 'e' || text[i] == 'E'))
            {
                ++i;
                if (i < text.Length() && (text[i] == '+' || text[i] == '-')) { ++i; }
                bool exponentDigit = false;
                while (i < text.Length() && text[i] >= '0' && text[i] <= '9')
                {
                    ++i;
                    exponentDigit = true;
                }
                if (!exponentDigit) { return false; }
            }
            return i == text.Length();
        }

        [[nodiscard]] static Collections::List<String> SplitTopLevel(StringView text, char separator)
        {
            Collections::List<String> parts;
            SizeType start = 0;
            SizeType depth = 0;
            bool quoted = false;
            char quote = '\0';
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (quoted)
                {
                    if (ch == '\\') { ++i; continue; }
                    if (ch == quote) { quoted = false; }
                    continue;
                }
                if (ch == '\'' || ch == '"') { quoted = true; quote = ch; continue; }
                if (ch == '{' || ch == '[') { ++depth; continue; }
                if (ch == '}' || ch == ']') { if (depth > 0) { --depth; } continue; }
                if (ch == separator && depth == 0)
                {
                    parts.PushBack(String(text.Data() + start, i - start));
                    start = i + 1;
                }
            }
            if (start <= text.Length())
            {
                parts.PushBack(String(text.Data() + start, text.Length() - start));
            }
            return parts;
        }

        [[nodiscard]] static Collections::List<String> Tokenize(StringView text)
        {
            Collections::List<String> tokens;
            SizeType start = InvalidIndex;
            SizeType depth = 0;
            bool quoted = false;
            char quote = '\0';
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (quoted)
                {
                    if (ch == '\\') { ++i; continue; }
                    if (ch == quote) { quoted = false; }
                    continue;
                }
                if (ch == '\'' || ch == '"')
                {
                    if (start == InvalidIndex) { start = i; }
                    quoted = true;
                    quote = ch;
                    continue;
                }
                if (ch == '{' || ch == '[')
                {
                    if (start == InvalidIndex) { start = i; }
                    ++depth;
                    continue;
                }
                if (ch == '}' || ch == ']')
                {
                    if (start == InvalidIndex) { start = i; }
                    if (depth > 0) { --depth; }
                    continue;
                }
                if (depth == 0 && (ch == ' ' || ch == '\t'))
                {
                    if (start != InvalidIndex)
                    {
                        tokens.PushBack(String(text.Data() + start, i - start));
                        start = InvalidIndex;
                    }
                    continue;
                }
                if (start == InvalidIndex) { start = i; }
            }
            if (start != InvalidIndex)
            {
                tokens.PushBack(String(text.Data() + start, text.Length() - start));
            }
            return tokens;
        }

        [[nodiscard]] static String Unquote(StringView text)
        {
            if (text.Length() < 2) { return String(text); }
            const char first = text[0];
            const char last = text[text.Length() - 1];
            if (!((first == '\'' && last == '\'') || (first == '"' && last == '"')))
            {
                return String(text);
            }
            String output;
            for (SizeType i = 1; i + 1 < text.Length(); ++i)
            {
                const char ch = text[i];
                if (ch == '\\' && i + 2 < text.Length())
                {
                    const char escaped = text[++i];
                    output.PushBack(escaped == 'n' ? '\n' : (escaped == 't' ? '\t' : escaped));
                }
                else
                {
                    output.PushBack(ch);
                }
            }
            return output;
        }

        [[nodiscard]] static String Quote(StringView text)
        {
            bool needsQuote = text.IsEmpty();
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == ',' || ch == ' ' || ch == '\t' || ch == '{' || ch == '}' ||
                    ch == '\'' || ch == '"' || ch == '\\' || ch == '%' || ch == '\n')
                {
                    needsQuote = true;
                    break;
                }
            }
            if (!needsQuote) { return String(text); }
            String output;
            output.PushBack('"');
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char ch = text[i];
                if (ch == '"' || ch == '\\') { output.PushBack('\\'); }
                output.PushBack(ch);
            }
            output.PushBack('"');
            return output;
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

        [[nodiscard]] static bool ParseInt(StringView text, Int32& output)
        {
            if (text.IsEmpty()) { return false; }
            SizeType i = 0;
            bool negative = false;
            if (text[i] == '-') { negative = true; ++i; }
            else if (text[i] == '+') { ++i; }
            if (i >= text.Length()) { return false; }
            Int64 value = 0;
            for (; i < text.Length(); ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return false; }
                value = value * 10 + (text[i] - '0');
                if (value > 2147483647LL) { return false; }
            }
            output = static_cast<Int32>(negative ? -value : value);
            return true;
        }

        static void AppendInt(String& output, Int32 value)
        {
            char buffer[16];
            int length = 0;
            const bool negative = value < 0;
            unsigned int number = negative ? static_cast<unsigned int>(-(value + 1)) + 1u
                                           : static_cast<unsigned int>(value);
            if (number == 0) { buffer[length++] = '0'; }
            while (number > 0)
            {
                buffer[length++] = static_cast<char>('0' + number % 10);
                number /= 10;
            }
            if (negative) { output.PushBack('-'); }
            while (length > 0) { output.PushBack(buffer[--length]); }
        }

        static void SetError(String* error, Int32 line, const char* message)
        {
            if (error == nullptr) { return; }
            if (line > 0)
            {
                String text("line ");
                AppendInt(text, line);
                text.Append(String(": "));
                text.Append(String(message));
                *error = std::move(text);
            }
            else
            {
                *error = String(message);
            }
        }
    };
}  // namespace ASL::Formats
#endif
