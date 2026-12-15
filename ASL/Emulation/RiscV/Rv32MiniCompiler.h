#pragma once

// ============================================================================
//  ASL/Emulation/RiscV/Rv32MiniCompiler.h
//  语句级迷你语言 -> RV32IM 机器码（变量、分支、循环、输出、退出）
//
//  定位
//  --------------------------------------------------------------------------
//  第 151 轮的 `Rv32ExprCompiler` 只把**一个表达式**变成机器码；调用方仍要
//  自己拼控制流、管理变量寄存器、决定程序如何结束。本文件补上"语句"这一层：
//  输入一段带变量声明、`if/else`、`while`、`print`、`exit` 的程序文本，直接
//  产出可直接投喂 `Rv32Cpu` 的完整指令序列。表达式部分**原样复用**
//  `CompileExpression`，本文件只负责语句解析、控制流回填与寄存器搬运。
//
//  语法（BNF，`;` 与花括号不可省略）
//  --------------------------------------------------------------------------
//    program    := statement*
//    statement  := 'let' name '=' expr ';'
//                | name '=' expr ';'
//                | 'if' '(' expr ')' block ('else' block)?
//                | 'while' '(' expr ')' block
//                | 'exit' '(' expr ')' ';'
//                | 'print' '(' expr ')' ';'
//                | block
//    block      := '{' statement* '}'
//    expr       := 与 `Rv32ExprCompiler` 完全相同的整数表达式
//    name       := [A-Za-z_][A-Za-z0-9_]*，最长 31 字节，不能是关键字
//    关键字     := 'let' 'if' 'else' 'while' 'exit' 'print'
//    空白/注释  := 空格、制表符、回车、换行；`//` 到行尾为注释
//                  （注释只识别在**语句之间**；表达式内部按非法字符处理）
//
//  语义
//  --------------------------------------------------------------------------
//    * 所有值是 32 位二补码，算术/移位/除余语义与 `Rv32ExprCompiler` 一致；
//    * 条件为**非零即真**；
//    * 变量是**程序级平铺**的：`let` 之后的语句才能引用它，块不引入新作用域；
//    * `let` 的初始化式**不能**引用正在声明的变量（声明在初始化之后生效）；
//    * 重复声明同一名字报 `RedeclaredVariable`；最多 8 个变量；
//    * 变量的寄存器初值为 0；若 `let` 所在路径在运行期没有执行，寄存器保持
//      原值（不是"未定义"）；
//    * `print(expr)` 把 32 位值**追加**到输出区，`exit(expr)` 结束程序；
//    * 程序末尾若没有 `exit`，自动补 `exit(0)`（掉出末尾即退出码 0）。
//
//  寄存器约定
//  --------------------------------------------------------------------------
//    * x18..x25（s2..s9）：第 i 个声明的变量；
//    * x5..x9（t0..t4）：表达式编译的临时池（由 `CompileExpression` 管理）；
//    * x10（a0）：表达式结果 / `exit` 的退出码 / `print` 的值；
//    * x17（a7）：系统调用号，`exit` 使用 2；
//    * x26（s10）：输出游标，序言里用 `lui x26, 0x20` 置为 `OutputBase`；
//      `print` 依次执行 `sw a0, 0(x26)` 与 `addi x26, x26, 4`。
//
//  输出区
//  --------------------------------------------------------------------------
//  `OutputBase = 0x00020000`（128 KiB），按 32 位字连续追加。调用方在执行后
//  从该地址读出 `(x26 - OutputBase) / 4` 个字即可。程序自身不应写入该区域；
//  本文件不做运行期越界检查（那需要额外的比较与分支，违背"每条指令都有用"）。
//
//  控制流回填
//  --------------------------------------------------------------------------
//  单遍生成，标签用"先发占位、后改写"实现：
//    * `if`：`beq a0, x0, else`；then 体；可选 `jal x0, end`；else 体；
//    * `while`：循环头先重算条件，`beq a0, x0, end`；循环体；`jal x0, 循环头`。
//  B 型偏移范围 [-4096, 4094]（±4 KiB），JAL 为 [-1 MiB, 1 MiB - 2]；超出时
//  以 `JumpTooFar` 报错并指向该语句首字节，而不是静默截断。
//
//  错误位置
//  --------------------------------------------------------------------------
//  `errorLine` 为 1 基行号，`errorColumn` 为**该行内**的 1 基字节列号。
//  表达式内部的错误由 `CompileExpression` 以"相对表达式的列号"上报，本文件
//  换算成绝对位置（相对列号 0 的 `EmptyExpression`/`OutputTooSmall` 归到表达
//  式起点）。不是位置性错误的（`InvalidArgument` 等）行号列号均为 0。
//
//  性能与内存
//  --------------------------------------------------------------------------
//  * 不堆分配、不抛异常；变量名复制到定长 `char[8][32]`；
//  * 解析与编码同一次递归下降，无中间 AST、无 token 数组；
//  * 每个表达式直接生成到调用方缓冲区的当前偏移，不做临时缓冲拷贝。
// ============================================================================

