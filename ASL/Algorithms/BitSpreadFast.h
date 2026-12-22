// ASL/Algorithms/BitSpreadFast.h
// 位扩散，低比特按掩码摊开
#ifndef ASL_ALGORITHMS_BITSPREADFAST_H
#define ASL_ALGORITHMS_BITSPREADFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把低位比特按掩码摊开（对应 PDEP 语义）。</summary>
    /// <remarks>
    /// 结果的第 i 个置位位置取自输入的某个低位比特，顺序是从低到高；
    /// 掩码中置位的个数多于输入有效位时，多出来的位置补 0，不会读到垃圾位。
    /// </remarks>
    class BitSpreadFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitSpreadFast() = delete;
        /// <summary>把 32 位值的低位比特按掩码摊开。</summary>
        /// <param name="value">输入比特源。</param>
        /// <param name="mask">目标位置掩码。</param>
        /// <returns>摊开后的 32 位值。</returns>
        [[nodiscard]] static UInt32 Spread32(UInt32 value, UInt32 mask) noexcept
        {
            return static_cast<UInt32>(Spread(static_cast<UInt64>(value),
                                              static_cast<UInt64>(mask)));
        }
        /// <summary>把 64 位值的低位比特按掩码摊开。</summary>
        /// <param name="value">输入比特源。</param>
        /// <param name="mask">目标位置掩码。</param>
        /// <returns>摊开后的 64 位值。</returns>
        [[nodiscard]] static UInt64 Spread64(UInt64 value, UInt64 mask) noexcept
        {
            return Spread(value, mask);
        }
        /// <summary>把字节的 8 个比特摊到掩码的低 8 个置位位置。</summary>
        /// <param name="value">输入字节。</param>
        /// <param name="mask">目标位置掩码。</param>
        /// <returns>摊开后的 32 位值。</returns>
        [[nodiscard]] static UInt32 DepositByte(Byte value, UInt32 mask) noexcept
        {
            return static_cast<UInt32>(Spread(static_cast<UInt64>(value),
                                              static_cast<UInt64>(mask)));
        }
    private:
        static UInt64 Spread(UInt64 value, UInt64 mask) noexcept
        {
            UInt64 result = 0;
            UInt64 source = 1;
            while (mask != 0)
            {
                const UInt64 lowest = mask & (0 - mask);
                if ((value & source) != 0) { result |= lowest; }
                mask ^= lowest;
                source <<= 1;
            }
            return result;
        }
    };
}
#endif  // ASL_ALGORITHMS_BITSPREADFAST_H
