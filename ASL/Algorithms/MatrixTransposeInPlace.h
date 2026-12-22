// ASL/Algorithms/MatrixTransposeInPlace.h
// 方阵原地转置
#ifndef ASL_ALGORITHMS_MATRIXTRANSPOSEINPLACE_H
#define ASL_ALGORITHMS_MATRIXTRANSPOSEINPLACE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>方阵原地转置与矩形转置、对称性判定。</summary>
    /// <remarks>
    /// 原地转置只需交换上三角与下三角的对应元素，主对角线天然不动，
    /// 因此额外空间为零；矩形矩阵无法就地完成，改由调用方提供等尺寸目标缓冲。
    /// </remarks>
    class MatrixTransposeInPlace final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixTransposeInPlace() = delete;
        /// <summary>方阵原地转置。</summary>
        /// <param name="matrix">行主序方阵，长度为 order * order。</param>
        /// <param name="order">方阵阶数。</param>
        /// <returns>被交换的元素对数。</returns>
        static SizeType Transpose(Float32* matrix, SizeType order) noexcept
        {
            if (matrix == nullptr) { return 0; }
            SizeType swaps = 0;
            for (SizeType row = 0; row < order; ++row)
            {
                for (SizeType col = row + 1; col < order; ++col)
                {
                    const SizeType forward = row * order + col;
                    const SizeType backward = col * order + row;
                    const Float32 swap = matrix[forward];
                    matrix[forward] = matrix[backward];
                    matrix[backward] = swap;
                    ++swaps;
                }
            }
            return swaps;
        }
        /// <summary>矩形矩阵转置到独立目标缓冲。</summary>
        /// <param name="destination">目标缓冲，长度为 rows * cols，按 cols 行 rows 列存放。</param>
        /// <param name="source">源矩阵，长度为 rows * cols。</param>
        /// <param name="rows">源矩阵行数。</param>
        /// <param name="cols">源矩阵列数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType TransposeRect(Float32* destination, const Float32* source, SizeType rows,
                                      SizeType cols) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType col = 0; col < cols; ++col)
                {
                    destination[col * rows + row] = source[row * cols + col];
                }
            }
            return rows * cols;
        }
        /// <summary>判断方阵是否对称。</summary>
        /// <param name="matrix">行主序方阵。</param>
        /// <param name="order">方阵阶数。</param>
        /// <param name="tolerance">允许的绝对误差。</param>
        /// <returns>所有 matrix[i][j] 与 matrix[j][i] 都在容差内相等时返回 true。</returns>
        [[nodiscard]] static bool IsSymmetric(const Float32* matrix, SizeType order,
                                              Float32 tolerance) noexcept
        {
            if (matrix == nullptr) { return false; }
            if (!(tolerance >= 0.0f)) { return false; }
            for (SizeType row = 0; row < order; ++row)
            {
                for (SizeType col = row + 1; col < order; ++col)
                {
                    const Float32 difference =
                        matrix[row * order + col] - matrix[col * order + row];
                    const Float32 magnitude = difference < 0.0f ? -difference : difference;
                    if (magnitude > tolerance) { return false; }
                }
            }
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_MATRIXTRANSPOSEINPLACE_H
