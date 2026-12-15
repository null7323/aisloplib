#pragma once

// ============================================================================
//  ASL/Mathematics/ConstrainedOptimization.h
//  无约束多维优化的进阶方法（配合 Optimization.h 的梯度下降 / Nelder-Mead）
//
//  覆盖
//  --------------------------------------------------------------------------
//    * ConjugateGradientMinimize —— 非线性共轭梯度（PR+ 判据 + 强 Wolfe
//                                  线搜索；二次型数步内精确收敛）；
//    * BfgsMinimize              —— BFGS 拟牛顿（数值或解析梯度 + Wolfe）；
//    * LbfgsMinimize             —— 限定记忆 BFGS（two-loop recursion，
//                                  内存 O(m·n)，适合大 n；不存逆 Hessian 矩阵）；
//    * NewtonMinimize            —— 数值 Hessian + 对称正定化 + 牛顿步；
//    * WolfeLineSearch           —— 强 Wolfe 线搜索（Armijo + 曲率条件）；
//    * NumericalGradient         —— 中心差分梯度（供无解析梯度场景）。
//
//  约定
//  --------------------------------------------------------------------------
//    * 目标函数签名：T(const Collections::List<T>&)；
//    * 梯度签名：void(const Collections::List<T>&, Collections::List<T>&)
//      （第二个参数是输出，调用方负责长度）；
//    * 不修改入参；结果结构沿用 Optimization.h 的 VectorMinimizationResult；
//    * 收敛判据：‖∇f‖∞ < tolerance 或步长过小时停止。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "Matrix.h"
#include "MatrixDecomposition.h"
#include "Optimization.h"
#include "ScalarTraits.h"

#include <cmath>
#include <cstdio>
#include <functional>

namespace ASL::Mathematics
{
    /// <summary>进阶无约束优化静态门面。</summary>
    template <typename T = Float64>
    class ConstrainedOptimization final
    {
    public:
        /// <summary>构造 <c>ConstrainedOptimization</c>：按参数初始化实例。</summary>
        ConstrainedOptimization() = delete;

        /// <summary>目标函数类型。</summary>
        using ObjectiveFunction = std::function<T(const Collections::List<T>&)>;
        /// <summary>梯度函数类型（输出向量由调用方填充）。</summary>
        using GradientFunction =
            std::function<void(const Collections::List<T>&, Collections::List<T>&)>;
        /// <summary>Hessian 函数类型（输出 n×n 矩阵）。</summary>
        using HessianFunction =
            std::function<void(const Collections::List<T>&, Matrix<T>&)>;

        /// <summary>中心差分数值梯度。</summary>
        /// <param name="objective">目标函数。</param>
        /// <param name="point">求值点。</param>
        /// <param name="gradient">输出梯度（长度 = point 长度）。</param>
        /// <param name="step">差分步长（0 = 自动 1e-6）。</param>
        static void NumericalGradient(const ObjectiveFunction& objective,
                                      const Collections::List<T>& point,
                                      Collections::List<T>& gradient, T step = ScalarTraits<T>::Zero())
        {
            const SizeType n = point.Count();
            gradient.Resize(n);
            const T actualStep = (step == ScalarTraits<T>::Zero())
                                     ? ScalarTraits<T>::FromDouble(1e-6)
                                     : step;
            Collections::List<T> probe = point;
            for (SizeType i = 0; i < n; ++i)
            {
                const T saved = probe[i];
                const T h = actualStep * (ScalarTraits<T>::Abs(saved) + ScalarTraits<T>::One());
                probe[i] = saved + h;
                const T forward = objective(probe);
                probe[i] = saved - h;
                const T backward = objective(probe);
                probe[i] = saved;
                gradient[i] = (forward - backward) /
                              (ScalarTraits<T>::FromDouble(2.0) * h);
            }
        }