#include "../../Core/Types.h"
#include "Rv32Encoder.h"
#include "Rv32ExprCompiler.h"

namespace ASL::Emulation::RiscV
{
    /// <summary>迷你语言编译错误码（数值稳定，供向量表与名称函数使用）。</summary>
    enum class Rv32MiniError : UInt8
    {
        /// <summary>编译成功。</summary>
        None = 0,
        /// <summary>输入文本为空指针。</summary>
        InvalidArgument,
        /// <summary>出现了不属于本语言的字符（如 <c>@</c>、<c>.</c>）。</summary>
        BadCharacter,
        /// <summary>在语句或 token 位置遇到了不合法的内容（含游离的 <c>}</c> 与 <c>else</c>）。</summary>
        UnexpectedToken,
        /// <summary>应在声明或赋值处出现标识符，但没有（或使用了关键字）。</summary>
        ExpectedIdentifier,
        /// <summary>缺少赋值号 <c>=</c>。</summary>
        ExpectedAssign,
        /// <summary>缺少语句结束的 <c>;</c>。</summary>
        ExpectedSemicolon,
        /// <summary>缺少左圆括号 <c>(</c>。</summary>
        ExpectedOpenParen,
        /// <summary>缺少右圆括号 <c>)</c>。</summary>
        ExpectedCloseParen,
        /// <summary>if/while/else 后缺少花括号块。</summary>
        ExpectedBlock,
        /// <summary>花括号块到文本末尾仍未闭合。</summary>
        ExpectedCloseBrace,
        /// <summary>引用了尚未声明的变量。</summary>
        UnknownVariable,
        /// <summary>同一变量名重复声明。</summary>
        RedeclaredVariable,
        /// <summary>变量个数超过 8 个（对应寄存器 x18..x25）。</summary>
        TooManyVariables,
        /// <summary>标识符超过 31 字节。</summary>
        NameTooLong,
        /// <summary>花括号嵌套超过 64 层。</summary>
        TooDeep,
        /// <summary>分支或跳转偏移超出 RV32 立即数范围。</summary>
        JumpTooFar,
        /// <summary>表达式嵌套过深或临时寄存器池耗尽（由表达式编译器上报）。</summary>
        TooComplex,
        /// <summary>调用方输出缓冲区容不下生成的机器码。</summary>
        OutputTooSmall
    };

    namespace MiniDetail
    {
        /// <summary>变量个数上限（x18..x25）。</summary>
        inline constexpr UInt32 MaxVariables = 8;
        /// <summary>标识符字节数上限。</summary>
        inline constexpr UInt32 MaxNameLength = 31;
        /// <summary>花括号嵌套层数上限。</summary>
        inline constexpr UInt32 MaxBlockDepth = 64;
        /// <summary>输出区起始地址（128 KiB，4 KiB 对齐）。</summary>
        inline constexpr UInt32 OutputBase = 0x00020000u;
        /// <summary>表达式结果 / 退出码寄存器（a0）。</summary>
        inline constexpr UInt32 ResultRegister = 10;
        /// <summary>系统调用号寄存器（a7）。</summary>
        inline constexpr UInt32 SyscallNumberRegister = 17;
        /// <summary>exit 的系统调用号。</summary>
        inline constexpr UInt32 ExitSyscall = 2;
        /// <summary>输出游标寄存器（s10）。</summary>
        inline constexpr UInt32 OutputCursorRegister = 26;
        /// <summary>第一个变量寄存器（s2）。</summary>
        inline constexpr UInt32 FirstVariableRegister = 18;
        /// <summary>B 型偏移上限（字节）。</summary>
        inline constexpr Int64 MaxBranchOffset = 4094;
        /// <summary>B 型偏移下限（字节）。</summary>
        inline constexpr Int64 MinBranchOffset = -4096;
        /// <summary>JAL 偏移上限（字节）。</summary>
        inline constexpr Int64 MaxJumpOffset = (1ll << 20) - 2;
        /// <summary>JAL 偏移下限（字节）。</summary>
        inline constexpr Int64 MinJumpOffset = -(1ll << 20);
        /// <summary>无效变量下标。</summary>
        inline constexpr UInt32 InvalidVariable = 0xFFFFFFFFu;

