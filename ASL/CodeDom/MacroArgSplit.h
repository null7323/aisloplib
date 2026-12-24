// ASL/CodeDom/MacroArgSplit.h
// 宏参数列表拆分工具
#ifndef ASL_CODEDOM_MACROARGSPLIT_H
#define ASL_CODEDOM_MACROARGSPLIT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::CodeDom
{
    /// <summary>宏参数列表拆分工具内核。</summary>
    class MacroArgSplit final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MacroArgSplit() = delete;
        /// <summary>按顶层逗号拆分宏实参（忽略括号与引号内逗号）。</summary>
        /// <param name="args">参数列表文本。</param>
        /// <param name="output">输出参数视图数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>参数个数，括号不配对或容量不足返回 0。</returns>
        static SizeType Split(StringView args, StringView* output, SizeType capacity)
        {
            int depth = 0;
            char quote = '\0';
            SizeType count = 0, start = 0;
            for (SizeType i = 0; i <= args.Length(); ++i)
            {
                if (i < args.Length())
                {
                    const char ch = args[i];
                    if (quote != '\0')
                    {
                        if (ch == '\\' && i + 1 < args.Length()) { ++i; }
                        else if (ch == quote) { quote = '\0'; }
                        continue;
                    }
                    if (ch == '"' || ch == '\'') { quote = ch; continue; }
                    if (ch == '(') { ++depth; continue; }
                    if (ch == ')')
                    {
                        if (depth == 0) { return 0; }
                        --depth; continue;
                    }
                    if (ch == ',' && depth == 0)
                    {
                        if (count >= capacity) { return 0; }
                        output[count++] = args.SubView(start, i - start);
                        start = i + 1;
                    }
                }
                else
                {
                    if (depth != 0 || quote != '\0') { return 0; }
                    if (count >= capacity) { return 0; }
                    output[count++] = args.SubView(start, i - start);
                }
            }
            return count;
        }
        /// <summary>统计宏实参个数。</summary>
        /// <param name="args">参数列表文本。</param>
        /// <returns>参数个数，非法返回 0。</returns>
        [[nodiscard]] static SizeType Count(StringView args) noexcept
        {
            int depth = 0; char quote = '\0'; SizeType count = 1;
            const SizeType argsLength = args.Length();
            for (SizeType i = 0; i < argsLength; ++i)
            {
                const char ch = args[i];
                if (quote != '\0')
                {
                    if (ch == '\\' && i + 1 < args.Length()) { ++i; }
                    else if (ch == quote) { quote = '\0'; }
                    continue;
                }
                if (ch == '"' || ch == '\'') { quote = ch; }
                else if (ch == '(') { ++depth; }
                else if (ch == ')') { if (depth == 0) { return 0; } --depth; }
                else if (ch == ',' && depth == 0) { ++count; }
            }
            return (depth == 0 && quote == '\0') ? count : 0;
        }
    };
}
#endif  // ASL_CODEDOM_MACROARGSPLIT_H
