// ============================================================================
//  ASL/Formats/Turtle.h
//  RDF Turtle 子集读写
//
//    * 解析 @prefix/PREFIX、@base/BASE 与三元组语句；
//    * 支持 <IRI>、prefix:name、字面量（含 @lang 与 ^^type）、a 与 ;/, 缩写；
//    * 写出逐条三元组形式；缺失句点/前缀/对象报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_TURTLE_H
#define ASL_FORMATS_TURTLE_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>Turtle 前缀声明。</summary>
    struct TurtlePrefix final
    {
        /// <summary>前缀名（含结尾冒号）。</summary>
        String Name;
        /// <summary>前缀 IRI（含尖括号或裸 IRI）。</summary>
        String Iri;
    };

    /// <summary>Turtle 三元组。</summary>
    struct TurtleTriple final
    {
        /// <summary>主语词项原文。</summary>
        String Subject;
        /// <summary>谓语词项原文（a 保留）。</summary>
        String Predicate;
        /// <summary>宾语词项原文（含字面量后缀）。</summary>
        String Object;
        /// <summary>宾语是否为字面量。</summary>
        bool ObjectLiteral = false;
    };

    /// <summary>Turtle 文档。</summary>
    struct TurtleDocument final
    {
        /// <summary>前缀声明列表。</summary>
        Collections::List<TurtlePrefix> Prefixes;
        /// <summary>展开后的三元组列表。</summary>
        Collections::List<TurtleTriple> Triples;
    };

    /// <summary>Turtle 解析与写出。</summary>
    class Turtle final
    {
    public:
        /// <summary>解析 Turtle 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, TurtleDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            const Collections::List<String> tokens = Tokenize(text);
            TurtleDocument document;
            SizeType i = 0;
            while (i < tokens.Count())
            {
                const String& head = tokens[i];
                if (head == String("@prefix") || head == String("PREFIX") ||
                    head == String("prefix"))
                {
                    if (i + 3 >= tokens.Count() ||
                        tokens[i + 1][tokens[i + 1].Length() - 1] != ':' ||
                        tokens[i + 3] != String("."))
                    {
                        return Fail(error, "invalid @prefix");
                    }
                    TurtlePrefix prefix;
                    prefix.Name = tokens[i + 1];
                    prefix.Iri = tokens[i + 2];
                    document.Prefixes.PushBack(std::move(prefix));
                    i += 4;
                    continue;
                }
                if (head == String("@base") || head == String("BASE") ||
                    head == String("base"))
                {
                    if (i + 2 >= tokens.Count() || tokens[i + 2] != String("."))
                    {
                        return Fail(error, "invalid @base");
                    }
                    i += 3;
                    continue;
                }
                if (head == String(".")) { return Fail(error, "empty statement"); }
                if (i + 2 >= tokens.Count()) { return Fail(error, "incomplete triple"); }
                const String subject = tokens[i++];
                String predicate;
                while (true)
                {
                    if (i >= tokens.Count()) { return Fail(error, "missing . terminator"); }
                    if (tokens[i] == String(".")) { ++i; break; }
                    if (tokens[i] == String(";"))
                    {
                        ++i;
                        if (i < tokens.Count() && tokens[i] == String(".")) { ++i; break; }
                        continue;
                    }
                    predicate = tokens[i++] == String("a") ? String("a") : tokens[i - 1];
                    while (true)
                    {
                        if (i >= tokens.Count()) { return Fail(error, "missing . terminator"); }
                        if (tokens[i] == String(",")) { ++i; continue; }
                        if (tokens[i] == String(";") || tokens[i] == String(".")) { break; }
                        TurtleTriple triple;
                        triple.Subject = subject;
                        triple.Predicate = predicate;
                        triple.Object = tokens[i];
                        triple.ObjectLiteral = tokens[i][0] == '"';
                        document.Triples.PushBack(std::move(triple));
                        ++i;
                    }
                    if (i >= tokens.Count()) { return Fail(error, "missing . terminator"); }
                    if (tokens[i] == String(".")) { ++i; break; }
                }
            }
            if (document.Triples.Count() == 0) { return Fail(error, "no triples"); }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 Turtle 文本（逐条三元组）。</summary>
        /// <param name="document">Turtle 文档。</param>
        /// <returns>Turtle 文本；三元组非法时返回空串。</returns>
        [[nodiscard]] static String Write(const TurtleDocument& document)
        {
            String output;
            for (const TurtlePrefix& prefix : document.Prefixes)
            {
                if (prefix.Name.IsEmpty() || prefix.Name[prefix.Name.Length() - 1] != ':' ||
                    prefix.Iri.IsEmpty())
                {
                    return String();
                }
                output.Append(String("@prefix "));
                output.Append(prefix.Name);
                output.PushBack(' ');
                output.Append(prefix.Iri);
                output.Append(String(" .\n"));
            }
            for (const TurtleTriple& triple : document.Triples)
            {
                if (triple.Subject.IsEmpty() || triple.Predicate.IsEmpty() ||
                    triple.Object.IsEmpty())
                {
                    return String();
                }
                output.Append(triple.Subject);
                output.PushBack(' ');
                output.Append(triple.Predicate);
                output.PushBack(' ');
                output.Append(triple.Object);
                output.Append(String(" .\n"));
            }
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static Collections::List<String> Tokenize(StringView text)
        {
            Collections::List<String> tokens;
            SizeType i = 0;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                const char ch = text[i];
                if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') { ++i; continue; }
                if (ch == '#')
                {
                    while (i < text.Length() && text[i] != '\n') { ++i; }
                    continue;
                }
                if (ch == ';' || ch == ',' || ch == '.')
                {
                    tokens.PushBack(String(1, ch));
                    ++i;
                    continue;
                }
                if (ch == '<')
                {
                    const SizeType begin = i++;
                    while (i < text.Length() && text[i] != '>') { ++i; }
                    if (i < text.Length()) { ++i; }
                    tokens.PushBack(String(StringView(text.Data() + begin, i - begin)));
                    continue;
                }
                if (ch == '"')
                {
                    const SizeType begin = i++;
                    while (i < text.Length())
                    {
                        if (text[i] == '\\' && i + 1 < text.Length()) { i += 2; continue; }
                        if (text[i] == '"') { ++i; break; }
                        ++i;
                    }
                    if (i < text.Length() && text[i] == '@')
                    {
                        ++i;
                        while (i < text.Length() && ((text[i] >= 'A' && text[i] <= 'Z') ||
                                                     (text[i] >= 'a' && text[i] <= 'z') ||
                                                     text[i] == '-'))
                        {
                            ++i;
                        }
                    }
                    else if (i + 1 < text.Length() && text[i] == '^' && text[i + 1] == '^')
                    {
                        i += 2;
                        if (i < text.Length() && text[i] == '<')
                        {
                            while (i < text.Length() && text[i] != '>') { ++i; }
                            if (i < text.Length()) { ++i; }
                        }
                        else
                        {
                            while (i < text.Length() && text[i] != ' ' && text[i] != '\t' &&
                                   text[i] != ';' && text[i] != ',' && text[i] != '.')
                            {
                                ++i;
                            }
                        }
                    }
                    tokens.PushBack(String(StringView(text.Data() + begin, i - begin)));
                    continue;
                }
                const SizeType begin = i;
                while (i < text.Length() && text[i] != ' ' && text[i] != '\t' &&
                       text[i] != '\r' && text[i] != '\n' && text[i] != ';' &&
                       text[i] != ',' && text[i] != '.' && text[i] != '#')
                {
                    ++i;
                }
                tokens.PushBack(String(StringView(text.Data() + begin, i - begin)));
            }
            return tokens;
        }
    };
}  // namespace ASL::Formats
#endif