        /// <summary>Armijo 回溯线搜索：从 x 沿方向 p 找满足充分下降的首个步长。</summary>
        /// <param name="objective">目标函数。</param>
        /// <param name="point">当前点。</param>
        /// <param name="value">当前点函数值。</param>
        /// <param name="direction">下降方向（长度同 point）。</param>
        /// <param name="gradientDot">∇f·p（&lt; 0）。</param>
        /// <param name="steppedPoint">输出：x + α·p。</param>
        /// <returns>步长 α；完全失败返回 0。</returns>
        [[nodiscard]] static T ArmijoLineSearch(const ObjectiveFunction& objective,
                                                const Collections::List<T>& point, T value,
                                                const Collections::List<T>& direction,
                                                T gradientDot, Collections::List<T>& steppedPoint)
        {
            T alpha = ScalarTraits<T>::One();
            const SizeType n = point.Count();
            steppedPoint.Resize(n);
            for (int attempt = 0; attempt < 40; ++attempt)
            {
                for (SizeType i = 0; i < n; ++i)
                {
                    steppedPoint[i] = point[i] + alpha * direction[i];
                }
                const T stepped = objective(steppedPoint);
                if (stepped <= value +
                        ScalarTraits<T>::FromDouble(1e-4) * alpha * gradientDot)
                {
                    return alpha;
                }
                alpha = alpha / ScalarTraits<T>::FromDouble(2.0);
                if (alpha < ScalarTraits<T>::FromDouble(1e-16))
                {
                    return ScalarTraits<T>::Zero();
                }
            }
            return ScalarTraits<T>::Zero();
        }

        /// <summary>
        /// 强 Wolfe 线搜索（Nocedal &amp; Wright 算法 3.5/3.6）：
        /// 同时满足充分下降（Armijo）与曲率条件，避免近极点锯齿。
        /// </summary>
        /// <param name="objective">目标函数。</param>
        /// <param name="gradient">梯度函数。</param>
        /// <param name="point">当前点。</param>
        /// <param name="value">当前点函数值。</param>
        /// <param name="direction">下降方向。</param>
        /// <param name="gradientDot">∇f·p（&lt; 0）。</param>
        /// <param name="steppedPoint">输出：x + α·p。</param>
        /// <returns>步长 α；失败返回 0。</returns>
        /// <param name="curvature">曲率条件系数 c₂（CG 惯例 0.1，BFGS/牛顿 0.9）。</param>
        [[nodiscard]] static T WolfeLineSearch(const ObjectiveFunction& objective,
                                               const GradientFunction& gradient,
                                               const Collections::List<T>& point, T value,
                                               const Collections::List<T>& direction,
                                               T gradientDot, Collections::List<T>& steppedPoint,
                                               T curvature = ScalarTraits<T>::FromDouble(0.9))
        {
            const SizeType n = point.Count();
            const T c1 = ScalarTraits<T>::FromDouble(1e-4);
            const T c2 = curvature;
            const T alphaMax = ScalarTraits<T>::FromDouble(1e6);
            T alphaPrevious = ScalarTraits<T>::Zero();
            T valuePrevious = value;
            T alpha = ScalarTraits<T>::One();
            steppedPoint.Resize(n);
            Collections::List<T> trialGradient;

            auto evaluate = [&](T trialAlpha, T& trialValue, T& trialSlope) -> bool
            {
                for (SizeType i = 0; i < n; ++i)
                {
                    steppedPoint[i] = point[i] + trialAlpha * direction[i];
                }
                trialValue = objective(steppedPoint);
                if (gradient)
                {
                    gradient(steppedPoint, trialGradient);
                }
                else
                {
                    NumericalGradient(objective, steppedPoint, trialGradient);
                }
                T slope = ScalarTraits<T>::Zero();
                for (SizeType i = 0; i < n; ++i)
                {
                    slope = slope + trialGradient[i] * direction[i];
                }
                trialSlope = slope;
                return true;
            };

            auto zoom = [&](T low, T high) -> T
            {
                T valueLow = value + c1 * low * gradientDot;
                if (low > ScalarTraits<T>::Zero())
                {
                    T lowValue = 0.0;
                    T lowSlope = 0.0;
                    evaluate(low, lowValue, lowSlope);
                    valueLow = lowValue;
                }
                for (int iteration = 0; iteration < 30; ++iteration)
                {
                    const T trial = (low + high) / ScalarTraits<T>::FromDouble(2.0);
                    T trialValue = 0.0;
                    T trialSlope = 0.0;
                    evaluate(trial, trialValue, trialSlope);
                    const T armijoBound = value + c1 * trial * gradientDot;
                    if (trialValue > armijoBound || trialValue >= valueLow)
                    {
                        high = trial;
                    }
                    else
                    {
                        if (ScalarTraits<T>::Abs(trialSlope) <= -c2 * gradientDot)
                        {
                            return trial;
                        }
                        if (trialSlope * (high - low) >= ScalarTraits<T>::Zero())
                        {
                            high = low;
                        }
                        low = trial;
                        valueLow = trialValue;
                    }
                    if (ScalarTraits<T>::Abs(high - low) <
                        ScalarTraits<T>::FromDouble(1e-14) *
                            (ScalarTraits<T>::One() + ScalarTraits<T>::Abs(low)))
                    {
                        // 步长收敛：把试算点对齐到返回的 α（保持调用方状态一致）
                        T discardValue = 0.0;
                        T discardSlope = 0.0;
                        evaluate(low, discardValue, discardSlope);
                        return low;
                    }
                }
                {
                    T discardValue = 0.0;
                    T discardSlope = 0.0;
                    evaluate(low, discardValue, discardSlope);
                }
                return low;
            };

            for (int iteration = 0; iteration < 30; ++iteration)
            {
                T trialValue = 0.0;
                T trialSlope = 0.0;
                evaluate(alpha, trialValue, trialSlope);
                const T armijoBound = value + c1 * alpha * gradientDot;
                if (trialValue > armijoBound ||
                    (iteration > 0 && trialValue >= valuePrevious))
                {
                    return zoom(alphaPrevious, alpha);
                }
                if (ScalarTraits<T>::Abs(trialSlope) <= -c2 * gradientDot)
                {
                    return alpha;
                }
                if (trialSlope >= ScalarTraits<T>::Zero())
                {
                    return zoom(alpha, alphaPrevious);
                }
                alphaPrevious = alpha;
                valuePrevious = trialValue;
                alpha = alpha * ScalarTraits<T>::FromDouble(2.0);
                if (alpha > alphaMax)
                {
                    T discardValue = 0.0;
                    T discardSlope = 0.0;
                    evaluate(alphaPrevious, discardValue, discardSlope);
                    return alphaPrevious;
                }
            }
            return alphaPrevious;
        }

