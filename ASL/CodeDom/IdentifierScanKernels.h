// ASL/CodeDom/IdentifierScanKernels.h
// C++ 标识符与关键字扫描内核
#ifndef ASL_CODEDOM_IDENTIFIERSCANKERNELS_H
#define ASL_CODEDOM_IDENTIFIERSCANKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::CodeDom
{
    /// <summary>C++ 标识符与关键字扫描内核内核。</summary>
    class IdentifierScanKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IdentifierScanKernels() = delete;
        /// <summary>判断标识符首字符。</summary>
        /// <param name="ch">输入字符。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsStart(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
        }
        /// <summary>判断标识符后续字符。</summary>
        /// <param name="ch">输入字符。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsPart(char ch) noexcept
        {
            return IsStart(ch) || (ch >= '0' && ch <= '9');
        }
        /// <summary>提取文本中所有标识符视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出视图数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>标识符数量，容量不足返回 0。</returns>
        static SizeType Scan(StringView text, StringView* output, SizeType capacity)
        {
            SizeType count = 0, i = 0;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                if (!IsStart(text[i])) { ++i; continue; }
                if (count >= capacity) { return 0; }
                const SizeType begin = i++;
                while (i < text.Length() && IsPart(text[i])) { ++i; }
                output[count++] = text.SubView(begin, i - begin);
            }
            return count;
        }
        /// <summary>统计文本中关键字出现次数（精确匹配标识符）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="keywords">关键字视图数组。</param>
        /// <param name="count">关键字数量。</param>
        /// <returns>命中次数。</returns>
        [[nodiscard]] static SizeType CountKeywords(StringView text, const StringView* keywords, SizeType count)
        {
            SizeType total = 0, i = 0;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                if (!IsStart(text[i])) { ++i; continue; }
                const SizeType begin = i++;
                while (i < text.Length() && IsPart(text[i])) { ++i; }
                const StringView word = text.SubView(begin, i - begin);
                for (SizeType k = 0; k < count; ++k)
                {
                    if (word == keywords[k]) { ++total; break; }
                }
            }
            return total;
        }
    };
}
#endif  // ASL_CODEDOM_IDENTIFIERSCANKERNELS_H
