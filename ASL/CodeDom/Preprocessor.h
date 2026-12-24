#pragma once

// ============================================================================
//  ASL/CodeDom/Preprocessor.h
//  C 风格预处理器：对象/函数宏、条件编译、#include 回调、行续接
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  `CodeDom/Lexer.h` 只做词法切分，`SourceGenerator.h` 只做源码拼装；两者之间
//  缺少真正的预处理阶段。配置 DSL、着色器/脚本子集、代码生成模板都需要
//  #define / #ifdef / #include 这层能力。本文件实现一个确定性的行式预处理器，
//  不依赖文件系统（#include 通过函数指针回调取内容），便于测试与嵌入式复用。
//
//  支持范围
//  --------------------------------------------------------------------------
//  * `#define NAME body` 与 `#define NAME(a,b) body`（参数按逗号分隔）；
//  * 文本中的对象/函数宏展开，字符串、字符字面量与注释内不展开；
//  * `#undef`、`#ifdef`、`#ifndef`、`#if`、`#elif`、`#else`、`#endif`；
//  * `#if` 表达式支持 `defined(X)` / `defined X`、整数常量、`!`、`&&`、`||`
//    与括号；未定义标识符按 0 处理（不做完整宏展开求值）；
//  * `#include "name"` / `<name>` 通过回调读取，最多嵌套 32 层；
//  * 行尾反斜杠续行；指令行不产生输出，普通行原样（展开后）输出并补换行。
//
//  边界与错误
//  --------------------------------------------------------------------------
//  * 宏展开深度上限 64，超过返回失败；
//  * 条件未闭合、宏参数个数不匹配、#include 无回调或读取失败均返回 false，
//    错误文本写入 error；
//  * 重复 #define 直接覆盖旧定义（不报错）；#undef 不存在的名字不报错；
//  * 输出始终以 '\n' 结尾；空输入输出为空。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <cstddef>
#include <utility>
#include <vector>

namespace ASL::CodeDom
{
    /// <summary>C 风格行式预处理器。</summary>
    class Preprocessor final
    {
    public:
        /// <summary>#include 回调：返回 false 表示读取失败。</summary>
        using IncludeHandler = bool (*)(StringView name, void* context, String& content);

        /// <summary>设置 #include 回调。</summary>
        void SetIncludeHandler(IncludeHandler handler, void* context) noexcept
        {
            includeHandler_ = handler;
            includeContext_ = context;
        }

        /// <summary>定义对象宏。</summary>
        /// <param name="name">宏名。</param>
        /// <param name="body">替换体。</param>
        /// <returns>名字合法返回 true。</returns>
        bool DefineObject(StringView name, StringView body)
        {
            if (!IsIdentifier(name))
            {
                return false;
            }
            Macro macro;
            macro.Name = name.ToString();
            macro.FunctionLike = false;
            macro.Body = Trim(body).ToString();
            Store(std::move(macro));
            return true;
        }

        /// <summary>定义函数宏。</summary>
        /// <param name="name">宏名。</param>
        /// <param name="parameters">逗号分隔的参数名。</param>
        /// <param name="body">替换体。</param>
        /// <returns>名字与参数合法返回 true。</returns>
        bool DefineFunction(StringView name, StringView parameters, StringView body)
        {
            if (!IsIdentifier(name))
            {
                return false;
            }
            Macro macro;
            macro.Name = name.ToString();
            macro.FunctionLike = true;
            macro.Body = Trim(body).ToString();
            SizeType begin = 0;
            for (SizeType i = 0; i <= parameters.Length(); ++i)
            {
                if (i == parameters.Length() || parameters[i] == ',')
                {
                    const StringView piece = Trim(parameters.SubString(begin, i - begin));
                    if (!piece.IsEmpty())
                    {
                        if (!IsIdentifier(piece))
                        {
                            return false;
                        }
                        macro.Parameters.push_back(piece.ToString());
                    }
                    begin = i + 1;
                }
            }
            Store(std::move(macro));
            return true;
        }

        /// <summary>删除宏定义。</summary>
        bool Undefine(StringView name)
        {
            for (SizeType i = 0; i < macros_.size(); ++i)
            {
                if (macros_[i].Name == name)
                {
                    macros_.erase(macros_.begin() + static_cast<std::ptrdiff_t>(i));
                    return true;
                }
            }
            return false;
        }

        /// <summary>宏是否已定义。</summary>
        [[nodiscard]] bool IsDefined(StringView name) const noexcept
        {
            return Find(name) != nullptr;
        }

