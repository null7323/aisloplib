#pragma once

// ============================================================================
//  ASL/Mathematics/SpecialFunctions.h
//  特殊函数与数值稳定的初等函数（Boost.Math 风格的轻量子集）
//
//  内容
//  --------------------------------------------------------------------------
//    Gamma / LogGamma / Digamma      —— Lanczos 近似与渐近展开
//    Beta / LogBeta                 —— 由 LogGamma 组合，避免中间溢出
//    Erf / Erfc / InverseErf        —— 误差函数与反函数（标准库 + 牛顿精修）
//    NormalCdf / NormalQuantile     —— 标准正态分布函数与分位数（Acklam + Halley）
//    RegularizedLowerGammaP         —— 正则化下不完全 gamma P(a,x)
//    RegularizedBetaI               —— 正则化不完全 beta I_x(a,b)
//    Softplus / LogSumExp           —— 避免 exp 上溢/下溢的机器学习常用函数
//
//  精度与约定
//  --------------------------------------------------------------------------
//    * Lanczos g=7 / 9 项系数：正实轴上 Gamma 相对误差约 1e-14；
//      负轴用反射公式，非整数处同样可达 ~1e-13。
//    * 不完全 gamma / beta 用级数 + 连分数（Lentz 法），迭代上限 300，
//      收敛阈值 1e-15；不收敛时返回当前最佳值而不是抛异常。
//    * 极点（Gamma 在非正整数、Digamma 在非正整数）返回 NaN 或 ±∞，
//      与 IEEE 754 / std::tgamma 的行为一致。
//    * 所有函数都是 header-only 的静态门面，无状态、无外部依赖。
//    * 类型约定：本模块固定 Float64。超越函数依赖 std::tgamma / std::erf /
//      std::exp 的 double 语义，BigFloat / Rational 没有对应的 std 重载，
//      强行泛型化只会把精度问题藏起来。需要高精度时请用 BigFloat 自带的
//      Power / SquareRoot，或先降精度到 double 再算。
// ============================================================================

#include "../Core/Types.h"

#include <cmath>
#include <limits>

namespace ASL::Mathematics
{
    /// <summary>特殊函数静态门面。</summary>
    class SpecialFunctions final
    {
    private:
        /// <summary>圆周率。</summary>
        /// <returns>π。</returns>
        [[nodiscard]] static constexpr Float64 Pi() noexcept
        {
            return 3.14159265358979323846264338327950288;
        }

        /// <summary>2π 的平方根（正态化常数）。</summary>
        /// <returns>√(2π)。</returns>
        [[nodiscard]] static Float64 SqrtTwoPi() noexcept
        {
            return 2.50662827463100050241576528481104525;
        }

        /// <summary>Lanczos 级数的公共部分（不含最后的 exp/log 因子）。</summary>
        /// <param name="shifted">x - 1。</param>
        /// <returns>级数值。</returns>
        [[nodiscard]] static Float64 LanczosSeries(Float64 shifted) noexcept
        {
            static constexpr Float64 coefficients[9] = {
                0.99999999999980993,
                676.5203681218851,
                -1259.1392167224028,
                771.32342877765313,
                -176.61502916214059,
                12.507343278686905,
                -0.13857109526572012,
                9.9843695780195716e-6,
                1.5056327351493116e-7
            };
            Float64 sum = coefficients[0];
            for (SizeType i = 1; i < 9; ++i)
            {
                sum += coefficients[i] / (shifted + static_cast<Float64>(i));
            }
            return sum;
        }

        /// <summary>不完全 beta 的连分数（Lentz 算法）。</summary>
        /// <param name="a">参数 a。</param>
        /// <param name="b">参数 b。</param>
        /// <param name="x">积分上限。</param>
        /// <returns>连分数值。</returns>
        [[nodiscard]] static Float64 BetaContinuedFraction(Float64 a, Float64 b,
                                                           Float64 x) noexcept
        {
            constexpr Float64 tiny = 1e-300;
            constexpr Float64 tolerance = 1e-15;
            const Float64 qab = a + b;
            const Float64 qap = a + 1.0;
            const Float64 qam = a - 1.0;
            Float64 c = 1.0;
            Float64 d = 1.0 - qab * x / qap;
            if (std::fabs(d) < tiny) { d = tiny; }
            d = 1.0 / d;
            Float64 h = d;
            for (SizeType m = 1; m <= 300; ++m)
            {
                const SizeType m2 = 2 * m;
                Float64 numerator = static_cast<Float64>(m) *
                                    (b - static_cast<Float64>(m)) * x /
                                    ((qam + static_cast<Float64>(m2)) *
                                     (a + static_cast<Float64>(m2)));
                d = 1.0 + numerator * d;
                if (std::fabs(d) < tiny) { d = tiny; }
                c = 1.0 + numerator / c;
                if (std::fabs(c) < tiny) { c = tiny; }
                d = 1.0 / d;
                h *= d * c;

                numerator = -(a + static_cast<Float64>(m)) *
                            (qab + static_cast<Float64>(m)) * x /
                            ((a + static_cast<Float64>(m2)) *
                             (qap + static_cast<Float64>(m2)));
                d = 1.0 + numerator * d;
                if (std::fabs(d) < tiny) { d = tiny; }
                c = 1.0 + numerator / c;
                if (std::fabs(c) < tiny) { c = tiny; }
                d = 1.0 / d;
                const Float64 delta = d * c;
                h *= delta;
                if (std::fabs(delta - 1.0) < tolerance) { break; }
            }
            return h;
        }