        /// <summary>一次编译的完整状态（递归下降 + 直接编码 + 就地回填）。</summary>
        struct Builder final
        {
            /// <summary>输入文本（不要求以 0 结尾）。</summary>
            const char* Text = nullptr;
            /// <summary>输入字节数。</summary>
            SizeType Length = 0;
            /// <summary>当前解析位置（0 基）。</summary>
            SizeType Position = 0;
            /// <summary>输出字缓冲区。</summary>
            UInt32* Output = nullptr;
            /// <summary>输出容量（以 32 位字计）。</summary>
            SizeType Capacity = 0;
            /// <summary>已写出的字数。</summary>
            SizeType Count = 0;
            /// <summary>已声明的变量个数。</summary>
            UInt32 VariableCount = 0;
            /// <summary>当前花括号嵌套层数。</summary>
            UInt32 BlockDepth = 0;
            /// <summary>首个错误码。</summary>
            Rv32MiniError Error = Rv32MiniError::None;
            /// <summary>首个错误对应的 0 基字节偏移。</summary>
            SizeType ErrorOffset = 0;
            /// <summary>变量名存储（每个名字以 0 结尾）。</summary>
            char NameStorage[MaxVariables][MaxNameLength + 1] = {};
            /// <summary>变量名长度。</summary>
            UInt32 NameLengths[MaxVariables] = {};
            /// <summary>变量名指针（供 <c>CompileExpression</c> 逐字节匹配）。</summary>
            const char* NamePointers[MaxVariables] = {};

            /// <summary>是否已经出错。</summary>
            /// <returns>出错时为真。</returns>
            [[nodiscard]] bool Failed() const noexcept { return Error != Rv32MiniError::None; }

            /// <summary>当前字符；到达末尾返回 <c>'\0'</c>。</summary>
            /// <returns>当前字符。</returns>
            [[nodiscard]] char Peek() const noexcept { return Position < Length ? Text[Position] : '\0'; }

            /// <summary>记录首个错误（后续错误被忽略）。</summary>
            /// <param name="error">错误码。</param>
            /// <param name="offset">0 基字节偏移。</param>
            void Fail(Rv32MiniError error, SizeType offset) noexcept
            {
                if (Error == Rv32MiniError::None)
                {
                    Error = error;
                    ErrorOffset = offset < Length ? offset : Length;
                }
            }

            /// <summary>记录当前解析位置上的错误。</summary>
            /// <param name="error">错误码。</param>
            void FailHere(Rv32MiniError error) noexcept { Fail(error, Position); }

            /// <summary>跳过空白与 <c>//</c> 行注释。</summary>
            void SkipSpace() noexcept
            {
                for (;;)
                {
                    while (Position < Length && ExprDetail::IsSpace(Text[Position]))
                    {
                        ++Position;
                    }
                    if (Position + 1 < Length && Text[Position] == '/' && Text[Position + 1] == '/')
                    {
                        Position += 2;
                        while (Position < Length && Text[Position] != '\n')
                        {
                            ++Position;
                        }
                        continue;
                    }
                    break;
                }
            }

            /// <summary>写出一条指令；缓冲区满时报 <c>OutputTooSmall</c>。</summary>
            /// <param name="word">指令字。</param>
            void Emit(UInt32 word) noexcept
            {
                if (Failed())
                {
                    return;
                }
                if (Count >= Capacity)
                {
                    FailHere(Rv32MiniError::OutputTooSmall);
                    return;
                }
                Output[Count] = word;
                ++Count;
            }

            /// <summary>跳过空白后消费一个字符；不匹配时报指定错误。</summary>
            /// <param name="expected">期望字符。</param>
            /// <param name="error">不匹配时的错误码。</param>
            /// <returns>消费成功时为真。</returns>
            bool ExpectChar(char expected, Rv32MiniError error) noexcept
            {
                SkipSpace();
                if (Position < Length && Text[Position] == expected)
                {
                    ++Position;
                    return true;
                }
                FailHere(error);
                return false;
            }

            /// <summary>判断当前位置是否以关键字开头（要求词边界）。</summary>
            /// <param name="word">关键字文本。</param>
            /// <param name="wordLength">关键字字节数。</param>
            /// <returns>匹配时为真（不移动游标）。</returns>
            [[nodiscard]] bool PeekKeyword(const char* word, SizeType wordLength) const noexcept
            {
                if (Length - Position < wordLength)
                {
                    return false;
                }
                for (SizeType i = 0; i < wordLength; ++i)
                {
                    if (Text[Position + i] != word[i])
                    {
                        return false;
                    }
                }
                if (Position + wordLength < Length && ExprDetail::IsIdentifierChar(Text[Position + wordLength]))
                {
                    return false;
                }
                return true;
            }

            /// <summary>读取一个标识符（语法层，不查表）。</summary>
            /// <param name="start">输出：标识符起始偏移。</param>
            /// <param name="length">输出：标识符字节数。</param>
            /// <returns>读取成功时为真。</returns>
            bool ReadIdentifier(SizeType& start, SizeType& length) noexcept
            {
                SkipSpace();
                start = Position;
                if (Position >= Length || !ExprDetail::IsIdentifierStart(Text[Position]))
                {
                    FailHere(Rv32MiniError::ExpectedIdentifier);
                    return false;
                }
                while (Position < Length && ExprDetail::IsIdentifierChar(Text[Position]))
                {
                    ++Position;
                }
                length = Position - start;
                if (length > MaxNameLength)
                {
                    Fail(Rv32MiniError::NameTooLong, start);
                    return false;
                }
                return true;
            }

