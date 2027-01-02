#pragma once

// ============================================================================
//  ASL/Mathematics/SpecialMatrices.h
//  结构化矩阵：Toeplitz / Circulant / Vandermonde / Hilbert
//
//  为什么单独放一类
//  --------------------------------------------------------------------------
//  这些矩阵的元素由远少于 n² 个参数决定（Toeplitz 2n−1、Circulant n、
//  Vandermonde n、Hilbert 0）。用稠密 Matrix 存会浪费 8 倍以上内存，也
//  丢掉了结构带来的 O(n²) 乘法与闭式行列式。本文件给出"轻量视图 + 结构算法"：
//
//    ToeplitzMatrix<T>     首列 + 首行；At / ToDense / Multiply(O(n²)) / Trace
//    CirculantMatrix<T>    首行；At / ToDense / Multiply(O(n²)) / Trace = n·c₀
//    VandermondeMatrix<T>  节点 xᵢ；At = xᵢʲ；Det = ∏_{i<j}(xⱼ−xᵢ)（精确）
//                          Solve 用差商 + 多项式累乘得到升幂系数（要求可除）
//    HilbertMatrix<T>      H(i,j) = 1/(i+j+1)；ToDense / Trace / IsSymmetric
//
//  泛型
//  --------------------------------------------------------------------------
//  元素类型走 ScalarTraits：Toeplitz / Circulant / Vandermonde 的乘法与
//  行列式只用到加法与乘法，因此 int / BigInt / Rational / BigFloat 都能精确
//  计算；Vandermonde::Solve 与 Hilbert 需要除法，由 DivisionScalar 约束。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "Matrix.h"
#include "Polynomial.h"
#include "ScalarTraits.h"

#include <vector>

namespace ASL::Mathematics
{
    // ========================================================================
    //  Toeplitz
    // ========================================================================
    /// <summary>Toeplitz 矩阵（常数对角线）：T(i,j) 只依赖 j−i。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    template <typename T = Float64>
    class ToeplitzMatrix final
    {
        static_assert(ScalarTraits<T>::IsNumeric, "ToeplitzMatrix needs a numeric type.");

    private:
        /// <summary>首列（含对角线元素）。</summary>
        std::vector<T> firstColumn_;
        /// <summary>首行（含对角线元素）。</summary>
        std::vector<T> firstRow_;

    public:
        /// <summary>构造空矩阵。</summary>
        ToeplitzMatrix() = default;

        /// <summary>由首列与首行构造（两者的首元素必须相等）。</summary>
        /// <param name="firstColumn">首列，长度 n。</param>
        /// <param name="firstRow">首行，长度 n。</param>
        ToeplitzMatrix(const Collections::List<T>& firstColumn,
                       const Collections::List<T>& firstRow)
            : firstColumn_(firstColumn.Count())
            , firstRow_(firstRow.Count())
        {
            if (firstColumn.Count() == 0 || firstColumn.Count() != firstRow.Count())
            {
                Runtime::ThrowHelpers::ThrowArgument(
                    "Toeplitz first column and first row must have the same non-zero length",
                    "firstColumn/firstRow");
            }
            if (!(firstColumn[0] == firstRow[0]))
            {
                Runtime::ThrowHelpers::ThrowArgument(
                    "Toeplitz diagonal must agree on both ends", "firstColumn/firstRow");
            }
            for (SizeType i = 0; i < firstColumn.Count(); ++i)
            {
                firstColumn_[i] = firstColumn[i];
                firstRow_[i] = firstRow[i];
            }
        }

        /// <summary>由"对称 Toeplitz"构造（首行等于首列转置）。</summary>
        /// <param name="diagonal">从对角线开始向下的元素，长度 n。</param>
        /// <returns>对称 Toeplitz 矩阵。</returns>
        [[nodiscard]] static ToeplitzMatrix Symmetric(const Collections::List<T>& diagonal)
        {
            return ToeplitzMatrix(diagonal, diagonal);
        }

        /// <summary>阶数。</summary>
        /// <returns>n。</returns>
        [[nodiscard]] SizeType Size() const noexcept { return firstColumn_.size(); }

