// ============================================================================
//  ASL/Scripting/SchemeInterpreter.h
//  Scheme（Lisp 方言）解释器：词法 → 语法树（S 表达式）→ 求值三段式
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Scripting/ 下已有寄存器 VM（三地址机器码）、栈式 VirtualMachine（字节码）、
//  JS/Lua 前端与 Brainfuck。它们都要求先把源码翻译成某种中间表示。Lisp 家族的
//  特点是**源码即语法树**：解析产物直接就是要被求值的数据结构。补一块 Scheme
//  解释器，可以覆盖"递归求值 + 词法作用域闭包"这条完全不同的执行路径，同时给
//  CodeDom 的表达式求值提供可对拍的最小实现。
//
//  支持的语法
//  --------------------------------------------------------------------------
//    * 数值（整数/小数/科学计数）、字符串（含 \n \t \\ \" 转义）、#t / #f、
//      符号、点对（只读：ToText 会打印 (a . b)）；
//    * 特殊形式：quote / if / define（含 `(define (f x) ...)` 语法糖）/ set! /
//      lambda / let / begin / and / or / cond；
//    * 内建函数：算术、比较、表操作、类型谓词、eq?/equal?、display/newline、
//      string-append/string-length、apply。
//
//  设计取舍
//  --------------------------------------------------------------------------
//  * 不使用 GC：所有值放在解释器内部的 arena（List）里，用 Int32 句柄引用，
//    句柄 -1 表示错误/无效；一次运行的解释器生命周期内不回收，适合批处理与对拍；
//  * 环境用索引链（父环境 + 绑定表），闭包捕获的是环境索引而不是指针，
//    因此 arena 扩容不会让闭包失效；
//  * 步数上限 + 递归深度上限双保护：既挡住死循环，也挡住深递归爆栈。
// ============================================================================
#ifndef ASL_SCRIPTING_SCHEMEINTERPRETER_H
#define ASL_SCRIPTING_SCHEMEINTERPRETER_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <utility>

namespace ASL::Scripting
{
    /// <summary>Scheme 值的种类。</summary>
    enum class SchemeKind : UInt8
    {
        /// <summary>空表 ()。</summary>
        Nil = 0,
        /// <summary>布尔值 #t / #f。</summary>
        Boolean = 1,
        /// <summary>数值（统一用双精度表示）。</summary>
        Number = 2,
        /// <summary>字符串。</summary>
        String = 3,
        /// <summary>符号（未求值的名字）。</summary>
        Symbol = 4,
        /// <summary>序对（表的基本单元）。</summary>
        Pair = 5,
        /// <summary>内建函数。</summary>
        Builtin = 6,
        /// <summary>用户闭包。</summary>
        Lambda = 7
    };

    /// <summary>一个 Scheme 值（arena 节点）。</summary>
    struct SchemeValue
    {
        /// <summary>种类。</summary>
        SchemeKind Kind = SchemeKind::Nil;
        /// <summary>布尔值（仅 Boolean 有效）。</summary>
        bool Boolean = false;
        /// <summary>数值（仅 Number 有效）。</summary>
        double Number = 0.0;
        /// <summary>符号名或字符串内容。</summary>
        String Text;
        /// <summary>序对下标（仅 Pair 有效）。</summary>
        Int32 PairIndex = -1;
        /// <summary>内建函数编号（仅 Builtin 有效）。</summary>
        Int32 BuiltinIndex = -1;
        /// <summary>闭包下标（仅 Lambda 有效）。</summary>
        Int32 LambdaIndex = -1;
    };

    /// <summary>Scheme 解释器。</summary>
    class SchemeInterpreter final
    {
    public:
        /// <summary>默认步数上限。</summary>
        static constexpr SizeType DefaultStepLimit = 200000;
        /// <summary>默认递归深度上限。</summary>
        static constexpr Int32 MaxDepth = 400;

        /// <summary>构造空解释器（全局环境与内建函数已就绪）。</summary>
        SchemeInterpreter() { Clear(); }

        /// <summary>重置 arena、全局环境与输出。</summary>
        void Clear()
        {
            values.Clear();
            cells.Clear();
            lambdas.Clear();
            environments.Clear();
            symbolNames.Clear();
            output.Clear();
            steps = 0;
            depth = 0;
            globalEnv = MakeEnvironment(-1);
            InstallBuiltins();
        }

        /// <summary>设置步数上限。</summary>
        /// <param name="limit">上限；0 表示立即失败。</param>
        void SetStepLimit(SizeType limit) noexcept { stepLimit = limit; }

        /// <summary>已执行步数。</summary>
        /// <returns>步数。</returns>
        [[nodiscard]] SizeType Steps() const noexcept { return steps; }

        /// <summary>被 display / newline 写入的输出。</summary>
        /// <returns>输出文本。</returns>
        [[nodiscard]] const String& Output() const noexcept { return output; }

        /// <summary>构造空表值。</summary>
        /// <returns>值句柄。</returns>
        Int32 MakeNil() { return PushValue(SchemeKind::Nil); }

        /// <summary>构造布尔值。</summary>
        /// <param name="value">取值。</param>
        /// <returns>值句柄。</returns>
        Int32 MakeBoolean(bool value)
        {
            SchemeValue node;
            node.Kind = SchemeKind::Boolean;
            node.Boolean = value;
            values.PushBack(std::move(node));
            return static_cast<Int32>(values.Count()) - 1;
        }

        /// <summary>构造数值。</summary>
        /// <param name="value">数值。</param>
        /// <returns>值句柄。</returns>
        Int32 MakeNumber(double value)
        {
            SchemeValue node;
            node.Kind = SchemeKind::Number;
            node.Number = value;
            values.PushBack(std::move(node));
            return static_cast<Int32>(values.Count()) - 1;
        }

        /// <summary>构造字符串。</summary>
        /// <param name="text">内容。</param>
        /// <returns>值句柄。</returns>
        Int32 MakeString(const String& text)
        {
            SchemeValue node;
            node.Kind = SchemeKind::String;
            node.Text = text;
            values.PushBack(std::move(node));
            return static_cast<Int32>(values.Count()) - 1;
        }

        /// <summary>构造/复用符号（同名字符串返回同一句柄，保证 eq? 语义）。</summary>
        /// <param name="name">符号名。</param>
        /// <returns>值句柄。</returns>
        Int32 Intern(StringView name)
        {
            const String key(name);
            for (SizeType index = 0; index < symbolNames.Count(); ++index)
            {
                if (symbolNames[index] == key)
                {
                    return symbolHandles[index];
                }
            }
            SchemeValue node;
            node.Kind = SchemeKind::Symbol;
            node.Text = key;
            values.PushBack(std::move(node));
            const Int32 handle = static_cast<Int32>(values.Count()) - 1;
            symbolNames.PushBack(key);
            symbolHandles.PushBack(handle);
            return handle;
        }

        /// <summary>构造序对。</summary>
        /// <param name="head">head 值句柄。</param>
        /// <param name="tail">tail 值句柄。</param>
        /// <returns>值句柄。</returns>
        Int32 Cons(Int32 head, Int32 tail)
        {
            SchemeCell cell;
            cell.Head = head;
            cell.Tail = tail;
            cells.PushBack(cell);
            SchemeValue node;
            node.Kind = SchemeKind::Pair;
            node.PairIndex = static_cast<Int32>(cells.Count()) - 1;
            values.PushBack(std::move(node));
            return static_cast<Int32>(values.Count()) - 1;
        }

        /// <summary>查询值种类。</summary>
        /// <param name="value">值句柄。</param>
        /// <returns>种类；句柄非法时返回 Nil。</returns>
        [[nodiscard]] SchemeKind KindOf(Int32 value) const
        {
            if (!IsValidHandle(value)) { return SchemeKind::Nil; }
            return values[static_cast<SizeType>(value)].Kind;
        }

        /// <summary>读数值。</summary>
        /// <param name="value">值句柄。</param>
        /// <returns>数值；类型不符返回 0。</returns>
        [[nodiscard]] double NumberValue(Int32 value) const
        {
            if (!IsValidHandle(value)) { return 0.0; }
            const SchemeValue& node = values[static_cast<SizeType>(value)];
            return node.Kind == SchemeKind::Number ? node.Number : 0.0;
        }

