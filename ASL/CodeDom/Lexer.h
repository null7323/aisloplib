#pragma once

// ============================================================================
//  ASL/CodeDom/Lexer.h
//  通用词法分析底座：Token / Lexer / TokenStream
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  代码生成器、配置 DSL、小型编译器前端都要先把文本切成 token。这里提供一份
//  确定性、零外部依赖的实现：行列从 1 起、制表符按 1 列计，注释作为 token
//  保留（生成器可据此保留注释），非法字符不抛异常而是产出 Invalid token。
//
//  词法规则
//  * 标识符：[A-Za-z_][A-Za-z0-9_]*
//  * 数字：十进制整数，可带一个小数点与后续数字；
//  * 字符串：双引号包围，支持反斜杠转义；未闭合产出 Invalid；
//  * 注释：// 到行尾、/* ... */ 跨行，均产出 Comment；
//  * 标点：单个字符 { } ( ) [ ] ; , . : = + - * / < > ! & | ? ~ % ^；
//  * 其他字符产出 Invalid；输入结束产出 End。
//
//  边界
//  --------------------------------------------------------------------------
//  空输入直接产出 End(1,1)；TokenStream 越过 End 后重复返回 End，不越界。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <vector>

namespace ASL::CodeDom
{
    /// <summary>词法单元种类。</summary>
    enum class TokenKind : UInt8
    {
        /// <summary>标识符。</summary>
        Identifier = 1,
        /// <summary>数字字面量。</summary>
        Number = 2,
        /// <summary>字符串字面量（含引号）。</summary>
        String = 3,
        /// <summary>单字符标点。</summary>
        Punctuator = 4,
        /// <summary>注释原文。</summary>
        Comment = 5,
        /// <summary>无法归类的字符或未闭合字符串。</summary>
        Invalid = 6,
        /// <summary>输入结束。</summary>
        End = 7
    };

    /// <summary>带源码位置的词法单元。</summary>
    struct Token
    {
        /// <summary>种类。</summary>
        TokenKind Kind = TokenKind::End;
        /// <summary>原文。</summary>
        String Text;
        /// <summary>起始行（从 1 起）。</summary>
        Int64 Line = 1;
        /// <summary>起始列（从 1 起）。</summary>
        Int64 Column = 1;
    };

    /// <summary>增量词法分析器。</summary>
    class Lexer final
    {
    private:
        /// <summary>源码。</summary>
        StringView source_;
        /// <summary>当前字符下标。</summary>
        SizeType position_ = 0;
        /// <summary>当前行。</summary>
        Int64 line_ = 1;
        /// <summary>当前列。</summary>
        Int64 column_ = 1;

        /// <summary>消费 count 个字符并更新行列。</summary>
        void Advance(SizeType count) noexcept
        {
            for (SizeType i = 0; i < count && position_ < source_.Length(); ++i)
            {
                if (source_[position_] == '\n')
                {
                    ++line_;
                    column_ = 1;
                }
                else
                {
                    ++column_;
                }
                ++position_;
            }
        }

        /// <summary>是否标识符首字符。</summary>
        [[nodiscard]] static bool IsIdentifierStart(char c) noexcept
        {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
        }

        /// <summary>是否标识符后续字符。</summary>
        [[nodiscard]] static bool IsIdentifierPart(char c) noexcept
        {
            return IsIdentifierStart(c) || (c >= '0' && c <= '9');
        }

        /// <summary>是否标点。</summary>
        [[nodiscard]] static bool IsPunctuation(char c) noexcept
        {
            switch (c)
            {
            case '{': case '}': case '(': case ')': case '[': case ']':
            case ';': case ',': case '.': case ':': case '=': case '+':
            case '-': case '*': case '/': case '<': case '>': case '!':
            case '&': case '|': case '?': case '~': case '%': case '^':
                return true;
            default:
                return false;
            }
        }

    public:
        /// <summary>构造。</summary>
        explicit Lexer(StringView source) noexcept
            : source_(source)
        {
        }

