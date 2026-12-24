#pragma once

// ============================================================================
//  ASL/CodeDom/CodeFormatter.h
//  C 风格代码的确定性格式化器（基于 Lexer 的 token 流）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  CodeDom 下已有词法分析、预处理、代码生成，但生成物与手写代码的风格往往
//  不一致：生成器输出紧凑单行，人工编辑后缩进又会被打乱。发布前统一跑一遍
//  格式化，可以让 diff 只反映语义变化。这里实现一份不依赖 AST 的 token 级
//  格式化器：不做语义分析，因而对任意残缺代码也能工作。
//
//  规则
//  --------------------------------------------------------------------------
//  * 缩进：按花括号块深度重排，宽度由 IndentWidth 指定；
//  * 大括号：Allman（另起一行）或 K&R（同行尾随）；
//  * 语句：顶层分号后换行；for/while 头内的分号不换行（括号深度跟踪）；
//  * 初始化列表：`= { ... }`、`( { ... } )` 等上下文保持内联，不展开成块；
//  * 空白：源码中相邻的两个 token（无空白）保持相邻，因此 `++`、`->`、
//    `::`、`<<` 不会被拆开而改变语义；源码中有空白的折叠为一个空格；
//  * 注释：行注释单独成行或留在行尾；块注释原样保留（内部换行不重排）；
//  * 预处理行：以 `#` 开头的整行原样复制（不做宏展开、不重排参数）；
//  * 空行：最多保留 MaxBlankLines 行连续空行；
//  * 输出末尾恰有一个换行（非空输入）。
//
//  已知边界
//  --------------------------------------------------------------------------
//  * Lexer 只识别单字符标点，本格式化器依赖「相邻保持相邻」保证 `::` 等不拆分；
//  * switch 的 case 标签不强制换行，标签后的语句与标签同行输出；
//  * 块注释内部行的缩进保持原样；
//  * 反斜杠续行的预处理指令只复制首行，续行会按普通代码处理。
// ============================================================================

#include "Lexer.h"
#include "../String.h"

#include <vector>

namespace ASL::CodeDom
{
    /// <summary>大括号风格。</summary>
    enum class CodeBraceStyle : UInt8
    {
        /// <summary>左大括号另起一行。</summary>
        Allman = 0,
        /// <summary>左大括号跟在语句末尾。</summary>
        Knr = 1
    };

    /// <summary>格式化选项。</summary>
    struct CodeFormatterOptions final
    {
        /// <summary>每级缩进空格数。</summary>
        UInt32 IndentWidth = 4;
        /// <summary>大括号风格。</summary>
        CodeBraceStyle BraceStyle = CodeBraceStyle::Allman;
        /// <summary>连续空行最多保留几行（0 表示删除所有空行）。</summary>
        UInt32 MaxBlankLines = 1;
        /// <summary>逗号后是否补一个空格。</summary>
        bool SpaceAfterComma = true;
    };

