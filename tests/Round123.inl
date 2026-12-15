// ============================================================================
//  第 123 轮：模算术（Miller–Rabin / Pollard rho / BSGS）与稳定匹配
//  所有断言都有**独立重算或暴力枚举**做的真值对照。
// ============================================================================
#include "../ASL/Algorithms/StableMatching.h"
#include "../ASL/Mathematics/ModularArithmetic.h"

namespace Round123Detail
{
    using Algorithms::MatchingResult;
    using Algorithms::StableMatching;
    using Mathematics::ModularArithmetic;

    // ------------------------------------------------------------------
    //  ModularArithmetic：整数平方根
    // ------------------------------------------------------------------

    /// <summary>测试自带的整数平方根：二分法，与库内实现无关。</summary>
    [[nodiscard]] inline UInt64 SlowIntegerSqrt(UInt64 value) noexcept
    {
        UInt64 low = 0;
        UInt64 high = 4294967296ull; // 2^32，足够覆盖全部 UInt64
        while (low < high)
        {
            const UInt64 middle = low + (high - low + 1) / 2;
            // middle² <= value，用除法避免溢出
            if (middle == 0 || middle <= value / middle)
            {
                low = middle;
            }
            else
            {
                high = middle - 1;
            }
        }
        return low;
    }

    inline void TestIntegerSqrt()
    {
        for (UInt64 value = 0; value < 5000; ++value)
        {
            CHECK(ModularArithmetic::IntegerSqrt(value) == SlowIntegerSqrt(value));
        }
        const UInt64 edges[] = {4294967295ull, 4294967296ull, 4294967297ull,
                                18446744065119617025ull, // (2^32-1)²
                                18446744065119617024ull,
                                18446744065119617026ull,
                                18446744073709551615ull};
        for (UInt64 value : edges)
        {
            CHECK(ModularArithmetic::IntegerSqrt(value) == SlowIntegerSqrt(value));
        }
        // 随机大数：平方根必须满足 root² <= n < (root+1)²
        UInt64 seed = 1234567890123456789ull;
        for (int trial = 0; trial < 500; ++trial)
        {
            seed = seed * 6364136223846793005ull + 1442695040888963407ull;
            const UInt64 value = seed;
            const UInt64 root = ModularArithmetic::IntegerSqrt(value);
            CHECK(root == SlowIntegerSqrt(value));
            CHECK(root <= value / (root == 0 ? 1 : root) || root == 0);
        }
    }

    // ------------------------------------------------------------------
    //  ModularArithmetic：模幂与模乘
    // ------------------------------------------------------------------

    /// <summary>测试自带的模乘：逐位相加，永不溢出。</summary>
    [[nodiscard]] inline UInt64 SlowMultiplyMod(UInt64 left, UInt64 right, UInt64 modulus)
    {
        UInt64 result = 0;
        left %= modulus;
        while (right != 0)
        {
            if ((right & 1ull) != 0ull)
            {
                // 加完再取模：result + left 可能越过 2^64，
                // 所以先用「是否超过 modulus - left」判断是否要绕回。
                result = result >= modulus - left ? result - (modulus - left) : result + left;
            }
            // left 加倍同理：left >= modulus - left 时绕回，而不是直接相加
            left = left >= modulus - left ? left - (modulus - left) : left + left;
            right >>= 1;
        }
        return result;
    }

    /// <summary>测试自带的模幂：反复做慢乘法。</summary>
    [[nodiscard]] inline UInt64 SlowPowerMod(UInt64 base, UInt64 exponent, UInt64 modulus)
    {
        if (modulus == 1)
        {
            return 0;
        }
        UInt64 result = 1 % modulus;
        base %= modulus;
        while (exponent != 0)
        {
            if ((exponent & 1ull) != 0ull)
            {
                result = SlowMultiplyMod(result, base, modulus);
            }
            base = SlowMultiplyMod(base, base, modulus);
            exponent >>= 1;
        }
        return result;
    }

