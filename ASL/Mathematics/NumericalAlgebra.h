#pragma once

// ============================================================================
//  ASL/Mathematics/NumericalAlgebra.h
//  数值代数：迭代特征值 / 全谱 QR / 单边 Jacobi SVD / 条件数 / 最小二乘
//
//  覆盖（Matrix<T>，T = Float64 或可除标量）
//  --------------------------------------------------------------------------
//    * PowerIteration         —— 主特征对（按模最大），含收敛判定；
//    * QrAlgorithmEigen       —— 对称矩阵 shifted QR 全谱特征值
//                                （Wilkinson 位移 + 隐式对称 QR 步）；
//    * JacobiSvd              —— 单边 Jacobi 奇异值分解（小中型稠密矩阵）；
//    * ConditionNumber        —— 1-范数条件数 κ₁(A) = ‖A‖₁·‖A⁻¹‖₁；
//    * LeastSquares           —— 超定方程 min ‖Ax-b‖₂（正规方程 + Cholesky）；
//    * IterativeRefinement    —— 解的迭代精化（残差修正 r = b - Ax）。
//
//  约定
//  --------------------------------------------------------------------------
//    * 不修改入参；失败路径返回 Success=false / 空结果，不抛异常；
//    * 特征值/奇异值一律降序；SVD 返回经济型 U（m×k）、V（n×k），k=min(m,n)；
//    * JacobiSvd 的 V 是分解 A = U·Σ·Vᵀ 中的右奇异向量（列）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "Matrix.h"
#include "MatrixDecomposition.h"
#include "ScalarTraits.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace ASL::Mathematics
{
    /// <summary>幂迭代结果。</summary>
    template <typename T = Float64>
    struct PowerIterationResult
    {
        /// <summary>按模最大的特征值。</summary>
        T EigenValue = ScalarTraits<T>::Zero();
        /// <summary>对应特征向量（已归一化，2-范数）。</summary>
        Matrix<T> EigenVector;
        /// <summary>实际迭代次数。</summary>
        SizeType Iterations = 0;
        /// <summary>是否在容差内收敛。</summary>
        bool Converged = false;
    };

    /// <summary>SVD 分解结果（经济型）。</summary>
    template <typename T = Float64>
    struct SvdResult
    {
        /// <summary>奇异值（降序，长度 k = min(m, n)）。</summary>
        Collections::List<T> SingularValues;
        /// <summary>左奇异向量 m×k（列对应 SingularValues[k]）。</summary>
        Matrix<T> U;
        /// <summary>右奇异向量 n×k（A = U·Σ·Vᵀ）。</summary>
        Matrix<T> V;
        /// <summary>分解是否成功。</summary>
        bool Success = false;
    };

    /// <summary>最小二乘结果。</summary>
    template <typename T = Float64>
    struct LeastSquaresResult
    {
        /// <summary>解 x（长度 = A 的列数）。</summary>
        Matrix<T> Solution;
        /// <summary>残差向量 b - A·x。</summary>
        Matrix<T> Residuals;
        /// <summary>残差 2-范数 ‖b - A·x‖₂。</summary>
        T ResidualNorm = ScalarTraits<T>::Zero();
        /// <summary>求解是否成功（A 列满秩且 AᵀA 正定）。</summary>
        bool Success = false;
    };

    /// <summary>数值代数静态门面。</summary>
    template <typename T = Float64>
    class NumericalAlgebra final
    {
    public:
        /// <summary>构造 <c>NumericalAlgebra</c>：按参数初始化实例。</summary>
        NumericalAlgebra() = delete;

        /// <summary>2-范数。</summary>
        /// <param name="values">分量。</param>
        /// <returns>‖v‖₂。</returns>
        [[nodiscard]] static T EuclideanNorm(const Collections::List<T>& values)
        {
            T sum = ScalarTraits<T>::Zero();
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                sum = sum + values[i] * values[i];
            }
            return ScalarTraits<T>::Sqrt(sum);
        }

        /// <summary>
        /// 幂迭代：求按模最大的特征对。初值取全 1 向量；
        /// 收敛判据 = 相邻两次 Rayleigh 商之差小于容差。
        /// </summary>
        /// <param name="matrix">方阵（n×n）。</param>
        /// <param name="maxIterations">迭代上限。</param>
        /// <param name="tolerance">特征值变化容差（相对）。</param>
        /// <returns>主特征对。</returns>
        [[nodiscard]] static PowerIterationResult<T> PowerIteration(const Matrix<T>& matrix,
                                                                    SizeType maxIterations = 1000,
                                                                    double tolerance = 1e-12)
        {
            PowerIterationResult<T> result;
            const SizeType n = matrix.RowCount();
            if (n == 0 || n != matrix.ColumnCount())
            {
                return result;
            }

            Matrix<T> vector = Matrix<T>::Zero(n, 1);
            for (SizeType i = 0; i < n; ++i)
            {
                vector.At(i, 0) = ScalarTraits<T>::FromDouble(1.0);
            }
            T previousValue = ScalarTraits<T>::Zero();
            for (SizeType iteration = 0; iteration < maxIterations; ++iteration)
            {
                Matrix<T> next = Multiply(matrix, vector);
                T norm = ScalarTraits<T>::Zero();
                for (SizeType i = 0; i < n; ++i)
                {
                    norm = norm + next.At(i, 0) * next.At(i, 0);
                }
                norm = ScalarTraits<T>::Sqrt(norm);
                if (norm == ScalarTraits<T>::Zero())
                {
                    // 全 1 向量恰好落在零空间：换成单位向量重启
                    vector = Matrix<T>::Zero(n, 1);
                    vector.At(0, 0) = ScalarTraits<T>::One();
                    continue;
                }
                for (SizeType i = 0; i < n; ++i)
                {
                    vector.At(i, 0) = next.At(i, 0) / norm;
                }
                // Rayleigh 商 λ = vᵀ A v（v 已归一）
                const Matrix<T> product = Multiply(matrix, vector);
                T rayleigh = ScalarTraits<T>::Zero();
                for (SizeType i = 0; i < n; ++i)
                {
                    rayleigh = rayleigh + vector.At(i, 0) * product.At(i, 0);
                }
                result.EigenValue = rayleigh;
                result.Iterations = iteration + 1;
                const T delta = ScalarTraits<T>::Abs(rayleigh - previousValue);
                previousValue = rayleigh;
                if (iteration > 0 && ScalarTraits<T>::ToDouble(delta) <
                                         tolerance * (1.0 + ScalarTraits<T>::ToDouble(
                                             ScalarTraits<T>::Abs(rayleigh))))
                {
                    result.Converged = true;
                    break;
                }
            }
            result.EigenVector = vector;
            return result;
        }

        /// <summary>
        /// 对称矩阵 shifted QR 全谱特征值（Wilkinson 位移）。
        /// 每步做隐式对称 QR：Hessenberg 化后 bull-head 结构使对称阵一步三对角化，
        /// 简化实现直接对全矩阵做带位移的正交相似迭代（n 小时足够）。
        /// </summary>
        /// <param name="matrix">对称方阵。</param>
        /// <param name="maxSweeps">QR 步上限。</param>
        /// <returns>降序特征值。</returns>
        [[nodiscard]] static Collections::List<T> QrAlgorithmEigen(const Matrix<T>& matrix,
                                                                   SizeType maxSweeps = 500)
        {
            const SizeType n = matrix.RowCount();
            Collections::List<T> eigenValues;
            if (n == 0 || n != matrix.ColumnCount())
            {
                return eigenValues;
            }
            // 工作副本（会逐步收缩成上三角）
            Matrix<T> work = matrix;
            SizeType activeSize = n;
            std::vector<T> diagonal(n, ScalarTraits<T>::Zero());
            SizeType totalSteps = 0;

            while (activeSize > 0 && totalSteps < maxSweeps * n)
            {
                if (activeSize == 1)
                {
                    diagonal[activeSize - 1] = work.At(0, 0);
                    --activeSize;
                    continue;
                }
                // 次对角收敛判定：找当前活动块 [0, activeSize) 内**最靠底**的
                // 可忽略次对角元（|a[k,k-1]| <= eps*(|a[k-1,k-1]|+|a[k,k]|)）。
                SizeType split = 0;
                for (SizeType k = activeSize - 1; k >= 1; --k)
                {
                    const T threshold =
                        ScalarTraits<T>::FromDouble(1e-14) *
                        (ScalarTraits<T>::Abs(work.At(k - 1, k - 1)) +
                         ScalarTraits<T>::Abs(work.At(k, k)));
                    if (ScalarTraits<T>::Abs(work.At(k, k - 1)) <=
                        (threshold == ScalarTraits<T>::Zero()
                             ? ScalarTraits<T>::FromDouble(1e-14)
                             : threshold))
                    {
                        split = k;
                        break;
                    }
                }

                if (split == activeSize - 1)
                {
                    // 只有**底部**次对角元可忽略时，末位对角元才是已收敛的
                    // 特征值——初版在内部次对角元可忽略时也记末位（它仍与
                    // 邻块耦合，不是特征值），块对角阵会返回错误谱。
                    diagonal[activeSize - 1] = work.At(activeSize - 1, activeSize - 1);
                    --activeSize;
                    continue;
                }

                // 内部分割：尾部块 [split, activeSize) 已与前导部分解耦，
                // QR 位移只作用于该子块（初版对整个前导块做 QR，会把已解耦
                // 的前导部分混进迭代）。
                const SizeType blockStart = split;
                const SizeType blockSize = activeSize - blockStart;

                // Wilkinson 位移：尾 2×2 [[a,b],[b,c]] 的特征值中最靠近 c 的
                // 一个，稳定形式 c - b²/(d + sign(d)·s)（d = (a-c)/2，s =
                // sqrt(d²+b²)）。初版公式给出的值连尾块特征值都不是，
                // 系统性选择最劣位移导致收敛从三次退化为线性。
                const SizeType last = activeSize - 1;
                const T a = work.At(last - 1, last - 1);
                const T b = work.At(last - 1, last);
                const T c = work.At(last, last);
                const T d = (a - c) / ScalarTraits<T>::FromDouble(2.0);
                const T s = ScalarTraits<T>::Sqrt(d * d + b * b);
                const T shift = (d >= ScalarTraits<T>::Zero())
                                    ? c - b * b / (d + s)
                                    : c + b * b / (s - d);

                Matrix<T> active = Matrix<T>::Zero(blockSize, blockSize);
                for (SizeType i = 0; i < blockSize; ++i)
                {
                    for (SizeType j = 0; j < blockSize; ++j)
                    {
                        active.At(i, j) = work.At(blockStart + i, blockStart + j);
                    }
                    active.At(i, i) = active.At(i, i) - shift;
                }
                const QrResult<T> qr = MatrixDecomposition<T>::HouseholderQr(active);
                const Matrix<T> next = Multiply(qr.R, qr.Q);
                for (SizeType i = 0; i < blockSize; ++i)
                {
                    for (SizeType j = 0; j < blockSize; ++j)
                    {
                        work.At(blockStart + i, blockStart + j) =
                            next.At(i, j) + (i == j ? shift : ScalarTraits<T>::Zero());
                    }
                }
                ++totalSteps;
            }
            if (activeSize != 0)
            {
                // 未完全收敛：把残余对角元也填入（尽力而为，调用方可用 JacobiEigen 校验）
                for (SizeType i = 0; i < activeSize; ++i)
                {
                    diagonal[i] = work.At(i, i);
                }
            }
            std::sort(diagonal.begin(), diagonal.end(),
                      [](T left, T right) { return left > right; });
            for (SizeType i = 0; i < n; ++i)
            {
                eigenValues.Add(diagonal[i]);
            }
            return eigenValues;
        }

        /// <summary>
        /// 单边 Jacobi SVD：正交化 A 的列得到 A = U·Σ·Vᵀ。
        /// 适合小中型稠密矩阵（O(k·n²) 每扫描，数值稳定）。
        /// </summary>
        /// <param name="matrix">m×n 矩阵（m ≥ n 时最佳；m &lt; n 转置处理）。</param>
        /// <param name="maxSweeps">Jacobi 扫描上限。</param>
        /// <returns>经济型分解。</returns>
        [[nodiscard]] static SvdResult<T> JacobiSvd(const Matrix<T>& matrix,
                                                    SizeType maxSweeps = 60)
        {
            SvdResult<T> result;
            const SizeType m = matrix.RowCount();
            const SizeType n = matrix.ColumnCount();
            if (m == 0 || n == 0)
            {
                return result;
            }

            // 统一为"列数 <= 行数"的形状（否则分解转置再换回来）
            const bool transposed = n > m;
            const Matrix<T> base = transposed ? matrix.Transpose() : matrix;
            const SizeType rows = base.RowCount();
            const SizeType columns = base.ColumnCount();

            Matrix<T> work = base;
            Matrix<T> rightVectors = Matrix<T>::Identity(columns);
            // 收敛判据必须相对矩阵自身尺度。offDiagonal 是列内积的绝对值之和，
            // 量级为 O(||A||^2)，所以用「列范数平方和」作相对基准，
            // 而不是 1e-14 这类绝对量——否则任何条目 <= 1e-7 的矩阵
            // 都会在第一轮扫描后就被判定收敛，U/V 尚未正交。
            T columnNormSquare = ScalarTraits<T>::Zero();
            for (SizeType j = 0; j < columns; ++j)
            {
                for (SizeType i = 0; i < rows; ++i)
                {
                    columnNormSquare += work.At(i, j) * work.At(i, j);
                }
            }
            const T offDiagonalTolerance =
                columnNormSquare * ScalarTraits<T>::Epsilon() *
                ScalarTraits<T>::FromSize(columns > 1 ? columns : 1);
            for (SizeType sweep = 0; sweep < maxSweeps; ++sweep)
            {
                T offDiagonal = ScalarTraits<T>::Zero();
                for (SizeType p = 0; p < columns; ++p)
                {
                    for (SizeType q = p + 1; q < columns; ++q)
                    {
                        T alpha = ScalarTraits<T>::Zero();
                        T beta = ScalarTraits<T>::Zero();
                        T gamma = ScalarTraits<T>::Zero();
                        for (SizeType i = 0; i < rows; ++i)
                        {
                            const T ap = work.At(i, p);
                            const T aq = work.At(i, q);
                            alpha = alpha + ap * ap;
                            beta = beta + aq * aq;
                            gamma = gamma + ap * aq;
                        }
                        offDiagonal = offDiagonal +
                                      ScalarTraits<T>::Abs(gamma);
                        if (ScalarTraits<T>::Abs(gamma) <=
                            ScalarTraits<T>::FromDouble(1e-15) *
                                ScalarTraits<T>::Sqrt(alpha * beta))
                        {
                            continue;
                        }
                        // Jacobi 旋转零化 (p,q) 列内积
                        const T zeta = (beta - alpha) /
                                       (ScalarTraits<T>::FromDouble(2.0) * gamma);
                        const T t = (zeta >= ScalarTraits<T>::Zero() ? ScalarTraits<T>::One()
                                                                     : ScalarTraits<T>::FromDouble(-1.0)) /
                                    (ScalarTraits<T>::Abs(zeta) +
                                     ScalarTraits<T>::Sqrt(ScalarTraits<T>::One() + zeta * zeta));
                        const T cosine = ScalarTraits<T>::One() /
                                         ScalarTraits<T>::Sqrt(ScalarTraits<T>::One() + t * t);
                        const T sine = cosine * t;
                        for (SizeType i = 0; i < rows; ++i)
                        {
                            const T tp = work.At(i, p);
                            const T tq = work.At(i, q);
                            work.At(i, p) = cosine * tp - sine * tq;
                            work.At(i, q) = sine * tp + cosine * tq;
                        }
                        for (SizeType i = 0; i < columns; ++i)
                        {
                            const T vp = rightVectors.At(i, p);
                            const T vq = rightVectors.At(i, q);
                            rightVectors.At(i, p) = cosine * vp - sine * vq;
                            rightVectors.At(i, q) = sine * vp + cosine * vq;
                        }
                    }
                }
                if (offDiagonal <= offDiagonalTolerance)
                {
                    break;
                }
            }

            // 奇异值 = 列范数；U 列 = 归一化后的 work 列
            std::vector<std::pair<T, SizeType>> order(columns);
            for (SizeType j = 0; j < columns; ++j)
            {
                T norm = ScalarTraits<T>::Zero();
                for (SizeType i = 0; i < rows; ++i)
                {
                    norm = norm + work.At(i, j) * work.At(i, j);
                }
                order[j] = std::make_pair(ScalarTraits<T>::Sqrt(norm), j);
            }
            std::sort(order.begin(), order.end(),
                      [](const std::pair<T, SizeType>& left, const std::pair<T, SizeType>& right)
                      { return left.first > right.first; });

            const SizeType k = columns;
            result.SingularValues.Resize(k);
            // base 的分解：base = U'·Σ·V'ᵀ（U' = rows×k = work 列归一化，
            // V' = rightVectors = columns×k）
            result.U = Matrix<T>::Zero(rows, k);
            result.V = Matrix<T>::Zero(rightVectors.RowCount(), k);
            for (SizeType slot = 0; slot < k; ++slot)
            {
                const SizeType source = order[slot].second;
                result.SingularValues[slot] = order[slot].first;
                const T norm = order[slot].first;
                for (SizeType i = 0; i < rows; ++i)
                {
                    result.U.At(i, slot) =
                        norm == ScalarTraits<T>::Zero()
                            ? ScalarTraits<T>::Zero()
                            : work.At(i, source) / norm;
                }
                for (SizeType i = 0; i < rightVectors.RowCount(); ++i)
                {
                    result.V.At(i, slot) = rightVectors.At(i, source);
                }
            }
            if (transposed)
            {
                // A = baseᵀ = (U'·Σ·V'ᵀ)ᵀ = V'·Σ·U'ᵀ → 交换左右奇异向量。
                // 交换后形状已正确：U = V'（m×k = 原矩阵行数×k），
                // V = U'（n×k = 原矩阵列数×k），无需再做转置修正。
                std::swap(result.U, result.V);
            }
            result.Success = true;
            return result;
        }

        /// <summary>1-范数条件数 κ₁(A) = ‖A‖₁·‖A⁻¹‖₁（病态时返回无穷大标签值）。</summary>
        /// <param name="matrix">非奇异方阵。</param>
        /// <returns>条件数；矩阵奇异返回 0（调用方应先判奇异性）。</returns>
        [[nodiscard]] static T ConditionNumber(const Matrix<T>& matrix)
        {
            if (matrix.RowCount() == 0 ||
                matrix.RowCount() != matrix.ColumnCount())
            {
                return ScalarTraits<T>::Zero();
            }
            T normA = ScalarTraits<T>::Zero();
            for (SizeType column = 0; column < matrix.ColumnCount(); ++column)
            {
                T columnSum = ScalarTraits<T>::Zero();
                for (SizeType row = 0; row < matrix.RowCount(); ++row)
                {
                    columnSum = columnSum + ScalarTraits<T>::Abs(matrix.At(row, column));
                }
                normA = columnSum > normA ? columnSum : normA;
            }
            Matrix<T> inverse;
            if (!matrix.TryInverse(inverse))
            {
                return ScalarTraits<T>::Zero();
            }
            T normInverse = ScalarTraits<T>::Zero();
            for (SizeType column = 0; column < inverse.ColumnCount(); ++column)
            {
                T columnSum = ScalarTraits<T>::Zero();
                for (SizeType row = 0; row < inverse.RowCount(); ++row)
                {
                    columnSum = columnSum + ScalarTraits<T>::Abs(inverse.At(row, column));
                }
                normInverse = columnSum > normInverse ? columnSum : normInverse;
            }
            return normA * normInverse;
        }

        /// <summary>
        /// 最小二乘 min ‖Ax - b‖₂（正规方程 AᵀA·x = Aᵀb + Cholesky）。
        /// </summary>
        /// <param name="matrixA">m×n 系数矩阵（m ≥ n）。</param>
        /// <param name="vectorB">m×1 观测向量。</param>
        /// <returns>解、残差与残差范数。</returns>
        [[nodiscard]] static LeastSquaresResult<T> LeastSquares(const Matrix<T>& matrixA,
                                                                const Matrix<T>& vectorB)
        {
            LeastSquaresResult<T> result;
            const SizeType m = matrixA.RowCount();
            const SizeType n = matrixA.ColumnCount();
            if (m == 0 || n == 0 || vectorB.RowCount() != m || vectorB.ColumnCount() != 1)
            {
                return result;
            }
            const Matrix<T> transpose = matrixA.Transpose();
            const Matrix<T> normal = Multiply(transpose, matrixA);
            const Matrix<T> rightHand = Multiply(transpose, vectorB);
            Matrix<T> solution;
            if (!normal.TrySolve(rightHand, solution))
            {
                return result;
            }
            result.Solution = solution;
            result.Residuals = vectorB - Multiply(matrixA, solution);
            T residualNorm = ScalarTraits<T>::Zero();
            for (SizeType i = 0; i < m; ++i)
            {
                residualNorm = residualNorm +
                               result.Residuals.At(i, 0) * result.Residuals.At(i, 0);
            }
            result.ResidualNorm = ScalarTraits<T>::Sqrt(residualNorm);
            result.Success = true;
            return result;
        }

        /// <summary>
        /// 迭代精化：以当前解出发做若干轮残差修正（提升病态问题的有效精度）。
        /// A 为方阵时直接解 A·δ = r；长方阵（最小二乘解）时经正规方程
        /// (AᵀA)·δ = Aᵀr 求 δ。
        /// </summary>
        /// <param name="matrixA">系数矩阵（方阵或 m&gt;n 长方阵）。</param>
        /// <param name="vectorB">右端项。</param>
        /// <param name="solution">初始解（长度 = A 的列数）。</param>
        /// <param name="rounds">精化轮数。</param>
        /// <returns>精化后的解。</returns>
        [[nodiscard]] static Matrix<T> IterativeRefinement(const Matrix<T>& matrixA,
                                                           const Matrix<T>& vectorB,
                                                           const Matrix<T>& solution,
                                                           SizeType rounds = 2)
        {
            Matrix<T> current = solution;
            for (SizeType round = 0; round < rounds; ++round)
            {
                const Matrix<T> residual = vectorB - Multiply(matrixA, current);
                Matrix<T> correction;
                bool solved = false;
                if (matrixA.RowCount() == matrixA.ColumnCount())
                {
                    solved = matrixA.TrySolve(residual, correction);
                }
                else
                {
                    const Matrix<T> transpose = matrixA.Transpose();
                    solved = Multiply(transpose, matrixA)
                                 .TrySolve(Multiply(transpose, residual), correction);
                }
                if (!solved)
                {
                    return current;
                }
                current = current + correction;
            }
            return current;
        }

    public:
        /// <summary>矩阵乘法（本地实现，避免依赖 Matrix::operator* 的具体命名）。</summary>
        /// <param name="left">左矩阵 m×k。</param>
        /// <param name="right">右矩阵 k×n。</param>
        /// <returns>m×n 乘积。</returns>
        [[nodiscard]] static Matrix<T> Multiply(const Matrix<T>& left, const Matrix<T>& right)
        {
            const SizeType m = left.RowCount();
            const SizeType k = left.ColumnCount();
            const SizeType n = right.ColumnCount();
            Matrix<T> product = Matrix<T>::Zero(m, n);
            for (SizeType i = 0; i < m; ++i)
            {
                for (SizeType t = 0; t < k; ++t)
                {
                    const T factor = left.At(i, t);
                    if (factor == ScalarTraits<T>::Zero())
                    {
                        continue;
                    }
                    for (SizeType j = 0; j < n; ++j)
                    {
                        product.At(i, j) = product.At(i, j) + factor * right.At(t, j);
                    }
                }
            }
            return product;
        }
    };
}  // namespace ASL::Mathematics