        /// <summary>求值一段源码（可含多个顶层表达式，按顺序求值，返回最后一个）。</summary>
        /// <param name="source">源码。</param>
        /// <param name="error">可选错误说明（含行号）。</param>
        /// <returns>成功返回 true；失败时 <paramref name="error"/> 给出原因。</returns>
        bool Evaluate(StringView source, String* error = nullptr)
        {
            Int32 ignored = -1;
            return EvaluateCore(source, ignored, error);
        }

        /// <summary>求值源码并返回最后一个表达式的值句柄。</summary>
        /// <param name="source">源码。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>值句柄；失败返回 -1。</returns>
        Int32 EvaluateValue(StringView source, String* error = nullptr)
        {
            Int32 result = -1;
            if (!EvaluateCore(source, result, error)) { return -1; }
            return result;
        }

        /// <summary>求值源码并要求结果为数值。</summary>
        /// <param name="source">源码。</param>
        /// <param name="value">输出数值。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        bool EvaluateNumber(StringView source, double& value, String* error = nullptr)
        {
            const Int32 result = EvaluateValue(source, error);
            if (result < 0) { return false; }
            if (KindOf(result) != SchemeKind::Number)
            {
                SetError(error, "结果不是数值");
                return false;
            }
            value = NumberValue(result);
            return true;
        }

        /// <summary>把值打印成 Scheme 文本形式。</summary>
        /// <param name="value">值句柄。</param>
        /// <returns>文本；句柄非法时返回占位文本 #invalid。</returns>
        [[nodiscard]] String ToText(Int32 value) const
        {
            if (!IsValidHandle(value)) { return String("#<invalid>"); }
            String text;
            AppendValue(text, value, 0);
            return text;
        }

    private:
        /// <summary>序对单元。</summary>
        struct SchemeCell
        {
            /// <summary>head 句柄。</summary>
            Int32 Head = -1;
            /// <summary>tail 句柄。</summary>
            Int32 Tail = -1;
        };

        /// <summary>闭包。</summary>
        struct SchemeClosure
        {
            /// <summary>形参符号句柄。</summary>
            Collections::List<Int32> Parameters;
            /// <summary>函数体表达式。</summary>
            Collections::List<Int32> Body;
            /// <summary>定义时捕获的环境索引。</summary>
            Int32 Environment = -1;
            /// <summary>可选名字（define 语法糖填写的符号句柄）。</summary>
            Int32 Name = -1;
        };

        /// <summary>环境中的一条绑定。</summary>
        struct SchemeBinding
        {
            /// <summary>符号句柄。</summary>
            Int32 Symbol = -1;
            /// <summary>值句柄。</summary>
            Int32 Value = -1;
        };

        /// <summary>词法环境。</summary>
        struct SchemeEnvironment
        {
            /// <summary>父环境索引；-1 表示顶层。</summary>
            Int32 Parent = -1;
            /// <summary>绑定表。</summary>
            Collections::List<SchemeBinding> Bindings;
        };

        /// <summary>内建函数编号。</summary>
        enum class SchemeBuiltin : Int32
        {
            /// <summary>加法。</summary>
            Add = 0,
            /// <summary>减法。</summary>
            Subtract,
            /// <summary>乘法。</summary>
            Multiply,
            /// <summary>除法。</summary>
            Divide,
            /// <summary>取余。</summary>
            Modulo,
            /// <summary>绝对值。</summary>
            Absolute,
            /// <summary>最小值。</summary>
            Minimum,
            /// <summary>最大值。</summary>
            Maximum,
            /// <summary>数值相等。</summary>
            NumberEqual,
            /// <summary>小于。</summary>
            Less,
            /// <summary>大于。</summary>
            Greater,
            /// <summary>小于等于。</summary>
            LessEqual,
            /// <summary>大于等于。</summary>
            GreaterEqual,
            /// <summary>car。</summary>
            Car,
            /// <summary>cdr。</summary>
            Cdr,
            /// <summary>cons。</summary>
            Cons,
            /// <summary>list。</summary>
            ListMake,
            /// <summary>length。</summary>
            Length,
            /// <summary>append。</summary>
            Append,
            /// <summary>reverse。</summary>
            Reverse,
            /// <summary>list-ref。</summary>
            ListRef,
            /// <summary>null?。</summary>
            IsNull,
            /// <summary>pair?。</summary>
            IsPair,
            /// <summary>number?。</summary>
            IsNumber,
            /// <summary>symbol?。</summary>
            IsSymbol,
            /// <summary>string?。</summary>
            IsString,
            /// <summary>boolean?。</summary>
            IsBoolean,
            /// <summary>not。</summary>
            Not,
            /// <summary>display。</summary>
            Display,
            /// <summary>newline。</summary>
            Newline,
            /// <summary>string-append。</summary>
            StringAppend,
            /// <summary>string-length。</summary>
            StringLength,
            /// <summary>eq?。</summary>
            Eq,
            /// <summary>equal?。</summary>
            Equal,
            /// <summary>apply。</summary>
            Apply
        };

        /// <summary>特殊形式编号。</summary>
        enum class SpecialForm : UInt8
        {
            /// <summary>不是特殊形式。</summary>
            None = 0,
            /// <summary>quote。</summary>
            Quote,
            /// <summary>if。</summary>
            If,
            /// <summary>define。</summary>
            Define,
            /// <summary>set!。</summary>
            Set,
            /// <summary>lambda。</summary>
            Lambda,
            /// <summary>let。</summary>
            Let,
            /// <summary>begin。</summary>
            Begin,
            /// <summary>and。</summary>
            And,
            /// <summary>or。</summary>
            Or,
            /// <summary>cond。</summary>
            Cond
        };

        /// <summary>内建函数登记项。</summary>
        struct BuiltinEntry
        {
            /// <summary>名字。</summary>
            const char* Name;
            /// <summary>最少实参个数。</summary>
            Int32 MinArguments;
            /// <summary>最多实参个数；-1 表示不限。</summary>
            Int32 MaxArguments;
            /// <summary>编号。</summary>
            SchemeBuiltin Id;
        };

        /// <summary>源码游标。</summary>
        struct Parser
        {
            /// <summary>源码。</summary>
            StringView Text;
            /// <summary>当前位置。</summary>
            SizeType Position = 0;
            /// <summary>当前行号（从 1 开始）。</summary>
            Int32 Line = 1;
            /// <summary>错误输出。</summary>
            String* Error = nullptr;
        };

        /// <summary>记号种类。</summary>
        enum class TokenKind : UInt8
        {
            /// <summary>源码结束。</summary>
            End = 0,
            /// <summary>左括号。</summary>
            LeftParen,
            /// <summary>右括号。</summary>
            RightParen,
            /// <summary>单引号（quote 糖）。</summary>
            Quote,
            /// <summary>原子（数值/布尔/符号）。</summary>
            Atom,
            /// <summary>字符串字面量。</summary>
            Literal
        };

        /// <summary>一个记号。</summary>
        struct Token
        {
            /// <summary>种类。</summary>
            TokenKind Kind = TokenKind::End;
            /// <summary>文本（字符串字面量已解转义）。</summary>
            String Text;
            /// <summary>行号。</summary>
            Int32 Line = 1;
        };

        /// <summary>arena：所有值。</summary>
        Collections::List<SchemeValue> values;
        /// <summary>arena：序对单元。</summary>
        Collections::List<SchemeCell> cells;
        /// <summary>arena：闭包。</summary>
        Collections::List<SchemeClosure> lambdas;
        /// <summary>arena：词法环境。</summary>
        Collections::List<SchemeEnvironment> environments;
        /// <summary>符号表（名字）。</summary>
        Collections::List<String> symbolNames;
        /// <summary>符号表（句柄）。</summary>
        Collections::List<Int32> symbolHandles;
        /// <summary>display/newline 输出。</summary>
        String output;
        /// <summary>已执行步数。</summary>
        SizeType steps = 0;
        /// <summary>步数上限。</summary>
        SizeType stepLimit = DefaultStepLimit;
        /// <summary>当前递归深度。</summary>
        Int32 depth = 0;
        /// <summary>全局环境索引。</summary>
        Int32 globalEnv = -1;

        /// <summary>句柄是否落在 arena 内。</summary>
        /// <param name="value">句柄。</param>
        /// <returns>有效返回 true。</returns>
        [[nodiscard]] bool IsValidHandle(Int32 value) const noexcept
        {
            return value >= 0 && static_cast<SizeType>(value) < values.Count();
        }

