// ASL/Data/MatrixStatsKernels.h
// 矩阵统计与归一化内核
#ifndef ASL_DATA_MATRIXSTATSKERNELS_H
#define ASL_DATA_MATRIXSTATSKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>矩阵统计与归一化内核工具。</summary>
    class MatrixStatsKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MatrixStatsKernels() = delete;
        /// <summary>计算每行最小值。</summary>
        /// <param name="matrix">行主序矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="output">输出数组，长度至少 rows。</param>
        /// <returns>输出行数；参数非法返回 0。</returns>
        static SizeType RowMin(const Int32* matrix, SizeType rows, SizeType cols, Int32* output) noexcept
        {
            if (matrix == nullptr || output == nullptr || rows == 0 || cols == 0) { return 0; }
            for (SizeType r = 0; r < rows; ++r)
            {
                Int32 best = matrix[r * cols];
                for (SizeType c = 1; c < cols; ++c)
                {
                    const Int32 value = matrix[r * cols + c];
                    if (value < best) { best = value; }
                }
                output[r] = best;
            }
            return rows;
        }
        /// <summary>计算每行最大值。</summary>
        /// <param name="matrix">行主序矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="output">输出数组，长度至少 rows。</param>
        /// <returns>输出行数；参数非法返回 0。</returns>
        static SizeType RowMax(const Int32* matrix, SizeType rows, SizeType cols, Int32* output) noexcept
        {
            if (matrix == nullptr || output == nullptr || rows == 0 || cols == 0) { return 0; }
            for (SizeType r = 0; r < rows; ++r)
            {
                Int32 best = matrix[r * cols];
                for (SizeType c = 1; c < cols; ++c)
                {
                    const Int32 value = matrix[r * cols + c];
                    if (value > best) { best = value; }
                }
                output[r] = best;
            }
            return rows;
        }
        /// <summary>计算每列和（64 位累加）。</summary>
        /// <param name="matrix">行主序矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="output">输出数组，长度至少 cols。</param>
        /// <returns>输出列数；参数非法返回 0。</returns>
        static SizeType ColumnSum(const Int32* matrix, SizeType rows, SizeType cols, Int64* output) noexcept
        {
            if (matrix == nullptr || output == nullptr || rows == 0 || cols == 0) { return 0; }
            for (SizeType c = 0; c < cols; ++c)
            {
                Int64 total = 0;
                for (SizeType r = 0; r < rows; ++r) { total += matrix[r * cols + c]; }
                output[c] = total;
            }
            return cols;
        }
        /// <summary>计算矩阵所有元素总和。</summary>
        /// <param name="matrix">行主序矩阵。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <returns>总和；参数非法返回 0。</returns>
        [[nodiscard]] static Int64 TotalSum(const Int32* matrix, SizeType rows, SizeType cols) noexcept
        {
            if (matrix == nullptr) { return 0; }
            Int64 total = 0;
            const SizeType count = rows * cols;
            for (SizeType i = 0; i < count; ++i) { total += matrix[i]; }
            return total;
        }
        /// <summary>把数组线性映射到 [low, high] 区间。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="low">输出下界。</param>
        /// <param name="high">输出上界。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>输出元素个数；空数组返回 0。</returns>
        static SizeType NormalizeMinMax(const Int32* data, SizeType count, Int32 low, Int32 high,
                                        Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr || count == 0) { return 0; }
            Int32 minimum = data[0], maximum = data[0];
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i] < minimum) { minimum = data[i]; }
                if (data[i] > maximum) { maximum = data[i]; }
            }
            if (minimum == maximum)
            {
                for (SizeType i = 0; i < count; ++i) { output[i] = low; }
                return count;
            }
            const Int64 span = static_cast<Int64>(maximum) - minimum;
            const Int64 target = static_cast<Int64>(high) - low;
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 offset = static_cast<Int64>(data[i]) - minimum;
                output[i] = static_cast<Int32>(low + offset * target / span);
            }
            return count;
        }
    };
}
#endif  // ASL_DATA_MATRIXSTATSKERNELS_H
