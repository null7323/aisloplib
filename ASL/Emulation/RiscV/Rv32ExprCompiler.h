#pragma once

// ============================================================================
//  ASL/Emulation/RiscV/Rv32ExprCompiler.h
//  整数表达式 -> RV32IM 机器码的即时编译器（单表达式、零堆分配）
//
//  定位
//  --------------------------------------------------------------------------
//  `Rv32Assembler` 把**文本汇编**翻译成机器码，调用方仍需自己写出完整的
//  指令序列；本文件补的是"代码生成"这一层：输入一个算术表达式和一组变量
//  名，直接产出可执行的 RV32IM 机器码。典型用途是把运行时构造的计算式
//  （滤波系数、寻址公式、测试用真值）即时变成指令，交给 `Rv32Cpu` 执行。
//
//  语法（刻意收敛，便于做完全确定的真值对拍）
//  --------------------------------------------------------------------------
//    * 常量：十进制 `123`、十六进制 `0x1F`（大小写不敏感）；按 32 位无符号
//      回绕取值，超出 32 位的部分被截断（与 C 的无符号字面量一致）；
//    * 变量：`[A-Za-z_][A-Za-z0-9_]*`，按 `names` 数组**逐字节精确匹配**
//      （区分大小写）；未出现的名字返回 `UnknownVariable`；
//    * 二元运算（优先级从低到高）：
//        `|`  <  `^`  <  `&`  <  `<<` `>>`  <  `+` `-`  <  `*` `/` `%`
//      全部左结合；`<<`/`>>` 只接受成对尖括号，单独的 `<` 或 `>` 报
//      `UnexpectedToken`；
//    * 一元：负号 `-`，可重复叠加；
//    * 括号：`( expr )`；
//    * 空白：空格、制表符、回车、换行可出现在任意 token 之间。
//
//  值的语义
//  --------------------------------------------------------------------------
//  所有中间值都是 32 位二补码整数：
//    * `+ - * & | ^` 按 32 位回绕；
//    * `<<` 为逻辑左移，`>>` 为**逻辑**右移，移位量取低 5 位；
//    * `/` `%` 采用 RISC-V M 扩展的有符号语义：除数 0 时 `/` 得 -1、`%` 得
//      被除数；`INT32_MIN / -1` 得 `INT32_MIN`、`INT32_MIN % -1` 得 0。
//  这些正是 `Rv32Cpu` 执行生成的 DIV/REM 指令时的行为，因此不需要在编译器
//  里做任何特判。
//
//  寄存器约定
//  --------------------------------------------------------------------------
//    * 变量值在**入口**由调用方放入 `x18..x25`（s2..s9），第 i 个变量
//      （`names[i]`）对应 `x18 + i`；最多 8 个；
//    * 结果写入 `x10`（a0）；
//    * 临时寄存器池为 `x5..x9`（t0..t4），按最低可用编号分配；
//    * 每个变量/常量叶子都会先**复制**到临时寄存器再参与运算，避免二元运算
//      覆盖变量寄存器；这与"直接把变量寄存器当左操作数"相比多一条 mv，
//      但保证 `(x + 1) * x` 这类重复引用正确。
//  嵌套过深、临时寄存器池耗尽时返回 `TooComplex`（右深表达式的最大嵌套
//  深度为 5）；递归深度另有 32 层上限，用于阻止畸形输入打爆宿主栈。
//
//  错误位置
//  --------------------------------------------------------------------------
//  `errorColumn` 是 1 基的字节列号（输入第一个字节为第 1 列）。`EmptyExpression`
//  与 `OutputTooSmall` 不是语法位置，列号固定为 0；缺少右括号时指向文本末尾
//  之后一列（`length + 1`）。
//
//  性能与内存
//  --------------------------------------------------------------------------
//  * 输出写入调用方缓冲区，本文件不堆分配、不抛异常；
//  * 解析与编码是同一次递归下降，不做中间 AST 或 token 数组；
//  * 常量优先用单条 `addi`；放不下时用 `lui` + `addi`，高位补偿公式为
//    `hi = ((value + 0x800) >> 12) & 0xFFFFF`、`lo = value & 0xFFF`，
//    对负数与 `0x80000000` 同样精确。
// ============================================================================