    /// <summary>确定性代码格式化器。</summary>
    class CodeFormatter final
    {
    private:
        /// <summary>token 文本是否以指定前缀开头。</summary>
        [[nodiscard]] static bool StartsWith(StringView text, StringView prefix) noexcept
        {
            if (text.Length() < prefix.Length())
            {
                return false;
            }
            const SizeType prefixLength = prefix.Length();
            for (SizeType i = 0; i < prefixLength; ++i)
            {
                if (text[i] != prefix[i])
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>取源码的某一行（1 起），去掉首尾空白与行尾回车。</summary>
        [[nodiscard]] static StringView SourceLine(StringView source, Int64 line) noexcept
        {
            SizeType begin = 0;
            Int64 current = 1;
            const SizeType length = source.Length();
            while (current < line && begin < length)
            {
                if (source[begin] == '\n')
                {
                    ++current;
                }
                ++begin;
            }
            if (current != line)
            {
                return StringView();
            }
            SizeType end = begin;
            while (end < length && source[end] != '\n')
            {
                ++end;
            }
            while (begin < end && (source[begin] == ' ' || source[begin] == '\t'))
            {
                ++begin;
            }
            while (end > begin && (source[end - 1] == ' ' || source[end - 1] == '\t'
                                   || source[end - 1] == '\r'))
            {
                --end;
            }
            return StringView(source.Data() + begin, end - begin);
        }

        /// <summary>token 文本内部的换行数。</summary>
        [[nodiscard]] static Int64 CountNewlines(StringView text) noexcept
        {
            Int64 count = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\n')
                {
                    ++count;
                }
            }
            return count;
        }

        /// <summary>是否初始化列表上下文（左大括号不展开为块）。</summary>
        [[nodiscard]] static bool IsInitializerBrace(const Token& previous, bool hasPrevious) noexcept
        {
            if (!hasPrevious)
            {
                return false;
            }
            const StringView text(previous.Text);
            if (text.Length() != 1)
            {
                return text == "return";
            }
            const char c = text[0];
            return c == '=' || c == '(' || c == '[' || c == ',' || c == '{';
        }

        /// <summary>是否需要抑制换行（闭合符号紧跟上一行）。</summary>
        [[nodiscard]] static bool JoinsPreviousLine(StringView text) noexcept
        {
            return text == ";" || text == "," || text == ")" || text == "]" || text == "}";
        }

        /// <summary>格式化主流程。</summary>
        [[nodiscard]] static String Run(StringView source, const CodeFormatterOptions& options)
        {
            String result;
            if (source.Length() == 0)
            {
                return result;
            }

            TokenStream stream(source);
            StringBuilder out;
            std::vector<bool> braceKinds;   // true = 块，false = 初始化列表
            std::vector<bool> doWhileBraces;   // 与 braceKinds 平行，记录 do 块
            Token previous;
            bool hasPrevious = false;
            bool hasOutput = false;
            bool atLineStart = true;
            bool pendingSpace = false;
            Int32 pendingNewlines = 0;
            Int32 indent = 0;
            Int32 parenDepth = 0;
            Int64 previousEndLine = 0;
            Int64 previousEndColumn = -1;

            const auto flushSeparators = [&](const Token& token)
            {
                if (pendingNewlines > 0 && hasOutput && !atLineStart)
                {
                    Int32 newlines = pendingNewlines;
                    if (options.MaxBlankLines > 0
                        && token.Line - previousEndLine > 1 && newlines == 1)
                    {
                        newlines += static_cast<Int32>(options.MaxBlankLines > 2 ? 2 : options.MaxBlankLines);
                    }
                    out.Append('\n', static_cast<SizeType>(newlines));
                    atLineStart = true;
                }
                else if (pendingSpace && !atLineStart)
                {
                    out.Append(' ');
                }
                pendingNewlines = 0;
                pendingSpace = false;
                if (atLineStart)
                {
                    const Int32 spaces = indent * static_cast<Int32>(options.IndentWidth);
                    if (spaces > 0)
                    {
                        out.Append(' ', static_cast<SizeType>(spaces));
                    }
                    atLineStart = false;
                }
            };

            const auto writeRaw = [&](StringView text)
            {
                out.Append(text);
                hasOutput = true;
                atLineStart = false;
            };

            const auto prepareSpacing = [&](const Token& token, bool allowSpace)
            {
                if (!allowSpace || !hasPrevious || atLineStart || pendingNewlines > 0)
                {
                    return;
                }
                const bool adjacent = (token.Line == previousEndLine)
                    && (token.Column == previousEndColumn);
                if (!adjacent)
                {
                    pendingSpace = true;
                }
            };

            const auto remember = [&](const Token& token)
            {
                previous = token;
                hasPrevious = true;
                const StringView text(token.Text);
                const Int64 embedded = CountNewlines(text);
                previousEndLine = token.Line + embedded;
                previousEndColumn = (embedded == 0)
                    ? token.Column + static_cast<Int64>(text.Length())
                    : -1;
            };

            for (;;)
            {
                Token token = stream.Consume();
                if (token.Kind == TokenKind::End)
                {
                    break;
                }
                const StringView text(token.Text);

                // 预处理指令：整行原样复制。
                if (text == "#" && (!hasPrevious || token.Line > previousEndLine))
                {
                    if (pendingNewlines == 0 && !atLineStart)
                    {
                        pendingNewlines = 1;
                    }
                    pendingSpace = false;
                    if (pendingNewlines > 0 && hasOutput && !atLineStart)
                    {
                        Int32 newlines = pendingNewlines;
                        if (options.MaxBlankLines > 0
                            && token.Line - previousEndLine > 1)
                        {
                            newlines += static_cast<Int32>(options.MaxBlankLines > 2 ? 2 : options.MaxBlankLines);
                        }
                        out.Append('\n', static_cast<SizeType>(newlines));
                    }
                    pendingNewlines = 0;
                    atLineStart = true;
                    writeRaw(SourceLine(source, token.Line));
                    // 跳过同一逻辑行上的其余 token（其文本已包含在原始行中）。
                    while (stream.Peek().Kind != TokenKind::End && stream.Peek().Line == token.Line)
                    {
                        (void)stream.Consume();
                    }
                    previousEndLine = token.Line;
                    hasPrevious = false;
                    pendingNewlines = 1;
                    continue;
                }

                if (text == "{")
                {
                    if (IsInitializerBrace(previous, hasPrevious))
                    {
                        prepareSpacing(token, true);
                        flushSeparators(token);
                        writeRaw(text);
                        braceKinds.push_back(false);
                        doWhileBraces.push_back(false);
                    }
                    else
                    {
                        if (options.BraceStyle == CodeBraceStyle::Allman)
                        {
                            pendingNewlines = 1;
                            pendingSpace = false;
                        }
                        else if (hasPrevious && !atLineStart && pendingNewlines == 0)
                        {
                            // K&R：无论源码是否有空格，块大括号前统一补一个空格。
                            pendingSpace = true;
                        }
                        flushSeparators(token);
                        writeRaw(text);
                        braceKinds.push_back(true);
                        doWhileBraces.push_back(hasPrevious
                            && StringView(previous.Text) == "do");
                        ++indent;
                        pendingNewlines = 1;
                    }
                    remember(token);
                    continue;
                }

                if (text == "}")
                {
                    const bool block = braceKinds.empty() || braceKinds.back();
                    const bool isDoWhile = !doWhileBraces.empty() && doWhileBraces.back();
                    if (!braceKinds.empty())
                    {
                        braceKinds.pop_back();
                    }
                    if (!doWhileBraces.empty())
                    {
                        doWhileBraces.pop_back();
                    }
                    if (block)
                    {
                        if (indent > 0)
                        {
                            --indent;
                        }
                        pendingNewlines = 1;
                        pendingSpace = false;
                        flushSeparators(token);
                        writeRaw(text);
                        const Token& next = stream.Peek();
                        if (next.Kind != TokenKind::End)
                        {
                            const StringView nextText(next.Text);
                            if (nextText == "else" || nextText == "catch")
                            {
                                if (options.BraceStyle == CodeBraceStyle::Knr)
                                {
                                    pendingSpace = true;
                                }
                                else
                                {
                                    pendingNewlines = 1;
                                }
                            }
                            else if (nextText == "while" && isDoWhile)
                            {
                                pendingSpace = true;
                            }
                            else if (!JoinsPreviousLine(nextText))
                            {
                                pendingNewlines = 1;
                            }
                        }
                    }
                    else
                    {
                        flushSeparators(token);
                        writeRaw(text);
                    }
                    remember(token);
                    continue;
                }

                if (JoinsPreviousLine(text) && pendingNewlines > 0
                    && hasPrevious && StringView(previous.Text) == "}")
                {
                    pendingNewlines = 0;
                    pendingSpace = false;
                }

                prepareSpacing(token, !JoinsPreviousLine(text));

                if (text == ";")
                {
                    flushSeparators(token);
                    writeRaw(text);
                    if (parenDepth == 0)
                    {
                        pendingNewlines = 1;
                    }
                    else
                    {
                        pendingSpace = true;
                    }
                    remember(token);
                    continue;
                }

                if (text == ",")
                {
                    flushSeparators(token);
                    writeRaw(text);
                    if (options.SpaceAfterComma)
                    {
                        pendingSpace = true;
                    }
                    remember(token);
                    continue;
                }

                if (text == "(" || text == "[")
                {
                    flushSeparators(token);
                    writeRaw(text);
                    ++parenDepth;
                    remember(token);
                    continue;
                }

                if (text == ")" || text == "]")
                {
                    flushSeparators(token);
                    writeRaw(text);
                    if (parenDepth > 0)
                    {
                        --parenDepth;
                    }
                    remember(token);
                    continue;
                }

                if (token.Kind == TokenKind::Comment)
                {
                    const bool lineComment = StartsWith(text, StringView("//"));
                    const bool trailing = hasPrevious && token.Line == previousEndLine;
                    if (trailing && !atLineStart)
                    {
                        // 行尾注释：取消语句换行，改为一个空格后接注释。
                        if (pendingNewlines > 0)
                        {
                            pendingNewlines = 0;
                        }
                        pendingSpace = true;
                    }
                    flushSeparators(token);
                    writeRaw(text);
                    remember(token);
                    if (lineComment)
                    {
                        pendingNewlines = 1;
                    }
                    else
                    {
                        const Token& next = stream.Peek();
                        if (next.Kind != TokenKind::End && next.Line > previousEndLine)
                        {
                            pendingNewlines = 1;
                        }
                        else
                        {
                            pendingSpace = true;
                        }
                    }
                    continue;
                }

                // 普通 token：标识符、数字、字符串、单字符运算符等。
                flushSeparators(token);
                writeRaw(text);
                remember(token);
            }

            if (hasOutput)
            {
                out.Append('\n');
            }
            return out.ToString();
        }

    public:
        /// <summary>格式化一段 C 风格源码。</summary>
        /// <param name="source">源码文本。</param>
        /// <param name="options">格式选项。</param>
        /// <returns>格式化后的文本；空输入返回空串。</returns>
        [[nodiscard]] static String Format(StringView source,
                                           const CodeFormatterOptions& options = CodeFormatterOptions{})
        {
            return Run(source, options);
        }
    };
}  // namespace ASL::CodeDom
