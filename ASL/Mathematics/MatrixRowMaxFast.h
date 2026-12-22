// ASL/Mathematics/MatrixRowMaxFast.h
// 矩阵行/列极值
#ifndef ASL_MATHEMATICS_MATRIXROWMAXFAST_H
#define ASL_MATHEMATICS_MATRIXROWMAXFAST_H
#include "../Core/Types.h"
namespace ASL::Mathematics
{
    /// <summary>行主序矩阵的行/列极值与索引。</summary>
    /// <remarks>
    /// 行方向连续访问，一次扫描同时记录最大值与首次出现位置；
    /// 列方向按跨行跳跃访问，适合需要列统计的小矩阵。
    /// </remarks>
    class MatrixRowMaxFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixRowMaxFast() = delete;
        /// <summary>计算每行最大值与列下标。</summary>
        /// <param name="matrix">行主序矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="rowMax">输出每行最大值，长度 rows。</param>
        /// <param name="rowIndex">输出每行最大值所在列，长度 rows。</param>
        /// <returns>写入的行数。</returns>
        static SizeType RowMax(const Int32* matrix, SizeType rows, SizeType cols, Int32* rowMax,
                               SizeType* rowIndex) noexcept
        {
            if (matrix == nullptr || rowMax == nullptr || cols == 0) { return 0; }
            for (SizeType r = 0; r < rows; ++r)
            {
                const Int32* row = matrix + r * cols;
                Int32 best = row[0];
                SizeType bestIndex = 0;
                for (SizeType c = 1; c < cols; ++c)
                {
                    if (row[c] > best)
                    {
                        best = row[c];
                        bestIndex = c;
                    }
                }
                rowMax[r] = best;
                if (rowIndex != nullptr) { rowIndex[r] = bestIndex; }
            }
            return rows;
        }
        /// <summary>计算每列最大值。</summary>
        /// <param name="matrix">行主序矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="columnMax">输出每列最大值，长度 cols。</param>
        /// <returns>写入的列数。</returns>
        static SizeType ColumnMax(const Int32* matrix, SizeType rows, SizeType cols,
                                  Int32* columnMax) noexcept
        {
            if (matrix == nullptr || columnMax == nullptr || rows == 0) { return 0; }
            for (SizeType c = 0; c < cols; ++c) { columnMax[c] = matrix[c]; }
            for (SizeType r = 1; r < rows; ++r)
            {
                const Int32* row = matrix + r * cols;
                for (SizeType c = 0; c < cols; ++c)
                {
                    if (row[c] > columnMax[c]) { columnMax[c] = row[c]; }
                }
            }
            return cols;
        }
        /// <summary>全矩阵最大值。</summary>
        /// <param name="matrix">行主序矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>最大值；空矩阵返回 0。</returns>
        [[nodiscard]] static Int32 GlobalMax(const Int32* matrix, SizeType rows,
                                             SizeType cols) noexcept
        {
            if (matrix == nullptr || rows == 0 || cols == 0) { return 0; }
            Int32 best = matrix[0];
            const SizeType total = rows * cols;
            for (SizeType i = 1; i < total; ++i)
            {
                if (matrix[i] > best) { best = matrix[i]; }
            }
            return best;
        }
    };
}
#endif  // ASL_MATHEMATICS_MATRIXROWMAXFAST_H
