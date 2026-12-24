// ASL/Data/ColumnScanKernels.h
// 行优先表格列扫描统计内核
#ifndef ASL_DATA_COLUMNSCANKERNELS_H
#define ASL_DATA_COLUMNSCANKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>行优先表格列扫描统计内核内核。</summary>
    class ColumnScanKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ColumnScanKernels() = delete;
        /// <summary>对指定列求和。</summary>
        /// <param name="table">行优先矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="column">目标列。</param>
        /// <returns>列和，列越界返回 0。</returns>
        [[nodiscard]] static Int64 SumColumn(const Int32* table, SizeType rows, SizeType cols, SizeType column) noexcept
        {
            if (column >= cols) { return 0; }
            Int64 sum = 0;
            for (SizeType r = 0; r < rows; ++r) { sum += table[r * cols + column]; }
            return sum;
        }
        /// <summary>求指定列最小与最大值。</summary>
        /// <param name="table">行优先矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="column">目标列。</param>
        /// <param name="minValue">输出最小值。</param>
        /// <param name="maxValue">输出最大值。</param>
        /// <returns>列有效且非空返回 true。</returns>
        [[nodiscard]] static bool MinMaxColumn(const Int32* table, SizeType rows, SizeType cols, SizeType column, Int32& minValue, Int32& maxValue) noexcept
        {
            if (rows == 0 || column >= cols) { return false; }
            minValue = maxValue = table[column];
            for (SizeType r = 1; r < rows; ++r)
            {
                const Int32 v = table[r * cols + column];
                if (v < minValue) { minValue = v; }
                if (v > maxValue) { maxValue = v; }
            }
            return true;
        }
        /// <summary>统计指定列等于目标值的行数。</summary>
        /// <param name="table">行优先矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="column">目标列。</param>
        /// <param name="target">目标值。</param>
        /// <returns>命中行数。</returns>
        [[nodiscard]] static SizeType CountEqual(const Int32* table, SizeType rows, SizeType cols, SizeType column, Int32 target) noexcept
        {
            if (column >= cols) { return 0; }
            SizeType count = 0;
            for (SizeType r = 0; r < rows; ++r)
            {
                if (table[r * cols + column] == target) { ++count; }
            }
            return count;
        }
    };
}
#endif  // ASL_DATA_COLUMNSCANKERNELS_H