        /// <summary>压入一个空值节点。</summary>
        /// <param name="kind">种类。</param>
        /// <returns>句柄。</returns>
        Int32 PushValue(SchemeKind kind)
        {
            SchemeValue node;
            node.Kind = kind;
            values.PushBack(std::move(node));
            return static_cast<Int32>(values.Count()) - 1;
        }

        /// <summary>取值的只读引用（调用方必须保证句柄有效且不跨 Push 使用）。</summary>
        /// <param name="value">句柄。</param>
        /// <returns>引用。</returns>
        [[nodiscard]] const SchemeValue& Node(Int32 value) const
        {
            return values[static_cast<SizeType>(value)];
        }

        /// <summary>取 head（非序对返回 -1）。</summary>
        /// <param name="value">句柄。</param>
        /// <returns>head 句柄。</returns>
        [[nodiscard]] Int32 Head(Int32 value) const
        {
            if (!IsValidHandle(value)) { return -1; }
            const SchemeValue& node = Node(value);
            if (node.Kind != SchemeKind::Pair) { return -1; }
            return cells[static_cast<SizeType>(node.PairIndex)].Head;
        }

        /// <summary>取 tail（非序对返回 -1）。</summary>
        /// <param name="value">句柄。</param>
        /// <returns>tail 句柄。</returns>
        [[nodiscard]] Int32 Tail(Int32 value) const
        {
            if (!IsValidHandle(value)) { return -1; }
            const SchemeValue& node = Node(value);
            if (node.Kind != SchemeKind::Pair) { return -1; }
            return cells[static_cast<SizeType>(node.PairIndex)].Tail;
        }

        /// <summary>是否为真（只有 #f 为假）。</summary>
        /// <param name="value">句柄。</param>
        /// <returns>为真返回 true。</returns>
        [[nodiscard]] bool IsTrue(Int32 value) const
        {
            if (!IsValidHandle(value)) { return false; }
            const SchemeValue& node = Node(value);
            if (node.Kind == SchemeKind::Boolean) { return node.Boolean; }
            return true;
        }

        /// <summary>建环境。</summary>
        /// <param name="parent">父环境索引。</param>
        /// <returns>环境索引。</returns>
        Int32 MakeEnvironment(Int32 parent)
        {
            SchemeEnvironment environment;
            environment.Parent = parent;
            environments.PushBack(std::move(environment));
            return static_cast<Int32>(environments.Count()) - 1;
        }

        /// <summary>在当前环境层定义绑定（已存在则覆盖）。</summary>
        /// <param name="environment">环境索引。</param>
        /// <param name="symbol">符号句柄。</param>
        /// <param name="value">值句柄。</param>
        void DefineIn(Int32 environment, Int32 symbol, Int32 value)
        {
            SchemeEnvironment& target = environments[static_cast<SizeType>(environment)];
            for (SizeType index = 0; index < target.Bindings.Count(); ++index)
            {
                if (target.Bindings[index].Symbol == symbol)
                {
                    target.Bindings[index].Value = value;
                    return;
                }
            }
            SchemeBinding binding;
            binding.Symbol = symbol;
            binding.Value = value;
            target.Bindings.PushBack(binding);
        }

        /// <summary>沿环境链查找绑定。</summary>
        /// <param name="environment">起始环境索引。</param>
        /// <param name="symbol">符号句柄。</param>
        /// <param name="value">输出值句柄。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] bool LookupIn(Int32 environment, Int32 symbol, Int32& value) const
        {
            Int32 cursor = environment;
            while (cursor >= 0 && static_cast<SizeType>(cursor) < environments.Count())
            {
                const SchemeEnvironment& current =
                    environments[static_cast<SizeType>(cursor)];
                for (SizeType index = 0; index < current.Bindings.Count(); ++index)
                {
                    if (current.Bindings[index].Symbol == symbol)
                    {
                        value = current.Bindings[index].Value;
                        return true;
                    }
                }
                cursor = current.Parent;
            }
            return false;
        }

        /// <summary>沿环境链赋值（set!）；要求绑定已存在。</summary>
        /// <param name="environment">起始环境索引。</param>
        /// <param name="symbol">符号句柄。</param>
        /// <param name="value">新值句柄。</param>
        /// <returns>找到并写入返回 true。</returns>
        [[nodiscard]] bool AssignIn(Int32 environment, Int32 symbol, Int32 value)
        {
            Int32 cursor = environment;
            while (cursor >= 0 && static_cast<SizeType>(cursor) < environments.Count())
            {
                SchemeEnvironment& current = environments[static_cast<SizeType>(cursor)];
                for (SizeType index = 0; index < current.Bindings.Count(); ++index)
                {
                    if (current.Bindings[index].Symbol == symbol)
                    {
                        current.Bindings[index].Value = value;
                        return true;
                    }
                }
                cursor = current.Parent;
            }
            return false;
        }

        /// <summary>把值列表折成 Scheme 表。</summary>
        /// <param name="items">元素句柄。</param>
        /// <returns>表句柄。</returns>
        Int32 MakeList(const Collections::List<Int32>& items)
        {
            Int32 result = MakeNil();
            for (SizeType index = items.Count(); index > 0; --index)
            {
                result = Cons(items[index - 1], result);
            }
            return result;
        }

        /// <summary>把表展开成句柄列表（要求 proper list）。</summary>
        /// <param name="list">表句柄。</param>
        /// <param name="items">输出元素。</param>
        /// <returns>proper list 返回 true。</returns>
        [[nodiscard]] bool ToItems(Int32 list, Collections::List<Int32>& items) const
        {
            Int32 cursor = list;
            while (true)
            {
                if (!IsValidHandle(cursor)) { return false; }
                const SchemeValue& node = Node(cursor);
                if (node.Kind == SchemeKind::Nil) { return true; }
                if (node.Kind != SchemeKind::Pair) { return false; }
                items.PushBack(cells[static_cast<SizeType>(node.PairIndex)].Head);
                cursor = cells[static_cast<SizeType>(node.PairIndex)].Tail;
            }
        }