        /// <summary>
        /// 非线性共轭梯度（FR/PR+ 混合：β 取 max(0, PR) 以保证下降性）。
        /// 二次目标（精确线搜索近似下）n 步内收敛。
        /// </summary>
        /// <param name="objective">目标函数。</param>
        /// <param name="gradient">梯度函数（可传空 → 数值梯度）。</param>
        /// <param name="initialPoint">初始点。</param>
        /// <param name="maxIterations">迭代上限。</param>
        /// <param name="tolerance">‖∇f‖∞ 收敛容差。</param>
        /// <returns>极小化结果。</returns>
        [[nodiscard]] static VectorMinimizationResult<T> ConjugateGradientMinimize(
            const ObjectiveFunction& objective, const GradientFunction& gradient,
            const Collections::List<T>& initialPoint, SizeType maxIterations = 2000,
            T tolerance = ScalarTraits<T>::FromDouble(1e-10))
        {
            VectorMinimizationResult<T> result;
            const SizeType n = initialPoint.Count();
            Collections::List<T> point = initialPoint;
            Collections::List<T> currentGradient;
            ComputeGradient(gradient, objective, point, currentGradient);

            T value = objective(point);
            Collections::List<T> direction = currentGradient;
            Negate(direction);
            T infinityNorm = InfinityNorm(currentGradient);

            SizeType iteration = 0;
            for (; iteration < maxIterations; ++iteration)
            {
                if (infinityNorm < tolerance)
                {
                    break;
                }
                Collections::List<T> stepped;
                T directional = Dot(currentGradient, direction);
                if (directional >= ScalarTraits<T>::Zero())
                {
                    Negate(direction);   // 方向意外上升：重启为最速下降
                    directional = -directional;
                }
                const T alpha = WolfeLineSearch(objective, gradient, point, value,
                                                direction, directional, stepped,
                                                ScalarTraits<T>::FromDouble(0.1));
                if (alpha == ScalarTraits<T>::Zero())
                {
                    break;
                }
                const T previousNorm = InfinityNorm(currentGradient);
                Collections::List<T> previousGradient = currentGradient;
                for (SizeType i = 0; i < n; ++i)
                {
                    point[i] = stepped[i];
                }
                value = objective(point);
                ComputeGradient(gradient, objective, point, currentGradient);
                infinityNorm = InfinityNorm(currentGradient);

                // PR+ 共轭系数（β 取 max(0, PR) 保证下降）；n 步后周期性重启
                if ((iteration + 1) % n == 0)
                {
                    direction = currentGradient;
                    Negate(direction);
                    continue;
                }
                T beta = ScalarTraits<T>::Zero();
                const T denominator = previousNorm * previousNorm;
                if (denominator > ScalarTraits<T>::Zero())
                {
                    T prSum = ScalarTraits<T>::Zero();
                    for (SizeType i = 0; i < n; ++i)
                    {
                        prSum = prSum + currentGradient[i] *
                                     (currentGradient[i] - previousGradient[i]);
                    }
                    beta = prSum / denominator;
                    if (beta < ScalarTraits<T>::Zero())
                    {
                        beta = ScalarTraits<T>::Zero();
                    }
                }
                for (SizeType i = 0; i < n; ++i)
                {
                    direction[i] = -currentGradient[i] + beta * direction[i];
                }
            }
            result.Point = point;
            result.Value = value;
            result.Iterations = iteration;
            result.Converged = infinityNorm < tolerance;
            return result;
        }

