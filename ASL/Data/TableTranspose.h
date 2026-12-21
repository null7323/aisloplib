// ASL/Data/TableTranspose.h
// 二维字符串表格转置（行优先扁平数组）
#ifndef ASL_DATA_TABLETRANSPOSE_H
#define ASL_DATA_TABLETRANSPOSE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>表格转置工具。</summary>
    class TableTranspose final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TableTranspose() = delete;
        /// <summary>转置 rows x columns 字符串表格。</summary>
        /// <param name="cells">行优先单元格视图。</param>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        /// <param name="output">输出列优先扁平列表（先清空）。</param>
        /// <returns>输出单元格数量。</returns>
        static SizeType Transpose(const StringView* cells, SizeType rows, SizeType columns,
                                  Collections::List<String>& output)
        {
            output.Clear();
            if (cells == nullptr || rows == 0 || columns == 0) { return 0; }
            output.Reserve(rows * columns);
            for (SizeType c = 0; c < columns; ++c)
            {
                for (SizeType r = 0; r < rows; ++r)
                {
                    const StringView cell = cells[r * columns + c];
                    String copy;
                    for (SizeType i = 0; i < cell.Length(); ++i) { copy.PushBack(cell[i]); }
                    output.PushBack(copy);
                }
            }
            return output.Count();
        }
    };
}
#endif  // ASL_DATA_TABLETRANSPOSE_H