#include "../../Core/Types.h"
#include "Rv32Encoder.h"

namespace ASL::Emulation::RiscV
{
    /// <summary>表达式编译错误码（数值稳定，供向量表与名称函数使用）。</summary>
    enum class Rv32ExprError : UInt8
    {
        /// <summary>编译成功。</summary>
        None = 0,
        /// <summary>输入为空或只有空白。</summary>
        EmptyExpression,
        /// <summary>出现了不属于本语法的字符（如 <c>@</c>、<c>.</c>、<c>!</c>）。</summary>
        BadCharacter,
        /// <summary>在需要操作数或运算符的位置遇到了不合适的 token。</summary>
        UnexpectedToken,
        /// <summary>括号不配对：多了右括号，或到文本末尾仍缺右括号。</summary>
        UnbalancedParenthesis,
        /// <summary>表达式引用了 <c>names</c> 中不存在的变量名。</summary>
        UnknownVariable,
        /// <summary>变量个数超过 8 个（对应寄存器 x18..x25）。</summary>
        TooManyVariables,
        /// <summary>嵌套过深或临时寄存器池（x5..x9）耗尽。</summary>
        TooComplex,
        /// <summary>调用方输出缓冲区容不下生成的机器码。</summary>
        OutputTooSmall
    };

    namespace ExprDetail
    {
        /// <summary>变量个数上限（x18..x25）。</summary>
        inline constexpr UInt32 MaxVariables = 8;
        /// <summary>递归嵌套层数上限，防止畸形输入打爆宿主栈。</summary>
        inline constexpr UInt32 MaxDepth = 32;
        /// <summary>结果寄存器编号（a0 / x10）。</summary>
        inline constexpr UInt32 ResultRegister = 10;
        /// <summary>第一个变量寄存器编号（s2 / x18）。</summary>
        inline constexpr UInt32 FirstVariableRegister = 18;
        /// <summary>第一个临时寄存器编号（t0 / x5）。</summary>
        inline constexpr UInt32 FirstTemporaryRegister = 5;
        /// <summary>临时寄存器个数（t0..t4）。</summary>
        inline constexpr UInt32 TemporaryCount = 5;

        /// <summary>是否为空白字符。</summary>
        /// <param name="ch">待判定字符。</param>
        /// <returns>是空白时为真。</returns>
        [[nodiscard]] inline bool IsSpace(char ch) noexcept
        {
            return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r';
        }

        /// <summary>是否为十进制数字。</summary>
        /// <param name="ch">待判定字符。</param>
        /// <returns>是数字时为真。</returns>
        [[nodiscard]] inline bool IsDigit(char ch) noexcept
        {
            return ch >= '0' && ch <= '9';
        }

        /// <summary>是否为标识符首字符（字母或下划线）。</summary>
        /// <param name="ch">待判定字符。</param>
        /// <returns>可作为标识符首字符时为真。</returns>
        [[nodiscard]] inline bool IsIdentifierStart(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
        }

        /// <summary>是否为标识符后续字符（字母、数字或下划线）。</summary>
        /// <param name="ch">待判定字符。</param>
        /// <returns>可作为标识符后续字符时为真。</returns>
        [[nodiscard]] inline bool IsIdentifierChar(char ch) noexcept
        {
            return IsIdentifierStart(ch) || IsDigit(ch);
        }

        /// <summary>十六进制数字字符的数值。</summary>
        /// <param name="ch">待判定字符。</param>
        /// <returns>0..15；不是十六进制数字时返回 -1。</returns>
        [[nodiscard]] inline int HexDigit(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9')
            {
                return ch - '0';
            }
            if (ch >= 'a' && ch <= 'f')
            {
                return ch - 'a' + 10;
            }
            if (ch >= 'A' && ch <= 'F')
            {
                return ch - 'A' + 10;
            }
            return -1;
        }

