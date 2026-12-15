#pragma once

// ============================================================================
//  ASL/Mathematics/Dual.h
//  Dual<T> —— 前向模式自动微分数（一阶）
//
//  用途
//  --------------------------------------------------------------------------
//  把"值 + 导数"打包成一个标量，于是任何用 + − × ÷ 与初等函数写成的
//  表达式都能顺带算出导数，不需要手写求导公式，也不需要符号系统。
//  因为 Dual 满足 ScalarTraits 约定，它可以直接喂给本目录下的泛型算法：
//
//      Polynomial<Dual<Float64>> p({1.0, 2.0, 3.0});
//      const Dual<Float64> y = p.Evaluate(Dual<Float64>(2.0, 1.0));
//      // y.Value = 17, y.Derivative = 2 + 6·2 = 14（p'(x) = 2 + 6x）
//
//  语义
//  --------------------------------------------------------------------------
//  * Derivative 是"对种子变量"的偏导。多个自变量时，对每个自变量各跑一次
//    （前向模式代价与变量个数成正比；反向模式不在本模块范围）。
//  * 比较只看 Value，不看导数——排序/分支按函数值走，这与 if 在实数上的
//    分段语义一致（分支点不可导处导数取所选分支的导数）。
//  * Exp / Log / Sin / Cos / Pow 要求底层 T 支持相应 std:: 函数，
//    因此只在浮点底层上有定义；Sqrt 走 ScalarTraits，对 BigFloat 也可用。
// ============================================================================

#include "../Core/Types.h"
#include "ScalarTraits.h"

#include <cmath>
#include <type_traits>

namespace ASL::Mathematics
{
    /// <summary>前向自动微分数：值 + 对种子变量的一阶导数。</summary>
    /// <typeparam name="T">底层标量类型。</typeparam>
    template <typename T = Float64>
    struct Dual
    {
        static_assert(ScalarTraits<T>::IsNumeric,
                      "Dual requires a numeric underlying scalar.");

        /// <summary>函数值。</summary>
        T Value = ScalarTraits<T>::Zero();
        /// <summary>对种子变量的导数。</summary>
        T Derivative = ScalarTraits<T>::Zero();

        /// <summary>构造常数（导数为零）。</summary>
        Dual() = default;

        /// <summary>构造常数（导数为零）。</summary>
        /// <param name="value">函数值。</param>
        Dual(const T& value)   // NOLINT(google-explicit-constructor)：需要参与算术
            : Value(value)
            , Derivative(ScalarTraits<T>::Zero())
        {}

        /// <summary>构造"值 + 导数"。</summary>
        /// <param name="value">函数值。</param>
        /// <param name="derivative">导数值。</param>
        Dual(const T& value, const T& derivative)
            : Value(value)
            , Derivative(derivative)
        {}

        /// <summary>加法。</summary>
        /// <param name="other">另一个微分数。</param>
        /// <returns>和。</returns>
        [[nodiscard]] Dual operator+(const Dual& other) const
        {
            return Dual(Value + other.Value, Derivative + other.Derivative);
        }

        /// <summary>减法。</summary>
        /// <param name="other">另一个微分数。</param>
        /// <returns>差。</returns>
        [[nodiscard]] Dual operator-(const Dual& other) const
        {
            return Dual(Value - other.Value, Derivative - other.Derivative);
        }

        /// <summary>乘法（乘积法则）。</summary>
        /// <param name="other">另一个微分数。</param>
        /// <returns>积。</returns>
        [[nodiscard]] Dual operator*(const Dual& other) const
        {
            return Dual(Value * other.Value,
                        Derivative * other.Value + Value * other.Derivative);
        }

        /// <summary>除法（商法则）；除数为零时由底层类型决定行为。</summary>
        /// <param name="other">另一个微分数。</param>
        /// <returns>商。</returns>
        [[nodiscard]] Dual operator/(const Dual& other) const
        {
            const T quotient = Value / other.Value;
            return Dual(quotient,
                        (Derivative - quotient * other.Derivative) / other.Value);
        }

        /// <summary>取负。</summary>
        /// <returns>相反数。</returns>
        [[nodiscard]] Dual operator-() const
        {
            return Dual(ScalarTraits<T>::Zero() - Value,
                        ScalarTraits<T>::Zero() - Derivative);
        }

        /// <summary>取正。</summary>
        /// <returns>自身。</returns>
        [[nodiscard]] Dual operator+() const noexcept { return *this; }