    public:
        /// <summary>Gamma 函数 Γ(x)。</summary>
        /// <param name="x">实参。</param>
        /// <returns>Γ(x)；非正整数处返回 NaN。</returns>
        [[nodiscard]] static Float64 Gamma(Float64 x) noexcept
        {
            if (x <= 0.0 && x == std::floor(x))
            {
                return std::numeric_limits<Float64>::quiet_NaN();
            }
            if (x < 0.5)
            {
                return Pi() / (std::sin(Pi() * x) * Gamma(1.0 - x));
            }
            const Float64 shifted = x - 1.0;
            const Float64 t = shifted + 7.5;
            return SqrtTwoPi() * std::pow(t, shifted + 0.5) *
                   std::exp(-t) * LanczosSeries(shifted);
        }

        /// <summary>LogGamma：log|Γ(x)|，大 x 不会先溢出成 inf。</summary>
        /// <param name="x">实参，必须为正。</param>
        /// <returns>log Γ(x)。</returns>
        [[nodiscard]] static Float64 LogGamma(Float64 x) noexcept
        {
            if (!(x > 0.0)) { return std::numeric_limits<Float64>::quiet_NaN(); }
            if (x < 0.5)
            {
                return std::log(Pi() / std::fabs(std::sin(Pi() * x))) - LogGamma(1.0 - x);
            }
            const Float64 shifted = x - 1.0;
            const Float64 t = shifted + 7.5;
            return 0.5 * std::log(2.0 * Pi()) +
                   (shifted + 0.5) * std::log(t) - t +
                   std::log(LanczosSeries(shifted));
        }

        /// <summary>Digamma：ψ(x) = d/dx log Γ(x)。</summary>
        /// <param name="x">实参。</param>
        /// <returns>ψ(x)；非正整数处返回 NaN。</returns>
        [[nodiscard]] static Float64 Digamma(Float64 x) noexcept
        {
            if (x <= 0.0 && x == std::floor(x))
            {
                return std::numeric_limits<Float64>::quiet_NaN();
            }
            if (x < 0.0)
            {
                return Digamma(1.0 - x) - Pi() / std::tan(Pi() * x);
            }
            Float64 result = 0.0;
            while (x < 6.0)
            {
                result -= 1.0 / x;
                x += 1.0;
            }
            const Float64 inverse = 1.0 / x;
            const Float64 square = inverse * inverse;
            result += std::log(x) - 0.5 * inverse -
                      square * (1.0 / 12.0 - square *
                      (1.0 / 120.0 - square *
                      (1.0 / 252.0 - square * (1.0 / 240.0))));
            return result;
        }

        /// <summary>Beta 函数 B(a,b)。</summary>
        /// <param name="a">参数 a，必须为正。</param>
        /// <param name="b">参数 b，必须为正。</param>
        /// <returns>B(a,b)。</returns>
        [[nodiscard]] static Float64 Beta(Float64 a, Float64 b) noexcept
        {
            const Float64 logarithm = LogBeta(a, b);
            if (logarithm < -745.0) { return 0.0; }
            return std::exp(logarithm);
        }

        /// <summary>log B(a,b)。</summary>
        /// <param name="a">参数 a。</param>
        /// <param name="b">参数 b。</param>
        /// <returns>log B(a,b)。</returns>
        [[nodiscard]] static Float64 LogBeta(Float64 a, Float64 b) noexcept
        {
            return LogGamma(a) + LogGamma(b) - LogGamma(a + b);
        }

        /// <summary>误差函数 erf(x)。</summary>
        /// <param name="x">实参。</param>
        /// <returns>erf(x)。</returns>
        [[nodiscard]] static Float64 Erf(Float64 x) noexcept
        {
            return std::erf(x);
        }

