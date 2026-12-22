// ASL/Algorithms/MatrixAddFast.h
// 矩阵加减
#ifndef ASL_ALGORITHMS_MATRIXADDFAST_H
#define ASL_ALGORITHMS_MATRIXADDFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>行主序矩阵的逐元素加法与减法。</summary>
    /// <remarks>
    /// 加减法只关心连续存储，因此统一退化成对 rows * cols 个元素的一维循环，
    /// 不需要二维下标计算；比例加法同时算完两次乘加，少走一遍内存。
    /// </remarks>
    class MatrixAddFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixAddFast() = delete;
        /// <summary>矩阵相加。</summary>
        /// <param name="destination">目标矩阵，长度为 rows * cols。</param>
        /// <param name="left">左矩阵。</param>
        /// <param name="right">右矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Add(Float32* destination, const Float32* left, const Float32* right,
                            SizeType rows, SizeType cols) noexcept
        {
            return AddScaled(destination, left, right, 1.0f, rows * cols);
        }
        /// <summary>比例加：destination = left + right * scale。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="left">左矩阵。</param>
        /// <param name="right">右矩阵。</param>
        /// <param name="scale">比例系数。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType AddScaled(Float32* destination, const Float32* left, const Float32* right,
                                  Float32 scale, SizeType count) noexcept
        {
            if (destination == nullptr || left == nullptr || right == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = left[index] + right[index] * scale;
            }
            return count;
        }
        /// <summary>矩阵相减。</summary>
        /// <param name="destination">目标矩阵，长度为 rows * cols。</param>
        /// <param name="left">左矩阵。</param>
        /// <param name="right">右矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Sub(Float32* destination, const Float32* left, const Float32* right,
                            SizeType rows, SizeType cols) noexcept
        {
            return AddScaled(destination, left, right, -1.0f, rows * cols);
        }
    };
}
#endif  // ASL_ALGORITHMS_MATRIXADDFAST_H
