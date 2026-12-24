// ============================================================================
//  ASL/Formats/Makefile.h
//  Makefile 读写（变量/规则/配方子集）
//
//    * 解析 = / := / ?= / += 变量赋值与目标: 依赖规则；
//    * 收集 Tab 起始的配方行，支持反斜杠续行与 # 注释；
//    * 写出规范形式；配方无目标/空变量名报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_MAKEFILE_H
#define ASL_FORMATS_MAKEFILE_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>Makefile 变量赋值。</summary>
    struct MakeVariable final
    {
        /// <summary>变量名。</summary>
        String Name;
        /// <summary>赋值运算符（=、:=、?=、+=）。</summary>
        String Operator;
        /// <summary>值文本。</summary>
        String Value;
    };

    /// <summary>Makefile 规则。</summary>
    struct MakeRule final
    {
        /// <summary>目标名。</summary>
        String Target;
        /// <summary>依赖列表。</summary>
        Collections::List<String> Prerequisites;
        /// <summary>Tab 起始的配方行（保留前导 Tab）。</summary>
        Collections::List<String> Recipe;
    };

    /// <summary>Makefile 文档。</summary>
    struct MakeDocument final
    {
        /// <summary>变量赋值列表。</summary>
        Collections::List<MakeVariable> Variables;
        /// <summary>规则列表。</summary>
        Collections::List<MakeRule> Rules;
    };

    /// <summary>Makefile 解析与写出。</summary>
    class Makefile final
    {
    public:
        /// <summary>解析 Makefile 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, MakeDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            MakeDocument document;
            MakeRule* current = nullptr;
            SizeType start = 0;
            Int32 line = 0;
            String pending;
            while (start <= text.Length())
            {
                ++line;
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                StringView content(text.Data() + start, end - start);
                if (end < text.Length() && text[end] == '\r' && end + 1 < text.Length() &&
                    text[end + 1] == '\n') { start = end + 2; }
                else if (end < text.Length()) { start = end + 1; }
                else { start = text.Length() + 1; }
                if (!pending.IsEmpty() && !content.IsEmpty() && content[0] == '\t')
                {
                    pending.Append(content);
                    continue;
                }
                String full;
                if (pending.IsEmpty()) { full = String(content); }
                else
                {
                    StringView cont = content;
                    while (!cont.IsEmpty() && (cont[0] == ' ' || cont[0] == '\t'))
                    {
                        cont = StringView(cont.Data() + 1, cont.Length() - 1);
                    }
                    pending.Append(cont);
                    full = std::move(pending);
                    pending = String();
                }
                StringView lineView(full);
                if (lineView.IsEmpty() || lineView[0] == '#') { continue; }
                if (lineView[0] == '\t')
                {
                    if (current == nullptr) { return Fail(error, line, "recipe without rule"); }
                    current->Recipe.PushBack(String(lineView));
                    continue;
                }
                const bool continuation = !lineView.IsEmpty() &&
                                          lineView[lineView.Length() - 1] == '\\';
                if (continuation)
                {
                    pending = String(StringView(lineView.Data(), lineView.Length() - 1).TrimEnd());
                    pending.PushBack(' ');
                    continue;
                }
                const SizeType assign = FindAssign(lineView);
                if (assign != InvalidIndex)
                {
                    MakeVariable var;
                    var.Name = String(StringView(lineView.Data(), assign).Trim());
                    if (var.Name.IsEmpty()) { return Fail(error, line, "empty variable name"); }
                    SizeType opLen = 1;
                    if (lineView[assign] == ':' || lineView[assign] == '?' ||
                        lineView[assign] == '+')
                    {
                        opLen = assign + 1 < lineView.Length() && lineView[assign + 1] == '='
                                    ? 2 : 0;
                    }
                    if (opLen == 0) { return Fail(error, line, "invalid assignment"); }
                    var.Operator = String(StringView(lineView.Data() + assign, opLen));
                    var.Value = String(StringView(lineView.Data() + assign + opLen,
                                                  lineView.Length() - assign - opLen).Trim());
                    document.Variables.PushBack(std::move(var));
                    current = nullptr;
                    continue;
                }
                const SizeType colon = lineView.IndexOf(':');
                if (colon == InvalidIndex || colon == 0)
                {
                    return Fail(error, line, "missing target or assignment");
                }
                MakeRule rule;
                rule.Target = String(StringView(lineView.Data(), colon).Trim());
                StringView deps(lineView.Data() + colon + 1, lineView.Length() - colon - 1);
                SizeType i = 0;
                while (i < deps.Length())
                {
                    while (i < deps.Length() && (deps[i] == ' ' || deps[i] == '\t')) { ++i; }
                    if (i >= deps.Length()) { break; }
                    const SizeType begin = i;
                    while (i < deps.Length() && deps[i] != ' ' && deps[i] != '\t') { ++i; }
                    rule.Prerequisites.PushBack(String(StringView(deps.Data() + begin, i - begin)));
                }
                document.Rules.PushBack(std::move(rule));
                current = &document.Rules[document.Rules.Count() - 1];
            }
            if (!pending.IsEmpty()) { return Fail(error, line, "dangling continuation"); }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 Makefile 文本。</summary>
        /// <param name="document">Makefile 文档。</param>
        /// <returns>Makefile 文本；条目非法时返回空串。</returns>
        [[nodiscard]] static String Write(const MakeDocument& document)
        {
            String output;
            for (const MakeVariable& var : document.Variables)
            {
                if (var.Name.IsEmpty() || var.Operator.IsEmpty()) { return String(); }
                output.Append(var.Name);
                output.PushBack(' ');
                output.Append(var.Operator);
                output.PushBack(' ');
                output.Append(var.Value);
                output.PushBack('\n');
            }
            for (const MakeRule& rule : document.Rules)
            {
                if (rule.Target.IsEmpty()) { return String(); }
                output.Append(rule.Target);
                output.PushBack(':');
                for (const String& dep : rule.Prerequisites)
                {
                    output.PushBack(' ');
                    output.Append(dep);
                }
                output.PushBack('\n');
                for (const String& recipe : rule.Recipe)
                {
                    output.Append(recipe.StartsWith(StringView("\t")) ? recipe
                                                                      : String("\t") + recipe);
                    output.PushBack('\n');
                }
            }
            return output;
        }

    private:
        static bool Fail(String* error, Int32 line, const char* message)
        {
            if (error == nullptr) { return false; }
            String text("line ");
            char buffer[16];
            int n = 0;
            Int32 value = line;
            do { buffer[n++] = static_cast<char>('0' + value % 10); value /= 10; } while (value > 0);
            while (n > 0) { text.PushBack(buffer[--n]); }
            text.Append(String(": "));
            text.Append(String(message));
            *error = std::move(text);
            return false;
        }

        [[nodiscard]] static SizeType FindAssign(StringView line)
        {
            const SizeType lineLength = line.Length();
            for (SizeType i = 0; i < lineLength; ++i)
            {
                if (line[i] == '=') { return i; }
                if (line[i] == ':' || line[i] == '?' || line[i] == '+')
                {
                    if (i + 1 < line.Length() && line[i + 1] == '=') { return i; }
                }
            }
            return InvalidIndex;
        }
    };
}  // namespace ASL::Formats
#endif
