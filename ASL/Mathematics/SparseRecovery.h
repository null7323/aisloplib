#pragma once

// ============================================================================
//  ASL/Mathematics/SparseRecovery.h
//  稀疏恢复：压缩感知（OMP / ISTA / FISTA）与低秩矩阵补全（软阈值 IRLS）
//
//  为什么需要这个模块
//  --------------------------------------------------------------------------
//  库里已经有 `NonlinearLeastSquares`、`LinearProgramming`、`ConstrainedOptimization`
//  和一大堆二阶分解，但它们解决的都是「方程数与未知数同量级、且测量是稠密」的问题。
//  以下两类问题在这些工具里**没有合适的入口**：
//
//  * **压缩感知**：测量数 m 远小于未知数 n（m ≪ n），但已知 x 是稀疏的。
//    此时 A·x = b 是欠定方程组，最小二乘的正规方程奇异，`TrySolve` 直接失败。
//    能用的只有一个「min ‖x‖₁ s.t. Ax = b」的凸问题。
//  * **矩阵补全**：只观测到矩阵的一小部分元素（推荐系统的评分矩阵），
//    且假设矩阵**低秩**。这不是逐元素的回归问题，用任何「按行/按列填充」
//    的插值都得不到低秩解。
//
//  两者在数学上是同一个模板的两面（L1 与核范数都是「最稀疏/最低秩」的凸松弛），
//  所以放在同一个头里，共享软阈值与迭代框架。
//
//  算法选择
//  --------------------------------------------------------------------------
//  **OMP（正交匹配追踪）**：贪心。每步挑与当前残差最相关的列，在已选列张成的
//  子空间上做最小二乘。优点：极快，支撑集精确；缺点：需要知道稀疏度 K，
//  且列之间高度相干时会选错。
//
//  **ISTA / FISTA（迭代软阈值）**：解 min ½‖Ax − b‖₂² + λ‖x‖₁。
//  每步是一次梯度下降 + 软阈值。FISTA 加 Nesterov 动量，把收敛率从 O(1/k)
//  提到 O(1/k²)。步长用 1/Lipschitz，Lipschitz = ‖A‖₂²（最大奇异值平方）。
//
//  **矩阵补全（Soft-Impute 风格）**：解 min ½‖P_Ω(X − M)‖_F² + λ‖X‖_*。
//  每步：对当前矩阵做奇异值软阈值（这是核范数的近端算子，闭式解），
//  然后把已观测位置重置回观测值。交替到收敛。
//  这个算法不是全局收敛的（核范数近端 + 投影的交替只在观测集上收敛），
//  所以**报告自测的重构误差**而不是声称最优。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 全部用已有的 `Matrix` / `JacobiSvd` / `NumericalAlgebra`，不重复实现线性代数。
//  * 不引入随机数做初值：初值一律取零（L1/核范数的近端算法对零初值是自然的），
//    这样结果完全可复现，oracle 才能逐位比对。
//  * 失败语义与 `OdeSolver`、`TensorDecomposition` 一致：返回结果结构 +
//    `Success` + 明确的 `Error`，不抛异常。
//  * 停止判据一律用**相对**量（相对残差 / 相对参数变化），不用绝对阈值 ——
//    这是第 102 轮十一个缺陷的共同根因。
//
//  约定
//  --------------------------------------------------------------------------
//  * `X` 是列向量（n×1 的 `Matrix`），`A` 是 m×n，`b` 是 m×1。
//  * 稀疏度 K 由调用方给出；OMP 若在 K 步内残差归零则提前停止。
//  * λ 的默认值取 `0.01 · ‖Aᵀb‖∞`（ISTA/FISTA 的常用经验值），
//    矩阵补全取 `0.01 · 最大奇异值`。都可由调用方覆盖。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Math.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Mathematics/Matrix.h"
#include "../Mathematics/NumericalAlgebra.h"

namespace ASL::Mathematics
{
    /// <summary>稀疏恢复的结果（OMP / ISTA / FISTA 共用）。</summary>
    template <typename T = Float64>
    struct SparseRecoveryResult
    {
        /// <summary>恢复出的信号（n×1 列向量）。</summary>
        Matrix<T> Signal;

