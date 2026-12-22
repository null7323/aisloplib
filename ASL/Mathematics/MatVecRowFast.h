// ASL/Mathematics/MatVecRowFast.h
// 行主序矩阵乘向量
#ifndef ASL_MATHEMATICS_MATVECROWFAST_H
#define ASL_MATHEMATICS_MATVECROWFAST_H
#include "../Core/Types.h"
namespace ASL::Mathematics
{
    /// <summary>行主序矩阵与向量相乘。</summary>
    /// <remarks>
    /// 外层遍历行、内层遍历列，连续访问矩阵内存；点积用 4 路累加，
    /// 避免每行一次的依赖链停顿，适合逐行扫描的稀疏/分块场景。
    /// </remarks>
    class MatVecRowFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatVecRowFast() = delete;
        /// <summary>计算 y = A * x。</summary>
        /// <param name="matrix">行主序矩阵，长度 rows*cols。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="vector">向量，长度 cols。</param>
        /// <param name="output">输出，长度 rows。</param>
        /// <returns>写入的行数。</returns>
        static SizeType Multiply(const double* matrix, SizeType rows, SizeType cols,
                                 const double* vector, double* output) noexcept
        {
            if (matrix == nullptr || vector == nullptr || output == nullptr) { return 0; }
            for (SizeType r = 0; r < rows; ++r)
            {
                const double* row = matrix + r * cols;
                double sum0 = 0.0;
                double sum1 = 0.0;
                SizeType c = 0;
                for (; c + 2 <= cols; c += 2)
                {
                    sum0 += row[c] * vector[c];
                    sum1 += row[c + 1] * vector[c + 1];
                }
                for (; c < cols; ++c) { sum0 += row[c] * vector[c]; }
                output[r] = sum0 + sum1;
            }
            return rows;
        }
        /// <summary>计算行和。</summary>
        /// <param name="matrix">行主序矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="output">输出行和，长度 rows。</param>
        /// <returns>写入的行数。</returns>
        static SizeType RowSums(const double* matrix, SizeType rows, SizeType cols,
                                double* output) noexcept
        {
            if (matrix == nullptr || output == nullptr) { return 0; }
            for (SizeType r = 0; r < rows; ++r)
            {
                const double* row = matrix + r * cols;
                double sum = 0.0;
                for (SizeType c = 0; c < cols; ++c) { sum += row[c]; }
                output[r] = sum;
            }
            return rows;
        }
        /// <summary>计算矩阵-向量乘并带回代：y = A*x + beta*y。</summary>
        /// <param name="matrix">行主序矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="vector">输入向量。</param>
        /// <param name="beta">现有 y 的系数。</param>
        /// <param name="output">输入输出向量，长度 rows。</param>
        /// <returns>写入的行数。</returns>
        static SizeType MultiplyAdd(const double* matrix, SizeType rows, SizeType cols,
                                    const double* vector, double beta, double* output) noexcept
        {
            if (matrix == nullptr || vector == nullptr || output == nullptr) { return 0; }
            for (SizeType r = 0; r < rows; ++r)
            {
                const double* row = matrix + r * cols;
                double sum = 0.0;
                for (SizeType c = 0; c < cols; ++c) { sum += row[c] * vector[c]; }
                output[r] = sum + beta * output[r];
            }
            return rows;
        }
    };
}
#endif  // ASL_MATHEMATICS_MATVECROWFAST_H
