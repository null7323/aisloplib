// ASL/Mathematics/MatrixDiagExtract.h
// 主对角线提取工具
#ifndef ASL_MATHEMATICS_MATRIXDIAGEXTRACT_H
#define ASL_MATHEMATICS_MATRIXDIAGEXTRACT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Mathematics
{
    /// <summary>主对角线提取工具。</summary>
    class MatrixDiagExtract final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixDiagExtract() = delete;
        /// <summary>提取主对角线到输出数组（长度取 rows 与 cols 较小值）。</summary>
        /// <param name="data">行主序矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>无返回值。</returns>
        static void Extract(const double* data, SizeType rows, SizeType cols, double* output) noexcept
        {
                if (data == nullptr || output == nullptr) { return; }
                const SizeType n = rows < cols ? rows : cols;
                for (SizeType i = 0; i < n; ++i) { output[i] = data[i * cols + i]; }
        }
        /// <summary>复制指定行到输出数组。</summary>
        /// <param name="data">行主序矩阵。</param>
        /// <param name="cols">列数。</param>
        /// <param name="row">行号。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>无返回值。</returns>
        static void ExtractRow(const double* data, SizeType cols, SizeType row, double* output) noexcept
        {
                if (data == nullptr || output == nullptr) { return; }
                for (SizeType j = 0; j < cols; ++j) { output[j] = data[row * cols + j]; }
        }
        /// <summary>复制指定列到输出数组。</summary>
        /// <param name="data">行主序矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="col">列号。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>无返回值。</returns>
        static void ExtractCol(const double* data, SizeType rows, SizeType cols, SizeType col, double* output) noexcept
        {
                if (data == nullptr || output == nullptr) { return; }
                for (SizeType i = 0; i < rows; ++i) { output[i] = data[i * cols + col]; }
        }
        /// <summary>主对角线元素个数。</summary>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>对角线长度。</returns>
        [[nodiscard]] static SizeType DiagonalLength(SizeType rows, SizeType cols) noexcept
        {
            return rows < cols ? rows : cols;
        }
    };
}
#endif  // ASL_MATHEMATICS_MATRIXDIAGEXTRACT_H