        /// <summary>是否为本语法中的运算符字符。</summary>
        /// <param name="ch">待判定字符。</param>
        /// <returns>属运算符字符集时为真。</returns>
        [[nodiscard]] inline bool IsOperatorChar(char ch) noexcept
        {
            return ch == '+' || ch == '-' || ch == '*' || ch == '/' || ch == '%' ||
                   ch == '&' || ch == '|' || ch == '^' || ch == '<' || ch == '>';
        }

        /// <summary>本语法中可能出现的所有字符（用于区分"错位 token"与"非法字符"）。</summary>
        /// <param name="ch">待判定字符。</param>
        /// <returns>属于本语法字符集时为真。</returns>
        [[nodiscard]] inline bool IsRecognizedChar(char ch) noexcept
        {
            return IsSpace(ch) || IsIdentifierChar(ch) || IsOperatorChar(ch) || ch == '(' || ch == ')';
        }

        /// <summary>二元运算符种类。</summary>
        enum class BinaryOp : UInt8
        {
            /// <summary>加法。</summary>
            Add,
            /// <summary>减法。</summary>
            Subtract,
            /// <summary>乘法。</summary>
            Multiply,
            /// <summary>有符号除法。</summary>
            Divide,
            /// <summary>有符号取余。</summary>
            Remainder,
            /// <summary>按位与。</summary>
            And,
            /// <summary>按位或。</summary>
            Or,
            /// <summary>按位异或。</summary>
            Xor,
            /// <summary>逻辑左移。</summary>
            ShiftLeft,
            /// <summary>逻辑右移。</summary>
            ShiftRight
        };

        /// <summary>一次编译的完整状态（递归下降 + 直接编码）。</summary>
        struct Compiler final
        {
            /// <summary>输入文本（不要求以 0 结尾）。</summary>
            const char* Text = nullptr;
            /// <summary>输入字节数。</summary>
            SizeType Length = 0;
            /// <summary>当前解析位置（0 基）。</summary>
            SizeType Position = 0;
            /// <summary>变量名数组。</summary>
            const char* const* Names = nullptr;
            /// <summary>变量名个数。</summary>
            UInt32 NameCount = 0;
            /// <summary>输出字缓冲区。</summary>
            UInt32* Output = nullptr;
            /// <summary>输出容量（字）。</summary>
            SizeType Capacity = 0;
            /// <summary>已写出的字数。</summary>
            SizeType Count = 0;
            /// <summary>当前递归深度。</summary>
            UInt32 Depth = 0;
            /// <summary>当前圆括号嵌套层数。</summary>
            UInt32 ParenDepth = 0;
            /// <summary>临时寄存器占用位图（第 i 位对应 t(i)）。</summary>
            UInt32 TemporaryMask = 0;
            /// <summary>首个错误码。</summary>
            Rv32ExprError Error = Rv32ExprError::None;
            /// <summary>首个错误对应的 1 基列号（0 表示无位置信息）。</summary>
            UInt32 ErrorColumn = 0;

            /// <summary>是否已经出错。</summary>
            /// <returns>出错时为真。</returns>
            [[nodiscard]] bool Failed() const noexcept { return Error != Rv32ExprError::None; }

            /// <summary>当前字符；到达末尾返回 <c>'\0'</c>。</summary>
            /// <returns>当前字符。</returns>
            [[nodiscard]] char Peek() const noexcept { return Position < Length ? Text[Position] : '\0'; }

            /// <summary>当前解析位置的 1 基列号。</summary>
            /// <returns>列号。</returns>
            [[nodiscard]] UInt32 Column() const noexcept { return static_cast<UInt32>(Position) + 1u; }

            /// <summary>记录首个错误（后续错误被忽略）。</summary>
            /// <param name="error">错误码。</param>
            /// <param name="column">1 基列号。</param>
            void Fail(Rv32ExprError error, UInt32 column) noexcept
            {
                if (Error == Rv32ExprError::None)
                {
                    Error = error;
                    ErrorColumn = column;
                }
            }

            /// <summary>在当前解析位置记录错误。</summary>
            /// <param name="error">错误码。</param>
            void FailHere(Rv32ExprError error) noexcept { Fail(error, Column()); }