        /// <summary>把值打印进文本。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="value">值句柄。</param>
        /// <param name="level">当前嵌套深度（防环）。</param>
        void AppendValue(String& text, Int32 value, Int32 level) const
        {
            if (level > 32) { text.Append("..."); return; }
            if (!IsValidHandle(value)) { text.Append("#<invalid>"); return; }
            const SchemeValue& node = Node(value);
            switch (node.Kind)
            {
                case SchemeKind::Nil:
                    text.Append("()");
                    return;
                case SchemeKind::Boolean:
                    text.Append(node.Boolean ? "#t" : "#f");
                    return;
                case SchemeKind::Number:
                    AppendNumber(text, node.Number);
                    return;
                case SchemeKind::String:
                    text.PushBack('"');
                    for (SizeType index = 0; index < node.Text.Length(); ++index)
                    {
                        const char c = node.Text[index];
                        if (c == '"' || c == '\\') { text.PushBack('\\'); }
                        if (c == '\n') { text.Append("\\n"); continue; }
                        if (c == '\t') { text.Append("\\t"); continue; }
                        text.PushBack(c);
                    }
                    text.PushBack('"');
                    return;
                case SchemeKind::Symbol:
                    text.Append(node.Text);
                    return;
                case SchemeKind::Builtin:
                    text.Append("#<builtin>");
                    return;
                case SchemeKind::Lambda:
                    text.Append("#<lambda>");
                    return;
                default:
                    break;
            }
            // 序对：先尝试打印成表，尾部非空时退化为点对
            text.PushBack('(');
            Int32 cursor = value;
            bool first = true;
            while (true)
            {
                if (!IsValidHandle(cursor)) { break; }
                const SchemeValue& current = Node(cursor);
                if (current.Kind == SchemeKind::Nil) { break; }
                if (current.Kind != SchemeKind::Pair)
                {
                    text.Append(" . ");
                    AppendValue(text, cursor, level + 1);
                    break;
                }
                if (!first) { text.PushBack(' '); }
                first = false;
                const SchemeCell& cell = cells[static_cast<SizeType>(current.PairIndex)];
                AppendValue(text, cell.Head, level + 1);
                cursor = cell.Tail;
            }
            text.PushBack(')');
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

        /// <summary>追加数值（整数不带小数点，其余保留最多 6 位小数）。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="value">数值。</param>
        static void AppendNumber(String& text, double value)
        {
            if (value != value) { text.Append("+nan.0"); return; }
            if (value > 1e308) { text.Append("+inf.0"); return; }
            if (value < -1e308) { text.Append("-inf.0"); return; }
            const double rounded = std::floor(value);
            if (rounded == value && std::fabs(value) < 1e15)
            {
                AppendInt(text, static_cast<Int64>(value));
                return;
            }
            char buffer[64];
            std::snprintf(buffer, sizeof(buffer), "%.6f", value);
            String digits(buffer);
            while (digits.Length() > 0 && digits[digits.Length() - 1] == '0')
            {
                digits.Resize(digits.Length() - 1);
            }
            if (digits.Length() > 0 && digits[digits.Length() - 1] == '.')
            {
                digits.Resize(digits.Length() - 1);
            }
            text.Append(digits);
        }

        /// <summary>设置错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">说明。</param>
        static void SetError(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
        }

        /// <summary>设置带行号的错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="line">行号。</param>
        /// <param name="message">说明。</param>
        static void SetLineError(String* error, Int32 line, const char* message)
        {
            if (error == nullptr) { return; }
            String text("第 ");
            AppendInt(text, line);
            text.Append(" 行：");
            text.Append(message);
            *error = std::move(text);
        }

        /// <summary>设置"缺少右括号"类错误（附带开始行号）。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="line">行号。</param>
        /// <param name="message">说明。</param>
        static void SetLineErrorWithLine(String* error, Int32 line, const char* message)
        {
            SetLineError(error, line, message);
        }
        // ------------------------------------------------------------------
        //  词法
        // ------------------------------------------------------------------

        /// <summary>跳空白与行注释（; 到行尾）。</summary>
        /// <param name="parser">游标。</param>
        static void SkipTrivia(Parser& parser)
        {
            while (parser.Position < parser.Text.Length())
            {
                const char c = parser.Text.Data()[parser.Position];
                if (c == '\n')
                {
                    ++parser.Line;
                    ++parser.Position;
                    continue;
                }
                if (c == ' ' || c == '\t' || c == '\r' || c == '\f')
                {
                    ++parser.Position;
                    continue;
                }
                if (c == ';')
                {
                    while (parser.Position < parser.Text.Length() &&
                           parser.Text.Data()[parser.Position] != '\n')
                    {
                        ++parser.Position;
                    }
                    continue;
                }
                break;
            }
        }

        /// <summary>读一个记号。</summary>
        /// <param name="parser">游标。</param>
        /// <param name="token">输出记号。</param>
        /// <returns>成功（含 End）返回 true。</returns>
        static bool ReadToken(Parser& parser, Token& token)
        {
            SkipTrivia(parser);
            token.Line = parser.Line;
            token.Text.Clear();
            if (parser.Position >= parser.Text.Length())
            {
                token.Kind = TokenKind::End;
                return true;
            }
            const char c = parser.Text.Data()[parser.Position];
            if (c == '(')
            {
                ++parser.Position;
                token.Kind = TokenKind::LeftParen;
                return true;
            }
            if (c == ')')
            {
                ++parser.Position;
                token.Kind = TokenKind::RightParen;
                return true;
            }
            if (c == '\'')
            {
                ++parser.Position;
                token.Kind = TokenKind::Quote;
                return true;
            }
            if (c == '"')
            {
                ++parser.Position;
                String decoded;
                while (parser.Position < parser.Text.Length())
                {
                    const char ch = parser.Text.Data()[parser.Position];
                    if (ch == '"')
                    {
                        ++parser.Position;
                        token.Kind = TokenKind::Literal;
                        token.Text = std::move(decoded);
                        return true;
                    }
                    if (ch == '\\' && parser.Position + 1 < parser.Text.Length())
                    {
                        ++parser.Position;
                        const char escaped = parser.Text.Data()[parser.Position];
                        switch (escaped)
                        {
                            case 'n': decoded.PushBack('\n'); break;
                            case 't': decoded.PushBack('\t'); break;
                            case 'r': decoded.PushBack('\r'); break;
                            case '\\': decoded.PushBack('\\'); break;
                            case '"': decoded.PushBack('"'); break;
                            default: decoded.PushBack(escaped); break;
                        }
                        ++parser.Position;
                        continue;
                    }
                    if (ch == '\n') { ++parser.Line; }
                    decoded.PushBack(ch);
                    ++parser.Position;
                }
                SetLineError(parser.Error, token.Line, "字符串未闭合");
                return false;
            }
            const SizeType start = parser.Position;
            while (parser.Position < parser.Text.Length())
            {
                const char ch = parser.Text.Data()[parser.Position];
                if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == '(' ||
                    ch == ')' || ch == '\'' || ch == '"' || ch == ';')
                {
                    break;
                }
                ++parser.Position;
            }
            token.Kind = TokenKind::Atom;
            token.Text = String(parser.Text.Data() + start, parser.Position - start);
            return true;
        }

        /// <summary>解析数值字面量。</summary>
        /// <param name="text">文本。</param>
        /// <param name="value">输出数值。</param>
        /// <returns>是合法数值返回 true。</returns>
        static bool TryParseNumber(const String& text, double& value)
        {
            if (text.IsEmpty()) { return false; }
            SizeType position = 0;
            if (text[0] == '+' || text[0] == '-') { ++position; }
            bool sawDigit = false;
            while (position < text.Length() && text[position] >= '0' && text[position] <= '9')
            {
                sawDigit = true;
                ++position;
            }
            if (position < text.Length() && text[position] == '.')
            {
                ++position;
                while (position < text.Length() && text[position] >= '0' &&
                       text[position] <= '9')
                {
                    sawDigit = true;
                    ++position;
                }
            }
            if (!sawDigit) { return false; }
            if (position < text.Length() && (text[position] == 'e' || text[position] == 'E'))
            {
                ++position;
                if (position < text.Length() && (text[position] == '+' || text[position] == '-'))
                {
                    ++position;
                }
                bool sawExponent = false;
                while (position < text.Length() && text[position] >= '0' &&
                       text[position] <= '9')
                {
                    sawExponent = true;
                    ++position;
                }
                if (!sawExponent) { return false; }
            }
            if (position != text.Length()) { return false; }
            value = std::strtod(text.CStr(), nullptr);
            return true;
        }

        // ------------------------------------------------------------------
        //  语法
        // ------------------------------------------------------------------

        /// <summary>解析一个表达式。</summary>
        /// <param name="parser">游标。</param>
        /// <param name="form">输出句柄。</param>
        /// <returns>成功返回 true。</returns>
        bool ParseForm(Parser& parser, Int32& form)
        {
            Token token;
            if (!ReadToken(parser, token)) { return false; }
            switch (token.Kind)
            {
                case TokenKind::End:
                    SetLineError(parser.Error, token.Line, "表达式不完整");
                    return false;
                case TokenKind::RightParen:
                    SetLineError(parser.Error, token.Line, "多余的右括号");
                    return false;
                case TokenKind::LeftParen:
                    return ParseList(parser, token.Line, form);
                case TokenKind::Quote:
                {
                    const Int32 quoteSymbol = Intern(StringView("quote"));
                    Int32 quoted = -1;
                    if (!ParseForm(parser, quoted)) { return false; }
                    Collections::List<Int32> items;
                    items.PushBack(quoteSymbol);
                    items.PushBack(quoted);
                    form = MakeList(items);
                    return true;
                }
                case TokenKind::Literal:
                    form = MakeString(token.Text);
                    return true;
                default:
                    break;
            }
            // 原子：布尔 / 数值 / 符号
            if (token.Text == String("#t") || token.Text == String("#true"))
            {
                form = MakeBoolean(true);
                return true;
            }
            if (token.Text == String("#f") || token.Text == String("#false"))
            {
                form = MakeBoolean(false);
                return true;
            }
            double number = 0.0;
            if (TryParseNumber(token.Text, number))
            {
                form = MakeNumber(number);
                return true;
            }
            form = Intern(StringView(token.Text));
            return true;
        }

