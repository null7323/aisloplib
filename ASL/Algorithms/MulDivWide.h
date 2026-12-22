// ASL/Algorithms/MulDivWide.h
// 宽中间量乘除
#ifndef ASL_ALGORITHMS_MULDIVWIDE_H
#define ASL_ALGORITHMS_MULDIVWIDE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>64x64->128 位的乘法与 muldiv。</summary>
    /// <remarks>
    /// 用 32 位肢（limb）拼出 128 位积，再按 64 位分块做长除法；
    /// 不依赖 `__int128`，因此在 MSVC 上同样可用。
    /// </remarks>
    class MulDivWide final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MulDivWide() = delete;
        /// <summary>计算完整的 128 位乘积。</summary>
        /// <param name="left">左乘数。</param>
        /// <param name="right">右乘数。</param>
        /// <param name="high">输出高 64 位。</param>
        /// <returns>低 64 位。</returns>
        [[nodiscard]] static UInt64 Multiply(UInt64 left, UInt64 right, UInt64& high) noexcept
        {
            const UInt64 leftLow = left & 0xFFFFFFFFull;
            const UInt64 leftHigh = left >> 32;
            const UInt64 rightLow = right & 0xFFFFFFFFull;
            const UInt64 rightHigh = right >> 32;
            const UInt64 lowLow = leftLow * rightLow;
            const UInt64 lowHigh = leftLow * rightHigh;
            const UInt64 highLow = leftHigh * rightLow;
            const UInt64 highHigh = leftHigh * rightHigh;
            const UInt64 middle = (lowLow >> 32) + (lowHigh & 0xFFFFFFFFull)
                + (highLow & 0xFFFFFFFFull);
            const UInt64 lowPart = (middle << 32) | (lowLow & 0xFFFFFFFFull);
            high = highHigh + (lowHigh >> 32) + (highLow >> 32) + (middle >> 32);
            return lowPart;
        }
        /// <summary>高 64 位乘积。</summary>
        /// <param name="left">左乘数。</param>
        /// <param name="right">右乘数。</param>
        /// <returns>乘积的高 64 位。</returns>
        [[nodiscard]] static UInt64 MultiplyHigh(UInt64 left, UInt64 right) noexcept
        {
            UInt64 high = 0;
            (void)Multiply(left, right, high);
            return high;
        }
        /// <summary>计算 value * numerator / denominator（128 位中间量）。</summary>
        /// <param name="value">被乘数。</param>
        /// <param name="numerator">乘数。</param>
        /// <param name="denominator">除数（为 0 返回 0）。</param>
        /// <returns>商；溢出时饱和到 64 位最大值。</returns>
        [[nodiscard]] static UInt64 MulDiv(UInt64 value, UInt64 numerator, UInt64 denominator) noexcept
        {
            if (denominator == 0) { return 0; }
            UInt64 high = 0;
            const UInt64 low = Multiply(value, numerator, high);
            if (high == 0) { return low / denominator; }
            // 128 位除以 64 位：逐位长除，避免额外依赖。
            UInt64 quotient = 0;
            UInt64 remainder = 0;
            for (int bit = 127; bit >= 0; --bit)
            {
                const UInt64 nextBit = bit >= 64 ? ((high >> (bit - 64)) & 1ull)
                                                 : ((low >> bit) & 1ull);
                const bool overflow = (remainder >> 63) != 0;
                remainder = (remainder << 1) | nextBit;
                if (overflow || remainder >= denominator)
                {
                    remainder -= denominator;
                    if (bit < 64) { quotient |= (1ull << bit); }
                    else { return ~static_cast<UInt64>(0); }
                }
            }
            return quotient;
        }
    };
}
#endif  // ASL_ALGORITHMS_MULDIVWIDE_H
