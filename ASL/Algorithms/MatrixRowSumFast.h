// ASL/Algorithms/MatrixRowSumFast.h
// 矩阵行和与行均值
#ifndef ASL_ALGORITHMS_MATRIXROWSUMFAST_H
#define ASL_ALGORITHMS_MATRIXROWSUMFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>行主序矩阵的按行求和与按行均值。</summary>
    /// <remarks>
    /// 每行元素在内存里是连续的，因此一次线性遍历即可同时推进行下标与列下标；
    /// 累加用 64 位浮点，避免宽矩阵下 Float32 的累积误差。
    /// </remarks>
    class MatrixRowSumFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixRowSumFast() = delete;
        /// <summary>按行求和。</summary>
        /// <param name="destination">每行和的输出数组，长度不小于 rows。</param>
        /// <param name="matrix">行主序矩阵，长度为 rows * cols。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>写入的行数。</returns>
        static SizeType RowSums(Float32* destination, const Float32* matrix, SizeType rows,
                                SizeType cols) noexcept
        {
            if (destination == nullptr || matrix == nullptr) { return 0; }
            for (SizeType row = 0; row < rows; ++row)
            {
                Float64 total = 0.0;
                for (SizeType col = 0; col < cols; ++col)
                {
                    total += matrix[row * cols + col];
                }
                destination[row] = static_cast<Float32>(total);
            }
            return rows;
        }
        /// <summary>按行求均值。</summary>
        /// <param name="destination">每行均值的输出数组，长度不小于 rows。</param>
        /// <param name="matrix">行主序矩阵，长度为 rows * cols。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>写入的行数；cols 为 0 时写入 0。</returns>
        static SizeType RowMeans(Float32* destination, const Float32* matrix, SizeType rows,
                                 SizeType cols) noexcept
        {
            const SizeType written = RowSums(destination, matrix, rows, cols);
            if (written == 0 || cols == 0) { return written; }
            const Float32 divisor = static_cast<Float32>(cols);
            for (SizeType row = 0; row < written; ++row)
            {
                destination[row] = destination[row] / divisor;
            }
            return written;
        }
        /// <summary>求行和的最大值。</summary>
        /// <param name="matrix">行主序矩阵，长度为 rows * cols。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>最大行和；参数非法返回 0。</returns>
        [[nodiscard]] static Float32 MaxRowSum(const Float32* matrix, SizeType rows,
                                               SizeType cols) noexcept
        {
            if (matrix == nullptr || rows == 0) { return 0.0f; }
            Float32 best = 0.0f;
            for (SizeType row = 0; row < rows; ++row)
            {
                Float64 total = 0.0;
                for (SizeType col = 0; col < cols; ++col)
                {
                    total += matrix[row * cols + col];
                }
                const Float32 sum = static_cast<Float32>(total);
                if (row == 0 || sum > best) { best = sum; }
            }
            return best;
        }
    };
}
#endif  // ASL_ALGORITHMS_MATRIXROWSUMFAST_H