            /// <summary>跳过空白字符。</summary>
            void SkipWhitespace() noexcept
            {
                while (Position < Length && IsSpace(Text[Position]))
                {
                    ++Position;
                }
            }

            /// <summary>写出一条指令；缓冲区满时报 <c>OutputTooSmall</c>。</summary>
            /// <param name="word">指令字。</param>
            void Emit(UInt32 word) noexcept
            {
                if (Count >= Capacity)
                {
                    Fail(Rv32ExprError::OutputTooSmall, 0);
                    return;
                }
                Output[Count++] = word;
            }

            /// <summary>申请一个临时寄存器；池耗尽时记录 <c>TooComplex</c>。</summary>
            /// <param name="failureColumn">耗尽时报告的错误列号。</param>
            /// <returns>临时寄存器编号；失败时返回值无意义（调用方须检查 <c>Failed()</c>）。</returns>
            [[nodiscard]] UInt32 AcquireTemporary(UInt32 failureColumn) noexcept
            {
                for (UInt32 index = 0; index < TemporaryCount; ++index)
                {
                    const UInt32 bit = 1u << index;
                    if ((TemporaryMask & bit) == 0)
                    {
                        TemporaryMask |= bit;
                        return FirstTemporaryRegister + index;
                    }
                }
                Fail(Rv32ExprError::TooComplex, failureColumn);
                return ResultRegister;
            }

            /// <summary>归还临时寄存器；对非临时寄存器无效果。</summary>
            /// <param name="reg">寄存器编号。</param>
            void ReleaseTemporary(UInt32 reg) noexcept
            {
                if (reg >= FirstTemporaryRegister && reg < FirstTemporaryRegister + TemporaryCount)
                {
                    TemporaryMask &= ~(1u << (reg - FirstTemporaryRegister));
                }
            }

            /// <summary>把 32 位立即数装入寄存器（单条 addi 或 lui+addi）。</summary>
            /// <param name="reg">目的寄存器。</param>
            /// <param name="value">立即数（按 32 位位模式解释）。</param>
            void LoadConstant(UInt32 reg, UInt32 value) noexcept
            {
                if (value <= 0x7FFu || value >= 0xFFFFF800u)
                {
                    Emit(Encoder::Addi(reg, 0, value));
                    return;
                }
                const UInt32 high = ((value + 0x800u) >> 12) & 0xFFFFFu;
                Emit(Encoder::Lui(reg, high));
                Emit(Encoder::Addi(reg, reg, value & 0xFFFu));
            }

            /// <summary>解析一个数字常量并装入临时寄存器。</summary>
            /// <returns>持有该常量的寄存器；失败时返回值无意义。</returns>
            UInt32 ParseNumber() noexcept
            {
                const UInt32 startColumn = Column();
                UInt32 value = 0;
                if (Peek() == '0' && Position + 1 < Length &&
                    (Text[Position + 1] == 'x' || Text[Position + 1] == 'X'))
                {
                    Position += 2;
                    const SizeType digitsStart = Position;
                    while (Position < Length)
                    {
                        const int digit = HexDigit(Text[Position]);
                        if (digit < 0)
                        {
                            break;
                        }
                        value = (value << 4) | static_cast<UInt32>(digit);
                        ++Position;
                    }
                    if (Position == digitsStart)
                    {
                        FailHere(Rv32ExprError::UnexpectedToken);
                        return 0;
                    }
                }
                else
                {
                    while (Position < Length && IsDigit(Text[Position]))
                    {
                        value = value * 10u + static_cast<UInt32>(Text[Position] - '0');
                        ++Position;
                    }
                }

                const UInt32 reg = AcquireTemporary(startColumn);
                if (Failed())
                {
                    return 0;
                }
                LoadConstant(reg, value);
                return reg;
            }

