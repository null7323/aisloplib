#pragma once

// ============================================================================
//  ASL/CodeDom/ExpressionCompiler.h
//  算术表达式编译器：词法 → 递归下降解析 → 常量折叠 → 栈式指令
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  配置 DSL、着色器常量表达式、电子表格公式都需要“解析一个小表达式并求值”。
//  CodeDom 已有通用 Lexer，本文件在其上补一个完整的表达式前端：把
//
//      x * (2 + 3) ^ 2 - -y
//
//  编译成定长指令序列（常量池 + LoadVariable + 二元/一元运算），并给出求值
//  所需的栈深度。编译期常量子树会被折叠成单个常量，便于后续生成高效代码。
//
//  语法
//  --------------------------------------------------------------------------
//  * 数字：十进制整数或小数（与 Lexer 一致，不支持指数）；
//  * 变量：标识符，编译时按传入的名字表解析，未知名字直接报错；
//  * 运算：+ - * / % ^，一元 +、-，圆括号；
//  * 优先级：+ -  <  * / %  <  一元  <  ^（^ 右结合）；
//  * 语义：全部按 Float64 计算，% 为 fmod，^ 为 pow；除零/模零在求值时报错，
//    常量除零在编译期报错。
//
//  边界
//  --------------------------------------------------------------------------
//  * 最多 1024 个 AST 节点、128 层括号/一元嵌套，超出报错而不是爆栈；
//  * 注释按空白处理；非法字符与多余 token 报位置（行、列从 1 起）；
//  * 编译失败时输出对象被清空，只保留诊断。
// ============================================================================

#include "Lexer.h"
#include "../String.h"

#include <cmath>
#include <vector>

namespace ASL::CodeDom
{
    /// <summary>表达式指令操作码。</summary>
    enum class ExpressionOpCode : UInt8
    {
        /// <summary>压入常量池第 Operand 项。</summary>
        PushConstant = 0,
        /// <summary>压入第 Operand 个变量的值。</summary>
        LoadVariable = 1,
        /// <summary>一元取负。</summary>
        Negate = 2,
        /// <summary>二元加。</summary>
        Add = 3,
        /// <summary>二元减。</summary>
        Subtract = 4,
        /// <summary>二元乘。</summary>
        Multiply = 5,
        /// <summary>二元除。</summary>
        Divide = 6,
        /// <summary>二元取模（fmod）。</summary>
        Modulo = 7,
        /// <summary>二元幂（pow）。</summary>
        Power = 8
    };

    /// <summary>一条表达式指令。</summary>
    struct ExpressionInstruction final
    {
        /// <summary>操作码。</summary>
        ExpressionOpCode Op = ExpressionOpCode::PushConstant;
        /// <summary>常量池下标或变量下标。</summary>
        UInt32 Operand = 0;
        /// <summary>源码行（诊断用）。</summary>
        Int64 Line = 1;
        /// <summary>源码列（诊断用）。</summary>
        Int64 Column = 1;
    };

    /// <summary>表达式编译 / 求值诊断。</summary>
    struct ExpressionDiagnostic final
    {
        /// <summary>错误消息；空表示成功。</summary>
        String Message;
        /// <summary>源码行（1 起）。</summary>
        Int64 Line = 1;
        /// <summary>源码列（1 起）。</summary>
        Int64 Column = 1;
    };

    /// <summary>编译后的表达式（栈式指令 + 常量池）。</summary>
    class CompiledExpression final
    {
    private:
        /// <summary>AST 节点种类。</summary>
        enum class NodeKind : UInt8
        {
            /// <summary>枚举值 <c>Number</c>。</summary>
            Number = 0,
            /// <summary>枚举值 <c>Variable</c>。</summary>
            Variable = 1,
            /// <summary>枚举值 <c>Unary</c>。</summary>
            Unary = 2,
            /// <summary>枚举值 <c>Binary</c>。</summary>
            Binary = 3
        };

