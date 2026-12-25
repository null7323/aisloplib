// ASL/IO/ByteSizeAlign.h
// 字节对齐向上取整
#ifndef ASL_IO_BYTESIZEALIGN_H
#define ASL_IO_BYTESIZEALIGN_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>字节对齐向上取整工具。</summary>
    class ByteSizeAlign final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ByteSizeAlign() = delete;
        /// <summary>将字节数向上对齐到指定边界。</summary>
        /// <param name="size">原始字节数。</param>
        /// <param name="alignment">对齐边界，需大于 0。</param>
        /// <returns>对齐后的字节数；alignment 为 0 时返回原值。</returns>
        [[nodiscard]] static SizeType Align(SizeType size, SizeType alignment)
        {
            if (alignment == 0) { return size; }
            const SizeType rem = size % alignment;
            return rem == 0 ? size : size + (alignment - rem);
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
#endif  // ASL_IO_BYTESIZEALIGN_H