        /// <summary>
        /// BFGS 拟牛顿法（数值或解析梯度 + Armijo 回溯）。
        /// </summary>
        /// <param name="objective">目标函数。</param>
        /// <param name="gradient">梯度函数（可传空 → 数值梯度）。</param>
        /// <param name="initialPoint">初始点。</param>
        /// <param name="maxIterations">迭代上限。</param>
        /// <param name="tolerance">‖∇f‖∞ 收敛容差。</param>
        /// <returns>极小化结果。</returns>
        [[nodiscard]] static VectorMinimizationResult<T> BfgsMinimize(
            const ObjectiveFunction& objective, const GradientFunction& gradient,
            const Collections::List<T>& initialPoint, SizeType maxIterations = 1000,
            T tolerance = ScalarTraits<T>::FromDouble(1e-8))
        {
            VectorMinimizationResult<T> result;
            const SizeType n = initialPoint.Count();
            Collections::List<T> point = initialPoint;
            Collections::List<T> currentGradient;
            ComputeGradient(gradient, objective, point, currentGradient);
            T value = objective(point);

            // 逆 Hessian 近似 B = I（按分量扁平存 n×n）
            std::vector<T> inverseHessian(static_cast<SizeType>(n * n),
                                          ScalarTraits<T>::Zero());
            for (SizeType i = 0; i < n; ++i)
            {
                inverseHessian[i * n + i] = ScalarTraits<T>::One();
            }
            T infinityNorm = InfinityNorm(currentGradient);
            SizeType iteration = 0;
            for (; iteration < maxIterations; ++iteration)
            {
                if (infinityNorm < tolerance)
                {
                    break;
                }
                // p = -B·∇f
                Collections::List<T> direction;
                direction.Resize(n);
                for (SizeType i = 0; i < n; ++i)
                {
                    T sum = ScalarTraits<T>::Zero();
                    for (SizeType j = 0; j < n; ++j)
                    {
                        sum = sum + inverseHessian[i * n + j] * currentGradient[j];
                    }
                    direction[i] = -sum;
                }
                const T directional = Dot(currentGradient, direction);
                if (directional >= ScalarTraits<T>::Zero())
                {
                    // 失去下降性：重置 B = I
                    for (SizeType i = 0; i < n; ++i)
                    {
                        for (SizeType j = 0; j < n; ++j)
                        {
                            inverseHessian[i * n + j] =
                                i == j ? ScalarTraits<T>::One() : ScalarTraits<T>::Zero();
                        }
                    }
                    for (SizeType i = 0; i < n; ++i)
                    {
                        direction[i] = -currentGradient[i];
                    }
                }
                Collections::List<T> stepped;
                const T alpha = WolfeLineSearch(objective, gradient, point, value,
                                                direction,
                                                Dot(currentGradient, direction), stepped);
                if (alpha == ScalarTraits<T>::Zero())
                {
                    break;
                }
                Collections::List<T> stepVector;
                stepVector.Resize(n);
                for (SizeType i = 0; i < n; ++i)
                {
                    stepVector[i] = alpha * direction[i];
                }
                Collections::List<T> previousGradient = currentGradient;
                for (SizeType i = 0; i < n; ++i)
                {
                    point[i] = stepped[i];
                }
                value = objective(point);
                ComputeGradient(gradient, objective, point, currentGradient);
                infinityNorm = InfinityNorm(currentGradient);

                // 曲率条件失败（退化）时跳过 B 更新，防止 B 变奇异
                T yDotS = ScalarTraits<T>::Zero();
                for (SizeType i = 0; i < n; ++i)
                {
                    yDotS = yDotS + (currentGradient[i] - previousGradient[i]) * stepVector[i];
                }
                if (yDotS <= ScalarTraits<T>::FromDouble(1e-12))
                {
                    continue;
                }

                // BFGS 更新：B ← (I - ρ s yᵀ) B (I - ρ y sᵀ) + ρ s sᵀ
                Collections::List<T> yVector;
                yVector.Resize(n);
                for (SizeType i = 0; i < n; ++i)
                {
                    yVector[i] = currentGradient[i] - previousGradient[i];
                }
                const T rho = ScalarTraits<T>::One() / yDotS;
                std::vector<T> syProduct(static_cast<SizeType>(n * n),
                                         ScalarTraits<T>::Zero());
                std::vector<T> ysProduct(static_cast<SizeType>(n * n),
                                         ScalarTraits<T>::Zero());
                for (SizeType i = 0; i < n; ++i)
                {
                    for (SizeType j = 0; j < n; ++j)
                    {
                        syProduct[i * n + j] = rho * stepVector[i] * yVector[j];
                        ysProduct[i * n + j] = rho * yVector[i] * stepVector[j];
                    }
                }
                std::vector<T> updated(static_cast<SizeType>(n * n),
                                       ScalarTraits<T>::Zero());
                for (SizeType i = 0; i < n; ++i)
                {
                    for (SizeType j = 0; j < n; ++j)
                    {
                        // M = (I - ρ s yᵀ) B (I - ρ y sᵀ)：
                        //   (I-ρsyᵀ)[i][t] = δ_it - syProduct[i][t]
                        //   (I-ρysᵀ)[u][j] = δ_uj - ysProduct[u][j]
                        T sum = ScalarTraits<T>::Zero();
                        for (SizeType t = 0; t < n; ++t)
                        {
                            const T left =
                                (t == i ? ScalarTraits<T>::One()
                                        : ScalarTraits<T>::Zero()) -
                                syProduct[i * n + t];
                            if (left == ScalarTraits<T>::Zero())
                            {
                                continue;
                            }
                            for (SizeType u = 0; u < n; ++u)
                            {
                                const T right =
                                    (u == j ? ScalarTraits<T>::One()
                                            : ScalarTraits<T>::Zero()) -
                                    ysProduct[u * n + j];
                                if (right == ScalarTraits<T>::Zero())
                                {
                                    continue;
                                }
                                sum += left * inverseHessian[t * n + u] * right;
                            }
                        }
                        updated[i * n + j] = sum +
                                             rho * stepVector[i] * stepVector[j];
                    }
                }
                inverseHessian.swap(updated);
            }
            result.Point = point;
            result.Value = value;
            result.Iterations = iteration;
            result.Converged = infinityNorm < tolerance;
            return result;
        }

