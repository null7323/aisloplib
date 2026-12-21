// ============================================================================
//  ASL/Algorithms/MatrixMultiplyFast.h
//  整数矩阵乘法与逐元素运算：转置 B 提升行主序缓存局部性
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  行主序矩阵相乘若直接按 B 的列下标访问，会不断跨行跳跃造成缓存未命中。
//  本文件先把 B 转置到调用方缓冲，再让 A 行与 B 转置行连续点乘，并用
//  Int64 累加避免中间溢出；同时提供矩阵加法与主对角线迹查询。
// ============================================================================
#ifndef ASL_ALGORITHMS_MATRIXMULTIPLYFAST_H
#define ASL_ALGORITHMS_MATRIXMULTIPLYFAST_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>行主序整数矩阵基础运算工具。</summary>
    class MatrixMultiplyFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixMultiplyFast() = delete;

        /// <summary>计算 A(rowsA×colsA) × B(colsA×colsB)。</summary>
        /// <param name="a">左矩阵行主序数据。</param>
        /// <param name="rowsA">左矩阵行数。</param>
        /// <param name="colsA">左矩阵列数，也等于 B 行数。</param>
        /// <param name="b">右矩阵行主序数据。</param>
        /// <param name="colsB">右矩阵列数。</param>
        /// <param name="scratch">B 转置工作区，长度 colsA×colsB。</param>
        /// <param name="output">输出矩阵，长度 rowsA×colsB。</param>
        /// <returns>成功返回 true；空指针或维度为 0 返回 false。</returns>
        [[nodiscard]] static bool Multiply(const Int32* a, SizeType rowsA,
                                             SizeType colsA, const Int32* b,
                                             SizeType colsB, Int32* scratch,
                                             Int64* output) noexcept
        {
            if (a == nullptr || b == nullptr || scratch == nullptr ||
                output == nullptr || rowsA == 0 || colsA == 0 || colsB == 0)
            {
                return false;
            }
            for (SizeType r = 0; r < colsA; ++r)
            {
                for (SizeType c = 0; c < colsB; ++c)
                {
                    scratch[c * colsA + r] = b[r * colsB + c];
                }
            }
            for (SizeType r = 0; r < rowsA; ++r)
            {
                for (SizeType c = 0; c < colsB; ++c)
                {
                    Int64 sum = 0;
                    const Int32* rowA = a + r * colsA;
                    const Int32* colB = scratch + c * colsA;
                    for (SizeType k = 0; k < colsA; ++k)
                    {
                        sum += static_cast<Int64>(rowA[k]) *
                               static_cast<Int64>(colB[k]);
                    }
                    output[r * colsB + c] = sum;
                }
            }
            return true;
        }

        /// <summary>逐元素相加两个 Int64 矩阵。</summary>
        /// <param name="a">左矩阵。</param>
        /// <param name="b">右矩阵。</param>
        /// <param name="count">元素总数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>成功返回 true；空指针返回 false，空长度返回 true。</returns>
        [[nodiscard]] static bool Add(const Int64* a, const Int64* b,
                                        SizeType count,
                                        Int64* output) noexcept
        {
            if (count == 0) { return true; }
            if (a == nullptr || b == nullptr || output == nullptr)
            {
                return false;
            }
            for (SizeType i = 0; i < count; ++i) { output[i] = a[i] + b[i]; }
            return true;
        }

        /// <summary>计算 size×size 方阵的迹。</summary>
        /// <param name="matrix">方阵数据。</param>
        /// <param name="size">边长。</param>
        /// <param name="result">成功时写入主对角线之和。</param>
        /// <returns>成功返回 true；空指针或 size 为 0 返回 false。</returns>
        [[nodiscard]] static bool Trace(const Int64* matrix, SizeType size,
                                          Int64& result) noexcept
        {
            if (matrix == nullptr || size == 0) { return false; }
            Int64 sum = 0;
            for (SizeType i = 0; i < size; ++i)
            {
                sum += matrix[i * size + i];
            }
            result = sum;
            return true;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_MATRIXMULTIPLYFAST_H
