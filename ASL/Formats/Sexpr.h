// ============================================================================
//  ASL/Formats/Sexpr.h
//  S-expression（Lisp 数据）解析与写出
//
//    * 原子（符号/数字统一为 Symbol）、双引号字符串（\n \t \r \\ \" 转义）与列表；
//    * 支持 ';' 行注释与任意空白；顶层允许零个或多个表达式；
//    * 括号不匹配、字符串未闭合、非法转义报错且不修改输出；
//    * 写出为规范单行格式，原子中的空白/括号被视为非法。
// ============================================================================
#ifndef ASL_FORMATS_SEXPR_H
#define ASL_FORMATS_SEXPR_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>S-expression 节点。</summary>
    struct SexprNode final
    {
        /// <summary>节点种类。</summary>
        enum class Kind : UInt8
        {
            /// <summary>符号或数字原子。</summary>
            Symbol = 0,
            /// <summary>字符串字面量（Text 为解码后的内容）。</summary>
            String = 1,
            /// <summary>列表。</summary>
            List = 2
        };
        /// <summary>节点种类。</summary>
        Kind Type = Kind::Symbol;
        /// <summary>原子/字符串文本；列表为空。</summary>
        String Text;
        /// <summary>子节点（仅列表使用）。</summary>
        Collections::List<SexprNode> Items;
    };

    /// <summary>S-expression 读写器。</summary>
    class Sexpr final
    {
    public:
        /// <summary>解析文本为顶层节点列表。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">顶层节点列表（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, Collections::List<SexprNode>& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Collections::List<SexprNode> roots;
            Collections::List<SexprNode> stack;
            SizeType pos = 0;
            const SizeType textLength = text.Length();
            while (pos < textLength)
            {
                const char ch = text[pos];
                if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') { ++pos; continue; }
                if (ch == ';')
                {
                    while (pos < text.Length() && text[pos] != '\n') { ++pos; }
                    continue;
                }
                if (ch == '(')
                {
                    SexprNode list;
                    list.Type = SexprNode::Kind::List;
                    stack.PushBack(std::move(list));
                    ++pos;
                    continue;
                }
                if (ch == ')')
                {
                    if (stack.IsEmpty()) { return Fail(error, "unexpected ')'"); }
                    const SexprNode finished = stack[stack.Count() - 1];
                    stack.PopBack();
                    ++pos;
                    if (stack.IsEmpty()) { roots.PushBack(finished); }
                    else { stack[stack.Count() - 1].Items.PushBack(finished); }
                    continue;
                }
                if (ch == '"')
                {
                    String decoded;
                    ++pos;
                    bool closed = false;
                    while (pos < text.Length())
                    {
                        const char c = text[pos++];
                        if (c == '"') { closed = true; break; }
                        if (c == '\\')
                        {
                            if (pos >= text.Length()) { return Fail(error, "dangling escape"); }
                            const char next = text[pos++];
                            if (next == 'n') { decoded.PushBack('\n'); }
                            else if (next == 't') { decoded.PushBack('\t'); }
                            else if (next == 'r') { decoded.PushBack('\r'); }
                            else if (next == '\\') { decoded.PushBack('\\'); }
                            else if (next == '"') { decoded.PushBack('"'); }
                            else { return Fail(error, "invalid string escape"); }
                        }
                        else { decoded.PushBack(c); }
                    }
                    if (!closed) { return Fail(error, "unterminated string"); }
                    SexprNode node;
                    node.Type = SexprNode::Kind::String;
                    node.Text = std::move(decoded);
                    if (stack.IsEmpty()) { roots.PushBack(std::move(node)); }
                    else { stack[stack.Count() - 1].Items.PushBack(std::move(node)); }
                    continue;
                }
                SizeType end = pos;
                while (end < text.Length())
                {
                    const char c = text[end];
                    if (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '(' ||
                        c == ')' || c == '"' || c == ';') { break; }
                    ++end;
                }
                if (end == pos) { return Fail(error, "unexpected character"); }
                SexprNode atom;
                atom.Type = SexprNode::Kind::Symbol;
                atom.Text = String(text.Data() + pos, end - pos);
                if (stack.IsEmpty()) { roots.PushBack(std::move(atom)); }
                else { stack[stack.Count() - 1].Items.PushBack(std::move(atom)); }
                pos = end;
            }
            if (!stack.IsEmpty()) { return Fail(error, "unclosed '('"); }
            output = std::move(roots);
            return true;
        }

        /// <summary>写出节点列表。</summary>
        /// <param name="roots">顶层节点。</param>
        /// <returns>文本；节点含非法原子时返回空串。</returns>
        [[nodiscard]] static String Write(const Collections::List<SexprNode>& roots)
        {
            String out;
            for (SizeType i = 0; i < roots.Count(); ++i)
            {
                if (i != 0) { out.PushBack('\n'); }
                if (!WriteNode(roots[i], out)) { return String(); }
            }
            return out;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static bool WriteNode(const SexprNode& node, String& out)
        {
            if (node.Type == SexprNode::Kind::List)
            {
                out.PushBack('(');
                for (SizeType i = 0; i < node.Items.Count(); ++i)
                {
                    if (i != 0) { out.PushBack(' '); }
                    if (!WriteNode(node.Items[i], out)) { return false; }
                }
                out.PushBack(')');
                return true;
            }
            if (node.Type == SexprNode::Kind::String)
            {
                out.PushBack('"');
                for (SizeType i = 0; i < node.Text.Length(); ++i)
                {
                    const char c = node.Text[i];
                    if (c == '\n') { out.Append(String("\\n")); }
                    else if (c == '\t') { out.Append(String("\\t")); }
                    else if (c == '\r') { out.Append(String("\\r")); }
                    else if (c == '\\') { out.Append(String("\\\\")); }
                    else if (c == '"') { out.Append(String("\\\"")); }
                    else { out.PushBack(c); }
                }
                out.PushBack('"');
                return true;
            }
            if (node.Text.IsEmpty()) { return false; }
            for (SizeType i = 0; i < node.Text.Length(); ++i)
            {
                const char c = node.Text[i];
                if (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '(' ||
                    c == ')' || c == '"' || c == ';') { return false; }
            }
            out.Append(node.Text);
            return true;
        }
    };
}  // namespace ASL::Formats
#endif