        /// <summary>读取元素 T(i,j)。</summary>
        /// <param name="row">行下标。</param>
        /// <param name="column">列下标。</param>
        /// <returns>元素值。</returns>
        [[nodiscard]] T At(SizeType row, SizeType column) const
        {
            if (row >= Size() || column >= Size())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("row/column");
            }
            return column >= row ? firstRow_[column - row] : firstColumn_[row - column];
        }

        /// <summary>迹（对角线元素之和）。</summary>
        /// <returns>Σ T(i,i)。</returns>
        [[nodiscard]] T Trace() const
        {
            return Size() == 0 ? ScalarTraits<T>::Zero()
                               : ScalarTraits<T>::FromSize(Size()) * firstColumn_[0];
        }

        /// <summary>展开成稠密矩阵。</summary>
        /// <returns>n×n 矩阵。</returns>
        [[nodiscard]] Matrix<T> ToDense() const
        {
            Matrix<T> result(Size(), Size());
            for (SizeType row = 0; row < Size(); ++row)
            {
                for (SizeType column = 0; column < Size(); ++column)
                {
                    result(row, column) = At(row, column);
                }
            }
            return result;
        }

        /// <summary>矩阵向量乘（O(n²)，不展开成稠密矩阵）。</summary>
        /// <param name="vector">长度 n 的向量。</param>
        /// <returns>长度 n 的结果向量。</returns>
        [[nodiscard]] Collections::List<T> Multiply(const Collections::List<T>& vector) const
        {
            if (vector.Count() != Size())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("vector");
            }
            Collections::List<T> result;
            for (SizeType row = 0; row < Size(); ++row)
            {
                T total = ScalarTraits<T>::Zero();
                for (SizeType column = 0; column < Size(); ++column)
                {
                    total += At(row, column) * vector[column];
                }
                result.Add(total);
            }
            return result;
        }
    };

    // ========================================================================
    //  Circulant
    // ========================================================================
    /// <summary>循环矩阵：第 i 行是首行的 i 次循环右移。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    template <typename T = Float64>
    class CirculantMatrix final
    {
        static_assert(ScalarTraits<T>::IsNumeric, "CirculantMatrix needs a numeric type.");

    private:
        /// <summary>首行。</summary>
        std::vector<T> firstRow_;

    public:
        /// <summary>构造空矩阵。</summary>
        CirculantMatrix() = default;

        /// <summary>由首行构造。</summary>
        /// <param name="firstRow">首行，长度 n。</param>
        explicit CirculantMatrix(const Collections::List<T>& firstRow)
            : firstRow_(firstRow.Count())
        {
            if (firstRow.Count() == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("firstRow");
            }
            for (SizeType i = 0; i < firstRow.Count(); ++i) { firstRow_[i] = firstRow[i]; }
        }

        /// <summary>阶数。</summary>
        /// <returns>n。</returns>
        [[nodiscard]] SizeType Size() const noexcept { return firstRow_.size(); }

        /// <summary>读取元素 C(i,j) = c[(j − i) mod n]。</summary>
        /// <param name="row">行下标。</param>
        /// <param name="column">列下标。</param>
        /// <returns>元素值。</returns>
        [[nodiscard]] T At(SizeType row, SizeType column) const
        {
            if (row >= Size() || column >= Size())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("row/column");
            }
            const SizeType offset = (column + Size() - row) % Size();
            return firstRow_[offset];
        }

        /// <summary>迹：n·c₀。</summary>
        /// <returns>Σ C(i,i)。</returns>
        [[nodiscard]] T Trace() const
        {
            return ScalarTraits<T>::FromSize(Size()) * firstRow_[0];
        }

        /// <summary>展开成稠密矩阵。</summary>
        /// <returns>n×n 矩阵。</returns>
        [[nodiscard]] Matrix<T> ToDense() const
        {
            Matrix<T> result(Size(), Size());
            for (SizeType row = 0; row < Size(); ++row)
            {
                for (SizeType column = 0; column < Size(); ++column)
                {
                    result(row, column) = At(row, column);
                }
            }
            return result;
        }

        /// <summary>矩阵向量乘（循环卷积，O(n²)）。</summary>
        /// <param name="vector">长度 n 的向量。</param>
        /// <returns>长度 n 的结果向量。</returns>
        [[nodiscard]] Collections::List<T> Multiply(const Collections::List<T>& vector) const
        {
            if (vector.Count() != Size())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("vector");
            }
            Collections::List<T> result;
            for (SizeType row = 0; row < Size(); ++row)
            {
                T total = ScalarTraits<T>::Zero();
                for (SizeType column = 0; column < Size(); ++column)
                {
                    total += At(row, column) * vector[column];
                }
                result.Add(total);
            }
            return result;
        }
    };

    // ========================================================================
    //  Vandermonde
    // ========================================================================
    /// <summary>Vandermonde 矩阵：V(i,j) = xᵢʲ（j 从 0 起）。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    template <typename T = Float64>
    class VandermondeMatrix final
    {
        static_assert(ScalarTraits<T>::IsNumeric, "VandermondeMatrix needs a numeric type.");

    private:
        /// <summary>节点。</summary>
        std::vector<T> nodes_;

        /// <summary>整数幂（重复平方）。</summary>
        /// <param name="baseValue">底数。</param>
        /// <param name="exponent">指数。</param>
        /// <returns>base^exponent。</returns>
        [[nodiscard]] static T Power(const T& baseValue, SizeType exponent)
        {
            T result = ScalarTraits<T>::One();
            T factor = baseValue;
            while (exponent > 0)
            {
                if ((exponent & 1U) != 0) { result = result * factor; }
                factor = factor * factor;
                exponent >>= 1;
            }
            return result;
        }

    public:
        /// <summary>构造空矩阵。</summary>
        VandermondeMatrix() = default;

        /// <summary>由节点构造。</summary>
        /// <param name="nodes">节点 x₀..x_{n−1}（应互不相同，否则矩阵奇异）。</param>
        explicit VandermondeMatrix(const Collections::List<T>& nodes)
            : nodes_(nodes.Count())
        {
            if (nodes.Count() == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("nodes");
            }
            for (SizeType i = 0; i < nodes.Count(); ++i) { nodes_[i] = nodes[i]; }
        }

        /// <summary>阶数。</summary>
        /// <returns>n。</returns>
        [[nodiscard]] SizeType Size() const noexcept { return nodes_.size(); }

        /// <summary>读取元素 V(i,j) = xᵢʲ。</summary>
        /// <param name="row">行下标。</param>
        /// <param name="column">列下标。</param>
        /// <returns>元素值。</returns>
        [[nodiscard]] T At(SizeType row, SizeType column) const
        {
            if (row >= Size() || column >= Size())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("row/column");
            }
            return Power(nodes_[row], column);
        }

        /// <summary>展开成稠密矩阵。</summary>
        /// <returns>n×n 矩阵。</returns>
        [[nodiscard]] Matrix<T> ToDense() const
        {
            Matrix<T> result(Size(), Size());
            for (SizeType row = 0; row < Size(); ++row)
            {
                T value = ScalarTraits<T>::One();
                for (SizeType column = 0; column < Size(); ++column)
                {
                    result(row, column) = value;
                    value = value * nodes_[row];
                }
            }
            return result;
        }

        /// <summary>
        /// 闭式行列式 ∏_{i&lt;j}(xⱼ − xᵢ)。只用减法和乘法，因此对
        /// int / BigInt / Rational 也是精确结果。
        /// </summary>
        /// <returns>行列式。</returns>
        [[nodiscard]] T Determinant() const
        {
            T result = ScalarTraits<T>::One();
            for (SizeType j = 1; j < Size(); ++j)
            {
                for (SizeType i = 0; i < j; ++i)
                {
                    result = result * (nodes_[j] - nodes_[i]);
                }
            }
            return result;
        }

        /// <summary>
        /// 解 V·c = values，返回升幂系数 c₀..c_{n−1}（即过点的插值多项式）。
        /// 用 Newton 差商 + 逐次乘 (x − xᵢ) 展开，O(n²)，要求可除标量。
        /// </summary>
        /// <param name="values">每个节点上的函数值。</param>
        /// <returns>升幂系数。</returns>
        [[nodiscard]] Collections::List<T> Solve(const Collections::List<T>& values) const
        {
            static_assert(ScalarTraits<T>::SupportsDivision,
                          "VandermondeMatrix::Solve needs a scalar closed under division.");
            if (values.Count() != Size())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("values");
            }
            const SizeType n = Size();
            std::vector<T> divided(values.Count());
            for (SizeType i = 0; i < n; ++i) { divided[i] = values[i]; }
            std::vector<T> newton(n, ScalarTraits<T>::Zero());
            for (SizeType order = 0; order < n; ++order)
            {
                newton[order] = divided[0];
                for (SizeType i = 0; i + order + 1 < n; ++i)
                {
                    divided[i] = (divided[i + 1] - divided[i]) /
                                 (nodes_[i + order + 1] - nodes_[i]);
                }
            }
            // Newton 形式 → 升幂形式：P ← P·(x − xᵢ) + aᵢ
            Polynomial<T> polynomial;
            for (SizeType order = n; order > 0;)
            {
                --order;
                Polynomial<T> factor({ScalarTraits<T>::Zero() - nodes_[order],
                                      ScalarTraits<T>::One()});
                polynomial = polynomial * factor;
                polynomial = polynomial + Polynomial<T>({newton[order]});
            }
            Collections::List<T> result;
            const Collections::List<T> coefficients = polynomial.Coefficients();
            for (SizeType i = 0; i < n; ++i)
            {
                result.Add(i < coefficients.Count() ? coefficients[i]
                                                    : ScalarTraits<T>::Zero());
            }
            return result;
        }
    };

    // ========================================================================
    //  Hilbert
    // ========================================================================
    /// <summary>Hilbert 矩阵：H(i,j) = 1/(i+j+1)，条件数随 n 指数增长。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    template <typename T = Float64>
    class HilbertMatrix final
    {
        static_assert(ScalarTraits<T>::IsNumeric, "HilbertMatrix needs a numeric type.");

    private:
        /// <summary>阶数。</summary>
        SizeType size_ = 0;

    public:
        /// <summary>构造空矩阵。</summary>
        HilbertMatrix() = default;

        /// <summary>构造 n 阶 Hilbert 矩阵。</summary>
        /// <param name="order">阶数。</param>
        explicit HilbertMatrix(SizeType order)
            : size_(order)
        {
            static_assert(ScalarTraits<T>::SupportsDivision,
                          "HilbertMatrix needs a scalar closed under division.");
        }

        /// <summary>阶数。</summary>
        /// <returns>n。</returns>
        [[nodiscard]] SizeType Size() const noexcept { return size_; }

        /// <summary>读取元素 H(i,j) = 1/(i+j+1)。</summary>
        /// <param name="row">行下标。</param>
        /// <param name="column">列下标。</param>
        /// <returns>元素值。</returns>
        [[nodiscard]] T At(SizeType row, SizeType column) const
        {
            static_assert(ScalarTraits<T>::SupportsDivision,
                          "HilbertMatrix needs a scalar closed under division.");
            if (row >= size_ || column >= size_)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("row/column");
            }
            return ScalarTraits<T>::One() /
                   ScalarTraits<T>::FromSize(row + column + 1);
        }

        /// <summary>展开成稠密矩阵。</summary>
        /// <returns>n×n 矩阵。</returns>
        [[nodiscard]] Matrix<T> ToDense() const
        {
            Matrix<T> result(size_, size_);
            for (SizeType row = 0; row < size_; ++row)
            {
                for (SizeType column = 0; column < size_; ++column)
                {
                    result(row, column) = At(row, column);
                }
            }
            return result;
        }

        /// <summary>迹。</summary>
        /// <returns>Σ 1/(2i+1)。</returns>
        [[nodiscard]] T Trace() const
        {
            T total = ScalarTraits<T>::Zero();
            for (SizeType i = 0; i < size_; ++i)
            {
                total += ScalarTraits<T>::One() / ScalarTraits<T>::FromSize(2 * i + 1);
            }
            return total;
        }

        /// <summary>是否对称（Hilbert 矩阵恒对称）。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsSymmetric() const noexcept { return true; }
    };
}
