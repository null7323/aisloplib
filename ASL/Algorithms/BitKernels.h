// ASL/Algorithms/BitKernels.h
// 32/64 位位运算内核
#ifndef ASL_ALGORITHMS_BITKERNELS_H
#define ASL_ALGORITHMS_BITKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>32/64 位位运算内核工具。</summary>
    class BitKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitKernels() = delete;
        /// <summary>统计 32 位值中置位个数。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>置位个数。</returns>
        [[nodiscard]] static UInt32 PopCount32(UInt32 value) noexcept
        {
            value = value - ((value >> 1) & 0x55555555u);
            value = (value & 0x33333333u) + ((value >> 2) & 0x33333333u);
            return (((value + (value >> 4)) & 0x0F0F0F0Fu) * 0x01010101u) >> 24;
        }
        /// <summary>统计 64 位值中置位个数。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>置位个数。</returns>
        [[nodiscard]] static UInt32 PopCount64(UInt64 value) noexcept
        {
            return PopCount32(static_cast<UInt32>(value)) + PopCount32(static_cast<UInt32>(value >> 32));
        }
        /// <summary>统计 32 位值前导零个数（0 返回 32）。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>前导零个数。</returns>
        [[nodiscard]] static UInt32 CountLeadingZeros32(UInt32 value) noexcept
        {
            if (value == 0) { return 32; }
            UInt32 count = 0;
            for (UInt32 bit = 0x80000000u; (value & bit) == 0; bit >>= 1) { ++count; }
            return count;
        }
        /// <summary>统计 32 位值尾随零个数（0 返回 32）。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>尾随零个数。</returns>
        [[nodiscard]] static UInt32 CountTrailingZeros32(UInt32 value) noexcept
        {
            if (value == 0) { return 32; }
            UInt32 count = 0;
            while ((value & 1u) == 0) { value >>= 1; ++count; }
            return count;
        }
        /// <summary>判断 64 位值是否为 2 的幂（0 不是）。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>是 2 的幂返回 true。</returns>
        [[nodiscard]] static bool IsPowerOfTwo(UInt64 value) noexcept
        {
            return value != 0 && (value & (value - 1)) == 0;
        }
        /// <summary>按位反转 32 位值。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>反转结果。</returns>
        [[nodiscard]] static UInt32 ReverseBits32(UInt32 value) noexcept
        {
            value = ((value & 0x55555555u) << 1) | ((value >> 1) & 0x55555555u);
            value = ((value & 0x33333333u) << 2) | ((value >> 2) & 0x33333333u);
            value = ((value & 0x0F0F0F0Fu) << 4) | ((value >> 4) & 0x0F0F0F0Fu);
            value = ((value & 0x00FF00FFu) << 8) | ((value >> 8) & 0x00FF00FFu);
            return (value << 16) | (value >> 16);
        }
    };
}
#endif  // ASL_ALGORITHMS_BITKERNELS_H
