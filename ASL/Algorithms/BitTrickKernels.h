// ASL/Algorithms/BitTrickKernels.h
// 64 位位运算基础内核
#ifndef ASL_ALGORITHMS_BITTRICKKERNELS_H
#define ASL_ALGORITHMS_BITTRICKKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>64 位位运算基础内核内核。</summary>
    class BitTrickKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitTrickKernels() = delete;
        /// <summary>统计 64 位整数置位数。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>置位数。</returns>
        [[nodiscard]] static SizeType PopCount64(UInt64 value) noexcept
        {
            SizeType count = 0;
            while (value != 0) { value &= value - 1; ++count; }
            return count;
        }
        /// <summary>统计末尾连续零位数。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>零位数，输入为 0 返回 64。</returns>
        [[nodiscard]] static SizeType TrailingZeros64(UInt64 value) noexcept
        {
            if (value == 0) { return 64; }
            SizeType count = 0;
            while ((value & 1ull) == 0ull) { value >>= 1; ++count; }
            return count;
        }
        /// <summary>统计最高位前连续零位数。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>零位数，输入为 0 返回 64。</returns>
        [[nodiscard]] static SizeType LeadingZeros64(UInt64 value) noexcept
        {
            if (value == 0) { return 64; }
            SizeType count = 0;
            UInt64 mask = 1ull << 63;
            while ((value & mask) == 0ull) { mask >>= 1; ++count; }
            return count;
        }
        /// <summary>判断是否为 2 的幂。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>是 2 的幂返回 true。</returns>
        [[nodiscard]] static bool IsPowerOfTwo64(UInt64 value) noexcept
        {
            return value != 0 && (value & (value - 1)) == 0;
        }
        /// <summary>向上取整到 2 的幂。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>不小于输入的最小 2 的幂，溢出返回 0。</returns>
        [[nodiscard]] static UInt64 NextPowerOfTwo64(UInt64 value) noexcept
        {
            if (value <= 1) { return 1; }
            if (value > (1ull << 63)) { return 0; }
            --value;
            for (SizeType shift = 1; shift < 64; shift <<= 1) { value |= value >> shift; }
            return value + 1;
        }
        /// <summary>反转 32 位整数位序。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>反转结果。</returns>
        [[nodiscard]] static UInt32 ReverseBits32(UInt32 value) noexcept
        {
            UInt32 result = 0;
            for (SizeType i = 0; i < 32; ++i)
            {
                result = (result << 1) | (value & 1u);
                value >>= 1;
            }
            return result;
        }
    };
}
#endif  // ASL_ALGORITHMS_BITTRICKKERNELS_H