            /// <summary>解析一个变量名并复制到临时寄存器。</summary>
            /// <returns>持有该变量值的寄存器；失败时返回值无意义。</returns>
            UInt32 ParseVariable() noexcept
            {
                const SizeType start = Position;
                const UInt32 startColumn = static_cast<UInt32>(start) + 1u;
                while (Position < Length && IsIdentifierChar(Text[Position]))
                {
                    ++Position;
                }
                const SizeType length = Position - start;

                UInt32 matched = 0xFFFFFFFFu;
                for (UInt32 index = 0; index < NameCount; ++index)
                {
                    const char* name = Names[index];
                    if (name == nullptr)
                    {
                        continue;
                    }
                    SizeType nameLength = 0;
                    while (name[nameLength] != '\0')
                    {
                        ++nameLength;
                    }
                    if (nameLength != length)
                    {
                        continue;
                    }
                    bool equal = true;
                    for (SizeType i = 0; i < length; ++i)
                    {
                        if (name[i] != Text[start + i])
                        {
                            equal = false;
                            break;
                        }
                    }
                    if (equal)
                    {
                        matched = index;
                        break;
                    }
                }

                if (matched == 0xFFFFFFFFu)
                {
                    Fail(Rv32ExprError::UnknownVariable, startColumn);
                    return 0;
                }

                const UInt32 reg = AcquireTemporary(startColumn);
                if (Failed())
                {
                    return 0;
                }
                Emit(Encoder::Addi(reg, FirstVariableRegister + matched, 0));
                return reg;
            }

            /// <summary>识别当前二元运算符（不移动游标）。</summary>
            /// <param name="length">输出：运算符字节数（1 或 2）。</param>
            /// <param name="precedence">输出：优先级（1..6）。</param>
            /// <param name="op">输出：运算符种类。</param>
            /// <returns>当前是二元运算符时为真。</returns>
            [[nodiscard]] bool PeekBinary(UInt32& length, UInt32& precedence, BinaryOp& op) const noexcept
            {
                if (Position >= Length)
                {
                    return false;
                }
                const char first = Text[Position];
                const char second = Position + 1 < Length ? Text[Position + 1] : '\0';
                if (first == '<' && second == '<')
                {
                    op = BinaryOp::ShiftLeft;
                    precedence = 4;
                    length = 2;
                    return true;
                }
                if (first == '>' && second == '>')
                {
                    op = BinaryOp::ShiftRight;
                    precedence = 4;
                    length = 2;
                    return true;
                }
                switch (first)
                {
                case '|': op = BinaryOp::Or; precedence = 1; length = 1; return true;
                case '^': op = BinaryOp::Xor; precedence = 2; length = 1; return true;
                case '&': op = BinaryOp::And; precedence = 3; length = 1; return true;
                case '+': op = BinaryOp::Add; precedence = 5; length = 1; return true;
                case '-': op = BinaryOp::Subtract; precedence = 5; length = 1; return true;
                case '*': op = BinaryOp::Multiply; precedence = 6; length = 1; return true;
                case '/': op = BinaryOp::Divide; precedence = 6; length = 1; return true;
                case '%': op = BinaryOp::Remainder; precedence = 6; length = 1; return true;
                default: return false;
                }
            }

            /// <summary>把二元运算编码为一条 R 型指令并写入左操作数寄存器。</summary>
            /// <param name="op">运算符。</param>
            /// <param name="target">左操作数寄存器（同时作为目的寄存器）。</param>
            /// <param name="source">右操作数寄存器。</param>
            void EmitBinary(BinaryOp op, UInt32 target, UInt32 source) noexcept
            {
                switch (op)
                {
                case BinaryOp::Add: Emit(Encoder::Add(target, target, source)); break;
                case BinaryOp::Subtract: Emit(Encoder::Sub(target, target, source)); break;
                case BinaryOp::Multiply: Emit(Encoder::Mul(target, target, source)); break;
                case BinaryOp::Divide: Emit(Encoder::Div(target, target, source)); break;
                case BinaryOp::Remainder: Emit(Encoder::Rem(target, target, source)); break;
                case BinaryOp::And: Emit(Encoder::And(target, target, source)); break;
                case BinaryOp::Or: Emit(Encoder::Or(target, target, source)); break;
                case BinaryOp::Xor: Emit(Encoder::Xor(target, target, source)); break;
                case BinaryOp::ShiftLeft: Emit(Encoder::Sll(target, target, source)); break;
                default: Emit(Encoder::Srl(target, target, source)); break;
                }
            }