        /// <summary>AST 节点（紧凑数组，不使用逐节点堆分配）。</summary>
        struct Node final
        {
            /// <summary>字段 <c>Kind</c>：保存所属类型的状态。</summary>
            NodeKind Kind = NodeKind::Number;
            /// <summary>字段 <c>Op</c>：保存所属类型的状态。</summary>
            ExpressionOpCode Op = ExpressionOpCode::PushConstant;
            /// <summary>字段 <c>Value</c>：保存所属类型的状态。</summary>
            Float64 Value = 0.0;
            /// <summary>字段 <c>Variable</c>：保存所属类型的状态。</summary>
            UInt32 Variable = 0;
            /// <summary>字段 <c>Left</c>：保存所属类型的状态。</summary>
            Int32 Left = -1;
            /// <summary>字段 <c>Right</c>：保存所属类型的状态。</summary>
            Int32 Right = -1;
            /// <summary>字段 <c>Line</c>：保存所属类型的状态。</summary>
            Int64 Line = 1;
            /// <summary>字段 <c>Column</c>：保存所属类型的状态。</summary>
            Int64 Column = 1;
            /// <summary>字段 <c>Constant</c>：保存所属类型的状态。</summary>
            bool Constant = false;
        };

        /// <summary>解析上限。</summary>
        static constexpr SizeType MaxNodes = 1024;
        /// <summary>递归上限。</summary>
        static constexpr Int32 MaxDepth = 128;

        /// <summary>递归下降解析器。</summary>
        struct Parser final
        {
            /// <summary>字段 <c>Tokens</c>：保存所属类型的状态。</summary>
            std::vector<Token> Tokens;
            /// <summary>字段 <c>Position</c>：保存所属类型的状态。</summary>
            SizeType Position = 0;
            /// <summary>字段 <c>Nodes</c>：保存所属类型的状态。</summary>
            std::vector<Node> Nodes;
            /// <summary>字段 <c>VariableNames</c>：保存所属类型的状态。</summary>
            const StringView* VariableNames = nullptr;
            /// <summary>字段 <c>VariableCount</c>：保存所属类型的状态。</summary>
            SizeType VariableCount = 0;
            /// <summary>字段 <c>Diagnostic</c>：保存所属类型的状态。</summary>
            ExpressionDiagnostic* Diagnostic = nullptr;

            /// <summary>函数 <c>Peek</c>：按参数完成对应操作。</summary>
            /// <param name="offset">输入参数 <c>offset</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] const Token& Peek(SizeType offset = 0) const noexcept
            {
                const SizeType index = Position + offset;
                return (index < Tokens.size()) ? Tokens[index] : Tokens.back();
            }

            /// <summary>函数 <c>Consume</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] Token Consume() noexcept
            {
                const SizeType index = Position;
                if (Position + 1 < Tokens.size()) { ++Position; }
                return Tokens[index];
            }

            /// <summary>函数 <c>Fail</c>：按参数完成对应操作。</summary>
            /// <param name="token">输入参数 <c>token</c>。</param>
            /// <param name="message">输入参数 <c>message</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool Fail(const Token& token, const char* message)
            {
                Diagnostic->Message = String(message);
                Diagnostic->Line = token.Line;
                Diagnostic->Column = token.Column;
                return false;
            }

            /// <summary>函数 <c>Fail</c>：按参数完成对应操作。</summary>
            /// <param name="message">输入参数 <c>message</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool Fail(const char* message) { return Fail(Peek(), message); }

            /// <summary>新建节点，检查容量。</summary>
            [[nodiscard]] Int32 AddNode(const Node& node)
            {
                if (Nodes.size() >= MaxNodes)
                {
                    (void)Fail(Peek(), "表达式过于复杂");
                    return -1;
                }
                Nodes.push_back(node);
                return static_cast<Int32>(Nodes.size() - 1);
            }