        /// <summary>解析括号表。</summary>
        /// <param name="parser">游标。</param>
        /// <param name="openLine">左括号行号。</param>
        /// <param name="form">输出句柄。</param>
        /// <returns>成功返回 true。</returns>
        bool ParseList(Parser& parser, Int32 openLine, Int32& form)
        {
            Collections::List<Int32> items;
            while (true)
            {
                SkipTrivia(parser);
                if (parser.Position >= parser.Text.Length())
                {
                    SetLineError(parser.Error, openLine, "缺少右括号");
                    return false;
                }
                if (parser.Text.Data()[parser.Position] == ')')
                {
                    ++parser.Position;
                    break;
                }
                Int32 item = -1;
                if (!ParseForm(parser, item)) { return false; }
                items.PushBack(item);
            }
            form = MakeList(items);
            return true;
        }

        /// <summary>解析全部顶层表达式。</summary>
        /// <param name="source">源码。</param>
        /// <param name="forms">输出表达式。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        bool ParseAll(StringView source, Collections::List<Int32>& forms, String* error)
        {
            Parser parser;
            parser.Text = source;
            parser.Error = error;
            while (true)
            {
                SkipTrivia(parser);
                if (parser.Position >= source.Length()) { break; }
                Int32 form = -1;
                if (!ParseForm(parser, form)) { return false; }
                forms.PushBack(form);
            }
            return true;
        }

        // ------------------------------------------------------------------
        //  求值
        // ------------------------------------------------------------------

        /// <summary>求值入口。</summary>
        /// <param name="source">源码。</param>
        /// <param name="result">输出最后一个结果。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        bool EvaluateCore(StringView source, Int32& result, String* error)
        {
            if (error != nullptr) { error->Clear(); }
            steps = 0;
            depth = 0;
            Collections::List<Int32> forms;
            if (!ParseAll(source, forms, error)) { return false; }
            result = MakeNil();
            for (SizeType index = 0; index < forms.Count(); ++index)
            {
                const Int32 value = Eval(forms[index], globalEnv, error);
                if (value < 0) { return false; }
                result = value;
            }
            return true;
        }

        /// <summary>求值一个表达式（带步数与深度保护）。</summary>
        /// <param name="form">表达式句柄。</param>
        /// <param name="environment">环境索引。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>值句柄；失败返回 -1。</returns>
        Int32 Eval(Int32 form, Int32 environment, String* error)
        {
            if (++steps > stepLimit)
            {
                SetError(error, "超出步数上限");
                return -1;
            }
            if (++depth > MaxDepth)
            {
                SetError(error, "递归过深");
                --depth;
                return -1;
            }
            const Int32 result = EvalInner(form, environment, error);
            --depth;
            return result;
        }

        /// <summary>求值主体。</summary>
        /// <param name="form">表达式句柄。</param>
        /// <param name="environment">环境索引。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>值句柄；失败返回 -1。</returns>
        Int32 EvalInner(Int32 form, Int32 environment, String* error)
        {
            if (!IsValidHandle(form))
            {
                SetError(error, "内部错误：值句柄非法");
                return -1;
            }
            if (Node(form).Kind != SchemeKind::Pair)
            {
                // 符号需要查环境；其余（数值/字符串/布尔/空表）自求值
                if (Node(form).Kind == SchemeKind::Symbol)
                {
                    Int32 bound = -1;
                    if (!LookupIn(environment, form, bound))
                    {
                        String message("未绑定的符号：");
                        message.Append(Node(form).Text);
                        if (error != nullptr) { *error = std::move(message); }
                        return -1;
                    }
                    return bound;
                }
                return form;
            }
            const Int32 head = Head(form);
            if (IsValidHandle(head) && Node(head).Kind == SchemeKind::Symbol)
            {
                const String name = Node(head).Text;
                SpecialForm special = SpecialForm::None;
                if (MatchSpecial(name, special))
                {
                    return EvalSpecial(special, form, environment, error);
                }
                // 符号未绑定且不是特殊形式：给出更明确的错误
                Int32 bound = -1;
                if (!LookupIn(environment, head, bound))
                {
                    String message("未绑定的符号：");
                    message.Append(name);
                    if (error != nullptr) { *error = std::move(message); }
                    return -1;
                }
            }
            const Int32 callee = Eval(head, environment, error);
            if (callee < 0) { return -1; }
            Collections::List<Int32> arguments;
            Int32 cursor = Tail(form);
            while (true)
            {
                if (!IsValidHandle(cursor)) { break; }
                // 注意：Eval 可能扩容 values/cells，因此先取出下标再求值，
                // 不要跨 Eval 持有 Node() 引用。
                const Int32 pairIndex = Node(cursor).PairIndex;
                const SchemeKind cursorKind = Node(cursor).Kind;
                if (cursorKind == SchemeKind::Nil) { break; }
                if (cursorKind != SchemeKind::Pair)
                {
                    SetError(error, "调用的实参不是表");
                    return -1;
                }
                const Int32 argumentForm = cells[static_cast<SizeType>(pairIndex)].Head;
                const Int32 argument = Eval(argumentForm, environment, error);
                if (argument < 0) { return -1; }
                arguments.PushBack(argument);
                cursor = cells[static_cast<SizeType>(pairIndex)].Tail;
            }
            return Call(callee, arguments, error);
        }

        /// <summary>按名字匹配特殊形式。</summary>
        /// <param name="name">符号名。</param>
        /// <param name="form">输出编号。</param>
        /// <returns>是特殊形式返回 true。</returns>
        static bool MatchSpecial(const String& name, SpecialForm& form)
        {
            if (name == String("quote")) { form = SpecialForm::Quote; return true; }
            if (name == String("if")) { form = SpecialForm::If; return true; }
            if (name == String("define")) { form = SpecialForm::Define; return true; }
            if (name == String("set!")) { form = SpecialForm::Set; return true; }
            if (name == String("lambda")) { form = SpecialForm::Lambda; return true; }
            if (name == String("let")) { form = SpecialForm::Let; return true; }
            if (name == String("begin")) { form = SpecialForm::Begin; return true; }
            if (name == String("and")) { form = SpecialForm::And; return true; }
            if (name == String("or")) { form = SpecialForm::Or; return true; }
            if (name == String("cond")) { form = SpecialForm::Cond; return true; }
            return false;
        }

        /// <summary>求值特殊形式。</summary>
        /// <param name="special">编号。</param>
        /// <param name="form">表达式句柄。</param>
        /// <param name="environment">环境索引。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>值句柄；失败返回 -1。</returns>
        Int32 EvalSpecial(SpecialForm special, Int32 form, Int32 environment, String* error)
        {
            Collections::List<Int32> items;
            if (!ToItems(Tail(form), items))
            {
                SetError(error, "特殊形式的参数不是表");
                return -1;
            }
            switch (special)
            {
                case SpecialForm::Quote:
                    if (items.Count() != 1)
                    {
                        SetError(error, "quote 需要且仅需要一个参数");
                        return -1;
                    }
                    return items[0];
                case SpecialForm::If:
                {
                    if (items.Count() < 2 || items.Count() > 3)
                    {
                        SetError(error, "if 需要 2 或 3 个参数");
                        return -1;
                    }
                    const Int32 test = Eval(items[0], environment, error);
                    if (test < 0) { return -1; }
                    if (IsTrue(test))
                    {
                        return Eval(items[1], environment, error);
                    }
                    if (items.Count() == 3)
                    {
                        return Eval(items[2], environment, error);
                    }
                    return MakeNil();
                }
                case SpecialForm::Define:
                    return EvalDefine(items, environment, error);
                case SpecialForm::Set:
                {
                    if (items.Count() != 2)
                    {
                        SetError(error, "set! 需要 2 个参数");
                        return -1;
                    }
                    if (Node(items[0]).Kind != SchemeKind::Symbol)
                    {
                        SetError(error, "set! 的第一个参数必须是符号");
                        return -1;
                    }
                    const Int32 value = Eval(items[1], environment, error);
                    if (value < 0) { return -1; }
                    if (!AssignIn(environment, items[0], value))
                    {
                        SetError(error, "set! 的目标未定义");
                        return -1;
                    }
                    return MakeNil();
                }
                case SpecialForm::Lambda:
                    return MakeClosure(items, environment, error);
                case SpecialForm::Let:
                    return EvalLet(items, environment, error);
                case SpecialForm::Begin:
                {
                    Int32 last = MakeNil();
                    for (SizeType index = 0; index < items.Count(); ++index)
                    {
                        last = Eval(items[index], environment, error);
                        if (last < 0) { return -1; }
                    }
                    return last;
                }
                case SpecialForm::And:
                {
                    Int32 last = MakeBoolean(true);
                    for (SizeType index = 0; index < items.Count(); ++index)
                    {
                        last = Eval(items[index], environment, error);
                        if (last < 0) { return -1; }
                        if (!IsTrue(last)) { return last; }
                    }
                    return last;
                }
                case SpecialForm::Or:
                {
                    Int32 last = MakeBoolean(false);
                    for (SizeType index = 0; index < items.Count(); ++index)
                    {
                        last = Eval(items[index], environment, error);
                        if (last < 0) { return -1; }
                        if (IsTrue(last)) { return last; }
                    }
                    return last;
                }
                case SpecialForm::Cond:
                    return EvalCond(items, environment, error);
                default:
                    SetError(error, "未知特殊形式");
                    return -1;
            }
        }

