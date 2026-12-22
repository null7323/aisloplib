// ASL/Algorithms/MatrixTransposeBlocked.h
// 分块矩阵转置（改善缓存局部性）
#ifndef ASL_ALGORITHMS_MATRIXTRANSPOSEBLOCKED_H
#define ASL_ALGORITHMS_MATRIXTRANSPOSEBLOCKED_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>行主序矩阵的分块转置。</summary>
    /// <remarks>
    /// 朴素转置对列方向的写入跨度过大，缓存行利用率低；
    /// 按 16x16 分块后，两个方向都落在少量缓存行内。
    /// </remarks>
    class MatrixTransposeBlocked final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixTransposeBlocked() = delete;
        /// <summary>分块大小（16 个元素）。</summary>
        static constexpr SizeType BlockSize = 16;
        /// <summary>把 rows x cols 的行主序矩阵转置写入 cols x rows。</summary>
        /// <param name="source">源矩阵数据，长度 rows*cols。</param>
        /// <param name="destination">目标矩阵数据，长度 rows*cols。</param>
        /// <param name="rows">源矩阵行数。</param>
        /// <param name="cols">源矩阵列数。</param>
        /// <returns>写入的元素个数；参数非法返回 0。</returns>
        static SizeType Transpose(const Int32* source, Int32* destination, SizeType rows, SizeType cols)
        {
            if (source == nullptr || destination == nullptr) { return 0; }
            if (rows == 0 || cols == 0) { return 0; }
            for (SizeType rowBase = 0; rowBase < rows; rowBase += BlockSize)
            {
                const SizeType rowEnd = (rowBase + BlockSize < rows) ? rowBase + BlockSize : rows;
                for (SizeType colBase = 0; colBase < cols; colBase += BlockSize)
                {
                    const SizeType colEnd = (colBase + BlockSize < cols) ? colBase + BlockSize : cols;
                    for (SizeType r = rowBase; r < rowEnd; ++r)
                    {
                        const Int32* row = source + r * cols;
                        for (SizeType c = colBase; c < colEnd; ++c)
                        {
                            destination[c * rows + r] = row[c];
                        }
                    }
                }
            }
            return rows * cols;
        }
        /// <summary>原地转置方阵。</summary>
        /// <param name="matrix">方阵数据，长度 n*n。</param>
        /// <param name="n">阶数。</param>
        /// <returns>是否成功。</returns>
        static bool TransposeSquare(Int32* matrix, SizeType n)
        {
            if (matrix == nullptr || n == 0) { return false; }
            for (SizeType r = 0; r < n; ++r)
            {
                for (SizeType c = r + 1; c < n; ++c)
                {
                    const Int32 temporary = matrix[r * n + c];
                    matrix[r * n + c] = matrix[c * n + r];
                    matrix[c * n + r] = temporary;
                }
            }
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_MATRIXTRANSPOSEBLOCKED_H
