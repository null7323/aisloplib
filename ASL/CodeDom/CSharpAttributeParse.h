// ASL/CodeDom/CSharpAttributeParse.h
// C# 特性行解析工具
#ifndef ASL_CODEDOM_CSHARPATTRIBUTEPARSE_H
#define ASL_CODEDOM_CSHARPATTRIBUTEPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::CodeDom
{
    /// <summary>C# 特性行解析工具。</summary>
    class CSharpAttributeParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CSharpAttributeParse() = delete;
        /// <summary>解析 [Attr(1, "x")] 形式的单行特性。</summary>
        /// <param name="line">输入行。</param>
        /// <param name="name">输出特性名。</param>
        /// <param name="argCount">输出参数个数。</param>
        /// <returns>格式合法返回 true。</returns>
        static bool ParseAttributeLine(StringView line, StringView& name, SizeType& argCount)
        {
            SizeType i = 0;
            while (i < line.Length() && (line[i] == ' ' || line[i] == '\t')) { ++i; }
            if (i >= line.Length() || line[i] != '[') { return false; }
            ++i;
            while (i < line.Length() && (line[i] == ' ' || line[i] == '\t')) { ++i; }
            const SizeType start = i;
            while (i < line.Length() && (line[i] == '_' || (line[i] >= 'a' && line[i] <= 'z') || (line[i] >= 'A' && line[i] <= 'Z') || (line[i] >= '0' && line[i] <= '9') || line[i] == '.')) { ++i; }
            if (i == start) { return false; }
            name = line.SubView(start, i - start);
            argCount = 0;
            while (i < line.Length() && line[i] == ' ') { ++i; }
            if (i < line.Length() && line[i] == '(')
            {
                int depth = 1; ++i;
                bool hasArgument = false;
                while (i < line.Length() && depth > 0)
                {
                    const char ch = line[i];
                    if (ch == '"')
                    {
                        ++i;
                        while (i < line.Length() && line[i] != '"') { if (line[i] == '\\') { ++i; } ++i; }
                    }
                    else if (ch == '(') { ++depth; }
                    else if (ch == ')') { --depth; if (depth == 0) { break; } }
                    else if (ch == ',' && depth == 1) { ++argCount; }
                    if (depth > 0 && ch != ' ' && ch != '\t') { hasArgument = true; }
                    ++i;
                }
                if (depth != 0) { return false; }
                if (hasArgument) { ++argCount; }
                ++i;
                while (i < line.Length() && line[i] == ' ') { ++i; }
            }
            return i < line.Length() && line[i] == ']';
        }
        /// <summary>是否以方括号开头。</summary>
        /// <param name="line">输入行。</param>
        /// <returns>是则 true。</returns>
        [[nodiscard]] static bool IsAttributeLine(StringView line) noexcept
        {
            SizeType i = 0;
            while (i < line.Length() && (line[i] == ' ' || line[i] == '\t')) { ++i; }
            return i < line.Length() && line[i] == '[';
        }
        /// <summary>移除所有方括号特性片段（忽略引号内方括号）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType StripAll(StringView text, String& output)
        {
            output.Clear();
            SizeType i = 0;
            while (i < text.Length())
            {
                if (text[i] == '[')
                {
                    int depth = 1; ++i;
                    while (i < text.Length() && depth > 0)
                    {
                        if (text[i] == '"')
                        {
                            ++i;
                            while (i < text.Length() && text[i] != '"') { ++i; }
                            if (i < text.Length()) { ++i; }
                            continue;
                        }
                        if (text[i] == '[') { ++depth; } else if (text[i] == ']') { --depth; }
                        ++i;
                    }
                    continue;
                }
                output.PushBack(text[i++]);
            }
            return output.Length();
        }
    };
}
#endif  // ASL_CODEDOM_CSHARPATTRIBUTEPARSE_H