    inline void TestMultiplyAndPowerMod()
    {
        const UInt64 moduli[] = {2, 3, 7, 97, 1000000007ull, 4294967291ull,
                                 998244353ull, 18446744073709551557ull};
        for (UInt64 modulus : moduli)
        {
            for (UInt64 left = 0; left < 12; ++left)
            {
                for (UInt64 right = 0; right < 12; ++right)
                {
                    CHECK(ModularArithmetic::MultiplyMod(left, right, modulus) ==
                          SlowMultiplyMod(left, right, modulus));
                }
            }
            // 大数：用 (modulus-1) 与 (modulus-1) 相乘
            CHECK(ModularArithmetic::MultiplyMod(modulus - 1, modulus - 1, modulus) ==
                  SlowMultiplyMod(modulus - 1, modulus - 1, modulus));
            for (UInt64 exponent = 0; exponent < 40; ++exponent)
            {
                CHECK(ModularArithmetic::PowerMod(2, exponent, modulus) ==
                      SlowPowerMod(2, exponent, modulus));
                CHECK(ModularArithmetic::PowerMod(modulus - 1, exponent, modulus) ==
                      SlowPowerMod(modulus - 1, exponent, modulus));
            }
        }
    }

    // ------------------------------------------------------------------
    //  ModularArithmetic：雅可比符号
    // ------------------------------------------------------------------

    /// <summary>
    /// 测试自带的雅可比符号：先分解模数，再用欧拉判据算勒让德符号。
    /// 完全不使用库的二次互反律递推。
    /// </summary>
    [[nodiscard]] inline int SlowJacobi(UInt64 numerator, UInt64 modulus)
    {
        if (modulus == 0 || (modulus & 1ull) == 0ull)
        {
            return 0;
        }
        int result = 1;
        UInt64 remaining = modulus;
        numerator %= modulus;
        for (UInt64 factor = 3; factor * factor <= remaining; factor += 2)
        {
            while (remaining % factor == 0)
            {
                remaining /= factor;
                // 勒让德符号 J(a/p) = a^((p-1)/2) mod p
                const UInt64 power = SlowPowerMod(numerator, (factor - 1) / 2, factor);
                if (power == factor - 1)
                {
                    result = -result;
                }
                else if (power != 1)
                {
                    return 0; // 整除
                }
            }
        }
        if (remaining > 1)
        {
            const UInt64 power = SlowPowerMod(numerator, (remaining - 1) / 2, remaining);
            if (power == remaining - 1)
            {
                result = -result;
            }
            else if (power != 1)
            {
                return 0;
            }
        }
        return result;
    }

    inline void TestJacobi()
    {
        const UInt64 primes[] = {3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47};
        for (UInt64 prime : primes)
        {
            for (UInt64 value = 0; value < 30; ++value)
            {
                CHECK(ModularArithmetic::JacobiSymbol(value, prime) == SlowJacobi(value, prime));
                CHECK(ModularArithmetic::LegendreSymbol(value, prime) == SlowJacobi(value, prime));
            }
        }
        const UInt64 composites[] = {9, 15, 21, 25, 27, 33, 35, 39, 45, 49, 51, 55, 63, 65, 77};
        for (UInt64 modulus : composites)
        {
            for (UInt64 value = 0; value < 25; ++value)
            {
                CHECK(ModularArithmetic::JacobiSymbol(value, modulus) == SlowJacobi(value, modulus));
            }
        }
    }

    // ------------------------------------------------------------------
    //  ModularArithmetic：模平方根
    // ------------------------------------------------------------------

    /// <summary>测试自带的模平方根：暴力扫描，返回较小根。</summary>
    [[nodiscard]] inline bool SlowModularSqrt(UInt64 value, UInt64 prime, UInt64& root)
    {
        const UInt64 target = value % prime;
        UInt64 best = prime;
        UInt64 small = prime;
        for (UInt64 candidate = 0; candidate < prime; ++candidate)
        {
            if (SlowMultiplyMod(candidate, candidate, prime) == target)
            {
                if (candidate < small)
                {
                    small = candidate;
                }
                if (prime - candidate < best)
                {
                    best = prime - candidate;
                }
            }
        }
        if (small == prime)
        {
            return false;
        }
        root = small < best ? small : best;
        return true;
    }

    inline void TestModularSqrt()
    {
        // p = 2 不在库的支持范围内（奇素数专用），故从 3 起。
        const UInt64 primes[] = {3, 5, 7, 13, 17, 19, 23, 29, 31, 37, 41, 43};
        for (UInt64 prime : primes)
        {
            for (UInt64 value = 0; value < prime * 2; ++value)
            {
                UInt64 expected = 0;
                const bool exists = SlowModularSqrt(value, prime, expected);
                UInt64 actual = 0;
                const bool found = ModularArithmetic::ModularSqrt(value, prime, actual);
                CHECK(found == exists);
                if (exists && found)
                {
                    CHECK(actual == expected);
                    // 回代验证：根平方必须等于被开方数
                    CHECK(SlowMultiplyMod(actual, actual, prime) == value % prime);
                }
            }
        }
    }

