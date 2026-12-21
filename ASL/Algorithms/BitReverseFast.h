// ============================================================================
//  ASL/Algorithms/BitReverseFast.h
//  位反转：8/16/32/64 位整数的位序翻转与字节序列整体位反转
// ============================================================================
#ifndef ASL_ALGORITHMS_BITREVERSEFAST_H
#define ASL_ALGORITHMS_BITREVERSEFAST_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>位序翻转工具。</summary>
    class BitReverseFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitReverseFast() = delete;

        /// <summary>翻转 8 位整数的位顺序。</summary>
        /// <param name="value">输入字节。</param>
        /// <returns>位反转结果。</returns>
        [[nodiscard]] static UInt8 Reverse8(UInt8 value) noexcept
        {
            UInt32 x = value;
            x = ((x & 0xF0u) >> 4) | ((x & 0x0Fu) << 4);
            x = ((x & 0xCCu) >> 2) | ((x & 0x33u) << 2);
            x = ((x & 0xAAu) >> 1) | ((x & 0x55u) << 1);
            return static_cast<UInt8>(x);
        }

        /// <summary>翻转 16 位整数的位顺序。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>位反转结果。</returns>
        [[nodiscard]] static UInt16 Reverse16(UInt16 value) noexcept
        {
            return static_cast<UInt16>(
                (static_cast<UInt16>(Reverse8(static_cast<UInt8>(value & 0xFFu))) << 8) |
                Reverse8(static_cast<UInt8>(value >> 8)));
        }

        /// <summary>翻转 32 位整数的位顺序。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>位反转结果。</returns>
        [[nodiscard]] static UInt32 Reverse32(UInt32 value) noexcept
        {
            value = ((value & 0xFFFF0000u) >> 16) | ((value & 0x0000FFFFu) << 16);
            value = ((value & 0xFF00FF00u) >> 8) | ((value & 0x00FF00FFu) << 8);
            value = ((value & 0xF0F0F0F0u) >> 4) | ((value & 0x0F0F0F0Fu) << 4);
            value = ((value & 0xCCCCCCCCu) >> 2) | ((value & 0x33333333u) << 2);
            value = ((value & 0xAAAAAAAAu) >> 1) | ((value & 0x55555555u) << 1);
            return value;
        }

        /// <summary>翻转 64 位整数的位顺序。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>位反转结果。</returns>
        [[nodiscard]] static UInt64 Reverse64(UInt64 value) noexcept
        {
            return (static_cast<UInt64>(Reverse32(static_cast<UInt32>(value & 0xFFFFFFFFu))) << 32) |
                   static_cast<UInt64>(Reverse32(static_cast<UInt32>(value >> 32)));
        }

        /// <summary>原地反转字节序列的整个位序（字节倒序且每字节位翻转）。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="length">字节数。</param>
        static void ReverseBitsInPlace(UInt8* data, SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return; }
            SizeType left = 0;
            SizeType right = length - 1;
            while (left < right)
            {
                const UInt8 a = Reverse8(data[left]);
                const UInt8 b = Reverse8(data[right]);
                data[left] = b;
                data[right] = a;
                ++left;
                --right;
            }
            if (left == right) { data[left] = Reverse8(data[left]); }
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_BITREVERSEFAST_H