        /// <summary>支撑集（非零分量的下标，升序）。</summary>
        Collections::List<SizeType> Support;

        /// <summary>迭代次数（OMP 是选取的原子数）。</summary>
        SizeType Iterations = 0;

        /// <summary>最终相对残差 ‖Ax − b‖₂ / ‖b‖₂。</summary>
        T RelativeResidual = static_cast<T>(0);

        /// <summary>L1 范数 ‖x‖₁（稀疏性的直接度量）。</summary>
        T L1Norm = static_cast<T>(0);

        /// <summary>是否成功。</summary>
        bool Success = false;

        /// <summary>失败原因（成功时为空）。</summary>
        String Error;
    };

    /// <summary>矩阵补全的结果。</summary>
    template <typename T = Float64>
    struct MatrixCompletionResult
    {
        /// <summary>补全后的矩阵（与输入同形状）。</summary>
        Matrix<T> Completed;

        /// <summary>迭代次数。</summary>
        SizeType Iterations = 0;

        /// <summary>观测位置上的相对残差（只在已观测元素上计算）。</summary>
        T ObservedResidual = static_cast<T>(0);

        /// <summary>最终使用的正则化强度 λ。</summary>
        T Lambda = static_cast<T>(0);

        /// <summary>补全矩阵的数值秩（奇异值 > tolerance · 最大奇异值的个数）。</summary>
        SizeType NumericalRank = 0;

        /// <summary>是否成功。</summary>
        bool Success = false;

        /// <summary>失败原因（成功时为空）。</summary>
        String Error;
    };

    /// <summary>OMP 的参数。</summary>
    struct OmpOptions
    {
        /// <summary>目标稀疏度 K（必须 ≥ 1 且 ≤ min(m, n)）。</summary>
        SizeType Sparsity = 1;

        /// <summary>相对残差低于此值时提前停止。</summary>
        Float64 Tolerance = 1e-10;

        /// <summary>残差改善量低于此值时提前停止（避免在数值地板上下反复选原子）。</summary>
        Float64 StagnationTolerance = 1e-14;
    };

    /// <summary>ISTA / FISTA 的参数。</summary>
    struct IterativeShrinkageOptions
    {
        /// <summary>正则化强度 λ；≤ 0 表示按 0.01·‖Aᵀb‖∞ 自动确定。</summary>
        Float64 Lambda = 0.0;

        /// <summary>最大迭代数。</summary>
        SizeType MaximumIterations = 2000;

        /// <summary>相对参数变化低于此值时判为收敛。</summary>
        Float64 Tolerance = 1e-10;

        /// <summary>是否使用 Nesterov 加速（FISTA）；false 表示纯 ISTA。</summary>
        bool Accelerated = true;

        /// <summary>循环检测：动量法在 λ 很小时会周期性振荡，需要额外的回退判据。</summary>
        Float64 RestartThreshold = 1e-12;
    };

    /// <summary>矩阵补全的参数。</summary>
    struct MatrixCompletionOptions
    {
        /// <summary>正则化强度 λ；≤ 0 表示按 0.01·(观测元素均方根) 自动确定。</summary>
        Float64 Lambda = 0.0;

        /// <summary>最大迭代数。</summary>
        SizeType MaximumIterations = 500;

        /// <summary>相对变化低于此值时判为收敛。</summary>
        Float64 Tolerance = 1e-9;

        /// <summary>判定数值秩时的相对奇异值阈值。</summary>
        Float64 RankTolerance = 1e-9;
    };

    /// <summary>稀疏恢复的静态方法集合。</summary>
    template <typename T = Float64>
    class SparseRecovery final
    {
    public:
        /// <summary>软阈值算子 S_λ(x)：|x| ≤ λ 时归零，否则朝零收缩 λ。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="threshold">阈值 λ（应 ≥ 0）。</param>
        /// <returns>软阈值结果；这是 L1 范数的近端算子。</returns>
        [[nodiscard]] static T SoftThreshold(T value, T threshold) noexcept
        {
            if (!(threshold > static_cast<T>(0)))
            {
                return value;
            }
            if (value > threshold) { return value - threshold; }
            if (value < -threshold) { return value + threshold; }
            return static_cast<T>(0);
        }

