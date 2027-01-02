#pragma once

// ============================================================================
//  ASL/Mathematics/BoundaryValue.h
//  Mathematics::Numerical —— 二阶常微分方程两点边值问题（BVP）
//
//  覆盖范围
//  --------------------------------------------------------------------------
//  求解 y''(x) = f(x, y, y')，边界条件 y(a) = ya、y(b) = yb。两种互补解法：
//  1. **打靶法（shooting method）**：把未知的初值斜率 s = y'(a) 当作参数，
//     对一阶系统 (y, z)（z = y'）做 RK4 积分，残差 R(s) = y(b; s) - yb，
//     再用割线法（secant）求 R 的零点。见 SolveBvpShooting。
//  2. **有限差分法（finite difference）**：网格中心差分离散，Newton 迭代解
//     非线性三对角方程组。不需要初值斜率猜测，适用于打靶法难收敛的
//     强非线性/刚性边值问题。见 SolveBvpFiniteDifference。
//
//  设计取舍
//  --------------------------------------------------------------------------
//  1. 打靶法对线性/弱非线性问题收敛快（二阶局部收敛），但需要用户给出两个
//     初值斜率猜测并要求二者对应的残差异号区间大致合理；不提供一个"万能
//     自动猜测"，因为对强非线性问题猜错会静默收敛到错误的根，不如显式要求。
//  2. 有限差分法的 Jacobian 是三对角的，用追赶法（Thomas 算法）求解；
//     df/dy 与 df/dy' 用中心差分数值求导，调用方只需提供 f 本身。
//     对角占优时追赶法数值稳定；若中间主元退化为 0（fy < 0 且 |fy| 过大等），
//     返回 false 并以 Converged=false 报告，不静默给出坏解。
//  3. 不复用 Numerical::RungeKutta4：那个接口只支持标量 y' = f(t, y)，
//     这里的状态是二维 (y, z)，单独实现 RK4 单步，避免把标量包装成对象的开销。
//  4. 结果携带迭代次数、最终残差与收敛标志，调用方据此判断是否接受解，
//     不靠"返回空列表"这种无法区分失败原因的约定。
//
//  与其他模块的边界
//  --------------------------------------------------------------------------
//  * 依赖 Collections::List 与 Runtime::ThrowHelper，不依赖矩阵/线性代数库；
//  * 与 Numerical.h 的初值问题求解器并列：IVP 给定 y'(a)，BVP 给定 y(b) 反解 y'(a)；
//  * 纯 CPU、无平台分支、header-only。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <type_traits>
#include <utility>

namespace ASL::Mathematics::Numerical
{
    /// <summary>边值问题解轨迹上的一个采样点。</summary>
    /// <typeparam name="T">标量类型（浮点）。</typeparam>
    template <typename T>
    struct BvpPoint
    {
        /// <summary>自变量 x。</summary>
        T X;
        /// <summary>解值 y(x)。</summary>
        T Y;
        /// <summary>一阶导数 y'(x)。</summary>
        T Slope;
    };

    /// <summary>边值问题的求解结果。</summary>
    /// <typeparam name="T">标量类型（浮点）。</typeparam>
    template <typename T>
    struct BvpSolution
    {
        /// <summary>轨迹采样点（含首尾，共 steps+1 个）。</summary>
        Collections::List<BvpPoint<T>> Points;
        /// <summary>割线法实际迭代次数。</summary>
        SizeType Iterations = 0;
        /// <summary>最终残差 |y(b; s) - yb|。</summary>
        T Residual = T(0);
        /// <summary>是否在给定容差内收敛。</summary>
        bool Converged = false;
        /// <summary>求得的初值斜率 y'(a)（收敛时才有意义）。</summary>
        T InitialSlope = T(0);
    };