            /// <summary>函数 <c>ParseAdditive</c>：按参数完成对应操作。</summary>
            /// <param name="depth">输入参数 <c>depth</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] Int32 ParseAdditive(Int32 depth);
            /// <summary>函数 <c>ParseMultiplicative</c>：按参数完成对应操作。</summary>
            /// <param name="depth">输入参数 <c>depth</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] Int32 ParseMultiplicative(Int32 depth);
            /// <summary>函数 <c>ParseUnary</c>：按参数完成对应操作。</summary>
            /// <param name="depth">输入参数 <c>depth</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] Int32 ParseUnary(Int32 depth);
            /// <summary>函数 <c>ParsePower</c>：按参数完成对应操作。</summary>
            /// <param name="depth">输入参数 <c>depth</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] Int32 ParsePower(Int32 depth);
            /// <summary>函数 <c>ParsePrimary</c>：按参数完成对应操作。</summary>
            /// <param name="depth">输入参数 <c>depth</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] Int32 ParsePrimary(Int32 depth);
        };

        /// <summary>解析数字 token。</summary>
        [[nodiscard]] static bool ParseNumber(StringView text, Float64& value) noexcept
        {
            value = 0.0;
            Float64 fraction = 0.1;
            bool afterDot = false;
            bool any = false;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char c = text[i];
                if (c == '.')
                {
                    if (afterDot) { return false; }
                    afterDot = true;
                    continue;
                }
                if (c < '0' || c > '9') { return false; }
                any = true;
                const Float64 digit = static_cast<Float64>(c - '0');
                if (afterDot)
                {
                    value += digit * fraction;
                    fraction *= 0.1;
                }
                else
                {
                    value = value * 10.0 + digit;
                }
            }
            return any;
        }

        /// <summary>递归求常量子树的值（仅对 Constant 节点调用）。</summary>
        [[nodiscard]] static bool EvaluateConstant(const std::vector<Node>& nodes, Int32 index,
                                                   Float64& value,
                                                   ExpressionDiagnostic& diagnostic)
        {
            const Node& node = nodes[static_cast<SizeType>(index)];
            switch (node.Kind)
            {
            case NodeKind::Number:
                value = node.Value;
                return true;
            case NodeKind::Variable:
                return true;   // 调用方保证不会走到这里
            case NodeKind::Unary:
            {
                Float64 operand = 0.0;
                if (!EvaluateConstant(nodes, node.Left, operand, diagnostic)) { return false; }
                value = -operand;
                return true;
            }
            case NodeKind::Binary:
            {
                Float64 left = 0.0;
                Float64 right = 0.0;
                if (!EvaluateConstant(nodes, node.Left, left, diagnostic)
                    || !EvaluateConstant(nodes, node.Right, right, diagnostic))
                {
                    return false;
                }
                switch (node.Op)
                {
                case ExpressionOpCode::Add: value = left + right; return true;
                case ExpressionOpCode::Subtract: value = left - right; return true;
                case ExpressionOpCode::Multiply: value = left * right; return true;
                case ExpressionOpCode::Divide:
                    if (right == 0.0)
                    {
                        diagnostic.Message = String("常量表达式除以零");
                        diagnostic.Line = node.Line;
                        diagnostic.Column = node.Column;
                        return false;
                    }
                    value = left / right;
                    return true;
                case ExpressionOpCode::Modulo:
                    if (right == 0.0)
                    {
                        diagnostic.Message = String("常量表达式对零取模");
                        diagnostic.Line = node.Line;
                        diagnostic.Column = node.Column;
                        return false;
                    }
                    value = std::fmod(left, right);
                    return true;
                case ExpressionOpCode::Power: value = std::pow(left, right); return true;
                default: return false;
                }
            }
            default:
                return false;
            }
        }

        /// <summary>把常量加入池（去重）。</summary>
        [[nodiscard]] static bool AddConstant(std::vector<Float64>& constants, Float64 value,
                                              UInt32& index,
                                              ExpressionDiagnostic& diagnostic)
        {
            for (SizeType i = 0; i < constants.size(); ++i)
            {
                if (constants[i] == value)
                {
                    index = static_cast<UInt32>(i);
                    return true;
                }
            }
            if (constants.size() >= 0xFFFFFFFFu)
            {
                diagnostic.Message = String("常量过多");
                return false;
            }
            constants.push_back(value);
            index = static_cast<UInt32>(constants.size() - 1);
            return true;
        }

