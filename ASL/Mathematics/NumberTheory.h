#pragma once

// ============================================================================
//  ASL/Mathematics/NumberTheory.h
//  整数数论工具（模运算 / 素性 / 分解 / 组合计数）
//
//  内容
//  --------------------------------------------------------------------------
//    Gcd / ExtendedGcd / Lcm / IsCoprime
//    ModMultiply / ModPow              —— 加法式模乘，不依赖 128 位整数
//    IsPrime / NextPrime / Sieve / PrimeFactors / EulerPhi
//    TryModInverse / ChineseRemainder —— 模逆与（互质模数）中国剩余定理
//    Factorial / Binomial / Catalan / Fibonacci / HarmonicNumber
//
//  约定
//  --------------------------------------------------------------------------
//    * 全程 UInt64 / Int64，不依赖 __int128，MSVC 与 GCC/Clang 行为一致；
//    * 可能溢出的组合计数函数抛 OverflowException，不返回静默截断的值；
//    * IsPrime 用一组固定 Miller-Rabin 基（12 个），在 2^64 范围内是
//      **确定性**判定，不是概率性判定；
//    * 所有函数无状态、无随机数、header-only。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"

#include <limits>
#include <vector>

//  类型约定：本模块的整数参数是 UInt64（模幂、筛、CRT 都在 64 位内封闭）。
//  任意精度整数请直接用 BigInt 自带的 ModPower / GreatestCommonDivisor /
//  IsProbablePrime / TrySquareRoot——它们已经覆盖同一批算法，无需转换。

namespace ASL::Mathematics
{
    /// <summary>中国剩余定理结果。</summary>
    struct CrtResult
    {
        /// <summary>最小非负解。</summary>
        UInt64 Value = 0;
        /// <summary>解的周期（模数之积）。</summary>
        UInt64 Modulus = 0;
        /// <summary>是否存在解（互质且乘积不溢出）。</summary>
        bool HasSolution = false;
    };

    /// <summary>整数数论静态门面。</summary>
    class NumberTheory final
    {
    private:
        /// <summary>模加法 (x + y) mod m，x/y 均小于 m。</summary>
        /// <param name="x">加数 A。</param>
        /// <param name="y">加数 B。</param>
        /// <param name="modulus">模数。</param>
        /// <returns>模和。</returns>
        [[nodiscard]] static UInt64 AddMod(UInt64 x, UInt64 y, UInt64 modulus) noexcept
        {
            return x >= modulus - y ? x - (modulus - y) : x + y;
        }

        /// <summary>检查乘法溢出后的安全乘法。</summary>
        /// <param name="left">因数 A。</param>
        /// <param name="right">因数 B。</param>
        /// <returns>乘积。</returns>
        [[nodiscard]] static UInt64 CheckedMultiply(UInt64 left, UInt64 right)
        {
            const UInt64 maximum = std::numeric_limits<UInt64>::max();
            if (left != 0 && right > maximum / left)
            {
                Runtime::ThrowHelpers::ThrowOverflow();
            }
            return left * right;
        }

    public:
        /// <summary>最大公约数（欧几里得算法）。</summary>
        /// <param name="left">整数 A。</param>
        /// <param name="right">整数 B。</param>
        /// <returns>gcd。</returns>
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

        /// <summary>扩展欧几里得：求 x/y 使 a·x + b·y = gcd(a,b)。</summary>
        /// <param name="a">整数 A（非负）。</param>
        /// <param name="b">整数 B（非负）。</param>
        /// <param name="x">系数 x 输出。</param>
        /// <param name="y">系数 y 输出。</param>
        /// <returns>gcd(a,b)。</returns>
        [[nodiscard]] static Int64 ExtendedGcd(Int64 a, Int64 b, Int64& x, Int64& y) noexcept
        {
            if (b == 0)
            {
                x = a >= 0 ? 1 : -1;
                y = 0;
                return a >= 0 ? a : -a;
            }
            Int64 nextX = 0;
            Int64 nextY = 0;
            const Int64 result = ExtendedGcd(b, a % b, nextX, nextY);
            x = nextY;
            y = nextX - (a / b) * nextY;
            return result;
        }

