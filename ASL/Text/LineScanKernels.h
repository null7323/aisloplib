// ASL/Text/LineScanKernels.h
// 多行文本扫描内核
#ifndef ASL_TEXT_LINESCANKERNELS_H
#define ASL_TEXT_LINESCANKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>多行文本扫描内核工具。</summary>
    class LineScanKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LineScanKernels() = delete;
        /// <summary>统计行数（空文本为 0；末尾换行不产生额外行）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>行数。</returns>
        [[nodiscard]] static SizeType CountLines(StringView text) noexcept
        {
            if (text.IsEmpty()) { return 0; }
            SizeType lines = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\n') { ++lines; }
            }
            if (text[text.Length() - 1] != '\n') { ++lines; }
            return lines;
        }
        /// <summary>返回首行内容（不含换行符）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>首行视图。</returns>
        [[nodiscard]] static StringView FirstLine(StringView text) noexcept
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\n') { return text.SubView(0, i); }
            }
            return text;
        }
        /// <summary>返回末行内容（若以换行结尾则为空）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>末行视图。</returns>
        [[nodiscard]] static StringView LastLine(StringView text) noexcept
        {
            for (SizeType i = text.Length(); i > 0; --i)
            {
                if (text[i - 1] == '\n') { return text.SubView(i); }
            }
            return text;
        }
        /// <summary>收集每行起始偏移（不超过缓冲区容量）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="offsets">输出数组。</param>
        /// <param name="capacity">数组容量。</param>
        /// <returns>实际写入的起始偏移个数。</returns>
        static SizeType CollectStarts(StringView text, SizeType* offsets, SizeType capacity) noexcept
        {
            if (text.IsEmpty() || offsets == nullptr || capacity == 0) { return 0; }
            SizeType count = 0;
            offsets[count++] = 0;
            for (SizeType i = 0; i + 1 < text.Length(); ++i)
            {
                if (text[i] == '\n')
                {
                    if (count >= capacity) { break; }
                    offsets[count++] = i + 1;
                }
            }
            return count;
        }
        /// <summary>计算偏移所在行的列号（0 起算，按字节）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="offset">字节偏移。</param>
        /// <returns>列号；偏移越界返回 0。</returns>
        [[nodiscard]] static SizeType ColumnOf(StringView text, SizeType offset) noexcept
        {
            if (offset >= text.Length()) { return 0; }
            SizeType column = 0;
            SizeType i = offset;
            while (i > 0 && text[i - 1] != '\n') { --i; ++column; }
            return column;
        }
    };
}
#endif  // ASL_TEXT_LINESCANKERNELS_H
