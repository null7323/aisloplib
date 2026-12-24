// ASL/Data/ColumnFilter.h
// 定界行指定列提取
#ifndef ASL_DATA_COLUMNFILTER_H
#define ASL_DATA_COLUMNFILTER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>定界行指定列提取工具。</summary>
    class ColumnFilter final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ColumnFilter() = delete;
        /// <summary>从单行定界文本中提取 0 起算的第 column 列。</summary>
        /// <param name="line">输入行文本。</param>
        /// <param name="delimiter">列分隔符。</param>
        /// <param name="column">列下标（从 0 开始）。</param>
        /// <param name="output">输出列文本（先清空）。</param>
        /// <returns>列存在返回 true。</returns>
        [[nodiscard]] static bool Apply(StringView line, char delimiter,
                                        SizeType column, String& output)
        {
            output.Clear();
            output.Reserve(line.Length());
            SizeType seen = 0, start = 0;
            for (SizeType i = 0; i <= line.Length(); ++i)
            {
                if (i == line.Length() || line[i] == delimiter)
                {
                    if (seen == column)
                    {
                        for (SizeType k = start; k < i; ++k) { output.PushBack(line[k]); }
                        return true;
                    }
                    ++seen;
                    start = i + 1;
                }
            }
            return false;
        }
    };
}
#endif  // ASL_DATA_COLUMNFILTER_H
