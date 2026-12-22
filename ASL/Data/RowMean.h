// ASL/Data/RowMean.h
// 矩阵行均值
#ifndef ASL_DATA_ROWMEAN_H
#define ASL_DATA_ROWMEAN_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>矩阵行均值工具。</summary>
    class RowMean final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RowMean() = delete;
        /// <summary>计算行主序整数矩阵每一行的均值（向零截断）。</summary>
        /// <param name="matrix">行主序矩阵数据。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="means">输出每行均值数组，长度至少为 rows。</param>
        /// <returns>输出的行数；行数或列数为 0 返回 0。</returns>
        static SizeType Compute(const Int32* matrix, SizeType rows, SizeType cols, Int32* means)
        {
            if (rows == 0 || cols == 0) { return 0; }
            for (SizeType r = 0; r < rows; ++r)
            {
                Int64 total = 0;
                for (SizeType c = 0; c < cols; ++c)
                {
                    total += matrix[r * cols + c];
                }
                means[r] = static_cast<Int32>(total / static_cast<Int64>(cols));
            }
            return rows;
        }
    };
}
#endif  // ASL_DATA_ROWMEAN_H
