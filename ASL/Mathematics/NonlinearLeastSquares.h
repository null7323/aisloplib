#pragma once

// ============================================================================
//  ASL/Mathematics/NonlinearLeastSquares.h
//  非线性最小二乘与一维曲线拟合（Levenberg-Marquardt / 稳健 IRLS / 信息准则）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Mathematics 下已有的「最小二乘」能力都是线性或特定问题的：
//    * NumericalAlgebra::LeastSquares 解的是线性问题 min‖A·x - b‖₂，
//      走正规方程 AᵀA·x = Aᵀb + Cholesky，要求 A 已知且列满秩；
//    * Optimization 只有 GoldenSection / GradientDescent / NelderMead ——
//      一维、固定学习率或单纯形，都不利用「代价是残差平方和」这个结构，
//      对参数尺度极不友好，也难以稳定达到 1e-8 量级的参数精度；
//    * DistributionFitting 是固定分布族（正态/指数/泊松…）的解析 MLE 或矩估计，
//      模型写死在函数体里，不接受任意残差函数；
//    * Spline 是插值（曲线必须过每个点），不是拟合（最小化残差平方和）。
//  非线性最小二乘的核心机制是「每一步用当前雅可比构造一个阻尼步长，并且只在
//  代价下降时接受这一步」；这套阻尼/接受/重试逻辑在上述任何接口里都没有落点，
//  所以单独补一块。
//
//  内容
//  --------------------------------------------------------------------------
//    NonlinearFitResult   —— 通用拟合诊断（收敛、迭代数、代价、梯度范数、消息）
//    LevenbergMarquardt   —— Marquardt 缩放 LM + 中心差分数值雅可比
//    CurveFitter          —— 指数 / 高斯 / Logistic / 幂 / 多项式拟合 + R² / RMSE
//    RobustLoss           —— Huber（线性惩罚）与 Tukey 双权（红降）
//    RobustFitResult      —— 稳健拟合的附加诊断（最终权重、稳健尺度、离群点计数）
//    RobustFitter         —— 迭代重加权最小二乘（IRLS）版 LM
//    ModelSelector        —— AIC / AICc / BIC
//
//  算法
//  --------------------------------------------------------------------------
//    * 目标函数：min F(θ) = ½·Σᵢ rᵢ(θ)²（FinalCost 报告的就是这个量）；
//    * 每轮解 (JᵀJ + λ·diag(JᵀJ))·δ = -Jᵀr。用 diag(JᵀJ) 而不是单位阵，是
//      Marquardt 的缩放：它把每个参数分量按自身灵敏度无量纲化，因此 λ 是
//      「相对量」，对参数量级（0.001 与 1000）不敏感；
//    * λ 初值 1e-3，允许区间 [1e-12, 1e12]：候选点 θ+δ 的代价下降则接受并令
//      λ ← max(λ/10, 1e-12)，否则令 λ ← min(λ·10, 1e12) 并重解同一个系统；
//    * 线性系统优先用 Cholesky（阻尼后的矩阵必然对称正定，O(n³/3)），Cholesky
//      报告非正定就退化为带主元 LU；两者都失败就继续加 λ；
//    * 数值雅可比用中心差分（前向差分的截断误差是 O(h)、中心差分是 O(h²)），
//      步长 hᵢ = ε^(1/3)·max(|θᵢ|, 10⁻³·max(1, ‖θ‖∞))，见 NumericJacobian 的注释；
//    * 收敛判据（三选一即收敛）：
//      (a) 绝对梯度 ‖JᵀWr‖∞ ≤ gradientTolerance；
//      (b) 相对梯度 max_i |g_i| / (‖J_i‖₂·‖r‖_W) ≤ gradientTolerance（MINPACK gtol，
//          尺度无关，兜住残差量级极小的场景，例如稳健拟合把离群点权重压到 0 之后）；
//      (c) 步长 ‖δ‖₂ ≤ stepTolerance·(‖θ‖₂ + stepTolerance)。
//
//  支持范围
//  --------------------------------------------------------------------------
//    * 无约束问题：没有参数上下界、没有等式/不等式约束、没有整数参数；
//    * 残差个数 m 必须 ≥ 参数个数 n（欠定问题请改用带正则的最小二乘）；
//    * 要求 J 列满秩（可辨识）。共线/重复参数、模型对某参数不敏感时，雅可比
//      列秩检查会失败并返回 Converged=false，而不是给出「看起来像答案」的值；
//    * 只处理实数 Float64；不支持复数参数、自动微分、稀疏雅可比；
//    * 一维拟合辅助函数（CurveFitter / RobustFitter::FitRobustCurve）只接受
//      单自变量 x 与单因变量 y，x 可以是乱序的（内部按 x 排序求初值）；
//    * 局部收敛：LM 是局部方法，初值落在错误盆地时只能给出发散/停滞的失败
//      结果；CurveFitter 的启发式初值是为常规单调/单峰数据设计的。
//
//  失败语义
//  --------------------------------------------------------------------------
//    * 全部 public 接口不抛异常（调用方回调本身也不得抛出；回调抛出会直接
//      传播出去，这不是本模块能拦截的）；
//    * 失败返回 Converged=false 的 NonlinearFitResult，Message 里写明原因：
//      空参数、残差含 NaN/Inf、m &lt; n、雅可比列秩亏、阻尼加到上限仍无法
//      降低代价、达到迭代上限等；
//    * 参数只在 Converged=true 时写回入参；失败时入参保持调用前的值，因此
//      调用方绝不会拿到半成品或 NaN；
//    * 奇异 JᵀJ 不会崩溃、不会产生 NaN：秩检查失败或阻尼到上限时直接返回失败。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "Matrix.h"
#include "MatrixDecomposition.h"
#include "NumericalAlgebra.h"
#include "ScalarTraits.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
#include <utility>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>
    /// 非线性最小二乘的拟合结果。Converged 为 false 时只有 Message 有意义，
    /// 其余数值字段反映最后一次尝试时的状态，供诊断使用。
    /// </summary>
    struct NonlinearFitResult
    {
        /// <summary>是否按梯度或步长准则收敛（达到迭代上限时为 false）。</summary>
        bool Converged = false;
        /// <summary>实际执行的 LM 迭代次数（被接受的步数；多项式直接解固定为 1）。</summary>
        Int32 Iterations = 0;
        /// <summary>
        /// 最终代价 ½·Σᵢ rᵢ²；稳健拟合时为加权目标 ½·Σᵢ wᵢ·rᵢ²
        /// （权重全部为 1 时两者重合）。
        /// </summary>
        Float64 FinalCost = 0.0;
        /// <summary>最终点处梯度的无穷范数 ‖Jᵀr‖∞（稳健拟合时为 ‖JᵀWr‖∞）。</summary>
        Float64 GradientNorm = 0.0;
        /// <summary>状态说明：成功时为收敛原因，失败时为失败原因（英文，便于日志检索）。</summary>
        String Message;
    };

    /// <summary>稳健拟合使用的损失函数类型。</summary>
    enum class RobustLoss
    {
        /// <summary>
        /// Huber 损失：标准化残差 |u| ≤ 1 时权重为 1，否则权重按 1/|u| 衰减。
        /// 对离群点是线性惩罚，因此不会被单个极端点彻底拖走，但也不会完全剔除它。
        /// </summary>
        Huber,
        /// <summary>
        /// Tukey 双权（biweight）：|u| &lt; 1 时权重为 (1-u²)²，否则权重为 0。
        /// 红降（redescending）：超出阈值的残差对正规方程没有任何贡献，离群点被
        /// 完全剔除，效率在正态噪声下接近最小二乘。
        /// </summary>
        TukeyBiweight
    };

    /// <summary>
    /// 稳健拟合结果：在 NonlinearFitResult 之上追加 IRLS 的权重与尺度诊断。
    /// </summary>
    struct RobustFitResult
    {
        /// <summary>基础诊断（收敛、迭代数、稳健目标值、加权梯度范数、消息）。</summary>
        NonlinearFitResult Fit;
        /// <summary>最终一轮 IRLS 的权重，长度等于残差个数；离群点接近 0。</summary>
        Collections::List<Float64> Weights;
        /// <summary>最终残差的稳健尺度估计 σ̂ = 1.4826·median(|rᵢ|)（高斯噪声下无偏到 σ）。</summary>
        Float64 RobustScale = 0.0;
        /// <summary>权重小于 0.5 的残差个数，即被判定为离群点的观测数。</summary>
        Int32 OutlierCount = 0;
    };

    namespace NonlinearLeastSquaresDetail
    {
        /// <summary>残差函数：给定参数写入残差向量（输出列表在调用前已被清空）。</summary>
        using ResidualFunction =
            std::function<void(const Collections::List<Float64>&, Collections::List<Float64>&)>;
        /// <summary>雅可比函数：给定参数写入 m×n 矩阵，第 i 行第 j 列是 ∂rᵢ/∂θⱼ。</summary>
        using JacobianFunction =
            std::function<void(const Collections::List<Float64>&, Matrix<Float64>&)>;
        /// <summary>一维模型：给定自变量 x 与参数向量返回预测值 ŷ。</summary>
        using ModelFunction = std::function<Float64(Float64, const Collections::List<Float64>&)>;

        /// <summary>
        /// 中心差分的相对步长系数 ε^(1/3)。中心差分总误差约为
        /// ε·|f|/h + h²·|f'''|/6，两项相等给出 h ≈ ε^(1/3)·|x|（双精度下 6.06e-6）。
        /// </summary>
        inline constexpr Float64 CubeRootEpsilon = 6.0554544523933429e-06;

        /// <summary>判断浮点列表是否全部为有限数（拒绝 NaN 与 ±Inf）。</summary>
        /// <param name="values">待检查的列表。</param>
        /// <returns>全部有限（含空表）返回 true。</returns>
        [[nodiscard]] inline bool AllFinite(const Collections::List<Float64>& values) noexcept
        {
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                if (!std::isfinite(values[i])) { return false; }
            }
            return true;
        }

        /// <summary>判断矩阵元素是否全部为有限数（拒绝 NaN 与 ±Inf）。</summary>
        /// <param name="matrix">待检查的矩阵。</param>
        /// <returns>全部有限（含空矩阵）返回 true。</returns>
        [[nodiscard]] inline bool AllFiniteMatrix(const Matrix<Float64>& matrix) noexcept
        {
            for (SizeType row = 0; row < matrix.RowCount(); ++row)
            {
                for (SizeType column = 0; column < matrix.ColumnCount(); ++column)
                {
                    if (!std::isfinite(matrix(row, column))) { return false; }
                }
            }
            return true;
        }

        /// <summary>构造失败结果。</summary>
        /// <param name="message">失败原因。</param>
        /// <param name="iterations">已执行的迭代数。</param>
        /// <param name="cost">当前代价。</param>
        /// <param name="gradientNorm">当前梯度范数。</param>
        /// <returns>Converged=false 的结果。</returns>
        [[nodiscard]] inline NonlinearFitResult Failure(const char* message, Int32 iterations = 0,
                                                       Float64 cost = 0.0, Float64 gradientNorm = 0.0)
        {
            NonlinearFitResult result;
            result.Message = String(message);
            result.Iterations = iterations;
            result.FinalCost = cost;
            result.GradientNorm = gradientNorm;
            return result;
        }

        /// <summary>构造成功结果（Converged=true）。</summary>
        /// <param name="message">收敛原因。</param>
        /// <param name="iterations">已执行的迭代数。</param>
        /// <param name="cost">最终代价。</param>
        /// <param name="gradientNorm">最终梯度范数。</param>
        /// <returns>Converged=true 的结果。</returns>
        [[nodiscard]] inline NonlinearFitResult Success(const char* message, Int32 iterations,
                                                       Float64 cost, Float64 gradientNorm)
        {
            NonlinearFitResult result = Failure(message, iterations, cost, gradientNorm);
            result.Converged = true;
            return result;
        }

        /// <summary>计算 ½·Σᵢ vᵢ²。</summary>
        /// <param name="values">分量列表。</param>
        /// <returns>平方和的一半。</returns>
        [[nodiscard]] inline Float64 HalfSumOfSquares(const Collections::List<Float64>& values) noexcept
        {
            Float64 sum = 0.0;
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                sum += values[i] * values[i];
            }
            return 0.5 * sum;
        }

        /// <summary>计算加权半平方和 ½·Σᵢ wᵢ·vᵢ²；权重表为空时按全 1 处理。</summary>
        /// <param name="values">分量列表。</param>
        /// <param name="weights">权重列表（长度应与 values 相同，或为空）。</param>
        /// <returns>加权半平方和。</returns>
        [[nodiscard]] inline Float64 WeightedHalfSumOfSquares(const Collections::List<Float64>& values,
                                                              const Collections::List<Float64>& weights) noexcept
        {
            const bool weighted = weights.Count() == values.Count();
            Float64 sum = 0.0;
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                const Float64 weight = weighted ? weights[i] : 1.0;
                sum += weight * values[i] * values[i];
            }
            return 0.5 * sum;
        }

        /// <summary>
        /// 求值残差：先清空输出，再调用回调，最后校验「非空 + 全部有限」。
        /// 回调抛出异常会直接传播，本函数不做 try/catch（契约写在类注释里）。
        /// </summary>
        /// <param name="residual">残差回调。</param>
        /// <param name="point">求值点（参数向量）。</param>
        /// <param name="values">输出：残差向量。</param>
        /// <returns>求值成功且全部有限返回 true。</returns>
        [[nodiscard]] inline bool EvaluateResiduals(const ResidualFunction& residual,
                                                   const Collections::List<Float64>& point,
                                                   Collections::List<Float64>& values)
        {
            if (!residual) { return false; }
            values.Clear();
            residual(point, values);
            if (values.Count() == 0) { return false; }
            return AllFinite(values);
        }

        /// <summary>
        /// 中心差分数值雅可比。第 j 列取
        /// (r(θ + hⱼ·eⱼ) - r(θ - hⱼ·eⱼ)) / (2·hⱼ)。
        /// </summary>
        /// <param name="residual">残差回调。</param>
        /// <param name="point">求值点。</param>
        /// <param name="jacobian">输出：m×n 矩阵，m 由一次基准求值确定。</param>
        /// <param name="relativeStep">相对步长系数；非正值表示使用 ε^(1/3)。</param>
        /// <returns>全部求值成功且有限返回 true。</returns>
        [[nodiscard]] inline bool NumericJacobianCore(const ResidualFunction& residual,
                                                      const Collections::List<Float64>& point,
                                                      Matrix<Float64>& jacobian,
                                                      Float64 relativeStep)
        {
            const SizeType n = point.Count();
            if (n == 0 || !residual || !AllFinite(point)) { return false; }
            Collections::List<Float64> base;
            if (!EvaluateResiduals(residual, point, base)) { return false; }
            const SizeType m = base.Count();

            const Float64 coefficient = relativeStep > 0.0 ? relativeStep : CubeRootEpsilon;
            Float64 parameterScale = 1.0;
            for (SizeType i = 0; i < n; ++i)
            {
                const Float64 magnitude = std::fabs(point[i]);
                if (magnitude > parameterScale) { parameterScale = magnitude; }
            }
            // 步长公式：h_i = ε^(1/3) · max(|θ_i|, 1e-3·max(1, ‖θ‖∞))。
            // 绝对下限 1e-3·尺度是为了让「参数恰好为 0」的分量也有一个既能抵消
            // 舍入噪声（h 太小会让分子被 ε·|r| 淹没）、又不至于把二阶项放大的步长。
            const Float64 floorScale = 1e-3 * parameterScale;

            Matrix<Float64> jacobianOut(m, n, 0.0);
            Collections::List<Float64> probe = point;
            Collections::List<Float64> forwardResiduals;
            Collections::List<Float64> backwardResiduals;
            for (SizeType column = 0; column < n; ++column)
            {
                const Float64 magnitude = std::fabs(point[column]);
                Float64 step = coefficient * (magnitude > floorScale ? magnitude : floorScale);
                if (!(step > 0.0) || !std::isfinite(step)) { return false; }
                const Float64 original = point[column];
                probe[column] = original + step;
                const Float64 forward = probe[column];
                if (!EvaluateResiduals(residual, probe, forwardResiduals)) { return false; }
                if (forwardResiduals.Count() != m) { return false; }
                probe[column] = original - step;
                const Float64 backward = probe[column];
                if (!EvaluateResiduals(residual, probe, backwardResiduals)) { return false; }
                if (backwardResiduals.Count() != m) { return false; }
                const Float64 width = forward - backward;
                if (!(width > 0.0)) { return false; }
                for (SizeType row = 0; row < m; ++row)
                {
                    jacobianOut(row, column) = (forwardResiduals[row] - backwardResiduals[row]) / width;
                }
                probe[column] = original;
            }
            if (!AllFiniteMatrix(jacobianOut)) { return false; }
            jacobian = std::move(jacobianOut);
            return true;
        }

        /// <summary>
        /// 计算 JᵀWJ（权重为空或长度不匹配时 W = I）。只填上三角再对称复制，
        /// 保证结果严格对称（Cholesky 的对称性检查按 1e-10 绝对容差判定）。
        /// </summary>
        /// <param name="jacobian">雅可比矩阵（m×n）。</param>
        /// <param name="weights">权重（长度 m 或为空）。</param>
        /// <returns>n×n 的法方程矩阵。</returns>
        [[nodiscard]] inline Matrix<Float64> WeightedNormalMatrix(const Matrix<Float64>& jacobian,
                                                                  const Collections::List<Float64>& weights)
        {
            const SizeType m = jacobian.RowCount();
            const SizeType n = jacobian.ColumnCount();
            Matrix<Float64> normal(n, n, 0.0);
            const bool weighted = weights.Count() == m;
            for (SizeType row = 0; row < m; ++row)
            {
                const Float64 weight = weighted ? weights[row] : 1.0;
                if (!(weight > 0.0)) { continue; }
                for (SizeType a = 0; a < n; ++a)
                {
                    const Float64 left = jacobian(row, a);
                    if (left == 0.0) { continue; }
                    const Float64 scaled = weight * left;
                    for (SizeType b = a; b < n; ++b)
                    {
                        normal(a, b) += scaled * jacobian(row, b);
                    }
                }
            }
            for (SizeType a = 0; a < n; ++a)
            {
                for (SizeType b = a + 1; b < n; ++b)
                {
                    normal(b, a) = normal(a, b);
                }
            }
            return normal;
        }

        /// <summary>计算加权梯度 g = JᵀWr（权重为空时 W = I）。</summary>
        /// <param name="jacobian">雅可比矩阵（m×n）。</param>
        /// <param name="residuals">残差向量（长度 m）。</param>
        /// <param name="weights">权重（长度 m 或为空）。</param>
        /// <param name="gradient">输出：长度 n 的梯度。</param>
        inline void WeightedGradient(const Matrix<Float64>& jacobian,
                                     const Collections::List<Float64>& residuals,
                                     const Collections::List<Float64>& weights,
                                     Collections::List<Float64>& gradient)
        {
            const SizeType m = jacobian.RowCount();
            const SizeType n = jacobian.ColumnCount();
            gradient.Resize(n);
            for (SizeType i = 0; i < n; ++i) { gradient[i] = 0.0; }
            const bool weighted = weights.Count() == m;
            for (SizeType row = 0; row < m; ++row)
            {
                const Float64 weight = weighted ? weights[row] : 1.0;
                if (!(weight > 0.0)) { continue; }
                const Float64 scaled = weight * residuals[row];
                if (scaled == 0.0) { continue; }
                for (SizeType column = 0; column < n; ++column)
                {
                    gradient[column] += jacobian(row, column) * scaled;
                }
            }
        }

        /// <summary>无穷范数 ‖v‖∞。</summary>
        /// <param name="values">分量列表。</param>
        /// <returns>最大绝对值（空表返回 0）。</returns>
        [[nodiscard]] inline Float64 InfinityNorm(const Collections::List<Float64>& values) noexcept
        {
            Float64 maximum = 0.0;
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                const Float64 magnitude = std::fabs(values[i]);
                if (magnitude > maximum) { maximum = magnitude; }
            }
            return maximum;
        }

        /// <summary>
        /// 尺度无关的梯度判据（对应 MINPACK 的 gtol）：取
        /// max_i |g_i| / (‖J_i‖₂·‖r‖₂)，其中 J_i 是 J 的第 i 列。
        /// 分母是「单参数变化沿该列方向能把残差改变多少」的上界，
        /// 因此结果无量纲：残差整体放大或缩小一个常数不改变判据值。
        /// 分母为 0（该列全零或残差全零）时该分量视为已收敛。
        /// </summary>
        /// <param name="jacobian">雅可比矩阵（m×n）。</param>
        /// <param name="residuals">残差向量（长度 m）。</param>
        /// <param name="weights">权重（长度 m 或为空）。</param>
        /// <param name="gradient">加权梯度 JᵀWr（长度 n）。</param>
        /// <returns>最大相对梯度分量（有限值；空输入返回 0）。</returns>
        [[nodiscard]] inline Float64 RelativeGradientNorm(const Matrix<Float64>& jacobian,
                                                          const Collections::List<Float64>& residuals,
                                                          const Collections::List<Float64>& weights,
                                                          const Collections::List<Float64>& gradient)
        {
            const SizeType m = jacobian.RowCount();
            const SizeType n = jacobian.ColumnCount();
            if (n == 0 || m == 0 || gradient.Count() != n || residuals.Count() != m) { return 0.0; }
            const bool weighted = weights.Count() == m;
            Float64 residualNorm = 0.0;
            for (SizeType row = 0; row < m; ++row)
            {
                const Float64 weight = weighted ? weights[row] : 1.0;
                residualNorm += weight * residuals[row] * residuals[row];
            }
            residualNorm = std::sqrt(residualNorm);
            if (!(residualNorm > 0.0)) { return 0.0; }
            Float64 maximum = 0.0;
            for (SizeType column = 0; column < n; ++column)
            {
                Float64 columnNorm = 0.0;
                for (SizeType row = 0; row < m; ++row)
                {
                    const Float64 value = jacobian(row, column);
                    columnNorm += value * value;
                }
                columnNorm = std::sqrt(columnNorm);
                const Float64 denominator = columnNorm * residualNorm;
                if (!(denominator > 0.0)) { continue; }
                const Float64 relative = std::fabs(gradient[column]) / denominator;
                if (relative > maximum) { maximum = relative; }
            }
            return maximum;
        }

        /// <summary>欧几里得范数 ‖v‖₂。</summary>
        /// <param name="values">分量列表。</param>
        /// <returns>2-范数（空表返回 0）。</returns>
        [[nodiscard]] inline Float64 EuclideanNorm(const Collections::List<Float64>& values) noexcept
        {
            Float64 sum = 0.0;
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                sum += values[i] * values[i];
            }
            return std::sqrt(sum);
        }

        /// <summary>
        /// 解阻尼后的法方程 (JᵀJ + λ·diag)·δ = -g。
        /// 先试 Cholesky（阻尼项保证对称正定），非正定再退回带主元 LU，
        /// 两者都失败返回 false（调用方据此加大 λ）。
        /// </summary>
        /// <param name="normal">法方程矩阵 JᵀJ。</param>
        /// <param name="diagonal">Marquardt 缩放向量（长度 n，逐元素为正）。</param>
        /// <param name="lambda">阻尼因子 λ。</param>
        /// <param name="gradient">梯度 Jᵀr。</param>
        /// <param name="step">输出：步长 δ（长度 n）。</param>
        /// <returns>求解成功且结果有限返回 true。</returns>
        [[nodiscard]] inline bool SolveDampedSystem(const Matrix<Float64>& normal,
                                                    const Collections::List<Float64>& diagonal,
                                                    Float64 lambda,
                                                    const Collections::List<Float64>& gradient,
                                                    Collections::List<Float64>& step)
        {
            const SizeType n = normal.RowCount();
            if (n == 0 || diagonal.Count() != n || gradient.Count() != n) { return false; }
            Matrix<Float64> damped = normal;
            for (SizeType i = 0; i < n; ++i)
            {
                damped(i, i) += lambda * diagonal[i];
                if (!std::isfinite(damped(i, i))) { return false; }
            }
            Matrix<Float64> rightHandSide(n, 1, 0.0);
            for (SizeType i = 0; i < n; ++i)
            {
                rightHandSide(i, 0) = -gradient[i];
            }

            CholeskyResult<Float64> cholesky;
            if (MatrixDecomposition<Float64>::TryCholesky(damped, cholesky) && cholesky.Success)
            {
                const Matrix<Float64>& lower = cholesky.Lower;
                Collections::List<Float64> intermediate;
                intermediate.Resize(n);
                bool ok = true;
                for (SizeType row = 0; row < n && ok; ++row)
                {
                    Float64 value = rightHandSide(row, 0);
                    for (SizeType column = 0; column < row; ++column)
                    {
                        value -= lower(row, column) * intermediate[column];
                    }
                    const Float64 pivot = lower(row, row);
                    if (!(std::fabs(pivot) > 0.0)) { ok = false; break; }
                    intermediate[row] = value / pivot;
                }
                if (ok)
                {
                    step.Resize(n);
                    for (SizeType index = n; index > 0 && ok; --index)
                    {
                        const SizeType row = index - 1;
                        Float64 value = intermediate[row];
                        for (SizeType column = row + 1; column < n; ++column)
                        {
                            value -= lower(column, row) * step[column];
                        }
                        const Float64 pivot = lower(row, row);
                        if (!(std::fabs(pivot) > 0.0)) { ok = false; break; }
                        step[row] = value / pivot;
                    }
                    if (ok)
                    {
                        for (SizeType i = 0; i < n; ++i)
                        {
                            if (!std::isfinite(step[i])) { ok = false; break; }
                        }
                    }
                    if (ok) { return true; }
                }
            }

            Matrix<Float64> solution;
            if (!damped.TrySolve(rightHandSide, solution)) { return false; }
            step.Resize(n);
            for (SizeType i = 0; i < n; ++i)
            {
                step[i] = solution(i, 0);
                if (!std::isfinite(step[i])) { return false; }
            }
            return true;
        }

        /// <summary>
        /// 由当前残差计算 IRLS 权重。阈值 c 取 max(huberDelta, σ̂)，其中
        /// σ̂ = 1.4826·median(|rᵢ|)；这一步让早期「残差整体很大」的迭代不会把
        /// 全部权重打成 0，收敛到噪声量级后阈值固定为调用方给的 huberDelta。
        /// </summary>
        /// <param name="residuals">当前残差。</param>
        /// <param name="loss">损失类型。</param>
        /// <param name="delta">调用方给定的绝对阈值（必须为正）。</param>
        /// <param name="weights">输出：长度等于残差个数的权重。</param>
        /// <param name="scale">输出：稳健尺度 σ̂。</param>
        /// <param name="outlierCount">输出：权重低于 0.5 的个数。</param>
        /// <returns>成功返回 true；delta 非正或残差为空返回 false。</returns>
        [[nodiscard]] inline bool ComputeRobustWeights(const Collections::List<Float64>& residuals,
                                                       RobustLoss loss,
                                                       Float64 delta,
                                                       Collections::List<Float64>& weights,
                                                       Float64& scale,
                                                       Int32& outlierCount)
        {
            const SizeType m = residuals.Count();
            if (m == 0 || !(delta > 0.0) || !std::isfinite(delta)) { return false; }
            std::vector<Float64> magnitudes(m);
            for (SizeType i = 0; i < m; ++i)
            {
                magnitudes[i] = std::fabs(residuals[i]);
                if (!std::isfinite(magnitudes[i])) { return false; }
            }
            std::sort(magnitudes.begin(), magnitudes.end());
            const SizeType middle = m / 2;
            const Float64 median = (m % 2 == 1)
                                       ? magnitudes[middle]
                                       : 0.5 * (magnitudes[middle - 1] + magnitudes[middle]);
            scale = 1.4826 * median;
            const Float64 threshold = scale > delta ? scale : delta;
            weights.Resize(m);
            outlierCount = 0;
            for (SizeType i = 0; i < m; ++i)
            {
                const Float64 standardized = residuals[i] / threshold;
                Float64 weight = 1.0;
                if (loss == RobustLoss::Huber)
                {
                    const Float64 magnitude = std::fabs(standardized);
                    weight = magnitude <= 1.0 ? 1.0 : 1.0 / magnitude;
                }
                else
                {
                    if (!(std::fabs(standardized) < 1.0))
                    {
                        weight = 0.0;
                    }
                    else
                    {
                        const Float64 square = standardized * standardized;
                        const Float64 complement = 1.0 - square;
                        weight = complement * complement;
                    }
                }
                weights[i] = weight;
                if (weight < 0.5) { ++outlierCount; }
            }
            return true;
        }

        /// <summary>LM / IRLS 的全部可调参数，集中在一处便于逐项说明。</summary>
        struct SolverOptions
        {
            /// <summary>迭代上限（被接受的步数）。</summary>
            Int32 MaxIterations = 200;
            /// <summary>梯度准则：‖JᵀWr‖∞ 小于该值时判定收敛。</summary>
            Float64 GradientTolerance = 1e-12;
            /// <summary>步长准则：‖δ‖₂ ≤ 该值·(‖θ‖₂ + 该值) 时判定收敛。</summary>
            Float64 StepTolerance = 1e-12;
            /// <summary>λ 初值（Marquardt 缩放下的相对量）。</summary>
            Float64 InitialLambda = 1e-3;
            /// <summary>每次拒绝的 λ 放大倍数。</summary>
            Float64 LambdaIncrease = 10.0;
            /// <summary>每次接受的 λ 缩小倍数。</summary>
            Float64 LambdaDecrease = 10.0;
            /// <summary>λ 下界。</summary>
            Float64 LambdaMinimum = 1e-12;
            /// <summary>λ 上界；越过仍无法下降即判定停滞失败。</summary>
            Float64 LambdaMaximum = 1e12;
            /// <summary>同一步内最多重试的阻尼次数。</summary>
            Int32 MaxDampingRetries = 64;
            /// <summary>数值雅可比的相对步长系数；非正值表示使用 ε^(1/3)。</summary>
            Float64 FiniteDifferenceStep = 0.0;
            /// <summary>是否启用 IRLS 重加权。</summary>
            bool RobustEnabled = false;
            /// <summary>稳健损失类型（RobustEnabled 为 false 时忽略）。</summary>
            RobustLoss Loss = RobustLoss::TukeyBiweight;
            /// <summary>稳健阈值（残差单位，必须为正）。</summary>
            Float64 RobustDelta = 4.685;
        };

        /// <summary>稳健拟合的附加输出（由 SolveCore 在启用重加权时填写）。</summary>
        struct RobustDiagnostics
        {
            /// <summary>最终权重。</summary>
            Collections::List<Float64> Weights;
            /// <summary>最终稳健尺度。</summary>
            Float64 Scale = 0.0;
            /// <summary>离群点个数。</summary>
            Int32 OutlierCount = 0;
        };

        /// <summary>
        /// Levenberg-Marquardt 主循环（同时承担 IRLS 重加权）。
        /// 参数只在该函数返回 Converged=true 时写回，其余分支保证入参不变。
        /// </summary>
        /// <param name="parameters">入参为初值，成功时被最终参数覆盖。</param>
        /// <param name="residual">残差回调。</param>
        /// <param name="jacobian">解析雅可比回调；为空时用中心差分数值雅可比。</param>
        /// <param name="options">求解选项。</param>
        /// <param name="diagnostics">稳健诊断输出；为空表示不需要。</param>
        /// <returns>拟合结果。</returns>
        [[nodiscard]] inline NonlinearFitResult SolveCore(Collections::List<Float64>& parameters,
                                                          const ResidualFunction& residual,
                                                          const JacobianFunction& jacobian,
                                                          const SolverOptions& options,
                                                          RobustDiagnostics* diagnostics)
        {
            const SizeType n = parameters.Count();
            if (n == 0) { return Failure("Empty parameter vector"); }
            if (!residual) { return Failure("Residual callback is empty"); }
            if (!AllFinite(parameters)) { return Failure("Initial parameters contain NaN or infinity"); }
            if (options.RobustEnabled && (!(options.RobustDelta > 0.0) ||
                                          !std::isfinite(options.RobustDelta)))
            {
                return Failure("Robust delta must be a positive finite number");
            }

            Collections::List<Float64> current = parameters;
            Collections::List<Float64> residuals;
            if (!EvaluateResiduals(residual, current, residuals))
            {
                return Failure("Residual evaluation at the initial point failed or produced NaN/infinity");
            }
            const SizeType m = residuals.Count();
            if (m < n)
            {
                return Failure("Residual count is smaller than the parameter count");
            }

            const Int32 maxIterations = options.MaxIterations > 0 ? options.MaxIterations : 1;
            const Float64 lambdaMinimum = options.LambdaMinimum > 0.0 ? options.LambdaMinimum : 1e-12;
            const Float64 lambdaMaximum = options.LambdaMaximum > lambdaMinimum
                                              ? options.LambdaMaximum
                                              : lambdaMinimum * 1e12;
            const Float64 lambdaIncrease = options.LambdaIncrease > 1.0 ? options.LambdaIncrease : 2.0;
            const Float64 lambdaDecrease = options.LambdaDecrease > 1.0 ? options.LambdaDecrease : 2.0;
            const Int32 maxRetries = options.MaxDampingRetries > 0 ? options.MaxDampingRetries : 32;

            Collections::List<Float64> weights;
            Float64 robustScale = 0.0;
            Int32 outlierCount = 0;
            if (options.RobustEnabled)
            {
                if (!ComputeRobustWeights(residuals, options.Loss, options.RobustDelta,
                                          weights, robustScale, outlierCount))
                {
                    return Failure("Robust weight computation failed");
                }
                SizeType positive = 0;
                for (SizeType i = 0; i < weights.Count(); ++i)
                {
                    if (weights[i] > 0.0) { ++positive; }
                }
                // 有效样本不足以支撑 n 个参数时退回全 1 权重（否则 JᵀWJ 必然奇异）。
                if (positive < n + static_cast<SizeType>(1))
                {
                    weights.Clear();
                }
            }

            Float64 cost = WeightedHalfSumOfSquares(residuals, weights);
            if (!std::isfinite(cost))
            {
                return Failure("Initial cost is not finite");
            }

            Matrix<Float64> jacobianMatrix;
            Collections::List<Float64> gradient;
            Collections::List<Float64> diagonal;
            Collections::List<Float64> step;
            Collections::List<Float64> candidate;
            Collections::List<Float64> candidateResiduals;

            Float64 lambda = options.InitialLambda;
            if (!(lambda > 0.0) || !std::isfinite(lambda)) { lambda = 1e-3; }
            lambda = std::min(std::max(lambda, lambdaMinimum), lambdaMaximum);

            Int32 iterations = 0;
            Float64 gradientNorm = 0.0;

            while (true)
            {
                if (jacobian)
                {
                    jacobianMatrix = Matrix<Float64>(m, n, 0.0);
                    jacobian(current, jacobianMatrix);
                    if (jacobianMatrix.RowCount() != m || jacobianMatrix.ColumnCount() != n)
                    {
                        return Failure("Analytic Jacobian has the wrong shape", iterations, cost, gradientNorm);
                    }
                }
                else if (!NumericJacobianCore(residual, current, jacobianMatrix,
                                              options.FiniteDifferenceStep))
                {
                    return Failure("Numeric Jacobian evaluation failed", iterations, cost, gradientNorm);
                }
                if (!AllFiniteMatrix(jacobianMatrix))
                {
                    return Failure("Jacobian contains NaN or infinity", iterations, cost, gradientNorm);
                }
                if (jacobianMatrix.Rank() < n)
                {
                    return Failure("Jacobian is rank deficient; parameters are not identifiable",
                                   iterations, cost, gradientNorm);
                }

                if (options.RobustEnabled)
                {
                    Float64 currentScale = 0.0;
                    Int32 currentOutliers = 0;
                    Collections::List<Float64> currentWeights;
                    if (!ComputeRobustWeights(residuals, options.Loss, options.RobustDelta,
                                              currentWeights, currentScale, currentOutliers))
                    {
                        return Failure("Robust weight computation failed", iterations, cost, gradientNorm);
                    }
                    SizeType positive = 0;
                    for (SizeType i = 0; i < currentWeights.Count(); ++i)
                    {
                        if (currentWeights[i] > 0.0) { ++positive; }
                    }
                    if (positive >= n + static_cast<SizeType>(1))
                    {
                        weights = std::move(currentWeights);
                        robustScale = currentScale;
                        outlierCount = currentOutliers;
                    }
                    else
                    {
                        weights.Clear();
                    }
                }

                WeightedGradient(jacobianMatrix, residuals, weights, gradient);
                gradientNorm = InfinityNorm(gradient);
                const Float64 relativeGradient = RelativeGradientNorm(jacobianMatrix, residuals,
                                                                      weights, gradient);
                cost = WeightedHalfSumOfSquares(residuals, weights);
                if (!std::isfinite(cost) || !std::isfinite(gradientNorm) ||
                    !std::isfinite(relativeGradient))
                {
                    return Failure("Cost or gradient is not finite", iterations, cost, gradientNorm);
                }
                // 两个梯度判据取「或」：绝对判据管参数与残差都为 O(1) 的常规问题；
                // 相对判据 |g_i| / (‖J_i‖₂·‖r‖₂) 是尺度无关的（MINPACK 的 gtol），
                // 用来兜住残差量级极小的场景 —— 例如稳健拟合把离群点权重压到 0 后，
                // 绝对梯度只剩 1e-9 量级，但对问题自身的尺度来说已经是最优。
                if (gradientNorm <= options.GradientTolerance ||
                    relativeGradient <= options.GradientTolerance)
                {
                    NonlinearFitResult converged =
                        Success("Converged: gradient norm tolerance reached", iterations, cost,
                                gradientNorm);
                    parameters = current;
                    if (diagnostics != nullptr)
                    {
                        diagnostics->Weights = weights;
                        diagnostics->Scale = robustScale;
                        diagnostics->OutlierCount = outlierCount;
                    }
                    return converged;
                }

                const Matrix<Float64> normal = WeightedNormalMatrix(jacobianMatrix, weights);
                diagonal.Resize(n);
                Float64 diagonalMaximum = 0.0;
                for (SizeType i = 0; i < n; ++i)
                {
                    const Float64 value = normal(i, i);
                    diagonal[i] = value > 0.0 ? value : 0.0;
                    if (diagonal[i] > diagonalMaximum) { diagonalMaximum = diagonal[i]; }
                }
                // 对角元为 0 的分量（该参数在当前点不灵敏）用最大对角元填充，
                // 避免阻尼项退化成 0 而让系统奇异。
                const Float64 diagonalFloor = diagonalMaximum > 0.0 ? diagonalMaximum : 1.0;
                for (SizeType i = 0; i < n; ++i)
                {
                    if (!(diagonal[i] > 0.0)) { diagonal[i] = diagonalFloor; }
                }

                bool accepted = false;
                Int32 retries = 0;
                for (; retries < maxRetries; ++retries)
                {
                    if (!SolveDampedSystem(normal, diagonal, lambda, gradient, step))
                    {
                        lambda *= lambdaIncrease;
                        if (lambda > lambdaMaximum) { break; }
                        continue;
                    }
                    candidate.Resize(n);
                    for (SizeType i = 0; i < n; ++i)
                    {
                        candidate[i] = current[i] + step[i];
                    }
                    if (!AllFinite(candidate))
                    {
                        lambda *= lambdaIncrease;
                        if (lambda > lambdaMaximum) { break; }
                        continue;
                    }
                    if (!EvaluateResiduals(residual, candidate, candidateResiduals) ||
                        candidateResiduals.Count() != m)
                    {
                        lambda *= lambdaIncrease;
                        if (lambda > lambdaMaximum) { break; }
                        continue;
                    }
                    const Float64 candidateCost = WeightedHalfSumOfSquares(candidateResiduals, weights);
                    if (std::isfinite(candidateCost) && candidateCost < cost)
                    {
                        accepted = true;
                        break;
                    }
                    lambda *= lambdaIncrease;
                    if (lambda > lambdaMaximum) { break; }
                }

                if (!accepted)
                {
                    NonlinearFitResult failure =
                        Failure("Damping reached its upper bound without lowering the cost",
                                iterations, cost, gradientNorm);
                    if (diagnostics != nullptr)
                    {
                        diagnostics->Weights = weights;
                        diagnostics->Scale = robustScale;
                        diagnostics->OutlierCount = outlierCount;
                    }
                    return failure;
                }

                const Float64 newCost = WeightedHalfSumOfSquares(candidateResiduals, weights);
                const Float64 stepNorm = EuclideanNorm(step);
                const Float64 parameterNorm = EuclideanNorm(candidate);
                current = std::move(candidate);
                residuals = std::move(candidateResiduals);
                cost = newCost;
                ++iterations;
                lambda = lambda / lambdaDecrease;
                if (lambda < lambdaMinimum) { lambda = lambdaMinimum; }
                if (stepNorm <= options.StepTolerance * (parameterNorm + options.StepTolerance))
                {
                    NonlinearFitResult converged =
                        Success("Converged: step size tolerance reached", iterations, cost,
                                gradientNorm);
                    parameters = current;
                    if (diagnostics != nullptr)
                    {
                        diagnostics->Weights = weights;
                        diagnostics->Scale = robustScale;
                        diagnostics->OutlierCount = outlierCount;
                    }
                    return converged;
                }
                if (iterations >= maxIterations)
                {
                    NonlinearFitResult exhausted =
                        Failure("Iteration limit reached before convergence",
                                iterations, cost, gradientNorm);
                    if (diagnostics != nullptr)
                    {
                        diagnostics->Weights = weights;
                        diagnostics->Scale = robustScale;
                        diagnostics->OutlierCount = outlierCount;
                    }
                    return exhausted;
                }
            }
        }

        /// <summary>
        /// 一维数据拟合：把 y - model(x; θ) 包装成残差函数后交给 SolveCore。
        /// x、y 长度必须一致且非空，x 允许乱序（初值阶段会排序）。
        /// </summary>
        /// <param name="x">自变量样本。</param>
        /// <param name="y">观测值样本。</param>
        /// <param name="model">模型回调。</param>
        /// <param name="parameters">入参初值，成功时写回最终参数。</param>
        /// <param name="options">求解选项。</param>
        /// <param name="diagnostics">稳健诊断输出，可为空。</param>
        /// <returns>拟合结果。</returns>
        [[nodiscard]] inline NonlinearFitResult FitDataModel(const Collections::List<Float64>& x,
                                                            const Collections::List<Float64>& y,
                                                            const ModelFunction& model,
                                                            Collections::List<Float64>& parameters,
                                                            const SolverOptions& options,
                                                            RobustDiagnostics* diagnostics)
        {
            const SizeType count = x.Count();
            if (count == 0) { return Failure("Sample vector is empty"); }
            if (count != y.Count()) { return Failure("x and y must have the same length"); }
            if (!AllFinite(x) || !AllFinite(y)) { return Failure("Samples contain NaN or infinity"); }
            if (!model) { return Failure("Model callback is empty"); }
            const ResidualFunction residual =
                [&x, &y, &model, count](const Collections::List<Float64>& point,
                                        Collections::List<Float64>& values)
            {
                values.Resize(count);
                for (SizeType i = 0; i < count; ++i)
                {
                    values[i] = y[i] - model(x[i], point);
                }
            };
            return SolveCore(parameters, residual, JacobianFunction(), options, diagnostics);
        }

        /// <summary>按 x 升序返回下标序列（用 std::sort，稳定处理乱序输入）。</summary>
        /// <param name="x">自变量样本。</param>
        /// <returns>升序下标。</returns>
        [[nodiscard]] inline std::vector<SizeType> SortedIndices(const Collections::List<Float64>& x)
        {
            std::vector<SizeType> indices(x.Count());
            for (SizeType i = 0; i < x.Count(); ++i) { indices[i] = i; }
            std::sort(indices.begin(), indices.end(),
                      [&x](SizeType left, SizeType right) { return x[left] < x[right]; });
            return indices;
        }

        /// <summary>升序样本在给定水平上的首次穿越点（线性插值）。</summary>
        /// <param name="sortedXs">升序自变量。</param>
        /// <param name="sortedYs">对应的观测值。</param>
        /// <param name="level">目标水平。</param>
        /// <param name="found">输出：是否找到穿越。</param>
        /// <returns>穿越处的 x；未找到时返回 sortedXs 的中点。</returns>
        [[nodiscard]] inline Float64 CrossingPoint(const std::vector<Float64>& sortedXs,
                                                   const std::vector<Float64>& sortedYs,
                                                   Float64 level,
                                                   bool& found) noexcept
        {
            found = false;
            const SizeType count = sortedXs.size();
            if (count == 0) { return 0.0; }
            if (count == 1 || sortedYs.size() != count) { return sortedXs[0]; }
            for (SizeType i = 0; i + 1 < count; ++i)
            {
                const Float64 left = sortedYs[i] - level;
                const Float64 right = sortedYs[i + 1] - level;
                if (left == 0.0)
                {
                    found = true;
                    return sortedXs[i];
                }
                if ((left < 0.0 && right > 0.0) || (left > 0.0 && right < 0.0))
                {
                    const Float64 weight = left / (left - right);
                    found = true;
                    return sortedXs[i] + weight * (sortedXs[i + 1] - sortedXs[i]);
                }
            }
            if (sortedYs[count - 1] - level == 0.0)
            {
                found = true;
                return sortedXs[count - 1];
            }
            return sortedXs[count / 2];
        }

        /// <summary>
        /// 指数模型 y = a·exp(b·x) + c 的初值：先假设 a &gt; 0（此时 c 必须小于
        /// min(y)，取 c = min(y) - 0.25·(max-min)），对 ln(y - c) 做关于 x 的
        /// 线性最小二乘得到 ln|a| 与 b；再用 a &lt; 0（c 取 max(y) + 0.25·range）
        /// 做同一套计算，最后选对数域残差更小的那个假设。
        /// </summary>
        /// <param name="x">自变量样本。</param>
        /// <param name="y">观测值样本。</param>
        /// <param name="guess">输出：长度 3 的初值 [a, b, c]。</param>
        /// <returns>成功构造初值返回 true。</returns>
        [[nodiscard]] inline bool ExponentialGuess(const Collections::List<Float64>& x,
                                                   const Collections::List<Float64>& y,
                                                   Collections::List<Float64>& guess)
        {
            const SizeType count = x.Count();
            if (count < 3 || y.Count() != count) { return false; }
            Float64 minimum = y[0];
            Float64 maximum = y[0];
            for (SizeType i = 0; i < count; ++i)
            {
                if (y[i] < minimum) { minimum = y[i]; }
                if (y[i] > maximum) { maximum = y[i]; }
            }
            const Float64 range = maximum - minimum;
            if (!(range > 0.0)) { return false; }

            Float64 bestResidual = std::numeric_limits<Float64>::infinity();
            Float64 bestA = 0.0;
            Float64 bestB = 0.0;
            Float64 bestC = 0.0;
            for (int phase = 0; phase < 2; ++phase)
            {
                const bool positive = phase == 0;
                const Float64 offset = positive ? minimum - 0.25 * range : maximum + 0.25 * range;
                Matrix<Float64> design(count, 2, 0.0);
                Matrix<Float64> targets(count, 1, 0.0);
                bool usable = true;
                for (SizeType i = 0; i < count; ++i)
                {
                    const Float64 shifted = positive ? y[i] - offset : offset - y[i];
                    if (!(shifted > 0.0) || !std::isfinite(shifted))
                    {
                        usable = false;
                        break;
                    }
                    design(i, 0) = 1.0;
                    design(i, 1) = x[i];
                    targets(i, 0) = std::log(shifted);
                }
                if (!usable) { continue; }
                const LeastSquaresResult<Float64> fit =
                    NumericalAlgebra<Float64>::LeastSquares(design, targets);
                if (!fit.Success) { continue; }
                const Float64 intercept = fit.Solution(0, 0);
                const Float64 slope = fit.Solution(1, 0);
                if (!std::isfinite(intercept) || !std::isfinite(slope)) { continue; }
                Float64 residual = 0.0;
                for (SizeType i = 0; i < count; ++i)
                {
                    const Float64 predicted = intercept + slope * x[i];
                    const Float64 difference = targets(i, 0) - predicted;
                    residual += difference * difference;
                }
                residual /= static_cast<Float64>(count);
                if (residual < bestResidual)
                {
                    bestResidual = residual;
                    bestA = (positive ? 1.0 : -1.0) * std::exp(intercept);
                    bestB = slope;
                    bestC = offset;
                }
            }
            if (!std::isfinite(bestResidual)) { return false; }
            if (!(std::fabs(bestB) > 0.0)) { bestB = 1.0 / range; }
            guess.Resize(3);
            guess[0] = bestA;
            guess[1] = bestB;
            guess[2] = bestC;
            return true;
        }

        /// <summary>
        /// 高斯模型 y = offset + A·exp(-(x-μ)²/(2σ²)) 的初值：
        /// offset 取最小的 20% 样本均值，A = max(y) - offset，μ 取
        /// 「y - 半高」为权重的质心，σ 由半高全宽给出（σ = FWHM/2.3548）。
        /// </summary>
        /// <param name="x">自变量样本。</param>
        /// <param name="y">观测值样本。</param>
        /// <param name="guess">输出：长度 4 的初值 [A, μ, σ, offset]。</param>
        /// <returns>成功构造初值返回 true。</returns>
        [[nodiscard]] inline bool GaussianGuess(const Collections::List<Float64>& x,
                                                const Collections::List<Float64>& y,
                                                Collections::List<Float64>& guess)
        {
            const SizeType count = x.Count();
            if (count < 4 || y.Count() != count) { return false; }
            std::vector<Float64> sortedY(count);
            for (SizeType i = 0; i < count; ++i) { sortedY[i] = y[i]; }
            std::sort(sortedY.begin(), sortedY.end());

            const SizeType tail = count >= 5 ? count / 5 : 1;
            Float64 offset = 0.0;
            for (SizeType i = 0; i < tail; ++i) { offset += sortedY[i]; }
            offset /= static_cast<Float64>(tail);

            Float64 maximum = y[0];
            for (SizeType i = 1; i < count; ++i)
            {
                if (y[i] > maximum) { maximum = y[i]; }
            }
            const Float64 amplitude = maximum - offset;
            if (!(amplitude > 0.0)) { return false; }

            const Float64 halfLevel = offset + 0.5 * amplitude;
            Float64 weightSum = 0.0;
            Float64 weightedX = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Float64 weight = y[i] - halfLevel;
                if (weight > 0.0)
                {
                    weightSum += weight;
                    weightedX += weight * x[i];
                }
            }
            Float64 mean = 0.0;
            if (weightSum > 0.0)
            {
                mean = weightedX / weightSum;
            }
            else
            {
                SizeType index = 0;
                for (SizeType i = 1; i < count; ++i)
                {
                    if (y[i] > y[index]) { index = i; }
                }
                mean = x[index];
            }

            const std::vector<SizeType> order = SortedIndices(x);
            std::vector<Float64> sortedXs(count);
            std::vector<Float64> sortedYs(count);
            for (SizeType i = 0; i < count; ++i)
            {
                sortedXs[i] = x[order[i]];
                sortedYs[i] = y[order[i]];
            }
            bool leftFound = false;
            bool rightFound = false;
            const Float64 left = CrossingPoint(sortedXs, sortedYs, halfLevel, leftFound);
            Float64 right = left;
            if (leftFound)
            {
                // 从右侧反向查找同一个水平，避免只找到左半支。
                std::vector<Float64> reversedXs(sortedXs.rbegin(), sortedXs.rend());
                std::vector<Float64> reversedYs(sortedYs.rbegin(), sortedYs.rend());
                right = CrossingPoint(reversedXs, reversedYs, halfLevel, rightFound);
            }
            Float64 sigma = 0.0;
            if (leftFound && rightFound)
            {
                sigma = std::fabs(right - left) / 2.3548200450309493;
            }
            if (!(sigma > 0.0) || !std::isfinite(sigma))
            {
                // 退化情形：用二阶矩估计（截断高斯会低估 σ，仅作保底）。
                Float64 momentSum = 0.0;
                Float64 momentWeight = 0.0;
                for (SizeType i = 0; i < count; ++i)
                {
                    const Float64 weight = y[i] - offset;
                    if (weight > 0.0)
                    {
                        const Float64 delta = x[i] - mean;
                        momentWeight += weight;
                        momentSum += weight * delta * delta;
                    }
                }
                if (momentWeight > 0.0)
                {
                    sigma = std::sqrt(momentSum / momentWeight);
                }
            }
            if (!(sigma > 0.0) || !std::isfinite(sigma))
            {
                sigma = std::fabs(sortedXs[count - 1] - sortedXs[0]) / 4.0;
            }
            if (!(sigma > 0.0) || !std::isfinite(sigma)) { sigma = 1.0; }

            guess.Resize(4);
            guess[0] = amplitude;
            guess[1] = mean;
            guess[2] = sigma;
            guess[3] = offset;
            return true;
        }

        /// <summary>
        /// Logistic 模型 y = lower + (upper-lower)/(1+exp(-k(x-x0))) 的初值：
        /// lower/upper 取按 x 排序后两端 20% 样本的均值（因此递减数据会自动得到
        /// upper &lt; lower），x0 取 50% 水平穿越点，k = 2·ln3/(x75 - x25)。
        /// </summary>
        /// <param name="x">自变量样本。</param>
        /// <param name="y">观测值样本。</param>
        /// <param name="guess">输出：长度 4 的初值 [lower, upper, x0, k]。</param>
        /// <returns>成功构造初值返回 true。</returns>
        [[nodiscard]] inline bool LogisticGuess(const Collections::List<Float64>& x,
                                                const Collections::List<Float64>& y,
                                                Collections::List<Float64>& guess)
        {
            const SizeType count = x.Count();
            if (count < 4 || y.Count() != count) { return false; }
            const std::vector<SizeType> order = SortedIndices(x);
            std::vector<Float64> sortedXs(count);
            std::vector<Float64> sortedYs(count);
            for (SizeType i = 0; i < count; ++i)
            {
                sortedXs[i] = x[order[i]];
                sortedYs[i] = y[order[i]];
            }
            const SizeType tail = count >= 5 ? count / 5 : 1;
            Float64 lower = 0.0;
            Float64 upper = 0.0;
            for (SizeType i = 0; i < tail; ++i) { lower += sortedYs[i]; }
            for (SizeType i = count - tail; i < count; ++i) { upper += sortedYs[i]; }
            lower /= static_cast<Float64>(tail);
            upper /= static_cast<Float64>(tail);
            const Float64 spread = upper - lower;
            if (!(std::fabs(spread) > 0.0)) { return false; }

            bool middleFound = false;
            const Float64 midpoint =
                CrossingPoint(sortedXs, sortedYs, lower + 0.5 * spread, middleFound);
            bool lowerFound = false;
            bool upperFound = false;
            const Float64 quarter =
                CrossingPoint(sortedXs, sortedYs, lower + 0.25 * spread, lowerFound);
            const Float64 threeQuarter =
                CrossingPoint(sortedXs, sortedYs, lower + 0.75 * spread, upperFound);
            Float64 steepness = 0.0;
            if (lowerFound && upperFound)
            {
                const Float64 width = std::fabs(threeQuarter - quarter);
                if (width > 0.0)
                {
                    // 1/(1+exp(-k(x-x0))) 在 25%/75% 水平处给出 k·Δx = 2·ln3。
                    steepness = 2.1972245773362196 / width;
                }
            }
            if (!(steepness > 0.0) || !std::isfinite(steepness))
            {
                const Float64 span = std::fabs(sortedXs[count - 1] - sortedXs[0]);
                steepness = span > 0.0 ? 4.0 / span : 1.0;
            }
            const Float64 center = middleFound ? midpoint : sortedXs[count / 2];
            guess.Resize(4);
            guess[0] = lower;
            guess[1] = upper;
            guess[2] = center;
            guess[3] = steepness;
            return true;
        }

        /// <summary>
        /// 幂模型 y = a·x^b 的初值：对 ln(y) = ln(a) + b·ln(x) 做线性最小二乘。
        /// 需要至少两个 x &gt; 0 且 y &gt; 0 的样本（负 y 无法取对数）。
        /// </summary>
        /// <param name="x">自变量样本。</param>
        /// <param name="y">观测值样本。</param>
        /// <param name="guess">输出：长度 2 的初值 [a, b]。</param>
        /// <returns>成功构造初值返回 true。</returns>
        [[nodiscard]] inline bool PowerGuess(const Collections::List<Float64>& x,
                                             const Collections::List<Float64>& y,
                                             Collections::List<Float64>& guess)
        {
            const SizeType count = x.Count();
            if (count < 2 || y.Count() != count) { return false; }
            SizeType usable = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (x[i] > 0.0 && y[i] > 0.0) { ++usable; }
            }
            if (usable < 2) { return false; }
            Matrix<Float64> design(usable, 2, 0.0);
            Matrix<Float64> targets(usable, 1, 0.0);
            SizeType row = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (x[i] > 0.0 && y[i] > 0.0)
                {
                    design(row, 0) = 1.0;
                    design(row, 1) = std::log(x[i]);
                    targets(row, 0) = std::log(y[i]);
                    ++row;
                }
            }
            const LeastSquaresResult<Float64> fit =
                NumericalAlgebra<Float64>::LeastSquares(design, targets);
            if (!fit.Success) { return false; }
            const Float64 intercept = fit.Solution(0, 0);
            const Float64 slope = fit.Solution(1, 0);
            if (!std::isfinite(intercept) || !std::isfinite(slope)) { return false; }
            guess.Resize(2);
            guess[0] = std::exp(intercept);
            guess[1] = slope;
            return true;
        }
    }  // namespace NonlinearLeastSquaresDetail

    /// <summary>
    /// Levenberg-Marquardt 非线性最小二乘求解器（纯静态门面，全部 Float64）。
    /// </summary>
    class LevenbergMarquardt final
    {
    public:
        /// <summary>构造 <c>LevenbergMarquardt</c>：按参数初始化实例。</summary>
        LevenbergMarquardt() = delete;

        /// <summary>残差函数类型：void(const List&lt;Float64&gt;&amp;, List&lt;Float64&gt;&amp;)。</summary>
        using ResidualFunction = NonlinearLeastSquaresDetail::ResidualFunction;
        /// <summary>雅可比函数类型：void(const List&lt;Float64&gt;&amp;, Matrix&lt;Float64&gt;&amp;)。</summary>
        using JacobianFunction = NonlinearLeastSquaresDetail::JacobianFunction;

        /// <summary>λ 的默认初值（Marquardt 缩放下的相对阻尼，量级取 1e-3）。</summary>
        static constexpr Float64 DefaultInitialLambda = 1e-3;
        /// <summary>λ 的默认下界。</summary>
        static constexpr Float64 DefaultLambdaMinimum = 1e-12;
        /// <summary>λ 的默认上界；越过仍不能降低代价即判定停滞失败。</summary>
        static constexpr Float64 DefaultLambdaMaximum = 1e12;
        /// <summary>接受一步后 λ 的缩小倍数。</summary>
        static constexpr Float64 DefaultLambdaDecrease = 10.0;
        /// <summary>拒绝一步后 λ 的放大倍数。</summary>
        static constexpr Float64 DefaultLambdaIncrease = 10.0;

        /// <summary>
        /// 求解 min ½·Σᵢ rᵢ(θ)²。
        ///
        /// 迭代过程：用当前雅可比解阻尼法方程得到步长 δ，若代价下降则接受并把
        /// λ 缩小 10 倍，否则把 λ 放大 10 倍并重解，直到 λ 越过上界（判定失败）。
        /// 雅可比为空时用中心差分数值雅可比。参数只在返回 Converged=true 时写回。
        /// </summary>
        /// <param name="parameters">入参为初值，收敛时被最终参数覆盖。</param>
        /// <param name="residual">残差回调，签名 void(const List&lt;Float64&gt;&amp;, List&lt;Float64&gt;&amp;)。</param>
        /// <param name="jacobian">解析雅可比回调；为空时用中心差分数值雅可比。</param>
        /// <param name="maxIterations">迭代上限（被接受的步数）。</param>
        /// <param name="gradientTolerance">梯度准则容差，作用在 ‖Jᵀr‖∞ 上。</param>
        /// <param name="stepTolerance">步长准则容差，作用在 ‖δ‖₂ 上。</param>
        /// <returns>拟合结果；失败返回 Converged=false 并带原因。</returns>
        [[nodiscard]] static NonlinearFitResult Solve(
            Collections::List<Float64>& parameters,
            const std::function<void(const Collections::List<Float64>&,
                                     Collections::List<Float64>&)>& residual,
            const std::function<void(const Collections::List<Float64>&,
                                     Matrix<Float64>&)>& jacobian = nullptr,
            Int32 maxIterations = 200,
            Float64 gradientTolerance = 1e-12,
            Float64 stepTolerance = 1e-12)
        {
            NonlinearLeastSquaresDetail::SolverOptions options;
            options.MaxIterations = maxIterations;
            options.GradientTolerance = gradientTolerance;
            options.StepTolerance = stepTolerance;
            return NonlinearLeastSquaresDetail::SolveCore(parameters, residual, jacobian,
                                                          options, nullptr);
        }

        /// <summary>
        /// 中心差分数值雅可比：J(m×j) = (r(θ + hⱼ·eⱼ) - r(θ - hⱼ·eⱼ)) / (2·hⱼ)，
        /// 步长 hⱼ = ε^(1/3)·max(|θⱼ|, 10⁻³·max(1, ‖θ‖∞))。用 10⁻³·尺度做下限，
        /// 是为了让恰好为 0 的参数分量也得到一个足够大（压得住舍入噪声）、又足够小
        /// （不放大二阶项）的差分步长。ε^(1/3) 来自中心差分总误差
        /// ε·|r|/h + h²·|r'''|/6 的最优平衡。
        /// </summary>
        /// <param name="residual">残差回调。</param>
        /// <param name="point">求值点。</param>
        /// <param name="jacobian">输出：m×n 矩阵。</param>
        /// <param name="relativeStep">相对步长系数；非正值表示使用 ε^(1/3)。</param>
        /// <returns>求值成功且结果有限返回 true。</returns>
        [[nodiscard]] static bool NumericJacobian(
            const std::function<void(const Collections::List<Float64>&,
                                     Collections::List<Float64>&)>& residual,
            const Collections::List<Float64>& point,
            Matrix<Float64>& jacobian,
            Float64 relativeStep = 0.0)
        {
            return NonlinearLeastSquaresDetail::NumericJacobianCore(residual, point, jacobian,
                                                                   relativeStep);
        }

        /// <summary>代价函数值 ½·Σᵢ rᵢ²（与结果里的 FinalCost 同一口径）。</summary>
        /// <param name="residuals">残差向量。</param>
        /// <returns>半平方和。</returns>
        [[nodiscard]] static Float64 HalfSumOfSquares(const Collections::List<Float64>& residuals)
        {
            return NonlinearLeastSquaresDetail::HalfSumOfSquares(residuals);
        }
    };

    /// <summary>
    /// 一维数据（单自变量、单因变量）的曲线拟合便捷层。
    ///
    /// 每个拟合函数都自己生成初值（启发式写在各函数注释里），因此常规数据不需要
    /// 调用方手调；出参只在成功（Converged=true）时写回，失败时保持原值。
    /// 除 FitPolynomial 外全部走 Levenberg-Marquardt，雅可比用数值中心差分。
    /// </summary>
    class CurveFitter final
    {
    public:
        /// <summary>构造 <c>CurveFitter</c>：按参数初始化实例。</summary>
        CurveFitter() = delete;

        /// <summary>
        /// 拟合 y = a·exp(b·x) + c。
        ///
        /// 初值启发式：先假设 a &gt; 0（此时必有 c &lt; min(y)，取
        /// c = min(y) - 0.25·(max-min)），对 ln(y-c) 关于 x 做线性最小二乘得到
        /// ln|a| 与 b；再假设 a &lt; 0（c 取 max(y) + 0.25·(max-min)）做同样的
        /// 计算；最后选对数域残差更小的那组。
        /// </summary>
        /// <param name="x">自变量样本（允许乱序）。</param>
        /// <param name="y">观测值样本，长度必须与 x 相同。</param>
        /// <param name="a">输出：指数项幅度；入参被忽略。</param>
        /// <param name="b">输出：指数增长率；入参被忽略。</param>
        /// <param name="c">输出：垂直偏移（渐近线）；入参被忽略。</param>
        /// <returns>拟合结果；失败时不修改 a、b、c。</returns>
        [[nodiscard]] static NonlinearFitResult FitExponential(const Collections::List<Float64>& x,
                                                               const Collections::List<Float64>& y,
                                                               Float64& a,
                                                               Float64& b,
                                                               Float64& c)
        {
            NonlinearLeastSquaresDetail::SolverOptions options;
            return FitExponentialWithOptions(x, y, a, b, c, options);
        }

        /// <summary>
        /// 拟合 y = offset + A·exp(-(x-μ)²/(2σ²))。
        ///
        /// 初值启发式：offset 取最小的 20% 样本均值；A = max(y) - offset；
        /// μ 取以 (y - 半高) 为权重的质心；σ 取半高全宽 / 2.3548（退化为
        /// 二阶矩估计，再退化为跨度/4）。
        /// </summary>
        /// <param name="x">自变量样本（允许乱序）。</param>
        /// <param name="y">观测值样本，长度必须与 x 相同。</param>
        /// <param name="amplitude">输出：峰高 A（相对 offset）。</param>
        /// <param name="mean">输出：峰位 μ。</param>
        /// <param name="sigma">输出：标准差 σ（必须为正）。</param>
        /// <param name="offset">输出：基线。</param>
        /// <returns>拟合结果；失败时不修改任何出参。</returns>
        [[nodiscard]] static NonlinearFitResult FitGaussian(const Collections::List<Float64>& x,
                                                            const Collections::List<Float64>& y,
                                                            Float64& amplitude,
                                                            Float64& mean,
                                                            Float64& sigma,
                                                            Float64& offset)
        {
            const SizeType count = x.Count();
            if (count == 0 || count != y.Count()) { return NonlinearLeastSquaresDetail::Failure("x and y must have the same length"); }
            if (!NonlinearLeastSquaresDetail::AllFinite(x) || !NonlinearLeastSquaresDetail::AllFinite(y))
            {
                return NonlinearLeastSquaresDetail::Failure("Samples contain NaN or infinity");
            }
            Collections::List<Float64> parameters;
            if (!NonlinearLeastSquaresDetail::GaussianGuess(x, y, parameters))
            {
                return NonlinearLeastSquaresDetail::Failure("Cannot build a Gaussian initial guess");
            }
            const NonlinearLeastSquaresDetail::ModelFunction model =
                [](Float64 value, const Collections::List<Float64>& p)
            {
                const Float64 scale = p[2];
                const Float64 normalized = (value - p[1]) / scale;
                return p[3] + p[0] * std::exp(-0.5 * normalized * normalized);
            };
            const NonlinearLeastSquaresDetail::SolverOptions options;
            const NonlinearFitResult result =
                NonlinearLeastSquaresDetail::FitDataModel(x, y, model, parameters, options, nullptr);
            if (!result.Converged) { return result; }
            amplitude = parameters[0];
            mean = parameters[1];
            sigma = parameters[2];
            offset = parameters[3];
            return result;
        }

        /// <summary>
        /// 拟合 y = lower + (upper-lower)/(1+exp(-k·(x-x0)))。
        ///
        /// 初值启发式：按 x 排序后取两端 20% 样本的均值作为 lower（x→-∞ 端）与
        /// upper（x→+∞ 端）——递减数据会自然得到 upper &lt; lower；x0 取 50% 水平
        /// 穿越点；k = 2·ln3/(x75 - x25)。
        /// </summary>
        /// <param name="x">自变量样本（允许乱序）。</param>
        /// <param name="y">观测值样本，长度必须与 x 相同。</param>
        /// <param name="lower">输出：x→-∞ 时的平台值。</param>
        /// <param name="upper">输出：x→+∞ 时的平台值。</param>
        /// <param name="midpoint">输出：中点 x0。</param>
        /// <param name="steepness">输出：陡度 k（正值；递减由 upper &lt; lower 表达）。</param>
        /// <returns>拟合结果；失败时不修改任何出参。</returns>
        [[nodiscard]] static NonlinearFitResult FitLogistic(const Collections::List<Float64>& x,
                                                            const Collections::List<Float64>& y,
                                                            Float64& lower,
                                                            Float64& upper,
                                                            Float64& midpoint,
                                                            Float64& steepness)
        {
            const SizeType count = x.Count();
            if (count == 0 || count != y.Count()) { return NonlinearLeastSquaresDetail::Failure("x and y must have the same length"); }
            if (!NonlinearLeastSquaresDetail::AllFinite(x) || !NonlinearLeastSquaresDetail::AllFinite(y))
            {
                return NonlinearLeastSquaresDetail::Failure("Samples contain NaN or infinity");
            }
            Collections::List<Float64> parameters;
            if (!NonlinearLeastSquaresDetail::LogisticGuess(x, y, parameters))
            {
                return NonlinearLeastSquaresDetail::Failure("Cannot build a logistic initial guess");
            }
            const NonlinearLeastSquaresDetail::ModelFunction model =
                [](Float64 value, const Collections::List<Float64>& p)
            {
                const Float64 spread = p[1] - p[0];
                return p[0] + spread / (1.0 + std::exp(-p[3] * (value - p[2])));
            };
            const NonlinearLeastSquaresDetail::SolverOptions options;
            const NonlinearFitResult result =
                NonlinearLeastSquaresDetail::FitDataModel(x, y, model, parameters, options, nullptr);
            if (!result.Converged) { return result; }
            lower = parameters[0];
            upper = parameters[1];
            midpoint = parameters[2];
            steepness = parameters[3];
            return result;
        }

        /// <summary>
        /// 拟合 y = a·x^b。
        ///
        /// 初值启发式：对 ln(y) = ln(a) + b·ln(x) 做线性最小二乘（只使用 x &gt; 0
        /// 且 y &gt; 0 的样本）。样本不足以取对数时直接返回失败。
        /// </summary>
        /// <param name="x">自变量样本，必须存在至少两个正值。</param>
        /// <param name="y">观测值样本，必须存在至少两个正值。</param>
        /// <param name="a">输出：比例系数 a。</param>
        /// <param name="b">输出：指数 b。</param>
        /// <returns>拟合结果；失败时不修改 a、b。</returns>
        [[nodiscard]] static NonlinearFitResult FitPower(const Collections::List<Float64>& x,
                                                        const Collections::List<Float64>& y,
                                                        Float64& a,
                                                        Float64& b)
        {
            const SizeType count = x.Count();
            if (count == 0 || count != y.Count()) { return NonlinearLeastSquaresDetail::Failure("x and y must have the same length"); }
            if (!NonlinearLeastSquaresDetail::AllFinite(x) || !NonlinearLeastSquaresDetail::AllFinite(y))
            {
                return NonlinearLeastSquaresDetail::Failure("Samples contain NaN or infinity");
            }
            Collections::List<Float64> parameters;
            if (!NonlinearLeastSquaresDetail::PowerGuess(x, y, parameters))
            {
                return NonlinearLeastSquaresDetail::Failure("Power guess needs at least two positive (x, y) samples");
            }
            const NonlinearLeastSquaresDetail::ModelFunction model =
                [](Float64 value, const Collections::List<Float64>& p)
            {
                // 负 x 无法对实幂取幂，这里把它映射成 0（幂模型只对 x > 0 有意义）。
                if (!(value > 0.0)) { return 0.0; }
                return p[0] * std::pow(value, p[1]);
            };
            const NonlinearLeastSquaresDetail::SolverOptions options;
            const NonlinearFitResult result =
                NonlinearLeastSquaresDetail::FitDataModel(x, y, model, parameters, options, nullptr);
            if (!result.Converged) { return result; }
            a = parameters[0];
            b = parameters[1];
            return result;
        }

        /// <summary>
        /// 拟合 degree 阶多项式 y = Σⱼ cⱼ·xʲ。
        ///
        /// 注意：这是**线性**最小二乘问题（对系数线性），因此不走 LM，而是把
        /// 范德蒙矩阵交给 NumericalAlgebra::LeastSquares 一次解出（正规方程 +
        /// Cholesky），结果是解析最优解、不需要迭代。代价是条件数被平方：
        /// 单项式基在次数高、x 跨度大时条件数迅速恶化，拟合精度大致按
        /// ε·κ(V)² 退化；对精度敏感时请先把 x 平移到 0 附近并缩放到 [-1, 1]。
        /// </summary>
        /// <param name="x">自变量样本。</param>
        /// <param name="y">观测值样本，长度必须与 x 相同。</param>
        /// <param name="coefficients">输出：长度 degree+1 的系数，下标 0 是常数项。</param>
        /// <param name="degree">多项式次数（≥ 0）。</param>
        /// <returns>
        /// 拟合结果；Iterations 固定为 1（直接解），Converged=false 表示
        /// 次数非法、样本不足或范德蒙矩阵秩亏。
        /// </returns>
        [[nodiscard]] static NonlinearFitResult FitPolynomial(const Collections::List<Float64>& x,
                                                              const Collections::List<Float64>& y,
                                                              Collections::List<Float64>& coefficients,
                                                              Int32 degree)
        {
            const SizeType count = x.Count();
            if (degree < 0) { return NonlinearLeastSquaresDetail::Failure("Polynomial degree must be non-negative"); }
            if (count == 0 || count != y.Count()) { return NonlinearLeastSquaresDetail::Failure("x and y must have the same length"); }
            if (!NonlinearLeastSquaresDetail::AllFinite(x) || !NonlinearLeastSquaresDetail::AllFinite(y))
            {
                return NonlinearLeastSquaresDetail::Failure("Samples contain NaN or infinity");
            }
            const SizeType columns = static_cast<SizeType>(degree) + 1;
            if (count < columns)
            {
                return NonlinearLeastSquaresDetail::Failure("Not enough samples for the requested degree");
            }
            Matrix<Float64> design(count, columns, 0.0);
            Matrix<Float64> targets(count, 1, 0.0);
            for (SizeType row = 0; row < count; ++row)
            {
                Float64 power = 1.0;
                for (SizeType column = 0; column < columns; ++column)
                {
                    design(row, column) = power;
                    power *= x[row];
                }
                targets(row, 0) = y[row];
            }
            const LeastSquaresResult<Float64> fit =
                NumericalAlgebra<Float64>::LeastSquares(design, targets);
            if (!fit.Success)
            {
                return NonlinearLeastSquaresDetail::Failure("Vandermonde matrix is rank deficient; lower the degree or rescale x");
            }
            Collections::List<Float64> solution;
            solution.Resize(columns);
            for (SizeType i = 0; i < columns; ++i) { solution[i] = fit.Solution(i, 0); }
            // 最小二乘解处的梯度 Jᵀr 应为 0，这里如实报告其无穷范数（直接解仅有舍入残差）。
            Collections::List<Float64> residualList;
            residualList.Resize(fit.Residuals.RowCount());
            for (SizeType i = 0; i < fit.Residuals.RowCount(); ++i)
            {
                residualList[i] = fit.Residuals(i, 0);
            }
            Collections::List<Float64> gradient;
            NonlinearLeastSquaresDetail::WeightedGradient(design, residualList,
                                                          Collections::List<Float64>(),
                                                          gradient);
            NonlinearFitResult result;
            result.Converged = true;
            result.Iterations = 1;
            result.FinalCost = 0.5 * fit.ResidualNorm * fit.ResidualNorm;
            result.GradientNorm = NonlinearLeastSquaresDetail::InfinityNorm(gradient);
            result.Message = String("Direct linear least squares solve");
            coefficients = solution;
            return result;
        }

        /// <summary>
        /// 决定系数 R² = 1 - SSres/SStot，SStot 以 ȳ 为基准。
        /// </summary>
        /// <param name="y">观测值。</param>
        /// <param name="predicted">模型预测值，长度须与 y 相同。</param>
        /// <returns>
        /// R²（最优为 1）。长度为 0、长度不一致或含非有限值时返回 0；
        /// y 为常数（SStot = 0）时，残差全 0 返回 1，否则返回 0。
        /// </returns>
        [[nodiscard]] static Float64 RSquared(const Collections::List<Float64>& y,
                                              const Collections::List<Float64>& predicted)
        {
            const SizeType count = y.Count();
            if (count == 0 || count != predicted.Count()) { return 0.0; }
            if (!NonlinearLeastSquaresDetail::AllFinite(y) ||
                !NonlinearLeastSquaresDetail::AllFinite(predicted))
            {
                return 0.0;
            }
            Float64 mean = 0.0;
            for (SizeType i = 0; i < count; ++i) { mean += y[i]; }
            mean /= static_cast<Float64>(count);
            Float64 residualSum = 0.0;
            Float64 totalSum = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Float64 residual = y[i] - predicted[i];
                const Float64 deviation = y[i] - mean;
                residualSum += residual * residual;
                totalSum += deviation * deviation;
            }
            if (!(totalSum > 0.0))
            {
                return residualSum == 0.0 ? 1.0 : 0.0;
            }
            return 1.0 - residualSum / totalSum;
        }

        /// <summary>
        /// 均方根误差 RMSE = sqrt(Σ(yᵢ - ŷᵢ)² / n)，分母是样本数 n（不是 n-p）。
        /// </summary>
        /// <param name="y">观测值。</param>
        /// <param name="predicted">模型预测值，长度须与 y 相同。</param>
        /// <returns>RMSE；长度为 0、长度不一致或含非有限值时返回 0。</returns>
        [[nodiscard]] static Float64 RootMeanSquareError(const Collections::List<Float64>& y,
                                                         const Collections::List<Float64>& predicted)
        {
            const SizeType count = y.Count();
            if (count == 0 || count != predicted.Count()) { return 0.0; }
            if (!NonlinearLeastSquaresDetail::AllFinite(y) ||
                !NonlinearLeastSquaresDetail::AllFinite(predicted))
            {
                return 0.0;
            }
            Float64 sum = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Float64 residual = y[i] - predicted[i];
                sum += residual * residual;
            }
            return std::sqrt(sum / static_cast<Float64>(count));
        }

    private:
        /// <summary>指数拟合的内部实现（可选求解选项，供稳健扩展复用）。</summary>
        /// <param name="x">自变量样本。</param>
        /// <param name="y">观测值样本。</param>
        /// <param name="a">输出幅度。</param>
        /// <param name="b">输出增长率。</param>
        /// <param name="c">输出偏移。</param>
        /// <param name="options">求解选项。</param>
        /// <returns>拟合结果。</returns>
        [[nodiscard]] static NonlinearFitResult FitExponentialWithOptions(
            const Collections::List<Float64>& x,
            const Collections::List<Float64>& y,
            Float64& a,
            Float64& b,
            Float64& c,
            const NonlinearLeastSquaresDetail::SolverOptions& options)
        {
            const SizeType count = x.Count();
            if (count == 0 || count != y.Count())
            {
                return NonlinearLeastSquaresDetail::Failure("x and y must have the same length");
            }
            if (!NonlinearLeastSquaresDetail::AllFinite(x) ||
                !NonlinearLeastSquaresDetail::AllFinite(y))
            {
                return NonlinearLeastSquaresDetail::Failure("Samples contain NaN or infinity");
            }
            Collections::List<Float64> parameters;
            if (!NonlinearLeastSquaresDetail::ExponentialGuess(x, y, parameters))
            {
                return NonlinearLeastSquaresDetail::Failure(
                    "Cannot build an exponential initial guess (y must not be constant)");
            }
            const NonlinearLeastSquaresDetail::ModelFunction model =
                [](Float64 value, const Collections::List<Float64>& p)
            {
                return p[0] * std::exp(p[1] * value) + p[2];
            };
            const NonlinearFitResult result =
                NonlinearLeastSquaresDetail::FitDataModel(x, y, model, parameters, options, nullptr);
            if (!result.Converged) { return result; }
            a = parameters[0];
            b = parameters[1];
            c = parameters[2];
            return result;
        }
    };

    /// <summary>
    /// 稳健曲线拟合（IRLS + LM）。每轮迭代用当前残差重新计算权重、把残差与
    /// 雅可比的行同时乘以 sqrt(wᵢ)，再走一次普通 LM 步；因此离群点对正规方程的
    /// 贡献被压低（Huber）或彻底清零（Tukey 双权）。
    ///
    /// 阈值规则：本轮阈值 c = max(huberDelta, σ̂)，σ̂ = 1.4826·median(|rᵢ|)。
    /// 取 max 是为了让「初值还很不准、全部残差都很大」的早期迭代不把所有权重
    /// 打成 0；收敛到噪声量级后 σ̂ 远小于 huberDelta，阈值固定为调用方给的值。
    /// 若有效权重覆盖的残差不足以支撑参数个数（<c>n+1</c>），本轮退回全 1 权重。
    ///
    /// huberDelta 的常用取值：Huber 取 1.345·σ，Tukey 双权取 4.685·σ（σ 为噪声
    /// 标准差，正态噪声下分别对应约 95% 与 99.9% 的渐近效率）。
    /// </summary>
    class RobustFitter final
    {
    public:
        /// <summary>构造 <c>RobustFitter</c>：按参数初始化实例。</summary>
        RobustFitter() = delete;

        /// <summary>残差函数类型（与 LevenbergMarquardt 相同）。</summary>
        using ResidualFunction = NonlinearLeastSquaresDetail::ResidualFunction;
        /// <summary>雅可比函数类型（与 LevenbergMarquardt 相同）。</summary>
        using JacobianFunction = NonlinearLeastSquaresDetail::JacobianFunction;
        /// <summary>一维模型类型：Float64(Float64, const List&lt;Float64&gt;&amp;)。</summary>
        using ModelFunction = NonlinearLeastSquaresDetail::ModelFunction;

        /// <summary>Huber 损失的惯用阈值系数（乘以噪声标准差）。</summary>
        static constexpr Float64 HuberConsistencyConstant = 1.345;
        /// <summary>Tukey 双权的惯用阈值系数（乘以噪声标准差）。</summary>
        static constexpr Float64 TukeyConsistencyConstant = 4.685;

        /// <summary>
        /// 通用稳健拟合：每轮用当前残差做 IRLS 重加权，内部仍由 LM 负责步长。
        ///
        /// FinalCost 报告的是加权目标 ½·Σ wᵢ·rᵢ²（用最终权重重算），
        /// GradientNorm 是加权梯度的无穷范数。
        /// </summary>
        /// <param name="parameters">入参为初值，收敛时被最终参数覆盖。</param>
        /// <param name="residual">残差回调。</param>
        /// <param name="jacobian">解析雅可比；为空时用中心差分数值雅可比。</param>
        /// <param name="huberDelta">残差单位的稳健阈值，必须为正。</param>
        /// <param name="loss">损失类型（Huber 或 Tukey 双权）。</param>
        /// <param name="maxIterations">迭代上限。</param>
        /// <param name="gradientTolerance">梯度准则容差。</param>
        /// <param name="stepTolerance">步长准则容差。</param>
        /// <returns>拟合结果；失败返回 Converged=false 并带原因。</returns>
        [[nodiscard]] static NonlinearFitResult FitRobust(
            Collections::List<Float64>& parameters,
            const std::function<void(const Collections::List<Float64>&,
                                     Collections::List<Float64>&)>& residual,
            const std::function<void(const Collections::List<Float64>&,
                                     Matrix<Float64>&)>& jacobian,
            Float64 huberDelta,
            RobustLoss loss = RobustLoss::TukeyBiweight,
            Int32 maxIterations = 200,
            Float64 gradientTolerance = 1e-12,
            Float64 stepTolerance = 1e-12)
        {
            RobustFitResult detailed = FitRobustDetailed(parameters, residual, jacobian, huberDelta,
                                                         loss, maxIterations, gradientTolerance,
                                                         stepTolerance);
            return detailed.Fit;
        }

        /// <summary>
        /// 通用稳健拟合的详细版：除基础诊断外还返回最终权重、稳健尺度与离群点计数，
        /// 便于调用方检查「哪些观测被降权了」。
        /// </summary>
        /// <param name="parameters">入参为初值，收敛时被最终参数覆盖。</param>
        /// <param name="residual">残差回调。</param>
        /// <param name="jacobian">解析雅可比；为空时用中心差分数值雅可比。</param>
        /// <param name="huberDelta">残差单位的稳健阈值，必须为正。</param>
        /// <param name="loss">损失类型。</param>
        /// <param name="maxIterations">迭代上限。</param>
        /// <param name="gradientTolerance">梯度准则容差。</param>
        /// <param name="stepTolerance">步长准则容差。</param>
        /// <returns>稳健拟合结果。</returns>
        [[nodiscard]] static RobustFitResult FitRobustDetailed(
            Collections::List<Float64>& parameters,
            const std::function<void(const Collections::List<Float64>&,
                                     Collections::List<Float64>&)>& residual,
            const std::function<void(const Collections::List<Float64>&,
                                     Matrix<Float64>&)>& jacobian,
            Float64 huberDelta,
            RobustLoss loss = RobustLoss::TukeyBiweight,
            Int32 maxIterations = 200,
            Float64 gradientTolerance = 1e-12,
            Float64 stepTolerance = 1e-12)
        {
            NonlinearLeastSquaresDetail::SolverOptions options;
            options.MaxIterations = maxIterations;
            options.GradientTolerance = gradientTolerance;
            options.StepTolerance = stepTolerance;
            options.RobustEnabled = true;
            options.Loss = loss;
            options.RobustDelta = huberDelta;
            NonlinearLeastSquaresDetail::RobustDiagnostics diagnostics;
            RobustFitResult result;
            result.Fit = NonlinearLeastSquaresDetail::SolveCore(parameters, residual, jacobian,
                                                                options, &diagnostics);
            if (result.Fit.Converged)
            {
                result.Weights = diagnostics.Weights;
                result.RobustScale = diagnostics.Scale;
                result.OutlierCount = diagnostics.OutlierCount;
            }
            return result;
        }

        /// <summary>
        /// 一维数据的稳健拟合：把 y - model(x; θ) 包装成残差后走 IRLS + LM。
        /// 离群点会被自动降权，因此不需要像普通 LM 那样先剔除异常观测。
        /// </summary>
        /// <param name="x">自变量样本。</param>
        /// <param name="y">观测值样本，长度必须与 x 相同。</param>
        /// <param name="model">模型回调 Float64(Float64, const List&lt;Float64&gt;&amp;)。</param>
        /// <param name="parameters">入参为初值，收敛时被最终参数覆盖。</param>
        /// <param name="huberDelta">残差单位的稳健阈值，必须为正。</param>
        /// <param name="loss">损失类型。</param>
        /// <param name="maxIterations">迭代上限。</param>
        /// <param name="gradientTolerance">梯度准则容差。</param>
        /// <param name="stepTolerance">步长准则容差。</param>
        /// <returns>拟合结果；失败返回 Converged=false 并带原因。</returns>
        [[nodiscard]] static NonlinearFitResult FitRobustCurve(
            const Collections::List<Float64>& x,
            const Collections::List<Float64>& y,
            const std::function<Float64(Float64, const Collections::List<Float64>&)>& model,
            Collections::List<Float64>& parameters,
            Float64 huberDelta,
            RobustLoss loss = RobustLoss::TukeyBiweight,
            Int32 maxIterations = 200,
            Float64 gradientTolerance = 1e-12,
            Float64 stepTolerance = 1e-12)
        {
            NonlinearLeastSquaresDetail::SolverOptions options;
            options.MaxIterations = maxIterations;
            options.GradientTolerance = gradientTolerance;
            options.StepTolerance = stepTolerance;
            options.RobustEnabled = true;
            options.Loss = loss;
            options.RobustDelta = huberDelta;
            return NonlinearLeastSquaresDetail::FitDataModel(x, y, model, parameters, options,
                                                             nullptr);
        }
    };

    /// <summary>
    /// 模型选择的信息准则。都以残差平方和 RSS 与参数个数 k 为输入，
    /// 数值越小越好；不同样本集之间不可直接比较。
    /// </summary>
    class ModelSelector final
    {
    public:
        /// <summary>构造 <c>ModelSelector</c>：按参数初始化实例。</summary>
        ModelSelector() = delete;

        /// <summary>
        /// AIC = n·ln(RSS/n) + 2k（省略了与模型无关的常数项 n + n·ln(2π)）。
        /// 第一项衡量拟合优度，第二项惩罚参数个数。
        /// </summary>
        /// <param name="residualSumSquares">残差平方和 RSS = Σ rᵢ²（≥ 0）。</param>
        /// <param name="sampleCount">样本数 n（必须为正）。</param>
        /// <param name="parameterCount">参数个数 k（必须 ≥ 0）。</param>
        /// <returns>AIC；n ≤ 0、k &lt; 0 或 RSS 非有限/为负时返回 NaN。</returns>
        [[nodiscard]] static Float64 AkaikeInformationCriterion(Float64 residualSumSquares,
                                                                Int32 sampleCount,
                                                                Int32 parameterCount)
        {
            if (sampleCount <= 0 || parameterCount < 0) { return InvalidCriterion(); }
            if (!std::isfinite(residualSumSquares) || residualSumSquares < 0.0)
            {
                return InvalidCriterion();
            }
            const Float64 count = static_cast<Float64>(sampleCount);
            const Float64 scaled = EffectiveResidualSum(residualSumSquares);
            return count * std::log(scaled / count) +
                   2.0 * static_cast<Float64>(parameterCount);
        }

        /// <summary>
        /// AICc = AIC + 2k(k+1)/(n-k-1)，小样本（n/k &lt; 40）时必须用它，
        /// 因为它把 AIC 在小样本下偏向复杂模型的偏差修正回来。
        /// </summary>
        /// <param name="residualSumSquares">残差平方和 RSS（≥ 0）。</param>
        /// <param name="sampleCount">样本数 n。</param>
        /// <param name="parameterCount">参数个数 k。</param>
        /// <returns>
        /// AICc；当 n ≤ k+1 时修正项无定义，返回 +∞（而不是 NaN）。
        /// 输入非法时返回 NaN。
        /// </returns>
        [[nodiscard]] static Float64 CorrectedAkaikeInformationCriterion(
            Float64 residualSumSquares, Int32 sampleCount, Int32 parameterCount)
        {
            const Float64 aic = AkaikeInformationCriterion(residualSumSquares, sampleCount,
                                                           parameterCount);
            if (!std::isfinite(aic)) { return aic; }
            const Float64 count = static_cast<Float64>(sampleCount);
            const Float64 parameters = static_cast<Float64>(parameterCount);
            const Float64 denominator = count - parameters - 1.0;
            if (!(denominator > 0.0))
            {
                return std::numeric_limits<Float64>::infinity();
            }
            return aic + 2.0 * parameters * (parameters + 1.0) / denominator;
        }

        /// <summary>
        /// BIC = n·ln(RSS/n) + k·ln(n)。对参数个数的惩罚比 AIC 重（ln n 而非 2），
        /// 因此更偏向简单模型。
        /// </summary>
        /// <param name="residualSumSquares">残差平方和 RSS（≥ 0）。</param>
        /// <param name="sampleCount">样本数 n（必须为正）。</param>
        /// <param name="parameterCount">参数个数 k（必须 ≥ 0）。</param>
        /// <returns>BIC；n ≤ 0、k &lt; 0 或 RSS 非有限/为负时返回 NaN。</returns>
        [[nodiscard]] static Float64 BayesianInformationCriterion(Float64 residualSumSquares,
                                                                  Int32 sampleCount,
                                                                  Int32 parameterCount)
        {
            if (sampleCount <= 0 || parameterCount < 0) { return InvalidCriterion(); }
            if (!std::isfinite(residualSumSquares) || residualSumSquares < 0.0)
            {
                return InvalidCriterion();
            }
            const Float64 count = static_cast<Float64>(sampleCount);
            const Float64 scaled = EffectiveResidualSum(residualSumSquares);
            return count * std::log(scaled / count) +
                   static_cast<Float64>(parameterCount) * std::log(count);
        }

    private:
        /// <summary>非法输入的返回值（NaN，无法与任何真实准则值混淆）。</summary>
        /// <returns>安静 NaN。</returns>
        [[nodiscard]] static Float64 InvalidCriterion() noexcept
        {
            return std::numeric_limits<Float64>::quiet_NaN();
        }

        /// <summary>
        /// 完美拟合（RSS = 0）时 ln(0) 是 -∞，这里换成最小正规格化数，
        /// 于是结果是一个很大的负数而不是 ±∞/NaN。
        /// </summary>
        /// <param name="residualSumSquares">残差平方和。</param>
        /// <returns>可直接取对数的正数。</returns>
        [[nodiscard]] static Float64 EffectiveResidualSum(Float64 residualSumSquares) noexcept
        {
            return residualSumSquares > 0.0 ? residualSumSquares
                                            : std::numeric_limits<Float64>::min();
        }
    };
}  // namespace ASL::Mathematics
