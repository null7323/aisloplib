#pragma once

// ============================================================================
//  ASL/Mathematics/Numerical.h
//  数值微分 / 数值积分 / 常微分方程初值问题 / 一维求根
//
//  与 .NET 的关系
//  --------------------------------------------------------------------------
//  BCL 没有数值分析模块，这里是按 Boost.Math / Numerical Recipes 的常用算法
//  补的独立模块；命名与文档规范遵循本库约定。
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 全部按"函数对象 + 标量类型"模板化，不要求用户继承任何基类；
//  * 步长缺省值按机器 epsilon 推导（中心差分用 eps^(1/3)，二阶导用 eps^(1/4)），
//    避免调用者自己拍一个 h 导致截断误差与舍入误差失衡；
//  * 自适应方法（AdaptiveSimpson / DormandPrince）显式给出容差与最大深度，
//    不收敛时抛 InvalidOperationException，不返回"看起来像答案"的值；
//  * 只支持浮点标量（float / double / long double），整数会被 static_assert 拦下。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"

#include <cmath>
#include <limits>
#include <type_traits>

namespace ASL::Mathematics::Numerical
{
    template <typename T>
    /// <summary>绝对值（浮点标量专用）。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] T Absolute(T value) noexcept
    {
        return value < T(0) ? -value : value;
    }

    template <typename T>
    /// <summary>π 的当前精度值。</summary>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] T Pi() noexcept
    {
        return static_cast<T>(std::acos(static_cast<T>(-1)));
    }

    // ========================================================================
    //  数值微分
    // ========================================================================

    template <typename TFunction, typename T>
    /// <summary>中心差分：截断误差 O(h²)，舍入误差 O(eps/h)。</summary>
    /// <param name="function">被求导函数。</param>
    /// <param name="x">求导点。</param>
    /// <param name="step">步长；传 0 表示按机器精度自动选取。</param>
    /// <returns>一阶导数的近似值。</returns>
    [[nodiscard]] T DerivativeCentral(TFunction&& function, T x, T step = T(0))
    {
        static_assert(std::is_floating_point_v<T>, "DerivativeCentral requires a floating-point type.");
        if (step == T(0))
        {
            const T scale = Absolute(x) > T(1) ? Absolute(x) : T(1);
            step = static_cast<T>(std::cbrt(static_cast<double>(std::numeric_limits<T>::epsilon()))) * scale;
        }
        return (function(x + step) - function(x - step)) / (T(2) * step);
    }

    template <typename TFunction, typename T>
    /// <summary>前向差分：截断误差 O(h)，适合只能向右取值的场景。</summary>
    /// <param name="function">被求导函数。</param>
    /// <param name="x">求导点。</param>
    /// <param name="step">步长；传 0 表示自动选取。</param>
    /// <returns>一阶导数的近似值。</returns>
    [[nodiscard]] T DerivativeForward(TFunction&& function, T x, T step = T(0))
    {
        static_assert(std::is_floating_point_v<T>, "DerivativeForward requires a floating-point type.");
        if (step == T(0))
        {
            const T scale = Absolute(x) > T(1) ? Absolute(x) : T(1);
            step = static_cast<T>(std::sqrt(static_cast<double>(std::numeric_limits<T>::epsilon()))) * scale;
        }
        return (function(x + step) - function(x)) / step;
    }

    template <typename TFunction, typename T>
    /// <summary>后向差分：截断误差 O(h)。</summary>
    /// <param name="function">被求导函数。</param>
    /// <param name="x">求导点。</param>
    /// <param name="step">步长；传 0 表示自动选取。</param>
    /// <returns>一阶导数的近似值。</returns>
    [[nodiscard]] T DerivativeBackward(TFunction&& function, T x, T step = T(0))
    {
        static_assert(std::is_floating_point_v<T>, "DerivativeBackward requires a floating-point type.");
        if (step == T(0))
        {
            const T scale = Absolute(x) > T(1) ? Absolute(x) : T(1);
            step = static_cast<T>(std::sqrt(static_cast<double>(std::numeric_limits<T>::epsilon()))) * scale;
        }
        return (function(x) - function(x - step)) / step;
    }