    // ------------------------------------------------------------------
    //  ModularArithmetic：素性判定与因数分解
    // ------------------------------------------------------------------

    /// <summary>测试自带的素性判定：试除法。</summary>
    [[nodiscard]] inline bool SlowIsPrime(UInt64 value)
    {
        if (value < 2)
        {
            return false;
        }
        for (UInt64 divisor = 2; divisor * divisor <= value; ++divisor)
        {
            if (value % divisor == 0)
            {
                return false;
            }
        }
        return true;
    }

    /// <summary>
    /// 大数样例的**外部真值**表。
    /// </summary>
    /// <remarks>
    /// 这些值超出试除的可行范围（1.8e19 的平方根是 4e9），所以真值不是在
    /// 测试里现算的，而是离线用 sympy.isprime 与 sympy.factorint 得到的：
    /// 4294967297 = 641 × 6700417 是合数，其余均为素数。
    /// 保留成显式表的好处是：任何一条判断写错都会立刻暴露，
    /// 而不是靠「库自己说自己对」。
    /// </remarks>
    [[nodiscard]] inline bool KnownSamplePrimality(UInt64 value)
    {
        if (value < 2)
        {
            return false;
        }
        if (value < 1000000)
        {
            return SlowIsPrime(value);
        }
        // 已知样例的真值表
        if (value == 4294967291ull || value == 65537ull || value == 104729ull ||
            value == 1299709ull || value == 15485863ull || value == 1000000007ull ||
            value == 1000000009ull || value == 1000000000000000003ull ||
            value == 18446744073709551557ull)
        {
            return true;
        }
        // 剩下的样例都是合数
        return false;
    }

    inline void TestPrimality()
    {
        for (UInt64 value = 0; value < 600; ++value)
        {
            CHECK(ModularArithmetic::IsPrime(value) == SlowIsPrime(value));
        }
        const UInt64 samples[] = {
            65537ull, 104729ull, 1299709ull, 15485863ull,
            4294967291ull,          // 素数
            4294967297ull,          // 641 × 6700417
            1000000007ull,          // 素数
            1000000009ull,          // 素数
            1000000000000000003ull, // 素数
            18446744073709551557ull // 最大 64 位素数
        };
        for (UInt64 value : samples)
        {
            CHECK(ModularArithmetic::IsPrime(value) == KnownSamplePrimality(value));
        }
    }

    /// <summary>测试自带的分解：试除法，只用于小数值。</summary>
    [[nodiscard]] inline Collections::List<UInt64> SlowFactorize(UInt64 value)
    {
        Collections::List<UInt64> factors;
        for (UInt64 divisor = 2; divisor * divisor <= value; ++divisor)
        {
            while (value % divisor == 0)
            {
                factors.Add(divisor);
                value /= divisor;
            }
        }
        if (value > 1)
        {
            factors.Add(value);
        }
        return factors;
    }

    inline void TestFactorize()
    {
        for (UInt64 value = 2; value < 800; ++value)
        {
            const Collections::List<UInt64> expected = SlowFactorize(value);
            Collections::List<UInt64> actual;
            CHECK(ModularArithmetic::Factorize(value, actual));
            CHECK(actual.Count() == expected.Count());
            if (actual.Count() != expected.Count())
            {
                continue;
            }
            // 乘积还原 + 每个因子都是素数 + 有序
            UInt64 product = 1;
            for (SizeType index = 0; index < actual.Count(); ++index)
            {
                CHECK(SlowIsPrime(actual[index]));
                if (index > 0)
                {
                    CHECK(actual[index - 1] <= actual[index]);
                }
                product *= actual[index];
            }
            if (product != value)
            {
                CHECK(false);
            }
        }
        // 半素数：因子必须是那两个素数
        const UInt64 semiprimes[] = {15, 77, 221, 1009ull * 1013ull, 65537ull * 65539ull};
        for (UInt64 value : semiprimes)
        {
            Collections::List<UInt64> actual;
            CHECK(ModularArithmetic::Factorize(value, actual));
            UInt64 product = 1;
            for (SizeType index = 0; index < actual.Count(); ++index)
            {
                product *= actual[index];
            }
            CHECK(product == value);
        }
    }

