// ASL/CodeDom/TokenScanKernels.h
// 源码词法扫描内核
#ifndef ASL_CODEDOM_TOKENSCANKERNELS_H
#define ASL_CODEDOM_TOKENSCANKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::CodeDom
{
    /// <summary>源码词法扫描内核工具。</summary>
    class TokenScanKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TokenScanKernels() = delete;
        /// <summary>判断是否可作为标识符首字符。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsIdentifierStart(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
        }
        /// <summary>判断是否可作为标识符后续字符。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsIdentifierPart(char ch) noexcept
        {
            return IsIdentifierStart(ch) || (ch >= '0' && ch <= '9');
        }
        /// <summary>扫描标识符并输出结束偏移。</summary>
        /// <param name="text">源码文本。</param>
        /// <param name="start">起始下标。</param>
        /// <param name="end">输出结束下标（不含）。</param>
        /// <returns>起始位置为标识符首字符返回 true。</returns>
        [[nodiscard]] static bool ScanIdentifier(StringView text, SizeType start,
                                                   SizeType& end) noexcept
        {
            end = start;
            if (start >= text.Length() || !IsIdentifierStart(text[start])) { return false; }
            ++end;
            while (end < text.Length() && IsIdentifierPart(text[end])) { ++end; }
            return true;
        }
        /// <summary>扫描十进制数字字面量并输出结束偏移。</summary>
        /// <param name="text">源码文本。</param>
        /// <param name="start">起始下标。</param>
        /// <param name="end">输出结束下标（不含）。</param>
        /// <returns>起始位置为数字返回 true。</returns>
        [[nodiscard]] static bool ScanNumber(StringView text, SizeType start, SizeType& end) noexcept
        {
            end = start;
            if (start >= text.Length() || text[start] < '0' || text[start] > '9') { return false; }
            while (end < text.Length() && text[end] >= '0' && text[end] <= '9') { ++end; }
            if (end < text.Length() && text[end] == '.')
            {
                SizeType fraction = end + 1;
                if (fraction < text.Length() && text[fraction] >= '0' && text[fraction] <= '9')
                {
                    end = fraction;
                    while (end < text.Length() && text[end] >= '0' && text[end] <= '9') { ++end; }
                }
            }
            return true;
        }
        /// <summary>剥离 // 与 /* */ 注释，保留字符串与换行。</summary>
        /// <param name="source">源码文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType StripComments(StringView source, String& output)
        {
            output.Clear();
            output.Reserve(source.Length());
            char quote = 0;
            bool lineComment = false, blockComment = false;
            const SizeType sourceLength = source.Length();
            for (SizeType i = 0; i < sourceLength; ++i)
            {
                const char ch = source[i];
                if (lineComment)
                {
                    if (ch == '\n') { lineComment = false; output.PushBack(ch); }
                    continue;
                }
                if (blockComment)
                {
                    if (ch == '*' && i + 1 < source.Length() && source[i + 1] == '/')
                    {
                        blockComment = false;
                        ++i;
                    }
                    else if (ch == '\n') { output.PushBack(ch); }
                    continue;
                }
                if (quote != 0)
                {
                    output.PushBack(ch);
                    if (ch == '\\' && i + 1 < source.Length()) { output.PushBack(source[++i]); }
                    else if (ch == quote) { quote = 0; }
                    continue;
                }
                if (ch == '"' || ch == '\'') { quote = ch; output.PushBack(ch); continue; }
                if (ch == '/' && i + 1 < source.Length())
                {
                    if (source[i + 1] == '/') { lineComment = true; ++i; continue; }
                    if (source[i + 1] == '*') { blockComment = true; ++i; continue; }
                }
                output.PushBack(ch);
            }
            return output.Length();
        }
    };
}
#endif  // ASL_CODEDOM_TOKENSCANKERNELS_H
