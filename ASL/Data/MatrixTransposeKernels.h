// ASL/Data/MatrixTransposeKernels.h
// 矩阵转置与对称性检查内核
#ifndef ASL_DATA_MATRIXTRANSPOSEKERNELS_H
#define ASL_DATA_MATRIXTRANSPOSEKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>矩阵转置与对称性检查内核内核。</summary>
    class MatrixTransposeKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixTransposeKernels() = delete;
        /// <summary>将行优先矩阵转置写入目标矩阵。</summary>
        /// <param name="source">源矩阵。</param>
        /// <param name="rows">源行数。</param>
        /// <param name="cols">源列数。</param>
        /// <param name="target">目标矩阵（cols×rows）。</param>
        /// <returns>无返回值。</returns>
        static void Transpose(const Int32* source, SizeType rows, SizeType cols, Int32* target) noexcept
        {
            for (SizeType r = 0; r < rows; ++r)
            {
                for (SizeType c = 0; c < cols; ++c)
                {
                    target[c * rows + r] = source[r * cols + c];
                }
            }
        }
        /// <summary>判断方阵是否对称。</summary>
        /// <param name="matrix">输入方阵。</param>
        /// <param name="size">边长。</param>
        /// <returns>对称返回 true。</returns>
        [[nodiscard]] static bool IsSymmetricSquare(const Int32* matrix, SizeType size) noexcept
        {
            for (SizeType r = 0; r < size; ++r)
            {
                for (SizeType c = r + 1; c < size; ++c)
                {
                    if (matrix[r * size + c] != matrix[c * size + r]) { return false; }
                }
            }
            return true;
        }
        /// <summary>求方阵主对角线之和。</summary>
        /// <param name="matrix">输入方阵。</param>
        /// <param name="size">边长。</param>
        /// <returns>对角线之和。</returns>
        [[nodiscard]] static Int64 DiagonalSum(const Int32* matrix, SizeType size) noexcept
        {
            Int64 sum = 0;
            for (SizeType i = 0; i < size; ++i) { sum += matrix[i * size + i]; }
            return sum;
        }
    };
}
#endif  // ASL_DATA_MATRIXTRANSPOSEKERNELS_H
