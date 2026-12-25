// ASL/Mathematics/MatrixScaleInPlace.h
// 矩阵原地缩放工具
#ifndef ASL_MATHEMATICS_MATRIXSCALEINPLACE_H
#define ASL_MATHEMATICS_MATRIXSCALEINPLACE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Mathematics
{
    /// <summary>矩阵原地缩放工具。</summary>
    class MatrixScaleInPlace final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixScaleInPlace() = delete;
        /// <summary>原地按 factor 缩放矩阵全部元素。</summary>
        /// <param name="data">矩阵首地址。</param>
        /// <param name="count">元素总数。</param>
        /// <param name="factor">缩放系数。</param>
        /// <returns>无返回值。</returns>
        static void Apply(double* data, SizeType count, double factor) noexcept
        {
                if (data == nullptr) { return; }
                for (SizeType i = 0; i < count; ++i) { data[i] *= factor; }
        }
        /// <summary>原地缩放指定行。</summary>
        /// <param name="data">行主序矩阵。</param>
        /// <param name="cols">列数。</param>
        /// <param name="row">行号。</param>
        /// <param name="factor">缩放系数。</param>
        /// <returns>无返回值。</returns>
        static void ScaleRow(double* data, SizeType cols, SizeType row, double factor) noexcept
        {
                if (data == nullptr) { return; }
                for (SizeType j = 0; j < cols; ++j) { data[row * cols + j] *= factor; }
        }
        /// <summary>原地取反全部元素。</summary>
        /// <param name="data">矩阵首地址。</param>
        /// <param name="count">元素总数。</param>
        /// <returns>无返回值。</returns>
        static void Negate(double* data, SizeType count) noexcept
        {
                if (data == nullptr) { return; }
                for (SizeType i = 0; i < count; ++i) { data[i] = -data[i]; }
        }
        /// <summary>计算矩阵元素总和。</summary>
        /// <param name="data">矩阵首地址。</param>
        /// <param name="count">元素总数。</param>
        /// <returns>元素总和。</returns>
        [[nodiscard]] static double Sum(const double* data, SizeType count) noexcept
        {
                if (data == nullptr) { return 0.0; }
                double sum = 0.0;
                for (SizeType i = 0; i < count; ++i) { sum += data[i]; }
                return sum;
        }
    };
}
#endif  // ASL_MATHEMATICS_MATRIXSCALEINPLACE_H
