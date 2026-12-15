#pragma once

// ============================================================================
//  ASL/Numerics/Complex.h
//  复数（对应 System.Numerics.Complex）
//
//  说明
//  --------------------------------------------------------------------------
//  * 用两个 double 表示（与 .NET 的 Complex 一致，不是 std::complex 的模板）；
//  * 提供 .NET 同名的静态工厂与方法：FromPolarCoordinates / Abs / Phase /
//    Conjugate / Reciprocal / Exp / Log / Log10 / Pow / Sqrt / Sin / Cos / Tan；
//  * 与 std::complex<double> 之间可以显式互转，方便复用标准库的重载。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <cmath>
#include <complex>
#include <limits>

namespace ASL::Numerics
{
    /// <summary>类型 <c>Complex</c>：职责与用法见下列公开成员。</summary>
    struct Complex
    {
        /// <summary>保存 <c>Real</c> 的状态；类型与取值范围见声明。</summary>
        double Real;
        /// <summary>保存 <c>Imaginary</c> 的状态；类型与取值范围见声明。</summary>
        double Imaginary;

        /// <summary>提供 <c>Complex</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Complex() noexcept
            : Real(0.0)
            , Imaginary(0.0)
        {}

        /// <summary>提供 <c>Complex</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="real">其类型与用途由方法签名决定。</param>
        /// <param name="imaginary">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Complex(double real, double imaginary) noexcept
            : Real(real)
            , Imaginary(imaginary)
        {}

        /// <summary>提供 <c>Zero</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Complex Zero() noexcept
        {
            return Complex(0.0, 0.0);
        }

        /// <summary>提供 <c>One</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Complex One() noexcept
        {
            return Complex(1.0, 0.0);
        }

        /// <summary>提供 <c>ImaginaryOne</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Complex ImaginaryOne() noexcept
        {
            return Complex(0.0, 1.0);
        }

        /// <summary>从输入构造或解析出 <c>FromPolarCoordinates</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="magnitude">其类型与用途由方法签名决定。</param>
        /// <param name="phase">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Complex FromPolarCoordinates(double magnitude, double phase)
        {
            return Complex(magnitude * std::cos(phase), magnitude * std::sin(phase));
        }

        // --------------------------------------------------------------------
        // 基本量
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Magnitude</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] double Magnitude() const
        {
            return std::hypot(Real, Imaginary);
        }

        /// <summary>提供 <c>Phase</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] double Phase() const
        {
            return std::atan2(Imaginary, Real);
        }

        /// <summary>提供 <c>Conjugate</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Complex Conjugate() const
        {
            return Complex(Real, -Imaginary);
        }

        /// <summary>提供 <c>Negate</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Complex Negate() const
        {
            return Complex(-Real, -Imaginary);
        }

        /// <summary>提供 <c>Reciprocal</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Complex Reciprocal() const
        {
            double scale = Real * Real + Imaginary * Imaginary;
            if (scale == 0.0)
            {
                return Complex(std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity());
            }
            return Complex(Real / scale, -Imaginary / scale);
        }