        /// <summary>复合赋值加法。</summary>
        /// <param name="other">另一个微分数。</param>
        /// <returns>自身引用。</returns>
        Dual& operator+=(const Dual& other) { return *this = *this + other; }

        /// <summary>复合赋值减法。</summary>
        /// <param name="other">另一个微分数。</param>
        /// <returns>自身引用。</returns>
        Dual& operator-=(const Dual& other) { return *this = *this - other; }

        /// <summary>复合赋值乘法。</summary>
        /// <param name="other">另一个微分数。</param>
        /// <returns>自身引用。</returns>
        Dual& operator*=(const Dual& other) { return *this = *this * other; }

        /// <summary>复合赋值除法。</summary>
        /// <param name="other">另一个微分数。</param>
        /// <returns>自身引用。</returns>
        Dual& operator/=(const Dual& other) { return *this = *this / other; }

        /// <summary>相等比较（只看函数值）。</summary>
        /// <param name="other">另一个微分数。</param>
        /// <returns>函数值相等时 true。</returns>
        [[nodiscard]] bool operator==(const Dual& other) const noexcept
        {
            return Value == other.Value;
        }

        /// <summary>不等比较（只看函数值）。</summary>
        /// <param name="other">另一个微分数。</param>
        /// <returns>函数值不等时 true。</returns>
        [[nodiscard]] bool operator!=(const Dual& other) const noexcept
        {
            return !(Value == other.Value);
        }

        /// <summary>小于比较（只看函数值）。</summary>
        /// <param name="other">另一个微分数。</param>
        /// <returns>函数值更小时 true。</returns>
        [[nodiscard]] bool operator<(const Dual& other) const noexcept
        {
            return Value < other.Value;
        }

        /// <summary>小于等于比较（只看函数值）。</summary>
        /// <param name="other">另一个微分数。</param>
        /// <returns>函数值不大于时 true。</returns>
        [[nodiscard]] bool operator<=(const Dual& other) const noexcept
        {
            return !(other.Value < Value);
        }

        /// <summary>大于比较（只看函数值）。</summary>
        /// <param name="other">另一个微分数。</param>
        /// <returns>函数值更大时 true。</returns>
        [[nodiscard]] bool operator>(const Dual& other) const noexcept
        {
            return other.Value < Value;
        }

        /// <summary>大于等于比较（只看函数值）。</summary>
        /// <param name="other">另一个微分数。</param>
        /// <returns>函数值不小于时 true。</returns>
        [[nodiscard]] bool operator>=(const Dual& other) const noexcept
        {
            return !(Value < other.Value);
        }
    };

    /// <summary>平方根：d/dx √u = u' / (2√u)。</summary>
    /// <param name="value">被开方数。</param>
    /// <returns>平方根及其导数。</returns>
    template <typename T>
    [[nodiscard]] Dual<T> Sqrt(const Dual<T>& value)
    {
        const T root = ScalarTraits<T>::Sqrt(value.Value);
        const T two = ScalarTraits<T>::FromSize(2);
        return Dual<T>(root, value.Derivative / (two * root));
    }

    /// <summary>绝对值：在零点处取右导数。</summary>
    /// <param name="value">源值。</param>
    /// <returns>绝对值及其导数。</returns>
    template <typename T>
    [[nodiscard]] Dual<T> Abs(const Dual<T>& value)
    {
        if (value.Value < ScalarTraits<T>::Zero())
        {
            return Dual<T>(ScalarTraits<T>::Zero() - value.Value,
                           ScalarTraits<T>::Zero() - value.Derivative);
        }
        return value;
    }

    /// <summary>自然指数：d/dx eᵘ = u'·eᵘ（需要底层浮点）。</summary>
    /// <param name="value">指数。</param>
    /// <returns>eᵘ 及其导数。</returns>
    template <typename T>
    [[nodiscard]] Dual<T> Exp(const Dual<T>& value)
    {
        static_assert(ScalarTraits<T>::IsFloatingScalar,
                      "Dual::Exp needs a floating-point underlying type.");
        const T result = std::exp(value.Value);
        return Dual<T>(result, value.Derivative * result);
    }

    /// <summary>自然对数：d/dx ln u = u' / u（需要底层浮点）。</summary>
    /// <param name="value">真数。</param>
    /// <returns>ln u 及其导数。</returns>
    template <typename T>
    [[nodiscard]] Dual<T> Log(const Dual<T>& value)
    {
        static_assert(ScalarTraits<T>::IsFloatingScalar,
                      "Dual::Log needs a floating-point underlying type.");
        return Dual<T>(std::log(value.Value), value.Derivative / value.Value);
    }

