// ============================================================================
//  ASL/Formats/Vdf.h
//  Valve VDF / KeyValues 文本读写（Steam 配置、appmanifest、libraryfolders）。
//
//    * 结构为"键 + 值"或"键 + { 子节点 }"，顶层可有多个条目；
//    * 支持双引号字符串、裸 token、`\"` `\\` `\n` `\t` `\r` 转义；
//    * 支持 `//` 行注释与 `/* */` 块注释；
//    * 结构不完整（缺值、缺 `}`、多余 `}`、字符串未闭合）返回 false 且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_VDF_H
#define ASL_FORMATS_VDF_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>VDF 节点（键值对或容器）。</summary>
    struct VdfNode
    {
        /// <summary>键名。</summary>
        String Key;
        /// <summary>值（容器节点为空）。</summary>
        String Value;
        /// <summary>是否是容器（带 `{ }`）。</summary>
        bool IsContainer = false;
        /// <summary>子节点。</summary>
        Collections::List<VdfNode> Children;

        /// <summary>按键查找第一个子节点。</summary>
        /// <param name="key">键名（区分大小写）。</param>
        /// <returns>子节点指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const VdfNode* Find(StringView key) const
        {
            const SizeType ChildrenCount = Children.Count();
            for (SizeType index = 0; index < ChildrenCount; ++index)
            {
                if (StringView(Children[index].Key) == key) { return &Children[index]; }
            }
            return nullptr;
        }

        /// <summary>取子节点的字符串值。</summary>
        /// <param name="key">键名。</param>
        /// <param name="fallback">不存在时的返回值。</param>
        /// <returns>值或 fallback。</returns>
        [[nodiscard]] String GetValue(StringView key, StringView fallback = StringView()) const
        {
            const VdfNode* child = Find(key);
            if (child == nullptr || child->IsContainer) { return String(fallback); }
            return child->Value;
        }

        /// <summary>递归统计节点数量（含自身，不含根）。</summary>
        /// <returns>节点数。</returns>
        [[nodiscard]] Int32 Count() const
        {
            Int32 total = 1;
            const SizeType ChildrenCount = Children.Count();
            for (SizeType index = 0; index < ChildrenCount; ++index)
            {
                total += Children[index].Count();
            }
            return total;
        }
    };

    /// <summary>一份 VDF 文档。</summary>
    struct VdfDocument
    {
        /// <summary>顶层节点。</summary>
        Collections::List<VdfNode> Nodes;

        /// <summary>按键查找第一个顶层节点。</summary>
        /// <param name="key">键名。</param>
        /// <returns>节点指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const VdfNode* Find(StringView key) const
        {
            const SizeType NodesCount = Nodes.Count();
            for (SizeType index = 0; index < NodesCount; ++index)
            {
                if (StringView(Nodes[index].Key) == key) { return &Nodes[index]; }
            }
            return nullptr;
        }

        /// <summary>递归统计所有节点数量。</summary>
        /// <returns>节点数。</returns>
        [[nodiscard]] Int32 Count() const
        {
            Int32 total = 0;
            const SizeType NodesCount = Nodes.Count();
            for (SizeType index = 0; index < NodesCount; ++index)
            {
                total += Nodes[index].Count();
            }
            return total;
        }
    };

    /// <summary>VDF 编解码器。</summary>
    class Vdf final
    {
    public:
        /// <summary>解析 VDF 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="document">输出文档；失败时保持不变。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, VdfDocument& document, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Collections::List<VdfNode> root;
            // 帧栈：当前正在填充的容器子节点列表
            Collections::List<Collections::List<VdfNode>*> frames;
            String pendingKey;
            SizeType position = 0;
            while (true)
            {
                const Token token = NextToken(text, position, error);
                if (token.Kind == TokenKind::End) { break; }
                if (token.Kind == TokenKind::Error) { return false; }
                if (token.Kind == TokenKind::Open)
                {
                    if (pendingKey.IsEmpty())
                    {
                        SetError(error, "缺少键");
                        return false;
                    }
                    Collections::List<VdfNode>* current =
                        frames.Count() == 0 ? &root : frames[frames.Count() - 1];
                    VdfNode node;
                    node.Key = pendingKey;
                    node.IsContainer = true;
                    current->PushBack(std::move(node));
                    VdfNode& stored = (*current)[current->Count() - 1];
                    frames.PushBack(&stored.Children);
                    pendingKey = String();
                    continue;
                }
                if (token.Kind == TokenKind::Close)
                {
                    if (frames.Count() == 0)
                    {
                        SetError(error, "多余的 '}'");
                        return false;
                    }
                    frames.RemoveAt(static_cast<Int32>(frames.Count()) - 1);
                    continue;
                }
                if (pendingKey.IsEmpty())
                {
                    pendingKey = token.Text;
                    continue;
                }
                Collections::List<VdfNode>* current =
                    frames.Count() == 0 ? &root : frames[frames.Count() - 1];
                VdfNode node;
                node.Key = pendingKey;
                node.Value = token.Text;
                current->PushBack(std::move(node));
                pendingKey = String();
            }
            if (!pendingKey.IsEmpty())
            {
                SetError(error, "键缺少值或容器");
                return false;
            }
            if (frames.Count() != 0)
            {
                SetError(error, "缺少 '}'");
                return false;
            }
            VdfDocument parsed;
            parsed.Nodes = std::move(root);
            document = std::move(parsed);
            return true;
        }

        /// <summary>生成 VDF 文本（Tab 缩进，末尾带换行）。</summary>
        /// <param name="document">文档。</param>
        /// <returns>VDF 文本。</returns>
        static String Write(const VdfDocument& document)
        {
            String text;
            for (SizeType index = 0; index < document.Nodes.Count(); ++index)
            {
                WriteNode(text, document.Nodes[index], 0);
            }
            return text;
        }

        /// <summary>转义字符串（反斜杠、双引号与控制字符）。</summary>
        /// <param name="value">原文。</param>
        /// <returns>转义文本。</returns>
        static String Escape(StringView value)
        {
            String result;
            for (SizeType index = 0; index < value.Length(); ++index)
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
        /// <summary>词法单元类型。</summary>
        enum class TokenKind : UInt8
        {
            /// <summary>字符串/裸 token。</summary>
            Text = 0,
            /// <summary>左花括号。</summary>
            Open = 1,
            /// <summary>右花括号。</summary>
            Close = 2,
            /// <summary>输入结束。</summary>
            End = 3,
            /// <summary>词法错误。</summary>
            Error = 4
        };

        /// <summary>词法单元。</summary>
        struct Token
        {
            /// <summary>类型。</summary>
            TokenKind Kind = TokenKind::End;
            /// <summary>文本内容。</summary>
            String Text;
        };

        /// <summary>设置错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">说明。</param>
        static void SetError(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
        }

        /// <summary>跳过分隔符、行注释与块注释。</summary>
        /// <param name="text">输入。</param>
        /// <param name="position">当前位置。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>遇到未闭合块注释返回 false。</returns>
        static bool SkipTrivia(StringView text, SizeType& position, String* error)
        {
            while (position < text.Length())
            {
                const char c = text.Data()[position];
                if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
                {
                    ++position;
                    continue;
                }
                if (c == '/' && position + 1 < text.Length())
                {
                    if (text.Data()[position + 1] == '/')
                    {
                        position += 2;
                        while (position < text.Length() && text.Data()[position] != '\n')
                        {
                            ++position;
                        }
                        continue;
                    }
                    if (text.Data()[position + 1] == '*')
                    {
                        position += 2;
                        bool closed = false;
                        while (position + 1 < text.Length())
                        {
                            if (text.Data()[position] == '*' &&
                                text.Data()[position + 1] == '/')
                            {
                                position += 2;
                                closed = true;
                                break;
                            }
                            ++position;
                        }
                        if (!closed)
                        {
                            SetError(error, "块注释未闭合");
                            return false;
                        }
                        continue;
                    }
                }
                break;
            }
            return true;
        }

        /// <summary>读取下一个词法单元。</summary>
        /// <param name="text">输入。</param>
        /// <param name="position">当前位置。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>词法单元。</returns>
        static Token NextToken(StringView text, SizeType& position, String* error)
        {
            Token token;
            if (!SkipTrivia(text, position, error))
            {
                token.Kind = TokenKind::Error;
                return token;
            }
            if (position >= text.Length()) { return token; }
            const char c = text.Data()[position];
            if (c == '{')
            {
                ++position;
                token.Kind = TokenKind::Open;
                return token;
            }
            if (c == '}')
            {
                ++position;
                token.Kind = TokenKind::Close;
                return token;
            }
            if (c == '"')
            {
                ++position;
                String value;
                bool closed = false;
                while (position < text.Length())
                {
                    const char current = text.Data()[position++];
                    if (current == '\\' && position < text.Length())
                    {
                        const char escaped = text.Data()[position++];
                        switch (escaped)
                        {
                            case 'n': value.PushBack('\n'); break;
                            case 'r': value.PushBack('\r'); break;
                            case 't': value.PushBack('\t'); break;
                            default: value.PushBack(escaped); break;
                        }
                        continue;
                    }
                    if (current == '"')
                    {
                        closed = true;
                        break;
                    }
                    value.PushBack(current);
                }
                if (!closed)
                {
                    SetError(error, "字符串未闭合");
                    token.Kind = TokenKind::Error;
                    return token;
                }
                token.Kind = TokenKind::Text;
                token.Text = std::move(value);
                return token;
            }
            // 裸 token：直到空白或结构字符
            SizeType start = position;
            while (position < text.Length())
            {
                const char current = text.Data()[position];
                if (current == ' ' || current == '\t' || current == '\r' ||
                    current == '\n' || current == '{' || current == '}')
                {
                    break;
                }
                ++position;
            }
            token.Kind = TokenKind::Text;
            token.Text = String(text.Data() + start, position - start);
            return token;
        }

        /// <summary>递归写出节点。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="node">节点。</param>
        /// <param name="depth">缩进深度。</param>
        static void WriteNode(String& text, const VdfNode& node, Int32 depth)
        {
            for (Int32 index = 0; index < depth; ++index) { text.PushBack('\t'); }
            text.PushBack('"');
            text.Append(Escape(StringView(node.Key)));
            text.PushBack('"');
            if (!node.IsContainer)
            {
                text.Append("\t\t\"");
                text.Append(Escape(StringView(node.Value)));
                text.PushBack('"');
                text.PushBack('\n');
                return;
            }
            text.Append("\n");
            for (Int32 index = 0; index < depth; ++index) { text.PushBack('\t'); }
            text.Append("{\n");
            for (SizeType index = 0; index < node.Children.Count(); ++index)
            {
                WriteNode(text, node.Children[index], depth + 1);
            }
            for (Int32 index = 0; index < depth; ++index) { text.PushBack('\t'); }
            text.Append("}\n");
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_VDF_H