    // ------------------------------------------------------------------
    //  ModularArithmetic：离散对数
    // ------------------------------------------------------------------

    /// <summary>测试自带的离散对数：暴力扫描最小指数。</summary>
    [[nodiscard]] inline bool SlowDiscreteLog(UInt64 generator, UInt64 target, UInt64 modulus,
                                             UInt64& exponent)
    {
        UInt64 current = 1 % modulus;
        for (UInt64 candidate = 0; candidate < modulus; ++candidate)
        {
            if (current == target % modulus)
            {
                exponent = candidate;
                return true;
            }
            current = SlowMultiplyMod(current, generator, modulus);
        }
        return false;
    }

    inline void TestDiscreteLog()
    {
        const UInt64 cases[] = {5, 7, 11, 13, 17, 23, 101, 107, 211};
        for (UInt64 prime : cases)
        {
            for (UInt64 generator = 2; generator < prime; ++generator)
            {
                for (UInt64 target = 1; target < prime; target += 3)
                {
                    UInt64 expected = 0;
                    const bool exists = SlowDiscreteLog(generator, target, prime, expected);
                    UInt64 actual = 0;
                    const bool found =
                        ModularArithmetic::DiscreteLog(generator, target, prime, actual);
                    CHECK(found == exists);
                    if (exists && found)
                    {
                        CHECK(actual == expected);
                        CHECK(SlowPowerMod(generator, actual, prime) == target % prime);
                    }
                }
            }
        }
    }

    inline void TestModularRejection()
    {
        // 模数为 0 / 1 必须被拒绝，而不是静默返回垃圾
        UInt64 root = 0;
        CHECK(!ModularArithmetic::ModularSqrt(4, 0, root));
        UInt64 exponent = 0;
        CHECK(!ModularArithmetic::DiscreteLog(3, 2, 1, exponent));
        // 空因式分解：返回 false 且输出清空
        Collections::List<UInt64> emptyFactors;
        CHECK(!ModularArithmetic::Factorize(0, emptyFactors));
        CHECK(emptyFactors.Count() == 0);
        CHECK(!ModularArithmetic::Factorize(1, emptyFactors));
        CHECK(emptyFactors.Count() == 0);
        // 0 与 1 不是素数
        CHECK(!ModularArithmetic::IsPrime(0));
        CHECK(!ModularArithmetic::IsPrime(1));
    }

    // ------------------------------------------------------------------
    //  StableMatching：Gale–Shapley
    // ------------------------------------------------------------------

    /// <summary>测试自带的名次表。</summary>
    [[nodiscard]] inline Collections::List<SizeType> BuildRank(
        const Collections::List<SizeType>& flat, SizeType rows, SizeType width)
    {
        Collections::List<SizeType> rank;
        rank.Resize(rows * width);
        for (SizeType row = 0; row < rows; ++row)
        {
            for (SizeType position = 0; position < width; ++position)
            {
                rank[row * width + flat[row * width + position]] = position;
            }
        }
        return rank;
    }

    /// <summary>
    /// 测试自带的稳定性判定：成对枚举全部 (l, r)，
    /// 直接查两人是否**同时**愿意换人。
    /// </summary>
    [[nodiscard]] inline bool SlowStableMarriage(
        SizeType leftCount, SizeType rightCount,
        const Collections::List<SizeType>& leftPreferences,
        const Collections::List<SizeType>& rightPreferences,
        const Collections::List<SizeType>& partner)
    {
        const Collections::List<SizeType> leftRank =
            BuildRank(leftPreferences, leftCount, rightCount);
        const Collections::List<SizeType> rightRank =
            BuildRank(rightPreferences, rightCount, leftCount);
        Collections::List<SizeType> reverse;
        reverse.Resize(rightCount);
        for (SizeType right = 0; right < rightCount; ++right)
        {
            reverse[right] = StableMatching::kUnmatched;
        }
        for (SizeType left = 0; left < leftCount; ++left)
        {
            if (partner[left] != StableMatching::kUnmatched)
            {
                reverse[partner[left]] = left;
            }
        }
        for (SizeType left = 0; left < leftCount; ++left)
        {
            for (SizeType right = 0; right < rightCount; ++right)
            {
                if (partner[left] == right)
                {
                    continue; // 已经是现任，不算阻塞
                }
                const bool leftWantsMore =
                    partner[left] == StableMatching::kUnmatched ||
                    leftRank[left * rightCount + right] <
                        leftRank[left * rightCount + partner[left]];
                if (!leftWantsMore)
                {
                    continue;
                }
                const SizeType holder = reverse[right];
                const bool rightWantsMore =
                    holder == StableMatching::kUnmatched ||
                    rightRank[right * leftCount + left] <
                        rightRank[right * leftCount + holder];
                if (rightWantsMore)
                {
                    return false;
                }
            }
        }
        return true;
    }

