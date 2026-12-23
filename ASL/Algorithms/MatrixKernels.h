// ASL/Algorithms/MatrixKernels.h
// 整型矩阵运算内核
#ifndef ASL_ALGORITHMS_MATRIXKERNELS_H
#define ASL_ALGORITHMS_MATRIXKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>整型矩阵运算内核工具。</summary>
    class MatrixKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixKernels() = delete;
        /// <summary>矩阵转置。</summary>
        /// <param name="source">源矩阵（行主序）。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="destination">目标矩阵，尺寸 cols × rows。</param>
        /// <returns>写入元素个数。</returns>
        static SizeType Transpose(const Int32* source, SizeType rows, SizeType cols,
                                  Int32* destination) noexcept
        {
            if (source == nullptr || destination == nullptr) { return 0; }
            for (SizeType r = 0; r < rows; ++r)
            {
                for (SizeType c = 0; c < cols; ++c)
                {
                    destination[c * rows + r] = source[r * cols + c];
                }
            }
            return rows * cols;
        }
        /// <summary>饱和加法合并两个数组。</summary>
        /// <param name="left">左数组。</param>
        /// <param name="right">右数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>输出元素个数。</returns>
        static SizeType Add(const Int32* left, const Int32* right, SizeType count,
                            Int32* output) noexcept
        {
            if (left == nullptr || right == nullptr || output == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                output[i] = ClampInt32(static_cast<Int64>(left[i]) + right[i]);
            }
            return count;
        }
        /// <summary>饱和数乘。</summary>
        /// <param name="source">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="factor">倍数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>输出元素个数。</returns>
        static SizeType Scale(const Int32* source, SizeType count, Int32 factor,
                              Int32* output) noexcept
        {
            if (source == nullptr || output == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                output[i] = ClampInt32(static_cast<Int64>(source[i]) * factor);
            }
            return count;
        }
        /// <summary>计算方阵迹（主对角线和）。</summary>
        /// <param name="matrix">方阵数据。</param>
        /// <param name="order">阶数。</param>
        /// <returns>迹。</returns>
        [[nodiscard]] static Int64 Trace(const Int32* matrix, SizeType order) noexcept
        {
            if (matrix == nullptr) { return 0; }
            Int64 total = 0;
            for (SizeType i = 0; i < order; ++i) { total += matrix[i * order + i]; }
            return total;
        }
        /// <summary>矩阵乘向量（结果用 64 位累加）。</summary>
        /// <param name="matrix">行主序矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="vector">列向量，长度 cols。</param>
        /// <param name="output">输出向量，长度 rows。</param>
        /// <returns>输出元素个数；参数非法返回 0。</returns>
        static SizeType MatVec(const Int32* matrix, SizeType rows, SizeType cols,
                               const Int32* vector, Int64* output) noexcept
        {
            if (matrix == nullptr || vector == nullptr || output == nullptr) { return 0; }
            for (SizeType r = 0; r < rows; ++r)
            {
                Int64 total = 0;
                for (SizeType c = 0; c < cols; ++c) { total += static_cast<Int64>(matrix[r * cols + c]) * vector[c]; }
                output[r] = total;
            }
            return rows;
        }
    private:
        /// <summary>把 64 位值饱和到 Int32。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>饱和结果。</returns>
        [[nodiscard]] static Int32 ClampInt32(Int64 value) noexcept
        {
            if (value > 2147483647ll) { return 2147483647; }
            if (value < -2147483648ll) { return static_cast<Int32>(-2147483647ll - 1); }
            return static_cast<Int32>(value);
        }
    };
}
#endif  // ASL_ALGORITHMS_MATRIXKERNELS_H
