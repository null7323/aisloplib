#pragma once

// ============================================================================
//  ASL/Mathematics/Polynomial.h
//  Polynomial<T> —— 一元多项式（升幂系数）
//
//  * 系数类型由模板参数决定，默认 Float64。整数、BigInt、Rational<T>、
//    BigFloat、Decimal 都能承载系数，四则运算与 Horner 求值不做任何
//    隐式类型提升，因此 Polynomial<BigInt> 全程精确。
//  * 需要"除以首项系数"的操作（Integral / Divide / Roots）只对
//    DivisionScalar 开放：整数环上的多项式长除法不封闭，与其给出
//    截断的错误答案，不如在编译期拒绝。整数系数请用 Rational<T>。
//  * Roots() 内部用 double 做 Durand-Kerner 迭代（复数域），系数经
//    ScalarTraits<T>::ToDouble 中转，因此返回的是近似复根；精确求根
//    不属于本模块的能力范围。
//  * 根的顺序不保证；重根附近收敛较慢，可调大 maxIterations。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "ScalarTraits.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <initializer_list>
#include <type_traits>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>多项式复根。</summary>
    struct PolynomialRoot
    {
        /// <summary>实部。</summary>
        Float64 Real = 0.0;
        /// <summary>虚部。</summary>
        Float64 Imaginary = 0.0;
    };

    /// <summary>
    /// 一元多项式（升幂存储）。系数类型须满足 ScalarTraits 约定。
    /// </summary>
    /// <typeparam name="T">系数类型。</typeparam>
    template <typename T = Float64>
    class Polynomial final
    {
        static_assert(ScalarTraits<T>::IsNumeric,
                      "Polynomial requires a numeric scalar type.");

    public:
        /// <summary>系数类型。</summary>
        using ValueType = T;

    private:
        /// <summary>升幂系数，末尾无零。</summary>
        std::vector<T> coefficients_;

        /// <summary>去掉末尾的零系数。</summary>
        void Normalize() noexcept
        {
            while (!coefficients_.empty() && ScalarTraits<T>::IsZero(coefficients_.back()))
            {
                coefficients_.pop_back();
            }
        }

        /// <summary>复数求值（Horner，供求根使用）。</summary>
        /// <param name="value">复变量。</param>
        /// <returns>函数值。</returns>
        [[nodiscard]] std::complex<Float64> EvaluateComplex(
            const std::complex<Float64>& value) const
        {
            std::complex<Float64> result(0.0, 0.0);
            for (SizeType i = coefficients_.size(); i > 0; --i)
            {
                result = result * value + ScalarTraits<T>::ToDouble(coefficients_[i - 1]);
            }
            return result;
        }

    public:
        /// <summary>构造零多项式。</summary>
        Polynomial() = default;

        /// <summary>由升幂系数构造（自动裁剪末尾零）。</summary>
        /// <param name="coefficients">升幂系数。</param>
        explicit Polynomial(const Collections::List<T>& coefficients)
        {
            coefficients_.reserve(coefficients.Count());
            for (SizeType i = 0; i < coefficients.Count(); ++i)
            {
                coefficients_.push_back(coefficients[i]);
            }
            Normalize();
        }

        /// <summary>由升幂系数初始化列表构造。</summary>
        /// <param name="coefficients">升幂系数。</param>
        Polynomial(std::initializer_list<T> coefficients)
            : coefficients_(coefficients)
        {
            Normalize();
        }

        /// <summary>由实根构造首一多项式 ∏(x − rᵢ)。</summary>
        /// <param name="roots">实根。</param>
        /// <returns>首一多项式。</returns>
        [[nodiscard]] static Polynomial FromRoots(const Collections::List<T>& roots)
        {
            std::vector<T> coefficients{ScalarTraits<T>::One()};
            for (SizeType i = 0; i < roots.Count(); ++i)
            {
                std::vector<T> next(coefficients.size() + 1, ScalarTraits<T>::Zero());
                for (SizeType j = 0; j < coefficients.size(); ++j)
                {
                    next[j] -= roots[i] * coefficients[j];
                    next[j + 1] += coefficients[j];
                }
                coefficients = std::move(next);
            }
            Polynomial result;
            result.coefficients_ = std::move(coefficients);
            result.Normalize();
            return result;
        }

        /// <summary>构造单项式 coefficient·x^degree。</summary>
        /// <param name="coefficient">系数。</param>
        /// <param name="degree">次数。</param>
        /// <returns>单项式。</returns>
        [[nodiscard]] static Polynomial Monomial(T coefficient, SizeType degree)
        {
            Polynomial result;
            result.coefficients_.assign(degree + 1, ScalarTraits<T>::Zero());
            result.coefficients_[degree] = coefficient;
            result.Normalize();
            return result;
        }

        /// <summary>是否为零多项式。</summary>
        /// <returns>为零时 true。</returns>
        [[nodiscard]] bool IsZero() const noexcept { return coefficients_.empty(); }

        /// <summary>次数；零多项式返回 0。</summary>
        /// <returns>次数。</returns>
        [[nodiscard]] SizeType Degree() const noexcept
        {
            return coefficients_.empty() ? 0 : coefficients_.size() - 1;
        }

        /// <summary>升幂系数的副本。</summary>
        /// <returns>系数列表。</returns>
        [[nodiscard]] Collections::List<T> Coefficients() const
        {
            Collections::List<T> result;
            for (const T& value : coefficients_) { result.Add(value); }
            return result;
        }

        /// <summary>首项系数；零多项式返回 0。</summary>
        /// <returns>首项系数。</returns>
        [[nodiscard]] T LeadingCoefficient() const
        {
            return coefficients_.empty() ? ScalarTraits<T>::Zero() : coefficients_.back();
        }

        /// <summary>Horner 求值。</summary>
        /// <param name="value">自变量。</param>
        /// <returns>函数值。</returns>
        [[nodiscard]] T Evaluate(const T& value) const
        {
            T result = ScalarTraits<T>::Zero();
            for (SizeType i = coefficients_.size(); i > 0; --i)
            {
                result = result * value + coefficients_[i - 1];
            }
            return result;
        }

        /// <summary>导函数。</summary>
        /// <returns>导数多项式。</returns>
        [[nodiscard]] Polynomial Derivative() const
        {
            Polynomial result;
            if (coefficients_.size() < 2) { return result; }
            result.coefficients_.resize(coefficients_.size() - 1);
            for (SizeType i = 1; i < coefficients_.size(); ++i)
            {
                result.coefficients_[i - 1] =
                    coefficients_[i] * ScalarTraits<T>::FromSize(i);
            }
            result.Normalize();
            return result;
        }

        /// <summary>不定积分（常数项可指定）；要求可除标量。</summary>
        /// <param name="constant">积分常数。</param>
        /// <returns>原函数多项式。</returns>
        [[nodiscard]] Polynomial Integral(T constant = ScalarTraits<T>::Zero()) const
        {
            static_assert(ScalarTraits<T>::SupportsDivision,
                          "Polynomial::Integral needs a scalar type closed under division.");
            Polynomial result;
            result.coefficients_.resize(coefficients_.size() + 1, ScalarTraits<T>::Zero());
            result.coefficients_[0] = constant;
            for (SizeType i = 0; i < coefficients_.size(); ++i)
            {
                result.coefficients_[i + 1] =
                    coefficients_[i] / ScalarTraits<T>::FromSize(i + 1);
            }
            result.Normalize();
            return result;
        }

        /// <summary>加法。</summary>
        /// <param name="other">另一个多项式。</param>
        /// <returns>和。</returns>
        [[nodiscard]] Polynomial operator+(const Polynomial& other) const
        {
            const SizeType size = std::max(coefficients_.size(), other.coefficients_.size());
            Polynomial result;
            result.coefficients_.assign(size, ScalarTraits<T>::Zero());
            for (SizeType i = 0; i < size; ++i)
            {
                const T left = i < coefficients_.size()
                             ? coefficients_[i] : ScalarTraits<T>::Zero();
                const T right = i < other.coefficients_.size()
                              ? other.coefficients_[i] : ScalarTraits<T>::Zero();
                result.coefficients_[i] = left + right;
            }
            result.Normalize();
            return result;
        }

        /// <summary>减法。</summary>
        /// <param name="other">另一个多项式。</param>
        /// <returns>差。</returns>
        [[nodiscard]] Polynomial operator-(const Polynomial& other) const
        {
            const SizeType size = std::max(coefficients_.size(), other.coefficients_.size());
            Polynomial result;
            result.coefficients_.assign(size, ScalarTraits<T>::Zero());
            for (SizeType i = 0; i < size; ++i)
            {
                const T left = i < coefficients_.size()
                             ? coefficients_[i] : ScalarTraits<T>::Zero();
                const T right = i < other.coefficients_.size()
                              ? other.coefficients_[i] : ScalarTraits<T>::Zero();
                result.coefficients_[i] = left - right;
            }
            result.Normalize();
            return result;
        }

        /// <summary>乘法（卷积）。</summary>
        /// <param name="other">另一个多项式。</param>
        /// <returns>积。</returns>
        [[nodiscard]] Polynomial operator*(const Polynomial& other) const
        {
            Polynomial result;
            if (coefficients_.empty() || other.coefficients_.empty()) { return result; }
            result.coefficients_.assign(coefficients_.size() +
                                        other.coefficients_.size() - 1,
                                        ScalarTraits<T>::Zero());
            for (SizeType i = 0; i < coefficients_.size(); ++i)
            {
                for (SizeType j = 0; j < other.coefficients_.size(); ++j)
                {
                    result.coefficients_[i + j] += coefficients_[i] * other.coefficients_[j];
                }
            }
            result.Normalize();
            return result;
        }

        /// <summary>数乘。</summary>
        /// <param name="scalar">标量因子。</param>
        /// <returns>积。</returns>
        [[nodiscard]] Polynomial operator*(const T& scalar) const
        {
            Polynomial result;
            result.coefficients_.reserve(coefficients_.size());
            for (const T& value : coefficients_) { result.coefficients_.push_back(value * scalar); }
            result.Normalize();
            return result;
        }

        /// <summary>长除法：this = quotient·divisor + remainder；要求可除标量。</summary>
        /// <param name="divisor">除数（非零）。</param>
        /// <param name="quotient">商输出。</param>
        /// <param name="remainder">余式输出。</param>
        void Divide(const Polynomial& divisor, Polynomial& quotient,
                    Polynomial& remainder) const
        {
            static_assert(ScalarTraits<T>::SupportsDivision,
                          "Polynomial::Divide needs a scalar type closed under division.");
            if (divisor.IsZero())
            {
                Runtime::ThrowHelpers::ThrowDivideByZero();
            }
            if (IsZero() || Degree() < divisor.Degree())
            {
                quotient = Polynomial();
                remainder = *this;
                return;
            }
            std::vector<T> rest = coefficients_;
            std::vector<T> quotientCoefficients(
                coefficients_.size() - divisor.coefficients_.size() + 1,
                ScalarTraits<T>::Zero());
            const T leading = divisor.coefficients_.back();
            const SizeType divisorDegree = divisor.Degree();
            for (SizeType i = rest.size(); i > divisorDegree;)
            {
                --i;
                const T factor = rest[i] / leading;
                quotientCoefficients[i - divisorDegree] = factor;
                for (SizeType j = 0; j <= divisorDegree; ++j)
                {
                    const SizeType position = i - divisorDegree + j;
                    rest[position] -= factor * divisor.coefficients_[j];
                }
            }
            Polynomial q;
            q.coefficients_ = std::move(quotientCoefficients);
            q.Normalize();
            Polynomial r;
            r.coefficients_ = std::move(rest);
            r.Normalize();
            quotient = q;
            remainder = r;
        }

        /// <summary>
        /// Durand-Kerner 同时迭代求全部复根（内部用 double，返回近似根）。
        /// 要求可除标量。
        /// </summary>
        /// <param name="tolerance">迭代步长容差。</param>
        /// <param name="maxIterations">最大迭代次数。</param>
        /// <returns>根列表（顺序不保证）。</returns>
        [[nodiscard]] Collections::List<PolynomialRoot> Roots(
            Float64 tolerance = 1e-10, SizeType maxIterations = 200) const
        {
            static_assert(ScalarTraits<T>::SupportsDivision,
                          "Polynomial::Roots needs a scalar type closed under division.");
            Collections::List<PolynomialRoot> result;
            if (IsZero())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(
                    "zero polynomial has infinitely many roots");
            }
            const SizeType degree = Degree();
            if (degree == 0) { return result; }
            if (!(tolerance > 0.0) || maxIterations == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("tolerance/maxIterations");
            }
            if (degree == 1)
            {
                PolynomialRoot root;
                root.Real = -ScalarTraits<T>::ToDouble(coefficients_[0]) /
                            ScalarTraits<T>::ToDouble(coefficients_[1]);
                result.Add(root);
                return result;
            }
            const Float64 leading = ScalarTraits<T>::ToDouble(coefficients_.back());
            if (leading == 0.0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(
                    "leading coefficient is not representable in double");
            }
            std::vector<std::complex<Float64>> roots(degree);
            const std::complex<Float64> seed(0.4, 0.9);
            std::complex<Float64> power(1.0, 0.0);
            for (SizeType i = 0; i < degree; ++i)
            {
                roots[i] = power;
                power *= seed;
            }
            for (SizeType iteration = 0; iteration < maxIterations; ++iteration)
            {
                Float64 maximumStep = 0.0;
                for (SizeType i = 0; i < degree; ++i)
                {
                    std::complex<Float64> denominator(1.0, 0.0);
                    for (SizeType j = 0; j < degree; ++j)
                    {
                        if (j == i) { continue; }
                        denominator *= roots[i] - roots[j];
                    }
                    if (std::abs(denominator) < 1e-300)
                    {
                        roots[i] += std::complex<Float64>(1e-6, 1e-6);
                        maximumStep = std::max(maximumStep, 1e-6);
                        continue;
                    }
                    const std::complex<Float64> step =
                        EvaluateComplex(roots[i]) / (denominator * leading);
                    roots[i] -= step;
                    maximumStep = std::max(maximumStep, std::abs(step));
                }
                if (maximumStep < tolerance) { break; }
            }
            const Float64 imaginaryThreshold = tolerance * 100.0;
            for (const std::complex<Float64>& root : roots)
            {
                PolynomialRoot value;
                value.Real = root.real();
                value.Imaginary = std::abs(root.imag()) < imaginaryThreshold
                                  ? 0.0 : root.imag();
                result.Add(value);
            }
            return result;
        }
    };

    /// <summary>Float64 系数多项式（最常用实例的短别名）。</summary>
    using RealPolynomial = Polynomial<Float64>;
}