        /// <summary>最小公倍数（溢出时抛 OverflowException）。</summary>
        /// <param name="left">整数 A。</param>
        /// <param name="right">整数 B。</param>
        /// <returns>lcm。</returns>
        [[nodiscard]] static UInt64 Lcm(UInt64 left, UInt64 right)
        {
            if (left == 0 || right == 0) { return 0; }
            return CheckedMultiply(left / Gcd(left, right), right);
        }

        /// <summary>两数是否互质。</summary>
        /// <param name="left">整数 A。</param>
        /// <param name="right">整数 B。</param>
        /// <returns>互质时 true。</returns>
        [[nodiscard]] static bool IsCoprime(UInt64 left, UInt64 right) noexcept
        {
            return Gcd(left, right) == 1;
        }

        /// <summary>模乘 (a·b) mod m，用加法倍增避免溢出。</summary>
        /// <param name="a">因数 A。</param>
        /// <param name="b">因数 B。</param>
        /// <param name="modulus">模数，必须大于 0。</param>
        /// <returns>模积。</returns>
        [[nodiscard]] static UInt64 ModMultiply(UInt64 a, UInt64 b,
                                                UInt64 modulus) noexcept
        {
            if (modulus == 0) { return 0; }
            UInt64 result = 0;
            UInt64 addend = a % modulus;
            UInt64 remaining = b;
            while (remaining > 0)
            {
                if ((remaining & 1ull) != 0)
                {
                    result = AddMod(result, addend, modulus);
                }
                addend = AddMod(addend, addend, modulus);
                remaining >>= 1;
            }
            return result;
        }

        /// <summary>快速模幂 a^e mod m。</summary>
        /// <param name="base">底数。</param>
        /// <param name="exponent">指数。</param>
        /// <param name="modulus">模数，必须大于 0。</param>
        /// <returns>模幂结果；模数为 1 时返回 0。</returns>
        [[nodiscard]] static UInt64 ModPow(UInt64 base, UInt64 exponent,
                                           UInt64 modulus) noexcept
        {
            if (modulus == 0) { return 0; }
            if (modulus == 1) { return 0; }
            UInt64 result = 1;
            UInt64 factor = base % modulus;
            UInt64 remaining = exponent;
            while (remaining > 0)
            {
                if ((remaining & 1ull) != 0)
                {
                    result = ModMultiply(result, factor, modulus);
                }
                factor = ModMultiply(factor, factor, modulus);
                remaining >>= 1;
            }
            return result;
        }

        /// <summary>确定性 Miller-Rabin 素性判定（64 位全域）。</summary>
        /// <param name="candidate">待判整数。</param>
        /// <returns>为素数时 true。</returns>
        [[nodiscard]] static bool IsPrime(UInt64 candidate) noexcept
        {
            if (candidate < 2) { return false; }
            static constexpr UInt32 smallPrimes[12] = {
                2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37
            };
            for (UInt32 prime : smallPrimes)
            {
                if (candidate == prime) { return true; }
                if (candidate % prime == 0) { return false; }
            }
            UInt64 oddPart = candidate - 1;
            SizeType power = 0;
            while ((oddPart & 1ull) == 0)
            {
                oddPart >>= 1;
                ++power;
            }
            for (UInt32 witness : smallPrimes)
            {
                if (witness >= candidate) { continue; }
                UInt64 value = ModPow(witness, oddPart, candidate);
                if (value == 1 || value == candidate - 1) { continue; }
                bool probable = false;
                for (SizeType r = 1; r < power; ++r)
                {
                    value = ModMultiply(value, value, candidate);
                    if (value == candidate - 1) { probable = true; break; }
                }
                if (!probable) { return false; }
            }
            return true;
        }

        /// <summary>不小于给定值的最小素数。</summary>
        /// <param name="lowerBound">下界。</param>
        /// <returns>下一个素数；超出 64 位范围时抛 OverflowException。</returns>
        [[nodiscard]] static UInt64 NextPrime(UInt64 lowerBound)
        {
            UInt64 candidate = lowerBound < 2 ? 2 : lowerBound;
            if ((candidate & 1ull) == 0)
            {
                candidate = candidate == 2 ? 2 : candidate + 1;
            }
            while (!IsPrime(candidate))
            {
                if (candidate > std::numeric_limits<UInt64>::max() - 2)
                {
                    Runtime::ThrowHelpers::ThrowOverflow();
                }
                candidate += 2;
            }
            return candidate;
        }

