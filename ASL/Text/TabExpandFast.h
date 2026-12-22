// ASL/Text/TabExpandFast.h
// 制表符展开
#ifndef ASL_TEXT_TABEXPANDFAST_H
#define ASL_TEXT_TABEXPANDFAST_H
#include "../Core/Types.h"
namespace ASL::Text
{
    /// <summary>把制表符展开成空格。</summary>
    /// <remarks>
    /// 制表位按"当前列对齐到 tabWidth 的整数倍"计算，因此需要边写边维护列号；
    /// 换行符会把列号归零。先算展开后长度再写入，可以让调用方一次分配到位，
    /// 避免边写边扩容。
    /// </remarks>
    class TabExpandFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TabExpandFast() = delete;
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
#endif  // ASL_TEXT_TABEXPANDFAST_H
