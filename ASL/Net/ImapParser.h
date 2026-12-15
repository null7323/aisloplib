#pragma once

// ============================================================================
//  ASL/Net/ImapParser.h
//  IMAP4rev1 响应解析：标签、原子、字符串、字面量、列表与 NIL
//
//  背景
//  --------------------------------------------------------------------------
//  IMAP 响应是「标签 + 若干 token + CRLF」的 S 表达式式文本，token 包括
//  atom、带引号字符串、{n}\r\n 字面量、括号列表、方括号响应码与 NIL。
//  本模块把一条响应解析成通用树，交给上层按命令解释；不实现 FETCH 字段
//  语义、状态机或连接管理。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 一次只解析一条响应；consumed 返回到 CRLF（含）的字节数；
//  * 字面量 `{n}\r\n` 后必须恰好有 n 字节，再继续解析同层 token；
//  * 括号/方括号必须配对，嵌套深度上限 64；
//  * NIL（大小写不敏感）解析为 Nil；纯数字 atom 标记为 Number；
//  * 引号字符串支持 \" 与 \\ 转义；其他反斜杠序列保留反斜杠后的字符；
//  * 不校验命令语义、标签格式或字面量之外的二进制安全（按字节处理）。
// ============================================================================

#include "../Core/Types.h"

