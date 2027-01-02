#pragma once

// ============================================================================
//  ASL/Mathematics/SparseLinearSystems.h
//  稀疏矩阵（CSR）与迭代线性方程组求解器
//
//  内容
//  --------------------------------------------------------------------------
//    SparseMatrix          —— 压缩稀疏行存储，FromDense / FromTriplets /
//                             Multiply / At / 对角访问
//    SparseLinearSystems   —— ConjugateGradient（对称正定）、Jacobi、
//                             Gauss-Seidel，统一返回残差与收敛诊断
//
//  约定
//  --------------------------------------------------------------------------
//    * 三元组中的重复坐标会累加，零值不写入；CSR 内列下标按行内升序；
//    * 收敛判据为相对残差 ‖Ax−b‖₂ / max(‖b‖₂, 1) &lt; tolerance；
//    * CG 遇到 pᵀAp ≤ 0（矩阵非正定）或 Jacobi/GS 遇到零对角元时抛异常，
//      不静默返回错误解；
//    * 适合大规模稀疏系统；稠密小矩阵请直接用 Matrix::Solve。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "ScalarTraits.h"
#include "../Runtime/Exceptions.h"
#include "Matrix.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>CSR 三元组。</summary>
    template <typename T = Float64>
    struct SparseEntry
    {
        /// <summary>行下标。</summary>
        SizeType Row = 0;
        /// <summary>列下标。</summary>
        SizeType Column = 0;
        /// <summary>值。</summary>
        T Value = ScalarTraits<T>::Zero();
    };

    /// <summary>迭代求解结果。</summary>
    template <typename T = Float64>
    struct IterativeSolveResult
    {
        /// <summary>解向量。</summary>
        Collections::List<T> Solution;
        /// <summary>最终残差范数 ‖Ax−b‖₂。</summary>
        T ResidualNorm = ScalarTraits<T>::Zero();
        /// <summary>实际迭代次数。</summary>
        SizeType Iterations = 0;
        /// <summary>是否达到容差。</summary>
        bool Converged = false;
    };

    /// <summary>迭代求解器种类。</summary>
    enum class SparseSolverKind : UInt8
    {
        /// <summary>共轭梯度（要求对称正定）。</summary>
        ConjugateGradient,
        /// <summary>Jacobi 迭代。</summary>
        Jacobi,
        /// <summary>Gauss-Seidel 迭代。</summary>
        GaussSeidel
    };

    /// <summary>压缩稀疏行（CSR）矩阵。</summary>
    template <typename T = Float64>
    class SparseMatrix final
    {
    private:
        /// <summary>行偏移，长度 rows+1。</summary>
        std::vector<SizeType> rowPointers_;
        /// <summary>列下标。</summary>
        std::vector<SizeType> columnIndices_;
        /// <summary>非零值。</summary>
        std::vector<T> values_;
        /// <summary>行数。</summary>
        SizeType rows_ = 0;
        /// <summary>列数。</summary>
        SizeType columns_ = 0;

    public:
        /// <summary>构造空矩阵。</summary>
        SparseMatrix() = default;

        /// <summary>由稠密矩阵构造（零值跳过）。</summary>
        /// <param name="dense">稠密矩阵。</param>
        /// <returns>CSR 矩阵。</returns>
        [[nodiscard]] static SparseMatrix FromDense(const Matrix<T>& dense)
        {
            SparseMatrix result;
            result.rows_ = dense.RowCount();
            result.columns_ = dense.ColumnCount();
            result.rowPointers_.assign(result.rows_ + 1, 0);
            for (SizeType r = 0; r < result.rows_; ++r)
            {
                for (SizeType c = 0; c < result.columns_; ++c)
                {
                    const T value = dense(r, c);
                    if (value == ScalarTraits<T>::Zero()) { continue; }
                    result.columnIndices_.push_back(c);
                    result.values_.push_back(value);
                }
                result.rowPointers_[r + 1] = result.values_.size();
            }
            return result;
        }

        /// <summary>由三元组构造，重复坐标累加。</summary>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        /// <param name="entries">非零三元组。</param>
        /// <returns>CSR 矩阵。</returns>
        [[nodiscard]] static SparseMatrix FromTriplets(
            SizeType rows, SizeType columns,
            const Collections::List<SparseEntry<T>>& entries)
        {
            SparseMatrix result;
            result.rows_ = rows;
            result.columns_ = columns;
            result.rowPointers_.assign(rows + 1, 0);
            std::vector<std::vector<std::pair<SizeType, T>>> perRow(rows);
            for (SizeType i = 0; i < entries.Count(); ++i)
            {
                const SparseEntry<T>& entry = entries[i];
                if (entry.Row >= rows || entry.Column >= columns)
                {
                    Runtime::ThrowHelpers::ThrowArgumentOutOfRange("entry indices");
                }
                if (entry.Value == ScalarTraits<T>::Zero()) { continue; }
                perRow[entry.Row].emplace_back(entry.Column, entry.Value);
            }
            for (SizeType r = 0; r < rows; ++r)
            {
                std::vector<std::pair<SizeType, T>>& row = perRow[r];
                std::sort(row.begin(), row.end(),
                          [](const std::pair<SizeType, T>& a,
                             const std::pair<SizeType, T>& b)
                          { return a.first < b.first; });
                SizeType write = 0;
                for (SizeType read = 0; read < row.size(); ++read)
                {
                    if (write > 0 && row[write - 1].first == row[read].first)
                    {
                        row[write - 1].second += row[read].second;
                    }
                    else
                    {
                        row[write] = row[read];
                        ++write;
                    }
                }
                for (SizeType i = 0; i < write; ++i)
                {
                    if (row[i].second == ScalarTraits<T>::Zero()) { continue; }
                    result.columnIndices_.push_back(row[i].first);
                    result.values_.push_back(row[i].second);
                }
                result.rowPointers_[r + 1] = result.values_.size();
            }
            return result;
        }

        /// <summary>行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] SizeType RowCount() const noexcept { return rows_; }

        /// <summary>列数。</summary>
        /// <returns>列数。</returns>
        [[nodiscard]] SizeType ColumnCount() const noexcept { return columns_; }

        /// <summary>显式存储的非零元个数。</summary>
        /// <returns>非零元数。</returns>
        [[nodiscard]] SizeType NonZeroCount() const noexcept { return values_.size(); }

        /// <summary>读取元素（未存储时返回 0）。</summary>
        /// <param name="row">行。</param>
        /// <param name="column">列。</param>
        /// <returns>元素值。</returns>
        [[nodiscard]] T At(SizeType row, SizeType column) const
        {
            if (row >= rows_ || column >= columns_)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("row/column");
            }
            for (SizeType k = rowPointers_[row]; k < rowPointers_[row + 1]; ++k)
            {
                if (columnIndices_[k] == column) { return values_[k]; }
            }
            return ScalarTraits<T>::Zero();
        }

        /// <summary>对角线元素。</summary>
        /// <param name="row">行下标。</param>
        /// <returns>A(row,row)。</returns>
        [[nodiscard]] T Diagonal(SizeType row) const
        {
            return At(row, row);
        }

        /// <summary>矩阵乘向量 y = A·x。</summary>
        /// <param name="vector">输入向量。</param>
        /// <returns>结果向量。</returns>
        [[nodiscard]] Collections::List<T> Multiply(
            const Collections::List<T>& vector) const
        {
            if (vector.Count() != columns_)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("vector");
            }
            Collections::List<T> result;
            for (SizeType r = 0; r < rows_; ++r)
            {
                T sum = ScalarTraits<T>::Zero();
                for (SizeType k = rowPointers_[r]; k < rowPointers_[r + 1]; ++k)
                {
                    sum += values_[k] * vector[columnIndices_[k]];
                }
                result.Add(sum);
            }
            return result;
        }

        /// <summary>计算某行与向量的点积（不含对角项）。</summary>
        /// <param name="row">行。</param>
        /// <param name="vector">向量。</param>
        /// <returns>Σ_{j≠row} A(row,j)·x[j]。</returns>
        [[nodiscard]] T OffDiagonalDot(SizeType row,
                                             const std::vector<T>& vector) const
        {
            T sum = ScalarTraits<T>::Zero();
            for (SizeType k = rowPointers_[row]; k < rowPointers_[row + 1]; ++k)
            {
                if (columnIndices_[k] == row) { continue; }
                sum += values_[k] * vector[columnIndices_[k]];
            }
            return sum;
        }
    };

    /// <summary>稀疏迭代求解器静态门面。</summary>
    template <typename T = Float64>
    class SparseLinearSystems final
    {
    private:
        /// <summary>向量点积。</summary>
        /// <param name="a">向量 A。</param>
        /// <param name="b">向量 B。</param>
        /// <returns>点积。</returns>
        [[nodiscard]] static T Dot(const std::vector<T>& a,
                                         const std::vector<T>& b) noexcept
        {
            T sum = ScalarTraits<T>::Zero();
            const SizeType aSize = a.size();
            for (SizeType i = 0; i < aSize; ++i) { sum += a[i] * b[i]; }
            return sum;
        }

        /// <summary>把 List 转成 std::vector。</summary>
        /// <param name="values">输入列表。</param>
        /// <returns>向量。</returns>
        [[nodiscard]] static std::vector<T> ToVector(
            const Collections::List<T>& values)
        {
            std::vector<T> result(values.Count());
            for (SizeType i = 0; i < values.Count(); ++i) { result[i] = values[i]; }
            return result;
        }

        /// <summary>把 std::vector 转成 List。</summary>
        /// <param name="values">输入向量。</param>
        /// <returns>列表。</returns>
        [[nodiscard]] static Collections::List<T> ToList(
            const std::vector<T>& values)
        {
            Collections::List<T> result;
            for (T value : values) { result.Add(value); }
            return result;
        }

        /// <summary>计算相对残差是否已收敛。</summary>
        /// <param name="matrix">系数矩阵。</param>
        /// <param name="right">右端向量。</param>
        /// <param name="solution">当前解。</param>
        /// <param name="tolerance">容差。</param>
        /// <param name="residualNorm">残差范数输出。</param>
        /// <returns>已收敛时 true。</returns>
        [[nodiscard]] static bool CheckResidual(
            const SparseMatrix<T>& matrix, const std::vector<T>& right,
            const std::vector<T>& solution, T tolerance,
            T& residualNorm)
        {
            const Collections::List<T> product = matrix.Multiply(ToList(solution));
            T squareSum = ScalarTraits<T>::Zero();
            T rightSquareSum = ScalarTraits<T>::Zero();
            const SizeType rightSize = right.size();
            for (SizeType i = 0; i < rightSize; ++i)
            {
                const T delta = product[i] - right[i];
                squareSum += delta * delta;
                rightSquareSum += right[i] * right[i];
            }
            residualNorm = ScalarTraits<T>::Sqrt(squareSum);
            const T scale = std::max(ScalarTraits<T>::One(), ScalarTraits<T>::Sqrt(rightSquareSum));
            return residualNorm / scale < tolerance;
        }

        /// <summary>校验方程组维度。</summary>
        /// <param name="matrix">系数矩阵。</param>
        /// <param name="right">右端向量。</param>
        /// <returns>未知数个数。</returns>
        [[nodiscard]] static SizeType Validate(const SparseMatrix<T>& matrix,
                                               const Collections::List<T>& right)
        {
            const SizeType n = matrix.RowCount();
            if (n == 0 || n != matrix.ColumnCount() || right.Count() != n)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("matrix/right");
            }
            return n;
        }

    public:
        /// <summary>共轭梯度法（要求对称正定）。</summary>
        /// <param name="matrix">系数矩阵。</param>
        /// <param name="right">右端向量。</param>
        /// <param name="tolerance">相对残差容差。</param>
        /// <param name="maxIterations">最大迭代次数。</param>
        /// <returns>求解结果。</returns>
        [[nodiscard]] static IterativeSolveResult<T> ConjugateGradient(
            const SparseMatrix<T>& matrix, const Collections::List<T>& right,
            T tolerance = ScalarTraits<T>::FromDouble(1e-10), SizeType maxIterations = 1000)
        {
            const SizeType n = Validate(matrix, right);
            if (maxIterations == 0 || !(tolerance > ScalarTraits<T>::Zero()))
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("tolerance/maxIterations");
            }
            const std::vector<T> b = ToVector(right);
            std::vector<T> x(n, ScalarTraits<T>::Zero());
            std::vector<T> residual = b;
            std::vector<T> direction = residual;
            T residualSquare = Dot(residual, residual);
            IterativeSolveResult<T> result;
            result.Converged = true;
            for (SizeType iteration = 0; iteration < maxIterations; ++iteration)
            {
                result.Iterations = iteration + 1;
                if (residualSquare < 1e-30) { break; }
                const std::vector<T> product = ToVector(
                    matrix.Multiply(ToList(direction)));
                const T curvature = Dot(direction, product);
                if (!(curvature > ScalarTraits<T>::Zero()))
                {
                    Runtime::ThrowHelpers::ThrowInvalidOperation(
                        "conjugate gradient needs a positive definite matrix");
                }
                const T alpha = residualSquare / curvature;
                for (SizeType i = 0; i < n; ++i)
                {
                    x[i] += alpha * direction[i];
                    residual[i] -= alpha * product[i];
                }
                const T nextSquare = Dot(residual, residual);
                const T beta = nextSquare / residualSquare;
                for (SizeType i = 0; i < n; ++i)
                {
                    direction[i] = residual[i] + beta * direction[i];
                }
                residualSquare = nextSquare;
                if (CheckResidual(matrix, b, x, tolerance, result.ResidualNorm)) { break; }
                if (iteration + 1 == maxIterations) { result.Converged = false; }
            }
            result.Solution = ToList(x);
            (void)CheckResidual(matrix, b, x, tolerance, result.ResidualNorm);
            return result;
        }

        /// <summary>Jacobi 迭代。</summary>
        /// <param name="matrix">系数矩阵。</param>
        /// <param name="right">右端向量。</param>
        /// <param name="tolerance">相对残差容差。</param>
        /// <param name="maxIterations">最大迭代次数。</param>
        /// <returns>求解结果。</returns>
        [[nodiscard]] static IterativeSolveResult<T> Jacobi(
            const SparseMatrix<T>& matrix, const Collections::List<T>& right,
            T tolerance = ScalarTraits<T>::FromDouble(1e-10), SizeType maxIterations = 1000)
        {
            const SizeType n = Validate(matrix, right);
            if (maxIterations == 0 || !(tolerance > ScalarTraits<T>::Zero()))
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("tolerance/maxIterations");
            }
            for (SizeType i = 0; i < n; ++i)
            {
                if (matrix.Diagonal(i) == ScalarTraits<T>::Zero())
                {
                    Runtime::ThrowHelpers::ThrowInvalidOperation("zero diagonal entry");
                }
            }
            const std::vector<T> b = ToVector(right);
            std::vector<T> x(n, ScalarTraits<T>::Zero());
            std::vector<T> next(n, ScalarTraits<T>::Zero());
            IterativeSolveResult<T> result;
            for (SizeType iteration = 0; iteration < maxIterations; ++iteration)
            {
                result.Iterations = iteration + 1;
                for (SizeType i = 0; i < n; ++i)
                {
                    next[i] = (b[i] - matrix.OffDiagonalDot(i, x)) / matrix.Diagonal(i);
                }
                x.swap(next);
                if (CheckResidual(matrix, b, x, tolerance, result.ResidualNorm))
                {
                    result.Converged = true;
                    break;
                }
            }
            result.Solution = ToList(x);
            return result;
        }

        /// <summary>Gauss-Seidel 迭代（就地更新，使用最新分量）。</summary>
        /// <param name="matrix">系数矩阵。</param>
        /// <param name="right">右端向量。</param>
        /// <param name="tolerance">相对残差容差。</param>
        /// <param name="maxIterations">最大迭代次数。</param>
        /// <returns>求解结果。</returns>
        [[nodiscard]] static IterativeSolveResult<T> GaussSeidel(
            const SparseMatrix<T>& matrix, const Collections::List<T>& right,
            T tolerance = ScalarTraits<T>::FromDouble(1e-10), SizeType maxIterations = 1000)
        {
            const SizeType n = Validate(matrix, right);
            if (maxIterations == 0 || !(tolerance > ScalarTraits<T>::Zero()))
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("tolerance/maxIterations");
            }
            for (SizeType i = 0; i < n; ++i)
            {
                if (matrix.Diagonal(i) == ScalarTraits<T>::Zero())
                {
                    Runtime::ThrowHelpers::ThrowInvalidOperation("zero diagonal entry");
                }
            }
            const std::vector<T> b = ToVector(right);
            std::vector<T> x(n, ScalarTraits<T>::Zero());
            IterativeSolveResult<T> result;
            for (SizeType iteration = 0; iteration < maxIterations; ++iteration)
            {
                result.Iterations = iteration + 1;
                for (SizeType i = 0; i < n; ++i)
                {
                    x[i] = (b[i] - matrix.OffDiagonalDot(i, x)) / matrix.Diagonal(i);
                }
                if (CheckResidual(matrix, b, x, tolerance, result.ResidualNorm))
                {
                    result.Converged = true;
                    break;
                }
            }
            result.Solution = ToList(x);
            return result;
        }

        /// <summary>按种类分派求解。</summary>
        /// <param name="matrix">系数矩阵。</param>
        /// <param name="right">右端向量。</param>
        /// <param name="kind">求解器种类。</param>
        /// <param name="tolerance">相对残差容差。</param>
        /// <param name="maxIterations">最大迭代次数。</param>
        /// <returns>求解结果。</returns>
        [[nodiscard]] static IterativeSolveResult<T> Solve(
            const SparseMatrix<T>& matrix, const Collections::List<T>& right,
            SparseSolverKind kind, T tolerance = ScalarTraits<T>::FromDouble(1e-10),
            SizeType maxIterations = 1000)
        {
            switch (kind)
            {
                case SparseSolverKind::Jacobi:
                    return Jacobi(matrix, right, tolerance, maxIterations);
                case SparseSolverKind::GaussSeidel:
                    return GaussSeidel(matrix, right, tolerance, maxIterations);
                case SparseSolverKind::ConjugateGradient:
                default:
                    return ConjugateGradient(matrix, right, tolerance, maxIterations);
            }
        }
    };
}
