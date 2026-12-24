// ASL/Mathematics/BigModOps.h
// 64 位安全模运算工具（加法倍增乘法）
#ifndef ASL_MATHEMATICS_BIGMODOPS_H
#define ASL_MATHEMATICS_BIGMODOPS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Mathematics
{
    /// <summary>64 位安全模运算工具（加法倍增乘法）。</summary>
    class BigModOps final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BigModOps() = delete;
        /// <summary>模加，避免溢出。</summary>
        /// <param name="a">加数。</param>
        /// <param name="b">加数。</param>
        /// <param name="mod">模数。</param>
        /// <returns>结果，mod 为 0 返回 0。</returns>
        [[nodiscard]] static UInt64 AddMod(UInt64 a, UInt64 b, UInt64 mod) noexcept
        {
            if (mod == 0) { return 0; }
            a %= mod; b %= mod;
            return (a >= mod - b) ? (a - (mod - b)) : (a + b);
        }
        /// <summary>二进制倍增模乘，避免中间溢出。</summary>
        /// <param name="a">因数。</param>
        /// <param name="b">因数。</param>
        /// <param name="mod">模数。</param>
        /// <returns>结果，mod 为 0 返回 0。</returns>
        [[nodiscard]] static UInt64 MulMod(UInt64 a, UInt64 b, UInt64 mod) noexcept
        {
            if (mod == 0) { return 0; }
            UInt64 result = 0;
            a %= mod;
            while (b > 0)
            {
                if ((b & 1ull) != 0ull) { result = AddMod(result, a, mod); }
                a = AddMod(a, a, mod);
                b >>= 1;
            }
            return result;
        }
        /// <summary>模幂运算。</summary>
        /// <param name="base">底数。</param>
        /// <param name="exp">指数。</param>
        /// <param name="mod">模数。</param>
        /// <returns>结果，mod 为 1 返回 0，mod 为 0 返回 0。</returns>
        [[nodiscard]] static UInt64 PowMod(UInt64 base, UInt64 exp, UInt64 mod) noexcept
        {
            if (mod == 0) { return 0; }
            UInt64 result = 1 % mod;
            base %= mod;
            while (exp > 0)
            {
                if ((exp & 1ull) != 0ull) { result = MulMod(result, base, mod); }
                base = MulMod(base, base, mod);
                exp >>= 1;
            }
            return result;
        }
    };
}
#endif  // ASL_MATHEMATICS_BIGMODOPS_H