    /// <summary>正弦：d/dx sin u = u'·cos u（需要底层浮点）。</summary>
    /// <param name="value">弧度。</param>
    /// <returns>sin u 及其导数。</returns>
    template <typename T>
    [[nodiscard]] Dual<T> Sin(const Dual<T>& value)
    {
        static_assert(ScalarTraits<T>::IsFloatingScalar,
                      "Dual::Sin needs a floating-point underlying type.");
        return Dual<T>(std::sin(value.Value), value.Derivative * std::cos(value.Value));
    }

    /// <summary>余弦：d/dx cos u = −u'·sin u（需要底层浮点）。</summary>
    /// <param name="value">弧度。</param>
    /// <returns>cos u 及其导数。</returns>
    template <typename T>
    [[nodiscard]] Dual<T> Cos(const Dual<T>& value)
    {
        static_assert(ScalarTraits<T>::IsFloatingScalar,
                      "Dual::Cos needs a floating-point underlying type.");
        return Dual<T>(std::cos(value.Value),
                       ScalarTraits<T>::Zero() - value.Derivative * std::sin(value.Value));
    }

    /// <summary>整数次幂：d/dx uⁿ = n·uⁿ⁻¹·u'。</summary>
    /// <param name="value">底数。</param>
    /// <param name="exponent">指数。</param>
    /// <returns>uⁿ 及其导数。</returns>
    template <typename T>
    [[nodiscard]] Dual<T> Power(const Dual<T>& value, Int64 exponent)
    {
        Dual<T> result(ScalarTraits<T>::One(), ScalarTraits<T>::Zero());
        if (exponent == 0) { return result; }
        const bool negativeExponent = exponent < 0;
        UInt64 remaining = negativeExponent
                         ? static_cast<UInt64>(-(exponent + 1)) + 1
                         : static_cast<UInt64>(exponent);
        Dual<T> factor = value;
        while (remaining > 0)
        {
            if ((remaining & 1U) != 0) { result = result * factor; }
            remaining >>= 1;
            if (remaining > 0) { factor = factor * factor; }
        }
        if (negativeExponent)
        {
            return Dual<T>(ScalarTraits<T>::One(), ScalarTraits<T>::Zero()) / result;
        }
        return result;
    }

    /// <summary>标量左乘（3 * x）。</summary>
    /// <param name="scalar">标量。</param>
    /// <param name="value">微分数。</param>
    /// <returns>积。</returns>
    template <typename T>
    [[nodiscard]] Dual<T> operator*(const T& scalar, const Dual<T>& value)
    {
        return Dual<T>(scalar * value.Value, scalar * value.Derivative);
    }

    /// <summary>标量右乘（x * 3）。</summary>
    /// <param name="value">微分数。</param>
    /// <param name="scalar">标量。</param>
    /// <returns>积。</returns>
    template <typename T>
    [[nodiscard]] Dual<T> operator*(const Dual<T>& value, const T& scalar)
    {
        return Dual<T>(value.Value * scalar, value.Derivative * scalar);
    }

    /// <summary>标量加微分数。</summary>
    /// <param name="scalar">标量。</param>
    /// <param name="value">微分数。</param>
    /// <returns>和。</returns>
    template <typename T>
    [[nodiscard]] Dual<T> operator+(const T& scalar, const Dual<T>& value)
    {
        return Dual<T>(scalar + value.Value, value.Derivative);
    }

    /// <summary>微分数加标量。</summary>
    /// <param name="value">微分数。</param>
    /// <param name="scalar">标量。</param>
    /// <returns>和。</returns>
    template <typename T>
    [[nodiscard]] Dual<T> operator+(const Dual<T>& value, const T& scalar)
    {
        return Dual<T>(value.Value + scalar, value.Derivative);
    }

    /// <summary>标量减微分数。</summary>
    /// <param name="scalar">标量。</param>
    /// <param name="value">微分数。</param>
    /// <returns>差。</returns>
    template <typename T>
    [[nodiscard]] Dual<T> operator-(const T& scalar, const Dual<T>& value)
    {
        return Dual<T>(scalar - value.Value, ScalarTraits<T>::Zero() - value.Derivative);
    }

    /// <summary>微分数减标量。</summary>
    /// <param name="value">微分数。</param>
    /// <param name="scalar">标量。</param>
    /// <returns>差。</returns>
    template <typename T>
    [[nodiscard]] Dual<T> operator-(const Dual<T>& value, const T& scalar)
    {
        return Dual<T>(value.Value - scalar, value.Derivative);
    }

