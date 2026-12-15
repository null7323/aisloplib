#pragma once

// ============================================================================
//  ASL/Scripting/TypedScript.h
//  静态类型迷你语言：词法 → 解析+类型检查 → AST → 树遍历运行时
//
//  为什么再来一个语言前端
//  --------------------------------------------------------------------------
//  JavaScript/Lua 前端是动态类型；这里补一个**编译期就确定类型**的最小语言，
//  用来演示三件事：
//
//    1. 类型检查：变量、赋值、函数参数/返回值、条件与运算的类型约束；
//    2. 常量折叠：字面量运算在编译期求值，解释器只看到折叠后的结果；
//    3. 运行时：树遍历解释器，带递归深度与执行步数上限，适合嵌入宿主。
//
//  语法（全部 ASCII，分号必填）
//  --------------------------------------------------------------------------
//      fn add(a: int, b: int) -> int { return a + b; }
//      let x: float = 1.5;
//      let flag: bool = true;
//      x = x + 2;
//      if (flag) { x = x - 1; } else { x = 0; }
//      while (x > 0) { x = x - 1; }
//
//  * 类型：int（64 位）、float（64 位）、bool；函数可声明为 void；
//  * 运算：+ - * / %、比较、== !=、&& || !、一元 -；
//  * 数值混合运算提升为 float；int 除法向零截断，% 只接受 int；
//  * 函数必须先声明后使用；递归调用自身允许（声明时先注册签名）；
//  * 顶层语句在 Run 时执行；顶层 let 是全局变量，函数可读写；
//  * 函数体缺少 return 时返回类型零值（文档化行为，不做流分析）。
//
//  边界
//  --------------------------------------------------------------------------
//  * 整数按无符号回绕模拟二补码；除零/模零在运行时报告错误；
//  * 递归深度上限 128，默认步数上限 1,000,000；
//  * 编译失败时程序被清空，只保留诊断（行列从 1 起）。
// ============================================================================

#include "../CodeDom/Lexer.h"
#include "../String.h"

#include <cmath>
#include <memory>
#include <vector>

namespace ASL::Scripting
{
    /// <summary>类型语言的值类型。</summary>
    enum class TsType : UInt8
    {
        /// <summary>无返回值。</summary>
        Void = 0,
        /// <summary>64 位有符号整数。</summary>
        Int = 1,
        /// <summary>64 位浮点。</summary>
        Float = 2,
        /// <summary>布尔。</summary>
        Bool = 3
    };

    /// <summary>编译 / 运行诊断。</summary>
    struct TsDiagnostic final
    {
        /// <summary>错误消息。</summary>
        String Message;
        /// <summary>源码行（1 起）。</summary>
        Int64 Line = 1;
        /// <summary>源码列（1 起）。</summary>
        Int64 Column = 1;
    };

    /// <summary>运行时值。</summary>
    struct TsValue final
    {
        /// <summary>类型。</summary>
        TsType Type = TsType::Void;
        /// <summary>整数值。</summary>
        Int64 Int = 0;
        /// <summary>浮点值。</summary>
        Float64 Float = 0.0;
        /// <summary>布尔值。</summary>
        bool Bool = false;

        /// <summary>构造 int 值。</summary>
        [[nodiscard]] static TsValue FromInt(Int64 value) noexcept
        {
            TsValue result;
            result.Type = TsType::Int;
            result.Int = value;
            return result;
        }
        /// <summary>构造 float 值。</summary>
        [[nodiscard]] static TsValue FromFloat(Float64 value) noexcept
        {
            TsValue result;
            result.Type = TsType::Float;
            result.Float = value;
            return result;
        }
        /// <summary>构造 bool 值。</summary>
        [[nodiscard]] static TsValue FromBool(bool value) noexcept
        {
            TsValue result;
            result.Type = TsType::Bool;
            result.Bool = value;
            return result;
        }
        /// <summary>取数值（int 或 float）。</summary>
        [[nodiscard]] Float64 AsNumber() const noexcept
        {
            return (Type == TsType::Int) ? static_cast<Float64>(Int) : Float;
        }
    };

    /// <summary>已编译的静态类型程序。</summary>
    class TypedScriptProgram final
    {
    private:
        /// <summary>表达式种类。</summary>
        enum class ExprKind : UInt8
        {
            /// <summary>枚举值 <c>IntLiteral</c>。</summary>
            IntLiteral = 0,
            /// <summary>枚举值 <c>FloatLiteral</c>。</summary>
            FloatLiteral = 1,
            /// <summary>枚举值 <c>BoolLiteral</c>。</summary>
            BoolLiteral = 2,
            /// <summary>枚举值 <c>Variable</c>。</summary>
            Variable = 3,
            /// <summary>枚举值 <c>Unary</c>。</summary>
            Unary = 4,
            /// <summary>枚举值 <c>Binary</c>。</summary>
            Binary = 5,
            /// <summary>枚举值 <c>Call</c>。</summary>
            Call = 6
        };

        /// <summary>一元/二元运算符。</summary>
        enum class Operator : UInt8
        {
            /// <summary>枚举值 <c>Negate</c>。</summary>
            Negate = 0,
            /// <summary>枚举值 <c>Not</c>。</summary>
            Not = 1,
            /// <summary>枚举值 <c>Add</c>。</summary>
            Add = 2,
            /// <summary>枚举值 <c>Subtract</c>。</summary>
            Subtract = 3,
            /// <summary>枚举值 <c>Multiply</c>。</summary>
            Multiply = 4,
            /// <summary>枚举值 <c>Divide</c>。</summary>
            Divide = 5,
            /// <summary>枚举值 <c>Modulo</c>。</summary>
            Modulo = 6,
            /// <summary>枚举值 <c>Less</c>。</summary>
            Less = 7,
            /// <summary>枚举值 <c>LessEqual</c>。</summary>
            LessEqual = 8,
            /// <summary>枚举值 <c>Greater</c>。</summary>
            Greater = 9,
            /// <summary>枚举值 <c>GreaterEqual</c>。</summary>
            GreaterEqual = 10,
            /// <summary>枚举值 <c>Equal</c>。</summary>
            Equal = 11,
            /// <summary>枚举值 <c>NotEqual</c>。</summary>
            NotEqual = 12,
            /// <summary>枚举值 <c>And</c>。</summary>
            And = 13,
            /// <summary>枚举值 <c>Or</c>。</summary>
            Or = 14
        };

        /// <summary>表达式节点。</summary>
        struct Expr final
        {
            /// <summary>字段 <c>Kind</c>：保存所属类型的状态。</summary>
            ExprKind Kind = ExprKind::IntLiteral;
            /// <summary>字段 <c>Type</c>：保存所属类型的状态。</summary>
            TsType Type = TsType::Void;
            /// <summary>字段 <c>Op</c>：保存所属类型的状态。</summary>
            Operator Op = Operator::Add;
            /// <summary>字段 <c>Int</c>：保存所属类型的状态。</summary>
            Int64 Int = 0;
            /// <summary>字段 <c>Float</c>：保存所属类型的状态。</summary>
            Float64 Float = 0.0;
            /// <summary>字段 <c>Bool</c>：保存所属类型的状态。</summary>
            bool Bool = false;
            /// <summary>字段 <c>Name</c>：保存所属类型的状态。</summary>
            String Name;
            /// <summary>字段 <c>VariableId</c>：保存所属类型的状态。</summary>
            UInt32 VariableId = 0;
            /// <summary>字段 <c>FunctionIndex</c>：保存所属类型的状态。</summary>
            UInt32 FunctionIndex = 0;
            /// <summary>字段 <c>Left</c>：保存所属类型的状态。</summary>
            UInt32 Left = 0;
            /// <summary>字段 <c>Right</c>：保存所属类型的状态。</summary>
            UInt32 Right = 0;
            /// <summary>字段 <c>Arguments</c>：保存所属类型的状态。</summary>
            std::vector<UInt32> Arguments;
            /// <summary>字段 <c>Line</c>：保存所属类型的状态。</summary>
            Int64 Line = 1;
            /// <summary>字段 <c>Column</c>：保存所属类型的状态。</summary>
            Int64 Column = 1;
            /// <summary>字段 <c>Constant</c>：保存所属类型的状态。</summary>
            bool Constant = false;
        };