        /// <summary>埃拉托斯特尼筛，返回不超过 limit 的全部素数。</summary>
        /// <param name="limit">上界（含）。</param>
        /// <returns>升序素数列表。</returns>
        [[nodiscard]] static Collections::List<UInt32> Sieve(UInt32 limit)
        {
            Collections::List<UInt32> primes;
            if (limit < 2) { return primes; }
            std::vector<UInt8> composite(static_cast<SizeType>(limit) + 1, 0);
            for (UInt64 p = 2; p <= limit; ++p)
            {
                if (composite[static_cast<SizeType>(p)] != 0) { continue; }
                primes.Add(static_cast<UInt32>(p));
                if (p * p > limit) { continue; }
                for (UInt64 multiple = p * p; multiple <= limit; multiple += p)
                {
                    composite[static_cast<SizeType>(multiple)] = 1;
                }
            }
            return primes;
        }

        /// <summary>质因数分解（试除法，结果含重数、升序）。</summary>
        /// <param name="value">待分解整数。</param>
        /// <returns>质因数列表。</returns>
        [[nodiscard]] static Collections::List<UInt64> PrimeFactors(UInt64 value)
        {
            Collections::List<UInt64> factors;
            if (value < 2) { return factors; }
            while (value % 2 == 0)
            {
                factors.Add(2);
                value /= 2;
            }
            for (UInt64 divisor = 3; divisor <= value / divisor; divisor += 2)
            {
                while (value % divisor == 0)
                {
                    factors.Add(divisor);
                    value /= divisor;
                }
            }
            if (value > 1) { factors.Add(value); }
            return factors;
        }

        /// <summary>欧拉函数 φ(n)：[1,n] 中与 n 互质的整数个数。</summary>
        /// <param name="value">正整数。</param>
        /// <returns>φ(n)。</returns>
        [[nodiscard]] static UInt64 EulerPhi(UInt64 value) noexcept
        {
            if (value == 0) { return 0; }
            UInt64 result = value;
            UInt64 remaining = value;
            if (remaining % 2 == 0)
            {
                result -= result / 2;
                while (remaining % 2 == 0) { remaining /= 2; }
            }
            for (UInt64 divisor = 3; divisor <= remaining / divisor; divisor += 2)
            {
                if (remaining % divisor == 0)
                {
                    result -= result / divisor;
                    while (remaining % divisor == 0) { remaining /= divisor; }
                }
            }
            if (remaining > 1) { result -= result / remaining; }
            return result;
        }

        /// <summary>求 a 在模 m 下的乘法逆元。</summary>
        /// <param name="a">整数 a，需落在 Int64 范围。</param>
        /// <param name="modulus">模数，至少 2。</param>
        /// <param name="inverse">逆元输出。</param>
        /// <returns>逆元存在时 true。</returns>
        [[nodiscard]] static bool TryModInverse(UInt64 a, UInt64 modulus,
                                                UInt64& inverse) noexcept
        {
            inverse = 0;
            if (modulus < 2) { return false; }
            Int64 x = 0;
            Int64 y = 0;
            const Int64 divisor = ExtendedGcd(static_cast<Int64>(a % modulus),
                                              static_cast<Int64>(modulus), x, y);
            if (divisor != 1) { return false; }
            const Int64 m = static_cast<Int64>(modulus);
            Int64 result = x % m;
            if (result < 0) { result += m; }
            inverse = static_cast<UInt64>(result);
            return true;
        }