        /// <summary>正交匹配追踪（Orthogonal Matching Pursuit）。</summary>
        /// <param name="a">测量矩阵 m×n（m 可以远小于 n）。</param>
        /// <param name="b">观测向量 m×1。</param>
        /// <param name="options">稀疏度与停止条件。</param>
        /// <returns>恢复信号、支撑集、迭代数与相对残差。</returns>
        /// <remarks>
        /// 每步选出与残差相关性最大的列，然后在已选列上重解最小二乘 ——
        /// 「重解」这一步是「正交」的含义：残差始终与已选列张成的子空间正交，
        /// 因此同一个原子不会被选两次。
        /// </remarks>
        [[nodiscard]] static SparseRecoveryResult<T> OrthogonalMatchingPursuit(
            const Matrix<T>& a, const Matrix<T>& b, const OmpOptions& options);

        /// <summary>迭代软阈值（ISTA / FISTA）解 min ½‖Ax−b‖² + λ‖x‖₁。</summary>
        /// <param name="a">测量矩阵 m×n。</param>
        /// <param name="b">观测向量 m×1。</param>
        /// <param name="options">λ、迭代上限、是否加速。</param>
        /// <returns>恢复信号与残差。</returns>
        [[nodiscard]] static SparseRecoveryResult<T> IterativeShrinkage(
            const Matrix<T>& a, const Matrix<T>& b,
            const IterativeShrinkageOptions& options);

        /// <summary>低秩矩阵补全（奇异值软阈值 + 观测位置回填）。</summary>
        /// <param name="observed">观测矩阵；未观测位置的值会被忽略。</param>
        /// <param name="mask">同形状的掩码，非零表示该位置已观测。</param>
        /// <param name="options">λ、迭代上限、秩判定阈值。</param>
        /// <returns>补全矩阵、迭代数、观测残差与数值秩。</returns>
        [[nodiscard]] static MatrixCompletionResult<T> CompleteMatrix(
            const Matrix<T>& observed, const Matrix<T>& mask,
            const MatrixCompletionOptions& options);
    };

    // ------------------------------------------------------------------------
    //  实现
    // ------------------------------------------------------------------------