            /// <summary>解析基本表达式：常量、变量或括号子式。</summary>
            /// <returns>持有该子式结果的寄存器；失败时返回值无意义。</returns>
            UInt32 ParsePrimary() noexcept
            {
                SkipWhitespace();
                if (Position >= Length)
                {
                    // 表达式需要操作数却提前结束：有未闭合括号时归为括号错误。
                    Fail(ParenDepth > 0 ? Rv32ExprError::UnbalancedParenthesis : Rv32ExprError::UnexpectedToken,
                         static_cast<UInt32>(Length) + 1u);
                    return 0;
                }

                const char ch = Text[Position];
                if (ch == '(')
                {
                    ++Position;
                    ++ParenDepth;
                    const UInt32 value = ParseBinary(1);
                    if (Failed())
                    {
                        return 0;
                    }
                    SkipWhitespace();
                    if (Position >= Length)
                    {
                        Fail(Rv32ExprError::UnbalancedParenthesis, static_cast<UInt32>(Length) + 1u);
                        return 0;
                    }
                    if (Text[Position] != ')')
                    {
                        const char unexpected = Text[Position];
                        Fail(IsRecognizedChar(unexpected) ? Rv32ExprError::UnexpectedToken
                                                          : Rv32ExprError::BadCharacter,
                             Column());
                        return 0;
                    }
                    ++Position;
                    --ParenDepth;
                    return value;
                }
                if (IsDigit(ch))
                {
                    return ParseNumber();
                }
                if (IsIdentifierStart(ch))
                {
                    return ParseVariable();
                }
                if (ch == ')' || IsOperatorChar(ch))
                {
                    FailHere(Rv32ExprError::UnexpectedToken);
                    return 0;
                }
                FailHere(Rv32ExprError::BadCharacter);
                return 0;
            }

            /// <summary>解析一元表达式（可重复负号）。</summary>
            /// <returns>持有该子式结果的寄存器；失败时返回值无意义。</returns>
            UInt32 ParseUnary() noexcept
            {
                if (Failed())
                {
                    return 0;
                }
                ++Depth;
                if (Depth > MaxDepth)
                {
                    FailHere(Rv32ExprError::TooComplex);
                    --Depth;
                    return 0;
                }
                SkipWhitespace();
                if (Peek() == '-')
                {
                    ++Position;
                    const UInt32 operand = ParseUnary();
                    if (!Failed())
                    {
                        Emit(Encoder::Sub(operand, 0, operand));
                    }
                    --Depth;
                    return operand;
                }
                const UInt32 value = ParsePrimary();
                --Depth;
                return value;
            }

            /// <summary>优先级爬升的二元表达式解析。</summary>
            /// <param name="minimumPrecedence">当前允许的最低优先级（1 起）。</param>
            /// <returns>持有该子式结果的寄存器；失败时返回值无意义。</returns>
            UInt32 ParseBinary(UInt32 minimumPrecedence) noexcept
            {
                if (Failed())
                {
                    return 0;
                }
                UInt32 left = ParseUnary();
                if (Failed())
                {
                    return 0;
                }

                for (;;)
                {
                    const SizeType saved = Position;
                    SkipWhitespace();
                    UInt32 length = 0;
                    UInt32 precedence = 0;
                    BinaryOp op = BinaryOp::Add;
                    if (!PeekBinary(length, precedence, op) || precedence < minimumPrecedence)
                    {
                        Position = saved;
                        break;
                    }
                    Position += length;
                    const UInt32 right = ParseBinary(precedence + 1u);
                    if (Failed())
                    {
                        ReleaseTemporary(left);
                        return 0;
                    }
                    EmitBinary(op, left, right);
                    ReleaseTemporary(right);
                    if (Failed())
                    {
                        ReleaseTemporary(left);
                        return 0;
                    }
                }
                return left;
            }
        };
    }  // namespace ExprDetail

