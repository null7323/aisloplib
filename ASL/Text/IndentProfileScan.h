// ASL/Text/IndentProfileScan.h
// 缩进宽度分析
#ifndef ASL_TEXT_INDENTPROFILESCAN_H
#define ASL_TEXT_INDENTPROFILESCAN_H
#include "../Core/Types.h"
namespace ASL::Text
{
    /// <summary>逐行缩进宽度的统计。</summary>
    /// <remarks>
    /// 每行只统计行首连续空格的个数（制表符按 tabWidth 折算），空行与
    /// 只有空白的行不计入。得到各行缩进后，用"是否出现 1 格的奇数缩进"
    /// 就能粗略判断文件用的是空格还是制表符缩进。
    /// </remarks>
    class IndentProfileScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IndentProfileScan() = delete;
        /// <summary>求最小非零缩进宽度。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <param name="tabWidth">制表宽度，至少为 1。</param>
        /// <returns>最小缩进；没有缩进的行返回 0。</returns>
        [[nodiscard]] static SizeType MinIndent(const char* text, SizeType length,
                                                SizeType tabWidth = 4) noexcept
        {
            if (text == nullptr) { return 0; }
            if (tabWidth == 0) { tabWidth = 1; }
            SizeType best = InvalidIndex;
            SizeType index = 0;
            while (index <= length)
            {
                SizeType width = 0;
                SizeType cursor = index;
                while (cursor < length && (text[cursor] == ' ' || text[cursor] == '\t'))
                {
                    width += text[cursor] == '\t' ? tabWidth : 1;
                    ++cursor;
                }
                const bool blank = cursor >= length || text[cursor] == '\n' || text[cursor] == '\r';
                if (!blank && width < best) { best = width; }
                while (cursor < length && text[cursor] != '\n') { ++cursor; }
                if (cursor >= length) { break; }
                index = cursor + 1;
            }
            return best == InvalidIndex ? 0 : best;
        }
        /// <summary>统计带缩进的行数。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <returns>行首为空白的非空行个数。</returns>
        [[nodiscard]] static SizeType IndentedLineCount(const char* text, SizeType length) noexcept
        {
            if (text == nullptr) { return 0; }
            SizeType total = 0;
            SizeType index = 0;
            while (index < length)
            {
                const bool indented = text[index] == ' ' || text[index] == '\t';
                SizeType cursor = index;
                while (cursor < length && text[cursor] != '\n') { ++cursor; }
                if (indented && cursor > index) { ++total; }
                index = cursor + 1;
            }
            return total;
        }
        /// <summary>判断缩进是否由制表符主导。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <returns>制表符缩进行数不少于空格缩进行数返回 true。</returns>
        [[nodiscard]] static bool UsesTabs(const char* text, SizeType length) noexcept
        {
            if (text == nullptr) { return false; }
            SizeType tabs = 0;
            SizeType spaces = 0;
            SizeType index = 0;
            while (index < length)
            {
                if (text[index] == '\t') { ++tabs; }
                else if (text[index] == ' ')
                {
                    SizeType cursor = index;
                    while (cursor < length && text[cursor] == ' ') { ++cursor; }
                    ++spaces;
                    index = cursor;
                    continue;
                }
                ++index;
            }
            return tabs >= spaces && tabs > 0;
        }
    };
}
#endif  // ASL_TEXT_INDENTPROFILESCAN_H
