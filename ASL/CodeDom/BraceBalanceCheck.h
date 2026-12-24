// ASL/CodeDom/BraceBalanceCheck.h
// 源码花括号平衡校验
#ifndef ASL_CODEDOM_BRACEBALANCECHECK_H
#define ASL_CODEDOM_BRACEBALANCECHECK_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::CodeDom
{
    /// <summary>源码花括号平衡校验工具。</summary>
    class BraceBalanceCheck final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BraceBalanceCheck() = delete;
        /// <summary>校验源码花括号是否配对，跳过字符串与注释。</summary>
        /// <param name="source">源码文本。</param>
        /// <param name="depth">输出结束时剩余深度。</param>
        /// <returns>花括号平衡返回 true。</returns>
        [[nodiscard]] static bool Check(StringView source, SizeType& depth)
        {
            SizeType current = 0;
            bool inString = false, inLineComment = false, inBlockComment = false;
            const SizeType sourceLength = source.Length();
            for (SizeType i = 0; i < sourceLength; ++i)
            {
                const char ch = source[i];
                const char next = i + 1 < source.Length() ? source[i + 1] : '\0';
                if (inLineComment)
                {
                    if (ch == '\n') { inLineComment = false; }
                    continue;
                }
                if (inBlockComment)
                {
                    if (ch == '*' && next == '/') { inBlockComment = false; ++i; }
                    continue;
                }
                if (inString)
                {
                    if (ch == '\\') { ++i; }
                    else if (ch == '"') { inString = false; }
                    continue;
                }
                if (ch == '/' && next == '/') { inLineComment = true; ++i; }
                else if (ch == '/' && next == '*') { inBlockComment = true; ++i; }
                else if (ch == '"') { inString = true; }
                else if (ch == '{') { ++current; }
                else if (ch == '}')
                {
                    if (current == 0) { depth = 0; return false; }
                    --current;
                }
            }
            depth = current;
            return current == 0;
        }
    };
}
#endif  // ASL_CODEDOM_BRACEBALANCECHECK_H
