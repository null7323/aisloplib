// ASL/Cryptography/ModularArithmetic.h
// 模运算工具
#ifndef ASL_CRYPTOGRAPHY_MODULARARITHMETIC_H
#define ASL_CRYPTOGRAPHY_MODULARARITHMETIC_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>模运算工具工具。</summary>
    class ModularArithmetic final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ModularArithmetic() = delete;
        /// <summary>求两个无符号整数的最大公约数。</summary>
        /// <param name="left">第一个数。</param>
        /// <param name="right">第二个数。</param>
        /// <returns>最大公约数。</returns>
        [[nodiscard]] static UInt64 Gcd(UInt64 left, UInt64 right) noexcept
        {
            while (right != 0)
            {
                const UInt64 remainder = left % right;
                left = right;
                right = remainder;
            }
            return left;
        }
        /// <summary>计算 (a + b) mod modulus（防溢出）。</summary>
        /// <param name="left">加数。</param>
        /// <param name="right">加数。</param>
        /// <param name="modulus">模数，需大于 0。</param>
        /// <param name="result">输出结果。</param>
        /// <returns>模数非零返回 true。</returns>
        [[nodiscard]] static bool Add(UInt64 left, UInt64 right, UInt64 modulus,
                                        UInt64& result) noexcept
        {
            if (modulus == 0) { return false; }
            const UInt64 a = left % modulus;
            const UInt64 b = right % modulus;
            result = a >= modulus - b ? a - (modulus - b) : a + b;
            return true;
        }
        /// <summary>计算 (a * b) mod modulus（逐位加倍防溢出）。</summary>
        /// <param name="left">乘数。</param>
        /// <param name="right">乘数。</param>
        /// <param name="modulus">模数，需大于 0。</param>
        /// <param name="result">输出结果。</param>
        /// <returns>模数非零返回 true。</returns>
        [[nodiscard]] static bool Multiply(UInt64 left, UInt64 right, UInt64 modulus,
                                             UInt64& result) noexcept
        {
            if (modulus == 0) { return false; }
            UInt64 a = left % modulus;
            UInt64 b = right % modulus;
            UInt64 accumulator = 0;
            while (b > 0)
            {
                if ((b & 1ull) != 0) { (void)Add(accumulator, a, modulus, accumulator); }
                b >>= 1;
                if (b > 0) { (void)Add(a, a, modulus, a); }
            }
            result = accumulator;
            return true;
        }
        /// <summary>计算模幂 base^exponent mod modulus。</summary>
        /// <param name="base">底数。</param>
        /// <param name="exponent">指数。</param>
        /// <param name="modulus">模数，需大于 0。</param>
        /// <param name="result">输出结果。</param>
        /// <returns>模数非零返回 true。</returns>
        [[nodiscard]] static bool Power(UInt64 base, UInt64 exponent, UInt64 modulus,
                                          UInt64& result) noexcept
        {
            if (modulus == 0) { return false; }
            UInt64 acc = 1ull % modulus;
            UInt64 factor = base % modulus;
            while (exponent > 0)
            {
                if ((exponent & 1ull) != 0) { (void)Multiply(acc, factor, modulus, acc); }
                exponent >>= 1;
                if (exponent > 0) { (void)Multiply(factor, factor, modulus, factor); }
            }
            result = acc;
            return true;
        }
        /// <summary>求模逆元（扩展欧几里得，模数需小于 2^63）。</summary>
        /// <param name="value">待求逆的值。</param>
        /// <param name="modulus">模数。</param>
        /// <param name="inverse">输出逆元。</param>
        /// <returns>存在逆元返回 true。</returns>
        [[nodiscard]] static bool Inverse(UInt64 value, UInt64 modulus, UInt64& inverse) noexcept
        {
            if (modulus == 0 || modulus > 0x7FFFFFFFFFFFFFFFull) { return false; }
            Int64 t = 0, newT = 1;
            Int64 r = static_cast<Int64>(modulus);
            Int64 newR = static_cast<Int64>(value % modulus);
            while (newR != 0)
            {
                const Int64 quotient = r / newR;
                const Int64 nextT = t - quotient * newT;
                t = newT;
                newT = nextT;
                const Int64 nextR = r - quotient * newR;
                r = newR;
                newR = nextR;
            }
            if (r != 1) { return false; }
            if (t < 0) { t += static_cast<Int64>(modulus); }
            inverse = static_cast<UInt64>(t);
            return true;
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_MODULARARITHMETIC_H