    // ========================================================================
    //  标量特征：让 Dual 进入泛型算法
    // ========================================================================
    /// <summary>Dual 的标量特征（可除、无无穷、按值比较）。</summary>
    /// <typeparam name="T">底层标量类型。</typeparam>
    template <typename T>
    struct ScalarTraits<Dual<T>>
    {
        /// <summary>是否为可参与数值算法的标量。</summary>
        static constexpr bool IsNumeric = true;
        /// <summary>是否精确（前向微分本身不引入额外舍入，但底层多为浮点）。</summary>
        static constexpr bool IsExact = ScalarTraits<T>::IsExact;
        /// <summary>是否具备浮点语义（无无穷，故为假）。</summary>
        static constexpr bool IsFloatingScalar = false;
        /// <summary>除法是否封闭。</summary>
        static constexpr bool SupportsDivision = true;
        /// <summary>是否存在可表示的无穷大。</summary>
        static constexpr bool HasInfinity = false;
        /// <summary>是否有专门实现的平方根。</summary>
        static constexpr bool HasExactSqrt = ScalarTraits<T>::HasExactSqrt;

        /// <summary>零（导数为零）。</summary>
        /// <returns>Dual(0, 0)。</returns>
        [[nodiscard]] static Dual<T> Zero()
        {
            return Dual<T>(ScalarTraits<T>::Zero(), ScalarTraits<T>::Zero());
        }

        /// <summary>一（导数为零）。</summary>
        /// <returns>Dual(1, 0)。</returns>
        [[nodiscard]] static Dual<T> One()
        {
            return Dual<T>(ScalarTraits<T>::One(), ScalarTraits<T>::Zero());
        }

        /// <summary>由 64 位整数构造常数。</summary>
        /// <param name="value">源值。</param>
        /// <returns>导数为零的 Dual。</returns>
        [[nodiscard]] static Dual<T> FromInt(Int64 value)
        {
            return Dual<T>(ScalarTraits<T>::FromInt(value), ScalarTraits<T>::Zero());
        }

        /// <summary>由无符号大小构造常数。</summary>
        /// <param name="value">源值。</param>
        /// <returns>导数为零的 Dual。</returns>
        [[nodiscard]] static Dual<T> FromSize(SizeType value)
        {
            return Dual<T>(ScalarTraits<T>::FromSize(value), ScalarTraits<T>::Zero());
        }

        /// <summary>由 double 构造常数。</summary>
        /// <param name="value">源值。</param>
        /// <returns>导数为零的 Dual。</returns>
        [[nodiscard]] static Dual<T> FromDouble(double value)
        {
            return Dual<T>(ScalarTraits<T>::FromDouble(value), ScalarTraits<T>::Zero());
        }

        /// <summary>取函数值转 double。</summary>
        /// <param name="value">源值。</param>
        /// <returns>近似 double 值。</returns>
        [[nodiscard]] static double ToDouble(const Dual<T>& value)
        {
            return ScalarTraits<T>::ToDouble(value.Value);
        }

        /// <summary>绝对值（导数据此取号）。</summary>
        /// <param name="value">源值。</param>
        /// <returns>绝对值。</returns>
        [[nodiscard]] static Dual<T> Abs(const Dual<T>& value) { return Mathematics::Abs(value); }

        /// <summary>平方根。</summary>
        /// <param name="value">源值。</param>
        /// <returns>平方根。</returns>
        [[nodiscard]] static Dual<T> Sqrt(const Dual<T>& value) { return Mathematics::Sqrt(value); }

        /// <summary>机器精度（导数部分的精度同底层）。</summary>
        /// <returns>eps。</returns>
        [[nodiscard]] static Dual<T> Epsilon()
        {
            return Dual<T>(ScalarTraits<T>::Epsilon(), ScalarTraits<T>::Zero());
        }

        /// <summary>无穷大（不可表示，返回零占位）。</summary>
        /// <returns>零。</returns>
        [[nodiscard]] static Dual<T> Infinity() { return Zero(); }

        /// <summary>是否为零（只看函数值）。</summary>
        /// <param name="value">源值。</param>
        /// <returns>函数值为零时 true。</returns>
        [[nodiscard]] static bool IsZero(const Dual<T>& value)
        {
            return ScalarTraits<T>::IsZero(value.Value);
        }
    };
}
