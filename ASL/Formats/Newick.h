// ============================================================================
//  ASL/Formats/Newick.h
//  Newick 系统发育树读写
//
//    * 解析 (子树,子树...)标签:枝长; 递归结构，枝长可选；
//    * 标签支持单引号包裹（'' 转义单引号）；
//    * 写出规范括号/逗号/分号形式；缺括号/非法枝长报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_NEWICK_H
#define ASL_FORMATS_NEWICK_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <cstdio>
#include <utility>

namespace ASL::Formats
{
    /// <summary>Newick 树节点。</summary>
    struct NewickNode final
    {
        /// <summary>叶或内部节点标签；可空。</summary>
        String Name;
        /// <summary>到父节点的枝长；HasLength 为 false 时忽略。</summary>
        double Length = 0.0;
        /// <summary>是否存在枝长。</summary>
        bool HasLength = false;
        /// <summary>子节点列表。</summary>
        Collections::List<NewickNode> Children;
    };

    /// <summary>Newick 解析与写出。</summary>
    class Newick final
    {
    public:
        /// <summary>解析 Newick 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">根节点（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, NewickNode& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            SizeType i = 0;
            NewickNode root;
            if (!ParseNode(text, i, root, error)) { return false; }
            SkipSpace(text, i);
            if (i >= text.Length() || text[i] != ';') { return Fail(error, "missing ;"); }
            ++i;
            SkipSpace(text, i);
            if (i != text.Length()) { return Fail(error, "trailing content"); }
            output = std::move(root);
            return true;
        }

        /// <summary>写出 Newick 文本（含结尾分号）。</summary>
        /// <param name="root">根节点。</param>
        /// <returns>Newick 文本；节点非法时返回空串。</returns>
        [[nodiscard]] static String Write(const NewickNode& root)
        {
            String output;
            if (!WriteNode(root, output)) { return String(); }
            output.PushBack(';');
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        static void SkipSpace(StringView text, SizeType& i)
        {
            while (i < text.Length() && (text[i] == ' ' || text[i] == '\t' ||
                                         text[i] == '\r' || text[i] == '\n'))
            {
                ++i;
            }
        }

        [[nodiscard]] static bool ParseNode(StringView text, SizeType& i, NewickNode& node,
                                            String* error)
        {
            SkipSpace(text, i);
            if (i < text.Length() && text[i] == '(')
            {
                ++i;
                while (true)
                {
                    NewickNode child;
                    if (!ParseNode(text, i, child, error)) { return false; }
                    node.Children.PushBack(std::move(child));
                    SkipSpace(text, i);
                    if (i >= text.Length()) { return Fail(error, "unclosed ("); }
                    if (text[i] == ',') { ++i; continue; }
                    if (text[i] == ')') { ++i; break; }
                    return Fail(error, "expected , or )");
                }
            }
            SkipSpace(text, i);
            if (i < text.Length() && text[i] == '\'')
            {
                ++i;
                String name;
                bool closed = false;
                const SizeType textLength = text.Length();
                while (i < textLength)
                {
                    const char ch = text[i++];
                    if (ch == '\'')
                    {
                        if (i < text.Length() && text[i] == '\'') { name.PushBack('\''); ++i; continue; }
                        closed = true;
                        break;
                    }
                    name.PushBack(ch);
                }
                if (!closed) { return Fail(error, "unclosed label"); }
                node.Name = std::move(name);
            }
            else
            {
                const SizeType start = i;
                while (i < text.Length() && text[i] != ':' && text[i] != ',' && text[i] != ')' &&
                       text[i] != '(' && text[i] != ';' && text[i] != ' ' && text[i] != '\t' &&
                       text[i] != '\r' && text[i] != '\n')
                {
                    ++i;
                }
                node.Name = String(StringView(text.Data() + start, i - start));
            }
            SkipSpace(text, i);
            if (i < text.Length() && text[i] == ':')
            {
                ++i;
                SkipSpace(text, i);
                const SizeType numStart = i;
                while (i < text.Length() && ((text[i] >= '0' && text[i] <= '9') ||
                                             text[i] == '.' || text[i] == '-' ||
                                             text[i] == '+' || text[i] == 'e' || text[i] == 'E'))
                {
                    ++i;
                }
                if (i == numStart) { return Fail(error, "invalid branch length"); }
                double value = 0;
                if (!ParseDouble(StringView(text.Data() + numStart, i - numStart), value))
                {
                    return Fail(error, "invalid branch length");
                }
                node.Length = value;
                node.HasLength = true;
            }
            return true;
        }

        [[nodiscard]] static bool WriteNode(const NewickNode& node, String& output)
        {
            if (node.Children.Count() > 0)
            {
                output.PushBack('(');
                for (SizeType i = 0; i < node.Children.Count(); ++i)
                {
                    if (i > 0) { output.PushBack(','); }
                    if (!WriteNode(node.Children[i], output)) { return false; }
                }
                output.PushBack(')');
            }
            if (!node.Name.IsEmpty())
            {
                bool quote = false;
                for (SizeType i = 0; i < node.Name.Length(); ++i)
                {
                    const char ch = node.Name[i];
                    if (ch == ' ' || ch == ':' || ch == ',' || ch == '(' || ch == ')' ||
                        ch == ';' || ch == '\'')
                    {
                        quote = true;
                        break;
                    }
                }
                if (quote) { output.PushBack('\''); }
                for (SizeType i = 0; i < node.Name.Length(); ++i)
                {
                    if (node.Name[i] == '\'') { output.PushBack('\''); }
                    output.PushBack(node.Name[i]);
                }
                if (quote) { output.PushBack('\''); }
            }
            if (node.HasLength)
            {
                char buffer[64];
                std::snprintf(buffer, sizeof(buffer), "%.6g", node.Length);
                output.PushBack(':');
                output.Append(StringView(buffer));
            }
            return true;
        }
        [[nodiscard]] static bool ParseDouble(StringView text, double& output)
        {
            if (text.IsEmpty()) { return false; }
            SizeType i = 0;
            bool negative = false;
            if (text[i] == '-' || text[i] == '+') { negative = text[i] == '-'; ++i; }
            double value = 0;
            bool digits = false;
            while (i < text.Length() && text[i] >= '0' && text[i] <= '9')
            {
                value = value * 10.0 + (text[i] - '0');
                ++i;
                digits = true;
            }
            if (i < text.Length() && text[i] == '.')
            {
                ++i;
                double scale = 0.1;
                while (i < text.Length() && text[i] >= '0' && text[i] <= '9')
                {
                    value += (text[i] - '0') * scale;
                    scale *= 0.1;
                    ++i;
                    digits = true;
                }
            }
            if (!digits) { return false; }
            if (i < text.Length() && (text[i] == 'e' || text[i] == 'E'))
            {
                ++i;
                bool expNegative = false;
                if (i < text.Length() && (text[i] == '+' || text[i] == '-'))
                {
                    expNegative = text[i] == '-';
                    ++i;
                }
                int exponent = 0;
                bool expDigits = false;
                while (i < text.Length() && text[i] >= '0' && text[i] <= '9')
                {
                    exponent = exponent * 10 + (text[i] - '0');
                    if (exponent > 308) { return false; }
                    ++i;
                    expDigits = true;
                }
                if (!expDigits) { return false; }
                for (int k = 0; k < exponent; ++k)
                {
                    value = expNegative ? value / 10.0 : value * 10.0;
                }
            }
            if (i != text.Length()) { return false; }
            output = negative ? -value : value;
            return true;
        }
    };
}  // namespace ASL::Formats
#endif