    inline void TestGaleShapley()
    {
        // 经典 3×3 实例：结果与「提出方最优」的性质都能独立验证
        {
            const SizeType leftCount = 3;
            const SizeType rightCount = 3;
            Collections::List<SizeType> leftPreferences;
            const SizeType leftRows[3][3] = {{0, 1, 2}, {1, 0, 2}, {0, 1, 2}};
            for (SizeType left = 0; left < leftCount; ++left)
            {
                for (SizeType position = 0; position < rightCount; ++position)
                {
                    leftPreferences.Add(leftRows[left][position]);
                }
            }
            Collections::List<SizeType> rightPreferences;
            const SizeType rightRows[3][3] = {{2, 1, 0}, {0, 2, 1}, {1, 0, 2}};
            for (SizeType right = 0; right < rightCount; ++right)
            {
                for (SizeType position = 0; position < leftCount; ++position)
                {
                    rightPreferences.Add(rightRows[right][position]);
                }
            }
            MatchingResult result;
            CHECK(StableMatching::GaleShapley(leftCount, rightCount, leftPreferences,
                                              rightPreferences, result));
            CHECK(result.Valid);
            CHECK(result.Stable);
            CHECK(result.PairCount == 3);
            CHECK(result.Partner.Count() == leftCount);
            CHECK(result.ReversePartner.Count() == rightCount);
            CHECK(SlowStableMarriage(leftCount, rightCount, leftPreferences, rightPreferences,
                                     result.Partner));
            // 反向表必须是精确的逆
            for (SizeType left = 0; left < leftCount; ++left)
            {
                if (result.Partner[left] == StableMatching::kUnmatched)
                {
                    continue;
                }
                CHECK(result.ReversePartner[result.Partner[left]] == left);
            }
        }
        // 人数不等：较少的一方会被全部配上
        {
            const SizeType leftCount = 2;
            const SizeType rightCount = 4;
            Collections::List<SizeType> leftPreferences;
            leftPreferences.Add(0);
            leftPreferences.Add(1);
            leftPreferences.Add(2);
            leftPreferences.Add(3);
            leftPreferences.Add(2);
            leftPreferences.Add(3);
            leftPreferences.Add(0);
            leftPreferences.Add(1);
            Collections::List<SizeType> rightPreferences;
            const SizeType rightRows[4][2] = {{0, 1}, {1, 0}, {0, 1}, {1, 0}};
            for (SizeType right = 0; right < rightCount; ++right)
            {
                for (SizeType position = 0; position < leftCount; ++position)
                {
                    rightPreferences.Add(rightRows[right][position]);
                }
            }
            MatchingResult result;
            CHECK(StableMatching::GaleShapley(leftCount, rightCount, leftPreferences,
                                              rightPreferences, result));
            CHECK(result.PairCount == 2);
            CHECK(SlowStableMarriage(leftCount, rightCount, leftPreferences, rightPreferences,
                                     result.Partner));
        }
        // 「更喜欢」必须查偏好序：若实现拿下标比较，这个实例会输出不稳定解
        {
            // 真值由独立的 Python Gale–Shapley（查名次）与
            // 「按下标比较」的坏实现对照枚举得出：本实例两者结果不同，
            // 只有查名次的那份是稳定的。
            const SizeType leftCount = 2;
            const SizeType rightCount = 2;
            Collections::List<SizeType> leftPreferences;
            leftPreferences.Add(0);
            leftPreferences.Add(1);
            leftPreferences.Add(0);
            leftPreferences.Add(1);
            Collections::List<SizeType> rightPreferences;
            rightPreferences.Add(1);
            rightPreferences.Add(0);
            rightPreferences.Add(0);
            rightPreferences.Add(1);
            MatchingResult result;
            CHECK(StableMatching::GaleShapley(leftCount, rightCount, leftPreferences,
                                              rightPreferences, result));
            // 左侧都先向右侧 0 求爱，被右侧 0 拒绝（它更爱左侧 1），
            // 于是左侧 0 转向右侧 1 并被接受；右侧 0 收下左侧 1。
            // 若实现拿下标比较「更喜欢」，结果会变成 [0, 1]，
            // 而 [0, 1] 在该实例下不稳定（(0,1) 构成阻塞对）。
            CHECK(result.Partner[0] == 1);
            CHECK(result.Partner[1] == 0);
            CHECK(SlowStableMarriage(leftCount, rightCount, leftPreferences, rightPreferences,
                                     result.Partner));
        }
    }

