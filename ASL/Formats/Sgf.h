// ============================================================================
//  ASL/Formats/Sgf.h
//  SGF（Smart Game Format）棋谱树读写
//
//    * 解析 ( ; 属性[值]... ( 变化... ) ) 递归树；
//    * 属性值支持 \\] / \\\\ / 反斜杠换行转义；
//    * 写出规范单行形式；缺失括号/属性值/空标识符报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_SGF_H
#define ASL_FORMATS_SGF_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>SGF 节属性。</summary>
    struct SgfProperty final
    {
        /// <summary>属性标识符（如 FF、GM、B、W）。</summary>
        String Identifier;
        /// <summary>属性值列表，按 [..] 顺序保存已反转义文本。</summary>
        Collections::List<String> Values;
    };

    /// <summary>SGF 节点（以 ; 开头）。</summary>
    struct SgfNode final
    {
        /// <summary>节点属性列表。</summary>
        Collections::List<SgfProperty> Properties;
    };

    /// <summary>SGF 棋谱树。</summary>
    struct SgfTree final
    {
        /// <summary>主序列节点列表。</summary>
        Collections::List<SgfNode> Nodes;
        /// <summary>嵌套变化树列表。</summary>
        Collections::List<SgfTree> Variations;
    };

    /// <summary>SGF 集合（一个文件可含多棵树）。</summary>
    struct SgfCollection final
    {
        /// <summary>棋谱树列表。</summary>
        Collections::List<SgfTree> Trees;
    };

    /// <summary>SGF 棋谱解析与写出。</summary>
    class Sgf final
    {
    public:
        /// <summary>解析 SGF 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, SgfCollection& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            SgfCollection collection;
            SizeType position = 0;
            while (true)
            {
                SkipWhitespace(text, position);
                if (position >= text.Length()) { break; }
                if (text[position] != '(') { return Fail(error, "expected ("); }
                SgfTree tree;
                if (!ParseTree(text, position, tree, error)) { return false; }
                collection.Trees.PushBack(std::move(tree));
            }
            if (collection.Trees.Count() == 0) { return Fail(error, "empty SGF collection"); }
            output = std::move(collection);
            return true;
        }

        /// <summary>写出 SGF 文本（规范单行形式）。</summary>
        /// <param name="collection">SGF 集合。</param>
        /// <returns>SGF 文本；结构非法时返回空串。</returns>
        [[nodiscard]] static String Write(const SgfCollection& collection)
        {
            if (collection.Trees.Count() == 0) { return String(); }
            String output;
            for (const SgfTree& tree : collection.Trees)
            {
                if (!WriteTree(tree, output)) { return String(); }
            }
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        static void SkipWhitespace(StringView text, SizeType& position)
        {
            while (position < text.Length() &&
                   (text[position] == ' ' || text[position] == '\t' ||
                    text[position] == '\r' || text[position] == '\n'))
            {
                ++position;
            }
        }

        [[nodiscard]] static bool ParseTree(StringView text, SizeType& position,
                                             SgfTree& tree, String* error)
        {
            SkipWhitespace(text, position);
            if (position >= text.Length() || text[position] != '(')
            {
                return Fail(error, "missing (");
            }
            ++position;
            while (true)
            {
                SkipWhitespace(text, position);
                if (position >= text.Length()) { return Fail(error, "missing )"); }
                const char ch = text[position];
                if (ch == ')')
                {
                    ++position;
                    break;
                }
                if (ch == ';')
                {
                    ++position;
                    SgfNode node;
                    if (!ParseNode(text, position, node, error)) { return false; }
                    tree.Nodes.PushBack(std::move(node));
                    continue;
                }
                if (ch == '(')
                {
                    SgfTree variation;
                    if (!ParseTree(text, position, variation, error)) { return false; }
                    tree.Variations.PushBack(std::move(variation));
                    continue;
                }
                return Fail(error, "unexpected token in tree");
            }
            if (tree.Nodes.Count() == 0 && tree.Variations.Count() == 0)
            {
                return Fail(error, "empty tree");
            }
            return true;
        }

        [[nodiscard]] static bool ParseNode(StringView text, SizeType& position,
                                             SgfNode& node, String* error)
        {
            while (true)
            {
                SkipWhitespace(text, position);
                if (position >= text.Length()) { break; }
                const char ch = text[position];
                if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z'))) { break; }
                const SizeType start = position;
                while (position < text.Length() &&
                       ((text[position] >= 'A' && text[position] <= 'Z') ||
                        (text[position] >= 'a' && text[position] <= 'z')))
                {
                    ++position;
                }
                SgfProperty property;
                property.Identifier = String(text.Data() + start, position - start);
                while (true)
                {
                    SkipWhitespace(text, position);
                    if (position >= text.Length() || text[position] != '[') { break; }
                    String value;
                    if (!ParseValue(text, position, value)) { return Fail(error, "unclosed value"); }
                    property.Values.PushBack(std::move(value));
                }
                if (property.Values.Count() == 0)
                {
                    return Fail(error, "property without value");
                }
                node.Properties.PushBack(std::move(property));
            }
            return true;
        }

        [[nodiscard]] static bool ParseValue(StringView text, SizeType& position, String& output)
        {
            ++position;  // '['
            String value;
            const SizeType textLength = text.Length();
            while (position < textLength)
            {
                const char ch = text[position++];
                if (ch == ']')
                {
                    output = std::move(value);
                    return true;
                }
                if (ch == '\\')
                {
                    if (position >= text.Length()) { return false; }
                    const char escaped = text[position++];
                    if (escaped == '\r')
                    {
                        if (position < text.Length() && text[position] == '\n') { ++position; }
                        continue;
                    }
                    if (escaped == '\n') { continue; }
                    value.PushBack(escaped);
                    continue;
                }
                value.PushBack(ch);
            }
            return false;
        }

        [[nodiscard]] static bool WriteTree(const SgfTree& tree, String& output)
        {
            if (tree.Nodes.Count() == 0 && tree.Variations.Count() == 0) { return false; }
            output.PushBack('(');
            for (const SgfNode& node : tree.Nodes)
            {
                output.PushBack(';');
                for (const SgfProperty& property : node.Properties)
                {
                    if (property.Identifier.IsEmpty() || property.Values.Count() == 0)
                    {
                        return false;
                    }
                    output.Append(property.Identifier);
                    for (const String& value : property.Values)
                    {
                        output.PushBack('[');
                        for (SizeType i = 0; i < value.Length(); ++i)
                        {
                            const char ch = value[i];
                            if (ch == '\\' || ch == ']') { output.PushBack('\\'); }
                            output.PushBack(ch);
                        }
                        output.PushBack(']');
                    }
                }
            }
            for (const SgfTree& variation : tree.Variations)
            {
                if (!WriteTree(variation, output)) { return false; }
            }
            output.PushBack(')');
            return true;
        }
    };
}  // namespace ASL::Formats
#endif
