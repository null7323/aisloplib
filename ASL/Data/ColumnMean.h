// ASL/Data/ColumnMean.h
// 矩阵列均值
#ifndef ASL_DATA_COLUMNMEAN_H
#define ASL_DATA_COLUMNMEAN_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>矩阵列均值工具。</summary>
    class ColumnMean final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ColumnMean() = delete;
        /// <summary>计算行主序矩阵每一列的整数均值（向零截断）。</summary>
        /// <param name="matrix">行主序矩阵数据。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="means">输出每列均值数组，长度至少为 cols。</param>
        /// <returns>输出的列数；rows 为 0 时返回 0。</returns>
        static SizeType Compute(const Int32* matrix, SizeType rows, SizeType cols, Int32* means)
        {
            if (rows == 0) { return 0; }
            for (SizeType c = 0; c < cols; ++c)
            {
                Int64 total = 0;
                for (SizeType r = 0; r < rows; ++r)
                {
                    total += matrix[r * cols + c];
                }
                means[c] = static_cast<Int32>(total / static_cast<Int64>(rows));
            }
            return cols;
        }

        public:
        /// <summary>从 64 位字中提取任意位段；width 为 0 返回 0。</summary>
        /// <param name="value">源字。</param>
        /// <param name="offset">起始位。</param>
        /// <param name="width">位宽。</param>
        /// <returns>提取的位段值。</returns>
        [[nodiscard]] static UInt64 ExtractBits(UInt64 value, SizeType offset, SizeType width) noexcept
        {
            if (width == 0 || offset >= 64) { return 0; }
            const UInt64 shifted = value >> offset;
            const UInt64 mask = width >= 64 - offset ? (~0ull << (64 - offset)) : ((1ull << width) - 1ull);
            return shifted & mask;
        }

        /// <summary>把位段写入目标字的指定位置（先清零再写入）。</summary>
        /// <param name="target">目标字。</param>
        /// <param name="field">待写入位段。</param>
        /// <param name="offset">起始位。</param>
        /// <param name="width">位宽。</param>
        /// <returns>更新后的字。</returns>
        [[nodiscard]] static UInt64 InsertBits(UInt64 target, UInt64 field, SizeType offset, SizeType width) noexcept
        {
            if (width == 0 || offset >= 64) { return target; }
            const UInt64 mask = width >= 64 - offset ? (~0ull << (64 - offset)) : ((1ull << width) - 1ull);
            return (target & ~(mask << offset)) | ((field & mask) << offset);
        }

        /// <summary>整数最高置位位置加一（0 返回 0）。</summary>
        /// <param name="value">输入无符号整数。</param>
        /// <returns>有效二进制位数。</returns>
        [[nodiscard]] static SizeType BitLength(UInt64 value) noexcept
        {
            SizeType bits = 0;
            while (value != 0) { ++bits; value >>= 1; }
            return bits;
        }

        /// <summary>向上取整到 2 的幂（不超过 2 的 63 次方）。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>不小于输入的最小 2 的幂。</returns>
        [[nodiscard]] static UInt64 RoundUpPow2(UInt64 value) noexcept
        {
            if (value <= 1) { return 1; }
            if (value > (1ull << 63)) { return 1ull << 63; }
            UInt64 result = 1;
            while (result < value) { result <<= 1; }
            return result;
        }

        /// <summary>按 2 的幂对齐向下取整；alignment 非 2 的幂时退化为加法取模。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="alignment">对齐粒度。</param>
        /// <returns>对齐后的值。</returns>
        [[nodiscard]] static UInt64 AlignDown(UInt64 value, UInt64 alignment) noexcept
        {
            if (alignment == 0) { return value; }
            if ((alignment & (alignment - 1)) == 0) { return value & ~(alignment - 1); }
            return value - (value % alignment);
        }

    };
}
#endif  // ASL_DATA_COLUMNMEAN_H
