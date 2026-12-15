#pragma once

// ============================================================================
//  Extension/ExpressionEvaluator.h
//  字符串算术 / 逻辑表达式求值（Pratt 解析）
//
//  为什么独立成头
//  --------------------------------------------------------------------------
//    CodeDom 是「构造表达式树再生成代码」，LexicalCast 只做单值转换；
//    库里没有「把 "2 + 3 * max(a, 4)" 这样的字符串直接算出来」的能力。
//    这类能力在配置阈值、规则引擎、报表公式里很常用，而且手写最容易错在
//    优先级、右结合、除零和函数参数个数上。本头用一次性解析 + 立即求值，
//    不生成代码、不执行外部程序，失败时给出明确错误类别而不是抛异常。
//
//  语法
//  --------------------------------------------------------------------------
//    数字（含小数与科学计数）、变量、常量 pi / e、括号、一元 + - !、
//    二元 + - * / % ^、比较 == != 小于 小于等于 大于 大于等于、
//    逻辑 && ||，以及函数调用 f(a, b, ...)。
//    "^" 定义为幂运算（不是异或），右结合；比较与逻辑返回 1 或 0。
//    优先级由低到高：||、&&、比较相等、比较大小、+-、*/%、^、一元。
//
//  函数
//  --------------------------------------------------------------------------
//    abs sqrt floor ceil round trunc sign exp log log10 sin cos tan
//    min max pow clamp hypot。参数个数不符归为 ArgumentCount，
//    定义域错误（sqrt 负数、log 非正、负底数非整数次幂）归为 DomainError。
//
//  命名空间按功能命名为 ASL::Utility，不带 Extension 层。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Utility
{
    /// <summary>表达式求值错误类别。</summary>
    enum class ExpressionError : UInt8
    {
        /// <summary>成功。</summary>
        None,
        /// <summary>语法错误（非法字符、括号不匹配、缺少操作数）。</summary>
        Syntax,
        /// <summary>引用了未定义的变量。</summary>
        UnknownIdentifier,
        /// <summary>调用了未知函数。</summary>
        UnknownFunction,
        /// <summary>函数参数个数不符。</summary>
        ArgumentCount,
        /// <summary>除零或取模零。</summary>
        DivisionByZero,
        /// <summary>函数定义域错误。</summary>
        DomainError,
        /// <summary>产生了非有限值（溢出等）。</summary>
        NonFinite,
        /// <summary>嵌套层级过深。</summary>
        TooDeep
    };

    /// <summary>一次求值的结果。</summary>
    struct ExpressionResult
    {
        /// <summary>是否成功。</summary>
        bool Success = false;
        /// <summary>成功时的数值。</summary>
        Float64 Value = 0.0;
        /// <summary>错误类别；成功时为 None。</summary>
        ExpressionError Error = ExpressionError::Syntax;
        /// <summary>可读的错误说明；成功时为空。</summary>
        String Message;
    };

    /// <summary>表达式求值器（持有变量表，可重复求值）。</summary>
    class ExpressionEvaluator final
    {
    private:
        /// <summary>词法单元类别。</summary>
        enum class TokenKind : UInt8
        {
            /// <summary>输入结束。</summary>
            End,
            /// <summary>数值字面量。</summary>
            Number,
            /// <summary>标识符。</summary>
            Identifier,
            /// <summary>运算符。</summary>
            Operator,
            /// <summary>左括号。</summary>
            LParen,
            /// <summary>右括号。</summary>
            RParen,
            /// <summary>逗号。</summary>
            Comma
        };

        /// <summary>词法单元。</summary>
        struct Token
        {
            /// <summary>类别。</summary>
            TokenKind Kind = TokenKind::End;
            /// <summary>原文（标识符 / 运算符）。</summary>
            std::string Text;
            /// <summary>Number 的数值。</summary>
            Float64 Number = 0.0;
        };

        /// <summary>一次性解析上下文。</summary>
        class Parser final
        {
        private:
            /// <summary>词法单元序列。</summary>
            std::vector<Token> tokens_;
            /// <summary>当前位置。</summary>
            SizeType position_ = 0;
            /// <summary>变量表。</summary>
            const std::vector<std::pair<std::string, Float64>>& variables_;
            /// <summary>是否已失败。</summary>
            bool failed_ = false;
            /// <summary>错误类别。</summary>
            ExpressionError error_ = ExpressionError::None;
            /// <summary>错误说明。</summary>
            std::string message_;
            /// <summary>当前嵌套深度。</summary>
            Int32 depth_ = 0;

            /// <summary>ASCII 空白判断。</summary>
            /// <param name="c">字符。</param>
            /// <returns>是空白时 true。</returns>
            [[nodiscard]] static bool IsSpace(char c) noexcept
            {
                return c == ' ' || c == '\t' || c == '\r' || c == '\n';
            }

            /// <summary>标记失败（只保留第一个错误）。</summary>
            /// <param name="error">错误类别。</param>
            /// <param name="message">说明。</param>
            /// <returns>恒返回 0，便于在返回表达式里使用。</returns>
            Float64 Fail(ExpressionError error, const std::string& message)
            {
                if (!failed_)
                {
                    failed_ = true;
                    error_ = error;
                    message_ = message;
                }
                return 0.0;
            }

            /// <summary>当前词法单元。</summary>
            /// <returns>单元引用。</returns>
            [[nodiscard]] const Token& Peek() const { return tokens_[position_]; }

            /// <summary>消费当前词法单元。</summary>
            /// <returns>单元引用。</returns>
            const Token& Consume() { return tokens_[position_++]; }

            /// <summary>二元运算符优先级；0 表示不是二元运算符。</summary>
            /// <param name="op">运算符。</param>
            /// <returns>优先级。</returns>
            [[nodiscard]] static Int32 Precedence(const std::string& op) noexcept
            {
                if (op == "||") { return 1; }
                if (op == "&&") { return 2; }
                if (op == "==" || op == "!=") { return 3; }
                if (op == "<" || op == "<=" || op == ">" || op == ">=") { return 4; }
                if (op == "+" || op == "-") { return 5; }
                if (op == "*" || op == "/" || op == "%") { return 6; }
                if (op == "^") { return 7; }
                return 0;
            }

            /// <summary>结果有限性检查。</summary>
            /// <param name="value">待检查数值。</param>
            /// <returns>有限时返回原值，否则标记失败并返回 0。</returns>
            [[nodiscard]] Float64 Finite(Float64 value)
            {
                if (!std::isfinite(value)) { return Fail(ExpressionError::NonFinite, "结果非有限"); }
                return value;
            }

            /// <summary>应用二元运算。</summary>
            /// <param name="op">运算符。</param>
            /// <param name="left">左操作数。</param>
            /// <param name="right">右操作数。</param>
            /// <returns>运算结果。</returns>
            [[nodiscard]] Float64 ApplyBinary(const std::string& op, Float64 left,
                                              Float64 right)
            {
                if (op == "+") { return Finite(left + right); }
                if (op == "-") { return Finite(left - right); }
                if (op == "*") { return Finite(left * right); }
                if (op == "/")
                {
                    if (right == 0.0) { return Fail(ExpressionError::DivisionByZero, "除零"); }
                    return Finite(left / right);
                }
                if (op == "%")
                {
                    if (right == 0.0) { return Fail(ExpressionError::DivisionByZero, "取模零"); }
                    return Finite(std::fmod(left, right));
                }
                if (op == "^")
                {
                    if (left < 0.0 && std::floor(right) != right)
                    {
                        return Fail(ExpressionError::DomainError, "负底数非整数次幂");
                    }
                    return Finite(std::pow(left, right));
                }
                if (op == "==") { return left == right ? 1.0 : 0.0; }
                if (op == "!=") { return left != right ? 1.0 : 0.0; }
                if (op == "<") { return left < right ? 1.0 : 0.0; }
                if (op == "<=") { return left <= right ? 1.0 : 0.0; }
                if (op == ">") { return left > right ? 1.0 : 0.0; }
                if (op == ">=") { return left >= right ? 1.0 : 0.0; }
                if (op == "&&") { return (left != 0.0 && right != 0.0) ? 1.0 : 0.0; }
                if (op == "||") { return (left != 0.0 || right != 0.0) ? 1.0 : 0.0; }
                return Fail(ExpressionError::Syntax, "未知运算符");
            }

            /// <summary>应用内置函数。</summary>
            /// <param name="name">函数名。</param>
            /// <param name="args">参数列表。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] Float64 ApplyFunction(const std::string& name,
                                                const std::vector<Float64>& args)
            {
                const SizeType n = static_cast<SizeType>(args.size());
                auto require = [&](SizeType count) -> bool
                {
                    if (n == count) { return true; }
                    Fail(ExpressionError::ArgumentCount, "函数参数个数不符");
                    return false;
                };
                if (name == "min" || name == "max")
                {
                    if (n == 0) { return Fail(ExpressionError::ArgumentCount, "至少一个参数"); }
                    Float64 result = args[0];
                    for (SizeType i = 1; i < n; ++i)
                    {
                        result = name == "min" ? std::min(result, args[i])
                                               : std::max(result, args[i]);
                    }
                    return Finite(result);
                }
                if (name == "clamp")
                {
                    if (!require(3)) { return 0.0; }
                    return Finite(std::min(std::max(args[0], args[1]), args[2]));
                }
                if (name == "pow" || name == "hypot")
                {
                    if (!require(2)) { return 0.0; }
                    if (name == "pow") { return ApplyBinary("^", args[0], args[1]); }
                    return Finite(std::hypot(args[0], args[1]));
                }
                const bool unary = name == "abs" || name == "sign" || name == "sqrt" ||
                                   name == "log" || name == "log10" || name == "floor" ||
                                   name == "ceil" || name == "round" || name == "trunc" ||
                                   name == "exp" || name == "sin" || name == "cos" ||
                                   name == "tan";
                if (!unary) { return Fail(ExpressionError::UnknownFunction, "未知函数"); }
                if (!require(1)) { return 0.0; }
                const Float64 x = args[0];
                if (name == "abs") { return Finite(std::fabs(x)); }
                if (name == "sign") { return x > 0.0 ? 1.0 : (x < 0.0 ? -1.0 : 0.0); }
                if (name == "sqrt" || name == "log" || name == "log10")
                {
                    const bool bad = name == "sqrt" ? x < 0.0 : x <= 0.0;
                    if (bad) { return Fail(ExpressionError::DomainError, "函数定义域错误"); }
                    if (name == "sqrt") { return Finite(std::sqrt(x)); }
                    if (name == "log") { return Finite(std::log(x)); }
                    return Finite(std::log10(x));
                }
                if (name == "floor") { return Finite(std::floor(x)); }
                if (name == "ceil") { return Finite(std::ceil(x)); }
                if (name == "round") { return Finite(std::round(x)); }
                if (name == "trunc") { return Finite(std::trunc(x)); }
                if (name == "exp") { return Finite(std::exp(x)); }
                if (name == "sin") { return Finite(std::sin(x)); }
                if (name == "cos") { return Finite(std::cos(x)); }
                if (name == "tan") { return Finite(std::tan(x)); }
                return Fail(ExpressionError::UnknownFunction, "未知函数");
            }

            /// <summary>解析前缀（一元运算、字面量、变量、函数、括号）。</summary>
            /// <returns>数值。</returns>
            [[nodiscard]] Float64 ParsePrefix()
            {
                if (failed_) { return 0.0; }
                if (depth_ >= 64) { return Fail(ExpressionError::TooDeep, "嵌套过深"); }
                ++depth_;
                Float64 result = 0.0;
                const Token& token = Peek();
                if (token.Kind == TokenKind::Operator &&
                    (token.Text == "+" || token.Text == "-" || token.Text == "!"))
                {
                    const std::string op = Consume().Text;
                    // 一元运算的绑定力与 "^" 同级：使 -2^2 解释为 -(2^2)，
                    // 而 2^-3 仍可正确解析负指数。
                    const Float64 operand = ParseExpression(7);
                    if (op == "+") { result = operand; }
                    else if (op == "-") { result = -operand; }
                    else { result = operand == 0.0 ? 1.0 : 0.0; }
                }
                else if (token.Kind == TokenKind::Number)
                {
                    result = Consume().Number;
                }
                else if (token.Kind == TokenKind::LParen)
                {
                    Consume();
                    result = ParseExpression(1);
                    if (!failed_ && Peek().Kind != TokenKind::RParen)
                    {
                        result = Fail(ExpressionError::Syntax, "缺少右括号");
                    }
                    else if (!failed_) { Consume(); }
                }
                else if (token.Kind == TokenKind::Identifier)
                {
                    const std::string name = Consume().Text;
                    if (!failed_ && Peek().Kind == TokenKind::LParen)
                    {
                        Consume();
                        std::vector<Float64> args;
                        if (Peek().Kind != TokenKind::RParen)
                        {
                            while (!failed_)
                            {
                                args.push_back(ParseExpression(1));
                                if (Peek().Kind != TokenKind::Comma) { break; }
                                Consume();
                            }
                        }
                        if (!failed_ && Peek().Kind != TokenKind::RParen)
                        {
                            result = Fail(ExpressionError::Syntax, "函数参数列表未闭合");
                        }
                        else if (!failed_)
                        {
                            Consume();
                            result = ApplyFunction(name, args);
                        }
                    }
                    else if (!failed_)
                    {
                        result = LookupIdentifier(name);
                    }
                }
                else
                {
                    result = Fail(ExpressionError::Syntax, "缺少操作数");
                }
                --depth_;
                return result;
            }

            /// <summary>解析标识符（常量或变量）。</summary>
            /// <param name="name">标识符。</param>
            /// <returns>数值。</returns>
            [[nodiscard]] Float64 LookupIdentifier(const std::string& name)
            {
                if (name == "pi") { return 3.14159265358979323846; }
                if (name == "e") { return 2.71828182845904523536; }
                for (const auto& entry : variables_)
                {
                    if (entry.first == name) { return entry.second; }
                }
                return Fail(ExpressionError::UnknownIdentifier, "未定义变量");
            }

        public:
            /// <summary>构造解析器。</summary>
            /// <param name="variables">变量表（只读引用）。</param>
            explicit Parser(const std::vector<std::pair<std::string, Float64>>& variables)
                : variables_(variables) {}

            /// <summary>分词。</summary>
            /// <param name="text">表达式原文。</param>
            /// <returns>分词成功时 true。</returns>
            bool Tokenize(const std::string& text)
            {
                SizeType index = 0;
                while (index < text.size())
                {
                    const char c = text[static_cast<std::string::size_type>(index)];
                    if (IsSpace(c)) { ++index; continue; }
                    Token token;
                    if ((c >= '0' && c <= '9') || c == '.')
                    {
                        const SizeType start = index;
                        while (index < text.size())
                        {
                            const char d = text[static_cast<std::string::size_type>(index)];
                            if ((d >= '0' && d <= '9') || d == '.') { ++index; }
                            else { break; }
                        }
                        if (index < text.size() && (text[index] == 'e' || text[index] == 'E'))
                        {
                            ++index;
                            if (index < text.size() && (text[index] == '+' || text[index] == '-'))
                            {
                                ++index;
                            }
                            while (index < text.size() && text[index] >= '0' && text[index] <= '9')
                            {
                                ++index;
                            }
                        }
                        const std::string literal = text.substr(
                            static_cast<std::string::size_type>(start),
                            static_cast<std::string::size_type>(index - start));
                        char* end = nullptr;
                        token.Number = std::strtod(literal.c_str(), &end);
                        if (end != literal.c_str() + literal.size() || !std::isfinite(token.Number))
                        {
                            Fail(ExpressionError::Syntax, "非法数值");
                            return false;
                        }
                        token.Kind = TokenKind::Number;
                        tokens_.push_back(token);
                        continue;
                    }
                    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_')
                    {
                        const SizeType start = index;
                        while (index < text.size())
                        {
                            const char d = text[static_cast<std::string::size_type>(index)];
                            if ((d >= 'a' && d <= 'z') || (d >= 'A' && d <= 'Z') ||
                                (d >= '0' && d <= '9') || d == '_') { ++index; }
                            else { break; }
                        }
                        token.Kind = TokenKind::Identifier;
                        token.Text = text.substr(static_cast<std::string::size_type>(start),
                                                 static_cast<std::string::size_type>(index - start));
                        tokens_.push_back(token);
                        continue;
                    }
                    if (c == '(') { token.Kind = TokenKind::LParen; }
                    else if (c == ')') { token.Kind = TokenKind::RParen; }
                    else if (c == ',') { token.Kind = TokenKind::Comma; }
                    else
                    {
                        token.Kind = TokenKind::Operator;
                        token.Text = std::string(1, c);
                        ++index;
                        if (index < text.size())
                        {
                            const char d = text[static_cast<std::string::size_type>(index)];
                            const bool pair = (c == '=' && d == '=') || (c == '!' && d == '=') ||
                                              (c == '<' && d == '=') || (c == '>' && d == '=') ||
                                              (c == '&' && d == '&') || (c == '|' && d == '|');
                            if (pair)
                            {
                                token.Text += d;
                                ++index;
                            }
                        }
                        if (token.Text.find_first_not_of("+-*/%^<>=!&|") != std::string::npos)
                        {
                            Fail(ExpressionError::Syntax, "非法字符");
                            return false;
                        }
                    }
                    if (token.Kind != TokenKind::Operator) { ++index; }
                    tokens_.push_back(token);
                }
                Token end;
                end.Kind = TokenKind::End;
                tokens_.push_back(end);
                return !failed_;
            }

            /// <summary>按优先级解析表达式。</summary>
            /// <param name="minimumPrecedence">当前最低可接受优先级。</param>
            /// <returns>数值。</returns>
            [[nodiscard]] Float64 ParseExpression(Int32 minimumPrecedence)
            {
                if (failed_) { return 0.0; }
                Float64 left = ParsePrefix();
                while (!failed_ && Peek().Kind == TokenKind::Operator)
                {
                    const Int32 precedence = Precedence(Peek().Text);
                    if (precedence == 0 || precedence < minimumPrecedence) { break; }
                    const std::string op = Consume().Text;
                    const bool rightAssociative = (op == "^");
                    const Int32 next = rightAssociative ? precedence : precedence + 1;
                    const Float64 right = ParseExpression(next);
                    left = ApplyBinary(op, left, right);
                }
                return left;
            }

            /// <summary>执行求值。</summary>
            /// <returns>结果。</returns>
            [[nodiscard]] ExpressionResult Run()
            {
                ExpressionResult result;
                // 分词失败时 tokens_ 里可能还没有 End 单元，绝不能再进入解析
                if (!failed_)
                {
                    const Float64 value = ParseExpression(1);
                    if (!failed_ && Peek().Kind != TokenKind::End)
                    {
                        Fail(ExpressionError::Syntax, "表达式尾部有多余内容");
                    }
                    if (!failed_)
                    {
                        result.Success = true;
                        result.Error = ExpressionError::None;
                        result.Value = value;
                        return result;
                    }
                }
                result.Error = error_;
                result.Message = String(message_.data(), message_.size());
                return result;
            }
        };

        /// <summary>变量表。</summary>
        std::vector<std::pair<std::string, Float64>> variables_;

        /// <summary>String 转 std::string。</summary>
        /// <param name="text">文本。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStd(const String& text)
        {
            return std::string(text.Data(), text.Length());
        }

    public:
        /// <summary>构造无变量的求值器。</summary>
        ExpressionEvaluator() = default;

        /// <summary>设置（或覆盖）变量。</summary>
        /// <param name="name">变量名，区分大小写。</param>
        /// <param name="value">数值。</param>
        /// <returns>名称合法且为有限值时 true。</returns>
        bool SetVariable(const String& name, Float64 value)
        {
            const std::string key = ToStd(name);
            if (key.empty() || !std::isfinite(value)) { return false; }
            for (auto& entry : variables_)
            {
                if (entry.first == key) { entry.second = value; return true; }
            }
            variables_.emplace_back(key, value);
            return true;
        }

        /// <summary>删除变量。</summary>
        /// <param name="name">变量名。</param>
        /// <returns>原本存在时 true。</returns>
        bool RemoveVariable(const String& name)
        {
            const std::string key = ToStd(name);
            for (auto it = variables_.begin(); it != variables_.end(); ++it)
            {
                if (it->first == key) { variables_.erase(it); return true; }
            }
            return false;
        }

        /// <summary>清空变量表。</summary>
        void ClearVariables() noexcept { variables_.clear(); }

        /// <summary>变量数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType VariableCount() const noexcept
        {
            return static_cast<SizeType>(variables_.size());
        }

        /// <summary>读取变量值。</summary>
        /// <param name="name">变量名。</param>
        /// <param name="value">找到时写入数值。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool TryGetVariable(const String& name, Float64& value) const
        {
            const std::string key = ToStd(name);
            for (const auto& entry : variables_)
            {
                if (entry.first == key) { value = entry.second; return true; }
            }
            return false;
        }

        /// <summary>求值表达式。</summary>
        /// <param name="expression">表达式原文。</param>
        /// <returns>结果或明确的错误类别。</returns>
        [[nodiscard]] ExpressionResult Evaluate(const String& expression) const
        {
            Parser parser(variables_);
            if (!parser.Tokenize(ToStd(expression))) { return parser.Run(); }
            return parser.Run();
        }

        /// <summary>求值表达式的便捷形式。</summary>
        /// <param name="expression">表达式原文。</param>
        /// <param name="value">成功时写入数值。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] bool TryEvaluate(const String& expression, Float64& value) const
        {
            const ExpressionResult result = Evaluate(expression);
            if (!result.Success) { return false; }
            value = result.Value;
            return true;
        }

        /// <summary>支持的内置函数名列表。</summary>
        /// <returns>按字典序排列的函数名。</returns>
        [[nodiscard]] static Collections::List<String> FunctionNames()
        {
            static const char* const names[] = {
                "abs", "ceil", "clamp", "cos", "exp", "floor", "hypot", "log", "log10",
                "max", "min", "pow", "round", "sign", "sin", "sqrt", "tan", "trunc"};
            Collections::List<String> result;
            for (const char* name : names) { result.Add(String(name)); }
            return result;
        }
    };
}  // namespace ASL::Utility
