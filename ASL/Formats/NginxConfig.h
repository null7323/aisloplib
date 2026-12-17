// ============================================================================
//  ASL/Formats/NginxConfig.h
//  Nginx 配置文件读写（结构子集）
//
//    * 解析指令、花括号块、# 注释与引号参数；
//    * 支持 ; 与 } 结束指令，保留 block 嵌套层次；
//    * 写出规范缩进，未闭合块/缺失分号/空指令报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_NGINXCONFIG_H
#define ASL_FORMATS_NGINXCONFIG_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>Nginx 配置节点。</summary>
    struct NginxConfigNode final
    {
        /// <summary>指令名或块名。</summary>
        String Name;
        /// <summary>参数列表；块无参数时为空。</summary>
        Collections::List<String> Args;
        /// <summary>子块节点；叶子节点为空。</summary>
        Collections::List<NginxConfigNode> Children;
        /// <summary>是否为花括号块。</summary>
        bool Block = false;
    };

    /// <summary>Nginx 配置文档。</summary>
    struct NginxConfigDocument final
    {
        /// <summary>顶层指令与块。</summary>
        Collections::List<NginxConfigNode> Nodes;
    };

    /// <summary>Nginx 配置解析与写出。</summary>
    class NginxConfig final
    {
    public:
        /// <summary>解析 Nginx 配置文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, NginxConfigDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            NginxConfigDocument document;
            Collections::List<SizeType> path;
            SizeType start = 0;
            while (start <= text.Length())
            {
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                StringView line(text.Data() + start, end - start);
                start = end < text.Length() ? AdvanceLine(text, end) : text.Length() + 1;
                const SizeType comment = FindComment(line);
                if (comment != InvalidIndex) { line = StringView(line.Data(), comment); }
                line = line.Trim();
                if (line.IsEmpty()) { continue; }
                if (line == StringView("}"))
                {
                    if (path.Count() == 0) { return Fail(error, "unmatched }"); }
                    path.RemoveAt(static_cast<Int32>(path.Count() - 1));
                    continue;
                }
                const Collections::List<String> tokens = Tokenize(line);
                if (tokens.Count() == 0) { continue; }
                const StringView last = StringView(tokens[tokens.Count() - 1]);
                const bool isBlock = last.EndsWith(StringView("{"));
                const bool terminated = last.EndsWith(StringView(";"));
                if (!isBlock && !terminated) { return Fail(error, "missing ; or {"); }
                NginxConfigNode node;
                node.Name = tokens[0];
                node.Block = isBlock;
                for (SizeType i = 1; i < tokens.Count(); ++i)
                {
                    String arg = tokens[i];
                    if (isBlock && i + 1 == tokens.Count())
                    {
                        arg = arg.SubString(0, arg.Length() - 1).TrimEnd(' ');
                    }
                    else if (terminated && i + 1 == tokens.Count())
                    {
                        arg = arg.SubString(0, arg.Length() - 1).TrimEnd(' ');
                    }
                    if (!arg.IsEmpty()) { node.Args.PushBack(std::move(arg)); }
                }
                if (node.Name.IsEmpty() || node.Name[0] == '{' || node.Name[0] == ';')
                {
                    return Fail(error, "empty directive");
                }
                Collections::List<NginxConfigNode>* target = &document.Nodes;
                for (SizeType i = 0; i < path.Count(); ++i)
                {
                    target = &(*target)[path[i]].Children;
                }
                target->PushBack(std::move(node));
                if (isBlock)
                {
                    path.PushBack(target->Count() - 1);
                }
            }
            if (path.Count() != 0) { return Fail(error, "unclosed block"); }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 Nginx 配置文本。</summary>
        /// <param name="document">配置文档。</param>
        /// <returns>配置文本；非法节点时返回空串。</returns>
        [[nodiscard]] static String Write(const NginxConfigDocument& document)
        {
            String output;
            if (!WriteNodes(document.Nodes, 0, output)) { return String(); }
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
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
            for (SizeType i = 0; i < line.Length(); ++i)
            {
                if (line[i] == '\\') { ++i; continue; }
                if (line[i] == '\'' || line[i] == '"')
                {
                    const char quote = line[i];
                    ++i;
                    while (i < line.Length() && line[i] != quote)
                    {
                        if (line[i] == '\\' && i + 1 < line.Length()) { ++i; }
                        ++i;
                    }
                    continue;
                }
                if (!quoted && line[i] == '#') { return i; }
            }
            return InvalidIndex;
        }

        [[nodiscard]] static Collections::List<String> Tokenize(StringView line)
        {
            Collections::List<String> tokens;
            SizeType i = 0;
            while (i < line.Length())
            {
                while (i < line.Length() && (line[i] == ' ' || line[i] == '\t')) { ++i; }
                if (i >= line.Length()) { break; }
                String token;
                bool quoted = false;
                while (i < line.Length())
                {
                    const char ch = line[i];
                    if (ch == '\\' && i + 1 < line.Length())
                    {
                        token.PushBack(line[++i]);
                        ++i;
                        continue;
                    }
                    if (ch == '\'' || ch == '"')
                    {
                        const char quote = ch;
                        quoted = !quoted;
                        ++i;
                        while (i < line.Length() && quoted)
                        {
                            const char inner = line[i];
                            if (inner == '\\' && i + 1 < line.Length())
                            {
                                token.PushBack(line[++i]);
                                ++i;
                                continue;
                            }
                            if (inner == quote)
                            {
                                quoted = false;
                                ++i;
                                break;
                            }
                            token.PushBack(inner);
                            ++i;
                        }
                        continue;
                    }
                    if (!quoted && (ch == ' ' || ch == '\t')) { break; }
                    token.PushBack(ch);
                    ++i;
                }
                if (!token.IsEmpty()) { tokens.PushBack(std::move(token)); }
            }
            return tokens;
        }

        [[nodiscard]] static bool WriteNodes(const Collections::List<NginxConfigNode>& nodes,
                                             SizeType depth, String& output)
        {
            for (const NginxConfigNode& node : nodes)
            {
                if (node.Name.IsEmpty()) { return false; }
                for (SizeType i = 0; i < depth; ++i) { output.Append(String("    ")); }
                output.Append(node.Name);
                for (const String& arg : node.Args)
                {
                    output.Append(String(" "));
                    output.Append(arg);
                }
                if (node.Block)
                {
                    output.Append(String(" {\n"));
                    if (!WriteNodes(node.Children, depth + 1, output)) { return false; }
                    for (SizeType i = 0; i < depth; ++i) { output.Append(String("    ")); }
                    output.Append(String("}\n"));
                }
                else
                {
                    output.Append(String(";\n"));
                }
            }
            return true;
        }
    };
}  // namespace ASL::Formats
#endif