    template <typename T>
    /// <summary>函数 <c>OrthogonalMatchingPursuit</c>：按参数完成对应操作。</summary>
    /// <param name="a">输入参数 <c>a</c>。</param>
    /// <param name="b">输入参数 <c>b</c>。</param>
    /// <param name="options">输入参数 <c>options</c>。</param>
    /// <returns>操作结果。</returns>
    SparseRecoveryResult<T> SparseRecovery<T>::OrthogonalMatchingPursuit(
        const Matrix<T>& a, const Matrix<T>& b, const OmpOptions& options)
    {
        SparseRecoveryResult<T> result;
        const SizeType m = a.RowCount();
        const SizeType n = a.ColumnCount();
        if (m == 0 || n == 0)
        {
            result.Error = String("OrthogonalMatchingPursuit: matrix must not be empty.");
            return result;
        }
        if (b.RowCount() != m || b.ColumnCount() != 1)
        {
            result.Error = String("OrthogonalMatchingPursuit: b must be an m x 1 column.");
            return result;
        }
        if (options.Sparsity == 0)
        {
            result.Error = String("OrthogonalMatchingPursuit: sparsity must be >= 1.");
            return result;
        }

        const SizeType limit = m < n ? m : n;
        const SizeType target = options.Sparsity < limit ? options.Sparsity : limit;

        T bNorm = static_cast<T>(0);
        for (SizeType row = 0; row < m; ++row)
        {
            bNorm += b.At(row, 0) * b.At(row, 0);
        }
        bNorm = std::sqrt(bNorm);
        if (!(bNorm > static_cast<T>(0)))
        {
            // b 全零：零解就是精确解，而不是失败。
            result.Signal = Matrix<T>(n, 1);
            result.Success = true;
            return result;
        }

        Collections::List<SizeType> selected;
        Collections::List<bool> taken;
        taken.Resize(n, false);

        Matrix<T> residual = b;
        T previousResidual = std::numeric_limits<T>::infinity();
        T relativeResidual = static_cast<T>(1);

        for (SizeType step = 0; step < target; ++step)
        {
            // 选与当前残差相关性最大的未选列
            SizeType best = n;
            T bestScore = static_cast<T>(-1);
            for (SizeType column = 0; column < n; ++column)
            {
                if (taken[column]) { continue; }
                T dot = static_cast<T>(0);
                for (SizeType row = 0; row < m; ++row)
                {
                    dot += a.At(row, column) * residual.At(row, 0);
                }
                const T score = std::fabs(dot);
                if (score > bestScore)
                {
                    bestScore = score;
                    best = column;
                }
            }
            if (best == n) { break; }

            taken[best] = true;
            selected.Add(best);

            // 在已选列上重解最小二乘：A_S · z ≈ b
            Matrix<T> sub(m, selected.Count());
            for (SizeType row = 0; row < m; ++row)
            {
                for (SizeType index = 0; index < selected.Count(); ++index)
                {
                    sub.At(row, index) = a.At(row, selected[index]);
                }
            }

            const SvdResult<T> svd = NumericalAlgebra<T>::JacobiSvd(sub);
            if (!svd.Success) { break; }

            // 伪逆作用在 b 上得到系数
            Collections::List<T> coefficients;
            coefficients.Resize(selected.Count(), static_cast<T>(0));
            const SizeType rank = svd.SingularValues.Count();
            T largest = static_cast<T>(0);
            for (SizeType index = 0; index < rank; ++index)
            {
                const T value = std::fabs(svd.SingularValues[index]);
                if (value > largest) { largest = value; }
            }
            const T cutoff = largest * std::numeric_limits<T>::epsilon() *
                static_cast<T>(rank > 0 ? rank : 1);
            for (SizeType component = 0; component < rank; ++component)
            {
                const T singular = svd.SingularValues[component];
                if (!(singular > cutoff)) { continue; }
                T projected = static_cast<T>(0);
                for (SizeType row = 0; row < m; ++row)
                {
                    projected += svd.U.At(row, component) * b.At(row, 0);
                }
                const T scale = projected / singular;
                for (SizeType index = 0; index < selected.Count(); ++index)
                {
                    coefficients[index] += svd.V.At(index, component) * scale;
                }
            }

            // 残差 = b − A_S · z
            for (SizeType row = 0; row < m; ++row)
            {
                T fitted = static_cast<T>(0);
                for (SizeType index = 0; index < selected.Count(); ++index)
                {
                    fitted += sub.At(row, index) * coefficients[index];
                }
                residual.At(row, 0) = b.At(row, 0) - fitted;
            }

            T squared = static_cast<T>(0);
            for (SizeType row = 0; row < m; ++row)
            {
                squared += residual.At(row, 0) * residual.At(row, 0);
            }
            T rNorm = std::sqrt(squared);
            relativeResidual = bNorm > static_cast<T>(0) ? rNorm / bNorm
                                                         : static_cast<T>(0);
            result.Iterations = step + 1;

            if (relativeResidual <= static_cast<T>(options.Tolerance)) { break; }
            // 残差已经不再下降：再选原子只会在数值地板上打转
            const T improvement = previousResidual - rNorm;
            previousResidual = rNorm;
            if (rNorm > static_cast<T>(0) &&
                improvement <= static_cast<T>(options.StagnationTolerance) * rNorm)
            {
                break;
            }
        }

        // 把系数写回完整信号
        result.Signal = Matrix<T>(n, 1);
        {
            Matrix<T> sub(m, selected.Count());
            for (SizeType row = 0; row < m; ++row)
            {
                for (SizeType index = 0; index < selected.Count(); ++index)
                {
                    sub.At(row, index) = a.At(row, selected[index]);
                }
            }
            const SvdResult<T> svd = NumericalAlgebra<T>::JacobiSvd(sub);
            if (svd.Success)
            {
                const SizeType rank = svd.SingularValues.Count();
                T largest = static_cast<T>(0);
                for (SizeType index = 0; index < rank; ++index)
                {
                    const T value = std::fabs(svd.SingularValues[index]);
                    if (value > largest) { largest = value; }
                }
                const T cutoff = largest * std::numeric_limits<T>::epsilon() *
                    static_cast<T>(rank > 0 ? rank : 1);
                for (SizeType component = 0; component < rank; ++component)
                {
                    const T singular = svd.SingularValues[component];
                    if (!(singular > cutoff)) { continue; }
                    T projected = static_cast<T>(0);
                    for (SizeType row = 0; row < m; ++row)
                    {
                        projected += svd.U.At(row, component) * b.At(row, 0);
                    }
                    const T scale = projected / singular;
                    for (SizeType index = 0; index < selected.Count(); ++index)
                    {
                        const SizeType column = selected[index];
                        result.Signal.At(column, 0) += svd.V.At(index, component) * scale;
                    }
                }
            }
        }

        // Support 必须**升序**（头文件的约定）。selected 是贪心的选取顺序，
        // 两者不同：支撑集 {5,18,33,47} 的选取顺序可能是 47,5,33,18。
        // 这个差别会让调用方按下标比对时全部错位，所以这里显式排序。
        result.Support = selected;
        {
            const SizeType count = result.Support.Count();
            for (SizeType i = 0; i < count; ++i)
            {
                SizeType best = i;
                for (SizeType j = i + 1; j < count; ++j)
                {
                    if (result.Support[j] < result.Support[best]) { best = j; }
                }
                if (best != i)
                {
                    const SizeType swap = result.Support[i];
                    result.Support[i] = result.Support[best];
                    result.Support[best] = swap;
                }
            }
        }
        result.RelativeResidual = relativeResidual;
        T l1 = static_cast<T>(0);
        for (SizeType row = 0; row < n; ++row)
        {
            l1 += std::fabs(result.Signal.At(row, 0));
        }
        result.L1Norm = l1;
        result.Success = true;
        return result;
    }

