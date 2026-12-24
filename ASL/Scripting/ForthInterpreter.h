// ============================================================================
//  ASL/Scripting/ForthInterpreter.h
//  Forth 方言解释器：数据栈 + 返回栈 + 字典 + 线程化代码
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  寄存器 VM 用固定寄存器、栈式 VirtualMachine 用操作数栈存字节码，两者的控制流
//  都是"编译好的跳转"。Forth 是**编译期就把控制结构展开成跳转**、运行期靠数据栈
//  传递参数的语言：它既没有局部变量也没有语法树，只有"词"和"栈"。补一块 Forth
//  可以把"编译 → 线程化代码 → 栈机执行"这条链路补齐，也顺带给 CodeDom 的
//  后缀表达式生成提供对拍目标。
//
//  支持的子集
//  --------------------------------------------------------------------------
//    * 整数（可带负号）直接压栈；`\` 行注释与 `( ... )` 块注释；
//    * 定义：`: 名字 ... ;`，定义体内可直接按名字递归；
//    * 控制结构：`if ... else ... then`、`begin ... until`（可嵌套）；
//    * 算术/栈操作/比较/位运算/输出共 30 余个内建词；
//    * 比较结果为 Forth 惯例 -1（真）/ 0（假）。
//
//  设计取舍
//  --------------------------------------------------------------------------
//  * 字典词条与代码都用 List 存，词用下标引用，避免指针在扩容后失效；
//  * 编译期控制栈登记待回填的跳转下标，`: ;` 结束时若控制栈非空即报错，
//    这样"缺 then / 缺 until"能在编译期而不是运行期暴露；
//  * 运行期有调用深度上限与步数上限双重保护。
// ============================================================================
#ifndef ASL_SCRIPTING_FORTHINTERPRETER_H
#define ASL_SCRIPTING_FORTHINTERPRETER_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Scripting
{
    /// <summary>Forth 指令种类。</summary>
    enum class ForthTokenKind : UInt8
    {
        /// <summary>压入立即数。</summary>
        Literal = 0,
        /// <summary>调用字典中的词。</summary>
        Call = 1,
        /// <summary>栈顶为 0 时跳转。</summary>
        JumpIfZero = 2,
        /// <summary>无条件跳转。</summary>
        Jump = 3
    };

    /// <summary>一条线程化指令。</summary>
    struct ForthToken
    {
        /// <summary>种类。</summary>
        ForthTokenKind Kind = ForthTokenKind::Literal;
        /// <summary>立即数（仅 Literal 有效）。</summary>
        Int64 Value = 0;
        /// <summary>跳转目标（仅 Jump/JumpIfZero 有效）。</summary>
        Int32 Target = 0;
        /// <summary>被调用的词下标（仅 Call 有效）。</summary>
        Int32 Word = 0;
    };

    /// <summary>Forth 解释器。</summary>
    class ForthInterpreter final
    {
    public:
        /// <summary>默认步数上限。</summary>
        static constexpr SizeType DefaultStepLimit = 500000;
        /// <summary>默认调用深度上限。</summary>
        static constexpr Int32 MaxCallDepth = 500;

        /// <summary>构造解释器（内建词已装好）。</summary>
        ForthInterpreter() { Clear(); }

        /// <summary>清空字典、栈与输出（内建词重新安装）。</summary>
        void Clear()
        {
            words.Clear();
            stack.Clear();
            callStack.Clear();
            output.Clear();
            steps = 0;
            callDepth = 0;
            InstallBuiltins();
        }

        /// <summary>设置步数上限。</summary>
        /// <param name="limit">上限。</param>
        void SetStepLimit(SizeType limit) noexcept { stepLimit = limit; }

        /// <summary>已执行指令数。</summary>
        /// <returns>步数。</returns>
        [[nodiscard]] SizeType Steps() const noexcept { return steps; }

        /// <summary>输出缓冲（由 . / cr / emit 写入）。</summary>
        /// <returns>输出文本。</returns>
        [[nodiscard]] const String& Output() const noexcept { return output; }

        /// <summary>数据栈。</summary>
        /// <returns>数据栈只读引用。</returns>
        [[nodiscard]] const Collections::List<Int64>& DataStack() const noexcept
        {
            return stack;
        }

        /// <summary>数据栈深度。</summary>
        /// <returns>元素个数。</returns>
        [[nodiscard]] SizeType Depth() const noexcept { return stack.Count(); }

        /// <summary>字典中的词数（含内建）。</summary>
        /// <returns>词数。</returns>
        [[nodiscard]] SizeType WordCount() const noexcept { return words.Count(); }

        /// <summary>编译并执行一段源码。</summary>
        /// <param name="source">源码。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        bool Evaluate(StringView source, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            steps = 0;
            callDepth = 0;
            stack.Clear();
            output.Clear();
            // 每次求值编译进一个临时词，执行完即留在字典里（名字以下划线开头）。
            const Int32 mainWord = AddWord(String("_input"), false, -1);
            if (!Compile(source, mainWord, error)) { return false; }
            return ExecuteWord(mainWord, error);
        }

        /// <summary>只编译不执行（用于检查语法）。</summary>
        /// <param name="source">源码。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>编译成功返回 true。</returns>
        bool Compile(StringView source, String* error = nullptr)
        {
            const Int32 mainWord = AddWord(String("_compile"), false, -1);
            return Compile(source, mainWord, error);
        }

        /// <summary>某个词是否存在。</summary>
        /// <param name="name">词名。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool HasWord(StringView name) const
        {
            Int32 ignored = -1;
            return FindWord(String(name), ignored);
        }

    private:
        /// <summary>内建词编号。</summary>
        enum class ForthBuiltin : Int32
        {
            /// <summary>加法。</summary>
            Add = 0,
            /// <summary>减法。</summary>
            Subtract,
            /// <summary>乘法。</summary>
            Multiply,
            /// <summary>除法（整除，向零取整）。</summary>
            Divide,
            /// <summary>取余。</summary>
            Modulo,
            /// <summary>取负。</summary>
            Negate,
            /// <summary>绝对值。</summary>
            Absolute,
            /// <summary>dup。</summary>
            Dup,
            /// <summary>drop。</summary>
            Drop,
            /// <summary>swap。</summary>
            Swap,
            /// <summary>over。</summary>
            Over,
            /// <summary>rot。</summary>
            Rot,
            /// <summary>nip。</summary>
            Nip,
            /// <summary>2dup。</summary>
            TwoDup,
            /// <summary>2drop。</summary>
            TwoDrop,
            /// <summary>min。</summary>
            Minimum,
            /// <summary>max。</summary>
            Maximum,
            /// <summary>=。</summary>
            Equal,
            /// <summary>&lt;&gt;。</summary>
            NotEqual,
            /// <summary>&lt;。</summary>
            Less,
            /// <summary>&gt;。</summary>
            Greater,
            /// <summary>&lt;=。</summary>
            LessEqual,
            /// <summary>&gt;=。</summary>
            GreaterEqual,
            /// <summary>and。</summary>
            BitAnd,
            /// <summary>or。</summary>
            BitOr,
            /// <summary>xor。</summary>
            BitXor,
            /// <summary>invert。</summary>
            Invert,
            /// <summary>0=。</summary>
            ZeroEqual,
            /// <summary>0&lt;。</summary>
            ZeroLess,
            /// <summary>0&gt;。</summary>
            ZeroGreater,
            /// <summary>.（打印并弹栈）。</summary>
            Print,
            /// <summary>cr。</summary>
            CarriageReturn,
            /// <summary>emit。</summary>
            Emit,
            /// <summary>depth。</summary>
            DepthWord,
            /// <summary>pick。</summary>
            Pick
        };

        /// <summary>字典词条。</summary>
        struct ForthWord
        {
            /// <summary>名字。</summary>
            String Name;
            /// <summary>是否内建词。</summary>
            bool Builtin = false;
            /// <summary>内建词编号；-1 表示用户词。</summary>
            Int32 BuiltinId = -1;
            /// <summary>线程化代码。</summary>
            Collections::List<ForthToken> Code;
        };

        /// <summary>编译期控制栈条目。</summary>
        struct ControlEntry
        {
            /// <summary>待回填的指令下标。</summary>
            Int32 TokenIndex = -1;
            /// <summary>是否为 begin（until 用来回跳）。</summary>
            bool IsBegin = false;
            /// <summary>begin 对应的指令下标。</summary>
            Int32 BeginIndex = -1;
        };

        /// <summary>字典。</summary>
        Collections::List<ForthWord> words;
        /// <summary>数据栈。</summary>
        Collections::List<Int64> stack;
        /// <summary>返回栈（调用痕迹，便于诊断）。</summary>
        Collections::List<Int32> callStack;
        /// <summary>输出缓冲。</summary>
        String output;
        /// <summary>已执行步数。</summary>
        SizeType steps = 0;
        /// <summary>步数上限。</summary>
        SizeType stepLimit = DefaultStepLimit;
        /// <summary>当前调用深度。</summary>
        Int32 callDepth = 0;

        /// <summary>追加一个词，返回下标。</summary>
        /// <param name="name">名字。</param>
        /// <param name="builtin">是否内建。</param>
        /// <param name="builtinId">内建编号。</param>
        /// <returns>词下标。</returns>
        Int32 AddWord(const String& name, bool builtin, Int32 builtinId)
        {
            ForthWord word;
            word.Name = name;
            word.Builtin = builtin;
            word.BuiltinId = builtinId;
            words.PushBack(std::move(word));
            return static_cast<Int32>(words.Count()) - 1;
        }

        /// <summary>按名字查词（后定义的优先）。</summary>
        /// <param name="name">名字。</param>
        /// <param name="index">输出下标。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] bool FindWord(const String& name, Int32& index) const
        {
            for (SizeType cursor = words.Count(); cursor > 0; --cursor)
            {
                if (words[cursor - 1].Name == name)
                {
                    index = static_cast<Int32>(cursor) - 1;
                    return true;
                }
            }
            return false;
        }

        /// <summary>设置错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">说明。</param>
        static void SetError(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
        }

        /// <summary>设置带名字的错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="prefix">前缀。</param>
        /// <param name="name">词名。</param>
        static void SetNamedError(String* error, const char* prefix, const String& name)
        {
            if (error == nullptr) { return; }
            String text(prefix);
            text.Append(name);
            *error = std::move(text);
        }

        /// <summary>追加十进制整数。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="value">数值。</param>
        static void AppendInt(String& text, Int64 value)
        {
            if (value < 0)
            {
                text.PushBack('-');
                value = -value;
            }
            char buffer[24];
            SizeType length = 0;
            do
            {
                buffer[length++] = static_cast<char>('0' + value % 10);
                value /= 10;
            } while (value != 0 && length < 24);
            while (length > 0) { text.PushBack(buffer[--length]); }
        }

        /// <summary>解析十进制整数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="value">输出数值。</param>
        /// <returns>成功返回 true。</returns>
        static bool TryParseInt(StringView text, Int64& value)
        {
            const StringView trimmed = text.Trim();
            if (trimmed.IsEmpty()) { return false; }
            SizeType position = 0;
            bool negative = false;
            if (trimmed.Data()[0] == '-' || trimmed.Data()[0] == '+')
            {
                negative = trimmed.Data()[0] == '-';
                ++position;
            }
            if (position >= trimmed.Length()) { return false; }
            Int64 result = 0;
            for (; position < trimmed.Length(); ++position)
            {
                const char c = trimmed.Data()[position];
                if (c < '0' || c > '9') { return false; }
                result = result * 10 + (c - '0');
            }
            value = negative ? -result : result;
            return true;
        }

        /// <summary>把源码切成词元（去掉注释）。</summary>
        /// <param name="source">源码。</param>
        /// <param name="tokens">输出词元。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        static bool Tokenize(StringView source, Collections::List<String>& tokens,
                             String* error)
        {
            SizeType position = 0;
            bool inParen = false;
            const SizeType sourceLength = source.Length();
            while (position < sourceLength)
            {
                const char c = source.Data()[position];
                if (inParen)
                {
                    if (c == ')') { inParen = false; }
                    ++position;
                    continue;
                }
                if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
                {
                    ++position;
                    continue;
                }
                if (c == '(')
                {
                    inParen = true;
                    ++position;
                    continue;
                }
                if (c == '\\')
                {
                    while (position < source.Length() && source.Data()[position] != '\n')
                    {
                        ++position;
                    }
                    continue;
                }
                SizeType start = position;
                while (position < source.Length())
                {
                    const char ch = source.Data()[position];
                    if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == '(' ||
                        ch == '\\')
                    {
                        break;
                    }
                    ++position;
                }
                tokens.PushBack(String(source.Data() + start, position - start));
            }
            if (inParen)
            {
                SetError(error, "块注释未闭合");
                return false;
            }
            return true;
        }

        /// <summary>编译源码到指定词的代码尾部。</summary>
        /// <param name="source">源码。</param>
        /// <param name="mainWord">目标词下标。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        bool Compile(StringView source, Int32 mainWord, String* error)
        {
            Collections::List<String> tokens;
            if (!Tokenize(source, tokens, error)) { return false; }
            Int32 target = mainWord;
            bool defining = false;
            Collections::List<ControlEntry> controls;
            for (SizeType index = 0; index < tokens.Count(); ++index)
            {
                const String& token = tokens[index];
                if (token == String(":"))
                {
                    if (defining)
                    {
                        SetError(error, "不允许嵌套定义");
                        return false;
                    }
                    if (index + 1 >= tokens.Count())
                    {
                        SetError(error, "定义缺少名字");
                        return false;
                    }
                    const String name = tokens[index + 1];
                    if (name == String(":"))
                    {
                        SetError(error, "定义缺少名字");
                        return false;
                    }
                    target = AddWord(name, false, -1);
                    defining = true;
                    controls.Clear();
                    ++index;
                    continue;
                }
                if (token == String(";"))
                {
                    if (!defining)
                    {
                        SetError(error, "多余的 ;");
                        return false;
                    }
                    if (!controls.IsEmpty())
                    {
                        SetError(error, "定义缺少 then 或 until");
                        return false;
                    }
                    target = mainWord;
                    defining = false;
                    continue;
                }
                Collections::List<ForthToken>& code = words[static_cast<SizeType>(target)].Code;
                if (token == String("if"))
                {
                    ForthToken instruction;
                    instruction.Kind = ForthTokenKind::JumpIfZero;
                    instruction.Target = -1;
                    code.PushBack(instruction);
                    ControlEntry entry;
                    entry.TokenIndex = static_cast<Int32>(code.Count()) - 1;
                    controls.PushBack(entry);
                    continue;
                }
                if (token == String("else"))
                {
                    if (controls.IsEmpty() || controls[controls.Count() - 1].IsBegin)
                    {
                        SetError(error, "else 没有对应的 if");
                        return false;
                    }
                    ForthToken jump;
                    jump.Kind = ForthTokenKind::Jump;
                    jump.Target = -1;
                    code.PushBack(jump);
                    const Int32 jumpIndex = static_cast<Int32>(code.Count()) - 1;
                    // 回填 if：条件为假时跳到 jump 之后
                    code[static_cast<SizeType>(controls[controls.Count() - 1].TokenIndex)]
                        .Target = jumpIndex + 1;
                    controls[controls.Count() - 1].TokenIndex = jumpIndex;
                    continue;
                }
                if (token == String("then"))
                {
                    if (controls.IsEmpty() || controls[controls.Count() - 1].IsBegin)
                    {
                        SetError(error, "then 没有对应的 if");
                        return false;
                    }
                    code[static_cast<SizeType>(controls[controls.Count() - 1].TokenIndex)]
                        .Target = static_cast<Int32>(code.Count());
                    controls.PopBack();
                    continue;
                }
                if (token == String("begin"))
                {
                    ControlEntry entry;
                    entry.IsBegin = true;
                    entry.BeginIndex = static_cast<Int32>(code.Count());
                    controls.PushBack(entry);
                    continue;
                }
                if (token == String("until"))
                {
                    if (controls.IsEmpty() || !controls[controls.Count() - 1].IsBegin)
                    {
                        SetError(error, "until 没有对应的 begin");
                        return false;
                    }
                    ForthToken jump;
                    jump.Kind = ForthTokenKind::JumpIfZero;
                    jump.Target = controls[controls.Count() - 1].BeginIndex;
                    code.PushBack(jump);
                    controls.PopBack();
                    continue;
                }
                if (token == String("recurse"))
                {
                    ForthToken call;
                    call.Kind = ForthTokenKind::Call;
                    call.Word = target;
                    code.PushBack(call);
                    continue;
                }
                Int64 literal = 0;
                if (TryParseInt(StringView(token), literal))
                {
                    ForthToken instruction;
                    instruction.Kind = ForthTokenKind::Literal;
                    instruction.Value = literal;
                    code.PushBack(instruction);
                    continue;
                }
                Int32 wordIndex = -1;
                if (!FindWord(token, wordIndex))
                {
                    SetNamedError(error, "未定义的词：", token);
                    return false;
                }
                ForthToken call;
                call.Kind = ForthTokenKind::Call;
                call.Word = wordIndex;
                code.PushBack(call);
            }
            if (defining)
            {
                SetError(error, "定义缺少 ;");
                return false;
            }
            return true;
        }

        /// <summary>压栈。</summary>
        /// <param name="value">数值。</param>
        void Push(Int64 value) { stack.PushBack(value); }

        /// <summary>弹栈（调用方需先检查深度）。</summary>
        /// <returns>栈顶。</returns>
        Int64 PopUnchecked()
        {
            const Int64 value = stack[stack.Count() - 1];
            stack.PopBack();
            return value;
        }

        /// <summary>弹栈，栈空时报错。</summary>
        /// <param name="value">输出数值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        bool Pop(Int64& value, String* error)
        {
            if (stack.IsEmpty())
            {
                SetError(error, "栈下溢");
                return false;
            }
            value = PopUnchecked();
            return true;
        }

        /// <summary>执行一个词。</summary>
        /// <param name="wordIndex">词下标。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        bool ExecuteWord(Int32 wordIndex, String* error)
        {
            if (++callDepth > MaxCallDepth)
            {
                SetError(error, "递归过深");
                --callDepth;
                return false;
            }
            if (words[static_cast<SizeType>(wordIndex)].Builtin)
            {
                const bool ok = ExecuteBuiltin(
                    static_cast<ForthBuiltin>(words[static_cast<SizeType>(wordIndex)].BuiltinId),
                    error);
                --callDepth;
                return ok;
            }
            const SizeType codeSize = words[static_cast<SizeType>(wordIndex)].Code.Count();
            callStack.PushBack(wordIndex);
            SizeType ip = 0;
            bool ok = true;
            while (ip < codeSize)
            {
                if (++steps > stepLimit)
                {
                    SetError(error, "超出步数上限");
                    ok = false;
                    break;
                }
                const ForthToken instruction =
                    words[static_cast<SizeType>(wordIndex)].Code[ip];
                switch (instruction.Kind)
                {
                    case ForthTokenKind::Literal:
                        Push(instruction.Value);
                        ++ip;
                        break;
                    case ForthTokenKind::Jump:
                        ip = static_cast<SizeType>(instruction.Target);
                        break;
                    case ForthTokenKind::JumpIfZero:
                    {
                        Int64 flag = 0;
                        if (!Pop(flag, error)) { ok = false; break; }
                        if (flag == 0) { ip = static_cast<SizeType>(instruction.Target); }
                        else { ++ip; }
                        break;
                    }
                    default:
                        if (!ExecuteWord(instruction.Word, error)) { ok = false; }
                        else { ++ip; }
                        break;
                }
                if (!ok) { break; }
            }
            callStack.PopBack();
            --callDepth;
            return ok;
        }

        /// <summary>执行内建词。</summary>
        /// <param name="id">编号。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        bool ExecuteBuiltin(ForthBuiltin id, String* error)
        {
            switch (id)
            {
                case ForthBuiltin::Add:
                case ForthBuiltin::Subtract:
                case ForthBuiltin::Multiply:
                case ForthBuiltin::Divide:
                case ForthBuiltin::Modulo:
                case ForthBuiltin::Minimum:
                case ForthBuiltin::Maximum:
                case ForthBuiltin::Equal:
                case ForthBuiltin::NotEqual:
                case ForthBuiltin::Less:
                case ForthBuiltin::Greater:
                case ForthBuiltin::LessEqual:
                case ForthBuiltin::GreaterEqual:
                case ForthBuiltin::BitAnd:
                case ForthBuiltin::BitOr:
                case ForthBuiltin::BitXor:
                {
                    if (stack.Count() < 2)
                    {
                        SetError(error, "栈下溢");
                        return false;
                    }
                    const Int64 right = PopUnchecked();
                    const Int64 left = PopUnchecked();
                    switch (id)
                    {
                        case ForthBuiltin::Add: Push(left + right); break;
                        case ForthBuiltin::Subtract: Push(left - right); break;
                        case ForthBuiltin::Multiply: Push(left * right); break;
                        case ForthBuiltin::Divide:
                            if (right == 0)
                            {
                                SetError(error, "除数为零");
                                return false;
                            }
                            Push(left / right);
                            break;
                        case ForthBuiltin::Modulo:
                            if (right == 0)
                            {
                                SetError(error, "除数为零");
                                return false;
                            }
                            Push(left % right);
                            break;
                        case ForthBuiltin::Minimum: Push(left < right ? left : right); break;
                        case ForthBuiltin::Maximum: Push(left > right ? left : right); break;
                        case ForthBuiltin::Equal: Push(left == right ? -1 : 0); break;
                        case ForthBuiltin::NotEqual: Push(left != right ? -1 : 0); break;
                        case ForthBuiltin::Less: Push(left < right ? -1 : 0); break;
                        case ForthBuiltin::Greater: Push(left > right ? -1 : 0); break;
                        case ForthBuiltin::LessEqual: Push(left <= right ? -1 : 0); break;
                        case ForthBuiltin::GreaterEqual: Push(left >= right ? -1 : 0); break;
                        case ForthBuiltin::BitAnd: Push(left & right); break;
                        case ForthBuiltin::BitOr: Push(left | right); break;
                        default: Push(left ^ right); break;
                    }
                    return true;
                }
                case ForthBuiltin::Negate:
                case ForthBuiltin::Absolute:
                case ForthBuiltin::Invert:
                case ForthBuiltin::ZeroEqual:
                case ForthBuiltin::ZeroLess:
                case ForthBuiltin::ZeroGreater:
                {
                    Int64 value = 0;
                    if (!Pop(value, error)) { return false; }
                    switch (id)
                    {
                        case ForthBuiltin::Negate: Push(-value); break;
                        case ForthBuiltin::Absolute: Push(value < 0 ? -value : value); break;
                        case ForthBuiltin::Invert: Push(~value); break;
                        case ForthBuiltin::ZeroEqual: Push(value == 0 ? -1 : 0); break;
                        case ForthBuiltin::ZeroLess: Push(value < 0 ? -1 : 0); break;
                        default: Push(value > 0 ? -1 : 0); break;
                    }
                    return true;
                }
                case ForthBuiltin::Dup:
                    if (stack.IsEmpty())
                    {
                        SetError(error, "栈下溢");
                        return false;
                    }
                    Push(stack[stack.Count() - 1]);
                    return true;
                case ForthBuiltin::Drop:
                {
                    Int64 ignored = 0;
                    return Pop(ignored, error);
                }
                case ForthBuiltin::Swap:
                {
                    if (stack.Count() < 2)
                    {
                        SetError(error, "栈下溢");
                        return false;
                    }
                    const Int64 top = PopUnchecked();
                    const Int64 second = PopUnchecked();
                    Push(top);
                    Push(second);
                    return true;
                }
                case ForthBuiltin::Over:
                {
                    if (stack.Count() < 2)
                    {
                        SetError(error, "栈下溢");
                        return false;
                    }
                    Push(stack[stack.Count() - 2]);
                    return true;
                }
                case ForthBuiltin::Rot:
                {
                    if (stack.Count() < 3)
                    {
                        SetError(error, "栈下溢");
                        return false;
                    }
                    const Int64 third = PopUnchecked();
                    const Int64 second = PopUnchecked();
                    const Int64 first = PopUnchecked();
                    Push(second);
                    Push(third);
                    Push(first);
                    return true;
                }
                case ForthBuiltin::Nip:
                {
                    if (stack.Count() < 2)
                    {
                        SetError(error, "栈下溢");
                        return false;
                    }
                    const Int64 top = PopUnchecked();
                    (void)PopUnchecked();
                    Push(top);
                    return true;
                }
                case ForthBuiltin::TwoDup:
                {
                    if (stack.Count() < 2)
                    {
                        SetError(error, "栈下溢");
                        return false;
                    }
                    const Int64 first = stack[stack.Count() - 2];
                    const Int64 second = stack[stack.Count() - 1];
                    Push(first);
                    Push(second);
                    return true;
                }
                case ForthBuiltin::TwoDrop:
                {
                    if (stack.Count() < 2)
                    {
                        SetError(error, "栈下溢");
                        return false;
                    }
                    (void)PopUnchecked();
                    (void)PopUnchecked();
                    return true;
                }
                case ForthBuiltin::Print:
                {
                    Int64 value = 0;
                    if (!Pop(value, error)) { return false; }
                    AppendInt(output, value);
                    output.PushBack(' ');
                    return true;
                }
                case ForthBuiltin::CarriageReturn:
                    output.PushBack('\n');
                    return true;
                case ForthBuiltin::Emit:
                {
                    Int64 value = 0;
                    if (!Pop(value, error)) { return false; }
                    output.PushBack(static_cast<char>(value & 0xFF));
                    return true;
                }
                case ForthBuiltin::DepthWord:
                    Push(static_cast<Int64>(stack.Count()));
                    return true;
                case ForthBuiltin::Pick:
                {
                    Int64 depth = 0;
                    if (!Pop(depth, error)) { return false; }
                    if (depth < 0 || static_cast<SizeType>(depth) >= stack.Count())
                    {
                        SetError(error, "pick 下标越界");
                        return false;
                    }
                    Push(stack[stack.Count() - 1 - static_cast<SizeType>(depth)]);
                    return true;
                }
                default:
                    SetError(error, "未实现的内建词");
                    return false;
            }
        }

        /// <summary>安装内建词。</summary>
        void InstallBuiltins()
        {
            struct Entry
            {
                const char* Name;
                ForthBuiltin Id;
            };
            static const Entry table[] = {
                {"+", ForthBuiltin::Add},
                {"-", ForthBuiltin::Subtract},
                {"*", ForthBuiltin::Multiply},
                {"/", ForthBuiltin::Divide},
                {"mod", ForthBuiltin::Modulo},
                {"negate", ForthBuiltin::Negate},
                {"abs", ForthBuiltin::Absolute},
                {"dup", ForthBuiltin::Dup},
                {"drop", ForthBuiltin::Drop},
                {"swap", ForthBuiltin::Swap},
                {"over", ForthBuiltin::Over},
                {"rot", ForthBuiltin::Rot},
                {"nip", ForthBuiltin::Nip},
                {"2dup", ForthBuiltin::TwoDup},
                {"2drop", ForthBuiltin::TwoDrop},
                {"min", ForthBuiltin::Minimum},
                {"max", ForthBuiltin::Maximum},
                {"=", ForthBuiltin::Equal},
                {"<>", ForthBuiltin::NotEqual},
                {"<", ForthBuiltin::Less},
                {">", ForthBuiltin::Greater},
                {"<=", ForthBuiltin::LessEqual},
                {">=", ForthBuiltin::GreaterEqual},
                {"and", ForthBuiltin::BitAnd},
                {"or", ForthBuiltin::BitOr},
                {"xor", ForthBuiltin::BitXor},
                {"invert", ForthBuiltin::Invert},
                {"0=", ForthBuiltin::ZeroEqual},
                {"0<", ForthBuiltin::ZeroLess},
                {"0>", ForthBuiltin::ZeroGreater},
                {".", ForthBuiltin::Print},
                {"cr", ForthBuiltin::CarriageReturn},
                {"emit", ForthBuiltin::Emit},
                {"depth", ForthBuiltin::DepthWord},
                {"pick", ForthBuiltin::Pick}
            };
            const SizeType count = sizeof(table) / sizeof(table[0]);
            for (SizeType index = 0; index < count; ++index)
            {
                AddWord(String(table[index].Name), true,
                        static_cast<Int32>(table[index].Id));
            }
        }
    };
}  // namespace ASL::Scripting

#endif  // ASL_SCRIPTING_FORTHINTERPRETER_H