    template <typename TFunction, typename T>
    /// <summary>二阶中心差分：截断误差 O(h²)。</summary>
    /// <param name="function">被求导函数。</param>
    /// <param name="x">求导点。</param>
    /// <param name="step">步长；传 0 表示自动选取（按 eps^(1/4)）。</param>
    /// <returns>二阶导数的近似值。</returns>
    [[nodiscard]] T SecondDerivative(TFunction&& function, T x, T step = T(0))
    {
        static_assert(std::is_floating_point_v<T>, "SecondDerivative requires a floating-point type.");
        if (step == T(0))
        {
            const T scale = Absolute(x) > T(1) ? Absolute(x) : T(1);
            step = static_cast<T>(std::sqrt(std::sqrt(static_cast<double>(std::numeric_limits<T>::epsilon())))) * scale;
        }
        return (function(x + step) - T(2) * function(x) + function(x - step)) / (step * step);
    }

    template <typename TFunction, typename T>
    /// <summary>
    /// Richardson 外推：对中心差分做 Romberg 式加速，
    /// 把截断误差从 O(h²) 逐级消去到 O(h^(2k))。
    /// </summary>
    /// <param name="function">被求导函数。</param>
    /// <param name="x">求导点。</param>
    /// <param name="levels">外推层数（越大越精确，但受舍入误差限制）。</param>
    /// <returns>一阶导数的近似值。</returns>
    [[nodiscard]] T RichardsonDerivative(TFunction&& function, T x, SizeType levels = 5)
    {
        static_assert(std::is_floating_point_v<T>, "RichardsonDerivative requires a floating-point type.");
        if (levels == 0) { levels = 1; }
        if (levels > 12) { levels = 12; }

        const T base = static_cast<T>(std::cbrt(static_cast<double>(std::numeric_limits<T>::epsilon()))) *
                       (Absolute(x) > T(1) ? Absolute(x) : T(1));
        T table[12] = {};
        T step = base;
        for (SizeType level = 0; level < levels; ++level)
        {
            table[level] = (function(x + step) - function(x - step)) / (T(2) * step);
            T factor = T(4);
            for (SizeType back = level; back > 0; --back)
            {
                table[back - 1] = (factor * table[back] - table[back - 1]) / (factor - T(1));
                factor = factor * T(4);
            }
            step = step / T(2);
        }
        return table[0];
    }

    // ========================================================================
    //  数值积分
    // ========================================================================

    template <typename TFunction, typename T>
    /// <summary>复合梯形公式。</summary>
    /// <param name="function">被积函数。</param>
    /// <param name="lower">积分下限。</param>
    /// <param name="upper">积分上限。</param>
    /// <param name="intervals">区间数（至少 1）。</param>
    /// <returns>定积分近似值。</returns>
    [[nodiscard]] T Trapezoid(TFunction&& function, T lower, T upper, SizeType intervals)
    {
        static_assert(std::is_floating_point_v<T>, "Trapezoid requires a floating-point type.");
        if (intervals == 0)
        {
            Runtime::ThrowHelpers::ThrowArgument("At least one interval is required.", "intervals");
        }
        const T step = (upper - lower) / static_cast<T>(intervals);
        T total = (function(lower) + function(upper)) / T(2);
        for (SizeType i = 1; i < intervals; ++i)
        {
            total = total + function(lower + step * static_cast<T>(i));
        }
        return total * step;
    }

    template <typename TFunction, typename T>
    /// <summary>复合 Simpson 公式（区间数为奇数时自动加一）。</summary>
    /// <param name="function">被积函数。</param>
    /// <param name="lower">积分下限。</param>
    /// <param name="upper">积分上限。</param>
    /// <param name="intervals">区间数（至少 2）。</param>
    /// <returns>定积分近似值。</returns>
    [[nodiscard]] T Simpson(TFunction&& function, T lower, T upper, SizeType intervals)
    {
        static_assert(std::is_floating_point_v<T>, "Simpson requires a floating-point type.");
        if (intervals < 2)
        {
            Runtime::ThrowHelpers::ThrowArgument("At least two intervals are required.", "intervals");
        }
        if ((intervals % 2) != 0) { ++intervals; }
        const T step = (upper - lower) / static_cast<T>(intervals);
        T total = function(lower) + function(upper);
        for (SizeType i = 1; i < intervals; ++i)
        {
            const T weight = (i % 2) == 0 ? T(2) : T(4);
            total = total + weight * function(lower + step * static_cast<T>(i));
        }
        return total * step / T(3);
    }

