#pragma once

// ============================================================================
//  ASL/Mathematics/Interpolation.h
//  插值与曲线拟合（Numerical Recipes / Boost.Math.Interpolators 风格）
//
//  内容
//  --------------------------------------------------------------------------
//    Interpolation           —— 分段线性插值（区间外按边界段斜率线性外推）
//    NewtonInterpolator      —— 差商（Newton 形式）多项式插值，O(n²) 预处理、
//                               O(n) 求值；比反复展开拉格朗日基函数稳定
//    NaturalCubicSpline      —— 自然三次样条（二阶导端点为 0），追赶法求解
//    Interpolation::PolynomialLeastSquares —— 最小二乘多项式拟合
//
//  约定
//  --------------------------------------------------------------------------
//    * 节点必须严格递增、x 与 y 数量一致；不满足直接抛异常，不静默兜底；
//    * 拟合/插值都不修改入参；
//    * 多项式插值在等距多节点时会有 Runge 现象，节点多时优先用样条。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "ScalarTraits.h"
#include "../Runtime/Exceptions.h"

#include <cmath>
#include <vector>

namespace ASL::Mathematics
{
    namespace InterpolationDetail
    {
        /// <summary>整数幂（重复平方，保持类型封闭，供法方程使用）。</summary>
        /// <param name="baseValue">底数。</param>
        /// <param name="exponent">非负指数。</param>
        /// <returns>base^exponent。</returns>
        template <typename T>
        [[nodiscard]] inline T Power(const T& baseValue, SizeType exponent)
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

        /// <summary>校验节点序列。</summary>
        /// <param name="nodes">横坐标。</param>
        /// <param name="values">纵坐标。</param>
        /// <param name="minimumPoints">最少节点数。</param>
        template <typename T>
        inline void RequireValid(const Collections::List<T>& nodes,
                                 const Collections::List<T>& values,
                                 SizeType minimumPoints)
        {
            if (nodes.Count() != values.Count() || nodes.Count() < minimumPoints)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("nodes/values");
            }
            for (SizeType i = 1; i < nodes.Count(); ++i)
            {
                if (!(nodes[i] > nodes[i - 1]))
                {
                    Runtime::ThrowHelpers::ThrowArgumentOutOfRange("nodes must be strictly increasing");
                }
            }
        }

        /// <summary>二分查找 x 所在区间，返回左端点下标（夹到 [0, n-2]）。</summary>
        /// <param name="nodes">横坐标。</param>
        /// <param name="x">查询点。</param>
        /// <returns>区间左下标。</returns>
        template <typename T>
        [[nodiscard]] inline SizeType FindSegment(const Collections::List<T>& nodes,
                                                  T x) noexcept
        {
            SizeType low = 0;
            SizeType high = nodes.Count() - 1;
            while (high - low > 1)
            {
                const SizeType middle = low + (high - low) / 2;
                if (nodes[middle] <= x) { low = middle; }
                else { high = middle; }
            }
            return low;
        }

