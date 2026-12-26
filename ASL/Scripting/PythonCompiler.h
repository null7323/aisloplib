#pragma once

// ============================================================================
//  ASL/Scripting/PythonCompiler.h
//  Python 前端 —— Python 3 子集源码 → 与 JavaScript / Lua 共用的字节码
//
//  支持范围（可验证的子集，不是完整 CPython 实现）
//  --------------------------------------------------------------------------
//    * 缩进块：空格 / Tab 缩进、Indent / Dedent、空行与 # 注释、反斜杠续行；
//    * 声明：def 函数（含默认参数之外的形参与嵌套闭包）、return；
//    * 语句：if / elif / else、while、for ... in ...、break、continue、pass、
//      赋值与增强赋值（+= -= *= /= //= %= **= &= |= ^= &lt;&lt;= &gt;&gt;=）、
//      下标 / 属性写入、表达式语句；
//    * 表达式：or / and / not、比较（== != &lt; &lt;= &gt; &gt;=）、位运算、
//      算术（含 // 向下取整与 ** 幂）、一元正负与 ~、调用、下标、属性、
//      列表与字典字面量、f 字符串（简单花括号插值）、True / False / None；
//    * 内建：复用 ScriptRuntime 标准库（print / len / range / str / sum / min /
//      max / abs 等），并补 int / float / bool / sorted / list / dict / round / pow；
//    * 词法闭包：嵌套 def 可读写外层局部变量，共用 GetCapture / SetCapture
//      与 LocalCapture 指令；
//    * 语义：启用 LuaSemantics（0 与空串为真、% 为向下取整取模），使
//      Python 真值表与取模语义与 Python 3 一致；== 使用严格相等。
//
//  与 JavaScript / Lua 前端共用 ChunkBuilder / OpCode / VirtualMachine，
//  因此三种语言可以调用同一批宿主函数、共享同一份编译产物接口。
// ============================================================================

