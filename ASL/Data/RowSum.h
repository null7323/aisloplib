// ASL/Data/RowSum.h
// 矩阵行和
#ifndef ASL_DATA_ROWSUM_H
#define ASL_DATA_ROWSUM_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>矩阵行和工具。</summary>
    class RowSum final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RowSum() = delete;
        /// <summary>计算行主序矩阵每一行的整数和。</summary>
        /// <param name="matrix">行主序矩阵数据。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="sums">输出每行和数组，长度至少为 rows。</param>
        /// <returns>输出的行数。</returns>
        static SizeType Compute(const Int32* matrix, SizeType rows, SizeType cols, Int32* sums)
        {
            for (SizeType r = 0; r < rows; ++r)
            {
                Int64 total = 0;
                for (SizeType c = 0; c < cols; ++c)
                {
                    total += matrix[r * cols + c];
                }
                sums[r] = static_cast<Int32>(total);
            }
            return rows;
        }
    };
}
#endif  // ASL_DATA_ROWSUM_H