        /// <summary>
        /// L-BFGS：限定记忆的拟牛顿法。只保留最近 m 组 (s, y) 曲率对，
        /// 方向用 two-loop recursion 重建（Nocedal &amp; Wright 算法 7.9），
        /// 内存 O(m·n)，适合大维度问题。
        /// </summary>
        /// <param name="objective">目标函数。</param>
        /// <param name="gradient">梯度函数（可传空 → 数值梯度）。</param>
        /// <param name="initialPoint">初始点。</param>
        /// <param name="memoryLimit">保留的 (s, y) 对数上限（典型 5..20）。</param>
        /// <param name="maxIterations">迭代上限。</param>
        /// <param name="tolerance">‖∇f‖∞ 收敛容差。</param>
        /// <returns>极小化结果。</returns>
        [[nodiscard]] static VectorMinimizationResult<T> LbfgsMinimize(
            const ObjectiveFunction& objective, const GradientFunction& gradient,
            const Collections::List<T>& initialPoint, SizeType memoryLimit = 10,
            SizeType maxIterations = 1000,
            T tolerance = ScalarTraits<T>::FromDouble(1e-8))
        {
            VectorMinimizationResult<T> result;
            const SizeType n = initialPoint.Count();
            Collections::List<T> point = initialPoint;
            Collections::List<T> currentGradient;
            ComputeGradient(gradient, objective, point, currentGradient);
            T value = objective(point);
            T infinityNorm = InfinityNorm(currentGradient);
            SizeType iteration = 0;

            // 曲率对 (s, y) 与 ρ = 1/(yᵀs) 的环形历史
            std::vector<Collections::List<T>> stepHistory;
            std::vector<Collections::List<T>> gradientDeltaHistory;
            std::vector<T> rhoHistory;
            stepHistory.reserve(memoryLimit);
            gradientDeltaHistory.reserve(memoryLimit);

            for (; iteration < maxIterations; ++iteration)
            {
                if (infinityNorm < tolerance)
                {
                    break;
                }

                // ---- two-loop recursion 重建下降方向 ----
                Collections::List<T> direction;
                direction.Resize(n);
                for (SizeType i = 0; i < n; ++i)
                {
                    direction[i] = currentGradient[i];
                }
                const SizeType pairCount = static_cast<SizeType>(rhoHistory.size());
                std::vector<T> alphas(pairCount, ScalarTraits<T>::Zero());
                for (SizeType index = pairCount; index-- > 0;)
                {
                    T sDotQ = ScalarTraits<T>::Zero();
                    const Collections::List<T>& s = stepHistory[index];
                    for (SizeType i = 0; i < n; ++i)
                    {
                        sDotQ = sDotQ + s[i] * direction[i];
                    }
                    alphas[index] = rhoHistory[index] * sDotQ;
                    const Collections::List<T>& y = gradientDeltaHistory[index];
                    for (SizeType i = 0; i < n; ++i)
                    {
                        direction[i] -= alphas[index] * y[i];
                    }
                }
                // 初始 Hessian 缩放 γ = sᵀy / yᵀy（取最新一对）
                if (pairCount != 0)
                {
                    const Collections::List<T>& s = stepHistory[pairCount - 1];
                    const Collections::List<T>& y = gradientDeltaHistory[pairCount - 1];
                    T sDotY = ScalarTraits<T>::Zero();
                    T yDotY = ScalarTraits<T>::Zero();
                    for (SizeType i = 0; i < n; ++i)
                    {
                        sDotY = sDotY + s[i] * y[i];
                        yDotY = yDotY + y[i] * y[i];
                    }
                    const T gamma = yDotY > ScalarTraits<T>::Zero()
                                        ? sDotY / yDotY
                                        : ScalarTraits<T>::One();
                    for (SizeType i = 0; i < n; ++i)
                    {
                        direction[i] *= gamma;
                    }
                }
                for (SizeType index = 0; index < pairCount; ++index)
                {
                    T yDotQ = ScalarTraits<T>::Zero();
                    const Collections::List<T>& y = gradientDeltaHistory[index];
                    for (SizeType i = 0; i < n; ++i)
                    {
                        yDotQ = yDotQ + y[i] * direction[i];
                    }
                    const T beta = rhoHistory[index] * yDotQ;
                    const Collections::List<T>& s = stepHistory[index];
                    for (SizeType i = 0; i < n; ++i)
                    {
                        direction[i] += (alphas[index] - beta) * s[i];
                    }
                }
                for (SizeType i = 0; i < n; ++i)
                {
                    direction[i] = -direction[i];
                }

                T directional = Dot(currentGradient, direction);
                if (directional >= ScalarTraits<T>::Zero())
                {
                    // 失去下降性：重启为最速下降
                    for (SizeType i = 0; i < n; ++i)
                    {
                        direction[i] = -currentGradient[i];
                    }
                    directional = Dot(currentGradient, direction);
                }
                Collections::List<T> stepped;
                const T alpha = WolfeLineSearch(objective, gradient, point, value,
                                                direction, directional, stepped);
                if (alpha == ScalarTraits<T>::Zero())
                {
                    break;
                }

                Collections::List<T> stepVector;
                stepVector.Resize(n);
                Collections::List<T> previousGradient = currentGradient;
                for (SizeType i = 0; i < n; ++i)
                {
                    stepVector[i] = alpha * direction[i];
                    point[i] = stepped[i];
                }
                value = objective(point);
                ComputeGradient(gradient, objective, point, currentGradient);
                infinityNorm = InfinityNorm(currentGradient);

                // 曲率条件：yᵀs > 0 才入队（退化步不入队防止方向崩坏）
                T yDotS = ScalarTraits<T>::Zero();
                for (SizeType i = 0; i < n; ++i)
                {
                    yDotS = yDotS + (currentGradient[i] - previousGradient[i]) *
                                        stepVector[i];
                }
                if (yDotS > ScalarTraits<T>::FromDouble(1e-10))
                {
                    Collections::List<T> yVector;
                    yVector.Resize(n);
                    for (SizeType i = 0; i < n; ++i)
                    {
                        yVector[i] = currentGradient[i] - previousGradient[i];
                    }
                    if (static_cast<SizeType>(rhoHistory.size()) >= memoryLimit)
                    {
                        stepHistory.erase(stepHistory.begin());
                        gradientDeltaHistory.erase(gradientDeltaHistory.begin());
                        rhoHistory.erase(rhoHistory.begin());
                    }
                    stepHistory.push_back(std::move(stepVector));
                    gradientDeltaHistory.push_back(std::move(yVector));
                    rhoHistory.push_back(ScalarTraits<T>::One() / yDotS);
                }
            }
            result.Point = point;
            result.Value = value;
            result.Iterations = iteration;
            result.Converged = infinityNorm < tolerance;
            return result;
        }

