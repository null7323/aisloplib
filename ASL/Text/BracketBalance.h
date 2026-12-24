// ASL/Text/BracketBalance.h
// 括号配对检查：支持 () [] {} 与引号/注释忽略
#ifndef ASL_TEXT_BRACKETBALANCE_H
#define ASL_TEXT_BRACKETBALANCE_H
#include "../Core/Types.h"
#include "../String.h"
#include <vector>
namespace ASL::Text
{
    /// <summary>括号配对检查工具。</summary>
    class BracketBalance final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BracketBalance() = delete;
        /// <summary>判断括号、方括号与花括号是否严格配对，忽略字符串与注释。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="ignoreQuotes">是否忽略单/双引号内内容。</param>
        /// <returns>配对合法返回 true。</returns>
        [[nodiscard]] static bool IsBalanced(StringView text, bool ignoreQuotes = true)
        {
            std::vector<char> stack;
            char quote = 0;
            bool lineComment = false;
            bool blockComment = false;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (lineComment)
                {
                    if (ch == '\n') { lineComment = false; }
                    continue;
                }
                if (blockComment)
                {
                    if (ch == '*' && i + 1 < text.Length() && text[i + 1] == '/')
                    {
                        blockComment = false;
                        ++i;
                    }
                    continue;
                }
                if (quote != 0)
                {
                    if (ch == '\\' && i + 1 < text.Length()) { ++i; continue; }
                    if (ch == quote) { quote = 0; }
                    continue;
                }
                if (ch == '/' && i + 1 < text.Length())
                {
                    if (text[i + 1] == '/') { lineComment = true; ++i; continue; }
                    if (text[i + 1] == '*') { blockComment = true; ++i; continue; }
                }
                if (ignoreQuotes && (ch == '\'' || ch == '"')) { quote = ch; continue; }
                if (ch == '(' || ch == '[' || ch == '{')
                {
                    stack.push_back(ch);
                }
                else if (ch == ')' || ch == ']' || ch == '}')
                {
                    if (stack.empty()) { return false; }
                    const char open = stack.back();
                    stack.pop_back();
                    if ((ch == ')' && open != '(') || (ch == ']' && open != '[') ||
                        (ch == '}' && open != '{'))
                    {
                        return false;
                    }
                }
            }
            return stack.empty() && quote == 0 && !blockComment;
        }
    };
}
#endif  // ASL_TEXT_BRACKETBALANCE_H