        /// <summary>中国剩余定理（两个互质模数）。</summary>
        /// <param name="remainder1">模 m1 的余数。</param>
        /// <param name="modulus1">模数 m1，至少 2。</param>
        /// <param name="remainder2">模 m2 的余数。</param>
        /// <param name="modulus2">模数 m2，至少 2。</param>
        /// <returns>解与周期；非互质或乘积溢出时 HasSolution=false。</returns>
        [[nodiscard]] static CrtResult ChineseRemainder(
            UInt64 remainder1, UInt64 modulus1,
            UInt64 remainder2, UInt64 modulus2) noexcept
        {
            CrtResult result;
            if (modulus1 < 2 || modulus2 < 2 || Gcd(modulus1, modulus2) != 1)
            {
                return result;
            }
            const UInt64 maximum = std::numeric_limits<UInt64>::max();
            if (modulus1 > maximum / modulus2) { return result; }
            const UInt64 period = modulus1 * modulus2;
            UInt64 inverse = 0;
            if (!TryModInverse(modulus1 % modulus2, modulus2, inverse))
            {
                return result;
            }
            UInt64 difference = 0;
            if (remainder2 >= remainder1)
            {
                difference = (remainder2 - remainder1) % modulus2;
            }
            else
            {
                const UInt64 gap = (remainder1 - remainder2) % modulus2;
                difference = gap == 0 ? 0 : modulus2 - gap;
            }
            const UInt64 offset = ModMultiply(difference, inverse, modulus2);
            result.Value = AddMod(remainder1 % period,
                                  ModMultiply(modulus1 % period, offset, period),
                                  period);
            result.Modulus = period;
            result.HasSolution = true;
            return result;
        }

        /// <summary>阶乘 n!（溢出抛异常）。</summary>
        /// <param name="n">非负整数。</param>
        /// <returns>n!。</returns>
        [[nodiscard]] static UInt64 Factorial(UInt32 n)
        {
            UInt64 result = 1;
            for (UInt32 i = 2; i <= n; ++i)
            {
                result = CheckedMultiply(result, static_cast<UInt64>(i));
            }
            return result;
        }

        /// <summary>二项式系数 C(n,k)（溢出抛异常）。</summary>
        /// <param name="n">总数。</param>
        /// <param name="k">选取数。</param>
        /// <returns>C(n,k)；k&gt;n 时为 0。</returns>
        [[nodiscard]] static UInt64 Binomial(UInt32 n, UInt32 k)
        {
            if (k > n) { return 0; }
            const UInt32 take = k < n - k ? k : n - k;
            UInt64 result = 1;
            for (UInt32 i = 1; i <= take; ++i)
            {
                UInt64 numerator = static_cast<UInt64>(n - take + i);
                UInt64 denominator = static_cast<UInt64>(i);
                const UInt64 first = Gcd(numerator, denominator);
                numerator /= first;
                denominator /= first;
                const UInt64 second = Gcd(result, denominator);
                result /= second;
                denominator /= second;
                if (denominator != 1)
                {
                    Runtime::ThrowHelpers::ThrowOverflow();
                }
                result = CheckedMultiply(result, numerator);
            }
            return result;
        }

        /// <summary>卡特兰数 C_n = C(2n,n)/(n+1)。</summary>
        /// <param name="n">序号。</param>
        /// <returns>C_n。</returns>
        [[nodiscard]] static UInt64 Catalan(UInt32 n)
        {
            const UInt64 doubled = static_cast<UInt64>(n) * 2ull;
            if (doubled > std::numeric_limits<UInt32>::max())
            {
                Runtime::ThrowHelpers::ThrowOverflow();
            }
            return Binomial(static_cast<UInt32>(doubled), n) / (static_cast<UInt64>(n) + 1ull);
        }

        /// <summary>斐波那契数 F(n)（F(0)=0, F(1)=1，溢出抛异常）。</summary>
        /// <param name="n">序号。</param>
        /// <returns>F(n)。</returns>
        [[nodiscard]] static UInt64 Fibonacci(UInt32 n)
        {
            const UInt64 maximum = std::numeric_limits<UInt64>::max();
            UInt64 previous = 0;
            UInt64 current = 1;
            if (n == 0) { return 0; }
            for (UInt32 i = 1; i < n; ++i)
            {
                if (current > maximum - previous)
                {
                    Runtime::ThrowHelpers::ThrowOverflow();
                }
                const UInt64 next = previous + current;
                previous = current;
                current = next;
            }
            return current;
        }

        /// <summary>调和数 H(n) = 1 + 1/2 + … + 1/n。</summary>
        /// <param name="n">项数，0 时返回 0。</param>
        /// <returns>调和数。</returns>
        [[nodiscard]] static Float64 HarmonicNumber(UInt32 n) noexcept
        {
            Float64 sum = 0.0;
            for (UInt32 i = 1; i <= n; ++i)
            {
                sum += 1.0 / static_cast<Float64>(i);
            }
            return sum;
        }
    };
    // ---- 第 373 批追加：数论函数（φ/μ 筛、约数统计） ----