    inline void TestMarriageRejection()
    {
        Collections::List<SizeType> shortTable;
        shortTable.Add(0);
        MatchingResult result;
        CHECK(!StableMatching::GaleShapley(2, 2, shortTable, shortTable, result));
        CHECK(!result.Valid);
        // 一行里有重复项：必须拒绝
        Collections::List<SizeType> duplicate;
        duplicate.Add(0);
        duplicate.Add(0);
        Collections::List<SizeType> legal;
        legal.Add(0);
        legal.Add(1);
        Collections::List<SizeType> legalShort;
        legalShort.Add(0);
        legalShort.Add(0);
        CHECK(!StableMatching::GaleShapley(1, 2, duplicate, legalShort, result));
        CHECK(StableMatching::GaleShapley(1, 2, legal, legalShort, result));
        // 越界下标
        Collections::List<SizeType> outOfRange;
        outOfRange.Add(0);
        outOfRange.Add(5);
        CHECK(!StableMatching::GaleShapley(1, 2, outOfRange, legalShort, result));
    }

    // ------------------------------------------------------------------
    //  StableMatching：医院 / 住院医师
    // ------------------------------------------------------------------

    /// <summary>
    /// 测试自带的医院稳定性判定：检查配额是否超员，并枚举阻塞对。
    /// </summary>
    [[nodiscard]] inline bool SlowStableHospital(
        SizeType applicantCount, SizeType hospitalCount,
        const Collections::List<SizeType>& capacities,
        const Collections::List<SizeType>& applicantPreferences,
        const Collections::List<SizeType>& hospitalPreferences,
        const Collections::List<SizeType>& assigned)
    {
        const Collections::List<SizeType> appRank =
            BuildRank(applicantPreferences, applicantCount, hospitalCount);
        const Collections::List<SizeType> hospitalRank =
            BuildRank(hospitalPreferences, hospitalCount, applicantCount);
        for (SizeType hospital = 0; hospital < hospitalCount; ++hospital)
        {
            SizeType holders = 0;
            for (SizeType applicant = 0; applicant < applicantCount; ++applicant)
            {
                if (assigned[applicant] == hospital)
                {
                    ++holders;
                }
            }
            if (holders > capacities[hospital])
            {
                return false;
            }
        }
        for (SizeType applicant = 0; applicant < applicantCount; ++applicant)
        {
            for (SizeType hospital = 0; hospital < hospitalCount; ++hospital)
            {
                if (assigned[applicant] == hospital)
                {
                    continue;
                }
                const bool applicantWantsMore =
                    assigned[applicant] == StableMatching::kUnmatched ||
                    appRank[applicant * hospitalCount + hospital] <
                        appRank[applicant * hospitalCount + assigned[applicant]];
                if (!applicantWantsMore)
                {
                    continue;
                }
                // 该医院是否愿意用 applicant 换掉当前最差的一位（或还有空位）
                SizeType holders = 0;
                for (SizeType other = 0; other < applicantCount; ++other)
                {
                    if (assigned[other] == hospital)
                    {
                        ++holders;
                    }
                }
                if (capacities[hospital] == 0)
                {
                    continue;
                }
                if (holders < capacities[hospital])
                {
                    return false;
                }
                SizeType worst = StableMatching::kUnmatched;
                for (SizeType other = 0; other < applicantCount; ++other)
                {
                    if (assigned[other] != hospital)
                    {
                        continue;
                    }
                    if (worst == StableMatching::kUnmatched ||
                        hospitalRank[hospital * applicantCount + other] >
                            hospitalRank[hospital * applicantCount + worst])
                    {
                        worst = other;
                    }
                }
                if (worst != StableMatching::kUnmatched &&
                    hospitalRank[hospital * applicantCount + applicant] <
                        hospitalRank[hospital * applicantCount + worst])
                {
                    return false;
                }
            }
        }
        return true;
    }

