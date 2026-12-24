// ASL/Algorithms/GridScanKernels.h
// 二维网格行列汇总与最大子矩形内核
#ifndef ASL_ALGORITHMS_GRIDSCANKERNELS_H
#define ASL_ALGORITHMS_GRIDSCANKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>二维网格行列汇总与最大子矩形内核内核。</summary>
    class GridScanKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GridScanKernels() = delete;
        /// <summary>逐行求和。</summary>
        /// <param name="grid">行优先网格。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>无返回值。</returns>
        static void RowSums(const Int32* grid, SizeType rows, SizeType cols, Int64* output) noexcept
        {
            for (SizeType r = 0; r < rows; ++r)
            {
                Int64 sum = 0;
                for (SizeType c = 0; c < cols; ++c) { sum += grid[r * cols + c]; }
                output[r] = sum;
            }
        }
        /// <summary>逐列求和。</summary>
        /// <param name="grid">行优先网格。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>无返回值。</returns>
        static void ColSums(const Int32* grid, SizeType rows, SizeType cols, Int64* output) noexcept
        {
            for (SizeType c = 0; c < cols; ++c)
            {
                Int64 sum = 0;
                for (SizeType r = 0; r < rows; ++r) { sum += grid[r * cols + c]; }
                output[c] = sum;
            }
        }
        /// <summary>求最大和子矩形（O(rows²·cols)）。</summary>
        /// <param name="grid">行优先网格。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>最大子矩形和，空网格返回 0。</returns>
        [[nodiscard]] static Int64 MaxSubRect(const Int32* grid, SizeType rows, SizeType cols) noexcept
        {
            if (grid == nullptr || rows == 0 || cols == 0) { return 0; }
            Int64* compressed = new Int64[cols];
            Int64 best = 0;
            bool first = true;
            for (SizeType top = 0; top < rows; ++top)
            {
                for (SizeType c = 0; c < cols; ++c) { compressed[c] = 0; }
                for (SizeType bottom = top; bottom < rows; ++bottom)
                {
                    for (SizeType c = 0; c < cols; ++c) { compressed[c] += grid[bottom * cols + c]; }
                    Int64 current = compressed[0];
                    for (SizeType c = 1; c < cols; ++c)
                    {
                        current = (current < 0) ? compressed[c] : current + compressed[c];
                        if (current > best || first) { best = current; first = false; }
                    }
                    if (cols == 1 && (compressed[0] > best || first)) { best = compressed[0]; first = false; }
                }
            }
            delete[] compressed;
            return best;
        }
    };
}
#endif  // ASL_ALGORITHMS_GRIDSCANKERNELS_H
