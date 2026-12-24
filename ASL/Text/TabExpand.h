// ASL/Text/TabExpand.h
// 制表符按停靠位展开工具
#ifndef ASL_TEXT_TABEXPAND_H
#define ASL_TEXT_TABEXPAND_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>制表符按停靠位展开工具内核。</summary>
    class TabExpand final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TabExpand() = delete;
        /// <summary>按固定制表宽度展开制表符。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="tabStop">制表宽度。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数，tabStop 为 0 返回 0。</returns>
        static SizeType Expand(StringView text, SizeType tabStop, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            if (tabStop == 0) { return 0; }
            SizeType column = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\t')
                {
                    const SizeType spaces = tabStop - (column % tabStop);
                    for (SizeType k = 0; k < spaces; ++k) { output.PushBack(' '); }
                    column += spaces;
                }
                else
                {
                    output.PushBack(text[i]);
                    column = (text[i] == '\n') ? 0 : column + 1;
                }
            }
            return output.Length();
        }
        /// <summary>计算展开后的末尾列号。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="tabStop">制表宽度。</param>
        /// <returns>末尾列号。</returns>
        static SizeType VisualColumn(StringView text, SizeType tabStop) noexcept
        {
            if (tabStop == 0) { return text.Length(); }
            SizeType column = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\t') { column += tabStop - (column % tabStop); }
                else if (text[i] == '\n') { column = 0; }
                else { ++column; }
            }
            return column;
        }
        public:
        /// <summary>计算展开后的长度。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <param name="tabWidth">制表宽度，至少为 1。</param>
        /// <returns>展开后的字符数。</returns>
        [[nodiscard]] static SizeType ExpandedLength(const char* text, SizeType length,
                                                     SizeType tabWidth) noexcept
        {
            if (text == nullptr) { return 0; }
            if (tabWidth == 0) { tabWidth = 1; }
            SizeType total = 0;
            SizeType column = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                const char value = text[index];
                if (value == '\t')
                {
                    const SizeType spaces = tabWidth - (column % tabWidth);
                    total += spaces;
                    column += spaces;
                }
                else if (value == '\n')
                {
                    ++total;
                    column = 0;
                }
                else
                {
                    ++total;
                    ++column;
                }
            }
            return total;
        }
        /// <summary>展开制表符并写入输出缓冲。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">输出容量。</param>
        /// <param name="tabWidth">制表宽度，至少为 1。</param>
        /// <returns>实际写入的字符数；容量不足时返回 0。</returns>
        static SizeType Expand(const char* text, SizeType length, char* output, SizeType capacity,
                              SizeType tabWidth) noexcept
        {
            if (text == nullptr || output == nullptr) { return 0; }
            if (tabWidth == 0) { tabWidth = 1; }
            if (ExpandedLength(text, length, tabWidth) > capacity) { return 0; }
            SizeType written = 0;
            SizeType column = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                const char value = text[index];
                if (value == '\t')
                {
                    const SizeType spaces = tabWidth - (column % tabWidth);
                    for (SizeType count = 0; count < spaces; ++count)
                    {
                        output[written] = ' ';
                        ++written;
                    }
                    column += spaces;
                }
                else
                {
                    output[written] = value;
                    ++written;
                    column = value == '\n' ? 0 : column + 1;
                }
            }
            return written;
        }
        /// <summary>统计制表符个数。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <returns>制表符个数。</returns>
        [[nodiscard]] static SizeType CountTabs(const char* text, SizeType length) noexcept
        {
            if (text == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                total += text[index] == '\t' ? 1u : 0u;
            }
            return total;
        }
    };
}
#endif  // ASL_TEXT_TABEXPAND_H
