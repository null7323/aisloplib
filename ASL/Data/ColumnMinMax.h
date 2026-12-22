// ASL/Data/ColumnMinMax.h
// 矩阵列极值
#ifndef ASL_DATA_COLUMNMINMAX_H
#define ASL_DATA_COLUMNMINMAX_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>矩阵列极值工具。</summary>
    class ColumnMinMax final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ColumnMinMax() = delete;
        /// <summary>计算行主序矩阵每一列的最小值与最大值。</summary>
        /// <param name="matrix">行主序矩阵数据。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="mins">输出每列最小值数组。</param>
        /// <param name="maxs">输出每列最大值数组。</param>
        /// <returns>输出的列数；行数或列数为 0 返回 0。</returns>
        static SizeType Compute(const Int32* matrix, SizeType rows, SizeType cols,
                                Int32* mins, Int32* maxs)
        {
            if (rows == 0 || cols == 0) { return 0; }
            for (SizeType c = 0; c < cols; ++c)
            {
                Int32 low = matrix[c];
                Int32 high = matrix[c];
                for (SizeType r = 1; r < rows; ++r)
                {
                    const Int32 value = matrix[r * cols + c];
                    if (value < low) { low = value; }
                    if (value > high) { high = value; }
                }
                mins[c] = low;
                maxs[c] = high;
            }
            return cols;
        }
    };
}
#endif  // ASL_DATA_COLUMNMINMAX_H