    namespace Implementation
    {
        /// <summary>对 y'=z, z'=f(x,y,z) 做一步经典 RK4。</summary>
        template <typename TFunction, typename T>
        inline void BvpRk4Step(TFunction& function, T x, T& y, T& z, T step)
        {
            const T half = step / T(2);
            const T k1y = z;
            const T k1z = function(x, y, z);
            const T k2y = z + half * k1z;
            const T k2z = function(x + half, y + half * k1y, z + half * k1z);
            const T k3y = z + half * k2z;
            const T k3z = function(x + half, y + half * k2y, z + half * k2z);
            const T k4y = z + step * k3z;
            const T k4z = function(x + step, y + step * k3y, z + step * k3z);
            y += (step / T(6)) * (k1y + T(2) * k2y + T(2) * k3y + k4y);
            z += (step / T(6)) * (k1z + T(2) * k2z + T(2) * k3z + k4z);
        }

        /// <summary>用给定初值斜率积分到 b，只回传终点值（打靶迭代用）。</summary>
        template <typename TFunction, typename T>
        inline void BvpIntegrateEndpoint(TFunction& function, T a, T ya, T slope, T b,
                                         SizeType steps, T& endY)
        {
            const T step = (b - a) / static_cast<T>(steps);
            T x = a;
            T y = ya;
            T z = slope;
            for (SizeType i = 0; i < steps; ++i)
            {
                BvpRk4Step(function, x, y, z, step);
                x = a + step * static_cast<T>(i + 1);
            }
            endY = y;
        }

        /// <summary>用收敛斜率积分并保留完整轨迹。</summary>
        template <typename TFunction, typename T>
        inline Collections::List<BvpPoint<T>> BvpIntegrateTrajectory(
            TFunction& function, T a, T ya, T slope, T b, SizeType steps)
        {
            const T step = (b - a) / static_cast<T>(steps);
            Collections::List<BvpPoint<T>> points;
            points.Reserve(steps + 1);
            points.PushBack(BvpPoint<T>{ a, ya, slope });
            T x = a;
            T y = ya;
            T z = slope;
            for (SizeType i = 0; i < steps; ++i)
            {
                BvpRk4Step(function, x, y, z, step);
                x = a + step * static_cast<T>(i + 1);
                points.PushBack(BvpPoint<T>{ x, y, z });
            }
            return points;
        }

        /// <summary>
        /// 追赶法（Thomas 算法）解三对角方程组。lower/diagonal/upper/rhs 长度均为 count，
        /// lower[0] 与 upper[count-1] 不参与计算。
        /// </summary>
        /// <returns>主元是否全程非退化（false 表示矩阵近似奇异，结果不可用）。</returns>
        template <typename T>
        inline bool BvpSolveTridiagonal(const T* lower, const T* diagonal, const T* upper,
                                        const T* rightHandSide, T* solution, SizeType count)
        {
            if (count == 0)
            {
                return true;
            }
            Collections::List<T> superDiagonalPrime;
            Collections::List<T> rightPrime;
            superDiagonalPrime.Reserve(count);
            rightPrime.Reserve(count);
            T denominator = diagonal[0];
            if (denominator == T(0) || !std::isfinite(denominator))
            {
                return false;
            }
            superDiagonalPrime.Add(upper[0] / denominator);
            rightPrime.Add(rightHandSide[0] / denominator);
            for (SizeType i = 1; i < count; ++i)
            {
                denominator = diagonal[i] - lower[i] * superDiagonalPrime[i - 1];
                if (denominator == T(0) || !std::isfinite(denominator))
                {
                    return false;
                }
                superDiagonalPrime.Add(upper[i] / denominator);
                rightPrime.Add((rightHandSide[i] - lower[i] * rightPrime[i - 1]) / denominator);
            }
            solution[count - 1] = rightPrime[count - 1];
            for (SizeType i = count - 1; i-- > 0;)
            {
                solution[i] = rightPrime[i] - superDiagonalPrime[i] * solution[i + 1];
            }
            return true;
        }
    }  // namespace Implementation

