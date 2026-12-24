#pragma once

// ============================================================================
//  ASL/Formats/LdapFilter.h
//  LDAP 搜索过滤器（RFC 4515）解析与写出
//
//  支持：&/|/! 复合、= / >= / <=、=* 存在、子串 '*'、可扩展匹配。
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法节点返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>LDAP 过滤器节点类型。</summary>
    enum class LdapFilterType
    {
        /// <summary>逻辑与（&amp;）。</summary>
        And,
        /// <summary>逻辑或（|）。</summary>
        Or,
        /// <summary>逻辑非（!）。</summary>
        Not,
        /// <summary>相等匹配（=）。</summary>
        Equality,
        /// <summary>大于等于（&gt;=）。</summary>
        GreaterOrEqual,
        /// <summary>小于等于（&lt;=）。</summary>
        LessOrEqual,
        /// <summary>属性存在（=*）。</summary>
        Present,
        /// <summary>子串匹配（含 *）。</summary>
        Substring,
        /// <summary>可扩展匹配（:=）。</summary>
        Extensible
    };

    /// <summary>LDAP 过滤器语法树节点。</summary>
    struct LdapNode
    {
        /// <summary>节点类型。</summary>
        LdapFilterType Type = LdapFilterType::Present;
        /// <summary>属性描述（可为空，用于可扩展匹配）。</summary>
        String Attribute;
        /// <summary>完整断言值或相等值。</summary>
        String Value;
        /// <summary>子串起始部分。</summary>
        String Initial;
        /// <summary>子串中间部分列表。</summary>
        Collections::List<String> Any;
        /// <summary>子串结尾部分。</summary>
        String Final;
        /// <summary>可扩展匹配 DN 属性列表。</summary>
        String DnAttributes;
        /// <summary>子节点（And/Or/Not）。</summary>
        Collections::List<LdapNode> Children;
    };

    /// <summary>LDAP 过滤器编解码器。</summary>
    class LdapFilter final
    {
    public:
        /// <summary>解析 RFC 4515 过滤器文本；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, LdapNode& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            SizeType offset = 0;
            LdapNode parsed;
            if (!ParseNode(input, offset, parsed, error, 0)) { return false; }
            if (offset != input.Length()) { return Fail(error, "trailing characters"); }
            output = std::move(parsed);
            return true;
        }

        /// <summary>写出 RFC 4515 过滤器文本；非法节点返回空串。</summary>
        [[nodiscard]] static String Write(const LdapNode& node)
        {
            String output;
            if (!WriteNode(node, output, 0)) { return String(); }
            return output;
        }

    private:
        static constexpr SizeType MaxDepth = 64;

        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static bool ParseNode(StringView input, SizeType& offset,
                                            LdapNode& output, String* error,
                                            SizeType depth)
        {
            if (depth > MaxDepth) { return Fail(error, "nesting too deep"); }
            if (offset >= input.Length() || input[offset] != '(')
            {
                return Fail(error, "expected '('");
            }
            ++offset;
            LdapNode node;
            if (offset < input.Length() && (input[offset] == '&' || input[offset] == '|'))
            {
                const bool isAnd = input[offset++] == '&';
                node.Type = isAnd ? LdapFilterType::And : LdapFilterType::Or;
                if (!ParseList(input, offset, node, error, depth)) { return false; }
            }
            else if (offset < input.Length() && input[offset] == '!')
            {
                ++offset;
                node.Type = LdapFilterType::Not;
                LdapNode child;
                if (!ParseNode(input, offset, child, error, depth + 1))
                {
                    return false;
                }
                node.Children.PushBack(std::move(child));
            }
            else if (!ParseItem(input, offset, node, error))
            {
                return false;
            }
            if (offset >= input.Length() || input[offset] != ')')
            {
                return Fail(error, "expected ')'");
            }
            ++offset;
            output = std::move(node);
            return true;
        }

        [[nodiscard]] static bool ParseList(StringView input, SizeType& offset,
                                            LdapNode& parent, String* error,
                                            SizeType depth)
        {
            for (;;)
            {
                if (offset >= input.Length()) { return Fail(error, "unclosed compound"); }
                if (input[offset] == ')')
                {
                    return parent.Children.Count() > 0
                        ? true : Fail(error, "empty compound filter");
                }
                LdapNode child;
                if (!ParseNode(input, offset, child, error, depth + 1)) { return false; }
                parent.Children.PushBack(std::move(child));
            }
        }

        [[nodiscard]] static bool ParseItem(StringView input, SizeType& offset,
                                            LdapNode& node, String* error)
        {
            const SizeType start = offset;
            const SizeType inputLength = input.Length();
            while (offset < inputLength)
            {
                const char ch = input[offset];
                if (ch == '=' || ch == ')' || ch == '(' || ch == '*' || ch == '<' ||
                    ch == '>' || ch == ':')
                {
                    break;
                }
                if (ch >= 0 && ch <= 0x20) { return Fail(error, "invalid attribute char"); }
                ++offset;
            }
            if (offset == start && (offset >= input.Length() || input[offset] != ':'))
            {
                return Fail(error, "missing attribute");
            }
            node.Attribute = String(input.SubView(start, offset - start));
            if (offset >= input.Length()) { return Fail(error, "unclosed filter"); }
            if (input[offset] == ':')
            {
                const SizeType dnStart = ++offset;
                while (offset < input.Length() && input[offset] != ':') { ++offset; }
                if (offset >= input.Length()) { return Fail(error, "missing ':='"); }
                node.DnAttributes = String(input.SubView(dnStart, offset - dnStart));
                ++offset;
                if (offset >= input.Length() || input[offset] != '=')
                {
                    return Fail(error, "missing ':='");
                }
                ++offset;
                node.Type = LdapFilterType::Extensible;
                node.Value = ReadValue(input, offset);
                return true;
            }
            if (input[offset] == '>')
            {
                if (offset + 1 >= input.Length() || input[offset + 1] != '=')
                {
                    return Fail(error, "expected >=");
                }
                offset += 2;
                node.Type = LdapFilterType::GreaterOrEqual;
                node.Value = ReadValue(input, offset);
                return !node.Value.IsEmpty();
            }
            if (input[offset] == '<')
            {
                if (offset + 1 >= input.Length() || input[offset + 1] != '=')
                {
                    return Fail(error, "expected <=");
                }
                offset += 2;
                node.Type = LdapFilterType::LessOrEqual;
                node.Value = ReadValue(input, offset);
                return !node.Value.IsEmpty();
            }
            if (input[offset] != '=') { return Fail(error, "expected '='"); }
            ++offset;
            const SizeType valueStart = offset;
            node.Value = ReadValue(input, offset);
            const SizeType star = node.Value.IndexOf('*');
            if (star == InvalidIndex)
            {
                node.Type = LdapFilterType::Equality;
                return !node.Value.IsEmpty() || valueStart == offset;
            }
            if (node.Value == String("*"))
            {
                node.Type = LdapFilterType::Present;
                return true;
            }
            node.Type = LdapFilterType::Substring;
            if (star > 0) { node.Initial = node.Value.SubString(0, star); }
            SizeType cursor = star + 1;
            while (cursor < node.Value.Length())
            {
                const SizeType next = node.Value.IndexOf('*', cursor);
                if (next == InvalidIndex)
                {
                    node.Final = node.Value.SubString(cursor);
                    break;
                }
                if (next > cursor) { node.Any.PushBack(node.Value.SubString(cursor, next - cursor)); }
                cursor = next + 1;
            }
            return true;
        }

        [[nodiscard]] static String ReadValue(StringView input, SizeType& offset)
        {
            String value;
            while (offset < input.Length() && input[offset] != ')')
            {
                if (input[offset] == '\\' && offset + 2 < input.Length())
                {
                    const int hi = HexDigit(input[offset + 1]);
                    const int lo = HexDigit(input[offset + 2]);
                    if (hi >= 0 && lo >= 0)
                    {
                        value.PushBack(static_cast<char>((hi << 4) | lo));
                        offset += 3;
                        continue;
                    }
                }
                value.PushBack(input[offset++]);
            }
            return value;
        }

        [[nodiscard]] static int HexDigit(char ch)
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return 10 + (ch - 'a'); }
            if (ch >= 'A' && ch <= 'F') { return 10 + (ch - 'A'); }
            return -1;
        }

        [[nodiscard]] static bool WriteNode(const LdapNode& node, String& output,
                                            SizeType depth)
        {
            if (depth > MaxDepth) { return false; }
            output.PushBack('(');
            switch (node.Type)
            {
            case LdapFilterType::And:
            case LdapFilterType::Or:
                output.PushBack(node.Type == LdapFilterType::And ? '&' : '|');
                if (node.Children.IsEmpty()) { return false; }
                for (SizeType i = 0; i < node.Children.Count(); ++i)
                {
                    if (!WriteNode(node.Children[i], output, depth + 1)) { return false; }
                }
                break;
            case LdapFilterType::Not:
                output.PushBack('!');
                if (node.Children.Count() != 1 ||
                    !WriteNode(node.Children[0], output, depth + 1))
                {
                    return false;
                }
                break;
            case LdapFilterType::Equality:
            case LdapFilterType::GreaterOrEqual:
            case LdapFilterType::LessOrEqual:
            case LdapFilterType::Present:
            case LdapFilterType::Substring:
                if (node.Attribute.IsEmpty()) { return false; }
                output.Append(node.Attribute);
                output.PushBack('=');
                output.Append(node.Value);
                break;
            case LdapFilterType::Extensible:
                output.Append(node.Attribute);
                output.PushBack(':');
                output.Append(node.DnAttributes);
                output.Append(String(":="));
                output.Append(node.Value);
                break;
            default:
                return false;
            }
            output.PushBack(')');
            return true;
        }
    };
}  // namespace ASL::Formats