        /// <summary>语句种类。</summary>
        enum class StmtKind : UInt8
        {
            /// <summary>枚举值 <c>Let</c>。</summary>
            Let = 0,
            /// <summary>枚举值 <c>Assign</c>。</summary>
            Assign = 1,
            /// <summary>枚举值 <c>If</c>。</summary>
            If = 2,
            /// <summary>枚举值 <c>While</c>。</summary>
            While = 3,
            /// <summary>枚举值 <c>Return</c>。</summary>
            Return = 4
        };

        /// <summary>语句节点。</summary>
        struct Stmt final
        {
            /// <summary>字段 <c>Kind</c>：保存所属类型的状态。</summary>
            StmtKind Kind = StmtKind::Let;
            /// <summary>字段 <c>Name</c>：保存所属类型的状态。</summary>
            String Name;
            /// <summary>字段 <c>VariableId</c>：保存所属类型的状态。</summary>
            UInt32 VariableId = 0;
            /// <summary>字段 <c>Declared</c>：保存所属类型的状态。</summary>
            TsType Declared = TsType::Void;
            /// <summary>字段 <c>Condition</c>：保存所属类型的状态。</summary>
            UInt32 Condition = 0;
            /// <summary>字段 <c>Value</c>：保存所属类型的状态。</summary>
            UInt32 Value = 0;
            /// <summary>字段 <c>Body</c>：保存所属类型的状态。</summary>
            std::vector<UInt32> Body;
            /// <summary>字段 <c>ElseBody</c>：保存所属类型的状态。</summary>
            std::vector<UInt32> ElseBody;
            /// <summary>块内直接声明了变量，执行时需要独立作用域。</summary>
            bool NeedsScope = false;
            /// <summary>字段 <c>Line</c>：保存所属类型的状态。</summary>
            Int64 Line = 1;
            /// <summary>字段 <c>Column</c>：保存所属类型的状态。</summary>
            Int64 Column = 1;
        };

        /// <summary>参数：名字、类型与编译期分配的变量 ID。</summary>
        struct Parameter final
        {
            /// <summary>字段 <c>Name</c>：保存所属类型的状态。</summary>
            String Name;
            /// <summary>字段 <c>Type</c>：保存所属类型的状态。</summary>
            TsType Type = TsType::Void;
            /// <summary>字段 <c>Id</c>：保存所属类型的状态。</summary>
            UInt32 Id = 0;
        };

        /// <summary>函数签名与函数体。</summary>
        struct Function final
        {
            /// <summary>字段 <c>Name</c>：保存所属类型的状态。</summary>
            String Name;
            /// <summary>字段 <c>Parameters</c>：保存所属类型的状态。</summary>
            std::vector<Parameter> Parameters;
            /// <summary>字段 <c>ReturnType</c>：保存所属类型的状态。</summary>
            TsType ReturnType = TsType::Void;
            /// <summary>字段 <c>Body</c>：保存所属类型的状态。</summary>
            std::vector<UInt32> Body;
        };

        /// <summary>运行期作用域：变量 ID → 值。</summary>
        using Scope = std::vector<std::pair<UInt32, TsValue>>;

    public:
        /// <summary>编译源码。</summary>
        /// <returns>成功返回 true；失败时 program 被清空。</returns>
        [[nodiscard]] static bool Compile(StringView source, TypedScriptProgram& program,
                                          TsDiagnostic& diagnostic)
        {
            program = TypedScriptProgram{};
            diagnostic = TsDiagnostic{};
            // 下标 0 作为“解析失败”哨兵，合法表达式从 1 开始。
            program.expressions_.push_back(Expr{});
            Parser parser(source, program, diagnostic);
            if (!parser.ParseProgram())
            {
                program = TypedScriptProgram{};
                return false;
            }
            return true;
        }

        /// <summary>执行顶层语句。</summary>
        /// <param name="diagnostic">输出诊断。</param>
        /// <param name="stepLimit">最大执行步数。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool Run(TsDiagnostic& diagnostic, SizeType stepLimit = 1000000)
        {
            diagnostic = TsDiagnostic{};
            globals_.clear();
            steps_ = 0;
            stepLimit_ = stepLimit;
            // 复用调用现场：首次运行预建若干帧，之后按空闲表循环使用。
            if (callScopePool_.empty())
            {
                for (UInt32 i = 0; i < 16; ++i)
                {
                    callScopePool_.push_back(std::make_unique<CallScopes>());
                }
            }
            freeCallFrames_.clear();
            for (UInt32 i = 0; i < callScopePool_.size(); ++i)
            {
                CallScopes& frame = *callScopePool_[i];
                if (frame.empty()) { frame.emplace_back(); }
                else
                {
                    frame.resize(1);
                    frame[0].clear();
                }
                freeCallFrames_.push_back(i);
            }
            std::vector<Scope> locals;
            const int result = Execute(topLevel_, locals, 0, true, diagnostic);
            return result == 0;
        }

        /// <summary>读取执行后的全局变量。</summary>
        [[nodiscard]] bool GetGlobal(StringView name, TsValue& value) const
        {
            for (SizeType i = 0; i < variableNames_.size(); ++i)
            {
                if (variableNames_[i] == name)
                {
                    const UInt32 id = static_cast<UInt32>(i);
                    for (const auto& entry : globals_)
                    {
                        if (entry.first == id)
                        {
                            value = entry.second;
                            return true;
                        }
                    }
                    return false;
                }
            }
            return false;
        }

    private:
        std::vector<Expr> expressions_;
        std::vector<Stmt> statements_;
        std::vector<Function> functions_;
        std::vector<UInt32> topLevel_;
        std::vector<String> variableNames_;
        Scope globals_;

        /// <summary>一次函数调用使用的作用域栈。</summary>
        using CallScopes = std::vector<Scope>;
        /// <summary>可复用的调用现场（unique_ptr 保证外层引用在扩容后仍有效）。</summary>
        std::vector<std::unique_ptr<CallScopes>> callScopePool_;
        /// <summary>空闲现场下标。</summary>
        std::vector<UInt32> freeCallFrames_;

        /// <summary>取一个空闲调用现场。</summary>
        [[nodiscard]] UInt32 AcquireCallFrame()
        {
            if (freeCallFrames_.empty())
            {
                callScopePool_.push_back(std::make_unique<CallScopes>());
                return static_cast<UInt32>(callScopePool_.size() - 1);
            }
            const UInt32 index = freeCallFrames_.back();
            freeCallFrames_.pop_back();
            return index;
        }

        /// <summary>归还调用现场。</summary>
        void ReleaseCallFrame(UInt32 index) noexcept { freeCallFrames_.push_back(index); }

        /// <summary>编译期把变量名驻留成整数 ID（运行时不再比较字符串）。</summary>
        [[nodiscard]] UInt32 InternName(StringView name)
        {
            for (SizeType i = 0; i < variableNames_.size(); ++i)
            {
                if (variableNames_[i] == name) { return static_cast<UInt32>(i); }
            }
            variableNames_.push_back(String(name));
            return static_cast<UInt32>(variableNames_.size() - 1);
        }
        TsValue pendingReturn_;
        SizeType steps_ = 0;
        SizeType stepLimit_ = 1000000;
        static constexpr SizeType MaxDepth = 128;

        [[nodiscard]] static Int64 WrapDiv(Int64 left, Int64 right) noexcept
        {
            if (right == -1)
            {
                return static_cast<Int64>(0ull - static_cast<UInt64>(left));
            }
            return left / right;
        }
        [[nodiscard]] static Int64 WrapMod(Int64 left, Int64 right) noexcept
        {
            return (right == -1) ? 0 : (left % right);
        }

        // ------------------------------------------------------------------
        //  解析 + 类型检查
        // ------------------------------------------------------------------
        /// <summary>类型 <c>VarInfo</c>：职责与用法见下列公开成员。</summary>
        struct VarInfo final
        {
            /// <summary>字段 <c>Name</c>：保存所属类型的状态。</summary>
            String Name;
            /// <summary>字段 <c>Type</c>：保存所属类型的状态。</summary>
            TsType Type = TsType::Void;
            /// <summary>字段 <c>Id</c>：保存所属类型的状态。</summary>
            UInt32 Id = 0;
        };