        /// <summary>后序生成栈式指令，常量子树折叠。</summary>
        [[nodiscard]] static bool Emit(const std::vector<Node>& nodes, Int32 index,
                                       std::vector<ExpressionInstruction>& instructions,
                                       std::vector<Float64>& constants,
                                       ExpressionDiagnostic& diagnostic)
        {
            const Node& node = nodes[static_cast<SizeType>(index)];
            if (node.Constant)
            {
                Float64 value = 0.0;
                if (!EvaluateConstant(nodes, index, value, diagnostic))
                {
                    return false;
                }
                UInt32 operand = 0;
                if (!AddConstant(constants, value, operand, diagnostic)) { return false; }
                ExpressionInstruction instruction;
                instruction.Op = ExpressionOpCode::PushConstant;
                instruction.Operand = operand;
                instruction.Line = node.Line;
                instruction.Column = node.Column;
                instructions.push_back(instruction);
                return true;
            }
            if (node.Kind == NodeKind::Variable)
            {
                ExpressionInstruction instruction;
                instruction.Op = ExpressionOpCode::LoadVariable;
                instruction.Operand = node.Variable;
                instruction.Line = node.Line;
                instruction.Column = node.Column;
                instructions.push_back(instruction);
                return true;
            }
            if (!Emit(nodes, node.Left, instructions, constants, diagnostic)) { return false; }
            if (node.Kind == NodeKind::Unary)
            {
                ExpressionInstruction instruction;
                instruction.Op = ExpressionOpCode::Negate;
                instruction.Line = node.Line;
                instruction.Column = node.Column;
                instructions.push_back(instruction);
                return true;
            }
            if (!Emit(nodes, node.Right, instructions, constants, diagnostic)) { return false; }
            ExpressionInstruction instruction;
            instruction.Op = node.Op;
            instruction.Line = node.Line;
            instruction.Column = node.Column;
            instructions.push_back(instruction);
            return true;
        }

        /// <summary>指令序列的栈深度。</summary>
        [[nodiscard]] static SizeType ComputeDepth(
            const std::vector<ExpressionInstruction>& instructions) noexcept
        {
            SizeType current = 0;
            SizeType maximum = 0;
            for (const ExpressionInstruction& instruction : instructions)
            {
                switch (instruction.Op)
                {
                case ExpressionOpCode::PushConstant:
                case ExpressionOpCode::LoadVariable:
                    ++current;
                    if (current > maximum) { maximum = current; }
                    break;
                case ExpressionOpCode::Negate:
                    break;
                default:
                    if (current > 0) { --current; }
                    break;
                }
            }
            return maximum;
        }