        /// <summary>下一个 token（不含换行空白）。</summary>
        [[nodiscard]] Token Next() noexcept
        {
            const SizeType length = source_.Length();
            while (position_ < length)
            {
                const char c = source_[position_];
                if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
                {
                    Advance(1);
                    continue;
                }
                break;
            }
            Token token;
            token.Line = line_;
            token.Column = column_;
            if (position_ >= length)
            {
                token.Kind = TokenKind::End;
                return token;
            }
            const char c = source_[position_];
            const SizeType start = position_;

            if (IsIdentifierStart(c))
            {
                SizeType end = position_ + 1;
                while (end < length && IsIdentifierPart(source_[end])) { ++end; }
                token.Kind = TokenKind::Identifier;
                token.Text = String(source_.Data() + start, end - start);
                Advance(end - start);
                return token;
            }
            if (c >= '0' && c <= '9')
            {
                SizeType end = position_ + 1;
                while (end < length && source_[end] >= '0' && source_[end] <= '9') { ++end; }
                if (end + 1 < length && source_[end] == '.'
                    && source_[end + 1] >= '0' && source_[end + 1] <= '9')
                {
                    ++end;
                    while (end < length && source_[end] >= '0' && source_[end] <= '9') { ++end; }
                }
                token.Kind = TokenKind::Number;
                token.Text = String(source_.Data() + start, end - start);
                Advance(end - start);
                return token;
            }
            if (c == '"')
            {
                SizeType end = position_ + 1;
                bool terminated = false;
                while (end < length)
                {
                    if (source_[end] == '\\' && end + 1 < length)
                    {
                        end += 2;
                        continue;
                    }
                    if (source_[end] == '"')
                    {
                        ++end;
                        terminated = true;
                        break;
                    }
                    ++end;
                }
                token.Kind = terminated ? TokenKind::String : TokenKind::Invalid;
                token.Text = String(source_.Data() + start, end - start);
                Advance(end - start);
                return token;
            }
            if (c == '/' && position_ + 1 < length && source_[position_ + 1] == '/')
            {
                SizeType end = position_ + 2;
                while (end < length && source_[end] != '\n') { ++end; }
                token.Kind = TokenKind::Comment;
                token.Text = String(source_.Data() + start, end - start);
                Advance(end - start);
                return token;
            }
            if (c == '/' && position_ + 1 < length && source_[position_ + 1] == '*')
            {
                SizeType end = position_ + 2;
                while (end + 1 < length && !(source_[end] == '*' && source_[end + 1] == '/'))
                {
                    ++end;
                }
                if (end + 1 < length) { end += 2; }
                else { end = length; }
                token.Kind = TokenKind::Comment;
                token.Text = String(source_.Data() + start, end - start);
                Advance(end - start);
                return token;
            }
            token.Kind = IsPunctuation(c) ? TokenKind::Punctuator : TokenKind::Invalid;
            token.Text = String(source_.Data() + start, 1);
            Advance(1);
            return token;
        }

        /// <summary>当前字符下标。</summary>
        [[nodiscard]] SizeType Position() const noexcept { return position_; }
    };

    /// <summary>一次性 token 序列，提供前瞻与期望匹配。</summary>
    class TokenStream final
    {
    private:
        /// <summary>全部 token（末位是 End）。</summary>
        std::vector<Token> tokens_;
        /// <summary>当前读取位置。</summary>
        SizeType position_ = 0;

    public:
        /// <summary>构造时完成整段词法分析。</summary>
        explicit TokenStream(StringView source)
        {
            Lexer lexer(source);
            for (;;)
            {
                Token token = lexer.Next();
                const bool finished = (token.Kind == TokenKind::End);
                tokens_.push_back(std::move(token));
                if (finished) { break; }
            }
        }

        /// <summary>前瞻第 offset 个 token；越界返回 End。</summary>
        [[nodiscard]] const Token& Peek(SizeType offset = 0) const noexcept
        {
            const SizeType index = position_ + offset;
            return (index < tokens_.size()) ? tokens_[index] : tokens_.back();
        }

        /// <summary>消费一个 token；越过 End 后重复返回 End。</summary>
        [[nodiscard]] Token Consume() noexcept
        {
            Token result = Peek();
            if (position_ + 1 < tokens_.size()) { ++position_; }
            return result;
        }

        /// <summary>当前 token 是否为指定种类。</summary>
        [[nodiscard]] bool Is(TokenKind kind) const noexcept { return Peek().Kind == kind; }

        /// <summary>当前 token 文本是否等于 text。</summary>
        [[nodiscard]] bool IsText(StringView text) const noexcept
        {
            return Peek().Text == text;
        }

        /// <summary>匹配种类；成功则消费并写入 out。</summary>
        [[nodiscard]] bool Expect(TokenKind kind, Token& out) noexcept
        {
            if (!Is(kind)) { return false; }
            out = Consume();
            return true;
        }

        /// <summary>已消费的 token 数。</summary>
        [[nodiscard]] SizeType Position() const noexcept { return position_; }
    };
}  // namespace ASL::CodeDom