        /// <summary>类型 <c>Parser</c>：职责与用法见下列公开成员。</summary>
        struct Parser final
        {
            /// <summary>字段 <c>Tokens</c>：保存所属类型的状态。</summary>
            std::vector<CodeDom::Token> Tokens;
            /// <summary>字段 <c>Position</c>：保存所属类型的状态。</summary>
            SizeType Position = 0;
            /// <summary>字段 <c>Program</c>：保存所属类型的状态。</summary>
            TypedScriptProgram& Program;
            /// <summary>字段 <c>Diagnostic</c>：保存所属类型的状态。</summary>
            TsDiagnostic& Diagnostic;
            /// <summary>字段 <c>Scopes</c>：保存所属类型的状态。</summary>
            std::vector<std::vector<VarInfo>> Scopes;
            /// <summary>字段 <c>CurrentFunction</c>：保存所属类型的状态。</summary>
            Int32 CurrentFunction = -1;
            /// <summary>字段 <c>Depth</c>：保存所属类型的状态。</summary>
            SizeType Depth = 0;

            /// <summary>函数 <c>Parser</c>：按参数完成对应操作。</summary>
            /// <param name="source">输入参数 <c>source</c>。</param>
            /// <param name="program">输入参数 <c>program</c>。</param>
            /// <param name="diagnostic">输入参数 <c>diagnostic</c>。</param>
            /// <returns>操作结果。</returns>
            Parser(StringView source, TypedScriptProgram& program, TsDiagnostic& diagnostic)
                : Program(program), Diagnostic(diagnostic)
            {
                CodeDom::Lexer lexer(source);
                for (;;)
                {
                    CodeDom::Token token = lexer.Next();
                    const bool end = token.Kind == CodeDom::TokenKind::End;
                    if (token.Kind != CodeDom::TokenKind::Comment)
                    {
                        Tokens.push_back(std::move(token));
                    }
                    if (end) { break; }
                }
            }

            /// <summary>函数 <c>Peek</c>：按参数完成对应操作。</summary>
            /// <param name="offset">输入参数 <c>offset</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] const CodeDom::Token& Peek(SizeType offset = 0) const noexcept
            {
                const SizeType index = Position + offset;
                return (index < Tokens.size()) ? Tokens[index] : Tokens.back();
            }

            /// <summary>函数 <c>Consume</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] CodeDom::Token Consume() noexcept
            {
                const SizeType index = Position;
                if (Position + 1 < Tokens.size()) { ++Position; }
                return Tokens[index];
            }

            /// <summary>函数 <c>Fail</c>：按参数完成对应操作。</summary>
            /// <param name="token">输入参数 <c>token</c>。</param>
            /// <param name="message">输入参数 <c>message</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool Fail(const CodeDom::Token& token, const char* message)
            {
                Diagnostic.Message = String(message);
                Diagnostic.Line = token.Line;
                Diagnostic.Column = token.Column;
                return false;
            }
            /// <summary>函数 <c>Fail</c>：按参数完成对应操作。</summary>
            /// <param name="message">输入参数 <c>message</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool Fail(const char* message) { return Fail(Peek(), message); }

            /// <summary>函数 <c>IsPunct</c>：按参数完成对应操作。</summary>
            /// <param name="text">输入参数 <c>text</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool IsPunct(const char* text) const noexcept
            {
                const CodeDom::Token& token = Peek();
                return token.Kind == CodeDom::TokenKind::Punctuator
                    && StringView(token.Text) == StringView(text);
            }
            /// <summary>函数 <c>IsPunctAt</c>：按参数完成对应操作。</summary>
            /// <param name="offset">输入参数 <c>offset</c>。</param>
            /// <param name="text">输入参数 <c>text</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool IsPunctAt(SizeType offset, const char* text) const noexcept
            {
                const CodeDom::Token& token = Peek(offset);
                return token.Kind == CodeDom::TokenKind::Punctuator
                    && StringView(token.Text) == StringView(text);
            }

            /// <summary>函数 <c>ExpectPunct</c>：按参数完成对应操作。</summary>
            /// <param name="text">输入参数 <c>text</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool ExpectPunct(const char* text)
            {
                if (!IsPunct(text)) { return Fail("缺少标点"); }
                (void)Consume();
                return true;
            }

            /// <summary>函数 <c>ParseType</c>：按参数完成对应操作。</summary>
            /// <param name="type">输入参数 <c>type</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool ParseType(TsType& type)
            {
                if (Peek().Kind != CodeDom::TokenKind::Identifier)
                {
                    return Fail("需要类型名");
                }
                const StringView name(Peek().Text);
                if (name == "int") { type = TsType::Int; }
                else if (name == "float") { type = TsType::Float; }
                else if (name == "bool") { type = TsType::Bool; }
                else if (name == "void") { type = TsType::Void; }
                else { return Fail("未知类型"); }
                (void)Consume();
                return true;
            }

            /// <summary>函数 <c>TypeName</c>：按参数完成对应操作。</summary>
            /// <param name="type">输入参数 <c>type</c>。</param>
            /// <param name="out">输入参数 <c>out</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool TypeName(const TsType& type, String& out) const
            {
                switch (type)
                {
                case TsType::Int: out = String("int"); return true;
                case TsType::Float: out = String("float"); return true;
                case TsType::Bool: out = String("bool"); return true;
                case TsType::Void: out = String("void"); return true;
                }
                return false;
            }

            /// <summary>函数 <c>FindVariable</c>：按参数完成对应操作。</summary>
            /// <param name="name">输入参数 <c>name</c>。</param>
            /// <param name="type">输入参数 <c>type</c>。</param>
            /// <param name="id">输入参数 <c>id</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool FindVariable(StringView name, TsType& type,
                                            UInt32& id) const noexcept
            {
                for (SizeType s = Scopes.size(); s-- > 0; )
                {
                    for (const auto& entry : Scopes[s])
                    {
                        if (entry.Name == name)
                        {
                            type = entry.Type;
                            id = entry.Id;
                            return true;
                        }
                    }
                }
                return false;
            }

            /// <summary>函数 <c>DeclareVariable</c>：按参数完成对应操作。</summary>
            /// <param name="name">输入参数 <c>name</c>。</param>
            /// <param name="type">输入参数 <c>type</c>。</param>
            /// <param name="id">输入参数 <c>id</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool DeclareVariable(const String& name, TsType type,
                                               UInt32& id)
            {
                if (Scopes.empty()) { return Fail("内部作用域错误"); }
                for (const auto& entry : Scopes.back())
                {
                    if (entry.Name == name) { return Fail("变量重复声明"); }
                }
                id = Program.InternName(StringView(name));
                Scopes.back().push_back({name, type, id});
                return true;
            }

            /// <summary>函数 <c>FindFunction</c>：按参数完成对应操作。</summary>
            /// <param name="name">输入参数 <c>name</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] const Function* FindFunction(StringView name) const noexcept
            {
                for (const Function& function : Program.functions_)
                {
                    if (function.Name == name) { return &function; }
                }
                return nullptr;
            }

            /// <summary>函数 <c>Assignable</c>：按参数完成对应操作。</summary>
            /// <param name="from">输入参数 <c>from</c>。</param>
            /// <param name="to">输入参数 <c>to</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool Assignable(TsType from, TsType to) const noexcept
            {
                return from == to || (from == TsType::Int && to == TsType::Float);
            }

            /// <summary>函数 <c>AddExpr</c>：按参数完成对应操作。</summary>
            /// <param name="expr">输入参数 <c>expr</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] UInt32 AddExpr(const Expr& expr)
            {
                Program.expressions_.push_back(expr);
                return static_cast<UInt32>(Program.expressions_.size() - 1);
            }

            /// <summary>函数 <c>AddStmt</c>：按参数完成对应操作。</summary>
            /// <param name="stmt">输入参数 <c>stmt</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] UInt32 AddStmt(const Stmt& stmt)
            {
                Program.statements_.push_back(stmt);
                return static_cast<UInt32>(Program.statements_.size() - 1);
            }