#include "Bytecode.h"
#include "Optimizer.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Scripting
{
    /// <summary>Python 3 子集语法前端编译器。</summary>
    class PythonCompiler final
    {
    public:
        /// <summary>禁用实例化。</summary>
        PythonCompiler() = delete;

        /// <summary>把 Python 源码编译为字节码模块。</summary>
        /// <param name="source">源码文本。</param>
        /// <returns>编译产物；失败时 Success 为 false 且带诊断。</returns>
        [[nodiscard]] static ScriptModule Compile(const std::string& source)
        {
            PythonCompiler compiler(source);
            return compiler.Run();
        }

    private:
        /// <summary>词法单元种类。</summary>
        enum class TokenKind : UInt8
        {
            /// <summary>结束。</summary>
            End = 0,
            /// <summary>标识符或关键字。</summary>
            Identifier,
            /// <summary>数值字面量。</summary>
            Number,
            /// <summary>字符串字面量。</summary>
            String,
            /// <summary>运算符或标点。</summary>
            Symbol,
            /// <summary>块缩进。</summary>
            Indent,
            /// <summary>块回退。</summary>
            Dedent,
            /// <summary>语句结束换行。</summary>
            NewLine,
        };

        /// <summary>词法单元。</summary>
        struct Token final
        {
            /// <summary>种类。</summary>
            TokenKind Kind = TokenKind::End;
            /// <summary>文本。</summary>
            std::string Text;
            /// <summary>数值。</summary>
            Float64 Number = 0.0;
            /// <summary>行号。</summary>
            Int32 Line = 1;
            /// <summary>列号。</summary>
            Int32 Column = 1;
        };

        /// <summary>循环上下文（用于回填 break / continue）。</summary>
        struct Loop final
        {
            /// <summary>break 待回填跳转列表。</summary>
            std::vector<Int32> Breaks;
            /// <summary>continue 待回填跳转列表。</summary>
            std::vector<Int32> Continues;
        };

        /// <summary>函数编译上下文。</summary>
        struct Context final
        {
            /// <summary>目标字节码块。</summary>
            ScriptChunk* Chunk = nullptr;
            /// <summary>构造器。</summary>
            ChunkBuilder* Builder = nullptr;
            /// <summary>循环栈。</summary>
            std::vector<Loop> Loops;
            /// <summary>当前函数的自由变量捕获槽。</summary>
            std::map<std::string, Int32> Captures;
            /// <summary>捕获来源表。</summary>
            std::vector<ScriptCapture> CaptureSources;
        };

        /// <summary>局部变量来源（局部环境或父捕获环境）。</summary>
        struct VariableSource final
        {
            /// <summary>是否来自直接局部环境。</summary>
            bool Local = false;
            /// <summary>环境槽号。</summary>
            Int32 Slot = -1;
        };

        /// <summary>赋值目标类别。</summary>
        enum class TargetKind : UInt8
        {
            /// <summary>无效目标。</summary>
            None = 0,
            /// <summary>局部变量。</summary>
            Local,
            /// <summary>捕获变量。</summary>
            Capture,
            /// <summary>全局变量。</summary>
            Global,
            /// <summary>属性字段。</summary>
            Field,
            /// <summary>下标元素。</summary>
            Index,
        };

        /// <summary>赋值目标描述。</summary>
        struct Target final
        {
            /// <summary>目标类别。</summary>
            TargetKind Kind = TargetKind::None;
            /// <summary>局部槽或名字 ID。</summary>
            Int32 Slot = -1;
        };

        std::string source;
        SizeType position = 0;
        Int32 line = 1;
        Int32 column = 1;
        std::vector<Token> tokens;
        SizeType current = 0;
        ScriptModule module;
        std::vector<Context> contexts;

        /// <summary>构造编译器。</summary>
        /// <param name="text">源码。</param>
        explicit PythonCompiler(const std::string& text) : source(text) {}

        /// <summary>执行编译。</summary>
        /// <returns>编译产物。</returns>
        ScriptModule Run()
        {
            Tokenize();
            const UInt32 mainIndex = ReserveChunk("<main>");
            ScriptChunk mainChunk;
            mainChunk.Name = MakeScriptString("<main>");
            ChunkBuilder mainBuilder(mainChunk, &module.Names);
            contexts.push_back(Context{&mainChunk, &mainBuilder, {}, {}, {}});
            mainBuilder.BeginScope();
            while (!AtEnd() && !Match("dedent")) { ParseStatement(); }
            mainBuilder.EndScope();
            Emit(OpCode::Halt);
            contexts.pop_back();
            module.Chunks[mainIndex] = std::move(mainChunk);
            module.LuaSemantics = true;
            module.Success = module.Diagnostics.empty();
            if (module.Success) { ScriptOptimizer::Optimize(module); }
            return std::move(module);
        }

        // ---- 词法 ---------------------------------------------------------
        /// <summary>记录诊断但不移动 token。</summary>
        /// <param name="message">消息。</param>
        /// <param name="errorLine">行号。</param>
        /// <param name="errorColumn">列号。</param>
        void Diagnose(const std::string& message, Int32 errorLine, Int32 errorColumn)
        {
            ScriptDiagnostic diagnostic;
            diagnostic.Line = errorLine;
            diagnostic.Column = errorColumn;
            diagnostic.Message = MakeScriptString(message);
            if (module.Diagnostics.size() < 64)
            {
                module.Diagnostics.push_back(std::move(diagnostic));
            }
        }

        /// <summary>在当前 token 处记录错误并前进一格。</summary>
        /// <param name="message">消息。</param>
        void Error(const std::string& message)
        {
            Diagnose(message, Peek().Line, Peek().Column);
            if (!AtEnd()) { Advance(); }
        }

        /// <summary>追加一个词法单元。</summary>
        /// <param name="kind">种类。</param>
        /// <param name="text">文本。</param>
        /// <param name="tokLine">行号。</param>
        /// <param name="tokColumn">列号。</param>
        /// <param name="number">数值。</param>
        void Push(TokenKind kind, std::string text, Int32 tokLine, Int32 tokColumn,
                  Float64 number = 0.0)
        {
            tokens.push_back(Token{kind, std::move(text), number, tokLine, tokColumn});
        }

        /// <summary>切分词法单元，处理缩进、注释与续行。</summary>
        void Tokenize()
        {
            std::vector<Int32> indents;
            indents.push_back(0);
            Int32 parenDepth = 0;
            bool atLineStart = true;
            while (position < source.size())
            {
                const Int32 tokLine = line;
                const Int32 tokColumn = column;
                const char c = source[position];
                if (atLineStart)
                {
                    Int32 indent = 0;
                    while (position < source.size() &&
                           (source[position] == ' ' || source[position] == '\t'))
                    {
                        indent += source[position] == '\t' ? 4 : 1;
                        ++position;
                        ++column;
                    }
                    if (position >= source.size() || source[position] == '\n' ||
                        source[position] == '\r' || source[position] == '#')
                    {
                        // 空行或纯注释行不产生 Indent / Dedent，但必须消费换行。
                        while (position < source.size() && source[position] != '\n')
                        {
                            ++position;
                            ++column;
                        }
                        if (position < source.size() && source[position] == '\n')
                        {
                            ++position;
                            ++line;
                            column = 1;
                            if (parenDepth == 0)
                            {
                                Push(TokenKind::NewLine, "\\n", tokLine, tokColumn);
                            }
                        }
                        continue;
                    }
                    atLineStart = false;
                    if (parenDepth == 0)
                    {
                        while (indent > indents.back())
                        {
                            indents.push_back(indent);
                            Push(TokenKind::Indent, "indent", tokLine, tokColumn);
                        }
                        while (indent < indents.back() && indents.size() > 1)
                        {
                            indents.pop_back();
                            Push(TokenKind::Dedent, "dedent", tokLine, tokColumn);
                        }
                        if (indent != indents.back())
                        {
                            Diagnose("缩进不一致", tokLine, tokColumn);
                        }
                    }
                    continue;
                }
                if (c == '\r')
                {
                    ++position;
                    continue;
                }
                if (c == '\n')
                {
                    ++line;
                    ++column;
                    ++position;
                    atLineStart = true;
                    if (parenDepth == 0) { Push(TokenKind::NewLine, "\\n", tokLine, tokColumn); }
                    continue;
                }
                if (c == ' ' || c == '\t' || c == '\v' || c == '\f')
                {
                    ++position;
                    ++column;
                    continue;
                }
                if (c == '\\')
                {
                    ++position;
                    ++column;
                    if (position < source.size() && source[position] == '\r') { ++position; }
                    if (position < source.size() && source[position] == '\n')
                    {
                        ++line;
                        column = 1;
                        ++position;
                    }
                    continue;
                }
                if (c == '#')
                {
                    while (position < source.size() && source[position] != '\n')
                    {
                        ++position;
                        ++column;
                    }
                    continue;
                }
                if (c == '"' || c == '\'' || ((c == 'f' || c == 'F') &&
                    position + 1 < source.size() &&
                    (source[position + 1] == '"' || source[position + 1] == '\'')))
                {
                    TokenizeString(tokLine, tokColumn);
                    continue;
                }
                if (std::isdigit(static_cast<unsigned char>(c)) ||
                    (c == '.' && position + 1 < source.size() &&
                     std::isdigit(static_cast<unsigned char>(source[position + 1]))))
                {
                    TokenizeNumber(tokLine, tokColumn);
                    continue;
                }
                if (std::isalpha(static_cast<unsigned char>(c)) || c == '_')
                {
                    const SizeType start = position;
                    while (position < source.size() &&
                           (std::isalnum(static_cast<unsigned char>(source[position])) ||
                            source[position] == '_'))
                    {
                        ++position;
                        ++column;
                    }
                    Push(TokenKind::Identifier, source.substr(start, position - start),
                         tokLine, tokColumn);
                    continue;
                }
                if (c == '(' || c == '[' || c == '{') { ++parenDepth; }
                if ((c == ')' || c == ']' || c == '}') && parenDepth > 0) { --parenDepth; }
                TokenizeSymbol(tokLine, tokColumn);
            }
            while (indents.size() > 1)
            {
                indents.pop_back();
                Push(TokenKind::Dedent, "dedent", line, column);
            }
            Push(TokenKind::End, "", line, column);
        }

        /// <summary>切分字符串字面量（含 f 字符串前缀标记）。</summary>
        /// <param name="tokLine">行号。</param>
        /// <param name="tokColumn">列号。</param>
        void TokenizeString(Int32 tokLine, Int32 tokColumn)
        {
            bool formatted = false;
            if (source[position] == 'f' || source[position] == 'F')
            {
                formatted = true;
                ++position;
                ++column;
            }
            const char quote = source[position];
            ++position;
            ++column;
            std::string value;
            bool closed = false;
            while (position < source.size())
            {
                const char c = source[position];
                if (c == quote)
                {
                    ++position;
                    ++column;
                    closed = true;
                    break;
                }
                if (c == '\n')
                {
                    Diagnose("字符串未闭合", tokLine, tokColumn);
                    break;
                }
                if (c == '\\' && position + 1 < source.size())
                {
                    ++position;
                    ++column;
                    const char esc = source[position];
                    switch (esc)
                    {
                    case 'n': value.push_back('\n'); break;
                    case 't': value.push_back('\t'); break;
                    case 'r': value.push_back('\r'); break;
                    case '0': value.push_back('\0'); break;
                    case '\\': value.push_back('\\'); break;
                    case '\'': value.push_back('\''); break;
                    case '"': value.push_back('"'); break;
                    default: value.push_back(esc); break;
                    }
                    ++position;
                    ++column;
                    continue;
                }
                value.push_back(c);
                ++position;
                ++column;
            }
            if (!closed) { Diagnose("字符串未闭合", tokLine, tokColumn); }
            Push(TokenKind::String, (formatted ? "f:" : "") + value, tokLine, tokColumn);
        }

        /// <summary>切分整数与浮点字面量。</summary>
        /// <param name="tokLine">行号。</param>
        /// <param name="tokColumn">列号。</param>
        void TokenizeNumber(Int32 tokLine, Int32 tokColumn)
        {
            const SizeType start = position;
            Int32 base = 10;
            if (source[position] == '0' && position + 1 < source.size())
            {
                const char next = source[position + 1];
                if (next == 'x' || next == 'X') { base = 16; }
                else if (next == 'b' || next == 'B') { base = 2; }
                else if (next == 'o' || next == 'O') { base = 8; }
            }
            if (base != 10)
            {
                position += 2;
                column += 2;
                while (position < source.size() &&
                       std::isxdigit(static_cast<unsigned char>(source[position])))
                {
                    ++position;
                    ++column;
                }
            }
            else
            {
                while (position < source.size() &&
                       std::isdigit(static_cast<unsigned char>(source[position])))
                {
                    ++position;
                    ++column;
                }
                if (position < source.size() && source[position] == '.')
                {
                    ++position;
                    ++column;
                    while (position < source.size() &&
                           std::isdigit(static_cast<unsigned char>(source[position])))
                    {
                        ++position;
                        ++column;
                    }
                }
                if (position < source.size() &&
                    (source[position] == 'e' || source[position] == 'E'))
                {
                    ++position;
                    ++column;
                    if (position < source.size() &&
                        (source[position] == '+' || source[position] == '-'))
                    {
                        ++position;
                        ++column;
                    }
                    while (position < source.size() &&
                           std::isdigit(static_cast<unsigned char>(source[position])))
                    {
                        ++position;
                        ++column;
                    }
                }
            }
            const std::string text = source.substr(start, position - start);
            const Float64 number = base == 10
                ? std::strtod(text.c_str(), nullptr)
                : static_cast<Float64>(std::strtoull(text.c_str() + 2, nullptr, base));
            Push(TokenKind::Number, text, tokLine, tokColumn, number);
        }

        /// <summary>切分运算符与标点。</summary>
        /// <param name="tokLine">行号。</param>
        /// <param name="tokColumn">列号。</param>
        void TokenizeSymbol(Int32 tokLine, Int32 tokColumn)
        {
            static const char* multi[] = {"**=", "//=", "<<=", ">>=", "**", "//",
                                          "==", "!=", "<=", ">=", "<<", ">>",
                                          "+=", "-=", "*=", "/=", "%=", "&=",
                                          "|=", "^="};
            for (const char* op : multi)
            {
                const SizeType len = std::strlen(op);
                if (source.compare(position, len, op) == 0)
                {
                    Push(TokenKind::Symbol, op, tokLine, tokColumn);
                    position += len;
                    column += static_cast<Int32>(len);
                    return;
                }
            }
            const std::string one(1, source[position]);
            Push(TokenKind::Symbol, one, tokLine, tokColumn);
            ++position;
            ++column;
        }

        // ---- token 流辅助 -------------------------------------------------
        /// <summary>当前 token。</summary>
        /// <returns>当前 token 引用。</returns>
        [[nodiscard]] const Token& Peek() const
        {
            static const Token endToken{TokenKind::End, "", 0.0, 1, 1};
            return current < tokens.size() ? tokens[current] : endToken;
        }

        /// <summary>向前看第 offset 个 token。</summary>
        /// <param name="offset">偏移量。</param>
        /// <returns>token 引用。</returns>
        [[nodiscard]] const Token& PeekAt(SizeType offset) const
        {
            static const Token endToken{TokenKind::End, "", 0.0, 1, 1};
            return current + offset < tokens.size() ? tokens[current + offset] : endToken;
        }

        /// <summary>是否到达 token 流末尾。</summary>
        /// <returns>结束返回 true。</returns>
        [[nodiscard]] bool AtEnd() const
        {
            return Peek().Kind == TokenKind::End;
        }

        /// <summary>前进一个 token。</summary>
        /// <returns>被消费的 token 副本。</returns>
        Token Advance()
        {
            if (current < tokens.size()) { return tokens[current++]; }
            return tokens.empty() ? Token{} : tokens.back();
        }

        /// <summary>当前 token 是否为给定文本。</summary>
        /// <param name="text">期望文本或特殊标记。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] bool Match(const std::string& text) const
        {
            if (text == "indent") { return Peek().Kind == TokenKind::Indent; }
            if (text == "dedent") { return Peek().Kind == TokenKind::Dedent; }
            if (text == "newline") { return Peek().Kind == TokenKind::NewLine; }
            return Peek().Kind == TokenKind::Symbol || Peek().Kind == TokenKind::Identifier
                ? Peek().Text == text : false;
        }

        /// <summary>匹配并消费给定文本。</summary>
        /// <param name="text">期望文本。</param>
        /// <returns>匹配成功返回 true。</returns>
        bool Accept(const std::string& text)
        {
            if (!Match(text)) { return false; }
            Advance();
            return true;
        }

        /// <summary>期望并消费给定文本，否则报错。</summary>
        /// <param name="text">期望文本。</param>
        void Expect(const std::string& text)
        {
            if (!Accept(text)) { Error("期望 " + text); }
        }

        /// <summary>跳过语句间换行。</summary>
        void SkipNewLines()
        {
            while (Match("newline")) { Advance(); }
        }

        /// <summary>跳过换行与块回退之外的空语句。</summary>
        void ConsumeTerminator()
        {
            while (Match("newline")) { Advance(); }
        }

        /// <summary>当前上下文。</summary>
        /// <returns>上下文引用。</returns>
        [[nodiscard]] Context& Current() { return contexts.back(); }
        /// <summary>当前构造器。</summary>
        /// <returns>构造器引用。</returns>
        [[nodiscard]] ChunkBuilder& Builder() { return *contexts.back().Builder; }

        /// <summary>发射指令；若读写被提升的局部变量则自动改写为捕获指令。</summary>
        /// <param name="op">操作码。</param>
        /// <param name="a">主操作数。</param>
        /// <param name="b">备用操作数。</param>
        /// <returns>指令下标。</returns>
        Int32 Emit(OpCode op, Int32 a = 0, Int32 b = 0)
        {
            if (op == OpCode::GetLocal || op == OpCode::SetLocal ||
                op == OpCode::SetLocalDiscard)
            {
                const auto& slots = contexts.back().Chunk->LocalCaptureSlots;
                if (a >= 0 && static_cast<SizeType>(a) < slots.size() && slots[a] >= 0)
                {
                    const Int32 capture = slots[static_cast<SizeType>(a)];
                    op = op == OpCode::GetLocal ? OpCode::GetLocalCapture
                       : (op == OpCode::SetLocal ? OpCode::SetLocalCapture
                                                 : OpCode::SetLocalCaptureDiscard);
                    a = capture;
                }
            }
            return static_cast<Int32>(Builder().Emit(op, a, b));
        }

        /// <summary>当前代码偏移。</summary>
        /// <returns>下一条指令下标。</returns>
        [[nodiscard]] Int32 Offset() const { return contexts.back().Builder->Offset(); }

        /// <summary>发射占位跳转。</summary>
        /// <param name="op">跳转操作码。</param>
        /// <returns>待回填下标。</returns>
        Int32 Jump(OpCode op) { return Builder().EmitJump(op); }

        /// <summary>回填跳转目标。</summary>
        /// <param name="instruction">占位指令下标。</param>
        /// <param name="target">目标下标，负数表示当前位置。</param>
        void Patch(Int32 instruction, Int32 target = -1)
        {
            Builder().Patch(instruction, target);
        }

        /// <summary>把一组跳转回填到当前位置。</summary>
        /// <param name="jumps">待回填下标列表。</param>
        void PatchAll(std::vector<Int32>& jumps)
        {
            for (const Int32 jump : jumps) { Patch(jump); }
            jumps.clear();
        }

        /// <summary>驻留名字。</summary>
        /// <param name="name">名字文本。</param>
        /// <returns>名字 ID。</returns>
        Int32 Name(const std::string& name) { return Builder().AddName(name); }

        /// <summary>压入数值常量。</summary>
        /// <param name="value">数值。</param>
        void EmitNumber(Float64 value)
        {
            Emit(OpCode::Constant, Builder().AddConstant(ScriptValue::Number(value)));
        }

        /// <summary>压入字符串常量。</summary>
        /// <param name="text">文本。</param>
        void EmitString(const std::string& text)
        {
            Emit(OpCode::Constant,
                 Builder().AddConstant(ScriptValue::Text(String(text.c_str(), text.size()))));
        }

        /// <summary>预留 chunk。</summary>
        /// <param name="name">函数名。</param>
        /// <returns>chunk 下标。</returns>
        UInt32 ReserveChunk(const std::string& name)
        {
            const UInt32 index = static_cast<UInt32>(module.Chunks.size());
            ScriptChunk chunk;
            chunk.Name = MakeScriptString(name);
            module.Chunks.push_back(std::move(chunk));
            return index;
        }

        // ---- 词法闭包 -----------------------------------------------------
        /// <summary>提升局部槽到当前函数的局部捕获环境。</summary>
        /// <param name="context">目标上下文。</param>
        /// <param name="name">变量名。</param>
        /// <param name="slot">局部槽号。</param>
        /// <returns>环境槽号。</returns>
        Int32 PromoteLocal(Context& context, const std::string& name, Int32 slot)
        {
            if (slot < 0) { return -1; }
            if (context.Chunk->LocalCaptureSlots.size() <= static_cast<SizeType>(slot))
            {
                context.Chunk->LocalCaptureSlots.resize(static_cast<SizeType>(slot) + 1, -1);
            }
            Int32 capture = context.Chunk->LocalCaptureSlots[static_cast<SizeType>(slot)];
            if (capture >= 0) { return capture; }
            capture = static_cast<Int32>(context.Captures.size());
            context.Captures.emplace(name, capture);
            context.Chunk->LocalCaptureSlots[static_cast<SizeType>(slot)] = capture;
            context.Chunk->LocalEnvironmentCount = static_cast<UInt32>(
                (std::max)(context.Chunk->LocalEnvironmentCount,
                           static_cast<UInt32>(capture + 1)));
            for (Instruction& instruction : context.Chunk->Code)
            {
                if (instruction.A != slot) { continue; }
                if (instruction.Op == OpCode::GetLocal)
                {
                    instruction.Op = OpCode::GetLocalCapture;
                    instruction.A = capture;
                }
                else if (instruction.Op == OpCode::SetLocal)
                {
                    instruction.Op = OpCode::SetLocalCapture;
                    instruction.A = capture;
                }
                else if (instruction.Op == OpCode::SetLocalDiscard)
                {
                    instruction.Op = OpCode::SetLocalCaptureDiscard;
                    instruction.A = capture;
                }
            }
            return capture;
        }

        /// <summary>确保外层变量对内层函数可见。</summary>
        /// <param name="contextIndex">外层上下文下标。</param>
        /// <param name="name">变量名。</param>
        /// <returns>变量来源。</returns>
        VariableSource EnsureVisible(Int32 contextIndex, const std::string& name)
        {
            if (contextIndex < 0) { return VariableSource{}; }
            Context& context = contexts[static_cast<SizeType>(contextIndex)];
            const Int32 local = context.Builder->ResolveLocal(name);
            if (local >= 0) { return VariableSource{true, PromoteLocal(context, name, local)}; }
            const auto existing = context.Captures.find(name);
            if (existing != context.Captures.end())
            {
                return VariableSource{false, existing->second};
            }
            const VariableSource parent = EnsureVisible(contextIndex - 1, name);
            if (parent.Slot < 0) { return VariableSource{}; }
            const Int32 slot = static_cast<Int32>(context.Captures.size());
            context.Captures[name] = slot;
            context.CaptureSources.push_back(ScriptCapture{
                module.Names.Intern(name), parent.Local, static_cast<UInt32>(parent.Slot)});
            context.Chunk->CaptureCount = static_cast<UInt32>(context.CaptureSources.size());
            context.Chunk->Captures = context.CaptureSources;
            return VariableSource{false, slot};
        }

        /// <summary>解析当前函数的捕获来源。</summary>
        /// <param name="name">变量名。</param>
        /// <returns>捕获环境槽号。</returns>
        Int32 ResolveCurrentCapture(const std::string& name)
        {
            if (contexts.size() < 2) { return -1; }
            const VariableSource source = EnsureVisible(
                static_cast<Int32>(contexts.size()) - 2, name);
            if (source.Slot < 0) { return -1; }
            Context& current = Current();
            const auto found = current.Captures.find(name);
            if (found != current.Captures.end()) { return found->second; }
            const Int32 slot = static_cast<Int32>(current.Captures.size());
            current.Captures[name] = slot;
            current.CaptureSources.push_back(ScriptCapture{
                module.Names.Intern(name), source.Local, static_cast<UInt32>(source.Slot)});
            current.Chunk->CaptureCount = static_cast<UInt32>(current.CaptureSources.size());
            current.Chunk->Captures = current.CaptureSources;
            return slot;
        }

        /// <summary>发射变量读取指令。</summary>
        /// <param name="identifier">变量名。</param>
        void EmitVariableRead(const std::string& identifier)
        {
            const Int32 slot = Builder().ResolveLocal(identifier);
            if (slot >= 0)
            {
                const auto& slots = Current().Chunk->LocalCaptureSlots;
                const Int32 promoted = slots.size() > static_cast<SizeType>(slot)
                    ? slots[static_cast<SizeType>(slot)] : -1;
                Emit(promoted >= 0 ? OpCode::GetLocalCapture : OpCode::GetLocal,
                     promoted >= 0 ? promoted : slot);
                return;
            }
            const Int32 capture = ResolveCurrentCapture(identifier);
            if (capture >= 0) { Emit(OpCode::GetCapture, capture); }
            else { Emit(OpCode::GetGlobal, Name(identifier)); }
        }

        /// <summary>发射变量丢弃写入指令。</summary>
        /// <param name="identifier">变量名。</param>
        void EmitVariableWriteDiscard(const std::string& identifier)
        {
            const Int32 slot = Builder().ResolveLocal(identifier);
            if (slot >= 0)
            {
                const auto& slots = Current().Chunk->LocalCaptureSlots;
                const Int32 promoted = slots.size() > static_cast<SizeType>(slot)
                    ? slots[static_cast<SizeType>(slot)] : -1;
                Emit(promoted >= 0 ? OpCode::SetLocalCaptureDiscard
                                   : OpCode::SetLocalDiscard,
                     promoted >= 0 ? promoted : slot);
                return;
            }
            const Int32 capture = ResolveCurrentCapture(identifier);
            if (capture >= 0) { Emit(OpCode::SetCaptureDiscard, capture); }
            else { Emit(OpCode::SetGlobalDiscard, Name(identifier)); }
        }

        /// <summary>把读指令转换为丢弃写入指令。</summary>
        /// <param name="readOp">读取操作码。</param>
        /// <returns>写入操作码。</returns>
        [[nodiscard]] static OpCode DiscardWriteOp(OpCode readOp) noexcept
        {
            switch (readOp)
            {
            case OpCode::GetLocal: return OpCode::SetLocalDiscard;
            case OpCode::GetLocalCapture: return OpCode::SetLocalCaptureDiscard;
            case OpCode::GetCapture: return OpCode::SetCaptureDiscard;
            case OpCode::GetGlobal: return OpCode::SetGlobalDiscard;
            default: return OpCode::Halt;
            }
        }

        /// <summary>把读指令转换为保栈读指令（复合赋值用）。</summary>
        /// <param name="readOp">读取操作码。</param>
        /// <returns>保栈读操作码。</returns>
        [[nodiscard]] static OpCode KeepReadOp(OpCode readOp) noexcept
        {
            if (readOp == OpCode::GetIndex) { return OpCode::GetIndexKeep; }
            if (readOp == OpCode::GetField) { return OpCode::GetFieldKeep; }
            return readOp;
        }

        // ---- 语句 ---------------------------------------------------------
        /// <summary>解析一条语句。</summary>
        void ParseStatement()
        {
            SkipNewLines();
            if (AtEnd() || Match("dedent")) { return; }
            if (Match("indent")) { Error("意外的缩进"); return; }
            if (Match("def")) { ParseFunctionDef(); return; }
            if (Match("if")) { ParseIf(); return; }
            if (Match("while")) { ParseWhile(); return; }
            if (Match("for")) { ParseFor(); return; }
            if (Match("return")) { ParseReturn(); return; }
            if (Match("break")) { ParseBreak(); return; }
            if (Match("continue")) { ParseContinue(); return; }
            if (Match("pass")) { Advance(); ConsumeTerminator(); return; }
            ParseAssignmentOrExpr();
        }

        /// <summary>解析冒号后 mandatory 缩进块。</summary>
        /// <returns>块内语句数量。</returns>
        SizeType ParseBlock()
        {
            Expect(":");
            if (!Match("newline")) { Error("期望换行"); }
            ConsumeTerminator();
            if (!Accept("indent"))
            {
                Error("期望缩进块");
                return 0;
            }
            SizeType count = 0;
            while (!AtEnd() && !Match("dedent"))
            {
                const SizeType before = current;
                ParseStatement();
                if (current == before) { Advance(); }
                ++count;
            }
            Accept("dedent");
            return count;
        }

        /// <summary>解析 def 语句。</summary>
        void ParseFunctionDef()
        {
            Expect("def");
            if (Peek().Kind != TokenKind::Identifier) { Error("期望函数名"); return; }
            const std::string name = Advance().Text;
            Expect("(");
            std::vector<std::string> params;
            if (!Match(")"))
            {
                do
                {
                    if (Peek().Kind != TokenKind::Identifier) { Error("期望形参名"); return; }
                    params.push_back(Advance().Text);
                } while (Accept(","));
            }
            Expect(")");

            const UInt32 chunkIndex = ReserveChunk(name);
            ScriptChunk chunk;
            chunk.Name = MakeScriptString(name);
            ChunkBuilder builder(chunk, &module.Names);
            contexts.push_back(Context{&chunk, &builder, {}, {}, {}});
            builder.BeginScope();
            for (const std::string& param : params) { builder.DeclareLocal(param); }
            chunk.ParameterCount = static_cast<UInt32>(params.size());
            ParseBlock();
            // 隐式 return None
            Emit(OpCode::Undefined);
            Emit(OpCode::Return);
            builder.EndScope();
            contexts.pop_back();
            module.Chunks[chunkIndex] = std::move(chunk);

            Emit(OpCode::MakeFunction, static_cast<Int32>(chunkIndex));
            if (contexts.size() == 1) { Emit(OpCode::SetGlobalDiscard, Name(name)); }
            else { EmitVariableWriteDiscard(name); }
        }

        /// <summary>解析 return 语句。</summary>
        void ParseReturn()
        {
            Advance();
            if (Match("newline") || Match("dedent") || AtEnd() || Match("indent"))
            {
                Emit(OpCode::Undefined);
            }
            else { ParseExpression(); }
            Emit(OpCode::Return);
            ConsumeTerminator();
        }

        /// <summary>解析 break 语句。</summary>
        void ParseBreak()
        {
            Advance();
            if (Current().Loops.empty()) { Error("break 不在循环内"); }
            else
            {
                const Int32 jump = Jump(OpCode::Jump);
                Current().Loops.back().Breaks.push_back(jump);
            }
            ConsumeTerminator();
        }

        /// <summary>解析 continue 语句。</summary>
        void ParseContinue()
        {
            Advance();
            if (Current().Loops.empty()) { Error("continue 不在循环内"); }
            else
            {
                const Int32 jump = Jump(OpCode::Jump);
                Current().Loops.back().Continues.push_back(jump);
            }
            ConsumeTerminator();
        }

        /// <summary>解析 if / elif / else 链。</summary>
        void ParseIf()
        {
            std::vector<Int32> exits;
            Advance();
            ParseExpression();
            const Int32 falseJump = Jump(OpCode::JumpIfFalse);
            ParseBlock();
            exits.push_back(Jump(OpCode::Jump));
            Patch(falseJump);
            while (Match("elif"))
            {
                Advance();
                ParseExpression();
                const Int32 elifFalse = Jump(OpCode::JumpIfFalse);
                ParseBlock();
                exits.push_back(Jump(OpCode::Jump));
                Patch(elifFalse);
            }
            if (Accept("else")) { ParseBlock(); }
            PatchAll(exits);
        }

        /// <summary>解析 while 语句。</summary>
        void ParseWhile()
        {
            Advance();
            const Int32 loopStart = Offset();
            ParseExpression();
            const Int32 exitJump = Jump(OpCode::JumpIfFalse);
            Current().Loops.push_back(Loop{});
            ParseBlock();
            PatchAll(Current().Loops.back().Continues);
            Emit(OpCode::Jump, loopStart);
            Patch(exitJump);
            PatchAll(Current().Loops.back().Breaks);
            Current().Loops.pop_back();
        }

        /// <summary>解析 for ... in ... 语句。</summary>
        void ParseFor()
        {
            Advance();
            if (Peek().Kind != TokenKind::Identifier) { Error("期望循环变量"); return; }
            const std::string varName = Advance().Text;
            Expect("in");
            Builder().BeginScope();
            const Int32 seqSlot = Builder().DeclareLocal("$seq");
            const Int32 idxSlot = Builder().DeclareLocal("$idx");
            ParseExpression();
            EmitVariableWriteDiscard("$seq");
            EmitNumber(0.0);
            EmitVariableWriteDiscard("$idx");
            const Int32 loopStart = Offset();
            EmitVariableRead("$idx");
            EmitVariableRead("$seq");
            Emit(OpCode::GetField, Name("length"));
            Emit(OpCode::Less);
            const Int32 exitJump = Jump(OpCode::JumpIfFalse);
            Current().Loops.push_back(Loop{});
            EmitVariableRead("$seq");
            EmitVariableRead("$idx");
            Emit(OpCode::GetIndex);
            EmitVariableWriteDiscard(varName);
            ParseBlock();
            const Int32 continueTarget = Offset();
            PatchAll(Current().Loops.back().Continues, continueTarget);
            EmitVariableRead("$idx");
            EmitNumber(1.0);
            Emit(OpCode::Add);
            EmitVariableWriteDiscard("$idx");
            Emit(OpCode::Jump, loopStart);
            Patch(exitJump);
            PatchAll(Current().Loops.back().Breaks);
            Current().Loops.pop_back();
            Builder().EndScope();
        }

        /// <summary>解析赋值或表达式语句。</summary>
        void ParseAssignmentOrExpr()
        {
            ParseExpression();
            if (Match("=") || IsAugmentedAssign())
            {
                const std::string op = Advance().Text;
                const bool augmented = op != "=";
                const Instruction last = Builder().Chunk().Code.back();
                Target target = MakeTargetFromRead(last);
                if (target.Kind == TargetKind::None)
                {
                    Error("非法赋值目标");
                    Emit(OpCode::Pop);
                    ConsumeTerminator();
                    return;
                }
                if (augmented)
                {
                    // 变量读取指令本身已把旧值压栈；下标 / 属性改为保栈读，
                    // 使 target/index 或接收者留在栈上供写入使用。
                    if (last.Op == OpCode::GetIndex || last.Op == OpCode::GetField)
                    {
                        Builder().Chunk().Code.back().Op = KeepReadOp(last.Op);
                    }
                }
                else
                {
                    Builder().Chunk().Code.pop_back();
                }
                ParseExpression();
                if (augmented) { EmitAugmentedOp(op); }
                EmitTargetWriteDiscard(target);
            }
            else
            {
                Emit(OpCode::Pop);
            }
            ConsumeTerminator();
        }

        /// <summary>当前 token 是否为增强赋值运算符。</summary>
        /// <returns>是返回 true。</returns>
        [[nodiscard]] bool IsAugmentedAssign() const
        {
            if (Peek().Kind != TokenKind::Symbol) { return false; }
            const std::string& text = Peek().Text;
            return text == "+=" || text == "-=" || text == "*=" || text == "/=" ||
                   text == "//=" || text == "%=" || text == "**=" || text == "&=" ||
                   text == "|=" || text == "^=" || text == "<<=" || text == ">>=";
        }

        /// <summary>从表达式末尾的读取指令推导赋值目标。</summary>
        /// <param name="instruction">读取指令。</param>
        /// <returns>目标描述。</returns>
        [[nodiscard]] Target MakeTargetFromRead(const Instruction& instruction) const
        {
            const OpCode writeOp = DiscardWriteOp(instruction.Op);
            if (writeOp != OpCode::Halt)
            {
                return Target{writeOp == OpCode::SetLocalDiscard ? TargetKind::Local
                            : (writeOp == OpCode::SetCaptureDiscard ? TargetKind::Capture
                                                                    : TargetKind::Global),
                              instruction.A};
            }
            if (instruction.Op == OpCode::GetIndex) { return Target{TargetKind::Index, 0}; }
            if (instruction.Op == OpCode::GetField) { return Target{TargetKind::Field, instruction.A}; }
            return Target{};
        }

        /// <summary>发射增强赋值对应的二元运算。</summary>
        /// <param name="op">增强赋值运算符文本。</param>
        void EmitAugmentedOp(const std::string& op)
        {
            if (op == "+=") { Emit(OpCode::Add); }
            else if (op == "-=") { Emit(OpCode::Sub); }
            else if (op == "*=") { Emit(OpCode::Mul); }
            else if (op == "/=") { Emit(OpCode::Div); }
            else if (op == "//=") { Emit(OpCode::FloorDiv); }
            else if (op == "%=") { Emit(OpCode::Mod); }
            else if (op == "**=") { Emit(OpCode::Pow); }
            else if (op == "&=") { Emit(OpCode::BitAnd); }
            else if (op == "|=") { Emit(OpCode::BitOr); }
            else if (op == "^=") { Emit(OpCode::BitXor); }
            else if (op == "<<=") { Emit(OpCode::ShiftLeft); }
            else if (op == ">>=") { Emit(OpCode::ShiftRight); }
        }

        /// <summary>发射丢弃结果的写入指令。</summary>
        /// <param name="target">目标描述。</param>
        void EmitTargetWriteDiscard(const Target& target)
        {
            switch (target.Kind)
            {
            case TargetKind::Local: Emit(OpCode::SetLocalDiscard, target.Slot); break;
            case TargetKind::Capture: Emit(OpCode::SetCaptureDiscard, target.Slot); break;
            case TargetKind::Global: Emit(OpCode::SetGlobalDiscard, target.Slot); break;
            case TargetKind::Index: Emit(OpCode::SetIndexDiscard); break;
            case TargetKind::Field: Emit(OpCode::SetFieldDiscard, target.Slot); break;
            default: Emit(OpCode::Pop); break;
            }
        }

        // ---- 表达式 -------------------------------------------------------
        /// <summary>解析表达式（or 优先级最低）。</summary>
        void ParseExpression() { ParseOr(); }

        /// <summary>解析 or 表达式（短路并返回操作数）。</summary>
        void ParseOr()
        {
            ParseAnd();
            while (Match("or"))
            {
                Advance();
                const Int32 jump = Jump(OpCode::JumpIfTrueKeep);
                Emit(OpCode::Pop);
                ParseAnd();
                Patch(jump);
            }
        }

        /// <summary>解析 and 表达式（短路并返回操作数）。</summary>
        void ParseAnd()
        {
            ParseNot();
            while (Match("and"))
            {
                Advance();
                const Int32 jump = Jump(OpCode::JumpIfFalseKeep);
                Emit(OpCode::Pop);
                ParseNot();
                Patch(jump);
            }
        }

        /// <summary>解析 not 一元表达式。</summary>
        void ParseNot()
        {
            if (Match("not"))
            {
                Advance();
                ParseNot();
                Emit(OpCode::Not);
                return;
            }
            ParseComparison();
        }

        /// <summary>解析比较表达式。</summary>
        void ParseComparison()
        {
            ParseBitOr();
            while (true)
            {
                if (Accept("==")) { ParseBitOr(); Emit(OpCode::StrictEqual); }
                else if (Accept("!=")) { ParseBitOr(); Emit(OpCode::StrictNotEqual); }
                else if (Accept("<")) { ParseBitOr(); Emit(OpCode::Less); }
                else if (Accept("<=")) { ParseBitOr(); Emit(OpCode::LessEqual); }
                else if (Accept(">")) { ParseBitOr(); Emit(OpCode::Greater); }
                else if (Accept(">=")) { ParseBitOr(); Emit(OpCode::GreaterEqual); }
                else { break; }
            }
        }

        /// <summary>解析按位或。</summary>
        void ParseBitOr()
        {
            ParseBitXor();
            while (Accept("|")) { ParseBitXor(); Emit(OpCode::BitOr); }
        }

        /// <summary>解析按位异或。</summary>
        void ParseBitXor()
        {
            ParseBitAnd();
            while (Accept("^")) { ParseBitAnd(); Emit(OpCode::BitXor); }
        }

        /// <summary>解析按位与。</summary>
        void ParseBitAnd()
        {
            ParseShift();
            while (Accept("&")) { ParseShift(); Emit(OpCode::BitAnd); }
        }

        /// <summary>解析移位。</summary>
        void ParseShift()
        {
            ParseAdd();
            while (true)
            {
                if (Accept("<<")) { ParseAdd(); Emit(OpCode::ShiftLeft); }
                else if (Accept(">>")) { ParseAdd(); Emit(OpCode::ShiftRight); }
                else { break; }
            }
        }

        /// <summary>解析加减。</summary>
        void ParseAdd()
        {
            ParseMul();
            while (true)
            {
                if (Accept("+")) { ParseMul(); Emit(OpCode::Add); }
                else if (Accept("-")) { ParseMul(); Emit(OpCode::Sub); }
                else { break; }
            }
        }

        /// <summary>解析乘除与取模。</summary>
        void ParseMul()
        {
            ParseUnary();
            while (true)
            {
                if (Accept("*")) { ParseUnary(); Emit(OpCode::Mul); }
                else if (Accept("/")) { ParseUnary(); Emit(OpCode::Div); }
                else if (Accept("//")) { ParseUnary(); Emit(OpCode::FloorDiv); }
                else if (Accept("%")) { ParseUnary(); Emit(OpCode::Mod); }
                else { break; }
            }
        }

        /// <summary>解析一元正负与按位取反。</summary>
        void ParseUnary()
        {
            if (Accept("-")) { ParseUnary(); Emit(OpCode::Neg); }
            else if (Accept("+")) { ParseUnary(); }
            else if (Accept("~")) { ParseUnary(); Emit(OpCode::BitNot); }
            else { ParsePower(); }
        }

        /// <summary>解析右结合的幂运算。</summary>
        void ParsePower()
        {
            ParsePostfix();
            if (Accept("**"))
            {
                ParseUnary();
                Emit(OpCode::Pow);
            }
        }

        /// <summary>解析调用、下标与属性后缀。</summary>
        void ParsePostfix()
        {
            ParsePrimary();
            while (true)
            {
                if (Accept("("))
                {
                    Int32 argCount = 0;
                    if (!Match(")"))
                    {
                        do
                        {
                            ParseExpression();
                            ++argCount;
                        } while (Accept(",") && !Match(")"));
                    }
                    Expect(")");
                    Emit(OpCode::Call, argCount);
                }
                else if (Accept("["))
                {
                    ParseExpression();
                    Expect("]");
                    Emit(OpCode::GetIndex);
                }
                else if (Accept("."))
                {
                    if (Peek().Kind != TokenKind::Identifier)
                    {
                        Error("期望属性名");
                        return;
                    }
                    Emit(OpCode::GetField, Name(Advance().Text));
                }
                else { break; }
            }
        }

        /// <summary>解析基本表达式。</summary>
        void ParsePrimary()
        {
            const Token token = Peek();
            if (token.Kind == TokenKind::Number)
            {
                EmitNumber(token.Number);
                Advance();
                return;
            }
            if (token.Kind == TokenKind::String)
            {
                ParseString(token);
                Advance();
                return;
            }
            if (token.Kind == TokenKind::Identifier)
            {
                const std::string identifier = Advance().Text;
                if (identifier == "True") { Emit(OpCode::True); }
                else if (identifier == "False") { Emit(OpCode::False); }
                else if (identifier == "None") { Emit(OpCode::Null); }
                else { EmitVariableRead(identifier); }
                return;
            }
            if (Accept("("))
            {
                ParseExpression();
                Expect(")");
                return;
            }
            if (Accept("["))
            {
                Int32 count = 0;
                if (!Match("]"))
                {
                    do
                    {
                        ParseExpression();
                        ++count;
                    } while (Accept(",") && !Match("]"));
                }
                Expect("]");
                Emit(OpCode::MakeArray, count);
                return;
            }
            if (Accept("{"))
            {
                std::vector<UInt32> keys;
                Int32 count = 0;
                if (!Match("}"))
                {
                    do
                    {
                        if (Peek().Kind != TokenKind::String &&
                            Peek().Kind != TokenKind::Identifier)
                        {
                            Error("期望字典键");
                            return;
                        }
                        const std::string key = Peek().Kind == TokenKind::String
                            ? Peek().Text.substr(Peek().Text.compare(0, 2, "f:") == 0 ? 2 : 0)
                            : Peek().Text;
                        Advance();
                        Expect(":");
                        ParseExpression();
                        keys.push_back(Builder().InternName(key));
                        ++count;
                    } while (Accept(",") && !Match("}"));
                }
                Expect("}");
                Emit(OpCode::MakeObjectNamed, count, Builder().AppendObjectKeys(keys));
                return;
            }
            Error("期望表达式");
            Emit(OpCode::Undefined);
        }

        /// <summary>解析普通或 f 字符串字面量。</summary>
        /// <param name="token">字符串 token。</param>
        void ParseString(const Token& token)
        {
            bool formatted = false;
            std::string text = token.Text;
            if (text.compare(0, 2, "f:") == 0)
            {
                formatted = true;
                text.erase(0, 2);
            }
            if (!formatted)
            {
                EmitString(text);
                return;
            }
            // 简单 f 字符串：仅支持 {表达式}，不含格式说明符与转义花括号。
            bool hasPiece = false;
            std::string literal;
            SizeType i = 0;
            auto EmitPiece = [&]()
            {
                if (hasPiece) { Emit(OpCode::Concat); }
                hasPiece = true;
            };
            auto FlushLiteral = [&]()
            {
                if (!literal.empty())
                {
                    EmitPiece();
                    EmitString(literal);
                    literal.clear();
                }
            };
            while (i < text.size())
            {
                if (text[i] == '{')
                {
                    FlushLiteral();
                    const SizeType start = ++i;
                    while (i < text.size() && text[i] != '}') { ++i; }
                    if (i >= text.size())
                    {
                        Diagnose("f 字符串花括号未闭合", token.Line, token.Column);
                        break;
                    }
                    const std::string expr(text.substr(start, i - start));
                    ++i;
                    if (expr.empty()) { continue; }
                    ParseFStringExpr(expr, token);
                    EmitPiece();
                    continue;
                }
                literal.push_back(text[i++]);
            }
            FlushLiteral();
            if (!hasPiece) { EmitString(""); }
        }

        /// <summary>解析 f 字符串中的插值表达式并转换为字符串。</summary>
        /// <param name="expr">插值表达式文本。</param>
        /// <param name="token">宿主字符串 token（用于诊断行号）。</param>
        void ParseFStringExpr(const std::string& expr, const Token& token)
        {
            // 构造独立的 token 子序列并临时替换词法流，不影响外层解析位置。
            std::vector<Token> backup = std::move(tokens);
            const SizeType backupCurrent = current;
            tokens.clear();
            current = 0;
            PythonCompiler scanner(expr);
            scanner.TokenizePublic();
            tokens = std::move(scanner.tokens);
            Emit(OpCode::GetGlobal, Name("str"));
            while (Peek().Kind == TokenKind::NewLine) { Advance(); }
            if (!AtEnd())
            {
                ParseExpression();
                if (!AtEnd())
                {
                    Diagnose("f 字符串插值表达式非法", token.Line, token.Column);
                }
            }
            else { EmitString(""); }
            Emit(OpCode::Call, 1);
            tokens = std::move(backup);
            current = backupCurrent;
        }

        /// <summary>回填跳转目标列表。</summary>
        /// <param name="jumps">待回填列表。</param>
        /// <param name="target">目标下标。</param>
        void PatchAll(std::vector<Int32>& jumps, Int32 target)
        {
            for (const Int32 jump : jumps) { Patch(jump, target); }
            jumps.clear();
        }

        /// <summary>公开词法入口（供 f 字符串扫描复用）。</summary>
        void TokenizePublic() { Tokenize(); }
    };
}