        /// <summary>部分主元高斯消元（法方程求解）。</summary>
        /// <param name="matrix">系数矩阵（会被修改）。</param>
        /// <param name="right">右端向量（会被改成解）。</param>
        /// <returns>非奇异时 true。</returns>
        template <typename T>
        [[nodiscard]] inline bool Solve(std::vector<std::vector<T>>& matrix,
                                        std::vector<T>& right)
        {
            const SizeType n = matrix.size();
            for (SizeType column = 0; column < n; ++column)
            {
                SizeType pivot = column;
                for (SizeType r = column + 1; r < n; ++r)
                {
                    if (ScalarTraits<T>::Abs(matrix[r][column]) > ScalarTraits<T>::Abs(matrix[pivot][column]))
                    {
                        pivot = r;
                    }
                }
                if (ScalarTraits<T>::Abs(matrix[pivot][column]) < ScalarTraits<T>::FromDouble(1e-12)) { return false; }
                if (pivot != column)
                {
                    std::swap(matrix[pivot], matrix[column]);
                    std::swap(right[pivot], right[column]);
                }
                for (SizeType r = column + 1; r < n; ++r)
                {
                    const T factor = matrix[r][column] / matrix[column][column];
                    for (SizeType c = column; c < n; ++c)
                    {
                        matrix[r][c] -= factor * matrix[column][c];
                    }
                    right[r] -= factor * right[column];
                }
            }
            std::vector<T> solution(n, ScalarTraits<T>::Zero());
            for (SizeType i = n; i > 0; --i)
            {
                const SizeType row = i - 1;
                T value = right[row];
                for (SizeType c = row + 1; c < n; ++c)
                {
                    value -= matrix[row][c] * solution[c];
                }
                solution[row] = value / matrix[row][row];
            }
            right = solution;
            return true;
        }
    }

    /// <summary>插值算法门面。</summary>
    template <typename T = Float64>
    class Interpolation final
    {
    public:
        /// <summary>分段线性插值。</summary>
        /// <param name="nodes">严格递增的横坐标。</param>
        /// <param name="values">纵坐标。</param>
        /// <param name="x">查询点。</param>
        /// <returns>插值结果；区间外按首/末段斜率线性外推。</returns>
        [[nodiscard]] static T Linear(const Collections::List<T>& nodes,
                                            const Collections::List<T>& values,
                                            T x)
        {
            InterpolationDetail::RequireValid(nodes, values, 2);
            const SizeType index = InterpolationDetail::FindSegment(nodes, x);
            const T span = nodes[index + 1] - nodes[index];
            const T slope = (values[index + 1] - values[index]) / span;
            return values[index] + slope * (x - nodes[index]);
        }

        /// <summary>最小二乘多项式拟合，返回升幂系数 a0 + a1·x + …。</summary>
        /// <param name="nodes">横坐标（不要求等距）。</param>
        /// <param name="values">纵坐标。</param>
        /// <param name="degree">多项式次数，必须小于样本数。</param>
        /// <returns>系数列表。</returns>
        [[nodiscard]] static Collections::List<T> PolynomialLeastSquares(
            const Collections::List<T>& nodes,
            const Collections::List<T>& values,
            SizeType degree)
        {
            const SizeType count = nodes.Count();
            if (count < 2 || degree >= count)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("degree");
            }
            const SizeType order = degree + 1;
            std::vector<T> powers(2 * order - 1, ScalarTraits<T>::Zero());
            for (SizeType r = 0; r < count; ++r)
            {
                T value = ScalarTraits<T>::One();
                for (SizeType p = 0; p < 2 * order - 1; ++p)
                {
                    powers[p] += value;
                    value *= nodes[r];
                }
            }
            std::vector<std::vector<T>> matrix(order, std::vector<T>(order, ScalarTraits<T>::Zero()));
            std::vector<T> right(order, ScalarTraits<T>::Zero());
            for (SizeType i = 0; i < order; ++i)
            {
                for (SizeType j = 0; j < order; ++j)
                {
                    matrix[i][j] = powers[i + j];
                }
                T sum = ScalarTraits<T>::Zero();
                for (SizeType r = 0; r < count; ++r)
                {
                    sum += values[r] * InterpolationDetail::Power(nodes[r], i);
                }
                right[i] = sum;
            }
            if (!InterpolationDetail::Solve(matrix, right))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(
                    "singular normal equations; lower the degree or scale the nodes");
            }
            Collections::List<T> result;
            for (SizeType i = 0; i < order; ++i) { result.Add(right[i]); }
            return result;
        }
    };

    /// <summary>Newton 差商多项式插值器。</summary>
    template <typename T = Float64>
    class NewtonInterpolator final
    {
    private:
        /// <summary>节点横坐标。</summary>
        Collections::List<T> nodes_;
        /// <summary>差商系数。</summary>
        Collections::List<T> coefficients_;
        /// <summary>是否已完成 Fit。</summary>
        bool fitted_ = false;

    public:
        /// <summary>构造空插值器。</summary>
        NewtonInterpolator() = default;

        /// <summary>由节点构造差商表。</summary>
        /// <param name="nodes">横坐标。</param>
        /// <param name="values">纵坐标。</param>
        void Fit(const Collections::List<T>& nodes,
                 const Collections::List<T>& values)
        {
            InterpolationDetail::RequireValid(nodes, values, 2);
            const SizeType n = nodes.Count();
            nodes_ = nodes;
            coefficients_ = values;
            for (SizeType order = 1; order < n; ++order)
            {
                for (SizeType i = n - 1; i >= order; --i)
                {
                    coefficients_[i] = (coefficients_[i] - coefficients_[i - 1]) /
                                       (nodes_[i] - nodes_[i - order]);
                }
            }
            fitted_ = true;
        }

        /// <summary>是否已完成 Fit。</summary>
        /// <returns>已拟合时 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept { return fitted_; }

        /// <summary>节点数。</summary>
        /// <returns>节点数。</returns>
        [[nodiscard]] SizeType PointCount() const noexcept { return nodes_.Count(); }

        /// <summary>差商系数（Newton 形式）。</summary>
        /// <returns>系数列表。</returns>
        [[nodiscard]] const Collections::List<T>& Coefficients() const noexcept
        {
            return coefficients_;
        }

        /// <summary>按 Horner 形式的 Newton 多项式求值。</summary>
        /// <param name="x">查询点。</param>
        /// <returns>插值结果。</returns>
        [[nodiscard]] T Evaluate(T x) const
        {
            if (!fitted_)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("NewtonInterpolator is not fitted");
            }
            T result = coefficients_[coefficients_.Count() - 1];
            for (SizeType i = coefficients_.Count() - 1; i > 0; --i)
            {
                result = result * (x - nodes_[i - 1]) + coefficients_[i - 1];
            }
            return result;
        }
    };

    /// <summary>自然三次样条插值器（端点二阶导为 0）。</summary>
    template <typename T = Float64>
    class NaturalCubicSpline final
    {
    private:
        /// <summary>节点横坐标。</summary>
        Collections::List<T> nodes_;
        /// <summary>节点纵坐标。</summary>
        Collections::List<T> values_;
        /// <summary>各节点二阶导。</summary>
        Collections::List<T> secondDerivatives_;
        /// <summary>是否已完成 Fit。</summary>
        bool fitted_ = false;

    public:
        /// <summary>构造空样条。</summary>
        NaturalCubicSpline() = default;

        /// <summary>用追赶法（Thomas 算法）解三对角方程求二阶导。</summary>
        /// <param name="nodes">横坐标。</param>
        /// <param name="values">纵坐标。</param>
        void Fit(const Collections::List<T>& nodes,
                 const Collections::List<T>& values)
        {
            InterpolationDetail::RequireValid(nodes, values, 3);
            const SizeType n = nodes.Count();
            nodes_ = nodes;
            values_ = values;
            std::vector<T> lower(n, ScalarTraits<T>::Zero());
            std::vector<T> diagonal(n, ScalarTraits<T>::One());
            std::vector<T> upper(n, ScalarTraits<T>::Zero());
            std::vector<T> right(n, ScalarTraits<T>::Zero());
            for (SizeType i = 1; i + 1 < n; ++i)
            {
                const T leftSpan = nodes_[i] - nodes_[i - 1];
                const T rightSpan = nodes_[i + 1] - nodes_[i];
                lower[i] = leftSpan;
                diagonal[i] = ScalarTraits<T>::FromDouble(2.0) * (leftSpan + rightSpan);
                upper[i] = rightSpan;
                right[i] = 6.0 * ((values_[i + 1] - values_[i]) / rightSpan -
                                  (values_[i] - values_[i - 1]) / leftSpan);
            }
            for (SizeType i = 2; i + 1 < n; ++i)
            {
                const T factor = lower[i] / diagonal[i - 1];
                diagonal[i] -= factor * upper[i - 1];
                right[i] -= factor * right[i - 1];
            }
            std::vector<T> solved(n, ScalarTraits<T>::Zero());
            for (SizeType i = n - 1; i > 0; --i)
            {
                if (i + 1 < n)
                {
                    solved[i] = (right[i] - upper[i] * solved[i + 1]) / diagonal[i];
                }
            }
            secondDerivatives_ = Collections::List<T>();
            for (SizeType i = 0; i < n; ++i) { secondDerivatives_.Add(solved[i]); }
            fitted_ = true;
        }

        /// <summary>是否已完成 Fit。</summary>
        /// <returns>已拟合时 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept { return fitted_; }

        /// <summary>节点数。</summary>
        /// <returns>节点数。</returns>
        [[nodiscard]] SizeType KnotCount() const noexcept { return nodes_.Count(); }

        /// <summary>各节点二阶导（自然边界下首尾为 0）。</summary>
        /// <returns>二阶导列表。</returns>
        [[nodiscard]] const Collections::List<T>& SecondDerivatives() const noexcept
        {
            return secondDerivatives_;
        }

        /// <summary>求样条值；区间外按端点一阶导线性外推。</summary>
        /// <param name="x">查询点。</param>
        /// <returns>插值结果。</returns>
        [[nodiscard]] T Evaluate(T x) const
        {
            if (!fitted_)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("NaturalCubicSpline is not fitted");
            }
            const SizeType n = nodes_.Count();
            if (x <= nodes_[0])
            {
                const T span = nodes_[1] - nodes_[0];
                const T derivative = (values_[1] - values_[0]) / span -
                    span * (ScalarTraits<T>::FromDouble(2.0) * secondDerivatives_[0] + secondDerivatives_[1]) / 6.0;
                return values_[0] + derivative * (x - nodes_[0]);
            }
            if (x >= nodes_[n - 1])
            {
                const T span = nodes_[n - 1] - nodes_[n - 2];
                const T derivative = (values_[n - 1] - values_[n - 2]) / span +
                    span * (ScalarTraits<T>::FromDouble(2.0) * secondDerivatives_[n - 1] + secondDerivatives_[n - 2]) / 6.0;
                return values_[n - 1] + derivative * (x - nodes_[n - 1]);
            }
            const SizeType i = InterpolationDetail::FindSegment(nodes_, x);
            const T span = nodes_[i + 1] - nodes_[i];
            const T left = nodes_[i + 1] - x;
            const T right = x - nodes_[i];
            const T a = secondDerivatives_[i] * left * left * left / (6.0 * span);
            const T b = secondDerivatives_[i + 1] * right * right * right / (6.0 * span);
            const T c = (values_[i] - secondDerivatives_[i] * span * span / 6.0) * left / span;
            const T d = (values_[i + 1] - secondDerivatives_[i + 1] * span * span / 6.0) *
                              right / span;
            return a + b + c + d;
        }
    };
}