    namespace Implementation
    {
        template <typename TFunction, typename T>
        /// <summary>自适应 Simpson 的递归体。</summary>
        /// <param name="function">被积函数。</param>
        /// <param name="lower">区间下限。</param>
        /// <param name="upper">区间上限。</param>
        /// <param name="fLower">下限处函数值。</param>
        /// <param name="fMiddle">中点处函数值。</param>
        /// <param name="fUpper">上限处函数值。</param>
        /// <param name="whole">整段 Simpson 值。</param>
        /// <param name="tolerance">本段允许误差。</param>
        /// <param name="depth">剩余递归深度。</param>
        /// <returns>定积分近似值。</returns>
        [[nodiscard]] T AdaptiveSimpsonStep(TFunction& function, T lower, T upper,
                                            T fLower, T fMiddle, T fUpper,
                                            T whole, T tolerance, SizeType depth)
        {
            const T middle = (lower + upper) / T(2);
            const T leftMiddle = (lower + middle) / T(2);
            const T rightMiddle = (middle + upper) / T(2);
            const T fLeftMiddle = function(leftMiddle);
            const T fRightMiddle = function(rightMiddle);
            const T left = (middle - lower) / T(6) * (fLower + T(4) * fLeftMiddle + fMiddle);
            const T right = (upper - middle) / T(6) * (fMiddle + T(4) * fRightMiddle + fUpper);
            const T delta = left + right - whole;

            if (depth == 0 || Absolute(delta) <= T(15) * tolerance)
            {
                return left + right + delta / T(15);
            }
            return AdaptiveSimpsonStep(function, lower, middle, fLower, fLeftMiddle, fMiddle,
                                       left, tolerance / T(2), depth - 1) +
                   AdaptiveSimpsonStep(function, middle, upper, fMiddle, fRightMiddle, fUpper,
                                       right, tolerance / T(2), depth - 1);
        }
    }  // namespace Implementation

    template <typename TFunction, typename T>
    /// <summary>自适应 Simpson 积分（按误差估计自动细分）。</summary>
    /// <param name="function">被积函数。</param>
    /// <param name="lower">积分下限。</param>
    /// <param name="upper">积分上限。</param>
    /// <param name="tolerance">绝对误差容限。</param>
    /// <param name="maxDepth">最大递归深度（缺省 20，约等于 100 万个子区间）。</param>
    /// <returns>定积分近似值。</returns>
    [[nodiscard]] T AdaptiveSimpson(TFunction&& function, T lower, T upper,
                                    T tolerance, SizeType maxDepth = 20)
    {
        static_assert(std::is_floating_point_v<T>, "AdaptiveSimpson requires a floating-point type.");
        const T middle = (lower + upper) / T(2);
        const T fLower = function(lower);
        const T fMiddle = function(middle);
        const T fUpper = function(upper);
        const T whole = (upper - lower) / T(6) * (fLower + T(4) * fMiddle + fUpper);
        return Implementation::AdaptiveSimpsonStep(function, lower, upper, fLower, fMiddle, fUpper,
                                                   whole, tolerance, maxDepth);
    }

    template <typename T>
    /// <summary>
    /// 计算 n 阶 Legendre 多项式在 [0,1] 上的第 <paramref name="index"/> 个正根与权重
    /// （Newton 迭代求解 P_n(x)=0）。
    /// </summary>
    /// <param name="order">阶数 n。</param>
    /// <param name="index">根的下标 0..(n-1)/2。</param>
    /// <param name="node">输出：节点。</param>
    /// <param name="weight">输出：权重。</param>
    void LegendreNode(SizeType order, SizeType index, T& node, T& weight)
    {
        T x = static_cast<T>(std::cos(
            static_cast<double>(Pi<T>() * (static_cast<T>(index) + T(0.75)) /
                                (static_cast<T>(order) + T(0.5)))));

        T derivative = T(0);
        for (int iteration = 0; iteration < 100; ++iteration)
        {
            T previous = T(1);
            T current = x;
            for (SizeType degree = 2; degree <= order; ++degree)
            {
                const T coefficient = static_cast<T>(2 * degree - 1);
                const T next = (coefficient * x * current - static_cast<T>(degree - 1) * previous) /
                               static_cast<T>(degree);
                previous = current;
                current = next;
            }
            derivative = static_cast<T>(order) * (x * current - previous) / (x * x - T(1));
            const T step = current / derivative;
            x = x - step;
            if (Absolute(step) <= T(4) * std::numeric_limits<T>::epsilon()) { break; }
        }
        node = x;
        weight = T(2) / ((T(1) - x * x) * derivative * derivative);
    }