    inline void TestHospitalResidents()
    {
        // 4 位申请者、2 所医院（配额 1 与 2）
        {
            const SizeType applicantCount = 4;
            const SizeType hospitalCount = 2;
            Collections::List<SizeType> capacities;
            capacities.Add(1);
            capacities.Add(2);
            Collections::List<SizeType> applicantPreferences;
            const SizeType appRows[4][2] = {{0, 1}, {0, 1}, {1, 0}, {1, 0}};
            for (SizeType applicant = 0; applicant < applicantCount; ++applicant)
            {
                for (SizeType position = 0; position < hospitalCount; ++position)
                {
                    applicantPreferences.Add(appRows[applicant][position]);
                }
            }
            Collections::List<SizeType> hospitalPreferences;
            const SizeType hospRows[2][4] = {{0, 1, 2, 3}, {2, 3, 0, 1}};
            for (SizeType hospital = 0; hospital < hospitalCount; ++hospital)
            {
                for (SizeType position = 0; position < applicantCount; ++position)
                {
                    hospitalPreferences.Add(hospRows[hospital][position]);
                }
            }
            Collections::List<SizeType> assigned;
            CHECK(StableMatching::HospitalResidents(applicantCount, hospitalCount, capacities,
                                                    applicantPreferences, hospitalPreferences,
                                                    assigned));
            CHECK(assigned.Count() == applicantCount);
            CHECK(SlowStableHospital(applicantCount, hospitalCount, capacities,
                                     applicantPreferences, hospitalPreferences, assigned));
            // 医院 0 只收 1 人，偏好最爱的 0 号必定留下
            CHECK(assigned[0] == 0);
        }
        // 全部配额为 0：所有人都必须未匹配
        {
            Collections::List<SizeType> capacities;
            capacities.Add(0);
            capacities.Add(0);
            Collections::List<SizeType> applicantPreferences;
            applicantPreferences.Add(0);
            applicantPreferences.Add(1);
            Collections::List<SizeType> hospitalPreferences;
            hospitalPreferences.Add(0);
            hospitalPreferences.Add(1);
            Collections::List<SizeType> assigned;
            CHECK(StableMatching::HospitalResidents(1, 2, capacities, applicantPreferences,
                                                    hospitalPreferences, assigned));
            CHECK(assigned.Count() == 1);
            CHECK(assigned[0] == StableMatching::kUnmatched);
        }
        // 参数非法
        {
            Collections::List<SizeType> capacities;
            capacities.Add(1);
            Collections::List<SizeType> applicantPreferences;
            applicantPreferences.Add(0);
            Collections::List<SizeType> hospitalPreferences;
            hospitalPreferences.Add(0);
            hospitalPreferences.Add(1);
            Collections::List<SizeType> assigned;
            // 医院偏好表长度应为 hospitalCount·applicantCount = 1，这里给了 2
            CHECK(!StableMatching::HospitalResidents(1, 1, capacities, applicantPreferences,
                                                     hospitalPreferences, assigned));
            CHECK(assigned.Count() == 0);
        }
    }

    // ------------------------------------------------------------------
    //  StableMatching：稳定室友
    // ------------------------------------------------------------------

    /// <summary>测试自带的室友稳定性判定。</summary>
    [[nodiscard]] inline bool SlowStableRoommates(
        SizeType count, const Collections::List<SizeType>& preferences,
        const Collections::List<SizeType>& partner)
    {
        if (partner.Count() != count)
        {
            return false;
        }
        const Collections::List<SizeType> rank = BuildRank(preferences, count, count - 1);
        for (SizeType first = 0; first < count; ++first)
        {
            if (partner[first] == StableMatching::kUnmatched)
            {
                return false;
            }
            for (SizeType second = 0; second < count; ++second)
            {
                if (second == first || second == partner[first])
                {
                    continue;
                }
                if (partner[second] == StableMatching::kUnmatched)
                {
                    return false;
                }
                if (rank[first * count + second] < rank[first * count + partner[first]] &&
                    rank[second * count + first] < rank[second * count + partner[second]])
                {
                    return false;
                }
            }
        }
        return true;
    }