        /// <summary>宏数量。</summary>
        [[nodiscard]] SizeType MacroCount() const noexcept { return macros_.size(); }

        /// <summary>处理一段源码。</summary>
        /// <param name="source">源码文本。</param>
        /// <param name="output">输出文本。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>成功返回 true。</returns>
        bool Process(StringView source, String& output, String& error)
        {
            output.Clear();
            error.Clear();
            includeDepth_ = 0;
            return ProcessInternal(source, output, error);
        }

    private:
        /// <summary>宏定义。</summary>
        struct Macro final
        {
            /// <summary>字段 <c>Name</c>：保存所属类型的状态。</summary>
            String Name;
            /// <summary>字段 <c>FunctionLike</c>：保存所属类型的状态。</summary>
            bool FunctionLike = false;
            /// <summary>字段 <c>Parameters</c>：保存所属类型的状态。</summary>
            std::vector<String> Parameters;
            /// <summary>字段 <c>Body</c>：保存所属类型的状态。</summary>
            String Body;
        };

        /// <summary>条件编译栈帧。</summary>
        struct Conditional final
        {
            /// <summary>字段 <c>ParentActive</c>：保存所属类型的状态。</summary>
            bool ParentActive = true;
            /// <summary>字段 <c>Active</c>：保存所属类型的状态。</summary>
            bool Active = true;
            /// <summary>字段 <c>Taken</c>：保存所属类型的状态。</summary>
            bool Taken = false;
        };

        /// <summary>覆盖同名宏或追加。</summary>
        void Store(Macro&& macro)
        {
            for (Macro& existing : macros_)
            {
                if (existing.Name == macro.Name)
                {
                    existing = std::move(macro);
                    return;
                }
            }
            macros_.push_back(std::move(macro));
        }

        /// <summary>查找宏。</summary>
        [[nodiscard]] const Macro* Find(StringView name) const noexcept
        {
            for (const Macro& macro : macros_)
            {
                if (macro.Name == name)
                {
                    return &macro;
                }
            }
            return nullptr;
        }

        /// <summary>是否标识符。</summary>
        [[nodiscard]] static bool IsIdentifierStart(char c) noexcept
        {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
        }

        /// <summary>是否标识符字符。</summary>
        [[nodiscard]] static bool IsIdentifierPart(char c) noexcept
        {
            return IsIdentifierStart(c) || (c >= '0' && c <= '9');
        }