        /// <summary>
        /// 牛顿法：数值/解析 Hessian + 对称正定化（对角加 λI）+ 解 Newton 方程。
        /// </summary>
        /// <param name="objective">目标函数。</param>
        /// <param name="gradient">梯度函数（可传空 → 数值梯度）。</param>
        /// <param name="hessian">Hessian 函数（可传空 → 有限差分）。</param>
        /// <param name="initialPoint">初始点。</param>
        /// <param name="maxIterations">迭代上限。</param>
        /// <param name="tolerance">‖∇f‖∞ 收敛容差。</param>
        /// <returns>极小化结果。</returns>
        [[nodiscard]] static VectorMinimizationResult<T> NewtonMinimize(
            const ObjectiveFunction& objective, const GradientFunction& gradient,
            const HessianFunction& hessian, const Collections::List<T>& initialPoint,
            SizeType maxIterations = 200,
            T tolerance = ScalarTraits<T>::FromDouble(1e-10))
        {
            VectorMinimizationResult<T> result;
            const SizeType n = initialPoint.Count();
            Collections::List<T> point = initialPoint;
            Collections::List<T> currentGradient;
            ComputeGradient(gradient, objective, point, currentGradient);
            T value = objective(point);
            T infinityNorm = InfinityNorm(currentGradient);
            SizeType iteration = 0;
            for (; iteration < maxIterations; ++iteration)
            {
                if (infinityNorm < tolerance)
                {
                    break;
                }
                Matrix<T> hessianMatrix = BuildHessian(objective, gradient, hessian, point);
                // 正定化：对角加 λ（Cholesky 失败时倍增）
                T lambda = ScalarTraits<T>::Zero();
                Matrix<T> direction;
                for (int attempt = 0; attempt < 30; ++attempt)
                {
                    Matrix<T> modified = hessianMatrix;
                    for (SizeType i = 0; i < n; ++i)
                    {
                        modified.At(i, i) = modified.At(i, i) + lambda;
                    }
                    Matrix<T> negated = Matrix<T>::Zero(n, 1);
                    for (SizeType i = 0; i < n; ++i)
                    {
                        negated.At(i, 0) = -currentGradient[i];
                    }
                    Matrix<T> solution;
                    if (modified.TrySolve(negated, solution))
                    {
                        direction = solution;
                        break;
                    }
                    lambda = (lambda == ScalarTraits<T>::Zero())
                                 ? ScalarTraits<T>::FromDouble(1e-6)
                                 : lambda * ScalarTraits<T>::FromDouble(10.0);
                }
                if (direction.RowCount() == 0)
                {
                    break;
                }
                Collections::List<T> directionList;
                directionList.Resize(n);
                for (SizeType i = 0; i < n; ++i)
                {
                    directionList[i] = direction.At(i, 0);
                }
                Collections::List<T> stepped;
                const T alpha = ArmijoLineSearch(objective, point, value, directionList,
                                                 Dot(currentGradient, directionList), stepped);
                if (alpha == ScalarTraits<T>::Zero())
                {
                    break;
                }
                for (SizeType i = 0; i < n; ++i)
                {
                    point[i] = stepped[i];
                }
                value = objective(point);
                ComputeGradient(gradient, objective, point, currentGradient);
                infinityNorm = InfinityNorm(currentGradient);
            }
            result.Point = point;
            result.Value = value;
            result.Iterations = iteration;
            result.Converged = infinityNorm < tolerance;
            return result;
        }