    /// <summary>用打靶法求解二阶两点边值问题 y''=f(x,y,y')。</summary>
    /// <typeparam name="TFunction">右端函数 f(x, y, y') -> y''。</typeparam>
    /// <typeparam name="T">标量类型（浮点）。</typeparam>
    /// <param name="function">右端函数 f(x, y, slope)。</param>
    /// <param name="a">左端点。</param>
    /// <param name="ya">左端边界值 y(a)。</param>
    /// <param name="b">右端点，必须大于 a。</param>
    /// <param name="yb">右端边界值 y(b)。</param>
    /// <param name="steps">积分步数（至少 2）。</param>
    /// <param name="slopeGuess1">初值斜率的首个猜测。</param>
    /// <param name="slopeGuess2">初值斜率的第二个猜测（应与首个不同）。</param>
    /// <param name="maxIterations">割线法最大迭代次数。</param>
    /// <param name="tolerance">残差收敛容差（绝对值）。</param>
    /// <returns>求解结果，含轨迹、迭代次数、残差与收敛标志。</returns>
    /// <remarks>
    /// 割线法不保证全局收敛：若两个猜测都远离真斜率，可能收敛到错误的根或不收敛。
    /// 调用方应检查 <c>Converged</c> 与 <c>Residual</c>，必要时换一组猜测。
    /// 对非线性很强的问题，可减小步长（增大 steps）以稳定积分。
    /// </remarks>
    template <typename TFunction, typename T>
    [[nodiscard]] BvpSolution<T> SolveBvpShooting(
        TFunction&& function, T a, T ya, T b, T yb, SizeType steps,
        T slopeGuess1, T slopeGuess2, SizeType maxIterations = 100,
        T tolerance = T(1e-10))
    {
        static_assert(std::is_floating_point_v<T>, "SolveBvpShooting requires a floating-point type.");
        if (!(b > a))
        {
            Runtime::ThrowHelpers::ThrowArgument("Right endpoint must exceed left endpoint.", "b");
        }
        if (steps < 2)
        {
            Runtime::ThrowHelpers::ThrowArgument("At least two steps are required.", "steps");
        }
        if (maxIterations == 0)
        {
            Runtime::ThrowHelpers::ThrowArgument("At least one iteration is required.", "maxIterations");
        }
        if (!(tolerance > T(0)))
        {
            Runtime::ThrowHelpers::ThrowArgument("Tolerance must be positive.", "tolerance");
        }

        TFunction f = std::forward<TFunction>(function);
        BvpSolution<T> solution;

        T s0 = slopeGuess1;
        T s1 = slopeGuess2;
        T end0 = T(0);
        T end1 = T(0);
        Implementation::BvpIntegrateEndpoint(f, a, ya, s0, b, steps, end0);
        Implementation::BvpIntegrateEndpoint(f, a, ya, s1, b, steps, end1);
        T residual0 = end0 - yb;
        T residual1 = end1 - yb;

        SizeType iteration = 0;
        for (; iteration < maxIterations; ++iteration)
        {
            if (std::abs(residual1) <= tolerance)
            {
                break;
            }
            const T denominator = residual1 - residual0;
            if (denominator == T(0) || !std::isfinite(denominator))
            {
                break;   // 割线斜率退化，无法继续；保留当前最佳估计
            }
            const T next = s1 - residual1 * (s1 - s0) / denominator;
            if (!std::isfinite(next))
            {
                break;
            }
            s0 = s1;
            residual0 = residual1;
            s1 = next;
            Implementation::BvpIntegrateEndpoint(f, a, ya, s1, b, steps, end1);
            residual1 = end1 - yb;
        }

        solution.Iterations = iteration;
        solution.InitialSlope = s1;
        solution.Residual = std::abs(residual1);
        solution.Converged = solution.Residual <= tolerance;
        if (solution.Converged)
        {
            solution.Points = Implementation::BvpIntegrateTrajectory(f, a, ya, s1, b, steps);
        }
        return solution;
    }