            /// <summary>函数 <c>Folded</c>：按参数完成对应操作。</summary>
            /// <param name="value">输入参数 <c>value</c>。</param>
            /// <param name="line">输入参数 <c>line</c>。</param>
            /// <param name="column">输入参数 <c>column</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] UInt32 Folded(Int64 value, Int64 line, Int64 column)
            {
                Expr expr;
                expr.Kind = ExprKind::IntLiteral;
                expr.Type = TsType::Int;
                expr.Int = value;
                expr.Constant = true;
                expr.Line = line;
                expr.Column = column;
                return AddExpr(expr);
            }
            /// <summary>函数 <c>Folded</c>：按参数完成对应操作。</summary>
            /// <param name="value">输入参数 <c>value</c>。</param>
            /// <param name="line">输入参数 <c>line</c>。</param>
            /// <param name="column">输入参数 <c>column</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] UInt32 Folded(Float64 value, Int64 line, Int64 column)
            {
                Expr expr;
                expr.Kind = ExprKind::FloatLiteral;
                expr.Type = TsType::Float;
                expr.Float = value;
                expr.Constant = true;
                expr.Line = line;
                expr.Column = column;
                return AddExpr(expr);
            }
            /// <summary>函数 <c>Folded</c>：按参数完成对应操作。</summary>
            /// <param name="value">输入参数 <c>value</c>。</param>
            /// <param name="line">输入参数 <c>line</c>。</param>
            /// <param name="column">输入参数 <c>column</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] UInt32 Folded(bool value, Int64 line, Int64 column)
            {
                Expr expr;
                expr.Kind = ExprKind::BoolLiteral;
                expr.Type = TsType::Bool;
                expr.Bool = value;
                expr.Constant = true;
                expr.Line = line;
                expr.Column = column;
                return AddExpr(expr);
            }

            /// <summary>函数 <c>MakeUnary</c>：按参数完成对应操作。</summary>
            /// <param name="op">输入参数 <c>op</c>。</param>
            /// <param name="operand">输入参数 <c>operand</c>。</param>
            /// <param name="line">输入参数 <c>line</c>。</param>
            /// <param name="column">输入参数 <c>column</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] UInt32 MakeUnary(Operator op, UInt32 operand, Int64 line, Int64 column)
            {
                const Expr& inner = Program.expressions_[operand];
                TsType type = TsType::Void;
                if (op == Operator::Negate)
                {
                    if (inner.Type != TsType::Int && inner.Type != TsType::Float)
                    {
                        (void)Fail("一元负号需要数值");
                        return 0;
                    }
                    type = inner.Type;
                }
                else
                {
                    if (inner.Type != TsType::Bool)
                    {
                        (void)Fail("! 需要 bool");
                        return 0;
                    }
                    type = TsType::Bool;
                }
                if (inner.Constant)
                {
                    if (op == Operator::Negate)
                    {
                        if (inner.Type == TsType::Int)
                        {
                            return Folded(static_cast<Int64>(0ull
                                - static_cast<UInt64>(inner.Int)), line, column);
                        }
                        return Folded(-inner.Float, line, column);
                    }
                    return Folded(!inner.Bool, line, column);
                }
                Expr expr;
                expr.Kind = ExprKind::Unary;
                expr.Op = op;
                expr.Type = type;
                expr.Left = operand;
                expr.Line = line;
                expr.Column = column;
                return AddExpr(expr);
            }