            /// <summary>判断一段文本是否恰为某个关键字。</summary>
            /// <param name="start">起始偏移。</param>
            /// <param name="length">字节数。</param>
            /// <param name="word">关键字文本。</param>
            /// <param name="wordLength">关键字字节数。</param>
            /// <returns>相等时为真。</returns>
            [[nodiscard]] bool EqualsText(SizeType start, SizeType length, const char* word,
                                          SizeType wordLength) const noexcept
            {
                if (length != wordLength)
                {
                    return false;
                }
                for (SizeType i = 0; i < wordLength; ++i)
                {
                    if (Text[start + i] != word[i])
                    {
                        return false;
                    }
                }
                return true;
            }

            /// <summary>判断一段标识符文本是否为语言关键字。</summary>
            /// <param name="start">起始偏移。</param>
            /// <param name="length">字节数。</param>
            /// <returns>是关键字时为真。</returns>
            [[nodiscard]] bool IsKeyword(SizeType start, SizeType length) const noexcept
            {
                return EqualsText(start, length, "let", 3) || EqualsText(start, length, "if", 2) ||
                       EqualsText(start, length, "else", 4) || EqualsText(start, length, "while", 5) ||
                       EqualsText(start, length, "exit", 4) || EqualsText(start, length, "print", 5);
            }

            /// <summary>在已声明变量里查找名字。</summary>
            /// <param name="start">起始偏移。</param>
            /// <param name="length">字节数。</param>
            /// <returns>变量下标；未找到返回 <c>InvalidVariable</c>。</returns>
            [[nodiscard]] UInt32 FindVariable(SizeType start, SizeType length) const noexcept
            {
                for (UInt32 index = 0; index < VariableCount; ++index)
                {
                    if (static_cast<SizeType>(NameLengths[index]) != length)
                    {
                        continue;
                    }
                    bool equal = true;
                    for (SizeType i = 0; i < length; ++i)
                    {
                        if (NameStorage[index][i] != Text[start + i])
                        {
                            equal = false;
                            break;
                        }
                    }
                    if (equal)
                    {
                        return index;
                    }
                }
                return InvalidVariable;
            }

            /// <summary>把标识符复制到变量名存储区。</summary>
            /// <param name="start">起始偏移。</param>
            /// <param name="length">字节数。</param>
            /// <param name="index">变量下标。</param>
            void CopyIdentifier(SizeType start, SizeType length, UInt32 index) noexcept
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    NameStorage[index][i] = Text[start + i];
                }
                NameStorage[index][length] = '\0';
                NameLengths[index] = static_cast<UInt32>(length);
                NamePointers[index] = NameStorage[index];
            }

            /// <summary>从表达式编译器错误码映射到本文件的错误码。</summary>
            /// <param name="error">表达式错误码。</param>
            /// <returns>迷你语言错误码。</returns>
            [[nodiscard]] static Rv32MiniError MapExpressionError(Rv32ExprError error) noexcept
            {
                switch (error)
                {
                case Rv32ExprError::BadCharacter: return Rv32MiniError::BadCharacter;
                case Rv32ExprError::UnexpectedToken: return Rv32MiniError::UnexpectedToken;
                case Rv32ExprError::EmptyExpression: return Rv32MiniError::UnexpectedToken;
                case Rv32ExprError::UnbalancedParenthesis: return Rv32MiniError::ExpectedCloseParen;
                case Rv32ExprError::UnknownVariable: return Rv32MiniError::UnknownVariable;
                case Rv32ExprError::TooManyVariables: return Rv32MiniError::TooManyVariables;
                case Rv32ExprError::TooComplex: return Rv32MiniError::TooComplex;
                default: return Rv32MiniError::OutputTooSmall;
                }
            }

            /// <summary>编译一段表达式并直接追加到输出。</summary>
            /// <param name="expressionStart">表达式起始偏移。</param>
            /// <param name="expressionEnd">表达式结束偏移（不含）。</param>
            /// <returns>成功时为真。</returns>
            bool CompileExpressionRange(SizeType expressionStart, SizeType expressionEnd) noexcept
            {
                if (Failed())
                {
                    return false;
                }
                const SizeType remaining = Capacity > Count ? Capacity - Count : 0;
                SizeType written = 0;
                UInt32 column = 0;
                const Rv32ExprError error =
                    CompileExpression(Text + expressionStart, expressionEnd - expressionStart, NamePointers,
                                      VariableCount, Output + Count, remaining, written, &column);
                if (error == Rv32ExprError::None)
                {
                    Count += written;
                    return true;
                }

                SizeType offset = expressionStart;
                if (column > 0)
                {
                    offset = expressionStart + static_cast<SizeType>(column - 1);
                }
                Fail(MapExpressionError(error), offset);
                return false;
            }