        /// <summary>是否完整标识符。</summary>
        [[nodiscard]] static bool IsIdentifier(StringView text) noexcept
        {
            if (text.IsEmpty() || !IsIdentifierStart(text[0]))
            {
                return false;
            }
            for (SizeType i = 1; i < text.Length(); ++i)
            {
                if (!IsIdentifierPart(text[i]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>去首尾空白。</summary>
        [[nodiscard]] static StringView Trim(StringView text) noexcept
        {
            SizeType begin = 0;
            SizeType end = text.Length();
            while (begin < end && IsSpace(text[begin]))
            {
                ++begin;
            }
            while (end > begin && IsSpace(text[end - 1]))
            {
                --end;
            }
            return text.SubString(begin, end - begin);
        }

        /// <summary>是否空白。</summary>
        [[nodiscard]] static bool IsSpace(char c) noexcept
        {
            return c == ' ' || c == '\t' || c == '\r';
        }

        /// <summary>行式处理内核（递归处理 #include）。</summary>
        bool ProcessInternal(StringView source, String& output, String& error)
        {
            if (includeDepth_ > 32)
            {
                error = "include depth exceeded";
                return false;
            }
            String joined;
            joined.Reserve(source.Length());
            const SizeType sourceLength = source.Length();
            for (SizeType i = 0; i < sourceLength; ++i)
            {
                if (source[i] == '\\' && i + 1 < source.Length()
                    && (source[i + 1] == '\n' || source[i + 1] == '\r'))
                {
                    ++i;
                    if (source[i] == '\r' && i + 1 < source.Length() && source[i + 1] == '\n')
                    {
                        ++i;
                    }
                    continue;
                }
                joined.PushBack(source[i]);
            }

            std::vector<Conditional> conditions;
            if (source.Length() == 0)
            {
                return true;
            }
            const StringView joinedView(joined);
            SizeType begin = 0;
            while (begin < joined.Length())
            {
                SizeType end = begin;
                while (end < joined.Length() && joined[end] != '\n')
                {
                    ++end;
                }
                // 注意：joined 是 String，直接调用 SubString 会返回拥有副本的临时
                // String；转成 StringView 后再取子视图，避免悬垂视图（O2 下表现为零字节）。
                const StringView line = joinedView.SubString(begin, end - begin);
                begin = (end < joined.Length()) ? end + 1 : joined.Length();

                SizeType cursor = 0;
                while (cursor < line.Length() && IsSpace(line[cursor]))
                {
                    ++cursor;
                }
                const bool active = conditions.empty() || conditions.back().Active;
                if (cursor < line.Length() && line[cursor] == '#')
                {
                    if (!HandleDirective(line.SubString(cursor + 1), conditions, output, error))
                    {
                        return false;
                    }
                    continue;
                }
                if (active)
                {
                    String expanded;
                    if (!ExpandText(line, expanded, error, 0))
                    {
                        return false;
                    }
                    output.Append(expanded);
                    output.PushBack('\n');
                }
                if (end >= joined.Length())
                {
                    break;
                }
            }
            if (!conditions.empty())
            {
                error = "unterminated #if";
                return false;
            }
            return true;
        }

        /// <summary>处理一行指令（不含 '#'）。</summary>
        bool HandleDirective(StringView rest, std::vector<Conditional>& conditions,
                             String& output, String& error)
        {
            rest = Trim(rest);
            SizeType wordEnd = 0;
            while (wordEnd < rest.Length() && IsIdentifierPart(rest[wordEnd]))
            {
                ++wordEnd;
            }
            const StringView command = rest.SubString(0, wordEnd);
            const StringView argument = Trim(rest.SubString(wordEnd, rest.Length() - wordEnd));
            const bool active = conditions.empty() || conditions.back().Active;

            if (command == "ifdef" || command == "ifndef")
            {
                const bool defined = IsIdentifier(argument) && IsDefined(argument);
                const bool value = (command == "ifdef") ? defined : !defined;
                Conditional frame;
                frame.ParentActive = active;
                frame.Active = active && value;
                frame.Taken = value;
                conditions.push_back(frame);
                return true;
            }
            if (command == "if")
            {
                bool value = false;
                if (!EvaluateCondition(argument, value, error))
                {
                    return false;
                }
                Conditional frame;
                frame.ParentActive = active;
                frame.Active = active && value;
                frame.Taken = value;
                conditions.push_back(frame);
                return true;
            }
            if (command == "elif")
            {
                if (conditions.empty())
                {
                    error = "#elif without #if";
                    return false;
                }
                Conditional& frame = conditions.back();
                if (!frame.ParentActive || frame.Taken)
                {
                    frame.Active = false;
                    return true;
                }
                bool value = false;
                if (!EvaluateCondition(argument, value, error))
                {
                    return false;
                }
                frame.Active = value;
                frame.Taken = value;
                return true;
            }
            if (command == "else")
            {
                if (conditions.empty())
                {
                    error = "#else without #if";
                    return false;
                }
                Conditional& frame = conditions.back();
                frame.Active = frame.ParentActive && !frame.Taken;
                frame.Taken = true;
                return true;
            }
            if (command == "endif")
            {
                if (conditions.empty())
                {
                    error = "#endif without #if";
                    return false;
                }
                conditions.pop_back();
                return true;
            }
            if (!active)
            {
                return true;   // 非活动分支中的 define/undef/include 全部忽略
            }
            if (command == "define")
            {
                return HandleDefine(argument, error);
            }
            if (command == "undef")
            {
                if (!IsIdentifier(argument))
                {
                    error = "invalid macro name";
                    return false;
                }
                (void)Undefine(argument);
                return true;
            }
            if (command == "include")
            {
                return HandleInclude(argument, output, error);
            }
            error = "unknown directive";
            return false;
        }

        /// <summary>处理 #define。</summary>
        bool HandleDefine(StringView argument, String& error)
        {
            if (argument.IsEmpty() || !IsIdentifierStart(argument[0]))
            {
                error = "invalid macro name";
                return false;
            }
            SizeType nameEnd = 1;
            while (nameEnd < argument.Length() && IsIdentifierPart(argument[nameEnd]))
            {
                ++nameEnd;
            }
            const StringView name = argument.SubString(0, nameEnd);
            if (nameEnd < argument.Length() && argument[nameEnd] == '(')
            {
                return HandleDefineFunction(name, argument.SubString(nameEnd, argument.Length() - nameEnd),
                                            error);
            }
            Macro macro;
            macro.Name = name.ToString();
            macro.FunctionLike = false;
            macro.Body = Trim(argument.SubString(nameEnd, argument.Length() - nameEnd)).ToString();
            Store(std::move(macro));
            return true;
        }

        /// <summary>处理函数宏定义（参数部分以 '(' 开头）。</summary>
        bool HandleDefineFunction(StringView name, StringView tail, String& error)
        {
            SizeType close = 1;
            while (close < tail.Length() && tail[close] != ')')
            {
                ++close;
            }
            if (close >= tail.Length())
            {
                error = "missing ')' in macro parameters";
                return false;
            }
            Macro macro;
            macro.Name = name.ToString();
            macro.FunctionLike = true;
            const StringView parameters = tail.SubString(1, close - 1);
            SizeType begin = 0;
            for (SizeType i = 0; i <= parameters.Length(); ++i)
            {
                if (i == parameters.Length() || parameters[i] == ',')
                {
                    const StringView piece = Trim(parameters.SubString(begin, i - begin));
                    if (!piece.IsEmpty())
                    {
                        if (!IsIdentifier(piece))
                        {
                            error = "invalid macro parameter";
                            return false;
                        }
                        macro.Parameters.push_back(piece.ToString());
                    }
                    begin = i + 1;
                }
            }
            macro.Body = Trim(tail.SubString(close + 1, tail.Length() - close - 1)).ToString();
            Store(std::move(macro));
            return true;
        }

        /// <summary>处理 #include。</summary>
        bool HandleInclude(StringView argument, String& output, String& error)
        {
            if (argument.Length() < 2)
            {
                error = "invalid #include";
                return false;
            }
            const char opener = argument[0];
            const char closer = (opener == '"') ? '"' : (opener == '<' ? '>' : '\0');
            if (closer == '\0' || argument[argument.Length() - 1] != closer)
            {
                error = "invalid #include";
                return false;
            }
            if (includeHandler_ == nullptr)
            {
                error = "#include without handler";
                return false;
            }
            const StringView name = argument.SubString(1, argument.Length() - 2);
            String content;
            if (!includeHandler_(name, includeContext_, content))
            {
                error = "#include failed";
                return false;
            }
            ++includeDepth_;
            const bool ok = ProcessInternal(content, output, error);
            --includeDepth_;
            return ok;
        }

        /// <summary>展开文本中的宏（字符串/字符/注释内不展开）。</summary>
        bool ExpandText(StringView text, String& output, String& error, SizeType depth)
        {
            if (depth > 64)
            {
                error = "macro expansion too deep";
                return false;
            }
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char c = text[i];
                if (c == '"' || c == '\'')
                {
                    const char quote = c;
                    output.PushBack(c);
                    ++i;
                    while (i < text.Length())
                    {
                        output.PushBack(text[i]);
                        if (text[i] == '\\' && i + 1 < text.Length())
                        {
                            ++i;
                            output.PushBack(text[i]);
                        }
                        else if (text[i] == quote)
                        {
                            break;
                        }
                        ++i;
                    }
                    continue;
                }
                if (c == '/' && i + 1 < text.Length() && text[i + 1] == '/')
                {
                    output.Append(text.SubString(i, text.Length() - i));
                    return true;
                }
                if (c == '/' && i + 1 < text.Length() && text[i + 1] == '*')
                {
                    const SizeType end = FindBlockCommentEnd(text, i + 2);
                    if (end == text.Length())
                    {
                        output.Append(text.SubString(i, text.Length() - i));
                        return true;
                    }
                    output.Append(text.SubString(i, end - i));
                    i = end - 1;
                    continue;
                }
                if (!IsIdentifierStart(c))
                {
                    output.PushBack(c);
                    continue;
                }
                SizeType end = i + 1;
                while (end < text.Length() && IsIdentifierPart(text[end]))
                {
                    ++end;
                }
                const StringView name = text.SubString(i, end - i);
                const Macro* macro = Find(name);
                if (macro == nullptr)
                {
                    output.Append(name);
                    i = end - 1;
                    continue;
                }
                if (!macro->FunctionLike)
                {
                    if (!ExpandText(macro->Body, output, error, depth + 1))
                    {
                        return false;
                    }
                    i = end - 1;
                    continue;
                }
                SizeType open = end;
                while (open < text.Length() && IsSpace(text[open]))
                {
                    ++open;
                }
                if (open >= text.Length() || text[open] != '(')
                {
                    output.Append(name);
                    i = end - 1;
                    continue;
                }
                std::vector<String> arguments;
                SizeType close = 0;
                if (!ParseArguments(text, open, arguments, close, error))
                {
                    return false;
                }
                if (arguments.size() != macro->Parameters.size())
                {
                    error = "macro argument count mismatch";
                    return false;
                }
                String substituted;
                if (!Substitute(macro->Body, macro->Parameters, arguments, substituted, error))
                {
                    return false;
                }
                String expanded;
                if (!ExpandText(substituted, expanded, error, depth + 1))
                {
                    return false;
                }
                output.Append(expanded);
                i = close;
            }
            return true;
        }

        /// <summary>找到块注释结束位置（返回 '*/' 之后；未闭合返回长度）。</summary>
        [[nodiscard]] static SizeType FindBlockCommentEnd(StringView text, SizeType begin) noexcept
        {
            for (SizeType i = begin; i + 1 < text.Length(); ++i)
            {
                if (text[i] == '*' && text[i + 1] == '/')
                {
                    return i + 2;
                }
            }
            return text.Length();
        }

        /// <summary>解析函数宏实参（open 指向 '('）。</summary>
        static bool ParseArguments(StringView text, SizeType open, std::vector<String>& arguments,
                                   SizeType& close, String& error)
        {
            SizeType depth = 0;
            SizeType begin = open + 1;
            for (SizeType i = open + 1; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c == '"' || c == '\'')
                {
                    const char quote = c;
                    ++i;
                    const SizeType textLength = text.Length();
                    while (i < textLength)
                    {
                        if (text[i] == '\\' && i + 1 < text.Length())
                        {
                            i += 2;
                            continue;
                        }
                        if (text[i] == quote)
                        {
                            break;
                        }
                        ++i;
                    }
                    continue;
                }
                if (c == '(')
                {
                    ++depth;
                }
                else if (c == ')')
                {
                    if (depth == 0)
                    {
                        arguments.push_back(Trim(text.SubString(begin, i - begin)).ToString());
                        close = i;
                        return true;
                    }
                    --depth;
                }
                else if (c == ',' && depth == 0)
                {
                    arguments.push_back(Trim(text.SubString(begin, i - begin)).ToString());
                    begin = i + 1;
                }
            }
            error = "unterminated macro call";
            return false;
        }

        /// <summary>把宏体中的参数名替换为实参。</summary>
        static bool Substitute(StringView body, const std::vector<String>& parameters,
                               const std::vector<String>& arguments, String& output, String& error)
        {
            (void)error;
            const SizeType bodyLength = body.Length();
            for (SizeType i = 0; i < bodyLength; ++i)
            {
                const char c = body[i];
                if (!IsIdentifierStart(c))
                {
                    output.PushBack(c);
                    continue;
                }
                SizeType end = i + 1;
                while (end < body.Length() && IsIdentifierPart(body[end]))
                {
                    ++end;
                }
                const StringView name = body.SubString(i, end - i);
                bool replaced = false;
                const SizeType parametersSize = parameters.size();
                for (SizeType p = 0; p < parametersSize; ++p)
                {
                    if (parameters[p] == name)
                    {
                        output.Append(arguments[p]);
                        replaced = true;
                        break;
                    }
                }
                if (!replaced)
                {
                    output.Append(name);
                }
                i = end - 1;
            }
            return true;
        }

        /// <summary>求值 #if 条件。</summary>
        bool EvaluateCondition(StringView text, bool& value, String& error)
        {
            ConditionParser parser{text, 0, *this};
            const bool ok = parser.ParseOr(value);
            if (!ok)
            {
                error = "invalid #if expression";
                return false;
            }
            parser.SkipSpace();
            if (parser.Position != text.Length())
            {
                error = "trailing characters in #if";
                return false;
            }
            return true;
        }

        /// <summary>#if 表达式递归下降解析器。</summary>
        struct ConditionParser final
        {
            /// <summary>字段 <c>Text</c>：保存所属类型的状态。</summary>
            StringView Text;
            /// <summary>字段 <c>Position</c>：保存所属类型的状态。</summary>
            SizeType Position;
            /// <summary>字段 <c>Owner</c>：保存所属类型的状态。</summary>
            const Preprocessor& Owner;

            /// <summary>跳过空白。</summary>
            void SkipSpace() noexcept
            {
                while (Position < Text.Length()
                    && (Text[Position] == ' ' || Text[Position] == '\t'))
                {
                    ++Position;
                }
            }

            /// <summary>匹配关键字。</summary>
            bool Match(StringView word) noexcept
            {
                SkipSpace();
                if (Position + word.Length() > Text.Length())
                {
                    return false;
                }
                for (SizeType i = 0; i < word.Length(); ++i)
                {
                    if (Text[Position + i] != word[i])
                    {
                        return false;
                    }
                }
                const SizeType next = Position + word.Length();
                if (next < Text.Length() && IsIdentifierPart(Text[next]))
                {
                    return false;
                }
                Position = next;
                return true;
            }

            /// <summary>Or := And ('||' And)*</summary>
            bool ParseOr(bool& value)
            {
                if (!ParseAnd(value))
                {
                    return false;
                }
                for (;;)
                {
                    SkipSpace();
                    if (Position + 1 >= Text.Length() || Text[Position] != '|'
                        || Text[Position + 1] != '|')
                    {
                        return true;
                    }
                    Position += 2;
                    bool right = false;
                    if (!ParseAnd(right))
                    {
                        return false;
                    }
                    value = value || right;
                }
            }

            /// <summary>And := Unary ('&amp;&amp;' Unary)*</summary>
            bool ParseAnd(bool& value)
            {
                if (!ParseUnary(value))
                {
                    return false;
                }
                for (;;)
                {
                    SkipSpace();
                    if (Position + 1 >= Text.Length() || Text[Position] != '&'
                        || Text[Position + 1] != '&')
                    {
                        return true;
                    }
                    Position += 2;
                    bool right = false;
                    if (!ParseUnary(right))
                    {
                        return false;
                    }
                    value = value && right;
                }
            }

            /// <summary>Unary := '!' Unary | Primary</summary>
            bool ParseUnary(bool& value)
            {
                SkipSpace();
                if (Position < Text.Length() && Text[Position] == '!')
                {
                    ++Position;
                    bool inner = false;
                    if (!ParseUnary(inner))
                    {
                        return false;
                    }
                    value = !inner;
                    return true;
                }
                return ParsePrimary(value);
            }

            /// <summary>Primary := '(' Or ')' | 整数 | defined(...) | 标识符</summary>
            bool ParsePrimary(bool& value)
            {
                SkipSpace();
                if (Position >= Text.Length())
                {
                    return false;
                }
                if (Text[Position] == '(')
                {
                    ++Position;
                    if (!ParseOr(value))
                    {
                        return false;
                    }
                    SkipSpace();
                    if (Position >= Text.Length() || Text[Position] != ')')
                    {
                        return false;
                    }
                    ++Position;
                    return true;
                }
                if (Text[Position] >= '0' && Text[Position] <= '9')
                {
                    UInt64 number = 0;
                    while (Position < Text.Length() && Text[Position] >= '0'
                        && Text[Position] <= '9')
                    {
                        number = number * 10 + static_cast<UInt64>(Text[Position] - '0');
                        ++Position;
                    }
                    value = number != 0;
                    return true;
                }
                if (IsIdentifierStart(Text[Position]))
                {
                    SizeType end = Position + 1;
                    while (end < Text.Length() && IsIdentifierPart(Text[end]))
                    {
                        ++end;
                    }
                    const StringView word = Text.SubString(Position, end - Position);
                    Position = end;
                    if (word == "defined")
                    {
                        SkipSpace();
                        const bool parentheses = Position < Text.Length() && Text[Position] == '(';
                        if (parentheses)
                        {
                            ++Position;
                            SkipSpace();
                        }
                        if (Position >= Text.Length() || !IsIdentifierStart(Text[Position]))
                        {
                            return false;
                        }
                        SizeType nameEnd = Position + 1;
                        while (nameEnd < Text.Length() && IsIdentifierPart(Text[nameEnd]))
                        {
                            ++nameEnd;
                        }
                        const StringView name = Text.SubString(Position, nameEnd - Position);
                        Position = nameEnd;
                        if (parentheses)
                        {
                            SkipSpace();
                            if (Position >= Text.Length() || Text[Position] != ')')
                            {
                                return false;
                            }
                            ++Position;
                        }
                        value = Owner.IsDefined(name);
                        return true;
                    }
                    value = false;   // 未定义标识符按 0 处理
                    return true;
                }
                return false;
            }
        };

        std::vector<Macro> macros_;
        IncludeHandler includeHandler_ = nullptr;
        void* includeContext_ = nullptr;
        SizeType includeDepth_ = 0;
    };
}  // namespace ASL::CodeDom