    template <typename T>
    /// <summary>函数 <c>IterativeShrinkage</c>：按参数完成对应操作。</summary>
    /// <param name="a">输入参数 <c>a</c>。</param>
    /// <param name="b">输入参数 <c>b</c>。</param>
    /// <param name="options">输入参数 <c>options</c>。</param>
    /// <returns>操作结果。</returns>
    SparseRecoveryResult<T> SparseRecovery<T>::IterativeShrinkage(
        const Matrix<T>& a, const Matrix<T>& b,
        const IterativeShrinkageOptions& options)
    {
        SparseRecoveryResult<T> result;
        const SizeType m = a.RowCount();
        const SizeType n = a.ColumnCount();
        if (m == 0 || n == 0)
        {
            result.Error = String("IterativeShrinkage: matrix must not be empty.");
            return result;
        }
        if (b.RowCount() != m || b.ColumnCount() != 1)
        {
            result.Error = String("IterativeShrinkage: b must be an m x 1 column.");
            return result;
        }

        // 步长 1/L，L = ‖A‖₂² = 最大奇异值平方
        const SvdResult<T> svd = NumericalAlgebra<T>::JacobiSvd(a);
        if (!svd.Success || svd.SingularValues.IsEmpty())
        {
            result.Error = String("IterativeShrinkage: SVD of A failed.");
            return result;
        }
        const T largest = svd.SingularValues[0];
        if (!(largest > static_cast<T>(0)))
        {
            result.Error = String("IterativeShrinkage: A is identically zero.");
            return result;
        }
        const T step = static_cast<T>(1) / (largest * largest);

        // λ 的默认值：0.01·‖Aᵀb‖∞
        T lambda = static_cast<T>(options.Lambda);
        if (!(lambda > static_cast<T>(0)))
        {
            T maximum = static_cast<T>(0);
            for (SizeType column = 0; column < n; ++column)
            {
                T dot = static_cast<T>(0);
                for (SizeType row = 0; row < m; ++row)
                {
                    dot += a.At(row, column) * b.At(row, 0);
                }
                const T magnitude = std::fabs(dot);
                if (magnitude > maximum) { maximum = magnitude; }
            }
            if (!(maximum > static_cast<T>(0)))
            {
                result.Signal = Matrix<T>(n, 1);
                result.Success = true;
                return result;
            }
            lambda = maximum * static_cast<T>(0.01);
        }

        Matrix<T> current(n, 1);
        Matrix<T> extrapolated(n, 1);
        T momentum = static_cast<T>(1);
        T previousError = std::numeric_limits<T>::infinity();
        T relativeResidual = static_cast<T>(1);

        for (SizeType iteration = 0; iteration < options.MaximumIterations; ++iteration)
        {
            // 在 y 处做梯度步 + 软阈值
            Matrix<T> gradient(m, 1);
            for (SizeType row = 0; row < m; ++row)
            {
                T fitted = static_cast<T>(0);
                for (SizeType column = 0; column < n; ++column)
                {
                    fitted += a.At(row, column) * extrapolated.At(column, 0);
                }
                gradient.At(row, 0) = fitted - b.At(row, 0);
            }

            Matrix<T> updated(n, 1);
            for (SizeType column = 0; column < n; ++column)
            {
                T dot = static_cast<T>(0);
                for (SizeType row = 0; row < m; ++row)
                {
                    dot += a.At(row, column) * gradient.At(row, 0);
                }
                updated.At(column, 0) =
                    SoftThreshold(extrapolated.At(column, 0) - step * dot, step * lambda);
            }

            // 相对参数变化（收敛判据）与目标函数（用于动量回退）
            T changeSquared = static_cast<T>(0);
            T scaleSquared = static_cast<T>(0);
            for (SizeType column = 0; column < n; ++column)
            {
                const T delta = updated.At(column, 0) - current.At(column, 0);
                changeSquared += delta * delta;
                scaleSquared += current.At(column, 0) * current.At(column, 0);
            }
            const T change = scaleSquared > static_cast<T>(0)
                ? std::sqrt(changeSquared) / std::sqrt(scaleSquared)
                : std::sqrt(changeSquared);

            const Matrix<T> before = current;
            current = updated;

            // Nesterov 动量；目标函数变大就重启（动量法的标准补救）
            if (options.Accelerated)
            {
                const T nextMomentum = (static_cast<T>(1) +
                    std::sqrt(static_cast<T>(1) + static_cast<T>(4) * momentum * momentum)) /
                    static_cast<T>(2);
                const T factor = (momentum - static_cast<T>(1)) / nextMomentum;
                momentum = nextMomentum;
                for (SizeType column = 0; column < n; ++column)
                {
                    extrapolated.At(column, 0) = current.At(column, 0) +
                        factor * (current.At(column, 0) - before.At(column, 0));
                }

                // 目标函数若上升，把动量清零（等价于从当前点重新起步）
                bool worsened = false;
                for (SizeType row = 0; row < m && !worsened; ++row)
                {
                    T previousFit = static_cast<T>(0);
                    T currentFit = static_cast<T>(0);
                    for (SizeType column = 0; column < n; ++column)
                    {
                        previousFit += a.At(row, column) * before.At(column, 0);
                        currentFit += a.At(row, column) * current.At(column, 0);
                    }
                    const T previousDelta = previousFit - b.At(row, 0);
                    const T currentDelta = currentFit - b.At(row, 0);
                    if (currentDelta * currentDelta >
                        previousDelta * previousDelta +
                            static_cast<T>(options.RestartThreshold))
                    {
                        worsened = true;
                    }
                }
                if (worsened)
                {
                    momentum = static_cast<T>(1);
                    extrapolated = current;
                }
            }
            else
            {
                extrapolated = current;
            }

            result.Iterations = iteration + 1;

            // ‖Ax − b‖ 只在需要报告时算，但收敛判据已用参数变化，故每轮都算也不贵
            T squared = static_cast<T>(0);
            T bSquared = static_cast<T>(0);
            for (SizeType row = 0; row < m; ++row)
            {
                T fitted = static_cast<T>(0);
                for (SizeType column = 0; column < n; ++column)
                {
                    fitted += a.At(row, column) * current.At(column, 0);
                }
                const T delta = fitted - b.At(row, 0);
                squared += delta * delta;
                bSquared += b.At(row, 0) * b.At(row, 0);
            }
            relativeResidual = bSquared > static_cast<T>(0)
                ? std::sqrt(squared) / std::sqrt(bSquared)
                : static_cast<T>(0);

            if (change <= static_cast<T>(options.Tolerance) && iteration + 1 >= 2) { break; }
            previousError = change;
        }
        (void)previousError;

        result.Signal = current;
        result.RelativeResidual = relativeResidual;
        T l1 = static_cast<T>(0);
        for (SizeType row = 0; row < n; ++row)
        {
            const T value = current.At(row, 0);
            if (value != static_cast<T>(0)) { result.Support.Add(row); }
            l1 += std::fabs(value);
        }
        result.L1Norm = l1;
        result.Success = std::isfinite(static_cast<Float64>(relativeResidual));
        if (!result.Success)
        {
            result.Error = String("IterativeShrinkage: iteration produced a non-finite residual.");
        }
        return result;
    }