            /// <summary>函数 <c>MakeBinary</c>：按参数完成对应操作。</summary>
            /// <param name="op">输入参数 <c>op</c>。</param>
            /// <param name="left">输入参数 <c>left</c>。</param>
            /// <param name="right">输入参数 <c>right</c>。</param>
            /// <param name="line">输入参数 <c>line</c>。</param>
            /// <param name="column">输入参数 <c>column</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] UInt32 MakeBinary(Operator op, UInt32 left, UInt32 right,
                                            Int64 line, Int64 column)
            {
                const Expr& a = Program.expressions_[left];
                const Expr& b = Program.expressions_[right];
                const TsType numeric = (a.Type == TsType::Float || b.Type == TsType::Float)
                    ? TsType::Float : TsType::Int;
                TsType result = TsType::Void;
                switch (op)
                {
                case Operator::Add:
                case Operator::Subtract:
                case Operator::Multiply:
                case Operator::Divide:
                    if ((a.Type != TsType::Int && a.Type != TsType::Float)
                        || (b.Type != TsType::Int && b.Type != TsType::Float))
                    {
                        (void)Fail("算术运算需要数值");
                        return 0;
                    }
                    result = numeric;
                    break;
                case Operator::Modulo:
                    if (a.Type != TsType::Int || b.Type != TsType::Int)
                    {
                        (void)Fail("% 需要两个 int");
                        return 0;
                    }
                    result = TsType::Int;
                    break;
                case Operator::Less:
                case Operator::LessEqual:
                case Operator::Greater:
                case Operator::GreaterEqual:
                    if ((a.Type != TsType::Int && a.Type != TsType::Float)
                        || (b.Type != TsType::Int && b.Type != TsType::Float))
                    {
                        (void)Fail("比较需要数值");
                        return 0;
                    }
                    result = TsType::Bool;
                    break;
                case Operator::Equal:
                case Operator::NotEqual:
                    if (!Assignable(a.Type, b.Type) && !Assignable(b.Type, a.Type))
                    {
                        (void)Fail("== 两侧类型不兼容");
                        return 0;
                    }
                    result = TsType::Bool;
                    break;
                case Operator::And:
                case Operator::Or:
                    if (a.Type != TsType::Bool || b.Type != TsType::Bool)
                    {
                        (void)Fail("逻辑运算需要 bool");
                        return 0;
                    }
                    result = TsType::Bool;
                    break;
                default:
                    break;
                }
                if (a.Constant && b.Constant)
                {
                    if (result == TsType::Bool)
                    {
                        const bool av = (a.Type == TsType::Bool) ? a.Bool : false;
                        const bool bv = (b.Type == TsType::Bool) ? b.Bool : false;
                        const Float64 an = (a.Type == TsType::Int)
                            ? static_cast<Float64>(a.Int) : a.Float;
                        const Float64 bn = (b.Type == TsType::Int)
                            ? static_cast<Float64>(b.Int) : b.Float;
                        bool folded = false;
                        bool value = false;
                        switch (op)
                        {
                        case Operator::Less: value = an < bn; folded = true; break;
                        case Operator::LessEqual: value = an <= bn; folded = true; break;
                        case Operator::Greater: value = an > bn; folded = true; break;
                        case Operator::GreaterEqual: value = an >= bn; folded = true; break;
                        case Operator::Equal:
                            value = (a.Type == TsType::Bool) ? (av == bv) : (an == bn);
                            folded = true;
                            break;
                        case Operator::NotEqual:
                            value = (a.Type == TsType::Bool) ? (av != bv) : (an != bn);
                            folded = true;
                            break;
                        case Operator::And: value = av && bv; folded = true; break;
                        case Operator::Or: value = av || bv; folded = true; break;
                        default: break;
                        }
                        if (folded) { return Folded(value, line, column); }
                    }
                    if (result == TsType::Int)
                    {
                        const Int64 av = a.Int;
                        const Int64 bv = b.Int;
                        switch (op)
                        {
                        case Operator::Add:
                            return Folded(static_cast<Int64>(static_cast<UInt64>(av)
                                                             + static_cast<UInt64>(bv)),
                                          line, column);
                        case Operator::Subtract:
                            return Folded(static_cast<Int64>(static_cast<UInt64>(av)
                                                             - static_cast<UInt64>(bv)),
                                          line, column);
                        case Operator::Multiply:
                            return Folded(static_cast<Int64>(static_cast<UInt64>(av)
                                                             * static_cast<UInt64>(bv)),
                                          line, column);
                        case Operator::Modulo:
                            if (bv == 0) { break; }
                            return Folded(WrapMod(av, bv), line, column);
                        case Operator::Divide:
                            if (bv == 0) { break; }
                            return Folded(WrapDiv(av, bv), line, column);
                        default: break;
                        }
                    }
                    if (result == TsType::Float)
                    {
                        const Float64 av = (a.Type == TsType::Int)
                            ? static_cast<Float64>(a.Int) : a.Float;
                        const Float64 bv = (b.Type == TsType::Int)
                            ? static_cast<Float64>(b.Int) : b.Float;
                        switch (op)
                        {
                        case Operator::Add: return Folded(av + bv, line, column);
                        case Operator::Subtract: return Folded(av - bv, line, column);
                        case Operator::Multiply: return Folded(av * bv, line, column);
                        case Operator::Divide: return Folded(av / bv, line, column);
                        default: break;
                        }
                    }
                }
                Expr expr;
                expr.Kind = ExprKind::Binary;
                expr.Op = op;
                expr.Type = result;
                expr.Left = left;
                expr.Right = right;
                expr.Line = line;
                expr.Column = column;
                return AddExpr(expr);
            }

            /// <summary>函数 <c>ParsePrimary</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] UInt32 ParsePrimary()
            {
                const CodeDom::Token token = Peek();
                if (token.Kind == CodeDom::TokenKind::Number)
                {
                    (void)Consume();
                    const StringView text(token.Text);
                    bool isFloat = false;
                    for (SizeType i = 0; i < text.Length(); ++i)
                    {
                        if (text[i] == '.') { isFloat = true; break; }
                    }
                    if (isFloat)
                    {
                        Float64 value = 0.0;
                        Float64 fraction = 0.1;
                        bool afterDot = false;
                        for (SizeType i = 0; i < text.Length(); ++i)
                        {
                            if (text[i] == '.') { afterDot = true; continue; }
                            const Float64 digit = static_cast<Float64>(text[i] - '0');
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
                        return Folded(value, token.Line, token.Column);
                    }
                    Int64 value = 0;
                    for (SizeType i = 0; i < text.Length(); ++i)
                    {
                        const Int64 digit = static_cast<Int64>(text[i] - '0');
                        if (value > (9223372036854775807LL - digit) / 10)
                        {
                            (void)Fail(token, "整数常量溢出");
                            return 0;
                        }
                        value = value * 10 + digit;
                    }
                    return Folded(value, token.Line, token.Column);
                }
                if (token.Kind == CodeDom::TokenKind::Identifier)
                {
                    const StringView name(token.Text);
                    if (name == "true" || name == "false")
                    {
                        (void)Consume();
                        return Folded(name == "true", token.Line, token.Column);
                    }
                    // 函数调用
                    if (IsPunctAt(1, "("))
                    {
                        const Function* function = FindFunction(name);
                        if (function == nullptr)
                        {
                            (void)Fail(token, "未声明的函数");
                            return 0;
                        }
                        (void)Consume();
                        (void)Consume();
                        Expr expr;
                        expr.Kind = ExprKind::Call;
                        expr.Name = String(name);
                        expr.Type = function->ReturnType;
                        expr.FunctionIndex = static_cast<UInt32>(
                            function - Program.functions_.data());
                        expr.Line = token.Line;
                        expr.Column = token.Column;
                        SizeType argument = 0;
                        if (!IsPunct(")"))
                        {
                            for (;;)
                            {
                                const UInt32 value = ParseExpression();
                                if (value == 0 && Diagnostic.Message.Length() != 0) { return 0; }
                                if (argument >= function->Parameters.size())
                                {
                                    (void)Fail(token, "实参过多");
                                    return 0;
                                }
                                if (!Assignable(Program.expressions_[value].Type,
                                                function->Parameters[argument].Type))
                                {
                                    (void)Fail(token, "实参类型不匹配");
                                    return 0;
                                }
                                expr.Arguments.push_back(value);
                                ++argument;
                                if (!IsPunct(",")) { break; }
                                (void)Consume();
                            }
                        }
                        if (argument != function->Parameters.size())
                        {
                            (void)Fail(token, "实参数量不匹配");
                            return 0;
                        }
                        if (!IsPunct(")"))
                        {
                            (void)Fail("缺少右括号");
                            return 0;
                        }
                        (void)Consume();
                        return AddExpr(expr);
                    }
                    (void)Consume();
                    TsType type = TsType::Void;
                    UInt32 variableId = 0;
                    if (!FindVariable(name, type, variableId))
                    {
                        (void)Fail(token, "未声明的变量");
                        return 0;
                    }
                    Expr expr;
                    expr.Kind = ExprKind::Variable;
                    expr.Type = type;
                    expr.Name = String(name);
                    expr.VariableId = variableId;
                    expr.Line = token.Line;
                    expr.Column = token.Column;
                    return AddExpr(expr);
                }
                if (token.Kind == CodeDom::TokenKind::Punctuator
                    && StringView(token.Text) == "(")
                {
                    (void)Consume();
                    const UInt32 inner = ParseExpression();
                    if (inner == 0 && Diagnostic.Message.Length() != 0) { return 0; }
                    if (!IsPunct(")"))
                    {
                        (void)Fail("缺少右括号");
                        return 0;
                    }
                    (void)Consume();
                    return inner;
                }
                (void)Fail("需要表达式");
                return 0;
            }

            /// <summary>函数 <c>ParseUnary</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] UInt32 ParseUnary()
            {
                const CodeDom::Token token = Peek();
                if (token.Kind == CodeDom::TokenKind::Punctuator)
                {
                    const StringView text(token.Text);
                    if (text == "-" || text == "!")
                    {
                        (void)Consume();
                        const UInt32 operand = ParseUnary();
                        if (operand == 0 && Diagnostic.Message.Length() != 0) { return 0; }
                        return MakeUnary(text == "-" ? Operator::Negate : Operator::Not,
                                         operand, token.Line, token.Column);
                    }
                }
                return ParsePrimary();
            }

            /// <summary>函数 <c>ParseMultiplicative</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] UInt32 ParseMultiplicative()
            {
                UInt32 left = ParseUnary();
                if (left == 0 && Diagnostic.Message.Length() != 0) { return 0; }
                for (;;)
                {
                    if (Peek().Kind != CodeDom::TokenKind::Punctuator) { return left; }
                    const StringView text(Peek().Text);
                    Operator op = Operator::Multiply;
                    if (text == "*") { op = Operator::Multiply; }
                    else if (text == "/") { op = Operator::Divide; }
                    else if (text == "%") { op = Operator::Modulo; }
                    else { return left; }
                    const CodeDom::Token opToken = Consume();
                    const UInt32 right = ParseUnary();
                    if (right == 0 && Diagnostic.Message.Length() != 0) { return 0; }
                    left = MakeBinary(op, left, right, opToken.Line, opToken.Column);
                    if (left == 0 && Diagnostic.Message.Length() != 0) { return 0; }
                }
            }

            /// <summary>函数 <c>ParseAdditive</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] UInt32 ParseAdditive()
            {
                UInt32 left = ParseMultiplicative();
                if (left == 0 && Diagnostic.Message.Length() != 0) { return 0; }
                for (;;)
                {
                    if (Peek().Kind != CodeDom::TokenKind::Punctuator) { return left; }
                    const StringView text(Peek().Text);
                    Operator op = Operator::Add;
                    if (text == "+") { op = Operator::Add; }
                    else if (text == "-") { op = Operator::Subtract; }
                    else { return left; }
                    const CodeDom::Token opToken = Consume();
                    const UInt32 right = ParseMultiplicative();
                    if (right == 0 && Diagnostic.Message.Length() != 0) { return 0; }
                    left = MakeBinary(op, left, right, opToken.Line, opToken.Column);
                    if (left == 0 && Diagnostic.Message.Length() != 0) { return 0; }
                }
            }

            /// <summary>函数 <c>ParseRelational</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] UInt32 ParseRelational()
            {
                UInt32 left = ParseAdditive();
                if (left == 0 && Diagnostic.Message.Length() != 0) { return 0; }
                for (;;)
                {
                    if (Peek().Kind != CodeDom::TokenKind::Punctuator) { return left; }
                    const StringView text(Peek().Text);
                    Operator op = Operator::Less;
                    bool matched = true;
                    if (text == "<" && IsPunctAt(1, "=")) { op = Operator::LessEqual; }
                    else if (text == ">" && IsPunctAt(1, "=")) { op = Operator::GreaterEqual; }
                    else if (text == "<") { op = Operator::Less; }
                    else if (text == ">") { op = Operator::Greater; }
                    else { matched = false; }
                    if (!matched) { return left; }
                    const CodeDom::Token opToken = Consume();
                    if (op == Operator::LessEqual || op == Operator::GreaterEqual)
                    {
                        (void)Consume();
                    }
                    const UInt32 right = ParseAdditive();
                    if (right == 0 && Diagnostic.Message.Length() != 0) { return 0; }
                    left = MakeBinary(op, left, right, opToken.Line, opToken.Column);
                    if (left == 0 && Diagnostic.Message.Length() != 0) { return 0; }
                }
            }

            /// <summary>函数 <c>ParseEquality</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] UInt32 ParseEquality()
            {
                UInt32 left = ParseRelational();
                if (left == 0 && Diagnostic.Message.Length() != 0) { return 0; }
                for (;;)
                {
                    if (!IsPunct("=") || !IsPunctAt(1, "="))
                    {
                        if (!IsPunct("!") || !IsPunctAt(1, "=")) { return left; }
                    }
                    const bool equality = IsPunct("=");
                    const CodeDom::Token opToken = Consume();
                    (void)Consume();
                    const UInt32 right = ParseRelational();
                    if (right == 0 && Diagnostic.Message.Length() != 0) { return 0; }
                    left = MakeBinary(equality ? Operator::Equal : Operator::NotEqual,
                                      left, right, opToken.Line, opToken.Column);
                    if (left == 0 && Diagnostic.Message.Length() != 0) { return 0; }
                }
            }

            /// <summary>函数 <c>ParseAnd</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] UInt32 ParseAnd()
            {
                UInt32 left = ParseEquality();
                if (left == 0 && Diagnostic.Message.Length() != 0) { return 0; }
                while (IsPunct("&") && IsPunctAt(1, "&"))
                {
                    const CodeDom::Token opToken = Consume();
                    (void)Consume();
                    const UInt32 right = ParseEquality();
                    if (right == 0 && Diagnostic.Message.Length() != 0) { return 0; }
                    left = MakeBinary(Operator::And, left, right,
                                      opToken.Line, opToken.Column);
                    if (left == 0 && Diagnostic.Message.Length() != 0) { return 0; }
                }
                return left;
            }

            /// <summary>函数 <c>ParseOr</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] UInt32 ParseOr()
            {
                UInt32 left = ParseAnd();
                if (left == 0 && Diagnostic.Message.Length() != 0) { return 0; }
                while (IsPunct("|") && IsPunctAt(1, "|"))
                {
                    const CodeDom::Token opToken = Consume();
                    (void)Consume();
                    const UInt32 right = ParseAnd();
                    if (right == 0 && Diagnostic.Message.Length() != 0) { return 0; }
                    left = MakeBinary(Operator::Or, left, right,
                                      opToken.Line, opToken.Column);
                    if (left == 0 && Diagnostic.Message.Length() != 0) { return 0; }
                }
                return left;
            }

            /// <summary>函数 <c>ParseExpression</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] UInt32 ParseExpression() { return ParseOr(); }

            /// <summary>主体是否在顶层直接声明变量。</summary>
            [[nodiscard]] bool BodyHasLet(const std::vector<UInt32>& body) const noexcept
            {
                for (UInt32 index : body)
                {
                    if (Program.statements_[index].Kind == StmtKind::Let)
                    {
                        return true;
                    }
                }
                return false;
            }

            /// <summary>函数 <c>ParseBlock</c>：按参数完成对应操作。</summary>
            /// <param name="body">输入参数 <c>body</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool ParseBlock(std::vector<UInt32>& body)
            {
                if (!ExpectPunct("{")) { return false; }
                Scopes.push_back({});
                while (!IsPunct("}"))
                {
                    if (Peek().Kind == CodeDom::TokenKind::End)
                    {
                        Scopes.pop_back();
                        return Fail("缺少右大括号");
                    }
                    if (!ParseStatement(body)) { Scopes.pop_back(); return false; }
                }
                (void)Consume();
                Scopes.pop_back();
                return true;
            }

            /// <summary>函数 <c>ParseStatement</c>：按参数完成对应操作。</summary>
            /// <param name="body">输入参数 <c>body</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool ParseStatement(std::vector<UInt32>& body)
            {
                if (++Depth > 128) { return Fail("语句嵌套过深"); }
                const CodeDom::Token token = Peek();
                if (token.Kind == CodeDom::TokenKind::Identifier)
                {
                    const StringView keyword(token.Text);
                    if (keyword == "let")
                    {
                        (void)Consume();
                        if (Peek().Kind != CodeDom::TokenKind::Identifier)
                        {
                            return Fail("需要变量名");
                        }
                        const String name(Peek().Text);
                        (void)Consume();
                        if (!ExpectPunct(":")) { return false; }
                        TsType declared = TsType::Void;
                        if (!ParseType(declared) || declared == TsType::Void)
                        {
                            return Fail("变量不能声明为 void");
                        }
                        if (!ExpectPunct("=")) { return false; }
                        const UInt32 value = ParseExpression();
                        if (value == 0 && Diagnostic.Message.Length() != 0) { return false; }
                        if (!Assignable(Program.expressions_[value].Type, declared))
                        {
                            return Fail(token, "初始化类型不匹配");
                        }
                        if (!ExpectPunct(";")) { return false; }
                        UInt32 variableId = 0;
                        if (!DeclareVariable(name, declared, variableId)) { return false; }
                        Stmt stmt;
                        stmt.Kind = StmtKind::Let;
                        stmt.Name = name;
                        stmt.VariableId = variableId;
                        stmt.Declared = declared;
                        stmt.Value = value;
                        stmt.Line = token.Line;
                        stmt.Column = token.Column;
                        body.push_back(AddStmt(stmt));
                        --Depth;
                        return true;
                    }
                    if (keyword == "if")
                    {
                        (void)Consume();
                        if (!ExpectPunct("(")) { return false; }
                        const UInt32 condition = ParseExpression();
                        if (condition == 0 && Diagnostic.Message.Length() != 0) { return false; }
                        if (Program.expressions_[condition].Type != TsType::Bool)
                        {
                            return Fail(token, "if 条件必须是 bool");
                        }
                        if (!ExpectPunct(")")) { return false; }
                        Stmt stmt;
                        stmt.Kind = StmtKind::If;
                        stmt.Condition = condition;
                        stmt.Line = token.Line;
                        stmt.Column = token.Column;
                        if (!ParseBlock(stmt.Body)) { return false; }
                        if (Peek().Kind == CodeDom::TokenKind::Identifier
                            && StringView(Peek().Text) == "else")
                        {
                            (void)Consume();
                            if (!ParseBlock(stmt.ElseBody)) { return false; }
                        }
                        stmt.NeedsScope = BodyHasLet(stmt.Body) || BodyHasLet(stmt.ElseBody);
                        body.push_back(AddStmt(stmt));
                        --Depth;
                        return true;
                    }
                    if (keyword == "while")
                    {
                        (void)Consume();
                        if (!ExpectPunct("(")) { return false; }
                        const UInt32 condition = ParseExpression();
                        if (condition == 0 && Diagnostic.Message.Length() != 0) { return false; }
                        if (Program.expressions_[condition].Type != TsType::Bool)
                        {
                            return Fail(token, "while 条件必须是 bool");
                        }
                        if (!ExpectPunct(")")) { return false; }
                        Stmt stmt;
                        stmt.Kind = StmtKind::While;
                        stmt.Condition = condition;
                        stmt.Line = token.Line;
                        stmt.Column = token.Column;
                        if (!ParseBlock(stmt.Body)) { return false; }
                        stmt.NeedsScope = BodyHasLet(stmt.Body);
                        body.push_back(AddStmt(stmt));
                        --Depth;
                        return true;
                    }
                    if (keyword == "return")
                    {
                        if (CurrentFunction < 0)
                        {
                            return Fail("return 只能出现在函数内");
                        }
                        (void)Consume();
                        const Function& function =
                            Program.functions_[static_cast<SizeType>(CurrentFunction)];
                        Stmt stmt;
                        stmt.Kind = StmtKind::Return;
                        stmt.Line = token.Line;
                        stmt.Column = token.Column;
                        if (IsPunct(";"))
                        {
                            if (function.ReturnType != TsType::Void)
                            {
                                return Fail("非 void 函数必须返回值");
                            }
                            (void)Consume();
                        }
                        else
                        {
                            if (function.ReturnType == TsType::Void)
                            {
                                return Fail("void 函数不能返回值");
                            }
                            const UInt32 value = ParseExpression();
                            if (value == 0 && Diagnostic.Message.Length() != 0) { return false; }
                            if (!Assignable(Program.expressions_[value].Type, function.ReturnType))
                            {
                                return Fail(token, "返回值类型不匹配");
                            }
                            if (!ExpectPunct(";")) { return false; }
                            stmt.Value = value;
                        }
                        body.push_back(AddStmt(stmt));
                        --Depth;
                        return true;
                    }
                    // 赋值：IDENT = expr;
                    if (IsPunctAt(1, "=") && !IsPunctAt(2, "="))
                    {
                        const String name(token.Text);
                        TsType existing = TsType::Void;
                        UInt32 variableId = 0;
                        if (!FindVariable(keyword, existing, variableId))
                        {
                            return Fail(token, "赋值目标未声明");
                        }
                        (void)Consume();
                        (void)Consume();
                        const UInt32 value = ParseExpression();
                        if (value == 0 && Diagnostic.Message.Length() != 0) { return false; }
                        if (!Assignable(Program.expressions_[value].Type, existing))
                        {
                            return Fail(token, "赋值类型不匹配");
                        }
                        if (!ExpectPunct(";")) { return false; }
                        Stmt stmt;
                        stmt.Kind = StmtKind::Assign;
                        stmt.Name = name;
                        stmt.VariableId = variableId;
                        stmt.Value = value;
                        stmt.Line = token.Line;
                        stmt.Column = token.Column;
                        body.push_back(AddStmt(stmt));
                        --Depth;
                        return true;
                    }
                }
                --Depth;
                return Fail("无法识别的语句");
            }

            /// <summary>函数 <c>ParseFunction</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool ParseFunction()
            {
                const CodeDom::Token keyword = Consume();
                if (Peek().Kind != CodeDom::TokenKind::Identifier)
                {
                    return Fail("需要函数名");
                }
                Function function;
                function.Name = String(Peek().Text);
                (void)Consume();
                if (FindFunction(function.Name) != nullptr)
                {
                    return Fail(keyword, "函数重复声明");
                }
                if (!ExpectPunct("(")) { return false; }
                if (!IsPunct(")"))
                {
                    for (;;)
                    {
                        if (Peek().Kind != CodeDom::TokenKind::Identifier)
                        {
                            return Fail("需要参数名");
                        }
                        const String parameter(Peek().Text);
                        (void)Consume();
                        if (!ExpectPunct(":")) { return false; }
                        TsType type = TsType::Void;
                        if (!ParseType(type) || type == TsType::Void)
                        {
                            return Fail("参数不能是 void");
                        }
                        for (const auto& existing : function.Parameters)
                        {
                            if (existing.Name == parameter)
                            {
                                return Fail("参数重复");
                            }
                        }
                        Parameter info;
                        info.Name = parameter;
                        info.Type = type;
                        info.Id = Program.InternName(StringView(parameter));
                        function.Parameters.push_back(std::move(info));
                        if (!IsPunct(",")) { break; }
                        (void)Consume();
                    }
                }
                if (!ExpectPunct(")")) { return false; }
                if (IsPunct("-") && IsPunctAt(1, ">"))
                {
                    (void)Consume();
                    (void)Consume();
                    if (!ParseType(function.ReturnType)) { return false; }
                }
                // 先注册签名，允许函数体内部递归调用自身。
                Program.functions_.push_back(function);
                CurrentFunction = static_cast<Int32>(Program.functions_.size() - 1);
                Scopes.push_back({});
                for (const Parameter& parameter : function.Parameters)
                {
                    Scopes.back().push_back({parameter.Name, parameter.Type, parameter.Id});
                }
                if (!ExpectPunct("{"))
                {
                    Scopes.pop_back();
                    CurrentFunction = -1;
                    return false;
                }
                while (!IsPunct("}"))
                {
                    if (Peek().Kind == CodeDom::TokenKind::End)
                    {
                        Scopes.pop_back();
                        CurrentFunction = -1;
                        return Fail("函数缺少右大括号");
                    }
                    if (!ParseStatement(Program.functions_.back().Body))
                    {
                        Scopes.pop_back();
                        CurrentFunction = -1;
                        return false;
                    }
                }
                (void)Consume();
                Scopes.pop_back();
                CurrentFunction = -1;
                return true;
            }

            /// <summary>函数 <c>ParseProgram</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            [[nodiscard]] bool ParseProgram()
            {
                Scopes.push_back({});
                while (Peek().Kind != CodeDom::TokenKind::End)
                {
                    if (Peek().Kind == CodeDom::TokenKind::Invalid)
                    {
                        return Fail("非法字符");
                    }
                    if (Peek().Kind == CodeDom::TokenKind::Identifier
                        && StringView(Peek().Text) == "fn")
                    {
                        if (!ParseFunction()) { return false; }
                        continue;
                    }
                    if (!ParseStatement(Program.topLevel_)) { return false; }
                }
                return true;
            }
        };

        // ------------------------------------------------------------------
        //  运行时
        // ------------------------------------------------------------------
        [[nodiscard]] bool LookupValue(const std::vector<Scope>& scopes, UInt32 id,
                                       TsValue& value) const
        {
            for (SizeType s = scopes.size(); s-- > 0; )
            {
                for (const auto& entry : scopes[s])
                {
                    if (entry.first == id)
                    {
                        value = entry.second;
                        return true;
                    }
                }
            }
            for (const auto& entry : globals_)
            {
                if (entry.first == id)
                {
                    value = entry.second;
                    return true;
                }
            }
            return false;
        }

        bool AssignValue(std::vector<Scope>& scopes, UInt32 id, const TsValue& value)
        {
            for (SizeType s = scopes.size(); s-- > 0; )
            {
                for (auto& entry : scopes[s])
                {
                    if (entry.first == id)
                    {
                        entry.second = value;
                        return true;
                    }
                }
            }
            for (auto& entry : globals_)
            {
                if (entry.first == id)
                {
                    entry.second = value;
                    return true;
                }
            }
            return false;
        }

        /// <summary>执行结果：0 正常，1 return，-1 错误。</summary>
        int Execute(const std::vector<UInt32>& body, std::vector<Scope>& scopes,
                    SizeType depth, bool topLevel, TsDiagnostic& diagnostic)
        {
            if (depth > MaxDepth)
            {
                diagnostic.Message = String("调用深度超限");
                return -1;
            }
            for (UInt32 index : body)
            {
                if (++steps_ > stepLimit_)
                {
                    diagnostic.Message = String("执行步数超限");
                    return -1;
                }
                const Stmt& stmt = statements_[index];
                switch (stmt.Kind)
                {
                case StmtKind::Let:
                {
                    TsValue value;
                    if (!Eval(stmt.Value, scopes, depth, value, diagnostic)) { return -1; }
                    if (topLevel && scopes.empty())
                    {
                        globals_.push_back({stmt.VariableId, value});
                    }
                    else { scopes.back().push_back({stmt.VariableId, value}); }
                    break;
                }
                case StmtKind::Assign:
                {
                    TsValue value;
                    if (!Eval(stmt.Value, scopes, depth, value, diagnostic)) { return -1; }
                    if (!AssignValue(scopes, stmt.VariableId, value))
                    {
                        diagnostic.Message = String("运行时找不到变量");
                        return -1;
                    }
                    break;
                }
                case StmtKind::If:
                {
                    TsValue condition;
                    if (!Eval(stmt.Condition, scopes, depth, condition, diagnostic)) { return -1; }
                    const auto& branch = condition.Bool ? stmt.Body : stmt.ElseBody;
                    if (stmt.NeedsScope) { scopes.push_back({}); }
                    const int result = Execute(branch, scopes, depth + 1, false, diagnostic);
                    if (stmt.NeedsScope) { scopes.pop_back(); }
                    if (result != 0) { return result; }
                    break;
                }
                case StmtKind::While:
                {
                    for (;;)
                    {
                        if (++steps_ > stepLimit_)
                        {
                            diagnostic.Message = String("执行步数超限");
                            return -1;
                        }
                        TsValue condition;
                        if (!Eval(stmt.Condition, scopes, depth, condition, diagnostic))
                        {
                            return -1;
                        }
                        if (!condition.Bool) { break; }
                        if (stmt.NeedsScope) { scopes.push_back({}); }
                        const int result = Execute(stmt.Body, scopes, depth + 1, false,
                                                   diagnostic);
                        if (stmt.NeedsScope) { scopes.pop_back(); }
                        if (result != 0) { return result; }
                    }
                    break;
                }
                case StmtKind::Return:
                {
                    pendingReturn_ = TsValue{};
                    if (stmt.Value != 0)
                    {
                        if (!Eval(stmt.Value, scopes, depth, pendingReturn_, diagnostic))
                        {
                            return -1;
                        }
                    }
                    return 1;
                }
                }
            }
            return 0;
        }

        bool Eval(UInt32 index, std::vector<Scope>& scopes, SizeType depth, TsValue& result,
                  TsDiagnostic& diagnostic)
        {
            if (++steps_ > stepLimit_)
            {
                diagnostic.Message = String("执行步数超限");
                return false;
            }
            const Expr& expr = expressions_[index];
            switch (expr.Kind)
            {
            case ExprKind::IntLiteral:
                result = TsValue::FromInt(expr.Int);
                return true;
            case ExprKind::FloatLiteral:
                result = TsValue::FromFloat(expr.Float);
                return true;
            case ExprKind::BoolLiteral:
                result = TsValue::FromBool(expr.Bool);
                return true;
            case ExprKind::Variable:
                if (!LookupValue(scopes, expr.VariableId, result))
                {
                    diagnostic.Message = String("运行时找不到变量");
                    return false;
                }
                return true;
            case ExprKind::Unary:
            {
                TsValue operand;
                if (!Eval(expr.Left, scopes, depth, operand, diagnostic)) { return false; }
                if (expr.Op == Operator::Negate)
                {
                    if (operand.Type == TsType::Int)
                    {
                        result = TsValue::FromInt(static_cast<Int64>(0ull
                            - static_cast<UInt64>(operand.Int)));
                    }
                    else
                    {
                        result = TsValue::FromFloat(-operand.Float);
                    }
                }
                else
                {
                    result = TsValue::FromBool(!operand.Bool);
                }
                return true;
            }
            case ExprKind::Binary:
            {
                TsValue left;
                if (!Eval(expr.Left, scopes, depth, left, diagnostic)) { return false; }
                if (expr.Op == Operator::And && !left.Bool)
                {
                    result = TsValue::FromBool(false);
                    return true;
                }
                if (expr.Op == Operator::Or && left.Bool)
                {
                    result = TsValue::FromBool(true);
                    return true;
                }
                TsValue right;
                if (!Eval(expr.Right, scopes, depth, right, diagnostic)) { return false; }
                return ApplyBinary(expr, left, right, result, diagnostic);
            }
            case ExprKind::Call:
            {
                if (expr.FunctionIndex >= functions_.size())
                {
                    diagnostic.Message = String("运行时找不到函数");
                    return false;
                }
                const Function& function = functions_[expr.FunctionIndex];
                const UInt32 frameIndex = AcquireCallFrame();
                CallScopes& callScopes = *callScopePool_[frameIndex];
                callScopes.resize(1);
                callScopes.back().clear();
                callScopes.back().reserve(function.Parameters.size());
                for (SizeType i = 0; i < expr.Arguments.size(); ++i)
                {
                    TsValue value;
                    if (!Eval(expr.Arguments[i], scopes, depth, value, diagnostic))
                    {
                        ReleaseCallFrame(frameIndex);
                        return false;
                    }
                    if (function.Parameters[i].Type == TsType::Float
                        && value.Type == TsType::Int)
                    {
                        value = TsValue::FromFloat(static_cast<Float64>(value.Int));
                    }
                    callScopes.back().push_back({function.Parameters[i].Id, value});
                }
                // 调用深度在 Execute 内检查；参数作用域只有一层。
                const int executed = Execute(function.Body, callScopes, depth + 1, false,
                                             diagnostic);
                ReleaseCallFrame(frameIndex);
                if (executed < 0) { return false; }
                if (executed == 1)
                {
                    result = pendingReturn_;
                    if (function.ReturnType == TsType::Float
                        && result.Type == TsType::Int)
                    {
                        result = TsValue::FromFloat(static_cast<Float64>(result.Int));
                    }
                    return true;
                }
                result = TsValue{};
                if (function.ReturnType == TsType::Float) { result = TsValue::FromFloat(0.0); }
                else if (function.ReturnType == TsType::Int) { result = TsValue::FromInt(0); }
                else if (function.ReturnType == TsType::Bool) { result = TsValue::FromBool(false); }
                return true;
            }
            }
            diagnostic.Message = String("未知表达式");
            return false;
        }

        bool ApplyBinary(const Expr& expr, const TsValue& left, const TsValue& right,
                         TsValue& result, TsDiagnostic& diagnostic) const
        {
            const Float64 a = left.AsNumber();
            const Float64 b = right.AsNumber();
            switch (expr.Op)
            {
            case Operator::Add:
                if (expr.Type == TsType::Int)
                {
                    result = TsValue::FromInt(static_cast<Int64>(static_cast<UInt64>(left.Int)
                                                                 + static_cast<UInt64>(right.Int)));
                }
                else { result = TsValue::FromFloat(a + b); }
                return true;
            case Operator::Subtract:
                if (expr.Type == TsType::Int)
                {
                    result = TsValue::FromInt(static_cast<Int64>(static_cast<UInt64>(left.Int)
                                                                 - static_cast<UInt64>(right.Int)));
                }
                else { result = TsValue::FromFloat(a - b); }
                return true;
            case Operator::Multiply:
                if (expr.Type == TsType::Int)
                {
                    result = TsValue::FromInt(static_cast<Int64>(static_cast<UInt64>(left.Int)
                                                                 * static_cast<UInt64>(right.Int)));
                }
                else { result = TsValue::FromFloat(a * b); }
                return true;
            case Operator::Divide:
                if (expr.Type == TsType::Int)
                {
                    if (right.Int == 0)
                    {
                        diagnostic.Message = String("整数除以零");
                        return false;
                    }
                    result = TsValue::FromInt(WrapDiv(left.Int, right.Int));
                }
                else { result = TsValue::FromFloat(a / b); }
                return true;
            case Operator::Modulo:
                if (right.Int == 0)
                {
                    diagnostic.Message = String("整数模零");
                    return false;
                }
                result = TsValue::FromInt(WrapMod(left.Int, right.Int));
                return true;
            case Operator::Less: result = TsValue::FromBool(a < b); return true;
            case Operator::LessEqual: result = TsValue::FromBool(a <= b); return true;
            case Operator::Greater: result = TsValue::FromBool(a > b); return true;
            case Operator::GreaterEqual: result = TsValue::FromBool(a >= b); return true;
            case Operator::Equal:
            case Operator::NotEqual:
            {
                bool equal = false;
                if (left.Type == TsType::Bool && right.Type == TsType::Bool)
                {
                    equal = left.Bool == right.Bool;
                }
                else
                {
                    equal = a == b;
                }
                result = TsValue::FromBool(expr.Op == Operator::Equal ? equal : !equal);
                return true;
            }
            case Operator::And: result = TsValue::FromBool(left.Bool && right.Bool); return true;
            case Operator::Or: result = TsValue::FromBool(left.Bool || right.Bool); return true;
            case Operator::Negate:
            case Operator::Not:
                break;
            }
            diagnostic.Message = String("未知运算");
            return false;
        }
    };
}  // namespace ASL::Scripting
