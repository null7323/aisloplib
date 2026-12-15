// ============================================================================
//  第 326 批：求根 / 数论函数 / 反向自动微分（3 文件 / 13 能力）
//  oracle：tools/round326*.py
// ============================================================================
#include "../ASL/Numerics/RootFinding.h"
#include "../ASL/Mathematics/NumberTheoryFunctions.h"
#include "../ASL/Numerics/ReverseAutodiff.h"

#include <cmath>

void TestRound326()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;
    using namespace ::ASL::Mathematics;

    const auto squareMinusTwo = [](Float64 x) { return x * x - 2.0; };
    const auto squareMinusTwoDerivative = [](Float64 x) { return 2.0 * x; };
    const auto cubic = [](Float64 x) { return x * x * x - x - 1.0; };
    const auto cubicDerivative = [](Float64 x) { return 3.0 * x * x - 1.0; };
    const auto dampedSine = [](Float64 x) { return std::sin(x) - 0.5 * x; };
    const auto dampedSineDerivative = [](Float64 x) { return std::cos(x) - 0.5; };

    CHECK_SECTION("本体326 / 三种求根法对拍");
    for (const auto& c : Rf326Cases)
    {
        RootResult result;
        bool success = false;
        if (c.method == 0)
        {
            success = RootFinding::Bisection(
                [&](Float64 x) { return c.function == 0 ? squareMinusTwo(x)
                               : (c.function == 1 ? cubic(x) : dampedSine(x)); },
                c.a, c.b, c.tolerance, static_cast<SizeType>(c.maxIterations), result);
        }
        else if (c.method == 1)
        {
            success = RootFinding::Secant(
                [&](Float64 x) { return c.function == 0 ? squareMinusTwo(x)
                               : (c.function == 1 ? cubic(x) : dampedSine(x)); },
                c.a, c.b, c.tolerance, static_cast<SizeType>(c.maxIterations), result);
        }
        else
        {
            success = RootFinding::Newton(
                [&](Float64 x) { return c.function == 0 ? squareMinusTwo(x)
                               : (c.function == 1 ? cubic(x) : dampedSine(x)); },
                [&](Float64 x) { return c.function == 0 ? squareMinusTwoDerivative(x)
                               : (c.function == 1 ? cubicDerivative(x)
                                                  : dampedSineDerivative(x)); },
                c.a, c.tolerance, static_cast<SizeType>(c.maxIterations), result);
        }
        CHECK(success);
        CHECK(std::fabs(result.Value - c.root) < 1e-7);
        CHECK(static_cast<int>(result.Iterations) == c.iterations);
    }

    CHECK_SECTION("本体326 / 数论筛与单值函数");
    {
        UInt32 phi[16] = {};
        Int32 mu[16] = {};
        NumberTheoryFunctions::PhiSieve(15, phi);
        NumberTheoryFunctions::MobiusSieve(15, mu);
        CHECK(phi[1] == 1 && phi[7] == 6 && phi[12] == Nt326Sigma[0]);
        CHECK(mu[1] == 1 && mu[12] == Nt326Sigma[2] && mu[8] == 0);
        CHECK(NumberTheoryFunctions::DivisorCount(12) == 6);
        CHECK(NumberTheoryFunctions::DivisorSum(12) == 28);
        CHECK(NumberTheoryFunctions::DivisorCount(0) == 0);
        CHECK(NumberTheoryFunctions::DivisorSum(0) == 0);
        UInt32 untouchedPhi[2] = {9, 9};
        NumberTheoryFunctions::PhiSieve(0, untouchedPhi);
        NumberTheoryFunctions::MobiusSieve(15, nullptr);
        CHECK(untouchedPhi[0] == 9);
    }

    CHECK_SECTION("本体326 / 反向自动微分解析梯度");
    for (const auto& c : Ad326Cases)
    {
        ReverseAutodiff tape;
        const SizeType x = tape.CreateVariable(c.x);
        const SizeType y = tape.CreateVariable(c.y);
        SizeType output = 0;
        if (c.kind == 0)
        {
            const SizeType xy = tape.Multiply(x, y);
            const SizeType expXY = tape.Exponential(xy);
            const SizeType sinX = tape.Sine(x);
            const SizeType logY = tape.Logarithm(y);
            output = tape.Subtract(tape.Add(expXY, sinX), logY);
        }
        else if (c.kind == 1)
        {
            const SizeType sum = tape.Add(x, y);
            const SizeType difference = tape.Subtract(x, y);
            output = tape.Multiply(sum, difference);
        }
        else
        {
            const SizeType denominator = tape.Add(y, tape.CreateVariable(1.0));
            const SizeType quotient = tape.Divide(x, denominator);
            const SizeType logX = tape.Logarithm(x);
            const SizeType cosineY = tape.Cosine(y);
            output = tape.Add(tape.Subtract(quotient, cosineY), logX);
        }
        CHECK(tape.Backward(output));
        CHECK(std::fabs(tape.Value(output) - c.value) < 1e-7);
        CHECK(std::fabs(tape.Adjoint(x) - c.dx) < 1e-7);
        CHECK(std::fabs(tape.Adjoint(y) - c.dy) < 1e-7);
        CHECK(tape.Count() > 2);
    }

    CHECK_SECTION("本体326 / 磁带边界");
    {
        ReverseAutodiff tape;
        CHECK(!tape.Backward(0));
        CHECK(tape.Add(0, 1) == ReverseAutodiff::InvalidNode);
        const SizeType x = tape.CreateVariable(2.0);
        const SizeType square = tape.Multiply(x, x);
        CHECK(tape.Backward(square));
        CHECK(std::fabs(tape.Adjoint(x) - 4.0) < 1e-12);
        tape.Clear();
        CHECK(tape.Count() == 0);
        CHECK(!tape.ValidNode(0));
    }
}
