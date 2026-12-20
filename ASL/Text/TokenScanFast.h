// ============================================================================
//  ASL/Text/TokenScanFast.h
//  轻量词法扫描游标：标识符/数字/字符串/单字符运算符零拷贝切分
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  配置表达式、简单脚本与查询语言只需要将文本切成若干粗粒度 token，
//  完整编译器前端过重。本文件提供无分配 Next 游标：跳过 ASCII 空白后
//  识别标识符（字母/_/$ 开头）、十进制数字（含小数与指数）、引号字符串
//  （处理反斜杠转义，未闭合归为 Unknown）与单字节运算符，视图指向原文本。
// ============================================================================
#ifndef ASL_TEXT_TOKENSCANFAST_H
#define ASL_TEXT_TOKENSCANFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>粗粒度词法单元类别。</summary>
    enum class TokenScanKind : UInt8
    {
        /// <summary>输入结束标记。</summary>
        End = 0,
        /// <summary>标识符或关键字。</summary>
        Identifier = 1,
        /// <summary>十进制数字字面量。</summary>
        Number = 2,
        /// <summary>单引号或双引号字符串（含引号）。</summary>
        String = 3,
        /// <summary>单个运算符或标点字符。</summary>
        Operator = 4,
        /// <summary>无法识别的片段（如未闭合字符串）。</summary>
        Unknown = 5
    };

    /// <summary>扫描得到的词法单元视图。</summary>
    struct TokenScanToken
    {
        /// <summary>token 文本（未闭合字符串为剩余输入）。</summary>
        StringView Text;
        /// <summary>token 类别；输入结束时为 End。</summary>
        TokenScanKind Kind = TokenScanKind::End;
    };

    /// <summary>零拷贝词法扫描工具。</summary>
    class TokenScanFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TokenScanFast() = delete;

        /// <summary>读取下一个 token。</summary>
        /// <param name="text">完整源文本。</param>
        /// <param name="offset">读写字节偏移，成功后推进到 token 末尾。</param>
        /// <param name="token">输出 token 视图与类别。</param>
        /// <returns>读到 token 返回 true；输入空白或结束时返回 false（token.Kind 为 End）。</returns>
        static bool Next(StringView text, SizeType& offset, TokenScanToken& token) noexcept
        {
            token.Text = StringView();
            token.Kind = TokenScanKind::End;
            const SizeType length = text.Length();
            SizeType pos = offset;
            while (pos < length && IsSpace(text[pos])) { ++pos; }
            if (pos >= length)
            {
                offset = length;
                return false;
            }
            const char first = text[pos];
            if (IsIdentifierStart(first))
            {
                const SizeType start = pos++;
                while (pos < length && IsIdentifierPart(text[pos])) { ++pos; }
                token.Text = text.SubView(start, pos - start);
                token.Kind = TokenScanKind::Identifier;
                offset = pos;
                return true;
            }
            if (first >= '0' && first <= '9')
            {
                const SizeType start = pos;
                while (pos < length && text[pos] >= '0' && text[pos] <= '9') { ++pos; }
                if (pos + 1 < length && text[pos] == '.' &&
                    text[pos + 1] >= '0' && text[pos + 1] <= '9')
                {
                    ++pos;
                    while (pos < length && text[pos] >= '0' && text[pos] <= '9') { ++pos; }
                }
                if (pos < length && (text[pos] == 'e' || text[pos] == 'E'))
                {
                    SizeType cursor = pos + 1;
                    if (cursor < length && (text[cursor] == '+' || text[cursor] == '-'))
                    {
                        ++cursor;
                    }
                    if (cursor < length && text[cursor] >= '0' && text[cursor] <= '9')
                    {
                        ++cursor;
                        while (cursor < length && text[cursor] >= '0' &&
                               text[cursor] <= '9')
                        {
                            ++cursor;
                        }
                        pos = cursor;
                    }
                }
                token.Text = text.SubView(start, pos - start);
                token.Kind = TokenScanKind::Number;
                offset = pos;
                return true;
            }
            if (first == '"' || first == '\'')
            {
                const char quote = first;
                const SizeType start = pos++;
                bool closed = false;
                while (pos < length)
                {
                    const char ch = text[pos++];
                    if (ch == '\\' && pos < length)
                    {
                        ++pos;
                        continue;
                    }
                    if (ch == quote)
                    {
                        closed = true;
                        break;
                    }
                }
                token.Text = text.SubView(start, pos - start);
                token.Kind = closed ? TokenScanKind::String : TokenScanKind::Unknown;
                offset = pos;
                return true;
            }
            ++pos;
            token.Text = text.SubView(pos - 1, 1);
            token.Kind = TokenScanKind::Operator;
            offset = pos;
            return true;
        }

    private:
        static bool IsSpace(char ch) noexcept
        {
            return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
        }

        static bool IsIdentifierStart(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                   ch == '_' || ch == '$';
        }

        static bool IsIdentifierPart(char ch) noexcept
        {
            return IsIdentifierStart(ch) || (ch >= '0' && ch <= '9');
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_TOKENSCANFAST_H
