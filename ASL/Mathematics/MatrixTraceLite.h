// ASL/Mathematics/MatrixTraceLite.h
// 方阵迹工具
#ifndef ASL_MATHEMATICS_MATRIXTRACELITE_H
#define ASL_MATHEMATICS_MATRIXTRACELITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Mathematics
{
    /// <summary>方阵迹工具。</summary>
    class MatrixTraceLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixTraceLite() = delete;
        /// <summary>计算方阵主对角线元素之和；非方阵返回 0。</summary>
        /// <param name="data">行主序矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>对角线之和。</returns>
        [[nodiscard]] static double Compute(const double* data, SizeType rows, SizeType cols) noexcept
        {
                if (data == nullptr || rows != cols) { return 0.0; }
                double sum = 0.0;
                for (SizeType i = 0; i < rows; ++i) { sum += data[i * cols + i]; }
                return sum;
        }
        /// <summary>计算反对角线元素之和（n 阶方阵）。</summary>
        /// <param name="data">行主序矩阵。</param>
        /// <param name="n">阶数。</param>
        /// <returns>反对角线之和。</returns>
        [[nodiscard]] static double AntiDiagonal(const double* data, SizeType n) noexcept
        {
                if (data == nullptr) { return 0.0; }
                double sum = 0.0;
                for (SizeType i = 0; i < n; ++i) { sum += data[i * n + (n - 1 - i)]; }
                return sum;
        }
        /// <summary>判定行列数是否相等。</summary>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>方阵返回 true。</returns>
        [[nodiscard]] static bool IsSquare(SizeType rows, SizeType cols) noexcept
        {
            return rows == cols;
        }
        /// <summary>主对角线均值；空矩阵返回 0。</summary>
        /// <param name="data">行主序矩阵。</param>
        /// <param name="n">阶数。</param>
        /// <returns>对角线均值。</returns>
        [[nodiscard]] static double MeanDiagonal(const double* data, SizeType n) noexcept
        {
            if (data == nullptr || n == 0) { return 0.0; } return Compute(data, n, n) / static_cast<double>(n);
        }
    };
}
#endif  // ASL_MATHEMATICS_MATRIXTRACELITE_H