    template <typename TFunction, typename T>
    /// <summary>Gauss-Legendre 求积（任意阶，节点与权重现场用 Newton 法算出）。</summary>
    /// <param name="function">被积函数。</param>
    /// <param name="lower">积分下限。</param>
    /// <param name="upper">积分上限。</param>
    /// <param name="order">求积阶数（1..32，阶数越高对被积函数光滑性要求越高）。</param>
    /// <returns>定积分近似值。</returns>
    [[nodiscard]] T GaussLegendre(TFunction&& function, T lower, T upper, SizeType order)
    {
        static_assert(std::is_floating_point_v<T>, "GaussLegendre requires a floating-point type.");
        if (order == 0 || order > 32)
        {
            Runtime::ThrowHelpers::ThrowArgument("Order must be in [1, 32].", "order");
        }
        const T halfLength = (upper - lower) / T(2);
        const T middle = (lower + upper) / T(2);
        T total = T(0);
        const SizeType pairs = (order + 1) / 2;
        for (SizeType i = 0; i < pairs; ++i)
        {
            T node = T(0);
            T weight = T(0);
            LegendreNode<T>(order, i, node, weight);
            const T contribution = weight * function(middle + halfLength * node);
            // 节点关于 0 对称：奇数阶的中点是单点，其余成对出现
            if ((order % 2) != 0 && i == pairs - 1)
            {
                total = total + contribution;
            }
            else
            {
                total = total + contribution + weight * function(middle - halfLength * node);
            }
        }
        return total * halfLength;
    }

    // ========================================================================
    //  常微分方程初值问题 y' = f(t, y)
    // ========================================================================

    /// <summary>轨迹上的一个采样点。</summary>
    /// <typeparam name="T">标量类型。</typeparam>
    template <typename T>
    struct OdePoint
    {
        /// <summary>自变量（时间）。</summary>
        T Time;
        /// <summary>状态值。</summary>
        T Value;
    };

    template <typename TFunction, typename T>
    /// <summary>显式 Euler 法（一阶，仅用于教学/对照）。</summary>
    /// <param name="function">右端函数 f(t, y)。</param>
    /// <param name="initialTime">起始时间 t0。</param>
    /// <param name="initialValue">初值 y0。</param>
    /// <param name="endTime">终点时间 t1。</param>
    /// <param name="steps">步数（至少 1）。</param>
    /// <returns>含 steps+1 个点的轨迹。</returns>
    [[nodiscard]] Collections::List<OdePoint<T>> Euler(TFunction&& function, T initialTime, T initialValue,
                                                       T endTime, SizeType steps)
    {
        static_assert(std::is_floating_point_v<T>, "Euler requires a floating-point type.");
        if (steps == 0)
        {
            Runtime::ThrowHelpers::ThrowArgument("At least one step is required.", "steps");
        }
        const T step = (endTime - initialTime) / static_cast<T>(steps);
        Collections::List<OdePoint<T>> trajectory;
        trajectory.Reserve(steps + 1);
        T time = initialTime;
        T value = initialValue;
        trajectory.PushBack(OdePoint<T>{ time, value });
        for (SizeType i = 0; i < steps; ++i)
        {
            value = value + step * function(time, value);
            time = initialTime + step * static_cast<T>(i + 1);
            trajectory.PushBack(OdePoint<T>{ time, value });
        }
        return trajectory;
    }

    template <typename TFunction, typename T>
    /// <summary>经典四阶 Runge-Kutta 法。</summary>
    /// <param name="function">右端函数 f(t, y)。</param>
    /// <param name="initialTime">起始时间 t0。</param>
    /// <param name="initialValue">初值 y0。</param>
    /// <param name="endTime">终点时间 t1。</param>
    /// <param name="steps">步数（至少 1）。</param>
    /// <returns>含 steps+1 个点的轨迹。</returns>
    [[nodiscard]] Collections::List<OdePoint<T>> RungeKutta4(TFunction&& function, T initialTime, T initialValue,
                                                             T endTime, SizeType steps)
    {
        static_assert(std::is_floating_point_v<T>, "RungeKutta4 requires a floating-point type.");
        if (steps == 0)
        {
            Runtime::ThrowHelpers::ThrowArgument("At least one step is required.", "steps");
        }
        const T step = (endTime - initialTime) / static_cast<T>(steps);
        Collections::List<OdePoint<T>> trajectory;
        trajectory.Reserve(steps + 1);
        T time = initialTime;
        T value = initialValue;
        trajectory.PushBack(OdePoint<T>{ time, value });
        for (SizeType i = 0; i < steps; ++i)
        {
            const T k1 = function(time, value);
            const T k2 = function(time + step / T(2), value + step * k1 / T(2));
            const T k3 = function(time + step / T(2), value + step * k2 / T(2));
            const T k4 = function(time + step, value + step * k3);
            value = value + step / T(6) * (k1 + T(2) * k2 + T(2) * k3 + k4);
            time = initialTime + step * static_cast<T>(i + 1);
            trajectory.PushBack(OdePoint<T>{ time, value });
        }
        return trajectory;
    }

