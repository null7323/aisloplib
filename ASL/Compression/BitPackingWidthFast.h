// ============================================================================
//  ASL/Compression/BitPackingWidthFast.h
//  定宽位打包快速路径：1..64 位任意宽度 LSB 优先连续打包与解包
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  倒排列表差值与整数列压缩常按"本块最大值的位宽"紧凑存放，每项只占
//  必要位数。逐项字节对齐会浪费一半以上空间；本文件用 64 位累加器按位
//  追加并每次吐出完整字节，解包反向取位，支持 1 到 64 位且无需额外填充
//  以外的元数据，写入前检查精确字节数。
// ============================================================================
#ifndef ASL_COMPRESSION_BITPACKINGWIDTHFAST_H
#define ASL_COMPRESSION_BITPACKINGWIDTHFAST_H

#include "../Core/Types.h"

namespace ASL::Compression
{
    /// <summary>定宽整数位打包与解包工具。</summary>
    class BitPackingWidthFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitPackingWidthFast() = delete;

        /// <summary>计算表示最大值所需的最少位数。</summary>
        /// <param name="maxValue">最大无符号值。</param>
        /// <returns>1..64 位；0 返回 1。</returns>
        [[nodiscard]] static UInt32 BitsRequired(UInt64 maxValue) noexcept
        {
            if (maxValue == 0) { return 1; }
            UInt32 bits = 0;
            while (maxValue != 0)
            {
                ++bits;
                maxValue >>= 1;
            }
            return bits;
        }

        /// <summary>计算打包 count 个 width 位值需要的字节数。</summary>
        /// <param name="count">值个数。</param>
        /// <param name="width">每个值位宽，范围 1..64。</param>
        /// <returns>所需字节数；宽度非法返回 0。</returns>
        [[nodiscard]] static SizeType PackedBytes(SizeType count,
                                                    UInt32 width) noexcept
        {
            if (width == 0 || width > 64) { return 0; }
            const UInt64 totalBits = static_cast<UInt64>(count) * width;
            return static_cast<SizeType>((totalBits + 7) / 8);
        }

        /// <summary>把无符号值按固定位宽连续打包到输出缓冲。</summary>
        /// <param name="values">输入值数组。</param>
        /// <param name="count">值个数。</param>
        /// <param name="width">每个值位宽，范围 1..64。</param>
        /// <param name="output">输出字节缓冲。</param>
        /// <param name="outputBytes">输出缓冲容量。</param>
        /// <returns>写出的字节数；容量不足或参数非法返回 0。</returns>
        [[nodiscard]] static SizeType Pack(const UInt64* values, SizeType count,
                                             UInt32 width, UInt8* output,
                                             SizeType outputBytes) noexcept
        {
            if (width == 0 || width > 64) { return 0; }
            if (count == 0) { return 0; }
            if (values == nullptr || output == nullptr) { return 0; }
            const SizeType needed = PackedBytes(count, width);
            if (needed > outputBytes) { return 0; }
            UInt64 accumulator = 0;
            UInt32 bits = 0;
            SizeType written = 0;
            const UInt64 widthMask = (width == 64) ? ~0ull
                                                   : ((1ull << width) - 1ull);
            for (SizeType i = 0; i < count; ++i)
            {
                UInt64 remainder = values[i] & widthMask;
                UInt32 remaining = width;
                while (remaining > 0)
                {
                    const UInt32 room = 64 - bits;
                    const UInt32 chunk = remaining < room ? remaining : room;
                    const UInt64 chunkMask = (chunk == 64)
                                           ? ~0ull : ((1ull << chunk) - 1ull);
                    accumulator |= (remainder & chunkMask) << bits;
                    if (chunk == 64) { remainder = 0; }
                    else { remainder >>= chunk; }
                    bits += chunk;
                    remaining -= chunk;
                    while (bits >= 8)
                    {
                        output[written++] = static_cast<UInt8>(accumulator & 0xFFull);
                        accumulator >>= 8;
                        bits -= 8;
                    }
                }
            }
            if (bits > 0)
            {
                output[written++] = static_cast<UInt8>(accumulator & 0xFFull);
            }
            return written;
        }

        /// <summary>按固定位宽从字节缓冲解包无符号值。</summary>
        /// <param name="input">输入字节缓冲。</param>
        /// <param name="inputBytes">输入字节数。</param>
        /// <param name="count">要解包的值个数。</param>
        /// <param name="width">每个值位宽，范围 1..64。</param>
        /// <param name="output">输出值数组。</param>
        /// <returns>成功返回解包个数 count；参数非法或数据不足返回 0。</returns>
        [[nodiscard]] static SizeType Unpack(const UInt8* input, SizeType inputBytes,
                                              SizeType count, UInt32 width,
                                              UInt64* output) noexcept
        {
            if (width == 0 || width > 64) { return 0; }
            if (count == 0) { return 0; }
            if (input == nullptr || output == nullptr) { return 0; }
            if (PackedBytes(count, width) > inputBytes) { return 0; }
            SizeType cursor = 0;
            UInt64 accumulator = 0;
            UInt32 bits = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                UInt64 value = 0;
                UInt32 obtained = 0;
                while (obtained < width)
                {
                    if (bits == 0)
                    {
                        accumulator = input[cursor++];
                        bits = 8;
                    }
                    UInt32 take = width - obtained;
                    if (take > bits) { take = bits; }
                    const UInt64 mask = (take == 64)
                                      ? ~0ull : ((1ull << take) - 1ull);
                    value |= (accumulator & mask) << obtained;
                    accumulator >>= take;
                    bits -= take;
                    obtained += take;
                }
                output[i] = value;
            }
            return count;
        }
    };
}  // namespace ASL::Compression

#endif  // ASL_COMPRESSION_BITPACKINGWIDTHFAST_H
