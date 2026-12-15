#pragma once

// ============================================================================
//  Extension/UriTemplate.h
//  UriTemplate —— RFC 6570 URI 模板展开（Level 1/2 子集）
//
//  支持的表达式操作符
//  --------------------------------------------------------------------------
//    {var}        简单展开，逗号连接，值做百分号编码
//    {var1,var2}  多变量；未提供的变量直接省略
//    {+var}       保留 reserved 字符（不编码 :/?#[]@!$&'()*+,;=）
//    {#var}       片段展开，前面加 #
//    {/var}       路径段展开，每个值前加 /
//    {?var,var2}  查询展开，首个用 ?、其余用 &，输出 name=value
//    {&var,var2}  查询续接，每个用 &name=value
//
//  未实现（明确划界，避免"看起来支持其实不对"）：Level 3 的 . / ; 表单式、
//  变量修饰符 :N 与 *explode、列表/字典值。传入这些会被判为语法错误。
//
//  编码：普通展开用主库 Uri::EscapeDataString，保留模式只对 RFC 3986 的
//  reserved 字符放行。键名按变量名原样输出（模板里的名字本就是 URL 安全的）。
// ============================================================================

#include "../../ASL/Collections/Dictionary.h"
#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/Net/Uri.h"
#include "../../ASL/String.h"

namespace ASL::Net
{
    /// <summary>URI 模板展开器（RFC 6570 Level 1/2 子集）。</summary>
    class UriTemplate final
    {
    private:
        /// <summary>模板原文。</summary>
        String source_;

        /// <summary>判断字符是否为 RFC 3986 reserved。</summary>
        /// <param name="c">字符。</param>
        /// <returns>属于 reserved 集合时 true。</returns>
        [[nodiscard]] static bool IsReserved(char c) noexcept
        {
            switch (c)
            {
            case ':': case '/': case '?': case '#': case '[': case ']': case '@':
            case '!': case '$': case '&': case '\'': case '(': case ')': case '*':
            case '+': case ',': case ';': case '=':
                return true;
            default:
                return false;
            }
        }

        /// <summary>判断字符是否为 unreserved（可原样输出）。</summary>
        /// <param name="c">字符。</param>
        /// <returns>属于 unreserved 集合时 true。</returns>
        [[nodiscard]] static bool IsUnreserved(char c) noexcept
        {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                   (c >= '0' && c <= '9') || c == '-' || c == '.' || c == '_' || c == '~';
        }

        /// <summary>按保留模式编码一个变量值。</summary>
        /// <param name="value">原始值。</param>
        /// <param name="allowReserved">是否放行 reserved 字符。</param>
        /// <returns>编码后的文本。</returns>
        [[nodiscard]] static String EncodeValue(const String& value, bool allowReserved)
        {
            if (!allowReserved)
            {
                return Uri::EscapeDataString(value);
            }
            String result;
            static const char* hex = "0123456789ABCDEF";
            for (SizeType i = 0; i < value.Length(); ++i)
            {
                const char c = value[i];
                const unsigned char byte = static_cast<unsigned char>(c);
                if (IsUnreserved(c) || IsReserved(c))
                {
                    result.PushBack(c);
                }
                else
                {
                    result.PushBack('%');
                    result.PushBack(hex[byte >> 4]);
                    result.PushBack(hex[byte & 0x0F]);
                }
            }
            return result;
        }

        /// <summary>判断字符是否为支持的操作符。</summary>
        /// <param name="c">字符。</param>
        /// <returns>支持时 true。</returns>
        [[nodiscard]] static bool IsOperator(char c) noexcept
        {
            return c == '+' || c == '#' || c == '/' || c == '?' || c == '&';
        }