        /// <summary>互补误差函数 erfc(x)。</summary>
        /// <param name="x">实参。</param>
        /// <returns>erfc(x)。</returns>
        [[nodiscard]] static Float64 Erfc(Float64 x) noexcept
        {
            return std::erfc(x);
        }

        /// <summary>标准正态分布累积分布函数 Φ(x)。</summary>
        /// <param name="x">实参。</param>
        /// <returns>P(Z &lt;= x)。</returns>
        [[nodiscard]] static Float64 NormalCdf(Float64 x) noexcept
        {
            return 0.5 * std::erfc(-x / std::sqrt(2.0));
        }

        /// <summary>标准正态分位数 Φ⁻¹(p)（Acklam 有理近似 + Halley 精修）。</summary>
        /// <param name="probability">概率 p，必须在 (0,1)。</param>
        /// <returns>分位数；端点返回 ±∞，非法输入返回 NaN。</returns>
        [[nodiscard]] static Float64 NormalQuantile(Float64 probability) noexcept
        {
            const Float64 infinity = std::numeric_limits<Float64>::infinity();
            if (probability <= 0.0) { return -infinity; }
            if (probability >= 1.0) { return infinity; }
            if (!(probability > 0.0 && probability < 1.0))
            {
                return std::numeric_limits<Float64>::quiet_NaN();
            }
            static constexpr Float64 a[6] = {
                -3.969683028665376e+01, 2.209460984245205e+02,
                -2.759285104469687e+02, 1.383577518672690e+02,
                -3.066479806614716e+01, 2.506628277459239e+00
            };
            static constexpr Float64 b[5] = {
                -5.447609879822406e+01, 1.615858368580409e+02,
                -1.556989798598866e+02, 6.680131188771972e+01,
                -1.328068155288572e+01
            };
            static constexpr Float64 c[6] = {
                -7.784894002430293e-03, -3.223964580411365e-01,
                -2.400758277161838e+00, -2.549732539343734e+00,
                4.374664141464968e+00, 2.938163982698783e+00
            };
            static constexpr Float64 d[4] = {
                7.784695709041462e-03, 3.224671290700398e-01,
                2.445134137142996e+00, 3.754408661907416e+00
            };
            constexpr Float64 lower = 0.02425;
            Float64 result = 0.0;
            if (probability < lower)
            {
                const Float64 q = std::sqrt(-2.0 * std::log(probability));
                result = (((((c[0] * q + c[1]) * q + c[2]) * q + c[3]) * q + c[4]) * q + c[5]) /
                         ((((d[0] * q + d[1]) * q + d[2]) * q + d[3]) * q + 1.0);
            }
            else if (probability <= 1.0 - lower)
            {
                const Float64 q = probability - 0.5;
                const Float64 r = q * q;
                result = (((((a[0] * r + a[1]) * r + a[2]) * r + a[3]) * r + a[4]) * r + a[5]) * q /
                         (((((b[0] * r + b[1]) * r + b[2]) * r + b[3]) * r + b[4]) * r + 1.0);
            }
            else
            {
                const Float64 q = std::sqrt(-2.0 * std::log(1.0 - probability));
                result = -(((((c[0] * q + c[1]) * q + c[2]) * q + c[3]) * q + c[4]) * q + c[5]) /
                          ((((d[0] * q + d[1]) * q + d[2]) * q + d[3]) * q + 1.0);
            }
            // Halley 精修：把近似误差从 ~1e-9 压到机器精度
            const Float64 error = NormalCdf(result) - probability;
            const Float64 density = std::exp(-0.5 * result * result) / SqrtTwoPi();
            const Float64 u = error / density;
            return result - u / (1.0 + result * u / 2.0);
        }

        /// <summary>反误差函数 erf⁻¹(p)。</summary>
        /// <param name="probability">概率 p，必须在 (-1,1)。</param>
        /// <returns>erf⁻¹(p)。</returns>
        [[nodiscard]] static Float64 InverseErf(Float64 probability) noexcept
        {
            if (!(probability > -1.0 && probability < 1.0))
            {
                return std::numeric_limits<Float64>::quiet_NaN();
            }
            Float64 result = NormalQuantile((probability + 1.0) * 0.5) / std::sqrt(2.0);
            for (SizeType i = 0; i < 2; ++i)
            {
                const Float64 derivative = 2.0 / std::sqrt(Pi()) * std::exp(-result * result);
                result -= (std::erf(result) - probability) / derivative;
            }
            return result;
        }