    // ========================================================================
    //  //  ASL/Mathematics/NumberTheoryFunctions.h
    //  //  数论函数：欧拉 φ 筛、莫比乌斯 μ 筛、约数个数与约数和
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  容斥、莫比乌斯反演、因子统计都反复用到 φ/μ/σ/d。逐个试除是 O(√n)，
    //  //  批量预处理用线性筛/欧拉筛可以 O(n)。本模块把两种用法都给出：批量筛与
    //  //  单值试除，语义与经典定义一致（φ(1)=1，μ(1)=1）。
    //  //
    //  //  规则
    //  //  * phi[n] = 1..n 中与 n 互质的数的个数；phi[1]=1；
    //  //  * mu[n] = 0（有平方因子）、(−1)^k（k 个不同素因子）；
    //  //  * DivisorCount / DivisorSum 为单值试除版本（不含 0）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  筛的上限 0 时不写；单值输入 0 返回 0；输出缓冲由调用方提供。
    // ========================================================================


    /// <summary>数论函数内核。</summary>
    class NumberTheoryFunctions final
    {
    public:
        /// <summary>禁用构造：本类型只提供静态筛法，不需要实例。</summary>
        NumberTheoryFunctions() = delete;

        /// <summary>欧拉 φ 筛（1..limit）。</summary>
        static void PhiSieve(SizeType limit, UInt32* output) noexcept
        {
            if (output == nullptr || limit == 0) { return; }
            for (SizeType i = 0; i <= limit; ++i) { output[i] = static_cast<UInt32>(i); }
            for (SizeType prime = 2; prime <= limit; ++prime)
            {
                if (output[prime] != prime) { continue; }
                for (SizeType multiple = prime; multiple <= limit; multiple += prime)
                {
                    output[multiple] -= output[multiple] / static_cast<UInt32>(prime);
                }
            }
        }

        /// <summary>莫比乌斯 μ 线性筛（1..limit）。</summary>
        static void MobiusSieve(SizeType limit, Int32* output) noexcept
        {
            if (output == nullptr || limit == 0) { return; }
            for (SizeType i = 0; i <= limit; ++i) { output[i] = 1; }
            UInt32 primes[4096]{};
            SizeType primeCount = 0;
            bool composite[4096]{};
            for (SizeType value = 2; value <= limit; ++value)
            {
                if (!composite[value])
                {
                    primes[primeCount++] = static_cast<UInt32>(value);
                    output[value] = -1;
                }
                for (SizeType i = 0; i < primeCount; ++i)
                {
                    const UInt64 product = static_cast<UInt64>(value) * primes[i];
                    if (product > limit) { break; }
                    composite[static_cast<SizeType>(product)] = true;
                    if (value % primes[i] == 0)
                    {
                        output[static_cast<SizeType>(product)] = 0;
                        break;
                    }
                    output[static_cast<SizeType>(product)] = -output[value];
                }
            }
        }

        /// <summary>正整数的约数个数。</summary>
        [[nodiscard]] static UInt32 DivisorCount(UInt32 value) noexcept
        {
            if (value == 0) { return 0; }
            UInt32 count = 0;
            UInt32 divisor = 1;
            for (; static_cast<UInt64>(divisor) * divisor <= value; ++divisor)
            {
                if (value % divisor == 0)
                {
                    count += (static_cast<UInt64>(divisor) * divisor == value) ? 1 : 2;
                }
            }
            return count;
        }

        /// <summary>正整数的约数和。</summary>
        [[nodiscard]] static UInt64 DivisorSum(UInt32 value) noexcept
        {
            if (value == 0) { return 0; }
            UInt64 total = 0;
            UInt32 divisor = 1;
            for (; static_cast<UInt64>(divisor) * divisor <= value; ++divisor)
            {
                if (value % divisor == 0)
                {
                    const UInt32 paired = value / divisor;
                    total += divisor;
                    if (paired != divisor) { total += paired; }
                }
            }
            return total;
        }
    };
}
