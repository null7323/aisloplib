// ============================================================================
//  ASL/Formats/GraphvizDot.h
//  Graphviz DOT 图描述读写
//
//    * 解析 [strict] (graph|digraph) [ID] { ... } 及子图嵌套；
//    * 支持节点、边链（->/--）、graph/node/edge 默认属性与引号值；
//    * 写出规范缩进形式；缺括号/非法箭头/缺属性名报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_GRAPHVIZDOT_H
#define ASL_FORMATS_GRAPHVIZDOT_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>DOT 属性键值对；Value 保留引号原文。</summary>
    struct DotAttribute final
    {
        /// <summary>属性名。</summary>
        String Name;
        /// <summary>属性值原文（可含引号）。</summary>
        String Value;
    };

    /// <summary>DOT 语句或子图。</summary>
    struct DotStatement final
    {
        /// <summary>语句类型：node、edge、graph、node_default、edge_default、graph_default、subgraph。</summary>
        String Kind;
        /// <summary>节点名、边起点或子图名。</summary>
        String From;
        /// <summary>边终点。</summary>
        String To;
        /// <summary>边箭头（-> 或 --）。</summary>
        String Arrow;
        /// <summary>属性列表。</summary>
        Collections::List<DotAttribute> Attributes;
        /// <summary>子图语句列表。</summary>
        Collections::List<DotStatement> Children;
    };

    /// <summary>DOT 图文档。</summary>
    struct DotGraph final
    {
        /// <summary>是否 strict。</summary>
        bool Strict = false;
        /// <summary>是否有向（digraph）。</summary>
        bool Directed = true;
        /// <summary>图名；可空。</summary>
        String Name;
        /// <summary>顶层语句列表。</summary>
        Collections::List<DotStatement> Statements;
    };

    /// <summary>Graphviz DOT 解析与写出。</summary>
    class GraphvizDot final
    {
    public:
        /// <summary>解析 DOT 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, DotGraph& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            const Collections::List<String> tokens = Tokenize(text);
            SizeType i = 0;
            DotGraph graph;
            if (i < tokens.Count() && tokens[i] == String("strict"))
            {
                graph.Strict = true;
                ++i;
            }
            if (i >= tokens.Count() ||
                (tokens[i] != String("graph") && tokens[i] != String("digraph")))
            {
                return Fail(error, "missing graph/digraph");
            }
            graph.Directed = tokens[i++] == String("digraph");
            if (i < tokens.Count() && tokens[i] != String("{"))
            {
                graph.Name = tokens[i++];
            }
            if (i >= tokens.Count() || tokens[i] != String("{"))
            {
                return Fail(error, "missing {");
            }
            ++i;
            if (!ParseBody(tokens, i, graph.Statements, error)) { return false; }
            if (i != tokens.Count()) { return Fail(error, "trailing content"); }
            output = std::move(graph);
            return true;
        }

        /// <summary>写出 DOT 文本。</summary>
        /// <param name="graph">图文档。</param>
        /// <returns>DOT 文本；语句非法时返回空串。</returns>
        [[nodiscard]] static String Write(const DotGraph& graph)
        {
            String output;
            output.Append(graph.Strict ? String("strict ") : String());
            output.Append(graph.Directed ? String("digraph") : String("graph"));
            if (!graph.Name.IsEmpty())
            {
                output.PushBack(' ');
                output.Append(graph.Name);
            }
            output.Append(String(" {\n"));
            if (!WriteStatements(graph.Statements, 1, output)) { return String(); }
            output.Append(String("}\n"));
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
                if (ch == '/' && i + 1 < text.Length() && text[i + 1] == '/')
                {
                    while (i < text.Length() && text[i] != '\n') { ++i; }
                    continue;
                }
                if (ch == '/' && i + 1 < text.Length() && text[i + 1] == '*')
                {
                    i += 2;
                    while (i + 1 < text.Length() && !(text[i] == '*' && text[i + 1] == '/')) { ++i; }
                    if (i + 1 < text.Length()) { i += 2; }
                    continue;
                }
                if (ch == '#')
                {
                    while (i < text.Length() && text[i] != '\n') { ++i; }
                    continue;
                }
                if ((ch == '-' || ch == '"') && false) { ++i; continue; }
                if (ch == '-' && i + 1 < text.Length() &&
                    (text[i + 1] == '>' || text[i + 1] == '-'))
                {
                    tokens.PushBack(String(StringView(text.Data() + i, 2)));
                    i += 2;
                    continue;
                }
                if (ch == '{' || ch == '}' || ch == '[' || ch == ']' ||
                    ch == ';' || ch == ',' || ch == '=')
                {
                    tokens.PushBack(String(1, ch));
                    ++i;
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
                    tokens.PushBack(String(StringView(text.Data() + begin, i - begin)));
                    continue;
                }
                const SizeType begin = i;
                while (i < text.Length() &&
                       ((text[i] >= 'a' && text[i] <= 'z') || (text[i] >= 'A' && text[i] <= 'Z') ||
                        (text[i] >= '0' && text[i] <= '9') || text[i] == '_' || text[i] == '.' ||
                        text[i] == '\\'))
                {
                    ++i;
                }
                if (i == begin) { return tokens; }
                tokens.PushBack(String(StringView(text.Data() + begin, i - begin)));
            }
            return tokens;
        }

        [[nodiscard]] static bool ParseBody(const Collections::List<String>& tokens,
                                            SizeType& i, Collections::List<DotStatement>& out,
                                            String* error)
        {
            while (i < tokens.Count())
            {
                const String& token = tokens[i];
                if (token == String("}")) { ++i; return true; }
                if (token == String(";")) { ++i; continue; }
                if (token == String("subgraph"))
                {
                    ++i;
                    DotStatement sub;
                    sub.Kind = String("subgraph");
                    if (i < tokens.Count() && tokens[i] != String("{"))
                    {
                        sub.From = tokens[i++];
                    }
                    if (i >= tokens.Count() || tokens[i] != String("{"))
                    {
                        return Fail(error, "missing subgraph {");
                    }
                    ++i;
                    if (!ParseBody(tokens, i, sub.Children, error)) { return false; }
                    out.PushBack(std::move(sub));
                    if (i < tokens.Count() && tokens[i] == String(";")) { ++i; }
                    continue;
                }
                if (token == String("graph") || token == String("node") ||
                    token == String("edge"))
                {
                    const bool isAttr = i + 1 < tokens.Count() && tokens[i + 1] == String("[");
                    if (!isAttr) { return Fail(error, "unexpected keyword"); }
                    DotStatement stmt;
                    stmt.Kind = token + String("_default");
                    stmt.From = token;
                    ++i;
                    if (!ParseAttrs(tokens, i, stmt.Attributes, error)) { return false; }
                    if (i < tokens.Count() && tokens[i] == String(";")) { ++i; }
                    out.PushBack(std::move(stmt));
                    continue;
                }
                if (token == String("->") || token == String("--") ||
                    token == String("[") || token == String("]") || token == String("="))
                {
                    return Fail(error, "unexpected token");
                }
                DotStatement edge;
                edge.Kind = String("node");
                edge.From = tokens[i++];
                if (i < tokens.Count() &&
                    (tokens[i] == String("->") || tokens[i] == String("--")))
                {
                    edge.Kind = String("edge");
                    edge.Arrow = tokens[i++];
                    if (i >= tokens.Count() || tokens[i] == String("->") ||
                        tokens[i] == String("--") || tokens[i] == String(";") ||
                        tokens[i] == String("["))
                    {
                        return Fail(error, "missing edge target");
                    }
                    edge.To = tokens[i++];
                }
                if (i < tokens.Count() && tokens[i] == String("["))
                {
                    if (!ParseAttrs(tokens, i, edge.Attributes, error)) { return false; }
                }
                if (i < tokens.Count() && tokens[i] == String(";")) { ++i; }
                out.PushBack(std::move(edge));
            }
            return Fail(error, "unclosed graph");
        }

        [[nodiscard]] static bool ParseAttrs(const Collections::List<String>& tokens,
                                             SizeType& i, Collections::List<DotAttribute>& attrs,
                                             String* error)
        {
            if (i >= tokens.Count() || tokens[i] != String("[")) { return Fail(error, "missing ["); }
            ++i;
            while (i < tokens.Count() && tokens[i] != String("]"))
            {
                DotAttribute attr;
                attr.Name = tokens[i++];
                if (attr.Name == String(",") || attr.Name == String("=") ||
                    attr.Name == String("]"))
                {
                    return Fail(error, "missing attribute name");
                }
                if (i >= tokens.Count() || tokens[i] != String("="))
                {
                    return Fail(error, "missing =");
                }
                ++i;
                if (i >= tokens.Count() || tokens[i] == String(",") ||
                    tokens[i] == String("]") || tokens[i] == String("="))
                {
                    return Fail(error, "missing attribute value");
                }
                attr.Value = tokens[i++];
                attrs.PushBack(std::move(attr));
                if (i < tokens.Count() && tokens[i] == String(",")) { ++i; }
                else if (i < tokens.Count() && tokens[i] != String("]"))
                {
                    return Fail(error, "missing ,");
                }
            }
            if (i >= tokens.Count()) { return Fail(error, "unclosed attribute list"); }
            ++i;  // ']'
            return true;
        }

        [[nodiscard]] static bool WriteStatements(const Collections::List<DotStatement>& stmts,
                                                  SizeType depth, String& output)
        {
            for (const DotStatement& stmt : stmts)
            {
                Indent(output, depth);
                if (stmt.Kind == String("subgraph"))
                {
                    output.Append(String("subgraph "));
                    if (!stmt.From.IsEmpty()) { output.Append(stmt.From); output.PushBack(' '); }
                    output.Append(String("{\n"));
                    if (!WriteStatements(stmt.Children, depth + 1, output)) { return false; }
                    Indent(output, depth);
                    output.Append(String("}\n"));
                    continue;
                }
                if (stmt.Kind == String("node_default") || stmt.Kind == String("edge_default") ||
                    stmt.Kind == String("graph_default"))
                {
                    if (stmt.From.IsEmpty()) { return false; }
                    output.Append(stmt.From);
                }
                else if (stmt.Kind == String("node"))
                {
                    if (stmt.From.IsEmpty()) { return false; }
                    output.Append(stmt.From);
                }
                else if (stmt.Kind == String("edge"))
                {
                    if (stmt.From.IsEmpty() || stmt.To.IsEmpty() ||
                        (stmt.Arrow != String("->") && stmt.Arrow != String("--")))
                    {
                        return false;
                    }
                    output.Append(stmt.From);
                    output.PushBack(' ');
                    output.Append(stmt.Arrow);
                    output.PushBack(' ');
                    output.Append(stmt.To);
                }
                else
                {
                    return false;
                }
                if (stmt.Attributes.Count() > 0)
                {
                    output.PushBack(' ');
                    if (!WriteAttrs(stmt.Attributes, output)) { return false; }
                    output.PushBack(';');
                }
                else
                {
                    output.PushBack(';');
                }
                output.PushBack('\n');
            }
            return true;
        }

        [[nodiscard]] static bool WriteAttrs(const Collections::List<DotAttribute>& attrs,
                                             String& output)
        {
            output.PushBack('[');
            for (SizeType i = 0; i < attrs.Count(); ++i)
            {
                if (i > 0) { output.Append(String(", ")); }
                if (attrs[i].Name.IsEmpty() || attrs[i].Value.IsEmpty()) { return false; }
                output.Append(attrs[i].Name);
                output.Append(String("="));
                output.Append(attrs[i].Value);
            }
            output.PushBack(']');
            return true;
        }

        static void Indent(String& output, SizeType depth)
        {
            for (SizeType i = 0; i < depth; ++i) { output.Append(String("    ")); }
        }
    };
}  // namespace ASL::Formats
#endif