        /// <summary>求值 define（含函数语法糖）。</summary>
        /// <param name="items">参数表。</param>
        /// <param name="environment">环境索引。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>值句柄；失败返回 -1。</returns>
        Int32 EvalDefine(const Collections::List<Int32>& items, Int32 environment, String* error)
        {
            if (items.Count() < 2)
            {
                SetError(error, "define 至少需要 2 个参数");
                return -1;
            }
            // (define (f a b) body...) → (define f (lambda (a b) body...))
            if (Node(items[0]).Kind == SchemeKind::Pair)
            {
                const Int32 nameSymbol = Head(items[0]);
                if (!IsValidHandle(nameSymbol) || Node(nameSymbol).Kind != SchemeKind::Symbol)
                {
                    SetError(error, "define 的函数名必须是符号");
                    return -1;
                }
                Collections::List<Int32> lambdaItems;
                lambdaItems.PushBack(Tail(items[0]));
                for (SizeType index = 1; index < items.Count(); ++index)
                {
                    lambdaItems.PushBack(items[index]);
                }
                Int32 closure = MakeClosure(lambdaItems, environment, error);
                if (closure < 0) { return -1; }
                const String name = Node(nameSymbol).Text;
                DefineIn(environment, Intern(StringView(name)), closure);
                // 记录名字，便于 ToText 诊断（闭包节点位置可能因扩容变化，按句柄重取）
                const Int32 closureHandle = closure;
                if (Node(closureHandle).Kind == SchemeKind::Lambda)
                {
                    lambdas[static_cast<SizeType>(Node(closureHandle).LambdaIndex)].Name =
                        nameSymbol;
                }
                return MakeNil();
            }
            if (items.Count() != 2)
            {
                SetError(error, "define 的变量形式需要 2 个参数");
                return -1;
            }
            if (Node(items[0]).Kind != SchemeKind::Symbol)
            {
                SetError(error, "define 的第一个参数必须是符号或函数签名");
                return -1;
            }
            const Int32 value = Eval(items[1], environment, error);
            if (value < 0) { return -1; }
            DefineIn(environment, items[0], value);
            return MakeNil();
        }

        /// <summary>构建闭包。</summary>
        /// <param name="items">参数表：[形参表, body...]。</param>
        /// <param name="environment">定义环境。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>闭包句柄；失败返回 -1。</returns>
        Int32 MakeClosure(const Collections::List<Int32>& items, Int32 environment, String* error)
        {
            if (items.Count() < 2)
            {
                SetError(error, "lambda 至少需要形参表和函数体");
                return -1;
            }
            Collections::List<Int32> parameters;
            if (!ToItems(items[0], parameters))
            {
                SetError(error, "lambda 的形参表不合法");
                return -1;
            }
            for (SizeType index = 0; index < parameters.Count(); ++index)
            {
                if (Node(parameters[index]).Kind != SchemeKind::Symbol)
                {
                    SetError(error, "lambda 的形参必须是符号");
                    return -1;
                }
            }
            SchemeClosure closure;
            closure.Parameters = std::move(parameters);
            for (SizeType index = 1; index < items.Count(); ++index)
            {
                closure.Body.PushBack(items[index]);
            }
            closure.Environment = environment;
            lambdas.PushBack(std::move(closure));
            SchemeValue node;
            node.Kind = SchemeKind::Lambda;
            node.LambdaIndex = static_cast<Int32>(lambdas.Count()) - 1;
            values.PushBack(std::move(node));
            return static_cast<Int32>(values.Count()) - 1;
        }

        /// <summary>求值 let。</summary>
        /// <param name="items">参数表：[(绑定...), body...]。</param>
        /// <param name="environment">环境索引。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>值句柄；失败返回 -1。</returns>
        Int32 EvalLet(const Collections::List<Int32>& items, Int32 environment, String* error)
        {
            if (items.Count() < 2)
            {
                SetError(error, "let 至少需要绑定表和函数体");
                return -1;
            }
            Collections::List<Int32> bindings;
            if (!ToItems(items[0], bindings))
            {
                SetError(error, "let 的绑定表不合法");
                return -1;
            }
            Collections::List<Int32> symbols;
            Collections::List<Int32> evaluated;
            for (SizeType index = 0; index < bindings.Count(); ++index)
            {
                Collections::List<Int32> pairItems;
                if (!ToItems(bindings[index], pairItems) || pairItems.Count() != 2)
                {
                    SetError(error, "let 的绑定必须是 (名字 表达式)");
                    return -1;
                }
                if (Node(pairItems[0]).Kind != SchemeKind::Symbol)
                {
                    SetError(error, "let 绑定的名字必须是符号");
                    return -1;
                }
                const Int32 value = Eval(pairItems[1], environment, error);
                if (value < 0) { return -1; }
                symbols.PushBack(pairItems[0]);
                evaluated.PushBack(value);
            }
            const Int32 local = MakeEnvironment(environment);
            for (SizeType index = 0; index < symbols.Count(); ++index)
            {
                DefineIn(local, symbols[index], evaluated[index]);
            }
            Int32 last = MakeNil();
            for (SizeType index = 1; index < items.Count(); ++index)
            {
                last = Eval(items[index], local, error);
                if (last < 0) { return -1; }
            }
            return last;
        }

        /// <summary>求值 cond。</summary>
        /// <param name="items">子句表。</param>
        /// <param name="environment">环境索引。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>值句柄；失败返回 -1。</returns>
        Int32 EvalCond(const Collections::List<Int32>& items, Int32 environment, String* error)
        {
            for (SizeType index = 0; index < items.Count(); ++index)
            {
                Collections::List<Int32> clause;
                if (!ToItems(items[index], clause) || clause.IsEmpty())
                {
                    SetError(error, "cond 的子句必须是非空表");
                    return -1;
                }
                bool matched = false;
                if (Node(clause[0]).Kind == SchemeKind::Symbol &&
                    Node(clause[0]).Text == String("else"))
                {
                    matched = true;
                }
                else
                {
                    const Int32 test = Eval(clause[0], environment, error);
                    if (test < 0) { return -1; }
                    matched = IsTrue(test);
                }
                if (!matched) { continue; }
                if (clause.Count() == 1) { return clause[0]; }
                Int32 last = MakeNil();
                for (SizeType bodyIndex = 1; bodyIndex < clause.Count(); ++bodyIndex)
                {
                    last = Eval(clause[bodyIndex], environment, error);
                    if (last < 0) { return -1; }
                }
                return last;
            }
            return MakeNil();
        }

        /// <summary>调用一个可调用值。</summary>
        /// <param name="callee">被调用者句柄。</param>
        /// <param name="arguments">实参。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>值句柄；失败返回 -1。</returns>
        Int32 Call(Int32 callee, const Collections::List<Int32>& arguments, String* error)
        {
            if (!IsValidHandle(callee))
            {
                SetError(error, "被调用者非法");
                return -1;
            }
            const SchemeKind kind = Node(callee).Kind;
            if (kind == SchemeKind::Builtin)
            {
                const SchemeBuiltin id =
                    static_cast<SchemeBuiltin>(Node(callee).BuiltinIndex);
                return CallBuiltin(id, arguments, error);
            }
            if (kind != SchemeKind::Lambda)
            {
                SetError(error, "对象不可调用");
                return -1;
            }
            const SizeType lambdaIndex = static_cast<SizeType>(Node(callee).LambdaIndex);
            Collections::List<Int32> parameters = lambdas[lambdaIndex].Parameters;
            Collections::List<Int32> body = lambdas[lambdaIndex].Body;
            const Int32 closureEnvironment = lambdas[lambdaIndex].Environment;
            if (parameters.Count() != arguments.Count())
            {
                String message("参数数量不符：需要 ");
                AppendInt(message, static_cast<Int64>(parameters.Count()));
                message.Append("，实际 ");
                AppendInt(message, static_cast<Int64>(arguments.Count()));
                if (error != nullptr) { *error = std::move(message); }
                return -1;
            }
            const Int32 local = MakeEnvironment(closureEnvironment);
            for (SizeType index = 0; index < parameters.Count(); ++index)
            {
                DefineIn(local, parameters[index], arguments[index]);
            }
            Int32 last = MakeNil();
            for (SizeType index = 0; index < body.Count(); ++index)
            {
                last = Eval(body[index], local, error);
                if (last < 0) { return -1; }
            }
            return last;
        }