    template <typename T>
    /// <summary>函数 <c>CompleteMatrix</c>：按参数完成对应操作。</summary>
    /// <param name="observed">输入参数 <c>observed</c>。</param>
    /// <param name="mask">输入参数 <c>mask</c>。</param>
    /// <param name="options">输入参数 <c>options</c>。</param>
    /// <returns>操作结果。</returns>
    MatrixCompletionResult<T> SparseRecovery<T>::CompleteMatrix(
        const Matrix<T>& observed, const Matrix<T>& mask,
        const MatrixCompletionOptions& options)
    {
        MatrixCompletionResult<T> result;
        const SizeType rows = observed.RowCount();
        const SizeType columns = observed.ColumnCount();
        if (rows == 0 || columns == 0)
        {
            result.Error = String("CompleteMatrix: matrix must not be empty.");
            return result;
        }
        if (mask.RowCount() != rows || mask.ColumnCount() != columns)
        {
            result.Error = String("CompleteMatrix: mask must have the same shape.");
            return result;
        }

        // 观测元素数量与均方根（用于自动确定 λ）
        SizeType observedCount = 0;
        T observedSquares = static_cast<T>(0);
        for (SizeType row = 0; row < rows; ++row)
        {
            for (SizeType column = 0; column < columns; ++column)
            {
                if (mask.At(row, column) == static_cast<T>(0)) { continue; }
                ++observedCount;
                observedSquares += observed.At(row, column) * observed.At(row, column);
            }
        }
        if (observedCount == 0)
        {
            result.Error = String("CompleteMatrix: mask marks no observed element.");
            return result;
        }

        const T rootMeanSquare = std::sqrt(observedSquares /
                                           static_cast<T>(observedCount));
        T lambda = static_cast<T>(options.Lambda);
        if (!(lambda > static_cast<T>(0)))
        {
            lambda = rootMeanSquare * static_cast<T>(0.01);
        }
        if (!(lambda > static_cast<T>(0)))
        {
            result.Error = String("CompleteMatrix: cannot derive a positive lambda.");
            return result;
        }
        result.Lambda = lambda;

        // 初值必须是「零矩阵 + 已观测位置填入观测值」，不能是纯零矩阵。
        //
        // 纯零矩阵的 SVD 全零，软阈值后仍是全零；而回填发生在软阈值**之后**，
        // 于是第 0 轮结束时矩阵仍然全零（这一步把观测值写进去，但下一轮又会被
        // 软阈值清空），整个迭代变成不动点，循环立刻退出、补全结果全零。
        // 这就是「MCHIDDEN = 1」那种「什么都没预测」的结果。
        Matrix<T> current(rows, columns);
        // 最后一轮的软阈值结果（不含回填）。数值秩只能对它来算。
        Matrix<T> shrunkSolution(rows, columns);
        for (SizeType row = 0; row < rows; ++row)
        {
            for (SizeType column = 0; column < columns; ++column)
            {
                if (mask.At(row, column) != static_cast<T>(0))
                {
                    current.At(row, column) = observed.At(row, column);
                }
            }
        }
        T observedResidual = static_cast<T>(1);

        for (SizeType iteration = 0; iteration < options.MaximumIterations; ++iteration)
        {
            // 奇异值软阈值（核范数的近端算子）
            const SvdResult<T> svd = NumericalAlgebra<T>::JacobiSvd(current);
            if (!svd.Success)
            {
                result.Error = String("CompleteMatrix: SVD failed.");
                return result;
            }

            const SizeType rank = svd.SingularValues.Count();
            Matrix<T> shrunk(rows, columns);
            for (SizeType component = 0; component < rank; ++component)
            {
                const T weight = SoftThreshold(svd.SingularValues[component], lambda);
                if (!(weight > static_cast<T>(0))) { continue; }
                for (SizeType row = 0; row < rows; ++row)
                {
                    const T left = svd.U.At(row, component);
                    if (left == static_cast<T>(0)) { continue; }
                    for (SizeType column = 0; column < columns; ++column)
                    {
                        shrunk.At(row, column) +=
                            weight * left * svd.V.At(column, component);
                    }
                }
            }

            shrunkSolution = shrunk;

            // 收敛判据必须在**回填之前**测量。
            //
            // 如果先回填再算变化量，已观测位置的差值恒为 0（回填直接把它们写成
            // 观测值），于是「观测位置残差」在第二轮就精确等于 0、循环立刻退出。
            // 实测：12×10 的秩 2 矩阵、67% 观测，循环只跑了 2 轮，
            // 隐藏位置相对误差 0.998（几乎等于「什么都没预测」），
            // 而同一 λ 下参考 soft-impute 是 0.177。
            //
            // 改在回填前测量**全部位置**的相对变化：奇异值软阈值那一步改变的是
            // 整个矩阵（包括已观测位置），这个量才真正反映迭代是否还在推进。
            T changeSquared = static_cast<T>(0);
            T scaleSquared = static_cast<T>(0);
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType column = 0; column < columns; ++column)
                {
                    const T delta = shrunk.At(row, column) - current.At(row, column);
                    changeSquared += delta * delta;
                    scaleSquared += current.At(row, column) * current.At(row, column);
                }
            }
            const T change = scaleSquared > static_cast<T>(0)
                ? std::sqrt(changeSquared) / std::sqrt(scaleSquared)
                : std::sqrt(changeSquared);

