// ASL/Algorithms/MatrixColSumFast.h
// 矩阵列和与列均值
#ifndef ASL_ALGORITHMS_MATRIXCOLSUMFAST_H
#define ASL_ALGORITHMS_MATRIXCOLSUMFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>行主序矩阵的按列求和与按列均值。</summary>
    /// <remarks>
    /// 行主序下列元素并不相邻，只能逐行把同一列累加进输出数组；
    /// 因此先把输出清零再累加，顺序扫描保证每次只走一遍矩阵。
    /// </remarks>
    class MatrixColSumFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixColSumFast() = delete;
        /// <summary>按列求和。</summary>
        /// <param name="destination">每列和的输出数组，长度不小于 cols。</param>
        /// <param name="matrix">行主序矩阵，长度为 rows * cols。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>写入的列数。</returns>
        static SizeType ColSums(Float32* destination, const Float32* matrix, SizeType rows,
                                SizeType cols) noexcept
        {
            if (destination == nullptr || matrix == nullptr) { return 0; }
            for (SizeType col = 0; col < cols; ++col) { destination[col] = 0.0f; }
            for (SizeType row = 0; row < rows; ++row)
            {
                const SizeType base = row * cols;
                for (SizeType col = 0; col < cols; ++col)
                {
                    destination[col] += matrix[base + col];
                }
            }
            return cols;
        }
        /// <summary>按列求均值。</summary>
        /// <param name="destination">每列均值的输出数组，长度不小于 cols。</param>
        /// <param name="matrix">行主序矩阵，长度为 rows * cols。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>写入的列数；rows 为 0 时写入 0。</returns>
        static SizeType ColMeans(Float32* destination, const Float32* matrix, SizeType rows,
                                 SizeType cols) noexcept
        {
            const SizeType written = ColSums(destination, matrix, rows, cols);
            if (written == 0 || rows == 0) { return written; }
            const Float32 divisor = static_cast<Float32>(rows);
            for (SizeType col = 0; col < written; ++col)
            {
                destination[col] = destination[col] / divisor;
            }
            return written;
        }
        /// <summary>求列和的最大值。</summary>
        /// <param name="matrix">行主序矩阵，长度为 rows * cols。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>最大列和；参数非法返回 0。</returns>
        [[nodiscard]] static Float32 MaxColSum(const Float32* matrix, SizeType rows,
                                               SizeType cols) noexcept
        {
            if (matrix == nullptr || cols == 0) { return 0.0f; }
            Float32 best = 0.0f;
            for (SizeType col = 0; col < cols; ++col)
            {
                Float64 total = 0.0;
                for (SizeType row = 0; row < rows; ++row)
                {
                    total += matrix[row * cols + col];
                }
                const Float32 sum = static_cast<Float32>(total);
                if (col == 0 || sum > best) { best = sum; }
            }
            return best;
        }
    };
}
#endif  // ASL_ALGORITHMS_MATRIXCOLSUMFAST_H
