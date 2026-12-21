// ============================================================================
//  ASL/Algorithms/ModularExponent.h
//  模幂与无溢出模乘（64 位，二进制加法-倍增）
// ============================================================================
#ifndef ASL_ALGORITHMS_MODULAREXPONENT_H
#define ASL_ALGORITHMS_MODULAREXPONENT_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>模乘与模幂工具。</summary>
    class ModularExponent final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ModularExponent() = delete;

        /// <summary>模乘 (a * b) mod modulus，避免中间溢出。</summary>
        /// <param name="a">乘数。</param>
        /// <param name="b">乘数。</param>
        /// <param name="modulus">模数；0 返回 0。</param>
        /// <returns>模乘结果。</returns>
        [[nodiscard]] static UInt64 MulMod(UInt64 a, UInt64 b, UInt64 modulus) noexcept
        {
            if (modulus == 0) { return 0; }
            a %= modulus;
            b %= modulus;
            UInt64 result = 0;
            while (b != 0)
            {
                if ((b & 1ull) != 0)
                {
                    result = result >= modulus - a ? result - (modulus - a) : result + a;
                }
                a = a >= modulus - a ? a - (modulus - a) : a + a;
                b >>= 1;
            }
            return result;
        }

        /// <summary>模幂 base^exponent mod modulus。</summary>
        /// <param name="base">底数。</param>
        /// <param name="exponent">指数。</param>
        /// <param name="modulus">模数；0 或 1 返回 0。</param>
        /// <returns>模幂结果。</returns>
        [[nodiscard]] static UInt64 PowMod(UInt64 base, UInt64 exponent,
                                            UInt64 modulus) noexcept
        {
            if (modulus <= 1) { return 0; }
            UInt64 result = 1 % modulus;
            base %= modulus;
            while (exponent != 0)
            {
                if ((exponent & 1ull) != 0)
                {
                    result = MulMod(result, base, modulus);
                }
                base = MulMod(base, base, modulus);
                exponent >>= 1;
            }
            return result;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_MODULAREXPONENT_H