        /// <summary>内建函数登记表。</summary>
        /// <param name="count">输出表项个数。</param>
        /// <returns>表项数组指针。</returns>
        static const BuiltinEntry* BuiltinTable(SizeType& count)
        {
            static const BuiltinEntry table[] = {
                {"+", 0, -1, SchemeBuiltin::Add},
                {"-", 1, -1, SchemeBuiltin::Subtract},
                {"*", 0, -1, SchemeBuiltin::Multiply},
                {"/", 1, -1, SchemeBuiltin::Divide},
                {"modulo", 2, 2, SchemeBuiltin::Modulo},
                {"abs", 1, 1, SchemeBuiltin::Absolute},
                {"min", 1, -1, SchemeBuiltin::Minimum},
                {"max", 1, -1, SchemeBuiltin::Maximum},
                {"=", 2, -1, SchemeBuiltin::NumberEqual},
                {"<", 2, -1, SchemeBuiltin::Less},
                {">", 2, -1, SchemeBuiltin::Greater},
                {"<=", 2, -1, SchemeBuiltin::LessEqual},
                {">=", 2, -1, SchemeBuiltin::GreaterEqual},
                {"car", 1, 1, SchemeBuiltin::Car},
                {"cdr", 1, 1, SchemeBuiltin::Cdr},
                {"cons", 2, 2, SchemeBuiltin::Cons},
                {"list", 0, -1, SchemeBuiltin::ListMake},
                {"length", 1, 1, SchemeBuiltin::Length},
                {"append", 0, -1, SchemeBuiltin::Append},
                {"reverse", 1, 1, SchemeBuiltin::Reverse},
                {"list-ref", 2, 2, SchemeBuiltin::ListRef},
                {"null?", 1, 1, SchemeBuiltin::IsNull},
                {"pair?", 1, 1, SchemeBuiltin::IsPair},
                {"number?", 1, 1, SchemeBuiltin::IsNumber},
                {"symbol?", 1, 1, SchemeBuiltin::IsSymbol},
                {"string?", 1, 1, SchemeBuiltin::IsString},
                {"boolean?", 1, 1, SchemeBuiltin::IsBoolean},
                {"not", 1, 1, SchemeBuiltin::Not},
                {"display", 1, 1, SchemeBuiltin::Display},
                {"newline", 0, 0, SchemeBuiltin::Newline},
                {"string-append", 0, -1, SchemeBuiltin::StringAppend},
                {"string-length", 1, 1, SchemeBuiltin::StringLength},
                {"eq?", 2, 2, SchemeBuiltin::Eq},
                {"equal?", 2, 2, SchemeBuiltin::Equal},
                {"apply", 2, -1, SchemeBuiltin::Apply}
            };
            count = sizeof(table) / sizeof(table[0]);
            return table;
        }

        /// <summary>把内建函数装进全局环境。</summary>
        void InstallBuiltins()
        {
            SizeType count = 0;
            const BuiltinEntry* table = BuiltinTable(count);
            for (SizeType index = 0; index < count; ++index)
            {
                const Int32 symbol = Intern(StringView(table[index].Name));
                SchemeValue node;
                node.Kind = SchemeKind::Builtin;
                node.BuiltinIndex = static_cast<Int32>(table[index].Id);
                values.PushBack(std::move(node));
                const Int32 handle = static_cast<Int32>(values.Count()) - 1;
                DefineIn(globalEnv, symbol, handle);
            }
        }

        /// <summary>取内建函数登记项。</summary>
        /// <param name="id">编号。</param>
        /// <returns>登记项指针；越界返回 nullptr。</returns>
        static const BuiltinEntry* BuiltinInfo(SchemeBuiltin id)
        {
            SizeType count = 0;
            const BuiltinEntry* table = BuiltinTable(count);
            for (SizeType index = 0; index < count; ++index)
            {
                if (table[index].Id == id) { return &table[index]; }
            }
            return nullptr;
        }

        /// <summary>要求数值实参。</summary>
        /// <param name="arguments">实参。</param>
        /// <param name="index">下标。</param>
        /// <param name="value">输出数值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        bool RequireNumber(const Collections::List<Int32>& arguments, SizeType index,
                           double& value, String* error) const
        {
            if (index >= arguments.Count())
            {
                SetError(error, "实参不足");
                return false;
            }
            if (KindOf(arguments[index]) != SchemeKind::Number)
            {
                SetError(error, "类型错误：期望数值");
                return false;
            }
            value = NumberValue(arguments[index]);
            return true;
        }

