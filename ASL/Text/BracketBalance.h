// ASL/Text/BracketBalance.h
// 括号配对检查：支持 () [] {} 与引号/注释忽略
#ifndef ASL_TEXT_BRACKETBALANCE_H
#define ASL_TEXT_BRACKETBALANCE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>括号配对检查工具。</summary>
    class BracketBalance final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BracketBalance() = delete;
        /// <summary>判断括号、方括号与花括号是否严格配对。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="ignoreQuotes">是否忽略单/双引号内内容。</param>
        /// <returns>配对合法返回 true。</returns>
        [[nodiscard]] static bool IsBalanced(StringView text, bool ignoreQuotes = true)
        {
            char stack[256];
            SizeType depth = 0;
            char quote = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char ch = text[i];
                if (quote != 0)
                {
                    if (ch == '\\' && i + 1 < text.Length()) { ++i; continue; }
                    if (ch == quote) { quote = 0; }
                    continue;
                }
                if (ignoreQuotes && (ch == '\'' || ch == '"')) { quote = ch; continue; }
                if (ch == '(' || ch == '[' || ch == '{')
                {
                    if (depth >= 256) { return false; }
                    stack[depth++] = ch;
                }
                else if (ch == ')' || ch == ']' || ch == '}')
                {
                    if (depth == 0) { return false; }
                    const char open = stack[--depth];
                    if ((ch == ')' && open != '(') || (ch == ']' && open != '[') ||
                        (ch == '}' && open != '{'))
                    {
                        return false;
                    }
                }
            }
            return depth == 0 && quote == 0;
        }
    };
}
#endif  // ASL_TEXT_BRACKETBALANCE_H
