// ASL/Algorithms/ModInverseFast.h
// 迭代扩展欧几里得求模逆
#ifndef ASL_ALGORITHMS_MODINVERSEFAST_H
#define ASL_ALGORITHMS_MODINVERSEFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>模逆元（迭代扩展欧几里得）。</summary>
    /// <remarks>不递归、不分配，系数用 64 位有符号数承载，模数上限 2^31。</remarks>
    class ModInverseFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ModInverseFast() = delete;
        /// <summary>求 value 在 modulus 下的乘法逆元。</summary>
        /// <param name="value">被求逆的数（自动对模数取模）。</param>
        /// <param name="modulus">模数，必须大于 1。</param>
        /// <param name="inverse">输出逆元。</param>
        /// <returns>逆元存在返回 true；否则返回 false 且不写输出。</returns>
        [[nodiscard]] static bool Inverse(Int64 value, Int64 modulus, Int64& inverse) noexcept
        {
            if (modulus <= 1) { return false; }
            Int64 oldR = modulus;
            Int64 r = value % modulus;
            if (r < 0) { r += modulus; }
            Int64 oldS = 0;
            Int64 s = 1;
            while (r != 0)
            {
                const Int64 quotient = oldR / r;
                const Int64 nextR = oldR - quotient * r;
                const Int64 nextS = oldS - quotient * s;
                oldR = r;
                r = nextR;
                oldS = s;
                s = nextS;
            }
            if (oldR != 1) { return false; }
            if (oldS < 0) { oldS += modulus; }
            inverse = oldS % modulus;
            return true;
        }
        /// <summary>求两个数的最大公约数（迭代版）。</summary>
        /// <param name="left">第一个数。</param>
        /// <param name="right">第二个数。</param>
        /// <returns>非负最大公约数。</returns>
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
        /// <summary>判断两数是否互质。</summary>
        /// <param name="left">第一个数。</param>
        /// <param name="right">第二个数。</param>
        /// <returns>互质返回 true。</returns>
        [[nodiscard]] static bool IsCoprime(UInt64 left, UInt64 right) noexcept
        {
            return Gcd(left, right) == 1;
        }
    };
}
#endif  // ASL_ALGORITHMS_MODINVERSEFAST_H