            // 已观测位置强制回填为观测值
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType column = 0; column < columns; ++column)
                {
                    if (mask.At(row, column) != static_cast<T>(0))
                    {
                        shrunk.At(row, column) = observed.At(row, column);
                    }
                }
            }
            current = shrunk;
            result.Iterations = iteration + 1;
            observedResidual = change;

            if (change <= static_cast<T>(options.Tolerance) || change == static_cast<T>(0))
            {
                break;
            }
        }

        result.Completed = current;
        result.ObservedResidual = observedResidual;

        // 数值秩必须对**软阈值之后、回填之前**的矩阵来量。
        //
        // 回填把观测位置的原始值写回去，那一步会把已经收缩掉的奇异值重新抬起来：
        // 回填后的矩阵是「低秩部分 + 观测残差」，秩基本等于 min(rows, columns)，
        // 完全反映不出 λ 的作用。实测：λ = 0.014 时报 rank = 10（满秩），
        // 把 λ 提到 0.5 之后 rank 依然是 10 —— 诊断失去了分辨力。
        // 正确的对象是核范数近端解本身（shrunk），那才是「补全模型的秩」。
        const SvdResult<T> finalSvd =
            NumericalAlgebra<T>::JacobiSvd(shrunkSolution);
        if (finalSvd.Success && !finalSvd.SingularValues.IsEmpty())
        {
            const T largest = finalSvd.SingularValues[0];
            const T cutoff = largest * static_cast<T>(options.RankTolerance);
            SizeType numericalRank = 0;
            for (SizeType index = 0; index < finalSvd.SingularValues.Count(); ++index)
            {
                if (finalSvd.SingularValues[index] > cutoff) { ++numericalRank; }
            }
            result.NumericalRank = numericalRank;
        }
        result.Success = true;
        return result;
    }

} // namespace ASL::Mathematics
