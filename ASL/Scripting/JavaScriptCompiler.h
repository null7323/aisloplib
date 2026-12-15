#pragma once

// ============================================================================
//  ASL/Scripting/JavaScriptCompiler.h
//  JavaScript / TypeScript 前端 —— 源码文本 → 字节码
//
//  支持范围（可验证的子集，不是完整 ECMAScript / TypeScript 实现）
//  --------------------------------------------------------------------------
//    * 声明：let / const / var、function 声明与函数表达式、interface / type（跳过）；
//    * 语句：if/else、while、for(;;)、return、break、continue、块、表达式语句；
//    * 表达式：字面量、算术 / 比较 / 逻辑 / 三元、赋值与复合赋值、
//      数组与对象字面量、下标与成员访问、函数调用、typeof；
//    * TypeScript：变量 / 参数 / 返回类型注解擦除、as 断言、
//      可选的编译期类型检查（number/string/boolean/any/void/数组，不匹配报错）；
//    * 宿主函数、Math.*、print/len/str/num/abs/... 由运行时注册，前端只发 Call。
//
//  编译采用「单遍递归下降 + 直接发射字节码」，跳转用占位指令 + 回填；
//  赋值表达式靠「删除左值读取指令、在右值之后重发写入指令」实现，
//  不需要 AST，也不做寄存器分配。
// ============================================================================