            /// <summary>从当前位置扫描到分号（括号深度 0），不消费分号。</summary>
            /// <param name="endOffset">输出：分号所在偏移。</param>
            /// <returns>成功时为真。</returns>
            bool ScanExpressionToSemicolon(SizeType& endOffset) noexcept
            {
                SizeType depth = 0;
                while (Position < Length)
                {
                    const char ch = Text[Position];
                    if (ch == '(')
                    {
                        ++depth;
                    }
                    else if (ch == ')')
                    {
                        if (depth > 0)
                        {
                            --depth;
                        }
                    }
                    else if (depth == 0 && ch == ';')
                    {
                        endOffset = Position;
                        return true;
                    }
                    else if (depth == 0 && ch == '}')
                    {
                        FailHere(Rv32MiniError::ExpectedSemicolon);
                        return false;
                    }
                    ++Position;
                }
                Fail(Rv32MiniError::ExpectedSemicolon, Length);
                return false;
            }

            /// <summary>扫描到与已消费的左括号匹配的右括号（不消费）。</summary>
            /// <param name="endOffset">输出：右括号所在偏移。</param>
            /// <returns>成功时为真。</returns>
            bool ScanConditionToCloseParen(SizeType& endOffset) noexcept
            {
                SizeType depth = 1;
                while (Position < Length)
                {
                    const char ch = Text[Position];
                    if (ch == '(')
                    {
                        ++depth;
                    }
                    else if (ch == ')')
                    {
                        --depth;
                        if (depth == 0)
                        {
                            endOffset = Position;
                            return true;
                        }
                    }
                    ++Position;
                }
                Fail(Rv32MiniError::ExpectedCloseParen, Length);
                return false;
            }

            /// <summary>回填一条 B 型条件分支。</summary>
            /// <param name="index">分支指令下标。</param>
            /// <param name="target">目标指令下标。</param>
            /// <param name="errorOffset">越界时报告的偏移。</param>
            void PatchBranch(SizeType index, SizeType target, SizeType errorOffset) noexcept
            {
                if (Failed())
                {
                    return;
                }
                const Int64 delta = (static_cast<Int64>(target) - static_cast<Int64>(index)) * 4;
                if (delta < MinBranchOffset || delta > MaxBranchOffset)
                {
                    Fail(Rv32MiniError::JumpTooFar, errorOffset);
                    return;
                }
                Output[index] = Encoder::Beq(ResultRegister, 0, static_cast<UInt32>(delta));
            }

            /// <summary>回填一条 JAL 无条件跳转。</summary>
            /// <param name="index">JAL 指令下标。</param>
            /// <param name="target">目标指令下标。</param>
            /// <param name="errorOffset">越界时报告的偏移。</param>
            void PatchJump(SizeType index, SizeType target, SizeType errorOffset) noexcept
            {
                if (Failed())
                {
                    return;
                }
                const Int64 delta = (static_cast<Int64>(target) - static_cast<Int64>(index)) * 4;
                if (delta < MinJumpOffset || delta > MaxJumpOffset)
                {
                    Fail(Rv32MiniError::JumpTooFar, errorOffset);
                    return;
                }
                Output[index] = Encoder::Jal(0, static_cast<UInt32>(delta));
            }

            /// <summary>解析一条语句（关键字已由调用方确认在当前位置）。</summary>
            void ParseStatement() noexcept
            {
                if (PeekKeyword("let", 3))
                {
                    Position += 3;
                    ParseLet();
                    return;
                }
                if (PeekKeyword("if", 2))
                {
                    Position += 2;
                    ParseIf();
                    return;
                }
                if (PeekKeyword("while", 5))
                {
                    Position += 5;
                    ParseWhile();
                    return;
                }
                if (PeekKeyword("exit", 4))
                {
                    Position += 4;
                    ParseCall(true);
                    return;
                }
                if (PeekKeyword("print", 5))
                {
                    Position += 5;
                    ParseCall(false);
                    return;
                }
                if (PeekKeyword("else", 4))
                {
                    FailHere(Rv32MiniError::UnexpectedToken);
                    return;
                }
                if (Peek() == '{')
                {
                    ParseBlock();
                    return;
                }
                if (ExprDetail::IsIdentifierStart(Peek()))
                {
                    ParseAssignment();
                    return;
                }
                if (ExprDetail::IsRecognizedChar(Peek()))
                {
                    FailHere(Rv32MiniError::UnexpectedToken);
                    return;
                }
                FailHere(Rv32MiniError::BadCharacter);
            }

