// ASL/Text/ColumnLayoutKernels.h
// 制表分列宽度计算与行排版内核
#ifndef ASL_TEXT_COLUMNLAYOUTKERNELS_H
#define ASL_TEXT_COLUMNLAYOUTKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>制表分列宽度计算与行排版内核内核。</summary>
    class ColumnLayoutKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ColumnLayoutKernels() = delete;
        /// <summary>统计每个制表分割列的最大宽度。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="widths">输出宽度数组（先清零）。</param>
        /// <param name="count">列数。</param>
        /// <returns>列数大于 0 返回 true。</returns>
        static bool MeasureWidths(StringView text, SizeType* widths, SizeType count)
        {
            if (count == 0) { return false; }
            for (SizeType c = 0; c < count; ++c) { widths[c] = 0; }
            SizeType cursor = 0, col = 0, width = 0;
            const SizeType textLength = text.Length();
            while (cursor < textLength)
            {
                const char ch = text[cursor];
                if (ch == '\n')
                {
                    if (col < count && width > widths[col]) { widths[col] = width; }
                    col = 0; width = 0; ++cursor;
                    continue;
                }
                if (ch == '\t')
                {
                    if (col < count && width > widths[col]) { widths[col] = width; }
                    ++col; width = 0; ++cursor;
                    continue;
                }
                ++width; ++cursor;
            }
            if (col < count && width > widths[col]) { widths[col] = width; }
            return true;
        }
        /// <summary>按列宽填充空格排版一行。</summary>
        /// <param name="fields">字段视图数组。</param>
        /// <param name="count">字段数。</param>
        /// <param name="widths">列宽数组。</param>
        /// <param name="output">输出字符串（追加）。</param>
        /// <returns>追加字符数。</returns>
        static SizeType FormatRow(const StringView* fields, SizeType count, const SizeType* widths, String& output)
        {
            const SizeType start = output.Length();
            for (SizeType i = 0; i < count; ++i)
            {
                for (SizeType j = 0; j < fields[i].Length(); ++j) { output.PushBack(fields[i][j]); }
                const SizeType pad = (widths[i] > fields[i].Length()) ? widths[i] - fields[i].Length() : 0;
                for (SizeType j = 0; j < pad; ++j) { output.PushBack(' '); }
            }
            return output.Length() - start;
        }
        /// <summary>求各列宽之和。</summary>
        /// <param name="widths">列宽数组。</param>
        /// <param name="count">列数。</param>
        /// <returns>总宽度。</returns>
        [[nodiscard]] static SizeType TotalWidth(const SizeType* widths, SizeType count) noexcept
        {
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i) { total += widths[i]; }
            return total;
        }
    };
}
#endif  // ASL_TEXT_COLUMNLAYOUTKERNELS_H
