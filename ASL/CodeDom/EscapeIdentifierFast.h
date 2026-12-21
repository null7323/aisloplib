// ============================================================================
//  ASL/CodeDom/EscapeIdentifierFast.h
//  多语言标识符转义：C# 关键字 @ 前缀、SQL 方括号、反引号配对与还原
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  代码生成器把动态名称写入 C#、SQL 或 MySQL 片段时必须回避关键字与
//  特殊字符。直接拼接会生成非法源码；本文件按目标语言规则写入转义形式
//  （SQL/反引号包裹并双写同名引号），并提供配对引用的还原入口，失败时
//  不改输出。
// ============================================================================
#ifndef ASL_CODEDOM_ESCAPEIDENTIFIERFAST_H
#define ASL_CODEDOM_ESCAPEIDENTIFIERFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>多语言代码标识符转义与还原工具。</summary>
    class EscapeIdentifierFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EscapeIdentifierFast() = delete;

        /// <summary>判断标识符是否为常见 C# 保留关键字。</summary>
        /// <param name="name">标识符。</param>
        /// <returns>命中关键字返回 true。</returns>
        [[nodiscard]] static bool IsCSharpKeyword(StringView name) noexcept
        {
            static const char* keywords[] = {
                "abstract", "as", "base", "bool", "break", "byte", "case",
                "catch", "char", "checked", "class", "const", "continue",
                "decimal", "default", "delegate", "do", "double", "else",
                "enum", "event", "explicit", "extern", "false", "finally",
                "fixed", "float", "for", "foreach", "goto", "if", "implicit",
                "in", "int", "interface", "internal", "is", "lock", "long",
                "namespace", "new", "null", "object", "operator", "out",
                "override", "params", "private", "protected", "public",
                "readonly", "ref", "return", "sbyte", "sealed", "short",
                "sizeof", "stackalloc", "static", "string", "struct", "switch",
                "this", "throw", "true", "try", "typeof", "uint", "ulong",
                "unchecked", "unsafe", "ushort", "using", "virtual", "void",
                "volatile", "while"
            };
            for (const char* word : keywords)
            {
                if (Equals(name, word)) { return true; }
            }
            return false;
        }

        /// <summary>按 C# 规则输出标识符（关键字或数字开头加 @）。</summary>
        /// <param name="name">原始标识符。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType EscapeCSharp(StringView name, String& output)
        {
            output.Clear();
            const bool prefix = IsCSharpKeyword(name) ||
                                (!name.IsEmpty() && name[0] >= '0' && name[0] <= '9');
            if (prefix) { output.PushBack('@'); }
            Append(output, name);
            return output.Length();
        }

        /// <summary>按 SQL Server 规则以 [ ] 包裹并双写 ]。</summary>
        /// <param name="name">原始标识符。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType EscapeSql(StringView name, String& output)
        {
            output.Clear();
            output.PushBack('[');
            for (SizeType i = 0; i < name.Length(); ++i)
            {
                if (name[i] == ']') { output.PushBack(']'); }
                output.PushBack(name[i]);
            }
            output.PushBack(']');
            return output.Length();
        }

        /// <summary>以反引号包裹并双写内部反引号（MySQL/TypeScript 风格）。</summary>
        /// <param name="name">原始标识符。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType EscapeBacktick(StringView name,
                                                       String& output)
        {
            output.Clear();
            output.PushBack('`');
            for (SizeType i = 0; i < name.Length(); ++i)
            {
                if (name[i] == '`') { output.PushBack('`'); }
                output.PushBack(name[i]);
            }
            output.PushBack('`');
            return output.Length();
        }

        /// <summary>还原成对引用并把双写引号合并为单个。</summary>
        /// <param name="quoted">已引用文本。</param>
        /// <param name="openQuote">起始引用字符。</param>
        /// <param name="closeQuote">结束引用字符；内部双写时同样使用该字符。</param>
        /// <param name="output">输出字符串，先清空后写入；未配对时保持不变。</param>
        /// <returns>配对合法返回 true；首尾引号不匹配返回 false。</returns>
        [[nodiscard]] static bool Unquote(StringView quoted, char openQuote,
                                            char closeQuote, String& output)
        {
            if (quoted.Length() < 2 || quoted[0] != openQuote ||
                quoted[quoted.Length() - 1] != closeQuote)
            {
                return false;
            }
            String decoded;
            for (SizeType i = 1; i + 1 < quoted.Length(); ++i)
            {
                if (quoted[i] == closeQuote)
                {
                    if (i + 2 >= quoted.Length() || quoted[i + 1] != closeQuote)
                    {
                        return false;
                    }
                    decoded.PushBack(closeQuote);
                    ++i;
                }
                else
                {
                    decoded.PushBack(quoted[i]);
                }
            }
            output = decoded;
            return true;
        }

    private:
        [[nodiscard]] static bool Equals(StringView text,
                                           const char* literal) noexcept
        {
            SizeType i = 0;
            while (literal[i] != '\0')
            {
                if (i >= text.Length() || text[i] != literal[i]) { return false; }
                ++i;
            }
            return i == text.Length();
        }

        static void Append(String& output, StringView text)
        {
            output.Reserve(output.Length() + text.Length());
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                output.PushBack(text[i]);
            }
        }
    };
}  // namespace ASL::CodeDom

#endif  // ASL_CODEDOM_ESCAPEIDENTIFIERFAST_H