            /// <summary>解析零条或多条语句，直到右花括号或文本末尾。</summary>
            /// <param name="insideBlock">是否位于花括号块内。</param>
            void ParseStatements(bool insideBlock) noexcept
            {
                for (;;)
                {
                    SkipSpace();
                    if (Failed())
                    {
                        return;
                    }
                    if (Position >= Length)
                    {
                        if (insideBlock)
                        {
                            Fail(Rv32MiniError::ExpectedCloseBrace, Length);
                        }
                        return;
                    }
                    if (Text[Position] == '}')
                    {
                        if (insideBlock)
                        {
                            return;
                        }
                        FailHere(Rv32MiniError::UnexpectedToken);
                        return;
                    }
                    ParseStatement();
                    if (Failed())
                    {
                        return;
                    }
                }
            }

            /// <summary>解析一个花括号块（消费两侧花括号）。</summary>
            /// <returns>成功时为真。</returns>
            bool ParseBlock() noexcept
            {
                SkipSpace();
                const SizeType openOffset = Position;
                if (Position >= Length || Text[Position] != '{')
                {
                    FailHere(Rv32MiniError::ExpectedBlock);
                    return false;
                }
                ++Position;
                ++BlockDepth;
                if (BlockDepth > MaxBlockDepth)
                {
                    Fail(Rv32MiniError::TooDeep, openOffset);
                    return false;
                }
                ParseStatements(true);
                if (Failed())
                {
                    return false;
                }
                ++Position;
                --BlockDepth;
                return true;
            }

            /// <summary>解析 `let` 声明。</summary>
            void ParseLet() noexcept
            {
                SizeType nameStart = 0;
                SizeType nameLength = 0;
                if (!ReadIdentifier(nameStart, nameLength))
                {
                    return;
                }
                if (IsKeyword(nameStart, nameLength))
                {
                    Fail(Rv32MiniError::ExpectedIdentifier, nameStart);
                    return;
                }
                if (FindVariable(nameStart, nameLength) != InvalidVariable)
                {
                    Fail(Rv32MiniError::RedeclaredVariable, nameStart);
                    return;
                }
                if (VariableCount >= MaxVariables)
                {
                    Fail(Rv32MiniError::TooManyVariables, nameStart);
                    return;
                }
                if (!ExpectChar('=', Rv32MiniError::ExpectedAssign))
                {
                    return;
                }
                SkipSpace();
                const SizeType expressionStart = Position;
                SizeType expressionEnd = 0;
                if (!ScanExpressionToSemicolon(expressionEnd))
                {
                    return;
                }
                if (!CompileExpressionRange(expressionStart, expressionEnd))
                {
                    return;
                }
                const UInt32 index = VariableCount;
                CopyIdentifier(nameStart, nameLength, index);
                ++VariableCount;
                Emit(Encoder::Addi(FirstVariableRegister + index, ResultRegister, 0));
                Position = expressionEnd + 1;
            }

            /// <summary>解析赋值语句。</summary>
            void ParseAssignment() noexcept
            {
                SizeType nameStart = 0;
                SizeType nameLength = 0;
                if (!ReadIdentifier(nameStart, nameLength))
                {
                    return;
                }
                const UInt32 index = FindVariable(nameStart, nameLength);
                if (index == InvalidVariable)
                {
                    Fail(Rv32MiniError::UnknownVariable, nameStart);
                    return;
                }
                if (!ExpectChar('=', Rv32MiniError::ExpectedAssign))
                {
                    return;
                }
                SkipSpace();
                const SizeType expressionStart = Position;
                SizeType expressionEnd = 0;
                if (!ScanExpressionToSemicolon(expressionEnd))
                {
                    return;
                }
                if (!CompileExpressionRange(expressionStart, expressionEnd))
                {
                    return;
                }
                Emit(Encoder::Addi(FirstVariableRegister + index, ResultRegister, 0));
                Position = expressionEnd + 1;
            }

            /// <summary>解析 `exit(expr);` 或 `print(expr);`。</summary>
            /// <param name="isExit">为真编译 exit，否则编译 print。</param>
            void ParseCall(bool isExit) noexcept
            {
                if (!ExpectChar('(', Rv32MiniError::ExpectedOpenParen))
                {
                    return;
                }
                SkipSpace();
                const SizeType expressionStart = Position;
                SizeType expressionEnd = 0;
                if (!ScanConditionToCloseParen(expressionEnd))
                {
                    return;
                }
                if (!CompileExpressionRange(expressionStart, expressionEnd))
                {
                    return;
                }
                Position = expressionEnd + 1;
                if (!ExpectChar(';', Rv32MiniError::ExpectedSemicolon))
                {
                    return;
                }
                if (isExit)
                {
                    Emit(Encoder::Addi(SyscallNumberRegister, 0, ExitSyscall));
                    Emit(Encoder::Ecall());
                    return;
                }
                Emit(Encoder::Sw(ResultRegister, OutputCursorRegister, 0));
                Emit(Encoder::Addi(OutputCursorRegister, OutputCursorRegister, 4));
            }