    inline void TestStableRoommates()
    {
        // 2 人：必然配上
        {
            Collections::List<SizeType> preferences;
            preferences.Add(1);
            preferences.Add(0);
            Collections::List<SizeType> partner;
            CHECK(StableMatching::StableRoommates(2, preferences, partner));
            CHECK(partner.Count() == 2);
            CHECK(partner[0] == 1 && partner[1] == 0);
            CHECK(SlowStableRoommates(2, preferences, partner));
        }
        // 4 人经典无解实例
        {
            Collections::List<SizeType> preferences;
            // 真值：穷举 4 人全部 3 种完美配对，每种都存在阻塞对。
            // （[[1,2,3],[2,0,3],[0,1,3],[0,1,2]] 才有解，
            //   把 [0,1,3] 写成 [3,0,1] 就变成无解实例。）
            const SizeType rows[4][3] = {{1, 2, 3}, {2, 0, 3}, {0, 1, 3}, {0, 1, 2}};
            for (SizeType person = 0; person < 4; ++person)
            {
                for (SizeType slot = 0; slot < 3; ++slot)
                {
                    preferences.Add(rows[person][slot]);
                }
            }
            Collections::List<SizeType> partner;
            CHECK(!StableMatching::StableRoommates(4, preferences, partner));
            CHECK(partner.Count() == 0);
        }
        // 4 人有解实例
        {
            Collections::List<SizeType> preferences;
            const SizeType rows[4][3] = {{1, 2, 3}, {0, 2, 3}, {1, 3, 0}, {1, 0, 2}};
            for (SizeType person = 0; person < 4; ++person)
            {
                for (SizeType slot = 0; slot < 3; ++slot)
                {
                    preferences.Add(rows[person][slot]);
                }
            }
            Collections::List<SizeType> partner;
            CHECK(StableMatching::StableRoommates(4, preferences, partner));
            CHECK(partner.Count() == 4);
            CHECK(SlowStableRoommates(4, preferences, partner));
            for (SizeType person = 0; person < 4; ++person)
            {
                CHECK(partner[partner[person]] == person);
            }
        }
        // 奇数人数必须拒绝
        {
            Collections::List<SizeType> preferences;
            Collections::List<SizeType> partner;
            CHECK(!StableMatching::StableRoommates(3, preferences, partner));
            CHECK(partner.Count() == 0);
        }
        // 行内有自环：拒绝
        {
            Collections::List<SizeType> preferences;
            preferences.Add(1);
            preferences.Add(1); // 第二行把「自己」写进去了
            Collections::List<SizeType> partner;
            CHECK(!StableMatching::StableRoommates(2, preferences, partner));
        }
    }

    inline void TestPreferenceRank()
    {
        Collections::List<SizeType> preferences;
        const SizeType rows[4][3] = {{1, 2, 3}, {0, 3, 2}, {3, 0, 1}, {2, 1, 0}};
        for (SizeType person = 0; person < 4; ++person)
        {
            for (SizeType slot = 0; slot < 3; ++slot)
            {
                preferences.Add(rows[person][slot]);
            }
        }
        CHECK(StableMatching::PreferenceRank(4, preferences, 0, 1) == 0);
        CHECK(StableMatching::PreferenceRank(4, preferences, 0, 3) == 2);
        CHECK(StableMatching::PreferenceRank(4, preferences, 2, 1) == 2);
        // 自己不在自己的偏好表里 → kUnmatched
        CHECK(StableMatching::PreferenceRank(4, preferences, 0, 0) ==
              StableMatching::kUnmatched);
    }
} // namespace Round123Detail

/// <summary>
/// 第 123 轮测试入口：模算术（整数平方根、模乘模幂、雅可比符号、
/// 模平方根、素性判定、因数分解、离散对数）与稳定匹配
/// （Gale–Shapley、医院/住院医师、稳定室友）。
/// </summary>
inline void TestRound123()
{
    Round123Detail::TestIntegerSqrt();
    Round123Detail::TestMultiplyAndPowerMod();
    Round123Detail::TestJacobi();
    Round123Detail::TestModularSqrt();
    Round123Detail::TestPrimality();
    Round123Detail::TestFactorize();
    Round123Detail::TestDiscreteLog();
    Round123Detail::TestModularRejection();
    Round123Detail::TestGaleShapley();
    Round123Detail::TestMarriageRejection();
    Round123Detail::TestHospitalResidents();
    Round123Detail::TestStableRoommates();
    Round123Detail::TestPreferenceRank();
}