#include <cctype>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Net
{
    /// <summary>IMAP token 类型。</summary>
    enum class ImapTokenType : UInt8
    {
        /// <summary>枚举值 <c>Atom</c>。</summary>
        Atom = 0,
        /// <summary>枚举值 <c>Number</c>。</summary>
        Number = 1,
        /// <summary>枚举值 <c>QuotedString</c>。</summary>
        QuotedString = 2,
        /// <summary>枚举值 <c>LiteralString</c>。</summary>
        LiteralString = 3,
        /// <summary>枚举值 <c>Nil</c>。</summary>
        Nil = 4,
        /// <summary>枚举值 <c>List</c>。</summary>
        List = 5,
        /// <summary>枚举值 <c>BracketGroup</c>。</summary>
        BracketGroup = 6
    };

    /// <summary>IMAP token。</summary>
    struct ImapToken final
    {
        /// <summary>类型。</summary>
        ImapTokenType Type = ImapTokenType::Atom;
        /// <summary>文本（列表为空）。</summary>
        std::string Text;
        /// <summary>子 token（列表/响应码）。</summary>
        std::vector<ImapToken> Children;
    };

    /// <summary>一条解析后的响应。</summary>
    struct ImapResponse final
    {
        /// <summary>标签（`*`、`+` 或命令标签）。</summary>
        std::string Tag;
        /// <summary>标签后的 token 序列。</summary>
        std::vector<ImapToken> Tokens;
    };

    /// <summary>IMAP 响应解析器。</summary>
    class ImapParser final
    {
    public:
        /// <summary>最大嵌套深度。</summary>
        static constexpr SizeType MaximumDepth = 64;

        /// <summary>构造 <c>ImapParser</c>：按参数初始化实例。</summary>
        ImapParser() = delete;

        /// <summary>解析一条响应；失败返回 false 且 response 不变。</summary>
        [[nodiscard]] static bool ParseResponse(const std::string& text,
                                                ImapResponse& response,
                                                SizeType& consumed)
        {
            ImapResponse result;
            consumed = 0;
            SizeType offset = 0;
            SkipSpaces(text, offset);
            const SizeType tagStart = offset;
            while (offset < text.size() && text[offset] != ' '
                   && text[offset] != '\r' && text[offset] != '\n')
            {
                ++offset;
            }
            if (offset == tagStart)
            {
                return false;
            }
            result.Tag = text.substr(tagStart, offset - tagStart);
            if (!ParseTokens(text, offset, result.Tokens, 0, false))
            {
                return false;
            }
            if (offset + 1 >= text.size() || text[offset] != '\r'
                || text[offset + 1] != '\n')
            {
                return false;
            }
            consumed = offset + 2;
            response = std::move(result);
            return true;
        }

    private:
        /// <summary>跳过空格与制表符。</summary>
        static void SkipSpaces(const std::string& text, SizeType& offset) noexcept
        {
            while (offset < text.size()
                   && (text[offset] == ' ' || text[offset] == '\t'))
            {
                ++offset;
            }
        }

        /// <summary>atom 终止字符。</summary>
        [[nodiscard]] static bool IsDelimiter(char character) noexcept
        {
            return character == ' ' || character == '\t' || character == '('
                   || character == ')' || character == '\r' || character == '\n'
                   || character == '"' || character == '{';
        }

        /// <summary>解析同层 token，直到 CRLF 或指定结束符。</summary>
        [[nodiscard]] static bool ParseTokens(const std::string& text,
                                              SizeType& offset,
                                              std::vector<ImapToken>& tokens,
                                              SizeType depth, bool nested)
        {
            if (depth > MaximumDepth)
            {
                return false;
            }
            for (;;)
            {
                SkipSpaces(text, offset);
                if (offset >= text.size())
                {
                    return !nested;
                }
                const char character = text[offset];
                if (character == '\r' || character == '\n')
                {
                    return !nested && character == '\r' && offset + 1 < text.size()
                           && text[offset + 1] == '\n';
                }
                if (character == ')')
                {
                    return nested;
                }
                ImapToken token;
                if (!ParseToken(text, offset, token, depth))
                {
                    return false;
                }
                tokens.push_back(std::move(token));            }
        }

        /// <summary>解析单个 token；bracketContent 时 atom 在 ']' 前停止。</summary>
        [[nodiscard]] static bool ParseToken(const std::string& text,
                                             SizeType& offset, ImapToken& token,
                                             SizeType depth,
                                             bool bracketContent = false)
        {
            if (depth > MaximumDepth)
            {
                return false;
            }
            const char character = text[offset];
            if (character == '(')
            {
                ++offset;
                token.Type = ImapTokenType::List;
                if (!ParseTokens(text, offset, token.Children, depth + 1, true))
                {
                    return false;
                }
                if (offset >= text.size() || text[offset] != ')')
                {
                    return false;
                }
                ++offset;
                return true;
            }
            if (character == '[')
            {
                ++offset;
                token.Type = ImapTokenType::BracketGroup;
                while (offset < text.size())
                {
                    SkipSpaces(text, offset);
                    if (offset >= text.size())
                    {
                        return false;
                    }
                    if (text[offset] == ']')
                    {
                        ++offset;
                        return true;
                    }
                    ImapToken child;
                    if (!ParseToken(text, offset, child, depth + 1, true))
                    {
                        return false;
                    }
                    token.Children.push_back(std::move(child));
                }
                return false;
            }
            if (character == '"')
            {
                ++offset;
                token.Type = ImapTokenType::QuotedString;
                while (offset < text.size())
                {
                    const char current = text[offset++];
                    if (current == '\\' && offset < text.size())
                    {
                        token.Text.push_back(text[offset++]);
                    }
                    else if (current == '"')
                    {
                        return true;
                    }
                    else if (current == '\r' || current == '\n')
                    {
                        return false;
                    }
                    else
                    {
                        token.Text.push_back(current);
                    }
                }
                return false;
            }
            if (character == '{')
            {
                SizeType scan = offset + 1;
                SizeType length = 0;
                if (scan >= text.size() || text[scan] < '0' || text[scan] > '9')
                {
                    return false;
                }
                while (scan < text.size() && text[scan] >= '0'
                       && text[scan] <= '9')
                {
                    length = length * 10
                             + static_cast<SizeType>(text[scan] - '0');
                    if (length > 0x7FFFFFFF)
                    {
                        return false;
                    }
                    ++scan;
                }
                if (scan >= text.size() || text[scan] != '}')
                {
                    return false;
                }
                ++scan;
                if (scan + 1 >= text.size() || text[scan] != '\r'
                    || text[scan + 1] != '\n')
                {
                    return false;
                }
                scan += 2;
                if (length > text.size() - scan)
                {
                    return false;
                }
                token.Type = ImapTokenType::LiteralString;
                token.Text.assign(text, scan, length);
                offset = scan + length;
                return true;
            }
            const SizeType start = offset;
            while (offset < text.size() && !IsDelimiter(text[offset])
                   && !(bracketContent && text[offset] == ']'))
            {
                ++offset;
            }
            if (offset == start)
            {
                return false;
            }
            token.Text = text.substr(start, offset - start);
            if (token.Text.size() == 3
                && (token.Text[0] == 'N' || token.Text[0] == 'n')
                && (token.Text[1] == 'I' || token.Text[1] == 'i')
                && (token.Text[2] == 'L' || token.Text[2] == 'l'))
            {
                token.Type = ImapTokenType::Nil;
                return true;
            }
            bool numeric = !token.Text.empty();
            for (const char digit : token.Text)
            {
                if (digit < '0' || digit > '9')
                {
                    numeric = false;
                    break;
                }
            }
            token.Type = numeric ? ImapTokenType::Number : ImapTokenType::Atom;
            return true;
        }
    };
}  // namespace ASL::Net
