// ============================================================================
//  第 119 轮：整数展开（Zeckendorf / 埃及分数 / NAF / 阶乘进制 / 平衡三进制）
//  独立 oracle 用 Python 的 Fraction 与暴力复算，不经库代码。
// ============================================================================
#include "../ASL/Mathematics/IntegerExpansion.h"

namespace Round119Detail
{
    /// <summary>阶乘：i! 溢出时返回 0。</summary>
    [[nodiscard]] inline UInt64 Factorial(SizeType index)
    {
        UInt64 value = 1;
        for (SizeType step = 2; step <= index; ++step)
        {
            if (value > ~UInt64(0) / step)
            {
                return 0;
            }
            value *= step;
        }
        return value;
    }
} // namespace Round119Detail

void TestRound119()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    Collections::List<UInt32> indices;
    Collections::List<Int32> digits;
    UInt64 value = 0;

    // ------------------------------------------------------ Zeckendorf
    {
        CHECK_SECTION("数学119 / Zeckendorf 展开");
        SizeType mismatches = 0;
        SizeType adjacency = 0;
        for (UInt64 probe = 0; probe <= 200; ++probe)
        {
            indices = Mathematics::IntegerExpansion::Zeckendorf(probe);
            UInt64 restored = 0;
            if (!Mathematics::IntegerExpansion::TryZeckendorfValue(indices, restored) ||
                restored != probe)
            {
                ++mismatches;
            }
            // 相邻下标禁止
            for (SizeType slot = 0; slot + 1 < indices.Count(); ++slot)
            {
                if (indices[slot] - indices[slot + 1u] <= 1u)
                {
                    ++adjacency;
                }
            }
        }
        CHECK(mismatches == 0);
        CHECK(adjacency == 0);

        // 0 必须得到空表示
        CHECK(Mathematics::IntegerExpansion::Zeckendorf(0).IsEmpty());
        // 前几个权值
        CHECK(Mathematics::IntegerExpansion::TryFibonacci(1, value) && value == 1);
        CHECK(Mathematics::IntegerExpansion::TryFibonacci(2, value) && value == 2);
        CHECK(Mathematics::IntegerExpansion::TryFibonacci(3, value) && value == 3);
        CHECK(Mathematics::IntegerExpansion::TryFibonacci(4, value) && value == 5);
        CHECK(Mathematics::IntegerExpansion::TryFibonacci(5, value) && value == 8);
        CHECK(!Mathematics::IntegerExpansion::TryFibonacci(0, value));
        // 超过 F_93 会溢出
        CHECK(!Mathematics::IntegerExpansion::TryFibonacci(200, value));

        // 相邻下标被拒绝（唯一性）
        Collections::List<UInt32> adjacent;
        adjacent.PushBack(3);
        adjacent.PushBack(2);
        CHECK(!Mathematics::IntegerExpansion::TryZeckendorfValue(adjacent, value));
        // 下标 0 不合法
        Collections::List<UInt32> zeroIndex;
        zeroIndex.PushBack(0);
        CHECK(!Mathematics::IntegerExpansion::TryZeckendorfValue(zeroIndex, value));
        // 空表示即 0
        Collections::List<UInt32> none;
        CHECK(Mathematics::IntegerExpansion::TryZeckendorfValue(none, value) && value == 0);
    }

    // ------------------------------------------------------ 埃及分数
    {
        CHECK_SECTION("数学119 / 埃及分数");
        const UInt64 pairs[][2] = {
            { 1, 2 }, { 1, 3 }, { 2, 3 }, { 3, 4 }, { 4, 5 }, { 5, 6 }, { 3, 7 },
            { 4, 13 }, { 7, 15 }, { 9, 11 }, { 11, 12 }, { 12, 13 }, { 99, 100 },
        };
        SizeType roundtrip = 0;
        SizeType duplicates = 0;
        for (const auto& pair : pairs)
        {
            Collections::List<UInt64> parts =
                Mathematics::IntegerExpansion::EgyptianFractions(pair[0], pair[1]);
            UInt64 numerator = 0;
            UInt64 denominator = 1;
            if (!Mathematics::IntegerExpansion::TryEgyptianValue(parts, numerator,
                                                                denominator))
            {
                ++roundtrip;
                continue;
            }
            // 和必须等于原分数（已约分）
            UInt64 a = pair[0];
            UInt64 b = pair[1];
            const UInt64 divisor = [](UInt64 x, UInt64 y)
            {
                while (y != 0)
                {
                    const UInt64 temp = x % y;
                    x = y;
                    y = temp;
                }
                return x;
            }(a, b);
            if (numerator != a / divisor || denominator != b / divisor)
            {
                ++roundtrip;
            }
            for (SizeType outer = 0; outer < parts.Count(); ++outer)
            {
                for (SizeType inner = outer + 1; inner < parts.Count(); ++inner)
                {
                    if (parts[outer] == parts[inner])
                    {
                        ++duplicates;
                    }
                }
            }
        }
        CHECK(roundtrip == 0);
        CHECK(duplicates == 0);

        // 具体值：1/2 直接一项；2/3 = 1/2 + 1/6
        Collections::List<UInt64> half =
            Mathematics::IntegerExpansion::EgyptianFractions(1, 2);
        CHECK(half.Count() == 1 && half[0] == 2);
        Collections::List<UInt64> twoThirds =
            Mathematics::IntegerExpansion::EgyptianFractions(2, 3);
        CHECK(twoThirds.Count() == 2 && twoThirds[0] == 2 && twoThirds[1] == 6);

        // 参数非法返回空
        CHECK(Mathematics::IntegerExpansion::EgyptianFractions(0, 5).IsEmpty());
        CHECK(Mathematics::IntegerExpansion::EgyptianFractions(5, 0).IsEmpty());
        CHECK(Mathematics::IntegerExpansion::EgyptianFractions(3, 2).IsEmpty());
        // 步数上限：2/97 的贪心至少要两项（1/97 是单位分数，只需一项），
        // 限制到 1 项时应拒绝而不是返回一个不完整的和。
        CHECK(Mathematics::IntegerExpansion::EgyptianFractions(2, 97, 1).IsEmpty());
        // 而 1/97 本身就是单位分数，一项就够
        Collections::List<UInt64> unit =
            Mathematics::IntegerExpansion::EgyptianFractions(1, 97, 1);
        CHECK(unit.Count() == 1 && unit[0] == 97);

        // 分母重复被 TryEgyptianValue 拒绝
        Collections::List<UInt64> repeated;
        repeated.PushBack(3);
        repeated.PushBack(3);
        UInt64 outNumerator = 0;
        UInt64 outDenominator = 1;
        CHECK(!Mathematics::IntegerExpansion::TryEgyptianValue(repeated, outNumerator,
                                                              outDenominator));
    }

    // ------------------------------------------------------ NAF
    {
        CHECK_SECTION("数学119 / 非相邻形式（NAF）");
        SizeType mismatches = 0;
        SizeType adjacency = 0;
        SizeType heavier = 0;
        for (UInt64 probe = 0; probe <= 500; ++probe)
        {
            digits = Mathematics::IntegerExpansion::NonAdjacentForm(probe);
            UInt64 restored = 0;
            if (!Mathematics::IntegerExpansion::TryNonAdjacentFormValue(digits, restored) ||
                restored != probe)
            {
                ++mismatches;
            }
            for (SizeType slot = 0; slot + 1 < digits.Count(); ++slot)
            {
                if (digits[slot] != 0 && digits[slot + 1u] != 0)
                {
                    ++adjacency;
                }
            }
            if (Mathematics::IntegerExpansion::NonAdjacentFormWeight(digits) >
                Mathematics::IntegerExpansion::BinaryWeight(probe))
            {
                ++heavier;
            }
        }
        CHECK(mismatches == 0);
        CHECK(adjacency == 0);
        CHECK(heavier == 0);

        // 具体值：7 = 8 - 1 => [-1, 0, 0, 1]
        digits = Mathematics::IntegerExpansion::NonAdjacentForm(7);
        CHECK(digits.Count() == 4);
        CHECK(digits[0] == -1 && digits[1] == 0 && digits[2] == 0 && digits[3] == 1);
        // 3 = 4 - 1
        digits = Mathematics::IntegerExpansion::NonAdjacentForm(3);
        CHECK(digits.Count() == 3 && digits[0] == -1 && digits[2] == 1);
        // 0 返回空
        CHECK(Mathematics::IntegerExpansion::NonAdjacentForm(0).IsEmpty());

        // 数字越界与相邻非零位都被拒绝
        Collections::List<Int32> badDigit;
        badDigit.PushBack(2);
        CHECK(!Mathematics::IntegerExpansion::TryNonAdjacentFormValue(badDigit, value));
        Collections::List<Int32> adjacentBits;
        adjacentBits.PushBack(1);
        adjacentBits.PushBack(1);
        CHECK(!Mathematics::IntegerExpansion::TryNonAdjacentFormValue(adjacentBits, value));

        // 负部大于正部（含负数）被拒绝
        Collections::List<Int32> netNegative;
        netNegative.PushBack(-1);
        CHECK(!Mathematics::IntegerExpansion::TryNonAdjacentFormValue(netNegative, value));

        // 2^64-1 的 NAF 正部达到 2^64，超出 UInt64，必须拒绝而不是静默回绕
        digits = Mathematics::IntegerExpansion::NonAdjacentForm(~UInt64(0));
        CHECK(!Mathematics::IntegerExpansion::TryNonAdjacentFormValue(digits, value));
    }

    // ------------------------------------------------------ 阶乘进制
    {
        CHECK_SECTION("数学119 / 阶乘进制");
        SizeType mismatches = 0;
        SizeType bound = 0;
        for (UInt64 probe = 0; probe <= 500; ++probe)
        {
            Collections::List<UInt32> expansion =
                Mathematics::IntegerExpansion::FactorialBase(probe);
            UInt64 restored = 0;
            if (!Mathematics::IntegerExpansion::TryFactorialBaseValue(expansion, restored) ||
                restored != probe)
            {
                ++mismatches;
            }
            for (SizeType slot = 0; slot < expansion.Count(); ++slot)
            {
                // 第 slot 位的权是 (slot+1)!，上界 slot+1
                if (expansion[slot] > static_cast<UInt32>(slot) + 1u)
                {
                    ++bound;
                }
            }
        }
        CHECK(mismatches == 0);
        CHECK(bound == 0);

        // 具体值：4 = 2·2! => [0, 2]
        Collections::List<UInt32> four = Mathematics::IntegerExpansion::FactorialBase(4);
        CHECK(four.Count() == 2 && four[0] == 0 && four[1] == 2);
        // 3 = 1·1! + 1·2! => [1, 1]
        Collections::List<UInt32> three = Mathematics::IntegerExpansion::FactorialBase(3);
        CHECK(three.Count() == 2 && three[0] == 1 && three[1] == 1);
        // 0 返回空
        CHECK(Mathematics::IntegerExpansion::FactorialBase(0).IsEmpty());

        // 越界数字被拒绝：第 0 位最大 1
        Collections::List<UInt32> overBound;
        overBound.PushBack(2);
        CHECK(!Mathematics::IntegerExpansion::TryFactorialBaseValue(overBound, value));
        // 第 1 位最大 2
        Collections::List<UInt32> overSecond;
        overSecond.PushBack(0);
        overSecond.PushBack(3);
        CHECK(!Mathematics::IntegerExpansion::TryFactorialBaseValue(overSecond, value));
    }

    // ------------------------------------------------------ 平衡三进制
    {
        CHECK_SECTION("数学119 / 平衡三进制");
        SizeType mismatches = 0;
        SizeType outOfRange = 0;
        for (Int64 probe = -1000; probe <= 1000; ++probe)
        {
            digits = Mathematics::IntegerExpansion::BalancedTernary(probe);
            Int64 restored = 0;
            if (!Mathematics::IntegerExpansion::TryBalancedTernaryValue(digits, restored) ||
                restored != probe)
            {
                ++mismatches;
            }
            for (SizeType slot = 0; slot < digits.Count(); ++slot)
            {
                if (digits[slot] < -1 || digits[slot] > 1)
                {
                    ++outOfRange;
                }
            }
        }
        CHECK(mismatches == 0);
        CHECK(outOfRange == 0);

        // 对称性：把每位取反等于取负
        SizeType asymmetric = 0;
        for (Int64 probe = 1; probe <= 200; ++probe)
        {
            Collections::List<Int32> positive =
                Mathematics::IntegerExpansion::BalancedTernary(probe);
            Collections::List<Int32> negative =
                Mathematics::IntegerExpansion::BalancedTernary(-probe);
            if (positive.Count() != negative.Count())
            {
                ++asymmetric;
                continue;
            }
            for (SizeType slot = 0; slot < positive.Count(); ++slot)
            {
                if (positive[slot] != -negative[slot])
                {
                    ++asymmetric;
                    break;
                }
            }
        }
        CHECK(asymmetric == 0);

        // 具体值：2 = 3 - 1 => [-1, 1]；0 返回空
        digits = Mathematics::IntegerExpansion::BalancedTernary(2);
        CHECK(digits.Count() == 2 && digits[0] == -1 && digits[1] == 1);
        CHECK(Mathematics::IntegerExpansion::BalancedTernary(0).IsEmpty());

        // 越界数字被拒绝
        Collections::List<Int32> bad;
        bad.PushBack(2);
        Int64 signedValue = 0;
        CHECK(!Mathematics::IntegerExpansion::TryBalancedTernaryValue(bad, signedValue));
    }

    // ------------------------------------------------------ 交叉一致性
    {
        CHECK_SECTION("数学119 / 展开的相互一致性");
        // Zeckendorf 的权值必须与 TryFibonacci 一致
        SizeType weightMismatch = 0;
        for (UInt32 index = 1; index <= 90; ++index)
        {
            UInt64 weight = 0;
            if (!Mathematics::IntegerExpansion::TryFibonacci(index, weight))
            {
                continue;
            }
            Collections::List<UInt32> single;
            single.PushBack(index);
            UInt64 restored = 0;
            if (!Mathematics::IntegerExpansion::TryZeckendorfValue(single, restored) ||
                restored != weight)
            {
                ++weightMismatch;
            }
        }
        CHECK(weightMismatch == 0);

        // 阶乘进制的权值必须与 i! 一致：把「单位数字」还原后应等于 i!
        SizeType factorialMismatch = 0;
        for (SizeType index = 0; index < 10; ++index)
        {
            Collections::List<UInt32> single;
            for (SizeType padding = 0; padding < index; ++padding)
            {
                single.PushBack(0);
            }
            single.PushBack(1);
            UInt64 restored = 0;
            if (!Mathematics::IntegerExpansion::TryFactorialBaseValue(single, restored))
            {
                ++factorialMismatch;
                continue;
            }
            // 第 index 位的权是 (index+1)!
            const UInt64 expected = Round119Detail::Factorial(index + 1);
            if (restored != expected)
            {
                ++factorialMismatch;
            }
        }
        CHECK(factorialMismatch == 0);

        // 平衡三进制的位权必须是 3 的幂
        SizeType ternaryMismatch = 0;
        for (SizeType index = 0; index < 12; ++index)
        {
            Collections::List<Int32> single;
            for (SizeType padding = 0; padding < index; ++padding)
            {
                single.PushBack(0);
            }
            single.PushBack(1);
            Int64 restored = 0;
            if (!Mathematics::IntegerExpansion::TryBalancedTernaryValue(single, restored))
            {
                ++ternaryMismatch;
                continue;
            }
            Int64 expected = 1;
            for (SizeType step = 0; step < index; ++step)
            {
                expected *= 3;
            }
            if (restored != expected)
            {
                ++ternaryMismatch;
            }
        }
        CHECK(ternaryMismatch == 0);
    }
}
