// ASL/Algorithms/BitRotateBlocks.h
// 成批循环移位
#ifndef ASL_ALGORITHMS_BITROTATEBLOCKS_H
#define ASL_ALGORITHMS_BITROTATEBLOCKS_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>32 / 64 位整数的循环移位与成批循环移位。</summary>
    /// <remarks>
    /// 位移量先按位宽取模，因此任意大的正负位移量都合法；
    /// 取模结果为 0 时直接返回原值，避免"移位满位宽"这种未定义行为。
    /// </remarks>
    class BitRotateBlocks final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitRotateBlocks() = delete;
        /// <summary>32 位循环左移。</summary>
        /// <param name="value">待移位的值。</param>
        /// <param name="bits">左移位数，按 32 取模。</param>
        /// <returns>循环左移后的值。</returns>
        [[nodiscard]] static UInt32 Rotl32(UInt32 value, int bits) noexcept
        {
            const int shift = bits & 31;
            if (shift == 0) { return value; }
            return (value << shift) | (value >> (32 - shift));
        }
        /// <summary>32 位循环右移。</summary>
        /// <param name="value">待移位的值。</param>
        /// <param name="bits">右移位数，按 32 取模。</param>
        /// <returns>循环右移后的值。</returns>
        [[nodiscard]] static UInt32 Rotr32(UInt32 value, int bits) noexcept
        {
            const int shift = bits & 31;
            if (shift == 0) { return value; }
            return (value >> shift) | (value << (32 - shift));
        }
        /// <summary>64 位循环左移。</summary>
        /// <param name="value">待移位的值。</param>
        /// <param name="bits">左移位数，按 64 取模。</param>
        /// <returns>循环左移后的值。</returns>
        [[nodiscard]] static UInt64 Rotl64(UInt64 value, int bits) noexcept
        {
            const int shift = bits & 63;
            if (shift == 0) { return value; }
            return (value << shift) | (value >> (64 - shift));
        }
        /// <summary>对整个数组逐元素循环移位。</summary>
        /// <param name="values">数组，原地改写。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="bits">位移位数；正数左移，负数右移。</param>
        /// <returns>被改写的元素个数。</returns>
        static SizeType RotateArray(UInt32* values, SizeType count, int bits) noexcept
        {
            if (values == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                values[index] = bits >= 0 ? Rotl32(values[index], bits) : Rotr32(values[index], -bits);
            }
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_BITROTATEBLOCKS_H
