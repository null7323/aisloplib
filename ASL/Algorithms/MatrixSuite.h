// ASL/Algorithms/MatrixSuite.h
// 小矩阵旋转、转折与三阶行列式工具
#ifndef ASL_ALGORITHMS_MATRIXSUITE_H
#define ASL_ALGORITHMS_MATRIXSUITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>小矩阵旋转、转折与三阶行列式工具。</summary>
    class MatrixSuite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixSuite() = delete;
        /// <summary>原地顺时针旋转 n×n 矩阵 90 度。</summary>
        /// <param name="matrix">方阵数据。</param>
        /// <param name="n">边长。</param>
        /// <returns>无返回值。</returns>
        static void Rotate90(Int32* matrix, SizeType n) noexcept
        {
            for (SizeType layer = 0; layer < n / 2; ++layer)
            {
                const SizeType last = n - 1 - layer;
                for (SizeType i = layer; i < last; ++i)
                {
                    const SizeType offset = i - layer;
                    const Int32 top = matrix[layer * n + i];
                    matrix[layer * n + i] = matrix[(last - offset) * n + layer];
                    matrix[(last - offset) * n + layer] = matrix[last * n + (last - offset)];
                    matrix[last * n + (last - offset)] = matrix[i * n + last];
                    matrix[i * n + last] = top;
                }
            }
        }
        /// <summary>求 3×3 行列式。</summary>
        /// <param name="m">行优先 9 元素。</param>
        /// <returns>行列式值。</returns>
        [[nodiscard]] static Int64 Determinant3(const Int32* m) noexcept
        {
            return static_cast<Int64>(m[0]) * (static_cast<Int64>(m[4]) * m[8] - static_cast<Int64>(m[5]) * m[7])
                 - static_cast<Int64>(m[1]) * (static_cast<Int64>(m[3]) * m[8] - static_cast<Int64>(m[5]) * m[6])
                 + static_cast<Int64>(m[2]) * (static_cast<Int64>(m[3]) * m[7] - static_cast<Int64>(m[4]) * m[6]);
        }
        /// <summary>顺时针螺旋输出矩阵。</summary>
        /// <param name="matrix">行优先矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="output">输出数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>写入元素数，容量不足返回 0。</returns>
        static SizeType SpiralOrder(const Int32* matrix, SizeType rows, SizeType cols, Int32* output, SizeType capacity)
        {
            if (matrix == nullptr || output == nullptr || rows == 0 || cols == 0) { return 0; }
            if (rows * cols > capacity) { return 0; }
            SizeType top = 0, bottom = rows - 1, left = 0, right = cols - 1, count = 0;
            while (top <= bottom && left <= right)
            {
                for (SizeType c = left; c <= right; ++c) { output[count++] = matrix[top * cols + c]; }
                ++top;
                for (SizeType r = top; r <= bottom; ++r) { output[count++] = matrix[r * cols + right]; }
                if (right == 0) { break; }
                --right;
                if (top <= bottom)
                {
                    for (SizeType c = right + 1; c-- > left;) { output[count++] = matrix[bottom * cols + c]; }
                    --bottom;
                }
                if (left <= right && top <= bottom)
                {
                    for (SizeType r = bottom + 1; r-- > top;) { output[count++] = matrix[r * cols + left]; }
                    ++left;
                }
            }
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_MATRIXSUITE_H