    public:
        /// <summary>编译表达式。</summary>
        /// <param name="source">表达式文本。</param>
        /// <param name="variableNames">变量名表（可为空）。</param>
        /// <param name="variableCount">变量个数。</param>
        /// <param name="compiled">输出编译结果。</param>
        /// <param name="diagnostic">输出诊断。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Compile(StringView source, const StringView* variableNames,
                                          SizeType variableCount, CompiledExpression& compiled,
                                          ExpressionDiagnostic& diagnostic)
        {
            compiled = CompiledExpression{};
            diagnostic = ExpressionDiagnostic{};
            if (variableNames == nullptr)
            {
                variableCount = 0;
            }

            Parser parser{};
            parser.VariableNames = variableNames;
            parser.VariableCount = variableCount;
            parser.Diagnostic = &diagnostic;
            Lexer lexer(source);
            for (;;)
            {
                Token token = lexer.Next();
                if (token.Kind == TokenKind::End)
                {
                    parser.Tokens.push_back(std::move(token));
                    break;
                }
                if (token.Kind == TokenKind::Comment)
                {
                    continue;
                }
                if (token.Kind == TokenKind::Invalid)
                {
                    compiled = CompiledExpression{};
                    diagnostic.Message = String("非法字符");
                    diagnostic.Line = token.Line;
                    diagnostic.Column = token.Column;
                    return false;
                }
                parser.Tokens.push_back(std::move(token));
            }
            if (parser.Tokens.size() == 1)
            {
                diagnostic.Message = String("表达式为空");
                diagnostic.Line = 1;
                diagnostic.Column = 1;
                return false;
            }

            const Int32 root = parser.ParseAdditive(0);
            if (root < 0)
            {
                return false;
            }
            if (parser.Peek().Kind != TokenKind::End)
            {
                (void)parser.Fail("表达式末尾有多余内容");
                return false;
            }

            std::vector<ExpressionInstruction> instructions;
            std::vector<Float64> constants;
            if (!Emit(parser.Nodes, root, instructions, constants, diagnostic))
            {
                return false;
            }
            compiled.nodes_ = std::move(parser.Nodes);
            compiled.root_ = root;
            compiled.instructions_ = std::move(instructions);
            compiled.constants_ = std::move(constants);
            compiled.variableCount_ = variableCount;
            compiled.maxStackDepth_ = ComputeDepth(compiled.instructions_);
            return true;
        }

        /// <summary>求值。</summary>
        /// <param name="variableValues">变量值数组，长度不小于编译时的变量数。</param>
        /// <param name="valueCount">提供的变量值个数。</param>
        /// <param name="result">输出结果。</param>
        /// <param name="diagnostic">输出诊断。</param>
        /// <returns>成功返回 true；变量不足或运行时除零返回 false。</returns>
        [[nodiscard]] bool Evaluate(const Float64* variableValues, SizeType valueCount,
                                    Float64& result, ExpressionDiagnostic& diagnostic) const
        {
            diagnostic = ExpressionDiagnostic{};
            if (valueCount < variableCount_
                || (variableCount_ > 0 && variableValues == nullptr))
            {
                diagnostic.Message = String("变量值不足");
                return false;
            }
            std::vector<Float64> stack;
            stack.reserve(maxStackDepth_ == 0 ? 1 : maxStackDepth_);
            for (const ExpressionInstruction& instruction : instructions_)
            {
                switch (instruction.Op)
                {
                case ExpressionOpCode::PushConstant:
                    stack.push_back(constants_[instruction.Operand]);
                    break;
                case ExpressionOpCode::LoadVariable:
                    stack.push_back(variableValues[instruction.Operand]);
                    break;
                case ExpressionOpCode::Negate:
                    if (stack.empty())
                    {
                        diagnostic.Message = String("指令流损坏");
                        return false;
                    }
                    stack.back() = -stack.back();
                    break;
                default:
                {
                    if (stack.size() < 2)
                    {
                        diagnostic.Message = String("指令流损坏");
                        return false;
                    }
                    const Float64 right = stack.back();
                    stack.pop_back();
                    const Float64 left = stack.back();
                    stack.pop_back();
                    switch (instruction.Op)
                    {
                    case ExpressionOpCode::Add: stack.push_back(left + right); break;
                    case ExpressionOpCode::Subtract: stack.push_back(left - right); break;
                    case ExpressionOpCode::Multiply: stack.push_back(left * right); break;
                    case ExpressionOpCode::Divide:
                        if (right == 0.0)
                        {
                            diagnostic.Message = String("除以零");
                            diagnostic.Line = instruction.Line;
                            diagnostic.Column = instruction.Column;
                            return false;
                        }
                        stack.push_back(left / right);
                        break;
                    case ExpressionOpCode::Modulo:
                        if (right == 0.0)
                        {
                            diagnostic.Message = String("对零取模");
                            diagnostic.Line = instruction.Line;
                            diagnostic.Column = instruction.Column;
                            return false;
                        }
                        stack.push_back(std::fmod(left, right));
                        break;
                    case ExpressionOpCode::Power: stack.push_back(std::pow(left, right)); break;
                    default:
                        diagnostic.Message = String("指令流损坏");
                        return false;
                    }
                    break;
                }
                }
            }
            if (stack.size() != 1)
            {
                diagnostic.Message = String("指令流结果数量异常");
                return false;
            }
            result = stack[0];
            return true;
        }

        /// <summary>指令序列。</summary>
        [[nodiscard]] const std::vector<ExpressionInstruction>& Instructions() const noexcept
        {
            return instructions_;
        }

        /// <summary>常量池。</summary>
        [[nodiscard]] const std::vector<Float64>& Constants() const noexcept { return constants_; }

        /// <summary>求值所需最大栈深度。</summary>
        [[nodiscard]] SizeType MaxStackDepth() const noexcept { return maxStackDepth_; }

        /// <summary>变量个数。</summary>
        [[nodiscard]] SizeType VariableCount() const noexcept { return variableCount_; }

    private:
        /// <summary>AST 节点（保留用于诊断；编译后不再修改）。</summary>
        std::vector<Node> nodes_;
        /// <summary>根节点下标。</summary>
        Int32 root_ = -1;
        /// <summary>栈式指令。</summary>
        std::vector<ExpressionInstruction> instructions_;
        /// <summary>常量池。</summary>
        std::vector<Float64> constants_;
        /// <summary>变量个数。</summary>
        SizeType variableCount_ = 0;
        /// <summary>最大栈深度。</summary>
        SizeType maxStackDepth_ = 0;
    };

    // ---- 解析器实现（依赖 CompiledExpression 的私有节点类型） ----------------

    /// <summary>函数 <c>ParsePrimary</c>：按参数完成对应操作。</summary>
    /// <param name="depth">输入参数 <c>depth</c>。</param>
    /// <returns>操作结果。</returns>
    inline Int32 CompiledExpression::Parser::ParsePrimary(Int32 depth)
    {
        if (depth > MaxDepth)
        {
            (void)Fail("表达式嵌套过深");
            return -1;
        }
        const Token token = Peek();
        if (token.Kind == TokenKind::Number)
        {
            (void)Consume();
            Float64 value = 0.0;
            if (!ParseNumber(StringView(token.Text), value))
            {
                (void)Fail(token, "数字格式非法");
                return -1;
            }
            Node node;
            node.Kind = NodeKind::Number;
            node.Value = value;
            node.Line = token.Line;
            node.Column = token.Column;
            node.Constant = true;
            return AddNode(node);
        }
        if (token.Kind == TokenKind::Identifier)
        {
            (void)Consume();
            const StringView name(token.Text);
            for (SizeType i = 0; i < VariableCount; ++i)
            {
                if (VariableNames[i] == name)
                {
                    Node node;
                    node.Kind = NodeKind::Variable;
                    node.Value = 0.0;
                    node.Variable = static_cast<UInt32>(i);
                    node.Line = token.Line;
                    node.Column = token.Column;
                    node.Constant = false;
                    return AddNode(node);
                }
            }
            (void)Fail(token, "未知变量");
            return -1;
        }
        if (token.Kind == TokenKind::Punctuator && StringView(token.Text) == "(")
        {
            (void)Consume();
            const Int32 inner = ParseAdditive(depth + 1);
            if (inner < 0) { return -1; }
            if (Peek().Kind != TokenKind::Punctuator || StringView(Peek().Text) != ")")
            {
                (void)Fail("缺少右括号");
                return -1;
            }
            (void)Consume();
            return inner;
        }
        (void)Fail("缺少操作数");
        return -1;
    }

    /// <summary>函数 <c>ParsePower</c>：按参数完成对应操作。</summary>
    /// <param name="depth">输入参数 <c>depth</c>。</param>
    /// <returns>操作结果。</returns>
    inline Int32 CompiledExpression::Parser::ParsePower(Int32 depth)
    {
        const Int32 left = ParsePrimary(depth);
        if (left < 0) { return -1; }
        if (Peek().Kind == TokenKind::Punctuator && StringView(Peek().Text) == "^")
        {
            const Token op = Consume();
            const Int32 right = ParseUnary(depth + 1);
            if (right < 0) { return -1; }
            Node node;
            node.Kind = NodeKind::Binary;
            node.Op = ExpressionOpCode::Power;
            node.Left = left;
            node.Right = right;
            node.Line = op.Line;
            node.Column = op.Column;
            node.Constant = Nodes[static_cast<SizeType>(left)].Constant
                && Nodes[static_cast<SizeType>(right)].Constant;
            return AddNode(node);
        }
        return left;
    }

    /// <summary>函数 <c>ParseUnary</c>：按参数完成对应操作。</summary>
    /// <param name="depth">输入参数 <c>depth</c>。</param>
    /// <returns>操作结果。</returns>
    inline Int32 CompiledExpression::Parser::ParseUnary(Int32 depth)
    {
        if (depth > MaxDepth)
        {
            (void)Fail("表达式嵌套过深");
            return -1;
        }
        const Token token = Peek();
        if (token.Kind == TokenKind::Punctuator
            && (StringView(token.Text) == "+" || StringView(token.Text) == "-"))
        {
            const bool negate = StringView(token.Text) == "-";
            (void)Consume();
            const Int32 operand = ParseUnary(depth + 1);
            if (operand < 0) { return -1; }
            if (!negate)
            {
                return operand;
            }
            Node node;
            node.Kind = NodeKind::Unary;
            node.Op = ExpressionOpCode::Negate;
            node.Left = operand;
            node.Line = token.Line;
            node.Column = token.Column;
            node.Constant = Nodes[static_cast<SizeType>(operand)].Constant;
            return AddNode(node);
        }
        return ParsePower(depth);
    }

    /// <summary>函数 <c>ParseMultiplicative</c>：按参数完成对应操作。</summary>
    /// <param name="depth">输入参数 <c>depth</c>。</param>
    /// <returns>操作结果。</returns>
    inline Int32 CompiledExpression::Parser::ParseMultiplicative(Int32 depth)
    {
        Int32 left = ParseUnary(depth);
        for (;;)
        {
            if (left < 0) { return -1; }
            const Token& token = Peek();
            if (token.Kind != TokenKind::Punctuator)
            {
                return left;
            }
            const StringView text(token.Text);
            ExpressionOpCode op = ExpressionOpCode::Multiply;
            if (text == "*") { op = ExpressionOpCode::Multiply; }
            else if (text == "/") { op = ExpressionOpCode::Divide; }
            else if (text == "%") { op = ExpressionOpCode::Modulo; }
            else { return left; }
            const Token opToken = Consume();
            const Int32 right = ParseUnary(depth + 1);
            if (right < 0) { return -1; }
            Node node;
            node.Kind = NodeKind::Binary;
            node.Op = op;
            node.Left = left;
            node.Right = right;
            node.Line = opToken.Line;
            node.Column = opToken.Column;
            node.Constant = Nodes[static_cast<SizeType>(left)].Constant
                && Nodes[static_cast<SizeType>(right)].Constant;
            left = AddNode(node);
        }
    }

    /// <summary>函数 <c>ParseAdditive</c>：按参数完成对应操作。</summary>
    /// <param name="depth">输入参数 <c>depth</c>。</param>
    /// <returns>操作结果。</returns>
    inline Int32 CompiledExpression::Parser::ParseAdditive(Int32 depth)
    {
        if (depth > MaxDepth)
        {
            (void)Fail("表达式嵌套过深");
            return -1;
        }
        Int32 left = ParseMultiplicative(depth);
        for (;;)
        {
            if (left < 0) { return -1; }
            const Token& token = Peek();
            if (token.Kind != TokenKind::Punctuator)
            {
                return left;
            }
            const StringView text(token.Text);
            ExpressionOpCode op = ExpressionOpCode::Add;
            if (text == "+") { op = ExpressionOpCode::Add; }
            else if (text == "-") { op = ExpressionOpCode::Subtract; }
            else { return left; }
            const Token opToken = Consume();
            const Int32 right = ParseMultiplicative(depth + 1);
            if (right < 0) { return -1; }
            Node node;
            node.Kind = NodeKind::Binary;
            node.Op = op;
            node.Left = left;
            node.Right = right;
            node.Line = opToken.Line;
            node.Column = opToken.Column;
            node.Constant = Nodes[static_cast<SizeType>(left)].Constant
                && Nodes[static_cast<SizeType>(right)].Constant;
            left = AddNode(node);
        }
    }
}  // namespace ASL::CodeDom
