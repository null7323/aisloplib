#pragma once

// ============================================================================
//  ASL/Scripting/LuaCompiler.h
//  Lua 前端 —— Lua 源码文本 → 与 JavaScript 共用的字节码
//
//  支持范围（可验证的子集，不是完整 Lua 5.4 实现）
//  --------------------------------------------------------------------------
//    * 声明：local 变量（含多变量）、local function、全局 function、
//      匿名函数表达式；
//    * 语句：if/elseif/else/end、while/do/end、repeat/until、
//      数值 for ... do ... end、return、break、赋值与函数调用语句；
//    * 表达式：算术、比较、and/or/not（短路并返回操作数）、.. 连接、
//      # 长度、表构造（顺序项 / 具名字段 / [expr] 键）、下标与成员访问、
//      函数调用、方法调用冒号语法；
//    * 词法闭包：内层函数可读写外层 local（含顶层 local），与 JavaScript
//      前端共用 GetCapture / SetCapture / LocalCapture 指令与共享 cell；
//    * obj:method(args) 自动把 obj 作为首个实参（self），等价于
//      obj.method(obj, args)；表方法因此能真实访问接收者状态；
//    * 表统一用对象实现，顺序项键为 "1","2",...，因此 t[1] 是第一个元素；
//      #t 返回连续数字键个数；nil / true / false 与 JS 的 null / 布尔共用。
//
//  与 JavaScript 前端共用 ChunkBuilder / OpCode / VirtualMachine，
//  因此两种语言可以调用同一批宿主函数、共享同一份编译产物接口。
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
    /// <summary>Lua 语法前端编译器。</summary>
    class LuaCompiler final
    {
    public:
        /// <summary>禁用实例化。</summary>
        LuaCompiler() = delete;

        /// <summary>把 Lua 源码编译为字节码模块。</summary>
        /// <param name="source">源码文本。</param>
        /// <returns>编译产物。</returns>
        [[nodiscard]] static ScriptModule Compile(const std::string& source)
        {
            LuaCompiler compiler(source);
            return compiler.Run();
        }

    private:
        /// <summary>词法单元种类。</summary>
        enum class TokenKind : UInt8
        {
            /// <summary>结束。</summary>
            End = 0,
            /// <summary>标识符 / 关键字。</summary>
            Identifier,
            /// <summary>数值。</summary>
            Number,
            /// <summary>字符串。</summary>
            Text,
            /// <summary>运算符 / 标点。</summary>
            Symbol,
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

        /// <summary>循环上下文（Lua 只有 break）。</summary>
        struct Loop final
        {
            /// <summary>待回填的 break 跳转。</summary>
            std::vector<Int32> Breaks;
        };

        /// <summary>函数编译上下文。</summary>
        struct Context final
        {
            /// <summary>字节码块。</summary>
            ScriptChunk* Chunk = nullptr;
            /// <summary>构造器。</summary>
            ChunkBuilder* Builder = nullptr;
            /// <summary>循环栈。</summary>
            std::vector<Loop> Loops;
            /// <summary>当前函数的自由变量捕获槽。</summary>
            std::map<std::string, Int32> Captures;
            /// <summary>捕获来源（供 VM 构造闭包环境）。</summary>
            std::vector<ScriptCapture> CaptureSources;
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
        explicit LuaCompiler(const std::string& text) : source(text) {}

        /// <summary>执行编译。</summary>
        /// <returns>编译产物。</returns>
        ScriptModule Run()
        {
            Tokenize();
            const UInt32 mainIndex = ReserveChunk("<main>");
            ScriptChunk mainChunk;
            mainChunk.Name = "<main>";
            ChunkBuilder mainBuilder(mainChunk, &module.Names);
            contexts.push_back(Context{&mainChunk, &mainBuilder, {}});
            mainBuilder.BeginScope();
            while (!AtEnd() && !IsBlockEnd()) { ParseStatement(); }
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
        /// <summary>切分词法单元。</summary>
        void Tokenize()
        {
            static const char* multi[] = {"...", "~=", "..", "//", "==", "<=", ">=",
                                          "<<", ">>"};
            while (position < source.size())
            {
                const char c = source[position];
                if (c == '\n') { ++line; column = 1; ++position; continue; }
                if (c == ' ' || c == '\t' || c == '\r' || c == '\v' || c == '\f')
                {
                    ++position; ++column; continue;
                }
                if (c == '-' && position + 1 < source.size() && source[position + 1] == '-')
                {
                    const Int32 commentLine = line;
                    const Int32 commentColumn = column;
                    AdvanceChar(); AdvanceChar();
                    if (position + 1 < source.size() && source[position] == '[' &&
                        source[position + 1] == '[')
                    {
                        AdvanceChar(); AdvanceChar();
                        bool closed = false;
                        while (position + 1 < source.size())
                        {
                            if (source[position] == ']' && source[position + 1] == ']')
                            {
                                AdvanceChar(); AdvanceChar();
                                closed = true;
                                break;
                            }
                            AdvanceChar();
                        }
                        if (!closed)
                        {
                            Diagnose("unterminated long comment", commentLine, commentColumn);
                        }
                    }
                    else
                    {
                        while (position < source.size() && source[position] != '\n')
                        {
                            AdvanceChar();
                        }
                    }
                    continue;
                }
                const Int32 startLine = line;
                const Int32 startColumn = column;
                if (std::isdigit(static_cast<unsigned char>(c)))
                {
                    const SizeType start = position;
                    while (position < source.size() &&
                           (std::isdigit(static_cast<unsigned char>(source[position])) ||
                            source[position] == '.'))
                    {
                        AdvanceChar();
                    }
                    Token token;
                    token.Kind = TokenKind::Number;
                    token.Text = source.substr(start, position - start);
                    token.Number = std::strtod(token.Text.c_str(), nullptr);
                    token.Line = startLine; token.Column = startColumn;
                    tokens.push_back(std::move(token));
                    continue;
                }
                if (c == '"' || c == '\'')
                {
                    const char quote = c;
                    AdvanceChar();
                    std::string value;
                    while (position < source.size() && source[position] != quote)
                    {
                        char ch = source[position];
                        if (ch == '\\' && position + 1 < source.size())
                        {
                            AdvanceChar();
                            const char escaped = source[position];
                            switch (escaped)
                            {
                            case 'n': ch = '\n'; break;
                            case 't': ch = '\t'; break;
                            case 'r': ch = '\r'; break;
                            default: ch = escaped; break;
                            }
                        }
                        value.push_back(ch);
                        AdvanceChar();
                    }
                    if (position < source.size()) { AdvanceChar(); }
                    else { Diagnose("unterminated string literal", startLine, startColumn); }
                    Token token;
                    token.Kind = TokenKind::Text;
                    token.Text = std::move(value);
                    token.Line = startLine; token.Column = startColumn;
                    tokens.push_back(std::move(token));
                    continue;
                }
                if (std::isalpha(static_cast<unsigned char>(c)) || c == '_')
                {
                    const SizeType start = position;
                    while (position < source.size() &&
                           (std::isalnum(static_cast<unsigned char>(source[position])) ||
                            source[position] == '_'))
                    {
                        AdvanceChar();
                    }
                    Token token;
                    token.Kind = TokenKind::Identifier;
                    token.Text = source.substr(start, position - start);
                    token.Line = startLine; token.Column = startColumn;
                    tokens.push_back(std::move(token));
                    continue;
                }
                bool matched = false;
                for (const char* candidate : multi)
                {
                    const SizeType length = std::strlen(candidate);
                    if (source.compare(position, length, candidate) == 0)
                    {
                        Token token;
                        token.Kind = TokenKind::Symbol;
                        token.Text = candidate;
                        token.Line = startLine; token.Column = startColumn;
                        tokens.push_back(std::move(token));
                        for (SizeType i = 0; i < length; ++i) { AdvanceChar(); }
                        matched = true;
                        break;
                    }
                }
                if (matched) { continue; }
                Token token;
                token.Kind = TokenKind::Symbol;
                token.Text = std::string(1, c);
                token.Line = startLine; token.Column = startColumn;
                tokens.push_back(std::move(token));
                AdvanceChar();
            }
            Token end;
            end.Kind = TokenKind::End;
            end.Line = line; end.Column = column;
            tokens.push_back(std::move(end));
        }

        /// <summary>前移一个源字符。</summary>
        void AdvanceChar()
        {
            if (position >= source.size()) { return; }
            if (source[position] == '\n') { ++line; column = 1; }
            else { ++column; }
            ++position;
        }

        // ---- token 辅助 ---------------------------------------------------
        /// <summary>当前 token。</summary>
        /// <param name="offset">前瞻偏移。</param>
        /// <returns>token 引用。</returns>
        [[nodiscard]] const Token& Peek(SizeType offset = 0) const noexcept
        {
            return tokens[current + offset < tokens.size() ? current + offset
                                                          : tokens.size() - 1];
        }
        /// <summary>是否结束。</summary>
        /// <returns>是时 true。</returns>
        [[nodiscard]] bool AtEnd() const noexcept { return Peek().Kind == TokenKind::End; }
        /// <summary>消费一个 token。</summary>
        /// <returns>被消费的 token。</returns>
        Token Advance() { return tokens[current < tokens.size() - 1 ? current++ : current]; }
        /// <summary>匹配关键字。</summary>
        /// <param name="text">文本。</param>
        /// <returns>匹配时 true。</returns>
        [[nodiscard]] bool Word(const std::string& text) const noexcept
        {
            return Peek().Kind == TokenKind::Identifier && Peek().Text == text;
        }
        /// <summary>匹配符号。</summary>
        /// <param name="text">文本。</param>
        /// <returns>匹配时 true。</returns>
        [[nodiscard]] bool Match(const std::string& text) const noexcept
        {
            return Peek().Kind == TokenKind::Symbol && Peek().Text == text;
        }
        /// <summary>消费期望符号。</summary>
        /// <param name="text">文本。</param>
        /// <returns>是否匹配。</returns>
        bool Expect(const std::string& text)
        {
            if (Match(text)) { Advance(); return true; }
            Error("expected '" + text + "' but found '" + Peek().Text + "'");
            return false;
        }
        /// <summary>消费期望关键字。</summary>
        /// <param name="text">文本。</param>
        /// <returns>是否匹配。</returns>
        bool ExpectWord(const std::string& text)
        {
            if (Word(text)) { Advance(); return true; }
            Error("expected '" + text + "' but found '" + Peek().Text + "'");
            return false;
        }
        /// <summary>读取标识符。</summary>
        /// <returns>标识符文本。</returns>
        std::string Identifier()
        {
            if (Peek().Kind == TokenKind::Identifier) { return Advance().Text; }
            Error("expected identifier");
            return std::string();
        }
        /// <summary>是否为块结束关键字。</summary>
        /// <returns>是时 true。</returns>
        [[nodiscard]] bool IsBlockEnd() const noexcept
        {
            return Word("end") || Word("else") || Word("elseif") || Word("until");
        }
        /// <summary>记录诊断但不移动 token（词法层使用）。</summary>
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
        /// <summary>记录诊断。</summary>
        /// <param name="message">消息。</param>
        void Error(const std::string& message)
        {
            Diagnose(message, Peek().Line, Peek().Column);
            if (!AtEnd()) { Advance(); }
        }
        /// <summary>可选分号。</summary>
        void OptionalSemicolon() { if (Match(";")) { Advance(); } }

        // ---- 发射 ---------------------------------------------------------
        /// <summary>当前上下文。</summary>
        /// <returns>上下文引用。</returns>
        [[nodiscard]] Context& Current() { return contexts.back(); }
        /// <summary>当前构造器。</summary>
        /// <returns>构造器引用。</returns>
        [[nodiscard]] ChunkBuilder& Builder() { return *contexts.back().Builder; }
        /// <summary>发射指令。</summary>
        /// <param name="op">操作码。</param>
        /// <param name="a">主操作数。</param>
        /// <returns>指令下标。</returns>
        /// <remarks>
        /// 局部槽被闭包提升后，之后才生成的读写指令必须改用捕获环境槽；
        /// 数值 for 的条件与增量都属于这类（条件先生成、增量后生成）。
        /// 在 Emit 层统一改写可避免漏改造成的读写错位甚至死循环。
        /// </remarks>
        Int32 Emit(OpCode op, Int32 a = 0)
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
            return static_cast<Int32>(Builder().Emit(op, a));
        }
        /// <summary>当前偏移。</summary>
        /// <returns>偏移。</returns>
        [[nodiscard]] Int32 Offset() const { return contexts.back().Builder->Offset(); }
        /// <summary>发射跳转占位。</summary>
        /// <param name="op">跳转操作码。</param>
        /// <returns>待回填下标。</returns>
        Int32 Jump(OpCode op) { return Builder().EmitJump(op); }
        /// <summary>回填跳转。</summary>
        /// <param name="instruction">占位下标。</param>
        /// <param name="target">目标偏移。</param>
        void Patch(Int32 instruction, Int32 target = -1) { Builder().Patch(instruction, target); }
        /// <summary>加入名字常量。</summary>
        /// <param name="text">名字。</param>
        /// <returns>常量下标。</returns>
        Int32 Name(const std::string& text) { return Builder().AddName(text); }
        /// <summary>预留 chunk。</summary>
        /// <param name="name">名字。</param>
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
        // 与 JavaScriptCompiler 的解析链保持一致，两个前端因此可以共享
        // VM 的捕获环境、局部环境以及 BytecodeVerifier 的边界检查。
        /// <summary>类型 <c>VariableSource</c>：职责与用法见下列公开成员。</summary>
        struct VariableSource final
        {
            /// <summary>字段 <c>Local</c>：保存所属类型的状态。</summary>
            bool Local = false;
            /// <summary>字段 <c>Slot</c>：保存所属类型的状态。</summary>
            Int32 Slot = -1;
        };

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
                // 与 JavaScriptCompiler 一致：局部槽号与捕获环境槽号是两套编号，
                // 提升后操作数必须改成环境槽号，否则捕获非首槽变量会越界。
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

        [[nodiscard]] Int32 ResolveCurrentCapture(const std::string& name)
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

        void EmitVariableRead(const std::string& identifier)
        {
            const Int32 slot = Builder().ResolveLocal(identifier);
            if (slot >= 0)
            {
                const auto promoted =
                    Current().Chunk->LocalCaptureSlots.size() > static_cast<SizeType>(slot)
                        ? Current().Chunk->LocalCaptureSlots[static_cast<SizeType>(slot)] : -1;
                Emit(promoted >= 0 ? OpCode::GetLocalCapture : OpCode::GetLocal,
                     promoted >= 0 ? promoted : slot);
                return;
            }
            const Int32 capture = ResolveCurrentCapture(identifier);
            if (capture >= 0) { Emit(OpCode::GetCapture, capture); }
            else { Emit(OpCode::GetGlobal, Name(identifier)); }
        }

        /// <summary>写局部槽并丢弃结果（自动改用提升后的捕获环境槽）。</summary>
        /// <param name="slot">局部槽号。</param>
        void EmitLocalWriteDiscard(Int32 slot)
        {
            const auto& slots = Current().Chunk->LocalCaptureSlots;
            const Int32 promoted = slots.size() > static_cast<SizeType>(slot)
                ? slots[static_cast<SizeType>(slot)] : -1;
            Emit(promoted >= 0 ? OpCode::SetLocalCaptureDiscard : OpCode::SetLocalDiscard,
                 promoted >= 0 ? promoted : slot);
        }

        /// <summary>取语句级写入的融合指令（写回并弹栈）。</summary>
        /// <param name="writeOp">普通写入指令。</param>
        /// <returns>融合指令；Halt 表示该指令无融合形式。</returns>
        [[nodiscard]] static OpCode DiscardWriteOp(OpCode writeOp) noexcept
        {
            switch (writeOp)
            {
            case OpCode::SetGlobal:       return OpCode::SetGlobalDiscard;
            case OpCode::SetLocal:        return OpCode::SetLocalDiscard;
            case OpCode::SetCapture:      return OpCode::SetCaptureDiscard;
            case OpCode::SetLocalCapture: return OpCode::SetLocalCaptureDiscard;
            default:                      return OpCode::Halt;
            }
        }

        /// <summary>把变量写回指令按捕获状态规范化。</summary>
        /// <param name="readOp">左值读取指令。</param>
        /// <returns>对应写回指令；Halt 表示非法左值。</returns>
        [[nodiscard]] static OpCode CaptureWriteOp(OpCode readOp) noexcept
        {
            switch (readOp)
            {
            case OpCode::GetGlobal:       return OpCode::SetGlobal;
            case OpCode::GetCapture:      return OpCode::SetCapture;
            case OpCode::GetLocalCapture: return OpCode::SetLocalCapture;
            case OpCode::GetLocal:        return OpCode::SetLocal;
            case OpCode::GetField:        return OpCode::SetField;
            case OpCode::GetIndex:        return OpCode::SetIndex;
            default:                      return OpCode::Halt;
            }
        }

        // ---- 语句 ---------------------------------------------------------
        /// <summary>解析一条语句。</summary>
        void ParseStatement()
        {
            if (Match(";")) { Advance(); return; }
            if (Word("local")) { ParseLocal(); return; }
            if (Word("function")) { ParseGlobalFunction(); return; }
            if (Word("if")) { ParseIf(); return; }
            if (Word("while")) { ParseWhile(); return; }
            if (Word("repeat")) { ParseRepeat(); return; }
            if (Word("for")) { ParseFor(); return; }
            if (Word("return"))
            {
                Advance();
                if (AtEnd() || IsBlockEnd() || Match(";") || Word("end"))
                {
                    Emit(OpCode::Undefined);
                }
                else
                {
                    ParseExpression();
                }
                OptionalSemicolon();
                Emit(OpCode::Return);
                return;
            }
            if (Word("break"))
            {
                Advance();
                if (Current().Loops.empty())
                {
                    Error("break outside loop");
                    return;
                }
                Current().Loops.back().Breaks.push_back(Jump(OpCode::Jump));
                return;
            }
            if (Word("do"))
            {
                Advance();
                Builder().BeginScope();
                ParseBlockUntilEnd();
                ExpectWord("end");
                Builder().EndScope();
                return;
            }
            ParseAssignmentOrCall();
        }

        /// <summary>解析块（直到块结束关键字）。</summary>
        void ParseBlockUntilEnd()
        {
            while (!AtEnd() && !IsBlockEnd()) { ParseStatement(); }
        }

        /// <summary>解析 local 声明。</summary>
        void ParseLocal()
        {
            Advance();   // local
            if (Word("function"))
            {
                Advance();
                const std::string name = Identifier();
                CompileFunction(name, true);
                return;
            }
            std::vector<Int32> slots;
            slots.push_back(Builder().DeclareLocal(Identifier()));
            while (Match(","))
            {
                Advance();
                slots.push_back(Builder().DeclareLocal(Identifier()));
            }
            if (Match("="))
            {
                Advance();
                SizeType index = 0;
                for (;;)
                {
                    ParseExpression();
                    if (index < slots.size()) { EmitLocalWriteDiscard(slots[index]); }
                    else { Emit(OpCode::Pop); }
                    ++index;
                    if (!Match(",")) { break; }
                    Advance();
                }
                for (; index < slots.size(); ++index)
                {
                    Emit(OpCode::Undefined);
                    EmitLocalWriteDiscard(slots[index]);
                }
            }
            else
            {
                for (Int32 slot : slots)
                {
                    Emit(OpCode::Undefined);
                    EmitLocalWriteDiscard(slot);
                }
            }
            OptionalSemicolon();
        }

        /// <summary>解析全局函数声明。</summary>
        void ParseGlobalFunction()
        {
            Advance();   // function
            std::string name = Identifier();
            while (Match("."))
            {
                Advance();
                name += "." + Identifier();
            }
            CompileFunction(name, false);
        }

        /// <summary>解析赋值或函数调用语句。</summary>
        void ParseAssignmentOrCall()
        {
            const SizeType before = static_cast<SizeType>(Offset());
            ParseExpression();
            if (Match("="))
            {
                Advance();
                auto& code = Builder().Chunk().Code;
                if (code.size() <= before)
                {
                    Error("invalid assignment target");
                    return;
                }
                const Instruction last = code.back();
                // 捕获变量与局部捕获变量同样是合法左值，必须写回共享 cell。
                const OpCode writeOp = CaptureWriteOp(last.Op);
                if (writeOp == OpCode::Halt)
                {
                    Error("invalid assignment target");
                    return;
                }
                code.pop_back();
                ParseExpression();
                const OpCode discardOp = DiscardWriteOp(writeOp);
                if (discardOp != OpCode::Halt) { Emit(discardOp, last.A); }
                else { Emit(writeOp, last.A); Emit(OpCode::Pop); }
                return;
            }
            Emit(OpCode::Pop);
            OptionalSemicolon();
        }

        /// <summary>解析 if / elseif / else / end。</summary>
        void ParseIf()
        {
            Advance();
            std::vector<Int32> endJumps;
            ParseExpression();
            ExpectWord("then");
            const Int32 elseJump = Jump(OpCode::JumpIfFalse);
            // Lua 的每个分支都是独立块：分支内 local 不泄漏到外层。
            Builder().BeginScope();
            ParseBlockUntilEnd();
            Builder().EndScope();
            endJumps.push_back(Jump(OpCode::Jump));
            Patch(elseJump);
            while (Word("elseif"))
            {
                Advance();
                ParseExpression();
                ExpectWord("then");
                const Int32 nextJump = Jump(OpCode::JumpIfFalse);
                Builder().BeginScope();
                ParseBlockUntilEnd();
                Builder().EndScope();
                endJumps.push_back(Jump(OpCode::Jump));
                Patch(nextJump);
            }
            if (Word("else"))
            {
                Advance();
                Builder().BeginScope();
                ParseBlockUntilEnd();
                Builder().EndScope();
            }
            ExpectWord("end");
            for (Int32 jump : endJumps) { Patch(jump); }
        }

        /// <summary>解析 while / do / end。</summary>
        void ParseWhile()
        {
            Advance();
            const Int32 loopStart = Offset();
            ParseExpression();
            ExpectWord("do");
            builderPushLoop();
            const Int32 exitJump = Jump(OpCode::JumpIfFalse);
            Builder().BeginScope();
            ParseBlockUntilEnd();
            Builder().EndScope();
            ExpectWord("end");
            Emit(OpCode::Jump, loopStart);
            Patch(exitJump);
            PatchLoop();
        }

        /// <summary>解析 repeat / until。</summary>
        void ParseRepeat()
        {
            Advance();
            const Int32 loopStart = Offset();
            Builder().BeginScope();
            builderPushLoop();
            while (!AtEnd() && !Word("until")) { ParseStatement(); }
            ExpectWord("until");
            ParseExpression();
            Emit(OpCode::JumpIfFalse, loopStart);
            Builder().EndScope();
            PatchLoop();
        }

        /// <summary>压入循环上下文。</summary>
        void builderPushLoop() { Current().Loops.push_back(Loop{}); }

        /// <summary>回填 break 并弹出循环上下文。</summary>
        void PatchLoop()
        {
            const Loop loop = std::move(Current().Loops.back());
            Current().Loops.pop_back();
            for (Int32 jump : loop.Breaks) { Patch(jump); }
        }

        /// <summary>尝试读取一个独立的数值常量（含前导负号），成功时消费对应 token。</summary>
        /// <param name="value">读到的常量值。</param>
        /// <returns>是独立数值常量时为 true。</returns>
        /// <remarks>
        /// 只接受后面紧跟 `,` / `;` / `do` 的单个数字 token，避免把 `n+1`
        /// 之类表达式误判成常量。失败时不消费任何 token，交给 ParseExpression。
        /// </remarks>
        [[nodiscard]] bool TryReadNumericConstant(Float64& value)
        {
            SizeType look = current;
            bool negative = false;
            if (look < tokens.size() && tokens[look].Kind == TokenKind::Symbol &&
                tokens[look].Text == "-")
            {
                negative = true;
                ++look;
            }
            if (look >= tokens.size() || tokens[look].Kind != TokenKind::Number) { return false; }
            const SizeType after = look + 1;
            if (after >= tokens.size()) { return false; }
            const Token& next = tokens[after];
            const bool boundary =
                (next.Kind == TokenKind::Symbol &&
                 (next.Text == "," || next.Text == ";" || next.Text == ")")) ||
                (next.Kind == TokenKind::Identifier && next.Text == "do");
            if (!boundary) { return false; }
            value = negative ? -tokens[look].Number : tokens[look].Number;
            while (current <= look && current + 1 < tokens.size()) { Advance(); }
            return true;
        }

        /// <summary>解析数值 for。</summary>
        void ParseFor()
        {
            Advance();   // for
            const std::string variable = Identifier();
            if (!Expect("="))
            {
                // 泛型 for (for k,v in pairs(t)) 不在子集内，跳过整段
                while (!AtEnd() && !Word("do")) { Advance(); }
                if (Word("do")) { Advance(); }
                ParseBlockUntilEnd();
                ExpectWord("end");
                return;
            }
            // 数值 for 的循环变量与临时槽都属于循环块，end 之后不可见。
            Builder().BeginScope();
            const Int32 slot = Builder().DeclareLocal(variable);
            ParseExpression();          // start
            Emit(OpCode::SetLocal, slot);
            Emit(OpCode::Pop);            Expect(",");
            // limit / step 是独立数值常量时直接内联进循环条件与增量：
            // 条件变成 GetLocal + Constant 后可由优化器融合成 CompareLocalConst，
            // 步长为 1 的增量则可融合成 IncLocal，无需占用临时局部槽。
            Float64 constantLimit = 0.0;
            const bool limitIsConstant = TryReadNumericConstant(constantLimit);
            Int32 limitSlot = -1;
            if (!limitIsConstant)
            {
                limitSlot = Builder().DeclareLocal("<limit>");
                ParseExpression();          // limit
                Emit(OpCode::SetLocal, limitSlot);
                Emit(OpCode::Pop);
            }

            Float64 constantStep = 1.0;
            bool stepIsConstant = true;
            Int32 stepSlot = -1;
            bool ascending = true;
            if (Match(","))
            {
                Advance();
                if (!TryReadNumericConstant(constantStep))
                {
                    stepIsConstant = false;
                    stepSlot = Builder().DeclareLocal("<step>");
                    if ((Match("-") && Peek(1).Kind == TokenKind::Number) ||
                        (Peek().Kind == TokenKind::Number && Peek().Number < 0))
                    {
                        ascending = false;
                    }
                    ParseExpression();
                    Emit(OpCode::SetLocal, stepSlot);
                    Emit(OpCode::Pop);
                }
            }
            if (stepIsConstant) { ascending = constantStep >= 0.0; }
            ExpectWord("do");
            const Int32 loopStart = Offset();
            auto emitLimit = [&]()
            {
                if (limitIsConstant)
                {
                    Emit(OpCode::Constant,
                         Builder().AddConstant(ScriptValue::Number(constantLimit)));
                }
                else
                {
                    Emit(OpCode::GetLocal, limitSlot);
                }
            };
            if (stepIsConstant)
            {
                EmitVariableRead(variable);
                emitLimit();
                // 正步长 i <= limit，负步长 i >= limit
                Emit(ascending ? OpCode::LessEqual : OpCode::GreaterEqual);
            }
            else
            {
                // 动态步长必须在运行期按符号选方向：原实现只看编译期 token，
                // `local st = -2; for i = 5, 1, st` 会被误判为正步长而空转。
                Emit(OpCode::GetLocal, stepSlot);
                Emit(OpCode::Constant,
                     Builder().AddConstant(ScriptValue::Number(0.0)));
                Emit(OpCode::GreaterEqual);
                const Int32 negativeJump = Jump(OpCode::JumpIfFalse);
                EmitVariableRead(variable);
                emitLimit();
                Emit(OpCode::LessEqual);
                const Int32 endJump = Jump(OpCode::Jump);
                Patch(negativeJump);
                EmitVariableRead(variable);
                emitLimit();
                Emit(OpCode::GreaterEqual);
                Patch(endJump);
            }
            const Int32 exitJump = Jump(OpCode::JumpIfFalse);
            builderPushLoop();
            ParseBlockUntilEnd();
            ExpectWord("end");
            // 增量在循环体之后生成：此循环变量可能已被闭包提升，
            // 读写都必须走提升后的环境槽，否则会读写到过期的局部槽。
            EmitVariableRead(variable);
            if (stepIsConstant)
            {
                Emit(OpCode::Constant,
                     Builder().AddConstant(ScriptValue::Number(constantStep)));
            }
            else
            {
                Emit(OpCode::GetLocal, stepSlot);
            }
            Emit(OpCode::Add);
            EmitLocalWriteDiscard(slot);
            Emit(OpCode::Jump, loopStart);
            Patch(exitJump);
            PatchLoop();
            Builder().EndScope();
        }

        // ---- 表达式 -------------------------------------------------------
        /// <summary>解析表达式（or 层）。</summary>
        void ParseExpression() { ParseOr(); }

        /// <summary>解析 or（短路返回值）。</summary>
        void ParseOr()
        {
            ParseAnd();
            while (Word("or"))
            {
                Advance();
                const Int32 shortCircuit = Jump(OpCode::JumpIfTrueKeep);
                Emit(OpCode::Pop);
                ParseAnd();
                Patch(shortCircuit);
            }
        }

        /// <summary>解析 and（短路返回值）。</summary>
        void ParseAnd()
        {
            ParseComparison();
            while (Word("and"))
            {
                Advance();
                const Int32 shortCircuit = Jump(OpCode::JumpIfFalseKeep);
                Emit(OpCode::Pop);
                ParseComparison();
                Patch(shortCircuit);
            }
        }

        /// <summary>解析比较运算。</summary>
        void ParseComparison()
        {
            ParseBitwiseOr();
            for (;;)
            {
                OpCode op = OpCode::Halt;
                if (Match("<")) { op = OpCode::Less; }
                else if (Match("<=")) { op = OpCode::LessEqual; }
                else if (Match(">")) { op = OpCode::Greater; }
                else if (Match(">=")) { op = OpCode::GreaterEqual; }
                else if (Match("==")) { op = OpCode::StrictEqual; }
                else if (Match("~=")) { op = OpCode::StrictNotEqual; }
                else { break; }
                Advance();
                ParseBitwiseOr();
                Emit(op);
            }
        }

        /// <summary>解析按位或（|）。</summary>
        void ParseBitwiseOr()
        {
            ParseBitwiseXor();
            while (Match("|"))
            {
                Advance();
                ParseBitwiseXor();
                Emit(OpCode::BitOr);
            }
        }

        /// <summary>解析按位异或（Lua 的二元 ~）。</summary>
        void ParseBitwiseXor()
        {
            ParseBitwiseAnd();
            while (Match("~"))
            {
                Advance();
                ParseBitwiseAnd();
                Emit(OpCode::BitXor);
            }
        }

        /// <summary>解析按位与（&amp;）。</summary>
        void ParseBitwiseAnd()
        {
            ParseShift();
            while (Match("&"))
            {
                Advance();
                ParseShift();
                Emit(OpCode::BitAnd);
            }
        }

        /// <summary>解析移位（&lt;&lt; / &gt;&gt;）。</summary>
        void ParseShift()
        {
            ParseConcat();
            while (Match("<<") || Match(">>"))
            {
                const bool left = Match("<<");
                Advance();
                ParseConcat();
                Emit(left ? OpCode::ShiftLeft : OpCode::ShiftRight);
            }
        }

        /// <summary>解析字符串连接（右结合）。</summary>
        void ParseConcat()
        {
            ParseAdditive();
            if (Match(".."))
            {
                Advance();
                ParseConcat();
                Emit(OpCode::Concat);
            }
        }

        /// <summary>解析加减。</summary>
        void ParseAdditive()
        {
            ParseMultiplicative();
            while (Match("+") || Match("-"))
            {
                const bool plus = Match("+");
                Advance();
                ParseMultiplicative();
                Emit(plus ? OpCode::Add : OpCode::Sub);
            }
        }

        /// <summary>解析乘除取余。</summary>
        void ParseMultiplicative()
        {
            ParseUnary();
            while (Match("*") || Match("/") || Match("%") || Match("//"))
            {
                const std::string op = Advance().Text;
                ParseUnary();
                Emit(op == "*" ? OpCode::Mul :
                     (op == "%" ? OpCode::Mod :
                      (op == "//" ? OpCode::FloorDiv : OpCode::Div)));
            }
        }

        /// <summary>解析一元运算。</summary>
        void ParseUnary()
        {
            if (Word("not"))
            {
                Advance();
                ParseUnary();
                Emit(OpCode::Not);
                return;
            }
            if (Match("-"))
            {
                Advance();
                ParseUnary();
                Emit(OpCode::Neg);
                return;
            }
            if (Match("#"))
            {
                Advance();
                ParseUnary();
                Emit(OpCode::Length);
                return;
            }
            if (Match("~"))
            {
                Advance();
                ParseUnary();
                Emit(OpCode::BitNot);
                return;
            }
            ParsePower();
        }

        /// <summary>解析幂运算（^ 右结合，优先级高于一元运算）。</summary>
        void ParsePower()
        {
            ParsePostfix();
            if (Match("^"))
            {
                Advance();
                ParseUnary();
                Emit(OpCode::Pow);
            }
        }

        /// <summary>解析后缀（调用 / 下标 / 成员）。</summary>
        void ParsePostfix()
        {
            ParsePrimary();
            for (;;)
            {
                if (Match("("))
                {
                    Advance();
                    UInt32 count = 0;
                    if (!Match(")"))
                    {
                        for (;;)
                        {
                            ParseExpression();
                            ++count;
                            if (!Match(",")) { break; }
                            Advance();
                        }
                    }
                    Expect(")");
                    Emit(OpCode::Call, static_cast<Int32>(count));
                    continue;
                }
                if (Match("["))
                {
                    Advance();
                    ParseExpression();
                    Expect("]");
                    Emit(OpCode::GetIndex);
                    continue;
                }
                if (Match("."))
                {
                    Advance();
                    Emit(OpCode::GetField, Name(Identifier()));
                    continue;
                }
                if (Match(":"))
                {
                    Advance();
                    const std::string method = Identifier();
                    if (Match("("))
                    {
                        // obj:method(x) 等价于 obj.method(obj, x)。
                        // 先复制 receiver，再用栈顶副本取方法，栈变成
                        // receiver, callee, arg0..argN-1，交给 CallMethod 重排。
                        Emit(OpCode::Dup);
                        Emit(OpCode::GetField, Name(method));
                        Advance();
                        UInt32 count = 0;
                        if (!Match(")"))
                        {
                            for (;;)
                            {
                                ParseExpression();
                                ++count;
                                if (!Match(",")) { break; }
                                Advance();
                            }
                        }
                        Expect(")");
                        Emit(OpCode::CallMethod, static_cast<Int32>(count));
                    }
                    else
                    {
                        // 不带调用括号时退化为取成员，保持既有宽容行为。
                        Emit(OpCode::GetField, Name(method));
                    }
                    continue;
                }
                break;
            }
        }

        /// <summary>解析基本表达式。</summary>
        void ParsePrimary()
        {
            const Token token = Peek();
            if (token.Kind == TokenKind::Number)
            {
                Advance();
                Emit(OpCode::Constant, Builder().AddConstant(
                    ScriptValue::Number(token.Number)));
                return;
            }
            if (token.Kind == TokenKind::Text)
            {
                Advance();
                Emit(OpCode::Constant, Builder().AddConstant(
                    ScriptValue::Text(String(token.Text.c_str(), token.Text.size()))));
                return;
            }
            if (Match("("))
            {
                Advance();
                ParseExpression();
                Expect(")");
                return;
            }
            if (Match("{"))
            {
                ParseTable();
                return;
            }
            if (Word("true")) { Advance(); Emit(OpCode::True); return; }
            if (Word("false")) { Advance(); Emit(OpCode::False); return; }
            if (Word("nil")) { Advance(); Emit(OpCode::Null); return; }
            if (Word("function"))
            {
                Advance();
                (void)CompileFunctionBody(std::string(), false);
                return;
            }
            if (token.Kind == TokenKind::Identifier)
            {
                const std::string identifier = Advance().Text;
                EmitVariableRead(identifier);
                return;
            }
            Error("unexpected token '" + token.Text + "'");
            Emit(OpCode::Undefined);
        }

        /// <summary>解析表构造。</summary>
        void ParseTable()
        {
            Expect("{");
            UInt32 count = 0;
            SizeType arrayIndex = 1;
            while (!AtEnd() && !Match("}"))
            {
                if (Match("["))
                {
                    Advance();
                    ParseExpression();
                    Expect("]");
                    Expect("=");
                }
                else if (Peek().Kind == TokenKind::Identifier && Peek(1).Text == "=" &&
                         Peek(1).Kind == TokenKind::Symbol)
                {
                    // 先取出键名再前进：Advance() 有副作用，不能在一次表达式里调两次
                    const std::string keyName = Advance().Text;
                    Emit(OpCode::Constant, Builder().AddConstant(
                        ScriptValue::Text(String(keyName.c_str(), keyName.size()))));
                    Advance();   // "="
                }
                else
                {
                    const std::string autoKey = std::to_string(arrayIndex);
                    Emit(OpCode::Constant, Builder().AddConstant(
                        ScriptValue::Text(String(autoKey.c_str(), autoKey.size()))));
                    ++arrayIndex;
                }
                ParseExpression();
                ++count;
                if (!Match(",") && !Match(";")) { break; }
                Advance();
            }
            Expect("}");
            Emit(OpCode::MakeObject, static_cast<Int32>(count));
        }

        // ---- 函数 ---------------------------------------------------------
        /// <summary>编译有名函数（当前 token 位于参数列表的 "("）。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="localBinding">是否绑定为局部变量。</param>
        void CompileFunction(const std::string& name, bool localBinding)
        {
            const UInt32 index = CompileFunctionBody(name, localBinding);
            (void)index;
        }

        /// <summary>编译函数体；当前 token 位于 "("。</summary>
        /// <param name="name">函数名（空表示匿名）。</param>
        /// <param name="localBinding">是否绑定到局部槽。</param>
        /// <returns>chunk 下标。</returns>
        UInt32 CompileFunctionBody(const std::string& name, bool localBinding)
        {
            if (!Expect("("))
            {
                return 0;
            }
            std::vector<std::string> parameters;
            if (!Match(")"))
            {
                for (;;)
                {
                    parameters.push_back(Identifier());
                    if (!Match(",")) { break; }
                    Advance();
                }
            }
            Expect(")");
            const UInt32 index = ReserveChunk(name.empty() ? "<anonymous>" : name);
            // local function 要在进入函数体之前占好外层局部槽
            Int32 outerSlot = -1;
            if (localBinding && !name.empty())
            {
                outerSlot = Builder().DeclareLocal(name);
            }
            ScriptChunk chunk;
            chunk.Name = MakeScriptString(name.empty() ? "<anonymous>" : name);
            chunk.ParameterCount = static_cast<UInt32>(parameters.size());
            ChunkBuilder builder(chunk, &module.Names);
            contexts.push_back(Context{&chunk, &builder, {}});
            builder.BeginScope();
            for (const std::string& parameter : parameters)
            {
                builder.DeclareLocal(parameter);
            }
            if (localBinding && !name.empty())
            {
                // 函数体内部再留一个同名局部槽并装入自身，递归调用即可解析为局部
                const Int32 selfSlot = builder.DeclareLocal(name);
                Emit(OpCode::MakeFunction, static_cast<Int32>(index));
                Emit(OpCode::SetLocalDiscard, selfSlot);
            }
            ParseBlockUntilEnd();
            ExpectWord("end");
            builder.EndScope();
            const auto& generated = builder.Chunk().Code;
            if (generated.empty() || generated.back().Op != OpCode::Return)
            {
                Emit(OpCode::Undefined);
                Emit(OpCode::Return);
            }
            contexts.pop_back();
            module.Chunks[index] = std::move(chunk);

            Emit(OpCode::MakeFunction, static_cast<Int32>(index));
            if (!name.empty() && localBinding && outerSlot >= 0)
            {
                Emit(OpCode::SetLocalDiscard, outerSlot);
            }
            else if (!name.empty())
            {
                Emit(OpCode::SetGlobalDiscard, Name(name));
            }
            return index;
        }
    };
}  // namespace ASL::Scripting
