// ASL/Algorithms/MatrixTraceFast.h
// 方阵迹与对角线和
#ifndef ASL_ALGORITHMS_MATRIXTRACEFAST_H
#define ASL_ALGORITHMS_MATRIXTRACEFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>行主序矩阵的对角线求和。</summary>
    /// <remarks>
    /// 行主序下第 k 个对角元素落在 k * cols + k，直接按这个步进跳跃，
    /// 不必遍历整块矩阵；矩形矩阵只累加 min(rows, cols) 个元素。
    /// </remarks>
    class MatrixTraceFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixTraceFast() = delete;
        /// <summary>求方阵的迹。</summary>
        /// <param name="matrix">行主序方阵，长度为 order * order。</param>
        /// <param name="order">方阵阶数。</param>
        /// <returns>主对角线元素之和；参数非法返回 0。</returns>
        [[nodiscard]] static Float64 Trace(const Float64* matrix, SizeType order) noexcept
        {
            return TraceRect(matrix, order, order);
        }
        /// <summary>求矩形矩阵主对角线之和。</summary>
        /// <param name="matrix">行主序矩阵，长度为 rows * cols。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>主对角线元素之和；参数非法返回 0。</returns>
        [[nodiscard]] static Float64 TraceRect(const Float64* matrix, SizeType rows,
                                               SizeType cols) noexcept
        {
            return DiagonalSum(matrix, rows, cols, 0);
        }
        /// <summary>求指定偏移对角线之和。</summary>
        /// <param name="matrix">行主序矩阵，长度为 rows * cols。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="offset">列偏移，正数向右、负数向下。</param>
        /// <returns>该对角线元素之和；参数非法返回 0。</returns>
        [[nodiscard]] static Float64 DiagonalSum(const Float64* matrix, SizeType rows,
                                                 SizeType cols, Int32 offset) noexcept
        {
            if (matrix == nullptr || rows == 0 || cols == 0) { return 0.0; }
            SizeType row = 0;
            SizeType col = 0;
            if (offset >= 0)
            {
                col = static_cast<SizeType>(offset);
            }
            else
            {
                row = static_cast<SizeType>(-static_cast<Int64>(offset));
            }
            Float64 total = 0.0;
            while (row < rows && col < cols)
            {
                total += matrix[row * cols + col];
                ++row;
                ++col;
            }
            return total;
        }
    };
}
#endif  // ASL_ALGORITHMS_MATRIXTRACEFAST_H