        // --------------------------------------------------------------------
        // 运算
        // --------------------------------------------------------------------
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Complex operator+(const Complex& other) const
        {
            return Complex(Real + other.Real, Imaginary + other.Imaginary);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Complex operator-(const Complex& other) const
        {
            return Complex(Real - other.Real, Imaginary - other.Imaginary);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Complex operator*(const Complex& other) const
        {
            return Complex(Real * other.Real - Imaginary * other.Imaginary,
                           Real * other.Imaginary + Imaginary * other.Real);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Complex operator/(const Complex& other) const
        {
            double scale = other.Real * other.Real + other.Imaginary * other.Imaginary;
            if (scale == 0.0)
            {
                return Complex(std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity());
            }
            return Complex((Real * other.Real + Imaginary * other.Imaginary) / scale,
                           (Imaginary * other.Real - Real * other.Imaginary) / scale);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Complex operator-() const
        {
            return Negate();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Complex& operator+=(const Complex& other)
        {
            Real += other.Real;
            Imaginary += other.Imaginary;
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Complex& operator-=(const Complex& other)
        {
            Real -= other.Real;
            Imaginary -= other.Imaginary;
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Complex& operator*=(const Complex& other)
        {
            *this = *this * other;
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Complex& operator/=(const Complex& other)
        {
            *this = *this / other;
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const Complex& other) const noexcept
        {
            return Real == other.Real && Imaginary == other.Imaginary;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const Complex& other) const noexcept
        {
            return !(*this == other);
        }

        // --------------------------------------------------------------------
        // 函数
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Abs</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static double Abs(const Complex& value)
        {
            return value.Magnitude();
        }

        /// <summary>提供 <c>Exp</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Complex Exp(const Complex& value)
        {
            double magnitude = std::exp(value.Real);
            return Complex(magnitude * std::cos(value.Imaginary),
                           magnitude * std::sin(value.Imaginary));
        }

        /// <summary>输出 <c>Log</c> 对应的日志级别消息。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Complex Log(const Complex& value)
        {
            return Complex(std::log(value.Magnitude()), value.Phase());
        }

        /// <summary>提供 <c>Log10</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Complex Log10(const Complex& value)
        {
            Complex natural = Log(value);
            constexpr double ln10 = 2.302585092994045684017991;
            return Complex(natural.Real / ln10, natural.Imaginary / ln10);
        }

        /// <summary>提供 <c>Sqrt</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Complex Sqrt(const Complex& value)
        {
            double magnitude = value.Magnitude();
            if (magnitude == 0.0)
            {
                return Zero();
            }
            double real = std::sqrt((magnitude + value.Real) * 0.5);
            double imaginary = std::sqrt((magnitude - value.Real) * 0.5);
            if (value.Imaginary < 0.0)
            {
                imaginary = -imaginary;
            }
            return Complex(real, imaginary);
        }

        /// <summary>提供 <c>Pow</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="exponent">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Complex Pow(const Complex& value, const Complex& exponent)
        {
            if (exponent == Zero())
            {
                return One();
            }
            if (value == Zero())
            {
                return Zero();
            }
            return Exp(exponent * Log(value));
        }

        /// <summary>提供 <c>Sin</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Complex Sin(const Complex& value)
        {
            return Complex(std::sin(value.Real) * std::cosh(value.Imaginary),
                           std::cos(value.Real) * std::sinh(value.Imaginary));
        }

        /// <summary>提供 <c>Cos</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Complex Cos(const Complex& value)
        {
            return Complex(std::cos(value.Real) * std::cosh(value.Imaginary),
                           -std::sin(value.Real) * std::sinh(value.Imaginary));
        }

        /// <summary>提供 <c>Tan</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Complex Tan(const Complex& value)
        {
            return Sin(value) / Cos(value);
        }

        /// <summary>双曲正弦 sinh(z) = (e^z − e^−z)/2（对应 <c>Complex.Sinh</c>）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Complex Sinh(const Complex& value)
        {
            return Complex(std::sinh(value.Real) * std::cos(value.Imaginary),
                           std::cosh(value.Real) * std::sin(value.Imaginary));
        }

        /// <summary>双曲余弦 cosh(z) = (e^z + e^−z)/2（对应 <c>Complex.Cosh</c>）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Complex Cosh(const Complex& value)
        {
            return Complex(std::cosh(value.Real) * std::cos(value.Imaginary),
                           std::sinh(value.Real) * std::sin(value.Imaginary));
        }

        /// <summary>双曲正切 tanh(z) = sinh(z)/cosh(z)（对应 <c>Complex.Tanh</c>）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Complex Tanh(const Complex& value)
        {
            return Sinh(value) / Cosh(value);
        }

        /// <summary>
        /// 反正弦 asin(z) = −i·log(iz + √(1 − z²))（对应 <c>Complex.Asin</c>）。
        /// 与 .NET 的差异：.NET 对实部在 [−1,1] 之外的**实参**直接返回 NaN，
        /// 这里给出数学上正确的复数值（与 Python cmath 一致）。
        /// </summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Complex Asin(const Complex& value)
        {
            // 实轴上 |x| > 1 时，两条分支只差虚部符号；C99 / Python 取
            // "从上半平面连续"的那条，即 ±π/2 + i·acosh(|x|)。
            if (value.Imaginary == 0.0 && (value.Real > 1.0 || value.Real < -1.0))
            {
                const double halfPi = std::acos(-1.0) / 2.0;
                const double magnitude = std::acosh(std::fabs(value.Real));
                return Complex(value.Real > 0.0 ? halfPi : -halfPi, magnitude);
            }
            const Complex one = One();
            return -ImaginaryOne() * Log(ImaginaryOne() * value + Sqrt(one - value * value));
        }

        /// <summary>反余弦 acos(z) = π/2 − asin(z)（对应 <c>Complex.Acos</c>）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Complex Acos(const Complex& value)
        {
            return Complex(std::acos(-1.0) / 2.0, 0.0) - Asin(value);
        }

        /// <summary>
        /// 反正切 atan(z) = (i/2)·(log(1 − iz) − log(1 + iz))（对应 <c>Complex.Atan</c>）。
        /// </summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Complex Atan(const Complex& value)
        {
            const Complex imaginary = ImaginaryOne();
            const Complex one = One();
            return (imaginary / Complex(2.0, 0.0)) *
                   (Log(one - imaginary * value) - Log(one + imaginary * value));
        }

        /// <summary>任一分量是否为 NaN（对应 <c>Complex.IsNaN</c>）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsNaN() const noexcept
        {
            return std::isnan(Real) || std::isnan(Imaginary);
        }

        /// <summary>任一分量是否为无穷（对应 <c>Complex.IsInfinity</c>）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsInfinity() const noexcept
        {
            return std::isinf(Real) || std::isinf(Imaginary);
        }

        /// <summary>两个分量是否都是有限值（对应 <c>Complex.IsFinite</c>）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsFinite() const noexcept
        {
            return std::isfinite(Real) && std::isfinite(Imaginary);
        }

        // --------------------------------------------------------------------
        // 与 std::complex 互转
        // --------------------------------------------------------------------
        /// <summary>提供 <c>ToStd</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] std::complex<double> ToStd() const
        {
            return std::complex<double>(Real, Imaginary);
        }

        /// <summary>从输入构造或解析出 <c>FromStd</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Complex FromStd(const std::complex<double>& value)
        {
            return Complex(value.real(), value.imag());
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append("(");
            builder.Append(Real);
            builder.Append(", ");
            builder.Append(Imaginary);
            builder.Append(")");
            return builder.ToStringMove();
        }
    };
}  // namespace ASL::Numerics
