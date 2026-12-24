// ASL/CodeDom/NamespaceDepth.h
// 命名空间大括号深度
#ifndef ASL_CODEDOM_NAMESPACEDEPTH_H
#define ASL_CODEDOM_NAMESPACEDEPTH_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::CodeDom
{
    /// <summary>命名空间大括号深度工具。</summary>
    class NamespaceDepth final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NamespaceDepth() = delete;
        /// <summary>扫描源码中的最大花括号嵌套深度，跳过字符串与注释。</summary>
        /// <param name="source">源码文本。</param>
        /// <returns>最大嵌套层数。</returns>
        [[nodiscard]] static SizeType Count(StringView source)
        {
            SizeType depth = 0, best = 0;
            bool inString = false, inLineComment = false, inBlockComment = false;
            const SizeType sourceLength = source.Length();
            for (SizeType i = 0; i < sourceLength; ++i)
            {
                const char ch = source[i];
                const char next = i + 1 < source.Length() ? source[i + 1] : '\0';
                if (inLineComment) { if (ch == '\n') { inLineComment = false; } continue; }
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
                else if (ch == '{') { ++depth; if (depth > best) { best = depth; } }
                else if (ch == '}') { if (depth > 0) { --depth; } }
            }
            return best;
        }
    };
}
#endif  // ASL_CODEDOM_NAMESPACEDEPTH_H