        /// <summary>展开单个 {...} 表达式。</summary>
        /// <param name="expression">大括号内的文本。</param>
        /// <param name="variables">变量表。</param>
        /// <param name="output">输出追加目标。</param>
        /// <param name="error">错误信息输出。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool ExpandExpression(StringView expression,
                                                   const Collections::Dictionary<String, String>& variables,
                                                   String& output, String& error)
        {
            if (expression.IsEmpty())
            {
                error = String("empty URI template expression");
                return false;
            }
            char op = '\0';
            SizeType start = 0;
            if (IsOperator(expression[0]))
            {
                op = expression[0];
                start = 1;
            }
            if (start >= expression.Length())
            {
                error = String("URI template expression has no variable");
                return false;
            }

            const bool allowReserved = (op == '+' || op == '#');
            const bool named = (op == '?' || op == '&');
            const bool path = (op == '/');
            bool first = true;
            SizeType cursor = start;
            while (cursor <= expression.Length())
            {
                SizeType end = cursor;
                while (end < expression.Length() && expression[end] != ',')
                {
                    ++end;
                }
                StringView nameView = expression.SubString(cursor, end - cursor);
                if (nameView.IsEmpty())
                {
                    error = String("empty variable name in URI template");
                    return false;
                }
                // 拒绝 Level 3 修饰符
                for (SizeType k = 0; k < nameView.Length(); ++k)
                {
                    const char c = nameView[k];
                    if (c == ':' || c == '*' || c == '.' || c == ';' || c == '{' || c == '}')
                    {
                        error = String("unsupported Level 3 variable modifier in URI template");
                        return false;
                    }
                }
                String name(nameView.Data(), nameView.Length());
                const String* value = variables.TryGetValue(name);
                if (value != nullptr)
                {
                    String encoded = EncodeValue(*value, allowReserved);
                    if (path)
                    {
                        output.PushBack('/');
                        output.Append(encoded);
                    }
                    else if (named)
                    {
                        if (op == '&' || !first)
                        {
                            output.PushBack('&');
                        }
                        else
                        {
                            output.PushBack('?');
                        }
                        output.Append(name);
                        output.PushBack('=');
                        output.Append(encoded);
                    }
                    else
                    {
                        if (op == '#')
                        {
                            output.PushBack(first ? '#' : ',');
                        }
                        else if (!first)
                        {
                            output.PushBack(',');
                        }
                        output.Append(encoded);
                    }
                    first = false;
                }
                if (end >= expression.Length())
                {
                    break;
                }
                cursor = end + 1;
            }
            return true;
        }

    public:
        /// <summary>保存模板原文。</summary>
        /// <param name="templateText">URI 模板。</param>
        explicit UriTemplate(StringView templateText)
            : source_(templateText.Data(), templateText.Length())
        {}

        /// <summary>查询模板原文。</summary>
        /// <returns>模板文本。</returns>
        [[nodiscard]] const String& Source() const noexcept
        {
            return source_;
        }

        /// <summary>展开模板。</summary>
        /// <param name="variables">变量表。</param>
        /// <param name="result">展开结果。</param>
        /// <param name="error">语法错误描述。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] bool TryExpand(const Collections::Dictionary<String, String>& variables,
                                     String& result, String& error) const
        {
            return TryExpand(StringView(source_), variables, result, error);
        }

        /// <summary>直接展开一段模板文本（不需要构造对象）。</summary>
        /// <param name="templateText">URI 模板。</param>
        /// <param name="variables">变量表。</param>
        /// <param name="result">展开结果。</param>
        /// <param name="error">语法错误描述。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool TryExpand(StringView templateText,
                                            const Collections::Dictionary<String, String>& variables,
                                            String& result, String& error)
        {
            String output;
            SizeType literalStart = 0;
            for (SizeType i = 0; i < templateText.Length(); ++i)
            {
                const char c = templateText[i];
                if (c == '}')
                {
                    error = String("unmatched '}' in URI template");
                    return false;
                }
                if (c != '{')
                {
                    continue;
                }
                output.Append(String(templateText.Data() + literalStart, i - literalStart));
                SizeType close = i + 1;
                while (close < templateText.Length() && templateText[close] != '}')
                {
                    ++close;
                }
                if (close >= templateText.Length())
                {
                    error = String("unclosed '{' in URI template");
                    return false;
                }
                StringView expression = templateText.SubString(i + 1, close - i - 1);
                if (!ExpandExpression(expression, variables, output, error))
                {
                    return false;
                }
                i = close;
                literalStart = close + 1;
            }
            output.Append(String(templateText.Data() + literalStart,
                                 templateText.Length() - literalStart));
            result = std::move(output);
            error = String();
            return true;
        }
    };
}