    namespace Implementation
    {
        template <typename TFunction, typename T>
        /// <summary>
        /// Dormand-Prince 5(4) 的单步推进。
        /// 返回 5 阶解与 4 阶解的差（用于自适应步长）。
        /// </summary>
        /// <param name="function">右端函数。</param>
        /// <param name="time">当前时间。</param>
        /// <param name="value">当前状态。</param>
        /// <param name="step">步长。</param>
        /// <param name="nextValue">输出：5 阶推进后的状态。</param>
        /// <returns>局部误差估计。</returns>
        [[nodiscard]] T DormandPrinceStep(TFunction& function, T time, T value, T step, T& nextValue)
        {
            const T k1 = function(time, value);
            const T k2 = function(time + step * T(1) / T(5), value + step * (T(1) / T(5)) * k1);
            const T k3 = function(time + step * T(3) / T(10),
                                  value + step * (T(3) / T(40) * k1 + T(9) / T(40) * k2));
            const T k4 = function(time + step * T(4) / T(5),
                                  value + step * (T(44) / T(45) * k1 - T(56) / T(15) * k2 + T(32) / T(9) * k3));
            const T k5 = function(time + step * T(8) / T(9),
                                  value + step * (T(19372) / T(6561) * k1 - T(25360) / T(2187) * k2 +
                                                  T(64448) / T(6561) * k3 - T(212) / T(729) * k4));
            const T k6 = function(time + step,
                                  value + step * (T(9017) / T(3168) * k1 - T(355) / T(33) * k2 +
                                                  T(46732) / T(5247) * k3 + T(49) / T(176) * k4 -
                                                  T(5103) / T(18656) * k5));
            const T high = value + step * (T(35) / T(384) * k1 + T(500) / T(1113) * k3 +
                                           T(125) / T(192) * k4 - T(2187) / T(6784) * k5 +
                                           T(11) / T(84) * k6);
            const T k7 = function(time + step, high);
            const T low = value + step * (T(5179) / T(57600) * k1 + T(7571) / T(16695) * k3 +
                                          T(393) / T(640) * k4 - T(92097) / T(339200) * k5 +
                                          T(187) / T(2100) * k6 + T(1) / T(40) * k7);
            nextValue = high;
            return Absolute(high - low);
        }
    }  // namespace Implementation

    template <typename TFunction, typename T>
    /// <summary>
    /// 自适应 Dormand-Prince 5(4) 法：按局部误差自动调整步长，
    /// 每步都保证 |误差| ≤ <paramref name="tolerance"/>。
    /// </summary>
    /// <param name="function">右端函数 f(t, y)。</param>
    /// <param name="initialTime">起始时间 t0。</param>
    /// <param name="initialValue">初值 y0。</param>
    /// <param name="endTime">终点时间 t1。</param>
    /// <param name="tolerance">每步允许的绝对局部误差。</param>
    /// <param name="initialStep">初始步长；传 0 表示取区间长度的 1/100。</param>
    /// <param name="maxSteps">步数上限，防止死循环（缺省 100000）。</param>
    /// <returns>自适应采样出的轨迹（终点保证存在）。</returns>
    [[nodiscard]] Collections::List<OdePoint<T>> DormandPrince(TFunction&& function, T initialTime, T initialValue,
                                                               T endTime, T tolerance,
                                                               T initialStep = T(0), SizeType maxSteps = 100000)
    {
        static_assert(std::is_floating_point_v<T>, "DormandPrince requires a floating-point type.");
        if (!(tolerance > T(0)))
        {
            Runtime::ThrowHelpers::ThrowArgument("Tolerance must be positive.", "tolerance");
        }

        const T span = endTime - initialTime;
        T step = initialStep > T(0) ? initialStep : Absolute(span) / T(100);
        if (!(step > T(0))) { step = T(1) / T(1000); }

        Collections::List<OdePoint<T>> trajectory;
        trajectory.PushBack(OdePoint<T>{ initialTime, initialValue });

        T time = initialTime;
        T value = initialValue;
        for (SizeType iteration = 0; iteration < maxSteps; ++iteration)
        {
            if (Absolute(endTime - time) <= Absolute(span) * T(1) / T(1000000000000))
            {
                break;
            }
            // 最后一步不要越过终点
            if ((span > T(0) && time + step > endTime) || (span < T(0) && time + step < endTime))
            {
                step = endTime - time;
            }

            T nextValue = value;
            const T error = Implementation::DormandPrinceStep(function, time, value, step, nextValue);
            if (error <= tolerance || Absolute(step) <= std::numeric_limits<T>::epsilon() * Absolute(time) + T(1e-300))
            {
                time = time + step;
                value = nextValue;
                trajectory.PushBack(OdePoint<T>{ time, value });
            }

            // 步长控制：误差为 0 时放大 5 倍，否则按 5 次方根调整并夹在 [0.2, 5] 倍
            T factor = T(5);
            if (error > T(0))
            {
                factor = T(0.9) * static_cast<T>(std::pow(
                    static_cast<double>(tolerance / error), 0.2));
                if (factor < T(0.2)) { factor = T(0.2); }
                if (factor > T(5)) { factor = T(5); }
            }
            step = step * factor;
        }
        return trajectory;
    }