            /// <summary>解析 `if` 语句（含可选的 `else`）。</summary>
            void ParseIf() noexcept
            {
                const SizeType statementStart = Position >= 2 ? Position - 2 : 0;
                if (!ExpectChar('(', Rv32MiniError::ExpectedOpenParen))
                {
                    return;
                }
                SkipSpace();
                const SizeType expressionStart = Position;
                SizeType expressionEnd = 0;
                if (!ScanConditionToCloseParen(expressionEnd))
                {
                    return;
                }
                if (!CompileExpressionRange(expressionStart, expressionEnd))
                {
                    return;
                }
                Position = expressionEnd + 1;

                const SizeType branchIndex = Count;
                Emit(Encoder::Beq(ResultRegister, 0, 0));
                if (Failed())
                {
                    return;
                }
                if (!ParseBlock())
                {
                    return;
                }

                SizeType elseStart = Count;
                SkipSpace();
                if (PeekKeyword("else", 4))
                {
                    Position += 4;
                    const SizeType jumpIndex = Count;
                    Emit(Encoder::Jal(0, 0));
                    elseStart = Count;
                    if (!ParseBlock())
                    {
                        return;
                    }
                    PatchJump(jumpIndex, Count, statementStart);
                }
                PatchBranch(branchIndex, elseStart, statementStart);
            }

            /// <summary>解析 `while` 语句。</summary>
            void ParseWhile() noexcept
            {
                const SizeType statementStart = Position >= 5 ? Position - 5 : 0;
                if (!ExpectChar('(', Rv32MiniError::ExpectedOpenParen))
                {
                    return;
                }
                SkipSpace();

                const SizeType loopIndex = Count;
                const SizeType expressionStart = Position;
                SizeType expressionEnd = 0;
                if (!ScanConditionToCloseParen(expressionEnd))
                {
                    return;
                }
                if (!CompileExpressionRange(expressionStart, expressionEnd))
                {
                    return;
                }
                Position = expressionEnd + 1;

                const SizeType branchIndex = Count;
                Emit(Encoder::Beq(ResultRegister, 0, 0));
                if (!ParseBlock())
                {
                    return;
                }
                const SizeType jumpIndex = Count;
                Emit(Encoder::Jal(0, 0));
                PatchJump(jumpIndex, loopIndex, statementStart);
                PatchBranch(branchIndex, Count, statementStart);
            }

            /// <summary>执行完整编译（序言 + 语句 + 尾声）。</summary>
            /// <returns>错误码。</returns>
            Rv32MiniError Run() noexcept
            {
                Emit(Encoder::Lui(OutputCursorRegister, OutputBase >> 12));
                ParseStatements(false);
                if (!Failed())
                {
                    Emit(Encoder::Addi(ResultRegister, 0, 0));
                    Emit(Encoder::Addi(SyscallNumberRegister, 0, ExitSyscall));
                    Emit(Encoder::Ecall());
                }
                return Error;
            }

            /// <summary>把字节偏移换算成 1 基行号。</summary>
            /// <param name="offset">字节偏移。</param>
            /// <returns>行号。</returns>
            [[nodiscard]] UInt32 LineOf(SizeType offset) const noexcept
            {
                UInt32 line = 1;
                const SizeType limit = offset < Length ? offset : Length;
                for (SizeType i = 0; i < limit; ++i)
                {
                    if (Text[i] == '\n')
                    {
                        ++line;
                    }
                }
                return line;
            }

