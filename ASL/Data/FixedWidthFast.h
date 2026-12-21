// ============================================================================
//  ASL/Data/FixedWidthFast.h
//  定宽字段解析与格式化：按列宽切分、可选裁剪与补齐
// ============================================================================
#ifndef ASL_DATA_FIXEDWIDTHFAST_H
#define ASL_DATA_FIXEDWIDTHFAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Data
{
    /// <summary>定宽文本记录的字段切分与格式化。</summary>
    class FixedWidthFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FixedWidthFast() = delete;

        /// <summary>按列宽切分一行定宽文本。</summary>
        /// <param name="line">输入行。</param>
        /// <param name="widths">各字段列宽数组。</param>
        /// <param name="fieldCount">字段数量。</param>
        /// <param name="fields">输出视图列表（指向 line，先清空）。</param>
        /// <param name="trim">是否裁剪字段首尾空格与制表符。</param>
        /// <returns>参数合法返回 true；行短于列宽时缺失字段为空视图。</returns>
        static bool Parse(StringView line, const SizeType* widths,
                          SizeType fieldCount,
                          Collections::List<StringView>& fields,
                          bool trim = true)
        {
            fields.Clear();
            if (widths == nullptr || fieldCount == 0) { return false; }
            SizeType position = 0;
            for (SizeType index = 0; index < fieldCount; ++index)
            {
                const SizeType width = widths[index];
                if (position >= line.Length() || width == 0)
                {
                    fields.PushBack(StringView());
                }
                else
                {
                    const SizeType available = line.Length() - position;
                    const SizeType take = width < available ? width : available;
                    StringView field = line.SubString(position, take);
                    if (trim)
                    {
                        SizeType start = 0;
                        SizeType end = field.Length();
                        while (start < end && (field[start] == ' ' || field[start] == '\t'))
                        {
                            ++start;
                        }
                        while (end > start &&
                               (field[end - 1] == ' ' || field[end - 1] == '\t'))
                        {
                            --end;
                        }
                        field = field.SubString(start, end - start);
                    }
                    fields.PushBack(field);
                }
                position += width;
            }
            return true;
        }

        /// <summary>按列宽格式化字段数组，不足补 pad，超出截断。</summary>
        /// <param name="fields">字段视图数组。</param>
        /// <param name="widths">各字段列宽。</param>
        /// <param name="count">字段数量。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="pad">填充字符，默认空格。</param>
        /// <returns>输出字节数；参数非法返回 0。</returns>
        static SizeType Format(const StringView* fields, const SizeType* widths,
                               SizeType count, String& output, char pad = ' ')
        {
            output.Clear();
            if (fields == nullptr || widths == nullptr || count == 0) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const SizeType width = widths[index];
                const StringView field = fields[index];
                for (SizeType column = 0; column < width; ++column)
                {
                    output.PushBack(column < field.Length() ? field[column] : pad);
                }
            }
            return output.Length();
        }
    };
}  // namespace ASL::Data

#endif  // ASL_DATA_FIXEDWIDTHFAST_H