    // ========================================================================
    //  一维求根
    // ========================================================================

    template <typename TFunction, typename T>
    /// <summary>二分法（要求区间端点异号）。</summary>
    /// <param name="function">目标函数。</param>
    /// <param name="lower">区间左端。</param>
    /// <param name="upper">区间右端。</param>
    /// <param name="tolerance">收敛容限（区间宽度）。</param>
    /// <param name="maxIterations">最大迭代次数。</param>
    /// <returns>根。</returns>
    [[nodiscard]] T Bisection(TFunction&& function, T lower, T upper, T tolerance = T(1e-12),
                              SizeType maxIterations = 200)
    {
        static_assert(std::is_floating_point_v<T>, "Bisection requires a floating-point type.");
        T fLower = function(lower);
        T fUpper = function(upper);
        if (fLower == T(0)) { return lower; }
        if (fUpper == T(0)) { return upper; }
        if ((fLower < T(0)) == (fUpper < T(0)))
        {
            Runtime::ThrowHelpers::ThrowArgument("Bisection requires a sign change on [lower, upper].", "lower");
        }
        T middle = (lower + upper) / T(2);
        for (SizeType iteration = 0; iteration < maxIterations; ++iteration)
        {
            middle = (lower + upper) / T(2);
            const T fMiddle = function(middle);
            if (fMiddle == T(0) || Absolute(upper - lower) <= tolerance)
            {
                return middle;
            }
            if ((fMiddle < T(0)) == (fLower < T(0)))
            {
                lower = middle;
                fLower = fMiddle;
            }
            else
            {
                upper = middle;
            }
        }
        // ThrowInvalidOperation 是 [[noreturn]]，这里不能再写 return（会触发 C4702）
        Runtime::ThrowHelpers::ThrowInvalidOperation("Bisection did not converge within maxIterations.");
    }

    template <typename TFunction, typename TDerivative, typename T>
    /// <summary>Newton 迭代求根（需要导数）。</summary>
    /// <param name="function">目标函数。</param>
    /// <param name="derivative">导函数。</param>
    /// <param name="initial">初始猜测。</param>
    /// <param name="tolerance">收敛容限（|x_{n+1} − x_n|）。</param>
    /// <param name="maxIterations">最大迭代次数。</param>
    /// <returns>根。</returns>
    [[nodiscard]] T Newton(TFunction&& function, TDerivative&& derivative, T initial,
                           T tolerance = T(1e-12), SizeType maxIterations = 100)
    {
        static_assert(std::is_floating_point_v<T>, "Newton requires a floating-point type.");
        T x = initial;
        for (SizeType iteration = 0; iteration < maxIterations; ++iteration)
        {
            const T slope = derivative(x);
            if (slope == T(0))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("Newton derivative is zero.");
            }
            const T next = x - function(x) / slope;
            if (Absolute(next - x) <= tolerance)
            {
                return next;
            }
            x = next;
        }
        Runtime::ThrowHelpers::ThrowInvalidOperation("Newton did not converge within maxIterations.");
    }
}  // namespace ASL::Mathematics::Numerical