    private:
        /// <summary>梯度计算（解析优先，缺省数值）。</summary>
        static void ComputeGradient(const GradientFunction& gradient,
                                    const ObjectiveFunction& objective,
                                    const Collections::List<T>& point,
                                    Collections::List<T>& output)
        {
            if (gradient)
            {
                gradient(point, output);
            }
            else
            {
                NumericalGradient(objective, point, output);
            }
        }

        /// <summary>Hessian 构建（解析优先，缺省中心差分）。</summary>
        [[nodiscard]] static Matrix<T> BuildHessian(const ObjectiveFunction& objective,
                                                    const GradientFunction& gradient,
                                                    const HessianFunction& hessian,
                                                    const Collections::List<T>& point)
        {
            const SizeType n = point.Count();
            Matrix<T> output = Matrix<T>::Zero(n, n);
            if (hessian)
            {
                hessian(point, output);
                return output;
            }
            const T step = ScalarTraits<T>::FromDouble(1e-4);
            Collections::List<T> probe = point;
            for (SizeType i = 0; i < n; ++i)
            {
                for (SizeType j = i; j < n; ++j)
                {
                    const T hi = step * (ScalarTraits<T>::Abs(point[i]) + ScalarTraits<T>::One());
                    const T savedI = probe[i];
                    const T savedJ = probe[j];
                    if (i == j)
                    {
                        // 对角元：f_ii ≈ [f(+h) - 2f(0) + f(-h)] / h²
                        probe[i] = savedI + hi;
                        const T forward = objective(probe);
                        probe[i] = savedI - hi;
                        const T backward = objective(probe);
                        probe[i] = savedI;
                        const T center = objective(probe);
                        const T second = (forward - ScalarTraits<T>::FromDouble(2.0) * center +
                                          backward) /
                                         (hi * hi);
                        output.At(i, i) = second;
                        continue;
                    }
                    const T hj = step * (ScalarTraits<T>::Abs(point[j]) + ScalarTraits<T>::One());
                    // 非对角元：中心差分二阶导：f_ij ≈ [f(++) - f(+-) - f(-+) + f(--)] / (4 h_i h_j)
                    probe[i] = savedI + hi;
                    probe[j] = savedJ + hj;
                    const T plusPlus = objective(probe);
                    probe[j] = savedJ - hj;
                    const T plusMinus = objective(probe);
                    probe[i] = savedI - hi;
                    const T minusMinus = objective(probe);
                    probe[j] = savedJ + hj;
                    const T minusPlus = objective(probe);
                    probe[i] = savedI;
                    probe[j] = savedJ;
                    const T second = (plusPlus - plusMinus - minusPlus + minusMinus) /
                                     (ScalarTraits<T>::FromDouble(4.0) * hi * hj);
                    output.At(i, j) = second;
                    output.At(j, i) = second;
                }
            }
            return output;
        }

        /// <summary>内积。</summary>
        [[nodiscard]] static T Dot(const Collections::List<T>& left,
                                   const Collections::List<T>& right)
        {
            T sum = ScalarTraits<T>::Zero();
            for (SizeType i = 0; i < left.Count() && i < right.Count(); ++i)
            {
                sum = sum + left[i] * right[i];
            }
            return sum;
        }

        /// <summary>‖v‖∞。</summary>
        [[nodiscard]] static T InfinityNorm(const Collections::List<T>& values)
        {
            T largest = ScalarTraits<T>::Zero();
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                const T magnitude = ScalarTraits<T>::Abs(values[i]);
                if (magnitude > largest)
                {
                    largest = magnitude;
                }
            }
            return largest;
        }

        /// <summary>逐分量取反。</summary>
        static void Negate(Collections::List<T>& values)
        {
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                values[i] = -values[i];
            }
        }
    };
}  // namespace ASL::Mathematics
