#pragma once

// ============================================================================
//  ASL/Mathematics/MatrixDecomposition.h
//  稠密矩阵分解（配合 Mathematics/Matrix.h，LAPACK 风格的轻量子集）
//
//  内容
//  --------------------------------------------------------------------------
//    LuDecompose / TryLu / SolveLu  —— 部分主元 LU（P·A = L·U），含行列式
//    Cholesky / TryCholesky         —— 对称正定矩阵的 L·Lᵀ
//    HouseholderQr                  —— Householder 反射 QR（支持 m≥n 的长方阵）
//    JacobiEigen                    —— 对称矩阵的 Jacobi 旋转求全部特征对
//
//  约定
//  --------------------------------------------------------------------------
//    * 全部作用于 Matrix&lt;T&gt;，行主序、值语义，不修改入参；
//    * 奇异 / 非正定 / 非对称 / 非方阵由 Try* 返回 false、由正式接口抛
//      InvalidOperationException，不返回「看起来像答案」的结果；
//    * JacobiEigen 返回的特征值降序排列，Vectors 的第 k 列是对应特征向量；
//    * 浮点容差统一 ScalarTraits<T>::FromDouble(1e-12)（奇异判定），旋转收敛阈值 1e-15。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "ScalarTraits.h"
#include "../Runtime/Exceptions.h"
#include "Matrix.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>带主元的 LU 分解结果。</summary>
    template <typename T = Float64>
    struct LuResult
    {
        /// <summary>单位下三角 L。</summary>
        Matrix<T> Lower;
        /// <summary>上三角 U。</summary>
        Matrix<T> Upper;
        /// <summary>行置换：结果满足 P·A = L·U，P 把原第 Pivots[i] 行放到第 i 行。</summary>
        Collections::List<SizeType> Pivots;
        /// <summary>行列式（含置换符号）。</summary>
        T Determinant = ScalarTraits<T>::Zero();
        /// <summary>分解是否成功。</summary>
        bool Success = false;
    };

    /// <summary>Cholesky 分解结果。</summary>
    template <typename T = Float64>
    struct CholeskyResult
    {
        /// <summary>下三角 L，满足 L·Lᵀ = A。</summary>
        Matrix<T> Lower;
        /// <summary>分解是否成功。</summary>
        bool Success = false;
    };

    /// <summary>QR 分解结果。</summary>
    template <typename T = Float64>
    struct QrResult
    {
        /// <summary>正交矩阵 Q（m×m）。</summary>
        Matrix<T> Q;
        /// <summary>上三角矩阵 R（m×n）。</summary>
        Matrix<T> R;
    };

    /// <summary>对称矩阵特征分解结果。</summary>
    template <typename T = Float64>
    struct EigenResult
    {
        /// <summary>特征向量矩阵，第 k 列对应 Values[k]。</summary>
        Matrix<T> Vectors;
        /// <summary>降序特征值。</summary>
        Collections::List<T> Values;
        /// <summary>执行的旋转扫描轮数。</summary>
        SizeType Sweeps = 0;
    };

    /// <summary>矩阵分解静态门面。</summary>
    template <typename T = Float64>
    class MatrixDecomposition final
    {
    private:
        /// <summary>浮点容差（绝对量，仅用于与尺度无关的场合）。</summary>
        /// <returns>容差值。</returns>
        [[nodiscard]] static constexpr T Tolerance() noexcept { return ScalarTraits<T>::FromDouble(1e-12); }

        /// <summary>按矩阵尺度缩放的判零阈值。</summary>
        /// <param name="matrix">参考矩阵。</param>
        /// <returns>eps · ‖A‖<sub>max</sub> · n 量级的阈值。</returns>
        /// <remarks>
        /// 分解与求解必须用这个阈值，而不是 <c>Tolerance()</c>。
        /// 理由：对 A 整体乘一个常数不改变「是否奇异 / 是否正定」，
        /// 绝对阈值会让同一个矩阵在缩放后得到不同结论
        /// （例如 1e-13·I 被判为奇异，而 1.0·I 正常）。
        /// 全零矩阵的 <c>maxAbs</c> 为 0，此处阈值也为 0，
        /// 于是「精确零」判据与原来的行为一致。
        /// </remarks>
        [[nodiscard]] static T ScaledTolerance(const Matrix<T>& matrix) noexcept
        {
            const T scale = matrix.MaxAbs();
            if (!(scale > ScalarTraits<T>::Zero())) { return ScalarTraits<T>::Zero(); }
            const SizeType dimension = matrix.RowCount() > matrix.ColumnCount()
                                           ? matrix.RowCount() : matrix.ColumnCount();
            return ScalarTraits<T>::Epsilon() * scale * ScalarTraits<T>::FromSize(dimension);
        }

        /// <summary>要求矩阵为非空方阵。</summary>
        /// <param name="matrix">输入矩阵。</param>
        /// <returns>阶数。</returns>
        [[nodiscard]] static SizeType RequireSquare(const Matrix<T>& matrix)
        {
            const SizeType n = matrix.RowCount();
            if (n == 0 || n != matrix.ColumnCount())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("matrix must be square");
            }
            return n;
        }

        /// <summary>LU 核心（Doolittle + 部分主元）。</summary>
        /// <param name="input">输入矩阵。</param>
        /// <param name="result">结果输出。</param>
        /// <returns>非奇异时 true。</returns>
        static bool LuCore(const Matrix<T>& input, LuResult<T>& result)
        {
            const SizeType n = RequireSquare(input);
            Matrix<T> work = input;
            // 奇异判据必须相对矩阵自身尺度：一致缩放不应改变结论。
            const T scaledTolerance = ScaledTolerance(input);
            std::vector<SizeType> permutation(n);
            for (SizeType i = 0; i < n; ++i) { permutation[i] = i; }
            SizeType swapCount = 0;
            for (SizeType k = 0; k < n; ++k)
            {
                SizeType pivot = k;
                for (SizeType r = k + 1; r < n; ++r)
                {
                    if (ScalarTraits<T>::Abs(work(r, k)) > ScalarTraits<T>::Abs(work(pivot, k))) { pivot = r; }
                }
                if (ScalarTraits<T>::Abs(work(pivot, k)) <= scaledTolerance) { return false; }
                if (pivot != k)
                {
                    for (SizeType c = 0; c < n; ++c)
                    {
                        const T temp = work(k, c);
                        work(k, c) = work(pivot, c);
                        work(pivot, c) = temp;
                    }
                    std::swap(permutation[k], permutation[pivot]);
                    ++swapCount;
                }
                for (SizeType r = k + 1; r < n; ++r)
                {
                    work(r, k) /= work(k, k);
                    for (SizeType c = k + 1; c < n; ++c)
                    {
                        work(r, c) -= work(r, k) * work(k, c);
                    }
                }
            }
            Matrix<T> lower = Matrix<T>::Identity(n);
            Matrix<T> upper(n, n);
            for (SizeType r = 0; r < n; ++r)
            {
                for (SizeType c = 0; c < n; ++c)
                {
                    if (r > c) { lower(r, c) = work(r, c); }
                    else { upper(r, c) = work(r, c); }
                }
            }
            T determinant = (swapCount % 2 == 0) ? ScalarTraits<T>::One() : (ScalarTraits<T>::Zero() - ScalarTraits<T>::One());
            for (SizeType i = 0; i < n; ++i) { determinant *= upper(i, i); }
            result.Lower = lower;
            result.Upper = upper;
            result.Pivots = Collections::List<SizeType>();
            for (SizeType i = 0; i < n; ++i) { result.Pivots.Add(permutation[i]); }
            result.Determinant = determinant;
            result.Success = true;
            return true;
        }

        /// <summary>Cholesky 核心。</summary>
        /// <param name="input">输入矩阵。</param>
        /// <param name="result">结果输出。</param>
        /// <returns>正定时 true。</returns>
        static bool CholeskyCore(const Matrix<T>& input, CholeskyResult<T>& result)
        {
            const SizeType n = RequireSquare(input);
            // 对称性判据也必须是相对的：1e-10 的绝对门限会让
            // 1e-10 量级的非对称部分在 1e-6 量级的对称部分旁溜过去。
            const T symmetryTolerance = ScaledTolerance(input);
            for (SizeType r = 0; r < n; ++r)
            {
                for (SizeType c = 0; c < r; ++c)
                {
                    if (ScalarTraits<T>::Abs(input(r, c) - input(c, r)) > symmetryTolerance)
                    {
                        return false;
                    }
                }
            }
            // 正定性判据：用矩阵自身的尺度，而不是 1e-12 绝对量。
            const T positiveTolerance = ScaledTolerance(input);
            Matrix<T> lower(n, n);
            for (SizeType i = 0; i < n; ++i)
            {
                for (SizeType j = 0; j <= i; ++j)
                {
                    T sum = input(i, j);
                    for (SizeType k = 0; k < j; ++k)
                    {
                        sum -= lower(i, k) * lower(j, k);
                    }
                    if (i == j)
                    {
                        if (!(sum > positiveTolerance)) { return false; }
                        lower(i, j) = ScalarTraits<T>::Sqrt(sum);
                    }
                    else
                    {
                        lower(i, j) = sum / lower(j, j);
                    }
                }
            }
            result.Lower = lower;
            result.Success = true;
            return true;
        }

    public:
        /// <summary>尝试部分主元 LU 分解。</summary>
        /// <param name="matrix">方阵。</param>
        /// <param name="result">结果输出。</param>
        /// <returns>非奇异时 true。</returns>
        [[nodiscard]] static bool TryLu(const Matrix<T>& matrix, LuResult<T>& result)
        {
            return LuCore(matrix, result);
        }

        /// <summary>部分主元 LU 分解；奇异时抛异常。</summary>
        /// <param name="matrix">方阵。</param>
        /// <returns>分解结果。</returns>
        [[nodiscard]] static LuResult<T> LuDecompose(const Matrix<T>& matrix)
        {
            LuResult<T> result;
            if (!LuCore(matrix, result))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("matrix is singular");
            }
            return result;
        }

        /// <summary>用 LU 结果解线性方程组 A·x = b。</summary>
        /// <param name="decomposition">LU 分解结果。</param>
        /// <param name="right">右端向量。</param>
        /// <returns>解向量。</returns>
        [[nodiscard]] static Collections::List<T> SolveLu(
            const LuResult<T>& decomposition, const Collections::List<T>& right)
        {
            if (!decomposition.Success)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("LU decomposition is invalid");
            }
            const SizeType n = decomposition.Upper.RowCount();
            if (right.Count() != n)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("right");
            }
            std::vector<T> intermediate(n, ScalarTraits<T>::Zero());
            for (SizeType i = 0; i < n; ++i)
            {
                T value = right[decomposition.Pivots[i]];
                for (SizeType j = 0; j < i; ++j)
                {
                    value -= decomposition.Lower(i, j) * intermediate[j];
                }
                intermediate[i] = value;
            }
            std::vector<T> solution(n, ScalarTraits<T>::Zero());
            for (SizeType i = n; i > 0; --i)
            {
                const SizeType row = i - 1;
                T value = intermediate[row];
                for (SizeType c = row + 1; c < n; ++c)
                {
                    value -= decomposition.Upper(row, c) * solution[c];
                }
                solution[row] = value / decomposition.Upper(row, row);
            }
            Collections::List<T> result;
            for (SizeType i = 0; i < n; ++i) { result.Add(solution[i]); }
            return result;
        }

        /// <summary>尝试 Cholesky 分解。</summary>
        /// <param name="matrix">对称矩阵。</param>
        /// <param name="result">结果输出。</param>
        /// <returns>正定时 true。</returns>
        [[nodiscard]] static bool TryCholesky(const Matrix<T>& matrix,
                                              CholeskyResult<T>& result)
        {
            return CholeskyCore(matrix, result);
        }

        /// <summary>Cholesky 分解；非正定时抛异常。</summary>
        /// <param name="matrix">对称正定矩阵。</param>
        /// <returns>分解结果。</returns>
        [[nodiscard]] static CholeskyResult<T> Cholesky(const Matrix<T>& matrix)
        {
            CholeskyResult<T> result;
            if (!CholeskyCore(matrix, result))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("matrix is not positive definite");
            }
            return result;
        }

        /// <summary>Householder 反射 QR 分解（要求行数 ≥ 列数）。</summary>
        /// <param name="matrix">m×n 矩阵，m ≥ n。</param>
        /// <returns>Q（m×m）与 R（m×n）。</returns>
        [[nodiscard]] static QrResult<T> HouseholderQr(const Matrix<T>& matrix)
        {
            const SizeType m = matrix.RowCount();
            const SizeType n = matrix.ColumnCount();
            if (m == 0 || n == 0 || m < n)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("matrix must be m x n with m >= n");
            }
            Matrix<T> r = matrix;
            Matrix<T> q = Matrix<T>::Identity(m);
            for (SizeType k = 0; k < n; ++k)
            {
                T squareNorm = ScalarTraits<T>::Zero();
                for (SizeType i = k; i < m; ++i) { squareNorm += r(i, k) * r(i, k); }
                const T norm = ScalarTraits<T>::Sqrt(squareNorm);
                if (norm < Tolerance()) { continue; }
                std::vector<T> reflector(m - k, ScalarTraits<T>::Zero());
                for (SizeType i = k; i < m; ++i) { reflector[i - k] = r(i, k); }
                const T alpha = reflector[0] > ScalarTraits<T>::Zero() ? -norm : norm;
                reflector[0] -= alpha;
                T reflectorNorm = ScalarTraits<T>::Zero();
                for (T value : reflector) { reflectorNorm += value * value; }
                if (reflectorNorm < Tolerance()) { continue; }
                for (SizeType column = k; column < n; ++column)
                {
                    T dot = ScalarTraits<T>::Zero();
                    for (SizeType i = k; i < m; ++i)
                    {
                        dot += reflector[i - k] * r(i, column);
                    }
                    const T factor = ScalarTraits<T>::FromDouble(2.0) * dot / reflectorNorm;
                    for (SizeType i = k; i < m; ++i)
                    {
                        r(i, column) -= factor * reflector[i - k];
                    }
                }
                for (SizeType row = 0; row < m; ++row)
                {
                    T dot = ScalarTraits<T>::Zero();
                    for (SizeType i = k; i < m; ++i)
                    {
                        dot += q(row, i) * reflector[i - k];
                    }
                    const T factor = ScalarTraits<T>::FromDouble(2.0) * dot / reflectorNorm;
                    for (SizeType i = k; i < m; ++i)
                    {
                        q(row, i) -= factor * reflector[i - k];
                    }
                }
            }
            // 清理下三角的数值残差
            for (SizeType i = 1; i < m; ++i)
            {
                for (SizeType j = 0; j < i && j < n; ++j) { r(i, j) = ScalarTraits<T>::Zero(); }
            }
            QrResult<T> result;
            result.Q = q;
            result.R = r;
            return result;
        }

        /// <summary>对称矩阵的 Jacobi 特征分解（全部特征值与特征向量）。</summary>
        /// <param name="matrix">实对称方阵。</param>
        /// <param name="maxSweeps">最大扫描轮数。</param>
        /// <returns>降序特征对。</returns>
        [[nodiscard]] static EigenResult<T> JacobiEigen(const Matrix<T>& matrix,
                                                     SizeType maxSweeps = 100)
        {
            const SizeType n = RequireSquare(matrix);
            // 对称性与收敛判据都相对矩阵自身尺度：1e-10 / 1e-30 / 1e-18
            // 这类绝对量会把 1e-16 量级的对称矩阵当成「已对角」直接返回，
            // 也会在同一矩阵整体缩放后给出不同结论。
            const T scaledTolerance = ScaledTolerance(matrix);
            for (SizeType r = 0; r < n; ++r)
            {
                for (SizeType c = 0; c < r; ++c)
                {
                    if (ScalarTraits<T>::Abs(matrix(r, c) - matrix(c, r)) > scaledTolerance)
                    {
                        Runtime::ThrowHelpers::ThrowInvalidOperation("matrix must be symmetric");
                    }
                }
            }
            Matrix<T> work = matrix;
            Matrix<T> vectors = Matrix<T>::Identity(n);
            const T offDiagonalTolerance = scaledTolerance * scaledTolerance;
            SizeType sweeps = 0;
            for (SizeType sweep = 0; sweep < maxSweeps; ++sweep)
            {
                sweeps = sweep + 1;
                T offDiagonal = ScalarTraits<T>::Zero();
                for (SizeType p = 0; p < n; ++p)
                {
                    for (SizeType q = p + 1; q < n; ++q)
                    {
                        offDiagonal += work(p, q) * work(p, q);
                    }
                }
                // offDiagonal 是非对角元的平方和，所以阈值是容差的平方。
                if (offDiagonal <= offDiagonalTolerance) { break; }
                for (SizeType p = 0; p < n; ++p)
                {
                    for (SizeType q = p + 1; q < n; ++q)
                    {
                        const T apq = work(p, q);
                        // 逐对门限相对该对的量级：|a_pq| 相对 max(|a_pp|,|a_qq|,|a_pq|) 已可忽略时跳过。
                        const T pairScale = ScalarTraits<T>::Abs(work(p, p)) > ScalarTraits<T>::Abs(work(q, q))
                                                ? ScalarTraits<T>::Abs(work(p, p)) : ScalarTraits<T>::Abs(work(q, q));
                        const T pairTolerance = ScalarTraits<T>::Epsilon() * pairScale;
                        if (ScalarTraits<T>::Abs(apq) <= pairTolerance) { continue; }
                        const T theta = (work(q, q) - work(p, p)) / (ScalarTraits<T>::FromDouble(2.0) * apq);
                        const T t = theta == ScalarTraits<T>::Zero() ? ScalarTraits<T>::One() :
                            (theta > ScalarTraits<T>::Zero() ? ScalarTraits<T>::One() : (ScalarTraits<T>::Zero() - ScalarTraits<T>::One())) /
                            (ScalarTraits<T>::Abs(theta) + ScalarTraits<T>::Sqrt(theta * theta + ScalarTraits<T>::One()));
                        const T cosine = ScalarTraits<T>::One() / ScalarTraits<T>::Sqrt(t * t + ScalarTraits<T>::One());
                        const T sine = t * cosine;
                        const T tau = sine / (ScalarTraits<T>::One() + cosine);
                        const T app = work(p, p);
                        const T aqq = work(q, q);
                        work(p, p) = app - t * apq;
                        work(q, q) = aqq + t * apq;
                        work(p, q) = ScalarTraits<T>::Zero();
                        work(q, p) = ScalarTraits<T>::Zero();
                        for (SizeType k = 0; k < n; ++k)
                        {
                            if (k == p || k == q) { continue; }
                            const T akp = work(k, p);
                            const T akq = work(k, q);
                            work(k, p) = work(p, k) = akp - sine * (akq + tau * akp);
                            work(k, q) = work(q, k) = akq + sine * (akp - tau * akq);
                        }
                        for (SizeType k = 0; k < n; ++k)
                        {
                            const T vkp = vectors(k, p);
                            const T vkq = vectors(k, q);
                            vectors(k, p) = cosine * vkp - sine * vkq;
                            vectors(k, q) = sine * vkp + cosine * vkq;
                        }
                    }
                }
            }
            std::vector<SizeType> order(n);
            for (SizeType i = 0; i < n; ++i) { order[i] = i; }
            std::stable_sort(order.begin(), order.end(),
                             [&work](SizeType a, SizeType b)
                             { return work(a, a) > work(b, b); });
            Matrix<T> sortedVectors(n, n);
            EigenResult<T> result;
            for (SizeType column = 0; column < n; ++column)
            {
                result.Values.Add(work(order[column], order[column]));
                for (SizeType row = 0; row < n; ++row)
                {
                    sortedVectors(row, column) = vectors(row, order[column]);
                }
            }
            result.Vectors = sortedVectors;
            result.Sweeps = sweeps;
            return result;
        }
    };
}
