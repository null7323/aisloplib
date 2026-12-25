// ASL/Mathematics/MatrixRowDot.h
// 行点积工具
#ifndef ASL_MATHEMATICS_MATRIXROWDOT_H
#define ASL_MATHEMATICS_MATRIXROWDOT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Mathematics
{
    /// <summary>行点积工具。</summary>
    class MatrixRowDot final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixRowDot() = delete;
        /// <summary>计算两行逐元素点积。</summary>
        /// <param name="data">行主序矩阵。</param>
        /// <param name="cols">列数。</param>
        /// <param name="rowA">第一行。</param>
        /// <param name="rowB">第二行。</param>
        /// <returns>点积结果。</returns>
        [[nodiscard]] static double Compute(const double* data, SizeType cols, SizeType rowA, SizeType rowB) noexcept
        {
                if (data == nullptr) { return 0.0; }
                double sum = 0.0;
                for (SizeType j = 0; j < cols; ++j) { sum += data[rowA * cols + j] * data[rowB * cols + j]; }
                return sum;
        }
        /// <summary>计算某一行与自身的点积。</summary>
        /// <param name="data">行主序矩阵。</param>
        /// <param name="cols">列数。</param>
        /// <param name="row">行号。</param>
        /// <returns>自点积。</returns>
        [[nodiscard]] static double SelfDot(const double* data, SizeType cols, SizeType row) noexcept
        {
            return Compute(data, cols, row, row);
        }
        /// <summary>行向量与独立向量点积。</summary>
        /// <param name="row">行向量。</param>
        /// <param name="vector">独立向量。</param>
        /// <param name="length">长度。</param>
        /// <returns>点积。</returns>
        [[nodiscard]] static double DotVector(const double* row, const double* vector, SizeType length) noexcept
        {
                if (row == nullptr || vector == nullptr) { return 0.0; }
                double sum = 0.0;
                for (SizeType i = 0; i < length; ++i) { sum += row[i] * vector[i]; }
                return sum;
        }
        /// <summary>判定两行是否近似正交（点积绝对值小于 1e-9）。</summary>
        /// <param name="data">行主序矩阵。</param>
        /// <param name="cols">列数。</param>
        /// <param name="rowA">第一行。</param>
        /// <param name="rowB">第二行。</param>
        /// <returns>正交返回 true。</returns>
        [[nodiscard]] static bool Orthogonal(const double* data, SizeType cols, SizeType rowA, SizeType rowB) noexcept
        {
            const double dot = Compute(data, cols, rowA, rowB); return dot > -1e-9 && dot < 1e-9;
        }
    };
}
#endif  // ASL_MATHEMATICS_MATRIXROWDOT_H