    /// <summary>用有限差分法求解二阶两点边值问题 y''=f(x,y,y')。</summary>
    /// <typeparam name="TFunction">右端函数 f(x, y, y') -> y''。</typeparam>
    /// <typeparam name="T">标量类型（浮点）。</typeparam>
    /// <param name="function">右端函数 f(x, y, slope)。</param>
    /// <param name="a">左端点。</param>
    /// <param name="ya">左端边界值 y(a)。</param>
    /// <param name="b">右端点，必须大于 a。</param>
    /// <param name="yb">右端边界值 y(b)。</param>
    /// <param name="steps">网格区间数（至少 2，节点数 steps+1）。</param>
    /// <param name="maxIterations">Newton 迭代最大次数。</param>
    /// <param name="tolerance">收敛容差：一次 Newton 更新 max|Δy| 的绝对值上限。</param>
    /// <returns>求解结果，含轨迹、迭代次数、残差与收敛标志。</returns>
    /// <remarks>
    /// 与打靶法互补：不需要初值斜率猜测，也不沿积分路径放大误差，
    /// 适用于打靶法难收敛的强非线性/刚性边值问题。离散为中心差分
    /// （截断误差 O(h²)），Newton 迭代的雅可比是三对角的，用追赶法求解；
    /// df/dy 与 df/dy' 由中心差分数值求导得到，调用方只需提供 f。
    /// 对角占优时追赶法稳定；若主元退化（如 fy 为大负值破坏占优）则
    /// 返回 Converged=false。收敛判定依赖初值（线性插值）足够接近真解；
    /// 多解问题（如 y''=2y³ 的 ±1/x 双分支）边界值通常已定出分支。
    /// </remarks>
    template <typename TFunction, typename T>
    [[nodiscard]] BvpSolution<T> SolveBvpFiniteDifference(
        TFunction&& function, T a, T ya, T b, T yb, SizeType steps,
        SizeType maxIterations = 50, T tolerance = T(1e-12))
    {
        static_assert(std::is_floating_point_v<T>, "SolveBvpFiniteDifference requires a floating-point type.");
        if (!(b > a))
        {
            Runtime::ThrowHelpers::ThrowArgument("Right endpoint must exceed left endpoint.", "b");
        }
        if (steps < 2)
        {
            Runtime::ThrowHelpers::ThrowArgument("At least two steps are required.", "steps");
        }
        if (maxIterations == 0)
        {
            Runtime::ThrowHelpers::ThrowArgument("At least one iteration is required.", "maxIterations");
        }
        if (!(tolerance > T(0)))
        {
            Runtime::ThrowHelpers::ThrowArgument("Tolerance must be positive.", "tolerance");
        }

        TFunction f = std::forward<TFunction>(function);
        const T h = (b - a) / static_cast<T>(steps);
        const T invH2 = T(1) / (h * h);
        const T invTwoH = T(1) / (T(2) * h);
        const SizeType nodeCount = steps + 1;
        const SizeType interiorCount = steps - 1;

        // 初值猜测：两端边界值之间的线性插值（不依赖用户猜测）
        Collections::List<T> y;
        y.Reserve(nodeCount);
        for (SizeType i = 0; i < nodeCount; ++i)
        {
            const T t = static_cast<T>(i) / static_cast<T>(steps);
            y.Add(ya + (yb - ya) * t);
        }

        // Newton 迭代的雅可比三对角带与右端（索引 0..interiorCount-1 ↔ 节点 1..steps-1）
        Collections::List<T> lower;
        Collections::List<T> diagonal;
        Collections::List<T> upper;
        Collections::List<T> rightHandSide;
        Collections::List<T> delta;
        for (SizeType i = 0; i < interiorCount; ++i)
        {
            lower.Add(T(0));
            diagonal.Add(T(0));
            upper.Add(T(0));
            rightHandSide.Add(T(0));
            delta.Add(T(0));
        }

        const T sqrtEps = std::sqrt(std::numeric_limits<T>::epsilon());
        BvpSolution<T> solution;
        bool converged = false;
        bool valid = true;
        SizeType iteration = 0;
        for (; iteration < maxIterations; ++iteration)
        {
            for (SizeType i = 1; i <= interiorCount && valid; ++i)
            {
                const T xi = a + h * static_cast<T>(i);
                const T yi = y[i];
                const T slope = (y[i + 1] - y[i - 1]) * invTwoH;
                const T secondDerivative = (y[i + 1] - T(2) * yi + y[i - 1]) * invH2;
                const T value = f(xi, yi, slope);
                if (!std::isfinite(value) || !std::isfinite(yi))
                {
                    valid = false;
                    break;
                }
                // df/dy 与 df/dy' 用中心差分数值求导（步长取 sqrt(machine eps) 级别）
                const T yEps = sqrtEps * std::max(T(1), std::abs(yi));
                const T slopeEps = sqrtEps * std::max(T(1), std::abs(slope));
                const T dfdy = (f(xi, yi + yEps, slope) - f(xi, yi - yEps, slope)) / (T(2) * yEps);
                const T dfdslope = (f(xi, yi, slope + slopeEps) - f(xi, yi, slope - slopeEps))
                                   / (T(2) * slopeEps);
                // F_i = (y[i+1]-2y[i]+y[i-1])/h² - f(x_i, y_i, y'_i)，y'_i = (y[i+1]-y[i-1])/2h：
                // ∂F_i/∂y[i-1] = 1/h² + dfdy'·(1/(2h))（y' 对 y[i-1] 的系数是 -1/2h，
                // 取负号后进入 -f 项变为 +）——初版两带恰好写反，对任何依赖 y′ 的
                // 方程（对流型 BVP）Newton 步方向错误、迭代发散。
                lower[i - 1] = invH2 + dfdslope * invTwoH;
                diagonal[i - 1] = -T(2) * invH2 - dfdy;
                upper[i - 1] = invH2 - dfdslope * invTwoH;
                rightHandSide[i - 1] = -(secondDerivative - value);
            }
            if (!valid || !Implementation::BvpSolveTridiagonal(
                    lower.Data(), diagonal.Data(), upper.Data(),
                    rightHandSide.Data(), delta.Data(), interiorCount))
            {
                break;
            }
            T maxDelta = T(0);
            for (SizeType i = 0; i < interiorCount; ++i)
            {
                maxDelta = std::max(maxDelta, std::abs(delta[i]));
                y[i + 1] += delta[i];
            }
            if (maxDelta <= tolerance)
            {
                converged = true;
                break;
            }
        }

        solution.Iterations = iteration;
        solution.Converged = converged;
        if (valid)
        {
            // 重算最终离散残差 max|F_i|（收敛时约为舍入误差量级）
            T residual = T(0);
            for (SizeType i = 1; i <= interiorCount; ++i)
            {
                const T xi = a + h * static_cast<T>(i);
                const T slope = (y[i + 1] - y[i - 1]) * invTwoH;
                const T secondDerivative = (y[i + 1] - T(2) * y[i] + y[i - 1]) * invH2;
                residual = std::max(residual, std::abs(secondDerivative - f(xi, y[i], slope)));
            }
            solution.Residual = residual;
        }
        else
        {
            solution.Residual = std::numeric_limits<T>::infinity();
        }
        if (converged)
        {
            solution.Points.Reserve(nodeCount);
            for (SizeType i = 0; i < nodeCount; ++i)
            {
                T slope;
                if (i == 0)
                {
                    slope = (y[1] - y[0]) / h;          // 左端一阶差分
                }
                else if (i == steps)
                {
                    slope = (y[steps] - y[steps - 1]) / h;   // 右端一阶差分
                }
                else
                {
                    slope = (y[i + 1] - y[i - 1]) * invTwoH; // 内点中心差分
                }
                solution.Points.Add(BvpPoint<T>{ a + h * static_cast<T>(i), y[i], slope });
            }
            solution.InitialSlope = (y[1] - y[0]) / h;
        }
        return solution;
    }
}  // namespace ASL::Mathematics::Numerical