    /// <summary>
    /// 把整数表达式编译成 RV32IM 机器码（结果写入 a0）。
    /// </summary>
    /// <param name="text">表达式文本，不要求以 0 结尾。</param>
    /// <param name="length">表达式字节数。</param>
    /// <param name="names">变量名数组，按顺序映射到 x18..x25；可为空（当 nameCount 为 0）。</param>
    /// <param name="nameCount">变量名个数，最多 8 个。</param>
    /// <param name="outWords">输出缓冲区（调用方持有）。</param>
    /// <param name="capacity">输出缓冲区容量（以 32 位字计）。</param>
    /// <param name="outCount">输出：成功时写入的指令条数；失败时为 0。</param>
    /// <param name="errorColumn">可选输出：失败时的 1 基字节列号（无位置信息时为 0）。</param>
    /// <returns>错误码；成功为 <c>Rv32ExprError::None</c>。</returns>
    [[nodiscard]] inline Rv32ExprError CompileExpression(const char* text, SizeType length,
                                                         const char* const* names, UInt32 nameCount,
                                                         UInt32* outWords, SizeType capacity,
                                                         SizeType& outCount,
                                                         UInt32* errorColumn = nullptr) noexcept
    {
        outCount = 0;
        if (errorColumn != nullptr)
        {
            *errorColumn = 0;
        }
        if (text == nullptr)
        {
            return Rv32ExprError::EmptyExpression;
        }
        if (outWords == nullptr)
        {
            return Rv32ExprError::OutputTooSmall;
        }
        if (nameCount > ExprDetail::MaxVariables)
        {
            return Rv32ExprError::TooManyVariables;
        }

        ExprDetail::Compiler compiler;
        compiler.Text = text;
        compiler.Length = length;
        compiler.Names = names;
        compiler.NameCount = names == nullptr ? 0u : nameCount;
        compiler.Output = outWords;
        compiler.Capacity = capacity;

        compiler.SkipWhitespace();
        if (compiler.Position >= compiler.Length)
        {
            return Rv32ExprError::EmptyExpression;
        }

        const UInt32 result = compiler.ParseBinary(1);

        if (!compiler.Failed())
        {
            compiler.SkipWhitespace();
            if (compiler.Position < compiler.Length)
            {
                const char trailing = compiler.Text[compiler.Position];
                if (trailing == ')')
                {
                    compiler.Fail(Rv32ExprError::UnbalancedParenthesis, compiler.Column());
                }
                else if (ExprDetail::IsRecognizedChar(trailing))
                {
                    compiler.Fail(Rv32ExprError::UnexpectedToken, compiler.Column());
                }
                else
                {
                    compiler.Fail(Rv32ExprError::BadCharacter, compiler.Column());
                }
            }
            else
            {
                compiler.Emit(Encoder::Addi(ExprDetail::ResultRegister, result, 0));
            }
        }

        if (compiler.Failed())
        {
            outCount = 0;
            if (errorColumn != nullptr)
            {
                *errorColumn = compiler.ErrorColumn;
            }
            return compiler.Error;
        }

        outCount = compiler.Count;
        return Rv32ExprError::None;
    }

    /// <summary>取表达式编译错误码的稳定名称（用于日志与测试断言）。</summary>
    /// <param name="error">错误码。</param>
    /// <returns>静态字符串。</returns>
    [[nodiscard]] inline const char* Rv32ExprErrorName(Rv32ExprError error) noexcept
    {
        switch (error)
        {
        case Rv32ExprError::None: return "None";
        case Rv32ExprError::EmptyExpression: return "EmptyExpression";
        case Rv32ExprError::BadCharacter: return "BadCharacter";
        case Rv32ExprError::UnexpectedToken: return "UnexpectedToken";
        case Rv32ExprError::UnbalancedParenthesis: return "UnbalancedParenthesis";
        case Rv32ExprError::UnknownVariable: return "UnknownVariable";
        case Rv32ExprError::TooManyVariables: return "TooManyVariables";
        case Rv32ExprError::TooComplex: return "TooComplex";
        default: return "OutputTooSmall";
        }
    }
}  // namespace ASL::Emulation::RiscV
