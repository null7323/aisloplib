// ASL/Data/TableFilterKernels.h
// 表格列统计与行筛选内核
#ifndef ASL_DATA_TABLEFILTERKERNELS_H
#define ASL_DATA_TABLEFILTERKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>表格列统计与行筛选内核工具。</summary>
    class TableFilterKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TableFilterKernels() = delete;
        /// <summary>计算指定列的元素和。</summary>
        /// <param name="rows">行主序数据。</param>
        /// <param name="rowCount">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="column">列下标。</param>
        /// <param name="sum">输出和。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] static bool SumColumn(const Int32* rows, SizeType rowCount, SizeType cols,
                                            SizeType column, Int64& sum) noexcept
        {
            if (rows == nullptr || cols == 0 || column >= cols) { return false; }
            Int64 total = 0;
            for (SizeType r = 0; r < rowCount; ++r) { total += rows[r * cols + column]; }
            sum = total;
            return true;
        }
        /// <summary>统计指定列非零元素个数。</summary>
        /// <param name="rows">行主序数据。</param>
        /// <param name="rowCount">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="column">列下标。</param>
        /// <returns>非零个数；参数非法返回 0。</returns>
        [[nodiscard]] static SizeType ColumnNonZeroCount(const Int32* rows, SizeType rowCount,
                                                          SizeType cols, SizeType column) noexcept
        {
            if (rows == nullptr || cols == 0 || column >= cols) { return 0; }
            SizeType total = 0;
            for (SizeType r = 0; r < rowCount; ++r)
            {
                if (rows[r * cols + column] != 0) { ++total; }
            }
            return total;
        }
        /// <summary>转置整数矩阵。</summary>
        /// <param name="source">源矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="destination">目标矩阵。</param>
        /// <returns>写入元素个数。</returns>
        static SizeType Transpose(const Int32* source, SizeType rows, SizeType cols,
                                  Int32* destination) noexcept
        {
            if (source == nullptr || destination == nullptr) { return 0; }
            for (SizeType r = 0; r < rows; ++r)
            {
                for (SizeType c = 0; c < cols; ++c)
                {
                    destination[c * rows + r] = source[r * cols + c];
                }
            }
            return rows * cols;
        }
        /// <summary>查找与目标行完全相同的首行下标。</summary>
        /// <param name="rows">行主序数据。</param>
        /// <param name="rowCount">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="target">目标行。</param>
        /// <returns>行下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FindRow(const Int32* rows, SizeType rowCount, SizeType cols,
                                               const Int32* target) noexcept
        {
            if (rows == nullptr || target == nullptr || cols == 0) { return InvalidIndex; }
            for (SizeType r = 0; r < rowCount; ++r)
            {
                bool equal = true;
                for (SizeType c = 0; c < cols; ++c)
                {
                    if (rows[r * cols + c] != target[c]) { equal = false; break; }
                }
                if (equal) { return r; }
            }
            return InvalidIndex;
        }
        /// <summary>按列下标列表挑选单元格。</summary>
        /// <param name="cells">输入单元格数组。</param>
        /// <param name="count">输入单元格数量。</param>
        /// <param name="keep">要保留的下标数组。</param>
        /// <param name="keepCount">保留数量。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>输出单元格数量；下标越界返回 0。</returns>
        static SizeType KeepCells(const StringView* cells, SizeType count,
                                  const SizeType* keep, SizeType keepCount,
                                  StringView* output) noexcept
        {
            if (output == nullptr || keep == nullptr) { return 0; }
            for (SizeType i = 0; i < keepCount; ++i)
            {
                if (cells == nullptr || keep[i] >= count) { return 0; }
            }
            for (SizeType i = 0; i < keepCount; ++i) { output[i] = cells[keep[i]]; }
            return keepCount;
        }
    };
}
#endif  // ASL_DATA_TABLEFILTERKERNELS_H