        /// <summary>调用内建函数。</summary>
        /// <param name="id">编号。</param>
        /// <param name="arguments">实参。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>值句柄；失败返回 -1。</returns>
        Int32 CallBuiltin(SchemeBuiltin id, const Collections::List<Int32>& arguments,
                          String* error)
        {
            const BuiltinEntry* info = BuiltinInfo(id);
            const Int32 count = static_cast<Int32>(arguments.Count());
            if (info != nullptr)
            {
                if (count < info->MinArguments ||
                    (info->MaxArguments >= 0 && count > info->MaxArguments))
                {
                    String message("参数数量不符：");
                    message.Append(info->Name);
                    if (error != nullptr) { *error = std::move(message); }
                    return -1;
                }
            }
            switch (id)
            {
                case SchemeBuiltin::Add:
                case SchemeBuiltin::Multiply:
                {
                    double accumulator = id == SchemeBuiltin::Add ? 0.0 : 1.0;
                    for (SizeType index = 0; index < arguments.Count(); ++index)
                    {
                        double value = 0.0;
                        if (!RequireNumber(arguments, index, value, error)) { return -1; }
                        accumulator = id == SchemeBuiltin::Add ? accumulator + value
                                                              : accumulator * value;
                    }
                    return MakeNumber(accumulator);
                }
                case SchemeBuiltin::Subtract:
                case SchemeBuiltin::Divide:
                {
                    double first = 0.0;
                    if (!RequireNumber(arguments, 0, first, error)) { return -1; }
                    if (arguments.Count() == 1)
                    {
                        if (id == SchemeBuiltin::Divide && first == 0.0)
                        {
                            SetError(error, "除数为零");
                            return -1;
                        }
                        return MakeNumber(id == SchemeBuiltin::Subtract ? -first : 1.0 / first);
                    }
                    for (SizeType index = 1; index < arguments.Count(); ++index)
                    {
                        double value = 0.0;
                        if (!RequireNumber(arguments, index, value, error)) { return -1; }
                        if (id == SchemeBuiltin::Subtract)
                        {
                            first -= value;
                        }
                        else
                        {
                            if (value == 0.0)
                            {
                                SetError(error, "除数为零");
                                return -1;
                            }
                            first /= value;
                        }
                    }
                    return MakeNumber(first);
                }
                case SchemeBuiltin::Modulo:
                {
                    double left = 0.0;
                    double right = 0.0;
                    if (!RequireNumber(arguments, 0, left, error) ||
                        !RequireNumber(arguments, 1, right, error))
                    {
                        return -1;
                    }
                    if (right == 0.0)
                    {
                        SetError(error, "除数为零");
                        return -1;
                    }
                    return MakeNumber(std::fmod(left, right));
                }
                case SchemeBuiltin::Absolute:
                {
                    double value = 0.0;
                    if (!RequireNumber(arguments, 0, value, error)) { return -1; }
                    return MakeNumber(std::fabs(value));
                }
                case SchemeBuiltin::Minimum:
                case SchemeBuiltin::Maximum:
                {
                    double best = 0.0;
                    if (!RequireNumber(arguments, 0, best, error)) { return -1; }
                    for (SizeType index = 1; index < arguments.Count(); ++index)
                    {
                        double value = 0.0;
                        if (!RequireNumber(arguments, index, value, error)) { return -1; }
                        if (id == SchemeBuiltin::Minimum ? value < best : value > best)
                        {
                            best = value;
                        }
                    }
                    return MakeNumber(best);
                }
                case SchemeBuiltin::NumberEqual:
                case SchemeBuiltin::Less:
                case SchemeBuiltin::Greater:
                case SchemeBuiltin::LessEqual:
                case SchemeBuiltin::GreaterEqual:
                {
                    bool result = true;
                    for (SizeType index = 1; index < arguments.Count(); ++index)
                    {
                        double previous = 0.0;
                        double current = 0.0;
                        if (!RequireNumber(arguments, index - 1, previous, error) ||
                            !RequireNumber(arguments, index, current, error))
                        {
                            return -1;
                        }
                        switch (id)
                        {
                            case SchemeBuiltin::NumberEqual: result = previous == current; break;
                            case SchemeBuiltin::Less: result = previous < current; break;
                            case SchemeBuiltin::Greater: result = previous > current; break;
                            case SchemeBuiltin::LessEqual: result = previous <= current; break;
                            default: result = previous >= current; break;
                        }
                        if (!result) { break; }
                    }
                    return MakeBoolean(result);
                }
                case SchemeBuiltin::Car:
                {
                    if (KindOf(arguments[0]) != SchemeKind::Pair)
                    {
                        SetError(error, "car 需要序对");
                        return -1;
                    }
                    return Head(arguments[0]);
                }
                case SchemeBuiltin::Cdr:
                {
                    if (KindOf(arguments[0]) != SchemeKind::Pair)
                    {
                        SetError(error, "cdr 需要序对");
                        return -1;
                    }
                    return Tail(arguments[0]);
                }
                case SchemeBuiltin::Cons:
                    return Cons(arguments[0], arguments[1]);
                case SchemeBuiltin::ListMake:
                {
                    Int32 result = MakeNil();
                    for (SizeType index = arguments.Count(); index > 0; --index)
                    {
                        result = Cons(arguments[index - 1], result);
                    }
                    return result;
                }
                case SchemeBuiltin::Length:
                {
                    Collections::List<Int32> items;
                    if (!ToItems(arguments[0], items))
                    {
                        SetError(error, "length 需要 proper list");
                        return -1;
                    }
                    return MakeNumber(static_cast<double>(items.Count()));
                }
                case SchemeBuiltin::Append:
                {
                    if (arguments.IsEmpty()) { return MakeNil(); }
                    Collections::List<Int32> merged;
                    for (SizeType index = 0; index < arguments.Count(); ++index)
                    {
                        Collections::List<Int32> items;
                        if (!ToItems(arguments[index], items))
                        {
                            SetError(error, "append 的实参必须是 proper list");
                            return -1;
                        }
                        for (SizeType itemIndex = 0; itemIndex < items.Count(); ++itemIndex)
                        {
                            merged.PushBack(items[itemIndex]);
                        }
                    }
                    return MakeList(merged);
                }
                case SchemeBuiltin::Reverse:
                {
                    Collections::List<Int32> items;
                    if (!ToItems(arguments[0], items))
                    {
                        SetError(error, "reverse 需要 proper list");
                        return -1;
                    }
                    Int32 result = MakeNil();
                    for (SizeType index = 0; index < items.Count(); ++index)
                    {
                        result = Cons(items[index], result);
                    }
                    return result;
                }
                case SchemeBuiltin::ListRef:
                {
                    Collections::List<Int32> items;
                    if (!ToItems(arguments[0], items))
                    {
                        SetError(error, "list-ref 需要 proper list");
                        return -1;
                    }
                    double index = 0.0;
                    if (!RequireNumber(arguments, 1, index, error)) { return -1; }
                    const Int64 position = static_cast<Int64>(index);
                    if (index != static_cast<double>(position) || position < 0 ||
                        static_cast<SizeType>(position) >= items.Count())
                    {
                        SetError(error, "list-ref 下标越界");
                        return -1;
                    }
                    return items[static_cast<SizeType>(position)];
                }
                case SchemeBuiltin::IsNull:
                    return MakeBoolean(KindOf(arguments[0]) == SchemeKind::Nil);
                case SchemeBuiltin::IsPair:
                    return MakeBoolean(KindOf(arguments[0]) == SchemeKind::Pair);
                case SchemeBuiltin::IsNumber:
                    return MakeBoolean(KindOf(arguments[0]) == SchemeKind::Number);
                case SchemeBuiltin::IsSymbol:
                    return MakeBoolean(KindOf(arguments[0]) == SchemeKind::Symbol);
                case SchemeBuiltin::IsString:
                    return MakeBoolean(KindOf(arguments[0]) == SchemeKind::String);
                case SchemeBuiltin::IsBoolean:
                    return MakeBoolean(KindOf(arguments[0]) == SchemeKind::Boolean);
                case SchemeBuiltin::Not:
                    return MakeBoolean(!IsTrue(arguments[0]));
                case SchemeBuiltin::Display:
                {
                    if (KindOf(arguments[0]) == SchemeKind::String)
                    {
                        output.Append(Node(arguments[0]).Text);
                    }
                    else
                    {
                        output.Append(ToText(arguments[0]));
                    }
                    return MakeNil();
                }
                case SchemeBuiltin::Newline:
                    output.PushBack('\n');
                    return MakeNil();
                case SchemeBuiltin::StringAppend:
                {
                    String text;
                    for (SizeType index = 0; index < arguments.Count(); ++index)
                    {
                        if (KindOf(arguments[index]) != SchemeKind::String)
                        {
                            SetError(error, "string-append 需要字符串实参");
                            return -1;
                        }
                        text.Append(Node(arguments[index]).Text);
                    }
                    return MakeString(text);
                }
                case SchemeBuiltin::StringLength:
                {
                    if (KindOf(arguments[0]) != SchemeKind::String)
                    {
                        SetError(error, "string-length 需要字符串实参");
                        return -1;
                    }
                    return MakeNumber(
                        static_cast<double>(Node(arguments[0]).Text.Length()));
                }
                case SchemeBuiltin::Eq:
                    return MakeBoolean(arguments[0] == arguments[1]);
                case SchemeBuiltin::Equal:
                    return MakeBoolean(EqualValues(arguments[0], arguments[1], 0));
                case SchemeBuiltin::Apply:
                {
                    Collections::List<Int32> target;
                    if (!ToItems(arguments[arguments.Count() - 1], target))
                    {
                        SetError(error, "apply 的最后一个实参必须是 proper list");
                        return -1;
                    }
                    Collections::List<Int32> forwarded;
                    for (SizeType index = 1; index + 1 < arguments.Count(); ++index)
                    {
                        forwarded.PushBack(arguments[index]);
                    }
                    for (SizeType index = 0; index < target.Count(); ++index)
                    {
                        forwarded.PushBack(target[index]);
                    }
                    return Call(arguments[0], forwarded, error);
                }
                default:
                    SetError(error, "未实现的内建函数");
                    return -1;
            }
        }

        /// <summary>结构相等比较。</summary>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <param name="level">嵌套深度（防环）。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] bool EqualValues(Int32 left, Int32 right, Int32 level) const
        {
            if (left == right) { return true; }
            if (level > 32) { return false; }
            if (!IsValidHandle(left) || !IsValidHandle(right)) { return false; }
            const SchemeValue& a = Node(left);
            const SchemeValue& b = Node(right);
            if (a.Kind != b.Kind) { return false; }
            switch (a.Kind)
            {
                case SchemeKind::Nil: return true;
                case SchemeKind::Boolean: return a.Boolean == b.Boolean;
                case SchemeKind::Number: return a.Number == b.Number;
                case SchemeKind::String:
                case SchemeKind::Symbol: return a.Text == b.Text;
                case SchemeKind::Pair:
                    return EqualValues(Head(left), Head(right), level + 1) &&
                           EqualValues(Tail(left), Tail(right), level + 1);
                default:
                    return false;
            }
        }
    };
}  // namespace ASL::Scripting

#endif  // ASL_SCRIPTING_SCHEMEINTERPRETER_H
