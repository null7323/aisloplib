// ============================================================================
//  ASL/Formats/Ntriples.h
//  RDF N-Triples 1.1 读写（每行一条 <主语> <谓语> <宾语> .）。
//
//    * 支持 IRI（<...>）、空白节点（_:label）与字面量（含 @lang、^^<datatype>）；
//    * 字面量支持 \" \\ \n \r \t \uXXXX \UXXXXXXXX 转义，IRI 支持 \u/\U；
//    * `#` 注释与空行忽略；任意一行非法则整体失败且不修改输出；
//    * 写出为规范形式：字面量重新转义、语言标记与数据类型原样附加。
// ============================================================================
#ifndef ASL_FORMATS_NTRIPLES_H
#define ASL_FORMATS_NTRIPLES_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>RDF 主宾语的种类。</summary>
    enum class NTripleTerm : UInt8
    {
        /// <summary>IRI（尖括号）。</summary>
        Iri = 0,
        /// <summary>空白节点。</summary>
        Blank = 1,
        /// <summary>字面量。</summary>
        Literal = 2
    };

    /// <summary>一个 RDF 术语。</summary>
    struct NTripleNode
    {
        /// <summary>种类。</summary>
        NTripleTerm Kind = NTripleTerm::Iri;
        /// <summary>IRI 内容（不含尖括号）或空白节点标签。</summary>
        String Value;
        /// <summary>语言标记（字面量，可空）。</summary>
        String Language;
        /// <summary>数据类型 IRI（字面量，可空）。</summary>
        String Datatype;

        /// <summary>是否字面量。</summary>
        /// <returns>字面量返回 true。</returns>
        [[nodiscard]] bool IsLiteral() const noexcept { return Kind == NTripleTerm::Literal; }
    };

    /// <summary>一条三元组。</summary>
    struct NTriple
    {
        /// <summary>主语（IRI 或空白节点）。</summary>
        NTripleNode Subject;
        /// <summary>谓语（IRI）。</summary>
        NTripleNode Predicate;
        /// <summary>宾语（IRI/空白节点/字面量）。</summary>
        NTripleNode Object;
    };

    /// <summary>N-Triples 编解码器。</summary>
    class NTriples final
    {
    public:
        /// <summary>解析 N-Triples 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="triples">输出三元组；失败时保持不变。</param>
        /// <param name="error">可选错误说明（含行号）。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, Collections::List<NTriple>& triples,
                          String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Collections::List<NTriple> parsed;
            SizeType position = 0;
            Int32 lineNumber = 0;
            while (position <= text.Length())
            {
                SizeType end = position;
                while (end < text.Length() && text.Data()[end] != '\n') { ++end; }
                StringView line = text.SubString(position, end - position);
                if (!line.IsEmpty() && line.Data()[line.Length() - 1] == '\r')
                {
                    line = StringView(line.Data(), line.Length() - 1);
                }
                ++lineNumber;
                if (!ParseLine(line, parsed, lineNumber, error)) { return false; }
                if (end >= text.Length()) { break; }
                position = end + 1;
            }
            triples = std::move(parsed);
            return true;
        }

        /// <summary>生成 N-Triples 文本（每行一条，末尾换行）。</summary>
        /// <param name="triples">三元组。</param>
        /// <returns>文本。</returns>
        static String Write(const Collections::List<NTriple>& triples)
        {
            String text;
            for (SizeType index = 0; index < triples.Count(); ++index)
            {
                const NTriple& triple = triples[index];
                AppendNode(text, triple.Subject);
                text.PushBack(' ');
                AppendNode(text, triple.Predicate);
                text.PushBack(' ');
                AppendNode(text, triple.Object);
                text.Append(" .\n");
            }
            return text;
        }

        /// <summary>转义字面量文本。</summary>
        /// <param name="value">原文。</param>
        /// <returns>转义文本。</returns>
        static String Escape(StringView value)
        {
            String result;
            const SizeType valueLength = value.Length();
            for (SizeType index = 0; index < valueLength; ++index)
            {
                const char c = value.Data()[index];
                switch (c)
                {
                    case '\\': result.Append("\\\\"); break;
                    case '"': result.Append("\\\""); break;
                    case '\n': result.Append("\\n"); break;
                    case '\r': result.Append("\\r"); break;
                    case '\t': result.Append("\\t"); break;
                    default: result.PushBack(c); break;
                }
            }
            return result;
        }

    private:
        /// <summary>跳过一个词法单元前的空白与注释。</summary>
        /// <param name="line">整行。</param>
        /// <param name="position">当前位置。</param>
        static void SkipSpace(StringView line, SizeType& position)
        {
            const SizeType lineLength = line.Length();
            while (position < lineLength)
            {
                const char c = line.Data()[position];
                if (c == ' ' || c == '\t')
                {
                    ++position;
                    continue;
                }
                if (c == '#')
                {
                    position = line.Length();
                    return;
                }
                break;
            }
        }

        /// <summary>解析一行。</summary>
        /// <param name="line">整行。</param>
        /// <param name="triples">输出。</param>
        /// <param name="lineNumber">行号。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseLine(StringView line, Collections::List<NTriple>& triples,
                              Int32 lineNumber, String* error)
        {
            SizeType position = 0;
            SkipSpace(line, position);
            if (position >= line.Length()) { return true; }   // 空行或纯注释
            NTriple triple;
            if (!ParseNode(line, position, triple.Subject, false, lineNumber, error))
            {
                return false;
            }
            SkipSpace(line, position);
            if (!ParseNode(line, position, triple.Predicate, false, lineNumber, error))
            {
                return false;
            }
            if (triple.Predicate.Kind != NTripleTerm::Iri)
            {
                SetLineError(error, lineNumber, "谓语必须是 IRI");
                return false;
            }
            SkipSpace(line, position);
            if (!ParseNode(line, position, triple.Object, true, lineNumber, error))
            {
                return false;
            }
            SkipSpace(line, position);
            if (position >= line.Length() || line.Data()[position] != '.')
            {
                SetLineError(error, lineNumber, "缺少结尾的 '.'");
                return false;
            }
            ++position;
            SkipSpace(line, position);
            if (position != line.Length())
            {
                SetLineError(error, lineNumber, "行尾存在多余内容");
                return false;
            }
            triples.PushBack(std::move(triple));
            return true;
        }

        /// <summary>解析一个术语。</summary>
        /// <param name="line">整行。</param>
        /// <param name="position">当前位置。</param>
        /// <param name="node">输出术语。</param>
        /// <param name="allowLiteral">是否允许字面量。</param>
        /// <param name="lineNumber">行号。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseNode(StringView line, SizeType& position, NTripleNode& node,
                              bool allowLiteral, Int32 lineNumber, String* error)
        {
            if (position >= line.Length())
            {
                SetLineError(error, lineNumber, "缺少术语");
                return false;
            }
            const char c = line.Data()[position];
            if (c == '<')
            {
                ++position;
                String value;
                while (true)
                {
                    if (position >= line.Length())
                    {
                        SetLineError(error, lineNumber, "IRI 未闭合");
                        return false;
                    }
                    const char current = line.Data()[position++];
                    if (current == '>') { break; }
                    if (current == '\\')
                    {
                        String decoded;
                        if (!ReadUnicodeEscape(line, position, decoded, lineNumber, error))
                        {
                            return false;
                        }
                        value.Append(decoded);
                        continue;
                    }
                    value.PushBack(current);
                }
                node.Kind = NTripleTerm::Iri;
                node.Value = std::move(value);
                return true;
            }
            if (c == '_' && position + 1 < line.Length() && line.Data()[position + 1] == ':')
            {
                position += 2;
                const SizeType start = position;
                const SizeType lineLength = line.Length();
                while (position < lineLength)
                {
                    const char current = line.Data()[position];
                    const bool valid = (current >= 'A' && current <= 'Z') ||
                                       (current >= 'a' && current <= 'z') ||
                                       (current >= '0' && current <= '9') ||
                                       current == '_' || current == '-' || current == '.';
                    if (!valid) { break; }
                    ++position;
                }
                if (position == start)
                {
                    SetLineError(error, lineNumber, "空白节点标签为空");
                    return false;
                }
                node.Kind = NTripleTerm::Blank;
                node.Value = String(line.Data() + start, position - start);
                return true;
            }
            if (c == '"')
            {
                if (!allowLiteral)
                {
                    SetLineError(error, lineNumber, "该位置不允许字面量");
                    return false;
                }
                ++position;
                String value;
                while (true)
                {
                    if (position >= line.Length())
                    {
                        SetLineError(error, lineNumber, "字面量未闭合");
                        return false;
                    }
                    const char current = line.Data()[position++];
                    if (current == '"') { break; }
                    if (current == '\\')
                    {
                        if (position >= line.Length())
                        {
                            SetLineError(error, lineNumber, "转义不完整");
                            return false;
                        }
                        const char escaped = line.Data()[position++];
                        switch (escaped)
                        {
                            case '"': value.PushBack('"'); break;
                            case '\\': value.PushBack('\\'); break;
                            case 'n': value.PushBack('\n'); break;
                            case 'r': value.PushBack('\r'); break;
                            case 't': value.PushBack('\t'); break;
                            case 'u':
                            case 'U':
                            {
                                // 回退到转义序列起点重新解析
                                --position;
                                String decoded;
                                if (!ReadUnicodeEscape(line, position, decoded, lineNumber,
                                                       error))
                                {
                                    return false;
                                }
                                value.Append(decoded);
                                break;
                            }
                            default:
                                SetLineError(error, lineNumber, "未知转义字符");
                                return false;
                        }
                        continue;
                    }
                    value.PushBack(current);
                }
                node.Kind = NTripleTerm::Literal;
                node.Value = std::move(value);
                // 语言标记或数据类型
                if (position < line.Length() && line.Data()[position] == '@')
                {
                    ++position;
                    const SizeType start = position;
                    const SizeType lineLength = line.Length();
                    while (position < lineLength)
                    {
                        const char current = line.Data()[position];
                        const bool valid = (current >= 'A' && current <= 'Z') ||
                                           (current >= 'a' && current <= 'z') ||
                                           (current >= '0' && current <= '9') ||
                                           current == '-';
                        if (!valid) { break; }
                        ++position;
                    }
                    node.Language = String(line.Data() + start, position - start);
                    if (node.Language.IsEmpty())
                    {
                        SetLineError(error, lineNumber, "语言标记为空");
                        return false;
                    }
                    return true;
                }
                if (position + 1 < line.Length() && line.Data()[position] == '^' &&
                    line.Data()[position + 1] == '^')
                {
                    position += 2;
                    if (position >= line.Length() || line.Data()[position] != '<')
                    {
                        SetLineError(error, lineNumber, "数据类型缺少 IRI");
                        return false;
                    }
                    NTripleNode datatype;
                    if (!ParseNode(line, position, datatype, false, lineNumber, error))
                    {
                        return false;
                    }
                    node.Datatype = datatype.Value;
                }
                return true;
            }
            SetLineError(error, lineNumber, "无法识别的术语");
            return false;
        }

        /// <summary>解析 \uXXXX 或 \UXXXXXXXX（position 指向 'u'/'U'）。</summary>
        /// <param name="line">整行。</param>
        /// <param name="position">当前位置。</param>
        /// <param name="output">输出 UTF-8 文本。</param>
        /// <param name="lineNumber">行号。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool ReadUnicodeEscape(StringView line, SizeType& position, String& output,
                                      Int32 lineNumber, String* error)
        {
            if (position >= line.Length())
            {
                SetLineError(error, lineNumber, "转义不完整");
                return false;
            }
            const char kind = line.Data()[position++];
            const SizeType digits = kind == 'u' ? 4u : 8u;
            if (kind != 'u' && kind != 'U')
            {
                SetLineError(error, lineNumber, "未知转义字符");
                return false;
            }
            if (position + digits > line.Length())
            {
                SetLineError(error, lineNumber, "转义不完整");
                return false;
            }
            UInt32 code = 0;
            for (SizeType index = 0; index < digits; ++index)
            {
                const char c = line.Data()[position + index];
                UInt32 value = 0;
                if (c >= '0' && c <= '9') { value = static_cast<UInt32>(c - '0'); }
                else if (c >= 'a' && c <= 'f') { value = static_cast<UInt32>(c - 'a' + 10); }
                else if (c >= 'A' && c <= 'F') { value = static_cast<UInt32>(c - 'A' + 10); }
                else
                {
                    SetLineError(error, lineNumber, "转义数字非法");
                    return false;
                }
                code = (code << 4) | value;
            }
            position += digits;
            if (code > 0x10FFFFu || (code >= 0xD800u && code <= 0xDFFFu))
            {
                SetLineError(error, lineNumber, "码点非法");
                return false;
            }
            AppendUtf8(output, code);
            return true;
        }

        /// <summary>把码点按 UTF-8 追加到文本。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="code">码点。</param>
        static void AppendUtf8(String& text, UInt32 code)
        {
            if (code <= 0x7Fu)
            {
                text.PushBack(static_cast<char>(code));
            }
            else if (code <= 0x7FFu)
            {
                text.PushBack(static_cast<char>(0xC0u | (code >> 6)));
                text.PushBack(static_cast<char>(0x80u | (code & 0x3Fu)));
            }
            else if (code <= 0xFFFFu)
            {
                text.PushBack(static_cast<char>(0xE0u | (code >> 12)));
                text.PushBack(static_cast<char>(0x80u | ((code >> 6) & 0x3Fu)));
                text.PushBack(static_cast<char>(0x80u | (code & 0x3Fu)));
            }
            else
            {
                text.PushBack(static_cast<char>(0xF0u | ((code >> 18) & 0x07u)));
                text.PushBack(static_cast<char>(0x80u | ((code >> 12) & 0x3Fu)));
                text.PushBack(static_cast<char>(0x80u | ((code >> 6) & 0x3Fu)));
                text.PushBack(static_cast<char>(0x80u | (code & 0x3Fu)));
            }
        }

        /// <summary>追加术语文本。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="node">术语。</param>
        static void AppendNode(String& text, const NTripleNode& node)
        {
            if (node.Kind == NTripleTerm::Iri)
            {
                text.PushBack('<');
                text.Append(node.Value);
                text.PushBack('>');
                return;
            }
            if (node.Kind == NTripleTerm::Blank)
            {
                text.Append("_:");
                text.Append(node.Value);
                return;
            }
            text.PushBack('"');
            text.Append(Escape(StringView(node.Value)));
            text.PushBack('"');
            if (!node.Language.IsEmpty())
            {
                text.PushBack('@');
                text.Append(node.Language);
            }
            else if (!node.Datatype.IsEmpty())
            {
                text.Append("^^<");
                text.Append(node.Datatype);
                text.PushBack('>');
            }
        }

        /// <summary>拼接带行号的错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="lineNumber">行号。</param>
        /// <param name="message">说明。</param>
        static void SetLineError(String* error, Int32 lineNumber, const char* message)
        {
            if (error == nullptr) { return; }
            String text("第 ");
            AppendInt(text, lineNumber);
            text.Append(" 行：");
            text.Append(message);
            *error = std::move(text);
        }

        /// <summary>追加十进制整数。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="value">数值。</param>
        static void AppendInt(String& text, Int32 value)
        {
            if (value <= 0)
            {
                text.PushBack('0');
                return;
            }
            char buffer[12];
            SizeType length = 0;
            while (value > 0 && length < 12)
            {
                buffer[length++] = static_cast<char>('0' + value % 10);
                value /= 10;
            }
            while (length > 0) { text.PushBack(buffer[--length]); }
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_NTRIPLES_H
