// ============================================================================
//  ASL/Collections/BitFieldFast.h
//  跨字位域提取与写入：1..64 位任意位偏移，最多跨两个 UInt64 字
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  紧凑位打包（协议头、磁盘格式、位图索引）常把 1..64 位字段放在任意
//  位偏移，字段可能跨越 UInt64 字边界。逐位读取或写入会带来多次循环与
//  分支；本文件先定位起始字与位内偏移，单字内一次移位加掩码，跨字时
//  合并低字高位段与高字低位段，并在越界时返回 false 且不修改存储。
// ============================================================================
#ifndef ASL_COLLECTIONS_BITFIELDFAST_H
#define ASL_COLLECTIONS_BITFIELDFAST_H

#include "../Core/Types.h"

namespace ASL::Collections
{
    /// <summary>UInt64 字数组上的跨字位域读写工具。</summary>
    class BitFieldFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitFieldFast() = delete;

        /// <summary>从位数组提取指定偏移与宽度的无符号字段。</summary>
        /// <param name="words">位数组（每字 64 位，小端位编号）。</param>
        /// <param name="wordCount">字个数。</param>
        /// <param name="bitOffset">字段起始位偏移。</param>
        /// <param name="width">字段宽度，范围 1..64。</param>
        /// <param name="output">成功时写入低位对齐的字段值，失败保持不变。</param>
        /// <returns>字数组范围足够返回 true；宽度非法或越界返回 false。</returns>
        [[nodiscard]] static bool TryExtract(const UInt64* words,
                                              SizeType wordCount,
                                              SizeType bitOffset,
                                              UInt32 width,
                                              UInt64& output) noexcept
        {
            if (words == nullptr || width == 0 || width > 64) { return false; }
            const SizeType wordIndex = bitOffset / 64;
            const UInt32 shift = static_cast<UInt32>(bitOffset % 64);
            if (wordIndex >= wordCount) { return false; }
            if (shift + width <= 64)
            {
                output = (words[wordIndex] >> shift) & LowMask(width);
                return true;
            }
            if (wordIndex + 1 >= wordCount) { return false; }
            const UInt32 lowBits = 64 - shift;
            const UInt64 low = words[wordIndex] >> shift;
            const UInt64 high = words[wordIndex + 1] & LowMask(width - lowBits);
            output = low | (high << lowBits);
            return true;
        }

        /// <summary>向位数组写入指定偏移与宽度的无符号字段（保留位域外位）。</summary>
        /// <param name="words">可写位数组。</param>
        /// <param name="wordCount">字个数。</param>
        /// <param name="bitOffset">字段起始位偏移。</param>
        /// <param name="width">字段宽度，范围 1..64。</param>
        /// <param name="value">待写入值（仅低 width 位有效）。</param>
        /// <returns>成功写入返回 true；宽度非法或越界返回 false 且不改存储。</returns>
        [[nodiscard]] static bool TryDeposit(UInt64* words, SizeType wordCount,
                                              SizeType bitOffset, UInt32 width,
                                              UInt64 value) noexcept
        {
            if (words == nullptr || width == 0 || width > 64) { return false; }
            const SizeType wordIndex = bitOffset / 64;
            const UInt32 shift = static_cast<UInt32>(bitOffset % 64);
            if (wordIndex >= wordCount) { return false; }
            const UInt64 maskedValue = value & LowMask(width);
            if (shift + width <= 64)
            {
                const UInt64 mask = LowMask(width) << shift;
                words[wordIndex] = (words[wordIndex] & ~mask) | (maskedValue << shift);
                return true;
            }
            if (wordIndex + 1 >= wordCount) { return false; }
            const UInt32 lowBits = 64 - shift;
            const UInt64 lowMask = ~0ull << shift;
            const UInt64 highBits = width - lowBits;
            const UInt64 highMask = LowMask(highBits);
            words[wordIndex] = (words[wordIndex] & ~lowMask) |
                               ((maskedValue << shift) & lowMask);
            words[wordIndex + 1] = (words[wordIndex + 1] & ~highMask) |
                                   ((maskedValue >> lowBits) & highMask);
            return true;
        }

        /// <summary>读取单个位（0 或 1）。</summary>
        /// <param name="words">位数组。</param>
        /// <param name="wordCount">字个数。</param>
        /// <param name="bitIndex">位下标。</param>
        /// <returns>位值；越界返回 false。</returns>
        [[nodiscard]] static bool GetBit(const UInt64* words, SizeType wordCount,
                                          SizeType bitIndex,
                                          bool& output) noexcept
        {
            const SizeType wordIndex = bitIndex / 64;
            if (words == nullptr || wordIndex >= wordCount) { return false; }
            output = ((words[wordIndex] >> (bitIndex % 64)) & 1ull) != 0;
            return true;
        }

        /// <summary>设置单个位（不修改其他位）。</summary>
        /// <param name="words">可写位数组。</param>
        /// <param name="wordCount">字个数。</param>
        /// <param name="bitIndex">位下标。</param>
        /// <param name="value">目标位值。</param>
        /// <returns>位下标越界返回 false 且不修改存储。</returns>
        [[nodiscard]] static bool SetBit(UInt64* words, SizeType wordCount,
                                          SizeType bitIndex, bool value) noexcept
        {
            const SizeType wordIndex = bitIndex / 64;
            if (words == nullptr || wordIndex >= wordCount) { return false; }
            const UInt64 mask = 1ull << (bitIndex % 64);
            if (value) { words[wordIndex] |= mask; }
            else { words[wordIndex] &= ~mask; }
            return true;
        }

    private:
        static UInt64 LowMask(UInt32 bits) noexcept
        {
            return bits >= 64 ? ~0ull : ((1ull << bits) - 1ull);
        }
    };
}  // namespace ASL::Collections

#endif  // ASL_COLLECTIONS_BITFIELDFAST_H