        /// <summary>正则化下不完全 gamma P(a,x) = γ(a,x)/Γ(a)。</summary>
        /// <param name="a">形状参数，必须为正。</param>
        /// <param name="x">积分上限，必须非负。</param>
        /// <returns>[0,1] 概率。</returns>
        [[nodiscard]] static Float64 RegularizedLowerGammaP(Float64 a, Float64 x) noexcept
        {
            if (!(a > 0.0) || x < 0.0)
            {
                return std::numeric_limits<Float64>::quiet_NaN();
            }
            if (x == 0.0) { return 0.0; }
            const Float64 exponent = -x + a * std::log(x) - LogGamma(a);
            if (exponent < -745.0) { return 0.0; }
            if (x < a + 1.0)
            {
                Float64 sum = 1.0 / a;
                Float64 term = sum;
                Float64 denominator = a;
                for (SizeType n = 1; n <= 300; ++n)
                {
                    denominator += 1.0;
                    term *= x / denominator;
                    sum += term;
                    if (std::fabs(term) < std::fabs(sum) * 1e-15) { break; }
                }
                const Float64 value = sum * std::exp(exponent);
                return value < 0.0 ? 0.0 : (value > 1.0 ? 1.0 : value);
            }
            constexpr Float64 tiny = 1e-300;
            Float64 b = x + 1.0 - a;
            Float64 c = 1.0 / tiny;
            Float64 d = 1.0 / (b == 0.0 ? tiny : b);
            Float64 h = d;
            for (SizeType i = 1; i <= 300; ++i)
            {
                const Float64 numerator = -static_cast<Float64>(i) *
                                          (static_cast<Float64>(i) - a);
                b += 2.0;
                d = numerator * d + b;
                if (std::fabs(d) < tiny) { d = tiny; }
                c = b + numerator / c;
                if (std::fabs(c) < tiny) { c = tiny; }
                d = 1.0 / d;
                const Float64 delta = d * c;
                h *= delta;
                if (std::fabs(delta - 1.0) < 1e-15) { break; }
            }
            const Float64 value = 1.0 - std::exp(exponent) * h;
            return value < 0.0 ? 0.0 : (value > 1.0 ? 1.0 : value);
        }

        /// <summary>正则化不完全 beta I_x(a,b)。</summary>
        /// <param name="a">参数 a，必须为正。</param>
        /// <param name="b">参数 b，必须为正。</param>
        /// <param name="x">积分上限，必须在 [0,1]。</param>
        /// <returns>[0,1] 概率。</returns>
        [[nodiscard]] static Float64 RegularizedBetaI(Float64 a, Float64 b,
                                                      Float64 x) noexcept
        {
            if (!(a > 0.0) || !(b > 0.0) || x < 0.0 || x > 1.0)
            {
                return std::numeric_limits<Float64>::quiet_NaN();
            }
            if (x <= 0.0) { return 0.0; }
            if (x >= 1.0) { return 1.0; }
            const Float64 front = std::exp(LogGamma(a + b) - LogGamma(a) - LogGamma(b) +
                                           a * std::log(x) + b * std::log(1.0 - x));
            Float64 value = 0.0;
            if (x < (a + 1.0) / (a + b + 2.0))
            {
                value = front * BetaContinuedFraction(a, b, x) / a;
            }
            else
            {
                value = 1.0 - front * BetaContinuedFraction(b, a, 1.0 - x) / b;
            }
            return value < 0.0 ? 0.0 : (value > 1.0 ? 1.0 : value);
        }

        /// <summary>softplus(x) = log(1 + e^x)，大 x 不溢出。</summary>
        /// <param name="x">实参。</param>
        /// <returns>softplus(x)。</returns>
        [[nodiscard]] static Float64 Softplus(Float64 x) noexcept
        {
            if (x > 30.0) { return x; }
            if (x < -30.0) { return std::exp(x); }
            return std::log1p(std::exp(x));
        }

        /// <summary>log(e^a + e^b)，避免分别取指数导致的溢出。</summary>
        /// <param name="a">第一个对数尺度值。</param>
        /// <param name="b">第二个对数尺度值。</param>
        /// <returns>log(e^a + e^b)。</returns>
        [[nodiscard]] static Float64 LogSumExp(Float64 a, Float64 b) noexcept
        {
            const Float64 maximum = a > b ? a : b;
            const Float64 minimum = a > b ? b : a;
            if (maximum == -std::numeric_limits<Float64>::infinity())
            {
                return maximum;
            }
            return maximum + std::log1p(std::exp(minimum - maximum));
        }
    };
}