#include "Bytecode.h"
#include "Optimizer.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Scripting
{
    /// <summary>TypeScript 静态类型标签（编译期推断用）。</summary>
    enum class StaticType : UInt8
    {
        /// <summary>未知 / any。</summary>
        Any = 0,
        /// <summary>number。</summary>
        Number = 1,
        /// <summary>string。</summary>
        String = 2,
        /// <summary>boolean。</summary>
        Boolean = 3,
        /// <summary>null。</summary>
        Null = 4,
        /// <summary>undefined。</summary>
        Undefined = 5,
        /// <summary>数组。</summary>
        Array = 6,
        /// <summary>对象。</summary>
        Object = 7,
        /// <summary>函数。</summary>
        Function = 8,
        /// <summary>void。</summary>
        Void = 9,
    };

    /// <summary>JavaScript / TypeScript 编译器。</summary>
    class JavaScriptCompiler final
    {
    public:
        /// <summary>禁用实例化。</summary>
        JavaScriptCompiler() = delete;

        /// <summary>把源码编译为字节码模块。</summary>
        /// <param name="source">源码文本。</param>
        /// <param name="typeScript">是否按 TypeScript 解析（类型注解）。</param>
        /// <param name="typeChecking">是否执行编译期类型检查。</param>
        /// <returns>编译产物；失败时 Success 为 false 且带诊断。</returns>
        [[nodiscard]] static ScriptModule Compile(const std::string& source,
                                                  bool typeScript, bool typeChecking)
        {
            JavaScriptCompiler compiler(source, typeScript, typeChecking);
            return compiler.Run();
        }

    private:
        /// <summary>十六进制字符的值（非十六进制返回 0）。</summary>
        /// <param name="c">字符。</param>
        /// <returns>0~15。</returns>
        [[nodiscard]] static UInt32 HexValue(char c) noexcept
        {
            if (c >= '0' && c <= '9') { return static_cast<UInt32>(c - '0'); }
            if (c >= 'a' && c <= 'f') { return static_cast<UInt32>(c - 'a' + 10); }
            if (c >= 'A' && c <= 'F') { return static_cast<UInt32>(c - 'A' + 10); }
            return 0;
        }

        /// <summary>把一个码点按 UTF-8 追加到字符串（代理对由调用方拆分）。</summary>
        /// <param name="out">目标字节串。</param>
        /// <param name="code">码点。</param>
        static void AppendUtf8(std::string& out, UInt32 code)
        {
            if (code > 0x10FFFFu) { code = 0xFFFDu; }
            if (code < 0x80u)
            {
                out.push_back(static_cast<char>(code));
            }
            else if (code < 0x800u)
            {
                out.push_back(static_cast<char>(0xC0u | (code >> 6)));
                out.push_back(static_cast<char>(0x80u | (code & 0x3Fu)));
            }
            else if (code < 0x10000u)
            {
                out.push_back(static_cast<char>(0xE0u | (code >> 12)));
                out.push_back(static_cast<char>(0x80u | ((code >> 6) & 0x3Fu)));
                out.push_back(static_cast<char>(0x80u | (code & 0x3Fu)));
            }
            else
            {
                out.push_back(static_cast<char>(0xF0u | (code >> 18)));
                out.push_back(static_cast<char>(0x80u | ((code >> 12) & 0x3Fu)));
                out.push_back(static_cast<char>(0x80u | ((code >> 6) & 0x3Fu)));
                out.push_back(static_cast<char>(0x80u | (code & 0x3Fu)));
            }
        }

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

        /// <summary>循环跳转上下文。</summary>
        struct Loop final
        {
            /// <summary>待回填的 break 跳转。</summary>
            std::vector<Int32> Breaks;
            /// <summary>待回填的 continue 跳转。</summary>
            std::vector<Int32> Continues;
            /// <summary>是否为 switch（只接受 break，continue 继续向外找循环）。</summary>
            bool IsSwitch = false;
            /// <summary>语句标签（空串表示无标签）。</summary>
            std::string Label;
            /// <summary>进入循环时静态活动的 try 处理器层数。</summary>
            Int32 HandlerDepth = 0;
        };

        /// <summary>函数编译上下文（只持有指向栈上对象的指针）。</summary>
        struct Context final
        {
            /// <summary>字节码块。</summary>
            ScriptChunk* Chunk = nullptr;
            /// <summary>构造器。</summary>
            ChunkBuilder* Builder = nullptr;
            /// <summary>循环栈。</summary>
            std::vector<Loop> Loops;
            /// <summary>变量静态类型。</summary>
            std::map<std::string, UInt8> Types;
            /// <summary>当前函数的自由变量捕获槽。</summary>
            std::map<std::string, Int32> Captures;
            /// <summary>字段 <c>CaptureSources</c>：保存所属类型的状态。</summary>
            std::vector<ScriptCapture> CaptureSources;
            /// <summary>函数声明的返回类型。</summary>
            UInt8 ReturnType = 0;
            /// <summary>当前静态处于活动状态的 try 处理器层数。</summary>
            Int32 HandlerDepth = 0;
            /// <summary>当前函数的只读局部槽（const 声明）。</summary>
            std::set<Int32> ConstantSlots;
            /// <summary>顶层只读全局（const 声明的名字索引）。</summary>
            std::set<Int32> ConstantGlobals;
        };

        std::string source;
        bool typeScript = false;
        bool typeChecking = false;
        SizeType position = 0;
        Int32 line = 1;
        Int32 column = 1;
        std::vector<Token> tokens;
        SizeType current = 0;
        ScriptModule module;
        std::vector<Context> contexts;
        /// <summary>待绑定到下一个 loop / switch 的标签。</summary>
        std::string pendingLabel;

        /// <summary>构造编译器。</summary>
        /// <param name="text">源码。</param>
        /// <param name="ts">TypeScript 模式。</param>
        /// <param name="check">类型检查开关。</param>
        JavaScriptCompiler(const std::string& text, bool ts, bool check)
            : source(text), typeScript(ts), typeChecking(check) {}

        /// <summary>执行编译。</summary>
        /// <returns>编译产物。</returns>
        ScriptModule Run()
        {
            Tokenize();
            const UInt32 mainIndex = ReserveChunk("<main>");
            ScriptChunk mainChunk;
            mainChunk.Name = "<main>";
            ChunkBuilder mainBuilder(mainChunk, &module.Names);
            contexts.push_back(Context{&mainChunk, &mainBuilder, {}, {}, {}, {}, 0, 0});
            mainBuilder.BeginScope();
            while (!AtEnd())
            {
                ParseStatement();
            }
            mainBuilder.EndScope();
            Emit(OpCode::Halt);
            contexts.pop_back();
            module.Chunks[mainIndex] = std::move(mainChunk);
            module.Success = module.Diagnostics.empty();
            // 局部 superinstruction 融合：只在编译完全成功时改写，避免
            // 诊断路径上的半成品字节码被优化器进一步搅乱。
            if (module.Success) { ScriptOptimizer::Optimize(module); }
            return std::move(module);
        }

        // ---- 词法 ---------------------------------------------------------
        /// <summary>把源码切成词法单元。</summary>
        void Tokenize()
        {
            static const char* multi[] = {"===", "!==", "==", "!=", "<=", ">=", ">>>=", ">>=",
                                         "<<=", "**=", "&&=", "||=", "?" "?=", "&&", "||",
                                         "+=", "-=", "*=", "/=", "%=", "=>", "++", "--", "**",
                                         "??", "?.", ">>>", "<<", ">>", "&=", "|=", "^="};
            while (position < source.size())
            {
                const char c = source[position];
                if (c == '\n') { ++line; column = 1; ++position; continue; }
                if (c == ' ' || c == '\t' || c == '\r' || c == '\v' || c == '\f')
                {
                    ++position; ++column; continue;
                }
                if (c == '/' && position + 1 < source.size() && source[position + 1] == '/')
                {
                    while (position < source.size() && source[position] != '\n') { AdvanceChar(); }
                    continue;
                }
                if (c == '/' && position + 1 < source.size() && source[position + 1] == '*')
                {
                    const Int32 commentLine = line;
                    const Int32 commentColumn = column;
                    AdvanceChar(); AdvanceChar();
                    bool closed = false;
                    while (position + 1 < source.size())
                    {
                        if (source[position] == '*' && source[position + 1] == '/')
                        {
                            AdvanceChar(); AdvanceChar();
                            closed = true;
                            break;
                        }
                        AdvanceChar();
                    }
                    if (!closed)
                    {
                        Diagnose("unterminated block comment", commentLine, commentColumn);
                    }
                    continue;
                }
                const Int32 startLine = line;
                const Int32 startColumn = column;
                if (std::isdigit(static_cast<unsigned char>(c)))
                {
                    const SizeType start = position;

                    // 0x / 0b / 0o 字面量（ES2015 起是标准语法）。
                    // 少了这条，脚本里写 0xFF4C8DFF 这种颜色值会词法失败：
                    // 十六进制在前端很常见（颜色、掩码、位标志），必须支持。
                    if (c == '0' && position + 1 < source.size())
                    {
                        const char marker = source[position + 1];
                        int radix = 0;
                        if (marker == 'x' || marker == 'X') { radix = 16; }
                        else if (marker == 'b' || marker == 'B') { radix = 2; }
                        else if (marker == 'o' || marker == 'O') { radix = 8; }
                        if (radix != 0)
                        {
                            AdvanceChar();   // '0'
                            AdvanceChar();   // 进制标记
                            const SizeType digitsStart = position;
                            // 注意：十六进制的 A-F 不是 isdigit，必须用 isxdigit，
                            // 否则 0xFF 会被判成"没有数字"。
                            const auto isRadixDigit = [radix](char ch) noexcept
                            {
                                const unsigned char byte = static_cast<unsigned char>(ch);
                                if (radix == 16) { return std::isxdigit(byte) != 0; }
                                if (radix == 8) { return ch >= '0' && ch <= '7'; }
                                return ch == '0' || ch == '1';
                            };
                            while (position < source.size() && isRadixDigit(source[position]))
                            {
                                AdvanceChar();
                            }
                            Token token;
                            token.Kind = TokenKind::Number;
                            token.Text = source.substr(start, position - start);
                            // 只把数字部分交给 strtoull，避免把 0x 前缀喂进去。
                            const std::string digits =
                                source.substr(digitsStart, position - digitsStart);
                            if (digits.empty())
                            {
                                Diagnose("malformed number literal", startLine, startColumn);
                            }
                            token.Number = static_cast<Float64>(
                                std::strtoull(digits.c_str(), nullptr, radix));
                            token.Line = startLine;
                            token.Column = startColumn;
                            tokens.push_back(std::move(token));
                            continue;
                        }
                    }

                    while (position < source.size() &&
                           (std::isdigit(static_cast<unsigned char>(source[position])) ||
                            source[position] == '.'))
                    {
                        AdvanceChar();
                    }
                    if (position < source.size() && (source[position] == 'e' ||
                                                     source[position] == 'E'))
                    {
                        AdvanceChar();
                        if (position < source.size() && (source[position] == '+' ||
                                                         source[position] == '-'))
                        {
                            AdvanceChar();
                        }
                        while (position < source.size() &&
                               std::isdigit(static_cast<unsigned char>(source[position])))
                        {
                            AdvanceChar();
                        }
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
                            case 'b': ch = '\b'; break;
                            case 'f': ch = '\f'; break;
                            case 'v': ch = '\v'; break;
                            case '0': ch = '\0'; break;
                            case 'x':
                            {
                                // \xHH：两位十六进制
                                UInt32 code = 0;
                                int digits = 0;
                                while (digits < 2 && position + 1 < source.size() &&
                                       std::isxdigit(static_cast<unsigned char>(
                                           source[position + 1])))
                                {
                                    AdvanceChar();
                                    code = code * 16 + static_cast<UInt32>(HexValue(source[position]));
                                    ++digits;
                                }
                                ch = digits == 0 ? 'x' : static_cast<char>(code);
                                break;
                            }
                            case 'u':
                            {
                                // \uHHHH 与 \u{HHHHHH}：按 UTF-8 编码写入
                                UInt32 code = 0;
                                if (position + 1 < source.size() && source[position + 1] == '{')
                                {
                                    AdvanceChar();   // 吃掉 '{'
                                    while (position + 1 < source.size() &&
                                           source[position + 1] != '}')
                                    {
                                        AdvanceChar();
                                        code = code * 16 +
                                               static_cast<UInt32>(HexValue(source[position]));
                                    }
                                    if (position + 1 < source.size()) { AdvanceChar(); }
                                }
                                else
                                {
                                    for (int digits = 0; digits < 4 &&
                                         position + 1 < source.size() &&
                                         std::isxdigit(static_cast<unsigned char>(
                                             source[position + 1])); ++digits)
                                    {
                                        AdvanceChar();
                                        code = code * 16 +
                                               static_cast<UInt32>(HexValue(source[position]));
                                    }
                                }
                                AppendUtf8(value, code);
                                AdvanceChar();
                                continue;   // 码点已完整写入
                            }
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
                if (std::isalpha(static_cast<unsigned char>(c)) || c == '_' || c == '$')
                {
                    const SizeType start = position;
                    while (position < source.size() &&
                           (std::isalnum(static_cast<unsigned char>(source[position])) ||
                            source[position] == '_' || source[position] == '$'))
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
                    if (source.compare(position, length, candidate) != 0) { continue; }
                    // a?.5:1 是三元而非可选链：'?.' 后面紧跟数字时不合并。
                    if (candidate[0] == '?' && candidate[1] == '.' &&
                        position + length < source.size() &&
                        std::isdigit(static_cast<unsigned char>(source[position + length])))
                    {
                        continue;
                    }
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

        /// <summary>前移一个源字符并维护行列。</summary>
        void AdvanceChar()
        {
            if (position >= source.size()) { return; }
            if (source[position] == '\n') { ++line; column = 1; }
            else { ++column; }
            ++position;
        }

        // ---- token 辅助 ---------------------------------------------------
        /// <summary>当前 token。</summary>
        /// <returns>token 引用。</returns>
        [[nodiscard]] const Token& Peek(SizeType offset = 0) const noexcept
        {
            const SizeType index = current + offset < tokens.size()
                                       ? current + offset
                                       : tokens.size() - 1;
            return tokens[index];
        }
        /// <summary>是否已到结尾。</summary>
        /// <returns>是时 true。</returns>
        [[nodiscard]] bool AtEnd() const noexcept { return Peek().Kind == TokenKind::End; }
        /// <summary>消费当前 token。</summary>
        /// <returns>被消费的 token。</returns>
        Token Advance() { return tokens[current < tokens.size() - 1 ? current++ : current]; }
        /// <summary>是否匹配标识符 / 关键字。</summary>
        /// <param name="text">文本。</param>
        /// <returns>匹配时 true。</returns>
        [[nodiscard]] bool MatchWord(const std::string& text) const noexcept
        {
            return Peek().Kind == TokenKind::Identifier && Peek().Text == text;
        }
        /// <summary>是否匹配符号。</summary>
        /// <param name="text">文本。</param>
        /// <returns>匹配时 true。</returns>
        [[nodiscard]] bool Match(const std::string& text) const noexcept
        {
            return Peek().Kind == TokenKind::Symbol && Peek().Text == text;
        }
        /// <summary>消费期望的符号，不匹配时记录诊断。</summary>
        /// <param name="text">符号文本。</param>
        /// <returns>是否匹配。</returns>
        bool Expect(const std::string& text)
        {
            if (Match(text)) { Advance(); return true; }
            Error("expected '" + text + "' but found '" + Peek().Text + "'");
            return false;
        }
        /// <summary>消费期望的标识符并返回其文本。</summary>
        /// <param name="hint">错误提示。</param>
        /// <returns>标识符文本；失败为空。</returns>
        std::string ExpectIdentifier(const std::string& hint)
        {
            if (Peek().Kind == TokenKind::Identifier)
            {
                return Advance().Text;
            }
            Error("expected " + hint + " but found '" + Peek().Text + "'");
            return std::string();
        }
        /// <summary>可选分号（宽容 ASI）。</summary>
        void OptionalSemicolon()
        {
            if (Match(";")) { Advance(); }
        }
        /// <summary>记录诊断但不移动 token（词法层 / 不破坏后续解析时使用）。</summary>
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
            // 出错后至少前移一个 token，避免死循环
            if (!AtEnd()) { Advance(); }
        }

        // ---- 发射辅助 -----------------------------------------------------
        /// <summary>当前上下文。</summary>
        /// <returns>上下文引用。</returns>
        [[nodiscard]] Context& Current() { return contexts.back(); }
        /// <summary>当前构造器。</summary>
        /// <returns>构造器引用。</returns>
        [[nodiscard]] ChunkBuilder& Builder() { return *contexts.back().Builder; }
        /// <summary>发射指令。</summary>
        /// <param name="op">操作码。</param>
        /// <param name="a">主操作数。</param>
        /// <param name="b">备用操作数。</param>
        /// <returns>指令下标。</returns>
        /// <remarks>
        /// 局部槽一旦被闭包提升（PromoteLocal 写回 LocalCaptureSlots），
        /// 之后才生成的读写指令也必须使用捕获环境槽。循环条件、循环增量、
        /// 以及提升发生后继续解析的语句都属于这一类；在 Emit 层统一改写
        /// 比在每个调用点手工判断可靠得多。
        /// </remarks>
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
                (std::max)(context.Chunk->LocalEnvironmentCount, static_cast<UInt32>(capture + 1)));
            for (Instruction& instruction : context.Chunk->Code)
            {
                if (instruction.A != slot) { continue; }
                // 局部槽号与捕获环境槽号是两套编号：提升后必须把操作数一并
                // 改成环境槽号。若被捕获变量不是第 0 个局部槽（例如有形参、
                // 或 Lua local function 的自引用槽），只改 Op 会越界。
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
                const auto promoted = Current().Chunk->LocalCaptureSlots.size() > static_cast<SizeType>(slot)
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

        /// <summary>是否为 const 声明的局部槽。</summary>
        /// <param name="slot">局部槽号。</param>
        /// <returns>只读时 true。</returns>
        [[nodiscard]] bool IsConstantSlot(Int32 slot)
        {
            const auto& constants = Current().ConstantSlots;
            return constants.find(slot) != constants.end();
        }

        /// <summary>捕获槽是否来自 const 局部槽。</summary>
        /// <param name="capture">捕获环境槽号。</param>
        /// <returns>只读时 true。</returns>
        [[nodiscard]] bool IsConstantCapture(Int32 capture)
        {
            const ScriptChunk* chunk = Current().Chunk;
            for (SizeType slot = 0; slot < chunk->LocalCaptureSlots.size(); ++slot)
            {
                if (chunk->LocalCaptureSlots[slot] == capture)
                {
                    return IsConstantSlot(static_cast<Int32>(slot));
                }
            }
            return false;
        }

        /// <summary>检查左值是否违反 const 只读约束。</summary>
        /// <param name="readOp">左值读取指令。</param>
        /// <param name="operand">操作数。</param>
        /// <param name="errorLine">行号。</param>
        /// <param name="errorColumn">列号。</param>
        void CheckConstantTarget(OpCode readOp, Int32 operand, Int32 errorLine, Int32 errorColumn)
        {
            if (readOp == OpCode::GetLocal && IsConstantSlot(operand))
            {
                Diagnose("assignment to constant variable", errorLine, errorColumn);
            }
            else if (readOp == OpCode::GetLocalCapture && IsConstantCapture(operand))
            {
                Diagnose("assignment to constant variable", errorLine, errorColumn);
            }
            else if (readOp == OpCode::GetGlobal
                     && Current().ConstantGlobals.find(operand) != Current().ConstantGlobals.end())
            {
                Diagnose("assignment to constant variable", errorLine, errorColumn);
            }
        }

        /// <summary>当前指令偏移。</summary>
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
        /// <summary>
        /// 跳出当前作用域前弹出多余的活动处理器：break / continue / return
        /// 离开 try 时若不弹出，残留处理器会被后续 throw 误命中。
        /// </summary>
        /// <param name="targetDepth">目标作用域的活动处理器层数。</param>
        void EmitHandlerUnwind(Int32 targetDepth)
        {
            for (Int32 depth = Current().HandlerDepth; depth > targetDepth; --depth)
            {
                Emit(OpCode::PopHandler);
            }
        }
        /// <summary>压入循环上下文，记录进入时的处理器层数。</summary>
        /// <param name="isSwitch">是否为 switch 帧。</param>
        /// <param name="explicitLabel">显式标签（switch 各 clause 共用），空串时取 pendingLabel。</param>
        void PushLoop(bool isSwitch, const std::string& explicitLabel = std::string())
        {
            Loop loop;
            loop.IsSwitch = isSwitch;
            loop.Label = explicitLabel.empty() ? pendingLabel : explicitLabel;
            loop.HandlerDepth = Current().HandlerDepth;
            pendingLabel.clear();
            Current().Loops.push_back(loop);
        }
        /// <summary>加入名字常量。</summary>
        /// <param name="name">名字。</param>
        /// <returns>常量下标。</returns>
        Int32 Name(const std::string& text) { return Builder().AddName(text); }
        /// <summary>预留 chunk 槽位。</summary>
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

        // ---- 语句 ---------------------------------------------------------
        /// <summary>解析一条语句。</summary>
        void ParseStatement()
        {
            // 标签语句：`name: loop/switch/block`，供 break/continue 定向跳出
            if (Peek().Kind == TokenKind::Identifier &&
                Peek(1).Kind == TokenKind::Symbol && Peek(1).Text == ":")
            {
                const std::string label = Advance().Text;
                Advance();   // ':'
                pendingLabel = label;
                if (Match("{"))
                {
                    PushLoop(true);   // 标签块：只接受 break，跳到块尾
                    ParseBlock();
                    PatchLoopBreaks();
                    return;
                }
                if (MatchWord("for") || MatchWord("while") || MatchWord("do") ||
                    MatchWord("switch"))
                {
                    ParseStatement();
                    return;
                }
                pendingLabel.clear();
                Error("label must precede a loop, switch or block");
                return;
            }
            if (MatchWord("let") || MatchWord("const") || MatchWord("var"))
            {
                ParseVariableDeclaration();
                return;
            }
            if (MatchWord("function")) { ParseFunctionDeclaration(); return; }
            if (MatchWord("if")) { ParseIf(); return; }
            if (MatchWord("switch")) { ParseSwitch(); return; }
            if (MatchWord("try")) { ParseTry(); return; }
            if (MatchWord("throw")) { ParseThrow(); return; }
            if (MatchWord("while")) { ParseWhile(); return; }
            if (MatchWord("do")) { ParseDoWhile(); return; }
            if (MatchWord("for"))
            {
                if (IsForOfHeader()) { ParseForOf(); }
                else if (IsForInHeader()) { ParseForIn(); }
                else { ParseFor(); }
                return;
            }
            if (Match("{")) { ParseBlock(); return; }
            if (MatchWord("return"))
            {
                const Token keyword = Advance();
                UInt8 inferred = static_cast<UInt8>(StaticType::Undefined);
                // ASI：`return` 之后出现换行时按 `return;` 处理。
                // 否则 `return\n42;` 会被错误地当成 `return 42;`。
                const bool lineBreakAfterKeyword = !AtEnd() && Peek().Line > keyword.Line;
                if (lineBreakAfterKeyword || Match(";") || Match("}") || AtEnd())
                {
                    Emit(OpCode::Undefined);
                }
                else
                {
                    inferred = ParseExpression();
                }
                OptionalSemicolon();
                CheckReturn(inferred, keyword.Line, keyword.Column);
                EmitHandlerUnwind(0);
                Emit(OpCode::Return);
                return;
            }
            if (MatchWord("break") || MatchWord("continue"))
            {
                const bool isBreak = MatchWord("break");
                const Token keyword = Advance();
                std::string label;
                if (!AtEnd() && Peek().Kind == TokenKind::Identifier &&
                    Peek().Line == keyword.Line)
                {
                    label = Advance().Text;
                }
                OptionalSemicolon();
                Int32 target = -1;
                for (SizeType i = Current().Loops.size(); i > 0; --i)
                {
                    const Loop& loop = Current().Loops[i - 1];
                    if (!label.empty() && loop.Label != label) { continue; }
                    // continue 只作用于循环：跳过 switch / 标签块帧
                    if (!isBreak && loop.IsSwitch) { continue; }
                    target = static_cast<Int32>(i - 1);
                    break;
                }
                if (target < 0)
                {
                    if (!label.empty())
                    {
                        Error(std::string("label not found: ") + label);
                    }
                    else
                    {
                        Error(isBreak ? "break outside loop or switch"
                                      : "continue outside loop");
                    }
                    return;
                }
                Loop& loop = Current().Loops[static_cast<SizeType>(target)];
                EmitHandlerUnwind(loop.HandlerDepth);
                if (isBreak) { loop.Breaks.push_back(Jump(OpCode::Jump)); }
                else { loop.Continues.push_back(Jump(OpCode::Jump)); }
                return;
            }
            if (Match(";")) { Advance(); return; }
            if (typeScript && (MatchWord("interface") || MatchWord("type")))
            {
                SkipTypeDeclaration();
                return;
            }
            ParseExpression();
            Emit(OpCode::Pop);
            OptionalSemicolon();
        }

        /// <summary>跳过 interface / type 声明。</summary>
        void SkipTypeDeclaration()
        {
            Advance();
            if (Peek().Kind == TokenKind::Identifier) { Advance(); }
            if (Match("<"))
            {
                Int32 depth = 0;
                do
                {
                    if (Match("<")) { ++depth; }
                    if (Match(">")) { --depth; }
                    Advance();
                } while (depth > 0 && !AtEnd());
            }
            if (Match("{"))
            {
                Int32 depth = 0;
                do
                {
                    if (Match("{")) { ++depth; }
                    if (Match("}")) { --depth; }
                    Advance();
                } while (depth > 0 && !AtEnd());
                return;
            }
            while (!AtEnd() && !Match(";")) { Advance(); }
            OptionalSemicolon();
        }

        /// <summary>解析变量声明。</summary>
        void ParseVariableDeclaration()
        {
            const Token kindToken = Advance();   // let / const / var
            const bool readOnly = kindToken.Text == "const";
            // 顶层（主 chunk 且作用域深度 0）的 let/var 写入全局表：宿主需要
            // 读得到脚本变量、也需要取到箭头函数/函数表达式做回调。若留在
            // 帧局部槽里，Run 结束后就随帧销毁，宿主只能看到 function 声明。
            const bool globalScope = (contexts.size() == 1) && (Builder().ScopeDepth() <= 1);
            for (;;)
            {
                const Token name = Peek();
                const std::string identifier = ExpectIdentifier("variable name");
                if (identifier.empty()) { return; }
                const UInt8 declared = ParseTypeAnnotation();
                // 顶层变量直接住全局表：宿主可读、可取闭包；若只做"局部 +
                // 声明时镜像"，循环里的后续赋值不会同步，宿主会读到过期值。
                const Int32 slot = globalScope ? -1 : Builder().DeclareLocal(identifier);
                if (readOnly)
                {
                    if (globalScope) { Current().ConstantGlobals.insert(Name(identifier)); }
                    else { Current().ConstantSlots.insert(slot); }
                }
                Current().Types[identifier] = declared;
                // 声明语句的结果立即丢弃，用融合指令省掉一次 dispatch + Pop。
                // 若该槽随后被闭包提升，PromoteLocal 会把它改写成
                // SetLocalCaptureDiscard，语义保持一致。
                if (Match("="))
                {
                    Advance();
                    const UInt8 inferred = ParseExpression();
                    CheckAssignable(declared, inferred, name.Line, name.Column);
                    if (globalScope) { Emit(OpCode::SetGlobalDiscard, Name(identifier)); }
                    else { Emit(OpCode::SetLocalDiscard, slot); }
                }
                else
                {
                    Emit(OpCode::Undefined);
                    if (globalScope) { Emit(OpCode::SetGlobalDiscard, Name(identifier)); }
                    else { Emit(OpCode::SetLocalDiscard, slot); }
                }
                if (!Match(",")) { break; }
                Advance();
            }
            OptionalSemicolon();
        }

        /// <summary>解析函数声明。</summary>
        void ParseFunctionDeclaration()
        {
            const std::string identifier =
                (Peek(1).Kind == TokenKind::Identifier) ? Peek(1).Text : std::string();
            if (identifier.empty())
            {
                Error("expected function name after 'function'");
                return;
            }
            CompileFunctionBody(identifier);
        }

        /// <summary>解析块语句。</summary>
        void ParseBlock()
        {
            if (!Expect("{")) { return; }
            Builder().BeginScope();
            while (!AtEnd() && !Match("}"))
            {
                ParseStatement();
            }
            if (Match("}")) { Advance(); }
            Builder().EndScope();
        }

        /// <summary>解析 if / else。</summary>
        void ParseIf()
        {
            Advance();
            if (!Expect("(")) { return; }
            ParseExpression();
            Expect(")");
            const Int32 elseJump = Jump(OpCode::JumpIfFalse);
            ParseStatement();
            if (MatchWord("else"))
            {
                Advance();
                const Int32 endJump = Jump(OpCode::Jump);
                Patch(elseJump);
                ParseStatement();
                Patch(endJump);
            }
            else
            {
                Patch(elseJump);
            }
        }

        /// <summary>
        /// 解析 try / catch：try 体外包一层运行时异常处理器，catch 入口先
        /// 把异常值绑定到形参（无绑定则直接丢弃）。暂不支持 finally。
        /// </summary>
        void ParseTry()
        {
            Advance();   // try
            Builder().BeginScope();
            const Int32 handler = Jump(OpCode::PushHandler);
            Current().HandlerDepth += 1;
            ParseBlock();
            Current().HandlerDepth -= 1;
            Emit(OpCode::PopHandler);
            const Int32 skipCatch = Jump(OpCode::Jump);
            Patch(handler);
            if (MatchWord("catch"))
            {
                Advance();   // catch
                Builder().BeginScope();
                Int32 binding = -1;
                if (Match("("))
                {
                    Advance();
                    if (Peek().Kind == TokenKind::Identifier)
                    {
                        const Token name = Advance();
                        binding = Builder().DeclareLocal(name.Text);
                        Current().Types[name.Text] = static_cast<UInt8>(StaticType::Any);
                    }
                    Expect(")");
                }
                if (binding >= 0) { Emit(OpCode::SetLocalDiscard, binding); }
                else { Emit(OpCode::Pop); }
                ParseBlock();
                Builder().EndScope();
            }
            else if (MatchWord("finally"))
            {
                Error("finally clause is not supported");
                return;
            }
            else
            {
                Error("try requires a catch clause");
                return;
            }
            Patch(skipCatch);
            Builder().EndScope();
        }

        /// <summary>解析 throw 语句（表达式求值后由 Throw 指令抛出）。</summary>
        void ParseThrow()
        {
            const Token keyword = Advance();
            // ASI 规则：throw 后紧跟换行属于语法错误，而不是自动补分号。
            if (!AtEnd() && Peek().Line > keyword.Line)
            {
                Error("illegal newline after throw");
                return;
            }
            ParseExpression();
            OptionalSemicolon();
            Emit(OpCode::Throw);
        }

        /// <summary>从 <paramref name="from"/> 处的 '{' 找到匹配的 '}' 下标。</summary>
        /// <param name="from">'{' 的位置。</param>
        /// <returns>匹配的 '}' 下标；未闭合返回最后一个 token。</returns>
        [[nodiscard]] SizeType FindBlockEnd(SizeType from) const
        {
            Int32 depth = 0;
            for (SizeType i = from; i < tokens.size() && tokens[i].Kind != TokenKind::End; ++i)
            {
                if (tokens[i].Kind != TokenKind::Symbol) { continue; }
                if (tokens[i].Text == "{") { ++depth; }
                else if (tokens[i].Text == "}")
                {
                    --depth;
                    if (depth == 0) { return i; }
                }
            }
            return tokens.size() - 1;
        }

        /// <summary>判断 case 表达式是否为编译期常量单 token。</summary>
        /// <param name="token">token。</param>
        /// <param name="value">找到时写入对应的脚本值。</param>
        /// <returns>是常量时 true。</returns>
        [[nodiscard]] static bool ConstantCaseToken(const Token& token, ScriptValue& value)
        {
            if (token.Kind == TokenKind::Number)
            {
                value = ScriptValue::Number(token.Number);
                return true;
            }
            if (token.Kind == TokenKind::Text)
            {
                value = ScriptValue::Text(String(token.Text.c_str(), token.Text.size()));
                return true;
            }
            if (token.Kind == TokenKind::Identifier)
            {
                if (token.Text == "true") { value = ScriptValue::Boolean(true); return true; }
                if (token.Text == "false") { value = ScriptValue::Boolean(false); return true; }
                if (token.Text == "null") { value = ScriptValue::Null(); return true; }
                if (token.Text == "undefined") { value = ScriptValue::Undefined(); return true; }
            }
            return false;
        }

        /// <summary>解析 switch / case / default。</summary>
        /// <remarks>
        /// case 需要"比较区 + body 区"两段结构：先发射全部比较并记录跳转，
        /// 再逐段生成 body。这样 fallthrough（case 之间不写 break）才能正确
        /// 落入下一段 body，而不是重新比较。
        /// </remarks>
        void ParseSwitch()
        {
            Advance();   // switch
            const std::string switchLabel = pendingLabel;
            pendingLabel.clear();
            if (!Expect("(")) { return; }
            ParseExpression();
            Expect(")");
            const Int32 subject = Builder().DeclareLocal("<switch>");
            Emit(OpCode::SetLocal, subject);
            Emit(OpCode::Pop);
            if (!Expect("{")) { return; }

            struct Clause final
            {
                bool IsDefault = false;
                SizeType KeywordPos = 0;
                SizeType ExprStart = 0;
                SizeType ExprEnd = 0;
                SizeType BodyStart = 0;
                SizeType BodyEnd = 0;
            };
            const SizeType blockEnd = FindBlockEnd(current - 1);
            std::vector<Clause> clauses;
            Int32 depth = 0;
            for (SizeType i = current; i < blockEnd; ++i)
            {
                const Token& token = tokens[i];
                if (token.Kind == TokenKind::Symbol)
                {
                    if (token.Text == "{" || token.Text == "(" || token.Text == "[") { ++depth; }
                    else if (token.Text == "}" || token.Text == ")" || token.Text == "]")
                    {
                        --depth;
                    }
                    continue;
                }
                if (depth != 0 || token.Kind != TokenKind::Identifier) { continue; }
                if (token.Text != "case" && token.Text != "default") { continue; }

                Clause clause;
                clause.IsDefault = token.Text == "default";
                clause.KeywordPos = i;
                clause.ExprStart = i + 1;
                // 找顶层的 ':'；case 表达式里的三元 '?:' 要先配对掉。
                SizeType colon = i + 1;
                Int32 innerDepth = 0;
                Int32 pendingTernary = 0;
                for (; colon < blockEnd; ++colon)
                {
                    const Token& inner = tokens[colon];
                    if (inner.Kind != TokenKind::Symbol) { continue; }
                    if (inner.Text == "{" || inner.Text == "(" || inner.Text == "[")
                    {
                        ++innerDepth;
                    }
                    else if (inner.Text == "}" || inner.Text == ")" || inner.Text == "]")
                    {
                        --innerDepth;
                    }
                    else if (inner.Text == "?" && innerDepth == 0) { ++pendingTernary; }
                    else if (inner.Text == ":" && innerDepth == 0)
                    {
                        if (pendingTernary > 0) { --pendingTernary; continue; }
                        break;
                    }
                }
                clause.ExprEnd = colon;
                clause.BodyStart = colon + 1;
                clauses.push_back(clause);
            }
            for (SizeType i = 0; i < clauses.size(); ++i)
            {
                clauses[i].BodyEnd = (i + 1 < clauses.size()) ? clauses[i + 1].KeywordPos : blockEnd;
            }

            // 所有 case 都是编译期常量时，用一次跳转表分派替代顺序比较链。
            bool allConstant = !clauses.empty();
            for (const Clause& clause : clauses)
            {
                if (clause.IsDefault) { continue; }
                if (clause.ExprEnd != clause.ExprStart + 1 ||
                    clause.ExprStart >= tokens.size())
                {
                    allConstant = false;
                    break;
                }
                ScriptValue ignored;
                if (!ConstantCaseToken(tokens[clause.ExprStart], ignored))
                {
                    allConstant = false;
                    break;
                }
            }
            if (allConstant)
            {
                const SizeType tableIndex = Builder().Chunk().SwitchTables.size();
                ScriptSwitchTable table;
                table.SubjectSlot = static_cast<UInt32>(subject);
                SizeType defaultIndex = clauses.size();
                for (SizeType i = 0; i < clauses.size(); ++i)
                {
                    if (clauses[i].IsDefault) { defaultIndex = i; continue; }
                    ScriptValue key;
                    (void)ConstantCaseToken(tokens[clauses[i].ExprStart], key);
                    table.Keys.push_back(std::move(key));
                    table.Targets.push_back(-1);
                }
                table.DefaultTarget = -1;
                Builder().Chunk().SwitchTables.push_back(std::move(table));
                Emit(OpCode::SwitchJump, static_cast<Int32>(tableIndex));

                SizeType keyIndex = 0;
                std::vector<Int32> allBreaks;
                for (SizeType i = 0; i < clauses.size(); ++i)
                {
                    const Int32 bodyOffset = Offset();
                    // 不能跨 ParseStatement 持有表元素引用：嵌套 switch 会
                    // push 新表，导致 SwitchTables vector 重新分配。
                    ScriptSwitchTable& stored = Builder().Chunk().SwitchTables[tableIndex];
                    if (clauses[i].IsDefault) { stored.DefaultTarget = bodyOffset; }
                    else { stored.Targets[keyIndex++] = bodyOffset; }
                    current = clauses[i].BodyStart;
                    PushLoop(true, switchLabel);
                    while (current < clauses[i].BodyEnd && !AtEnd()) { ParseStatement(); }
                    const Loop frame = std::move(Current().Loops.back());
                    Current().Loops.pop_back();
                    for (Int32 jump : frame.Breaks) { allBreaks.push_back(jump); }
                }
                if (defaultIndex >= clauses.size())
                {
                    Builder().Chunk().SwitchTables[tableIndex].DefaultTarget = Offset();
                }
                for (Int32 jump : allBreaks) { Patch(jump); }
                current = blockEnd;
                if (Match("}")) { Advance(); }
                return;
            }

            // 比较区
            std::vector<Int32> enterJumps(clauses.size(), -1);
            for (SizeType i = 0; i < clauses.size(); ++i)
            {
                if (clauses[i].IsDefault) { continue; }
                current = clauses[i].KeywordPos + 1;
                Emit(OpCode::GetLocal, subject);
                ParseExpression();
                Emit(OpCode::StrictEqual);
                const Int32 skip = Jump(OpCode::JumpIfFalse);
                enterJumps[i] = Jump(OpCode::Jump);
                Patch(skip);
            }
            const Int32 unmatched = Jump(OpCode::Jump);

            // body 区
            SizeType defaultIndex = clauses.size();
            for (SizeType i = 0; i < clauses.size(); ++i)
            {
                if (clauses[i].IsDefault) { defaultIndex = i; break; }
            }
            std::vector<Int32> allBreaks;
            for (SizeType i = 0; i < clauses.size(); ++i)
            {
                const Int32 bodyOffset = Offset();
                if (enterJumps[i] >= 0) { Patch(enterJumps[i], bodyOffset); }
                if (i == defaultIndex) { Patch(unmatched, bodyOffset); }
                current = clauses[i].BodyStart;
                Current().Loops.push_back(Loop{{}, {}, true, switchLabel, Current().HandlerDepth});
                while (current < clauses[i].BodyEnd && !AtEnd()) { ParseStatement(); }
                // break 必须统一跳到 switch 末尾，而不是下一段 body：
                // 先收集，等所有 body 生成完再一次性回填。
                const Loop frame = std::move(Current().Loops.back());
                Current().Loops.pop_back();
                for (Int32 jump : frame.Breaks) { allBreaks.push_back(jump); }
                // fallthrough：不发射跳转，直接落入下一段 body。
            }
            if (defaultIndex >= clauses.size()) { Patch(unmatched); }
            for (Int32 jump : allBreaks) { Patch(jump); }
            current = blockEnd;
            if (Match("}")) { Advance(); }
        }

        /// <summary>解析 while。</summary>
        /// <summary>判断当前 for 是否为 for...of 头部。</summary>
        /// <returns>是时 true。</returns>
        [[nodiscard]] bool IsForOfHeader() const noexcept
        {
            if (Peek(1).Kind != TokenKind::Symbol || Peek(1).Text != "(") { return false; }
            if (Peek(2).Kind != TokenKind::Identifier) { return false; }
            const std::string& declaration = Peek(2).Text;
            if (declaration != "let" && declaration != "const" && declaration != "var")
            {
                return false;
            }
            return Peek(3).Kind == TokenKind::Identifier &&
                   Peek(4).Kind == TokenKind::Identifier && Peek(4).Text == "of";
        }

        /// <summary>判断当前 for 是否为 for...in 头部。</summary>
        /// <returns>是时 true。</returns>
        [[nodiscard]] bool IsForInHeader() const noexcept
        {
            if (Peek(1).Kind != TokenKind::Symbol || Peek(1).Text != "(") { return false; }
            if (Peek(2).Kind != TokenKind::Identifier) { return false; }
            const std::string& declaration = Peek(2).Text;
            if (declaration != "let" && declaration != "const" && declaration != "var")
            {
                return false;
            }
            return Peek(3).Kind == TokenKind::Identifier &&
                   Peek(4).Kind == TokenKind::Identifier && Peek(4).Text == "in";
        }

        /// <summary>解析 for...in（编译成「键数组 + 索引循环」）。</summary>
        void ParseForIn()
        {
            Advance();   // for
            Expect("(");
            Advance();   // let / const / var
            const std::string variable = ExpectIdentifier("loop variable");
            ExpectWord("in");
            Builder().BeginScope();
            const Int32 objectSlot = Builder().DeclareLocal("<iter>");
            ParseExpression();
            Expect(")");
            Emit(OpCode::ObjectKeys);
            EmitLocalWriteDiscard(objectSlot);
            const Int32 indexSlot = Builder().DeclareLocal("<index>");
            Emit(OpCode::Constant, Builder().AddConstant(ScriptValue::Number(0.0)));
            EmitLocalWriteDiscard(indexSlot);
            const Int32 valueSlot = Builder().DeclareLocal(variable);
            Current().Types[variable] = static_cast<UInt8>(StaticType::Any);
            const Int32 loopStart = Offset();
            Int32 exitJump = -1;
            if (indexSlot <= 0x7FFF && objectSlot <= 0x7FFF)
            {
                const Int32 packedSlots = static_cast<Int32>(
                    (static_cast<UInt32>(indexSlot) << 16) |
                    static_cast<UInt32>(objectSlot));
                exitJump = Emit(OpCode::JumpIfIndexBeyondLength, 0, packedSlots);
            }
            else
            {
                Emit(OpCode::GetLocal, indexSlot);
                Emit(OpCode::GetLocal, objectSlot);
                Emit(OpCode::GetField, Name("length"));
                Emit(OpCode::Less);
                exitJump = Jump(OpCode::JumpIfFalse);
            }
            PushLoop(false);
            Emit(OpCode::GetLocal, objectSlot);
            Emit(OpCode::GetLocal, indexSlot);
            Emit(OpCode::GetIndex);
            EmitLocalWriteDiscard(valueSlot);
            ParseStatement();
            const Int32 incrementStart = Offset();
            Emit(OpCode::GetLocal, indexSlot);
            Emit(OpCode::Constant, Builder().AddConstant(ScriptValue::Number(1.0)));
            Emit(OpCode::Add);
            EmitLocalWriteDiscard(indexSlot);
            Emit(OpCode::Jump, loopStart);
            Patch(exitJump);
            PatchLoopContinues(incrementStart);
            PatchLoopBreaks();
            Builder().EndScope();
        }

        /// <summary>解析 do...while（条件在循环体之后）。</summary>
        void ParseDoWhile()
        {
            Advance();   // do
            const Int32 loopStart = Offset();
            PushLoop(false);
            ParseStatement();
            if (!ExpectWord("while"))
            {
                Current().Loops.pop_back();
                return;
            }
            Expect("(");
            const Int32 conditionStart = Offset();
            ParseExpression();
            Expect(")");
            OptionalSemicolon();
            const Int32 exitJump = Jump(OpCode::JumpIfFalse);
            Emit(OpCode::Jump, loopStart);
            Patch(exitJump);
            PatchLoop(conditionStart);
        }

        /// <summary>解析 for...of（数组遍历，编译成索引循环）。</summary>
        void ParseForOf()
        {
            Advance();   // for
            Expect("(");
            Advance();   // let / const / var
            const std::string variable = ExpectIdentifier("loop variable");
            ExpectWord("of");
            Builder().BeginScope();
            const Int32 arraySlot = Builder().DeclareLocal("<iter>");
            ParseExpression();
            Expect(")");
            EmitLocalWriteDiscard(arraySlot);
            const Int32 indexSlot = Builder().DeclareLocal("<index>");
            Emit(OpCode::Constant, Builder().AddConstant(ScriptValue::Number(0.0)));
            EmitLocalWriteDiscard(indexSlot);
            const Int32 valueSlot = Builder().DeclareLocal(variable);
            const Int32 loopStart = Offset();
            Int32 exitJump = -1;
            // 打包进 Int32 的 B 必须保持非负，因此两个槽号都限制在 0x7FFF 以内。
            if (indexSlot <= 0x7FFF && arraySlot <= 0x7FFF)
            {
                // 五连边界检查合成一条专用指令；仍每轮读取 length，
                // 因此循环体内修改数组时下一轮判断会即时生效。
                const Int32 packedSlots = static_cast<Int32>(
                    (static_cast<UInt32>(indexSlot) << 16) |
                    static_cast<UInt32>(arraySlot));
                exitJump = Emit(OpCode::JumpIfIndexBeyondLength, 0, packedSlots);
            }
            else
            {
                // 槽号超过 16 位时回退到原序列，保证 B 操作数不溢出。
                // 栈顺序决定比较方向：这里必须是 index < length
                Emit(OpCode::GetLocal, indexSlot);
                Emit(OpCode::GetLocal, arraySlot);
                Emit(OpCode::GetField, Name("length"));
                Emit(OpCode::Less);
                exitJump = Jump(OpCode::JumpIfFalse);
            }
            PushLoop(false);
            Emit(OpCode::GetLocal, arraySlot);
            Emit(OpCode::GetLocal, indexSlot);
            Emit(OpCode::GetIndex);
            EmitLocalWriteDiscard(valueSlot);
            ParseStatement();
            const Int32 incrementStart = Offset();
            Emit(OpCode::GetLocal, indexSlot);
            Emit(OpCode::Constant, Builder().AddConstant(ScriptValue::Number(1.0)));
            Emit(OpCode::Add);
            EmitLocalWriteDiscard(indexSlot);
            Emit(OpCode::Jump, loopStart);
            Patch(exitJump);
            PatchLoopContinues(incrementStart);
            PatchLoopBreaks();
            Builder().EndScope();
        }

        void ParseWhile()
        {
            Advance();
            if (!Expect("(")) { return; }
            const Int32 loopStart = Offset();
            ParseExpression();
            Expect(")");
            const Int32 exitJump = Jump(OpCode::JumpIfFalse);
            PushLoop(false);
            ParseStatement();
            Emit(OpCode::Jump, loopStart);
            Patch(exitJump);
            PatchLoop(loopStart);
        }

        /// <summary>解析 C 风格 for。</summary>
        void ParseFor()
        {
            Advance();   // for
            if (!Expect("(")) { return; }
            Builder().BeginScope();
            if (Match(";")) { Advance(); }
            else if (MatchWord("let") || MatchWord("const") || MatchWord("var"))
            {
                ParseVariableDeclaration();
            }
            else
            {
                ParseExpression();
                Emit(OpCode::Pop);
                OptionalSemicolon();
            }
            const Int32 loopStart = Offset();
            Int32 exitJump = -1;
            if (!Match(";"))
            {
                ParseExpression();
                exitJump = Jump(OpCode::JumpIfFalse);
            }
            Expect(";");
            // 增量表达式在语法上位于 ')' 之前，但字节码必须排在循环体之后，
            // 这样 continue 才能跳到「先增量、再判断」的位置。
            const SizeType incrementStart = current;
            SizeType incrementEnd = current;
            Int32 depth = 0;
            while (incrementEnd < tokens.size() && tokens[incrementEnd].Kind != TokenKind::End)
            {
                const Token& token = tokens[incrementEnd];
                if (token.Kind == TokenKind::Symbol && token.Text == "(") { ++depth; }
                else if (token.Kind == TokenKind::Symbol && token.Text == ")")
                {
                    if (depth == 0) { break; }
                    --depth;
                }
                ++incrementEnd;
            }
            current = incrementEnd;
            if (Match(")")) { Advance(); }
            PushLoop(false);
            ParseStatement();
            const Int32 incrementOffset = Offset();
            const SizeType afterBody = current;
            current = incrementStart;
            if (current < incrementEnd)
            {
                ParseExpression();
                Emit(OpCode::Pop);
            }
            current = afterBody;
            Emit(OpCode::Jump, loopStart);
            if (exitJump >= 0) { Patch(exitJump); }
            PatchLoopContinues(incrementOffset);
            PatchLoopBreaks();
            Builder().EndScope();
        }

        /// <summary>回填循环的 break / continue。</summary>
        /// <param name="continueTarget">continue 目标偏移。</param>
        void PatchLoop(Int32 continueTarget)
        {
            const Loop loop = std::move(Current().Loops.back());
            Current().Loops.pop_back();
            for (Int32 jump : loop.Continues) { Patch(jump, continueTarget); }
            for (Int32 jump : loop.Breaks) { Patch(jump); }
        }

        /// <summary>回填 continue 跳转。</summary>
        /// <param name="target">目标偏移。</param>
        void PatchLoopContinues(Int32 target)
        {
            // switch 帧不接受 continue，回填时同样要跳过它。
            for (SizeType i = Current().Loops.size(); i > 0; --i)
            {
                if (Current().Loops[i - 1].IsSwitch) { continue; }
                for (Int32 jump : Current().Loops[i - 1].Continues) { Patch(jump, target); }
                return;
            }
        }

        /// <summary>回填 break 跳转并弹出循环上下文。</summary>
        void PatchLoopBreaks()
        {
            const Loop loop = std::move(Current().Loops.back());
            Current().Loops.pop_back();
            for (Int32 jump : loop.Breaks) { Patch(jump); }
        }

        // ---- 表达式 -------------------------------------------------------
        /// <summary>解析表达式（赋值层）。</summary>
        /// <returns>静态类型。</returns>
        UInt8 ParseExpression() { return ParseAssignment(); }

        /// <summary>解析赋值表达式。</summary>
        /// <returns>静态类型。</returns>
        UInt8 ParseAssignment()
        {
            const SizeType before = static_cast<SizeType>(Offset());
            UInt8 leftType = ParseTernary();
            const std::string op = Peek().Kind == TokenKind::Symbol ? Peek().Text : std::string();
            const bool simple = op == "=";
            const bool shortCircuit = op == "||=" || op == "&&=" || op == "?" "?=";
            const bool compound = op == "+=" || op == "-=" || op == "*=" ||
                                 op == "/=" || op == "%=" || op == "**=" ||
                                 op == "&=" || op == "|=" || op == "^=" ||
                                 op == "<<=" || op == ">>=" || op == ">>>=" ||
                                 shortCircuit;
            if (!simple && !compound)
            {
                if (typeScript && MatchWord("as"))
                {
                    Advance();
                    return ParseTypeName();
                }
                return leftType;
            }
            const Token operatorToken = Advance();
            auto& code = Builder().Chunk().Code;
            if (code.size() <= before)
            {
                Error("invalid assignment target");
                return static_cast<UInt8>(StaticType::Any);
            }
            const Instruction last = code.back();
            const OpCode readOp = last.Op;
            const Int32 operand = last.A;
            OpCode writeOp = OpCode::Halt;
            switch (readOp)
            {
            case OpCode::GetGlobal: writeOp = OpCode::SetGlobal; break;
            case OpCode::GetCapture: writeOp = OpCode::SetCapture; break;
            case OpCode::GetLocalCapture: writeOp = OpCode::SetLocalCapture; break;
            case OpCode::GetLocal:  writeOp = OpCode::SetLocal; break;
            case OpCode::GetField:  writeOp = OpCode::SetField; break;
            case OpCode::GetIndex:  writeOp = OpCode::SetIndex; break;
            default: break;
            }
            if (writeOp == OpCode::Halt)
            {
                Error("invalid assignment target");
                return static_cast<UInt8>(StaticType::Any);
            }
            CheckConstantTarget(readOp, operand, operatorToken.Line, operatorToken.Column);
            if (simple)
            {
                // 删除左值的读取指令，保留 target/index 部分，再在右值后写入
                code.pop_back();
                const UInt8 rightType = ParseAssignment();
                Emit(writeOp, operand);
                CheckAssignable(LValueType(readOp, operand), rightType,
                                operatorToken.Line, operatorToken.Column);
                return rightType;
            }
            // 复合赋值对字段/下标左值要保留 target/index 供写回使用：
            // GetField/GetIndex 会消费它们，直接复用会让 SetField/SetIndex 栈下溢。
            // 例如 o.x += 4 生成 GetFieldKeep; <rhs>; Add; SetField。
            if (readOp == OpCode::GetField) { code.back().Op = OpCode::GetFieldKeep; }
            else if (readOp == OpCode::GetIndex) { code.back().Op = OpCode::GetIndexKeep; }
            if (shortCircuit)
            {
                // a ||= b 等价于「读值；真值保留，否则求右值；写回」。
                // 短路路径仍然执行写回（值未变），换取字段/下标左值的统一栈形。
                OpCode keepOp = OpCode::JumpIfTrueKeep;
                if (op == "&&=") { keepOp = OpCode::JumpIfFalseKeep; }
                else if (op == "?" "?=") { keepOp = OpCode::JumpIfNotNullishKeep; }
                const Int32 keep = Jump(keepOp);
                Emit(OpCode::Pop);
                ParseAssignment();
                Patch(keep);
            }
            else
            {
                ParseAssignment();
                OpCode arithmetic = OpCode::Add;
                if (op == "-=") { arithmetic = OpCode::Sub; }
                else if (op == "*=") { arithmetic = OpCode::Mul; }
                else if (op == "/=") { arithmetic = OpCode::Div; }
                else if (op == "%=") { arithmetic = OpCode::Mod; }
                else if (op == "**=") { arithmetic = OpCode::Pow; }
                else if (op == "&=") { arithmetic = OpCode::BitAnd; }
                else if (op == "|=") { arithmetic = OpCode::BitOr; }
                else if (op == "^=") { arithmetic = OpCode::BitXor; }
                else if (op == "<<=") { arithmetic = OpCode::ShiftLeft; }
                else if (op == ">>=") { arithmetic = OpCode::ShiftRight; }
                else if (op == ">>>=") { arithmetic = OpCode::ShiftRightUnsigned; }
                Emit(arithmetic);
            }
            Emit(writeOp, operand);
            (void)leftType;
            return static_cast<UInt8>(StaticType::Any);
        }

        /// <summary>查询左值声明的静态类型。</summary>
        /// <param name="readOp">读取指令。</param>
        /// <param name="operand">操作数。</param>
        /// <returns>静态类型。</returns>
        [[nodiscard]] UInt8 LValueType(OpCode readOp, Int32 operand) const
        {
            if (readOp == OpCode::GetGlobal)
            {
                // GetGlobal 的 A 操作数是名字表 ID，不是常量池下标。
                // 旧实现把它当作 Constants 的索引，导致 TS 全局赋值的
                // 类型检查随常量池布局漂移，甚至静默退化成 Any。
                const std::string_view name = module.Names.View(static_cast<UInt32>(operand));
                const auto found = contexts.back().Types.find(std::string(name));
                return found == contexts.back().Types.end()
                           ? static_cast<UInt8>(StaticType::Any)
                           : found->second;
            }
            return static_cast<UInt8>(StaticType::Any);
        }

        /// <summary>解析条件表达式。</summary>
        /// <returns>静态类型。</returns>
        UInt8 ParseTernary()
        {
            UInt8 type = ParseLogicalOr();
            if (Match("?"))
            {
                Advance();
                const Int32 elseJump = Jump(OpCode::JumpIfFalse);
                const UInt8 thenType = ParseAssignment();
                if (Match(":")) { Advance(); }
                else { Error("expected ':' in conditional expression"); }
                const Int32 endJump = Jump(OpCode::Jump);
                Patch(elseJump);
                const UInt8 otherType = ParseAssignment();
                Patch(endJump);
                return thenType == otherType ? thenType : static_cast<UInt8>(StaticType::Any);
            }
            return type;
        }

        /// <summary>解析逻辑或（短路，返回操作数本身）。</summary>
        /// <returns>静态类型。</returns>
        UInt8 ParseLogicalOr()
        {
            UInt8 type = ParseNullish();
            while (Match("||"))
            {
                Advance();
                const Int32 shortCircuit = Jump(OpCode::JumpIfTrueKeep);
                Emit(OpCode::Pop);
                ParseNullish();
                Patch(shortCircuit);
                type = static_cast<UInt8>(StaticType::Any);
            }
            return type;
        }

        /// <summary>解析空值合并（??）：仅 null / undefined 取右侧。</summary>
        /// <returns>静态类型。</returns>
        UInt8 ParseNullish()
        {
            UInt8 type = ParseLogicalAnd();
            while (Match("??"))
            {
                Advance();
                const Int32 keep = Jump(OpCode::JumpIfNotNullishKeep);
                Emit(OpCode::Pop);
                ParseLogicalAnd();
                Patch(keep);
                type = static_cast<UInt8>(StaticType::Any);
            }
            return type;
        }

        /// <summary>解析逻辑与（短路，返回操作数本身）。</summary>
        /// <returns>静态类型。</returns>
        UInt8 ParseLogicalAnd()
        {
            UInt8 type = ParseBitwiseOr();
            while (Match("&&"))
            {
                Advance();
                const Int32 shortCircuit = Jump(OpCode::JumpIfFalseKeep);
                Emit(OpCode::Pop);
                ParseBitwiseOr();
                Patch(shortCircuit);
                type = static_cast<UInt8>(StaticType::Any);
            }
            return type;
        }

        /// <summary>解析按位或（|）。</summary>
        /// <returns>静态类型。</returns>
        UInt8 ParseBitwiseOr()
        {
            UInt8 type = ParseBitwiseXor();
            while (Match("|"))
            {
                Advance();
                ParseBitwiseXor();
                Emit(OpCode::BitOr);
                type = static_cast<UInt8>(StaticType::Number);
            }
            return type;
        }

        /// <summary>解析按位异或（^）。</summary>
        /// <returns>静态类型。</returns>
        UInt8 ParseBitwiseXor()
        {
            UInt8 type = ParseBitwiseAnd();
            while (Match("^"))
            {
                Advance();
                ParseBitwiseAnd();
                Emit(OpCode::BitXor);
                type = static_cast<UInt8>(StaticType::Number);
            }
            return type;
        }

        /// <summary>解析按位与（&amp;）。</summary>
        /// <returns>静态类型。</returns>
        UInt8 ParseBitwiseAnd()
        {
            UInt8 type = ParseEquality();
            while (Match("&"))
            {
                Advance();
                ParseEquality();
                Emit(OpCode::BitAnd);
                type = static_cast<UInt8>(StaticType::Number);
            }
            return type;
        }

        /// <summary>解析相等比较。</summary>
        /// <returns>静态类型。</returns>
        UInt8 ParseEquality()
        {
            UInt8 type = ParseRelational();
            for (;;)
            {
                OpCode op = OpCode::Halt;
                if (Match("==")) { op = OpCode::Equal; }
                else if (Match("!=")) { op = OpCode::NotEqual; }
                else if (Match("===")) { op = OpCode::StrictEqual; }
                else if (Match("!==")) { op = OpCode::StrictNotEqual; }
                else { break; }
                Advance();
                ParseRelational();
                Emit(op);
                type = static_cast<UInt8>(StaticType::Boolean);
            }
            return type;
        }

        /// <summary>解析关系比较。</summary>
        /// <returns>静态类型。</returns>
        UInt8 ParseRelational()
        {
            UInt8 type = ParseShift();
            for (;;)
            {
                OpCode op = OpCode::Halt;
                if (Match("<")) { op = OpCode::Less; }
                else if (Match("<=")) { op = OpCode::LessEqual; }
                else if (Match(">")) { op = OpCode::Greater; }
                else if (Match(">=")) { op = OpCode::GreaterEqual; }
                else if (MatchWord("in")) { op = OpCode::HasProperty; }
                else { break; }
                Advance();
                ParseShift();
                Emit(op);
                type = static_cast<UInt8>(StaticType::Boolean);
            }
            return type;
        }

        /// <summary>解析移位（&lt;&lt; / &gt;&gt; / &gt;&gt;&gt;）。</summary>
        /// <returns>静态类型。</returns>
        UInt8 ParseShift()
        {
            UInt8 type = ParseAdditive();
            for (;;)
            {
                OpCode op = OpCode::Halt;
                if (Match(">>>")) { op = OpCode::ShiftRightUnsigned; }
                else if (Match(">>")) { op = OpCode::ShiftRight; }
                else if (Match("<<")) { op = OpCode::ShiftLeft; }
                else { break; }
                Advance();
                ParseAdditive();
                Emit(op);
                type = static_cast<UInt8>(StaticType::Number);
            }
            return type;
        }

        /// <summary>解析加减。</summary>
        /// <returns>静态类型。</returns>
        UInt8 ParseAdditive()
        {
            UInt8 type = ParseMultiplicative();
            while (Match("+") || Match("-"))
            {
                const bool plus = Match("+");
                Advance();
                const UInt8 right = ParseMultiplicative();
                Emit(plus ? OpCode::Add : OpCode::Sub);
                type = (plus && (type == static_cast<UInt8>(StaticType::String) ||
                                 right == static_cast<UInt8>(StaticType::String)))
                           ? static_cast<UInt8>(StaticType::String)
                           : static_cast<UInt8>(StaticType::Number);
            }
            return type;
        }

        /// <summary>解析乘除取余。</summary>
        /// <returns>静态类型。</returns>
        UInt8 ParseMultiplicative()
        {
            UInt8 type = ParsePower();
            while (Match("*") || Match("/") || Match("%"))
            {
                const std::string op = Advance().Text;
                ParsePower();
                Emit(op == "*" ? OpCode::Mul : (op == "/" ? OpCode::Div : OpCode::Mod));
                type = static_cast<UInt8>(StaticType::Number);
            }
            return type;
        }

        /// <summary>解析右结合幂运算。</summary>
        UInt8 ParsePower()
        {
            UInt8 type = ParseUnary();
            if (Match("**"))
            {
                Advance();
                ParsePower();
                Emit(OpCode::Pow);
                type = static_cast<UInt8>(StaticType::Number);
            }
            return type;
        }

        /// <summary>解析一元表达式。</summary>
        /// <returns>静态类型。</returns>
        UInt8 ParseUnary()
        {
            if (Match("++") || Match("--"))
            {
                const bool increment = Match("++");
                const Token op = Advance();
                ParsePostfix();
                EmitIncrement(increment, op, false);
                return static_cast<UInt8>(StaticType::Number);
            }
            if (Match("!"))
            {
                Advance();
                ParseUnary();
                Emit(OpCode::Not);
                return static_cast<UInt8>(StaticType::Boolean);
            }
            if (Match("~"))
            {
                Advance();
                ParseUnary();
                Emit(OpCode::BitNot);
                return static_cast<UInt8>(StaticType::Number);
            }
            if (Match("-"))
            {
                Advance();
                ParseUnary();
                Emit(OpCode::Neg);
                return static_cast<UInt8>(StaticType::Number);
            }
            if (Match("+"))
            {
                Advance();
                return ParseUnary();
            }
            if (MatchWord("typeof"))
            {
                Advance();
                ParseUnary();
                Emit(OpCode::Typeof);
                return static_cast<UInt8>(StaticType::String);
            }
            if (MatchWord("delete"))
            {
                Advance();
                ParseUnary();
                auto& code = Builder().Chunk().Code;
                if (!code.empty())
                {
                    const Instruction last = code.back();
                    if (last.Op == OpCode::GetField)
                    {
                        code.pop_back();
                        Emit(OpCode::DeleteField, last.A);
                        return static_cast<UInt8>(StaticType::Boolean);
                    }
                    if (last.Op == OpCode::GetIndex)
                    {
                        code.pop_back();
                        Emit(OpCode::DeleteIndex);
                        return static_cast<UInt8>(StaticType::Boolean);
                    }
                }
                Error("delete requires property access");
                return static_cast<UInt8>(StaticType::Undefined);
            }
            return ParsePostfix();
        }

        /// <summary>为前缀 / 后缀自增自减生成代码。</summary>
        /// <param name="increment">true 为 ++，false 为 --。</param>
        /// <param name="operatorToken">运算符 token（诊断用）。</param>
        void EmitIncrement(bool increment, const Token& operatorToken, bool postfix)
        {
            auto& code = Builder().Chunk().Code;
            if (code.empty())
            {
                Error("invalid increment target");
                return;
            }
            const Instruction last = code.back();
            if (last.Op == OpCode::GetField || last.Op == OpCode::GetIndex)
            {
                // 字段 / 下标自增：读取指令会把 target（和 index）消费掉，
                // 删掉它让 target 留在栈上，再用专用指令一次完成读-改-写，
                // 因此 target / index 只求值一次，也少两次栈往返。
                const Int32 flags = static_cast<Int32>((increment ? 0u : 1u) |
                                                       (postfix ? 2u : 0u));
                code.pop_back();
                if (last.Op == OpCode::GetField) { Emit(OpCode::IncField, last.A, flags); }
                else { Emit(OpCode::IncIndex, 0, flags); }
                (void)operatorToken;
                return;
            }
            OpCode writeOp = OpCode::Halt;
            switch (last.Op)
            {
            case OpCode::GetGlobal: writeOp = postfix ? OpCode::SetGlobalDiscard : OpCode::SetGlobal; break;
            case OpCode::GetCapture: writeOp = postfix ? OpCode::SetCaptureDiscard : OpCode::SetCapture; break;
            case OpCode::GetLocalCapture: writeOp = postfix ? OpCode::SetLocalCaptureDiscard : OpCode::SetLocalCapture; break;
            case OpCode::GetLocal:  writeOp = postfix ? OpCode::SetLocalDiscard : OpCode::SetLocal; break;
            default: break;
            }
            if (writeOp == OpCode::Halt)
            {
                Error("increment only supports variables");
                (void)operatorToken;
                return;
            }
            CheckConstantTarget(last.Op, last.A, operatorToken.Line, operatorToken.Column);
            // 前缀表达式返回新值；后缀表达式先复制旧值，再把新值写回。
            if (postfix) { Emit(OpCode::Dup); }
            Emit(OpCode::Constant, Builder().AddConstant(ScriptValue::Number(1.0)));
            Emit(increment ? OpCode::Add : OpCode::Sub);
            Emit(writeOp, last.A);
        }

        /// <summary>解析后缀（调用 / 下标 / 成员）。</summary>
        /// <returns>静态类型。</returns>
        UInt8 ParsePostfix()
        {
            UInt8 type = ParsePrimary();
            for (;;)
            {
                if (Match("++") || Match("--"))
                {
                    const bool increment = Match("++");
                    const Token op = Advance();
                    EmitIncrement(increment, op, true);
                    type = static_cast<UInt8>(StaticType::Number);
                    continue;
                }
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
                    type = static_cast<UInt8>(StaticType::Any);
                    continue;
                }
                if (Match("["))
                {
                    Advance();
                    ParseExpression();
                    Expect("]");
                    Emit(OpCode::GetIndex);
                    type = static_cast<UInt8>(StaticType::Any);
                    continue;
                }
                if (Match("?."))
                {
                    Advance();
                    // 可选链：receiver 为 null / undefined 时整段求值为 undefined。
                    if (Match("("))
                    {
                        Advance();
                        const Int32 keep = Jump(OpCode::JumpIfNotNullishKeep);
                        Emit(OpCode::Pop);
                        Emit(OpCode::Undefined);
                        const Int32 done = Jump(OpCode::Jump);
                        Patch(keep);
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
                        Patch(done);
                    }
                    else if (Match("["))
                    {
                        Advance();
                        const Int32 keep = Jump(OpCode::JumpIfNotNullishKeep);
                        Emit(OpCode::Pop);
                        Emit(OpCode::Undefined);
                        const Int32 done = Jump(OpCode::Jump);
                        Patch(keep);
                        ParseExpression();
                        Expect("]");
                        Emit(OpCode::GetIndex);
                        Patch(done);
                    }
                    else
                    {
                        const std::string field = ExpectIdentifier("property name");
                        const Int32 keep = Jump(OpCode::JumpIfNotNullishKeep);
                        Emit(OpCode::Pop);
                        Emit(OpCode::Undefined);
                        const Int32 done = Jump(OpCode::Jump);
                        Patch(keep);
                        Emit(OpCode::GetField, Name(field));
                        // o?.m(args) 的调用必须一起短路；否则会退化成
                        // (o?.m)(args)，在 o 为 null 时抛出 "not callable"。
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
                        }
                        Patch(done);
                    }
                    type = static_cast<UInt8>(StaticType::Any);
                    continue;
                }
                if (Match("."))
                {
                    Advance();
                    const std::string field = ExpectIdentifier("property name");
                    Emit(OpCode::GetField, Name(field));
                    type = static_cast<UInt8>(StaticType::Any);
                    continue;
                }
                break;
            }
            return type;
        }

        /// <summary>判断当前位置是否箭头函数头部。</summary>
        /// <returns>是时 true。</returns>
        [[nodiscard]] bool IsArrowFunctionAhead() const
        {
            if (Peek().Kind == TokenKind::Identifier &&
                Peek(1).Kind == TokenKind::Symbol && Peek(1).Text == "=>")
            {
                return true;
            }
            if (!(Peek().Kind == TokenKind::Symbol && Peek().Text == "(")) { return false; }
            SizeType i = current;
            Int32 depth = 0;
            while (i < tokens.size() && tokens[i].Kind != TokenKind::End)
            {
                const Token& token = tokens[i];
                if (token.Kind == TokenKind::Symbol)
                {
                    if (token.Text == "(") { ++depth; }
                    else if (token.Text == ")")
                    {
                        --depth;
                        if (depth == 0) { ++i; break; }
                    }
                }
                ++i;
            }
            // TypeScript 返回类型注解 (a: number): number => ...
            if (i < tokens.size() && tokens[i].Kind == TokenKind::Symbol && tokens[i].Text == ":")
            {
                ++i;
                while (i < tokens.size() && tokens[i].Kind != TokenKind::End &&
                       !(tokens[i].Kind == TokenKind::Symbol && tokens[i].Text == "=>"))
                {
                    ++i;
                }
            }
            return i < tokens.size() && tokens[i].Kind == TokenKind::Symbol &&
                   tokens[i].Text == "=>";
        }

        /// <summary>编译箭头函数（当前 token 位于参数或 '('）。</summary>
        /// <returns>静态类型。</returns>
        UInt8 CompileArrowFunction()
        {
            std::vector<std::string> parameters;
            if (Match("("))
            {
                Advance();
                if (!Match(")"))
                {
                    for (;;)
                    {
                        parameters.push_back(ExpectIdentifier("parameter name"));
                        ParseTypeAnnotation();
                        if (!Match(",")) { break; }
                        Advance();
                    }
                }
                Expect(")");
            }
            else
            {
                parameters.push_back(ExpectIdentifier("parameter name"));
            }
            if (typeScript && Match(":"))
            {
                Advance();
                (void)ParseTypeName();
            }
            if (!Expect("=>")) { return static_cast<UInt8>(StaticType::Function); }

            const UInt32 index = ReserveChunk("<arrow>");
            ScriptChunk chunk;
            chunk.Name = MakeScriptString("<arrow>");
            chunk.ParameterCount = static_cast<UInt32>(parameters.size());
            ChunkBuilder builder(chunk, &module.Names);
            // 箭头函数的自由变量同样通过闭包环境捕获：压入新 context 后，
            // EmitVariableRead 会沿外层上下文建立捕获链。
            contexts.push_back(Context{&chunk, &builder, {}, {}, {}, {}, 0, 0});
            builder.BeginScope();
            for (const std::string& parameter : parameters)
            {
                builder.DeclareLocal(parameter);
            }
            if (Match("{"))
            {
                ParseBlock();
                const auto& code = Builder().Chunk().Code;
                if (code.empty() || code.back().Op != OpCode::Return)
                {
                    Emit(OpCode::Undefined);
                    Emit(OpCode::Return);
                }
            }
            else
            {
                ParseExpression();
                Emit(OpCode::Return);
            }
            builder.EndScope();
            contexts.pop_back();
            module.Chunks[index] = std::move(chunk);
            Emit(OpCode::MakeFunction, static_cast<Int32>(index));
            return static_cast<UInt8>(StaticType::Function);
        }

        /// <summary>解析基本表达式。</summary>
        /// <returns>静态类型。</returns>
        UInt8 ParsePrimary()
        {
            const Token token = Peek();
            if (token.Kind == TokenKind::Number)
            {
                Advance();
                Emit(OpCode::Constant, Builder().AddConstant(
                    ScriptValue::Number(token.Number)));
                return static_cast<UInt8>(StaticType::Number);
            }
            if (token.Kind == TokenKind::Text)
            {
                Advance();
                Emit(OpCode::Constant, Builder().AddConstant(
                    ScriptValue::Text(String(token.Text.c_str(), token.Text.size()))));
                return static_cast<UInt8>(StaticType::String);
            }
            if (Match("("))
            {
                if (IsArrowFunctionAhead()) { return CompileArrowFunction(); }
                Advance();
                const UInt8 type = ParseExpression();
                Expect(")");
                return type;
            }
            if (Match("["))
            {
                Advance();
                UInt32 count = 0;
                if (!Match("]"))
                {
                    for (;;)
                    {
                        ParseExpression();
                        ++count;
                        if (!Match(",")) { break; }
                        Advance();
                        if (Match("]")) { break; }
                    }
                }
                Expect("]");
                Emit(OpCode::MakeArray, static_cast<Int32>(count));
                return static_cast<UInt8>(StaticType::Array);
            }
            if (Match("{"))
            {
                Advance();
                UInt32 count = 0;
                // 键在编译期已知：驻留成名字 ID 记进 chunk 的键表，
                // 运行时不构造字符串、不做名字比较（MakeObjectNamed）。
                std::vector<UInt32> keys;
                while (!AtEnd() && !Match("}"))
                {
                    std::string key;
                    if (Peek().Kind == TokenKind::Text || Peek().Kind == TokenKind::Identifier)
                    {
                        key = Advance().Text;
                    }
                    else
                    {
                        Error("expected object key");
                        break;
                    }
                    keys.push_back(Builder().InternName(key));
                    if (Match(":"))
                    {
                        Advance();
                        ParseExpression();
                    }
                    else
                    {
                                // ES 对象简写：{ value } 等价于 { value: value }。
                        // 统一走变量解析链：除当前局部外，还要覆盖局部捕获、自由变量捕获和全局。
                        EmitVariableRead(key);
                    }
                    ++count;
                    if (!Match(",")) { break; }
                    Advance();
                }
                Expect("}");
                const Int32 keysAt = Builder().AppendObjectKeys(keys);
                Emit(OpCode::MakeObjectNamed, static_cast<Int32>(count), keysAt);
                return static_cast<UInt8>(StaticType::Object);
            }
            if (MatchWord("true")) { Advance(); Emit(OpCode::True); return 3; }
            if (MatchWord("false")) { Advance(); Emit(OpCode::False); return 3; }
            if (MatchWord("null")) { Advance(); Emit(OpCode::Null); return 4; }
            if (MatchWord("undefined")) { Advance(); Emit(OpCode::Undefined); return 5; }
            if (MatchWord("function"))
            {
                const UInt32 index = CompileFunctionBody(std::string());
                (void)index;   // CompileFunctionBody 已在外层发射 MakeFunction
                return static_cast<UInt8>(StaticType::Function);
            }
            if (token.Kind == TokenKind::Identifier &&
                Peek(1).Kind == TokenKind::Symbol && Peek(1).Text == "=>")
            {
                return CompileArrowFunction();
            }
            if (token.Kind == TokenKind::Identifier)
            {
                const std::string identifier = Advance().Text;
                EmitVariableRead(identifier);
                const auto found = Current().Types.find(identifier);
                return found == Current().Types.end()
                           ? static_cast<UInt8>(StaticType::Any)
                           : found->second;
            }
            Error("unexpected token '" + token.Text + "'");
            Emit(OpCode::Undefined);
            return static_cast<UInt8>(StaticType::Any);
        }

        // ---- 函数 ---------------------------------------------------------
        /// <summary>编译函数体（当前 token 位于 "function"）。</summary>
        /// <param name="declarationName">声明名；空表示函数表达式。</param>
        /// <returns>函数 chunk 下标。</returns>
        UInt32 CompileFunctionBody(const std::string& declarationName)
        {
            ExpectWord("function");
            std::string name = declarationName;
            if (!name.empty())
            {
                // 声明式函数：名字 token 已在 Peek(1) 中看到，这里消费掉
                if (Peek().Kind == TokenKind::Identifier) { Advance(); }
            }
            else if (Peek().Kind == TokenKind::Identifier)
            {
                name = Advance().Text;   // 具名函数表达式
            }
            const UInt32 index = ReserveChunk(name.empty() ? "<anonymous>" : name);
            if (!declarationName.empty() && contexts.size() > 1 &&
                Builder().ResolveLocal(declarationName) < 0)
            {
                Builder().DeclareLocal(declarationName);
                Current().Types[declarationName] = static_cast<UInt8>(StaticType::Function);
            }
            Expect("(");
            std::vector<std::string> parameters;
            std::vector<UInt8> parameterTypes;
            if (!Match(")"))
            {
                for (;;)
                {
                    parameters.push_back(ExpectIdentifier("parameter name"));
                    parameterTypes.push_back(ParseTypeAnnotation());
                    if (!Match(",")) { break; }
                    Advance();
                }
            }
            Expect(")");
            const UInt8 returnType = ParseTypeAnnotation();

            ScriptChunk chunk;
            chunk.Name = MakeScriptString(name.empty() ? "<anonymous>" : name);
            chunk.ParameterCount = static_cast<UInt32>(parameters.size());
            ChunkBuilder builder(chunk, &module.Names);
            contexts.push_back(Context{&chunk, &builder, {}, {}, {}, {}, returnType, 0});
            builder.BeginScope();
            for (SizeType i = 0; i < parameters.size(); ++i)
            {
                builder.DeclareLocal(parameters[i]);
                contexts.back().Types[parameters[i]] = parameterTypes[i];
            }
            if (!Expect("{"))
            {
                contexts.pop_back();
                module.Chunks[index] = std::move(chunk);
                return index;
            }
            while (!AtEnd() && !Match("}"))
            {
                ParseStatement();
            }
            if (Match("}")) { Advance(); }
            builder.EndScope();
            // 显式 return 已经终止控制流时，不再追加不可达的
            // Undefined + Return。保留空函数/可能落到底部的函数的隐式返回。
            const auto& generated = builder.Chunk().Code;
            if (generated.empty() || generated.back().Op != OpCode::Return)
            {
                Emit(OpCode::Undefined);
                Emit(OpCode::Return);
            }
            contexts.pop_back();
            module.Chunks[index] = std::move(chunk);

            // 回到外层：创建函数值；顶层声明写入全局，嵌套声明写入当前局部槽。
            Emit(OpCode::MakeFunction, static_cast<Int32>(index));
            if (!declarationName.empty())
            {
                // 声明语句丢弃结果：用融合写入指令，少一次 opcode + 一次 Pop。
                const Int32 local = Builder().ResolveLocal(declarationName);
                if (local >= 0)
                {
                    Emit(OpCode::SetLocalDiscard, local);
                }
                else if (contexts.size() == 1)
                {
                    Emit(OpCode::SetGlobalDiscard, Name(declarationName));
                }
                else
                {
                    const Int32 capture = ResolveCurrentCapture(declarationName);
                    if (capture >= 0) { Emit(OpCode::SetCaptureDiscard, capture); }
                    else { Emit(OpCode::SetGlobalDiscard, Name(declarationName)); }
                }
            }
            return index;
        }

        /// <summary>消费期望的关键字。</summary>
        /// <param name="text">关键字文本。</param>
        /// <returns>是否匹配。</returns>
        bool ExpectWord(const std::string& text)
        {
            if (MatchWord(text)) { Advance(); return true; }
            Error("expected '" + text + "'");
            return false;
        }

        // ---- TypeScript 类型 ----------------------------------------------
        /// <summary>解析可选的类型注解（含冒号）。</summary>
        /// <returns>静态类型，无注解返回 Any。</returns>
        UInt8 ParseTypeAnnotation()
        {
            if (!typeScript || !Match(":")) { return 0; }
            Advance();
            return ParseTypeName();
        }

        /// <summary>解析类型名（不含冒号）。</summary>
        /// <returns>静态类型。</returns>
        UInt8 ParseTypeName()
        {
            if (Match("("))
            {
                Advance();
                Int32 depth = 1;
                while (!AtEnd() && depth > 0)
                {
                    if (Match("(")) { ++depth; }
                    else if (Match(")")) { --depth; }
                    Advance();
                }
                if (Match("=>"))
                {
                    Advance();
                    (void)ParseTypeName();
                }
                return static_cast<UInt8>(StaticType::Function);
            }
            if (Peek().Kind != TokenKind::Identifier) { return 0; }
            const std::string name = Advance().Text;
            UInt8 type = 0;
            if (name == "number") { type = 1; }
            else if (name == "string") { type = 2; }
            else if (name == "boolean" || name == "bool") { type = 3; }
            else if (name == "void") { type = 9; }
            else if (name == "any" || name == "unknown") { type = 0; }
            if (Match("<"))
            {
                Int32 depth = 0;
                do
                {
                    if (Match("<")) { ++depth; }
                    if (Match(">")) { --depth; }
                    Advance();
                } while (depth > 0 && !AtEnd());
                type = 6;
            }
            if (Match("["))
            {
                Advance();
                if (Match("]")) { Advance(); }
                type = 6;
            }
            if (Match("|"))
            {
                while (!AtEnd() && !Match("=") && !Match(";") && !Match(",") &&
                       !Match(")") && !Match("{") && !Match("]"))
                {
                    Advance();
                }
                return 0;
            }
            return type;
        }

        /// <summary>静态类型名（诊断用）。</summary>
        /// <param name="type">类型标签。</param>
        /// <returns>名字。</returns>
        [[nodiscard]] static std::string TypeName(UInt8 type)
        {
            static const char* names[] = {"any", "number", "string", "boolean", "null",
                                         "undefined", "array", "object", "function", "void"};
            return names[type < 10 ? type : 0];
        }

        /// <summary>检查赋值兼容性。</summary>
        /// <param name="declared">声明类型。</param>
        /// <param name="inferred">推断类型。</param>
        /// <param name="errorLine">行号。</param>
        /// <param name="errorColumn">列号。</param>
        void CheckAssignable(UInt8 declared, UInt8 inferred, Int32 errorLine, Int32 errorColumn)
        {
            if (!typeChecking || declared == 0 || inferred == 0 ||
                declared == static_cast<UInt8>(StaticType::Void))
            {
                return;
            }
            if (declared != inferred)
            {
                ScriptDiagnostic diagnostic;
                diagnostic.Line = errorLine;
                diagnostic.Column = errorColumn;
                diagnostic.Message = MakeScriptString(
                    "Type '" + TypeName(inferred) + "' is not assignable to type '" +
                    TypeName(declared) + "'");
                if (module.Diagnostics.size() < 64)
                {
                    module.Diagnostics.push_back(std::move(diagnostic));
                }
            }
        }

        /// <summary>检查 return 语句的返回类型。</summary>
        /// <param name="inferred">推断类型。</param>
        /// <param name="errorLine">行号。</param>
        /// <param name="errorColumn">列号。</param>
        void CheckReturn(UInt8 inferred, Int32 errorLine, Int32 errorColumn)
        {
            CheckAssignable(contexts.back().ReturnType, inferred, errorLine, errorColumn);
        }
    };
}  // namespace ASL::Scripting
