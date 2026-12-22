// ASL/Algorithms/TrailingOnesScan.h
// 尾部连续 1 位与低位掩码
#ifndef ASL_ALGORITHMS_TRAILINGONESSCAN_H
#define ASL_ALGORITHMS_TRAILINGONESSCAN_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>尾部连续 1 位的计数与掩码构造。</summary>
    /// <remarks>
    /// 尾部连续 1 的个数等于 ~value 的尾随零个数，
    /// 因此用一次按位取反再定位最低零位即可，无需逐位比较。
    /// </remarks>
    class TrailingOnesScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TrailingOnesScan() = delete;
        /// <summary>统计低位连续 1 的个数。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>0-64（全 1 返回 64）。</returns>
        [[nodiscard]] static Int32 Count(UInt64 value) noexcept
        {
            UInt64 inverted = ~value;
            if (inverted == 0) { return 64; }
            Int32 zeros = 0;
            while ((inverted & 1ull) == 0)
            {
                inverted >>= 1;
                ++zeros;
            }
            return zeros;
        }
        /// <summary>构造低 count 位全 1 的掩码。</summary>
        /// <param name="count">位数 0-64。</param>
        /// <returns>掩码；count 为 0 返回 0，为 64 返回全 1。</returns>
        [[nodiscard]] static UInt64 LowMask(Int32 count) noexcept
        {
            if (count <= 0) { return 0; }
            if (count >= 64) { return ~static_cast<UInt64>(0); }
            return (static_cast<UInt64>(1) << count) - 1ull;
        }
        /// <summary>清除低位连续 1。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>清除后的值。</returns>
        [[nodiscard]] static UInt64 ClearTrailingOnes(UInt64 value) noexcept
        {
            return value & (value + 1ull);
        }
        /// <summary>把指定位置起的连续 count 位设为 1。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="start">起始位下标。</param>
        /// <param name="count">位数。</param>
        /// <returns>处理后的值。</returns>
        [[nodiscard]] static UInt64 SetBits(UInt64 value, Int32 start, Int32 count) noexcept
        {
            if (start < 0 || start >= 64 || count <= 0) { return value; }
            Int32 width = count;
            if (width > 64 - start) { width = 64 - start; }
            return value | (LowMask(width) << start);
        }
    };
}
#endif  // ASL_ALGORITHMS_TRAILINGONESSCAN_H
