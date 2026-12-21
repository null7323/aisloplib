// ASL/Data/ColumnMean.h
// 矩阵列均值
#ifndef ASL_DATA_COLUMNMEAN_H
#define ASL_DATA_COLUMNMEAN_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>矩阵列均值工具。</summary>
    class ColumnMean final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ColumnMean() = delete;
        /// <summary>计算行主序矩阵每一列的整数均值（向零截断）。</summary>
        /// <param name="matrix">行主序矩阵数据。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="means">输出每列均值数组，长度至少为 cols。</param>
        /// <returns>输出的列数；rows 为 0 时返回 0。</returns>
        static SizeType Compute(const Int32* matrix, SizeType rows, SizeType cols, Int32* means)
        {
            if (rows == 0) { return 0; }
            for (SizeType c = 0; c < cols; ++c)
            {
                Int64 total = 0;
                for (SizeType r = 0; r < rows; ++r)
                {
                    total += matrix[r * cols + c];
                }
                means[c] = static_cast<Int32>(total / static_cast<Int64>(rows));
            }
            return cols;
        }
    };
}
#endif  // ASL_DATA_COLUMNMEAN_H
