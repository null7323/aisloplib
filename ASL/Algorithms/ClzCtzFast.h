// ASL/Algorithms/ClzCtzFast.h
// 前导零 / 尾随零计数
#ifndef ASL_ALGORITHMS_CLZCTZFAST_H
#define ASL_ALGORITHMS_CLZCTZFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>前导零与尾随零计数。</summary>
    /// <remarks>先按 32 位半字判断，再在命中的半字内逐位二分，最多 6 次比较。</remarks>
    class ClzCtzFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ClzCtzFast() = delete;
        /// <summary>统计高位连续零的个数。</summary>
        /// <param name="value">待统计数据。</param>
        /// <returns>0-64；输入为 0 时返回 64。</returns>
        [[nodiscard]] static Int32 LeadingZeros(UInt64 value) noexcept
        {
            if (value == 0) { return 64; }
            Int32 count = 0;
            if ((value >> 32) == 0) { count += 32; value <<= 32; }
            if ((value >> 48) == 0) { count += 16; value <<= 16; }
            if ((value >> 56) == 0) { count += 8; value <<= 8; }
            if ((value >> 60) == 0) { count += 4; value <<= 4; }
            if ((value >> 62) == 0) { count += 2; value <<= 2; }
            if ((value >> 63) == 0) { count += 1; }
            return count;
        }
        /// <summary>统计低位连续零的个数。</summary>
        /// <param name="value">待统计数据。</param>
        /// <returns>0-64；输入为 0 时返回 64。</returns>
        [[nodiscard]] static Int32 TrailingZeros(UInt64 value) noexcept
        {
            if (value == 0) { return 64; }
            Int32 count = 0;
            if ((value & 0xFFFFFFFFull) == 0) { count += 32; value >>= 32; }
            if ((value & 0xFFFFull) == 0) { count += 16; value >>= 16; }
            if ((value & 0xFFull) == 0) { count += 8; value >>= 8; }
            if ((value & 0xFull) == 0) { count += 4; value >>= 4; }
            if ((value & 0x3ull) == 0) { count += 2; value >>= 2; }
            if ((value & 0x1ull) == 0) { count += 1; }
            return count;
        }
        /// <summary>取不超过输入的最大 2 的幂。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>2 的幂；输入为 0 时返回 0。</returns>
        [[nodiscard]] static UInt64 FloorPowerOfTwo(UInt64 value) noexcept
        {
            if (value == 0) { return 0; }
            return static_cast<UInt64>(1) << (63 - LeadingZeros(value));
        }
        /// <summary>取不小于输入的最小 2 的幂。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>2 的幂；输入为 0 返回 1，超出 2^63 返回 0。</returns>
        [[nodiscard]] static UInt64 CeilPowerOfTwo(UInt64 value) noexcept
        {
            if (value <= 1) { return 1; }
            const Int32 shift = 64 - LeadingZeros(value - 1);
            if (shift >= 64) { return 0; }
            return static_cast<UInt64>(1) << shift;
        }
    };
}
#endif  // ASL_ALGORITHMS_CLZCTZFAST_H