            /// <summary>把字节偏移换算成行内 1 基字节列号。</summary>
            /// <param name="offset">字节偏移。</param>
            /// <returns>列号。</returns>
            [[nodiscard]] UInt32 ColumnOf(SizeType offset) const noexcept
            {
                UInt32 column = 1;
                SizeType i = offset < Length ? offset : Length;
                while (i > 0 && Text[i - 1] != '\n')
                {
                    --i;
                    ++column;
                }
                return column;
            }
        };
    }  // namespace MiniDetail

    /// <summary>
    /// 把语句级迷你语言编译成 RV32IM 机器码（含程序序言与尾声）。
    /// </summary>
    class Rv32MiniCompiler final
    {
    public:
        /// <summary>变量个数上限（x18..x25）。</summary>
        static constexpr UInt32 MaxVariables = MiniDetail::MaxVariables;
        /// <summary>标识符字节数上限。</summary>
        static constexpr UInt32 MaxIdentifierLength = MiniDetail::MaxNameLength;
        /// <summary>花括号嵌套层数上限。</summary>
        static constexpr UInt32 MaxBlockDepth = MiniDetail::MaxBlockDepth;
        /// <summary>输出区起始地址（`print` 追加写入）。</summary>
        static constexpr UInt32 OutputBase = MiniDetail::OutputBase;
        /// <summary>表达式结果 / 退出码寄存器（a0）。</summary>
        static constexpr UInt32 ResultRegister = MiniDetail::ResultRegister;
        /// <summary>系统调用号寄存器（a7）。</summary>
        static constexpr UInt32 SyscallNumberRegister = MiniDetail::SyscallNumberRegister;
        /// <summary>exit 的系统调用号。</summary>
        static constexpr UInt32 ExitSyscall = MiniDetail::ExitSyscall;
        /// <summary>输出游标寄存器（s10）。</summary>
        static constexpr UInt32 OutputCursorRegister = MiniDetail::OutputCursorRegister;
        /// <summary>第一个变量寄存器（s2）。</summary>
        static constexpr UInt32 FirstVariableRegister = MiniDetail::FirstVariableRegister;

        static_assert(OutputBase % 4096u == 0u, "输出区必须 4 KiB 对齐，序言才能用单条 lui 装载");
        static_assert((OutputBase >> 12) <= 0xFFFFFu, "输出区高 20 位必须能用 lui 表示");

        /// <summary>
        /// 编译一段迷你语言程序。
        /// </summary>
        /// <param name="text">程序文本，不要求以 0 结尾。</param>
        /// <param name="length">程序字节数。</param>
        /// <param name="outWords">输出缓冲区（调用方持有）。</param>
        /// <param name="capacity">输出缓冲区容量（以 32 位字计）。</param>
        /// <param name="outCount">输出：成功时写入的指令条数；失败时为 0。</param>
        /// <param name="variableCount">输出：成功时声明的变量个数；失败时为 0。</param>
        /// <param name="errorLine">可选输出：失败时的 1 基行号（无位置信息时为 0）。</param>
        /// <param name="errorColumn">可选输出：失败时的行内 1 基字节列号（无位置信息时为 0）。</param>
        /// <returns>错误码；成功为 <c>Rv32MiniError::None</c>。</returns>
        [[nodiscard]] static Rv32MiniError Compile(const char* text, SizeType length, UInt32* outWords,
                                                   SizeType capacity, SizeType& outCount,
                                                   UInt32& variableCount, UInt32* errorLine = nullptr,
                                                   UInt32* errorColumn = nullptr) noexcept
        {
            outCount = 0;
            variableCount = 0;
            if (errorLine != nullptr)
            {
                *errorLine = 0;
            }
            if (errorColumn != nullptr)
            {
                *errorColumn = 0;
            }
            if (text == nullptr)
            {
                return Rv32MiniError::InvalidArgument;
            }
            if (outWords == nullptr)
            {
                return Rv32MiniError::OutputTooSmall;
            }

            MiniDetail::Builder builder;
            builder.Text = text;
            builder.Length = length;
            builder.Output = outWords;
            builder.Capacity = capacity;

            const Rv32MiniError error = builder.Run();
            if (error != Rv32MiniError::None)
            {
                if (errorLine != nullptr)
                {
                    *errorLine = builder.LineOf(builder.ErrorOffset);
                }
                if (errorColumn != nullptr)
                {
                    *errorColumn = builder.ColumnOf(builder.ErrorOffset);
                }
                return error;
            }

            outCount = builder.Count;
            variableCount = builder.VariableCount;
            return Rv32MiniError::None;
        }
    };

    /// <summary>取迷你语言编译错误码的稳定名称（用于日志与测试断言）。</summary>
    /// <param name="error">错误码。</param>
    /// <returns>静态字符串。</returns>
    [[nodiscard]] inline const char* Rv32MiniErrorName(Rv32MiniError error) noexcept
    {
        switch (error)
        {
        case Rv32MiniError::None: return "None";
        case Rv32MiniError::InvalidArgument: return "InvalidArgument";
        case Rv32MiniError::BadCharacter: return "BadCharacter";
        case Rv32MiniError::UnexpectedToken: return "UnexpectedToken";
        case Rv32MiniError::ExpectedIdentifier: return "ExpectedIdentifier";
        case Rv32MiniError::ExpectedAssign: return "ExpectedAssign";
        case Rv32MiniError::ExpectedSemicolon: return "ExpectedSemicolon";
        case Rv32MiniError::ExpectedOpenParen: return "ExpectedOpenParen";
        case Rv32MiniError::ExpectedCloseParen: return "ExpectedCloseParen";
        case Rv32MiniError::ExpectedBlock: return "ExpectedBlock";
        case Rv32MiniError::ExpectedCloseBrace: return "ExpectedCloseBrace";
        case Rv32MiniError::UnknownVariable: return "UnknownVariable";
        case Rv32MiniError::RedeclaredVariable: return "RedeclaredVariable";
        case Rv32MiniError::TooManyVariables: return "TooManyVariables";
        case Rv32MiniError::NameTooLong: return "NameTooLong";
        case Rv32MiniError::TooDeep: return "TooDeep";
        case Rv32MiniError::JumpTooFar: return "JumpTooFar";
        case Rv32MiniError::TooComplex: return "TooComplex";
        default: return "OutputTooSmall";
        }
    }
}  // namespace ASL::Emulation::RiscV
