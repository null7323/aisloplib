// ============================================================================
//  第 174 批：数值优化（8 模块）
//  oracle：tools/round174_oracle.py
//  编写期抓出真 bug：NelderMead 只用"函数值差"终止，三点共处同一等高圆时
//  误判收敛（结果为 (1.5,1.5) 而非 (1,2)）；改为同时检查顶点几何尺寸。
// ============================================================================
#include "../ASL/Mathematics/GoldenSectionSearch.h"
#include "../ASL/Mathematics/BrentMinimizer.h"
#include "../ASL/Mathematics/SecantMethod.h"
#include "../ASL/Mathematics/MullerMethod.h"
#include "../ASL/Mathematics/NelderMead.h"
#include "../ASL/Mathematics/ConjugateGradient.h"
#include "../ASL/Mathematics/SimplexLinearProgram.h"
#include "../ASL/Mathematics/GaussNewtonFit.h"

#include <cmath>
#include <vector>

namespace
{
    // 测试函数族：f(x) = (x-optimum)^2 + minimum
    double g_optimizerA = 0.0;
    double g_optimizerB = 0.0;
    double g_quadratic(double x) { return (x - g_optimizerA) * (x - g_optimizerA) + g_optimizerB; }
    double g_linear(double x) { return x - g_optimizerA; }
    double g_quadratic2d(double x, double y)
    {
        return (x - g_optimizerA) * (x - g_optimizerA) + (y - g_optimizerB) * (y - g_optimizerB);
    }
}

void TestRound174()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) 黄金分割
    {
        CHECK_SECTION("数学174 / 黄金分割搜索");
        for (const auto& c : GldSCases)
        {
            g_optimizerA = c.optimum;
            g_optimizerB = c.expectedMin;
            const double x = Mathematics::GoldenSectionSearch::Minimize(c.lo, c.hi, 1e-9, g_quadratic);
            CHECK(std::fabs(x - c.optimum) < 1e-4);
        }
    }

    // 2) Brent
    {
        CHECK_SECTION("数学174 / Brent 极小化");
        for (const auto& c : BrntCases)
        {
            g_optimizerA = c.optimum;
            g_optimizerB = c.expectedMin;
            const double x = Mathematics::BrentMinimizer::Minimize(c.lo, c.hi, 1e-9, g_quadratic);
            CHECK(std::fabs(x - c.optimum) < 1e-4);
        }
    }

    // 3) 割线法
    {
        CHECK_SECTION("数学174 / 割线法求根");
        for (const auto& c : SctCases)
        {
            g_optimizerA = c.root;
            const double root = Mathematics::SecantMethod::Solve(c.x0, c.x1, 1e-12, g_linear);
            CHECK(std::fabs(root - c.root) < 1e-6);
        }
    }

    // 4) Muller
    {
        CHECK_SECTION("数学174 / Muller 求根");
        for (const auto& c : MlrCases)
        {
            g_optimizerA = c.root;
            const double root = Mathematics::MullerMethod::Solve(c.x0, c.x1, c.x2, 1e-12, g_linear);
            CHECK(std::fabs(root - c.root) < 1e-5);
        }
    }

    // 5) Nelder-Mead
    {
        CHECK_SECTION("数学174 / Nelder-Mead 二维");
        for (const auto& c : NmSCases)
        {
            g_optimizerA = c.ax;
            g_optimizerB = c.ay;
            double x = 0.0;
            double y = 0.0;
            Mathematics::NelderMead::Minimize(0.0, 0.0, 1e-9, g_quadratic2d, x, y);
            CHECK(std::fabs(x - c.bx) < 1e-3);
            CHECK(std::fabs(y - c.by) < 1e-3);
        }
    }

    // 6) 共轭梯度
    {
        CHECK_SECTION("数学174 / 共轭梯度");
        for (const auto& c : CgSCases)
        {
            double solution[3] = {0.0, 0.0, 0.0};
            CHECK(Mathematics::ConjugateGradient::Solve(static_cast<SizeType>(c.n), c.a, c.b, solution));
            for (int i = 0; i < c.n; ++i)
            {
                CHECK(std::fabs(solution[i] - c.expectedX[i]) < 1e-8);
            }
        }
    }

    // 7) Big-M 单纯形
    {
        CHECK_SECTION("数学174 / Big-M 单纯形");
        for (const auto& c : SpxCases)
        {
            const double value = Mathematics::SimplexLinearProgram::Solve(
                static_cast<SizeType>(c.varCount), static_cast<SizeType>(c.conCount),
                c.c, c.A, c.b);
            CHECK(std::fabs(value - c.expected) < 1e-6);
        }
    }

    // 8) 线性最小二乘
    {
        CHECK_SECTION("数学174 / Gauss-Newton 线性拟合");
        for (const auto& c : GnFCases)
        {
            double slope = 0.0;
            double intercept = 0.0;
            CHECK(Mathematics::GaussNewtonFit::FitLinear(
                static_cast<SizeType>(c.pointCount), c.xs, c.ys, slope, intercept));
            CHECK(std::fabs(slope - c.expectedSlope) < 1e-9);
            CHECK(std::fabs(intercept - c.expectedIntercept) < 1e-9);
        }
        const double sameX[2] = {1.0, 1.0};
        const double sameY[2] = {1.0, 2.0};
        double slope = 0.0;
        double intercept = 0.0;
        CHECK(!Mathematics::GaussNewtonFit::FitLinear(2, sameX, sameY, slope, intercept));
    }
}
