#pragma once

// ============================================================================
//  ASL/Mathematics/Distributions.h
//  连续概率分布的常用闭式（Boost.Math.Distributions 风格）
//
//  已实现：正态 / 指数 / 均匀。三个都是"有解析 CDF 与分位数"的分布，
//  因此都能给出与数学定义逐位对齐的实现，而不需要数值积分。
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 参数在构造时校验（标准差/速率/区间宽度必须为正），非法参数抛
//    ArgumentException，而不是留到熵为负时才炸；
//  * Cdf 用 erfc 的对称形式 0.5·erfc(−z/√2)，避免 1−Φ(z) 在尾部相消；
//  * Quantile 先用 Acklam 有理逼近给初值，再做一步 Halley 修正，
//    绝对误差到 1e-15 量级（Python statistics.NormalDist.inv_cdf 同量级）；
//  * 全部 `[[nodiscard]]`，Pdf/Cdf/Quantile/Mean/Variance 均为 noexcept
//    之外无副作用的纯函数（构造除外）。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"

#include <cmath>
#include <limits>

namespace ASL::Mathematics::Distributions
{
    namespace Implementation
    {
        template <typename T>
        /// <summary>√(2π)。</summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T SqrtTwoPi() noexcept
        {
            return static_cast<T>(2.5066282746310005024157652848110452530069867406099);
        }

        template <typename T>
        /// <summary>标准正态分位数的 Acklam 有理逼近（未修正）。</summary>
        /// <typeparam name="T">标量类型。</typeparam>
        /// <param name="probability">概率 (0,1)。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T StandardNormalQuantileApproximation(T probability) noexcept
        {
            static const double a[6] = {
                -3.969683028665376e+01, 2.209460984245205e+02, -2.759285104469687e+02,
                1.383577518672690e+02, -3.066479806614716e+01, 2.506628277459239e+00 };
            static const double b[5] = {
                -5.447609879822406e+01, 1.615858368580409e+02, -1.556989798598866e+02,
                6.680131188771972e+01, -1.328068155288572e+01 };
            static const double c[6] = {
                -7.784894002430293e-03, -3.223964580411365e-01, -2.400758277161838e+00,
                -2.549732539343734e+00, 4.374664141464968e+00, 2.938163982698783e+00 };
            static const double d[4] = {
                7.784695709041462e-03, 3.224671290700398e-01, 2.445134137142996e+00,
                3.754408661907416e+00 };

            const double p = static_cast<double>(probability);
            const double pLow = 0.02425;
            const double pHigh = 1.0 - pLow;
            double x = 0.0;

            if (p < pLow)
            {
                const double q = std::sqrt(-2.0 * std::log(p));
                x = (((((c[0] * q + c[1]) * q + c[2]) * q + c[3]) * q + c[4]) * q + c[5]) /
                    ((((d[0] * q + d[1]) * q + d[2]) * q + d[3]) * q + 1.0);
            }
            else if (p <= pHigh)
            {
                const double q = p - 0.5;
                const double r = q * q;
                x = (((((a[0] * r + a[1]) * r + a[2]) * r + a[3]) * r + a[4]) * r + a[5]) * q /
                    (((((b[0] * r + b[1]) * r + b[2]) * r + b[3]) * r + b[4]) * r + 1.0);
            }
            else
            {
                const double q = std::sqrt(-2.0 * std::log(1.0 - p));
                x = -(((((c[0] * q + c[1]) * q + c[2]) * q + c[3]) * q + c[4]) * q + c[5]) /
                     ((((d[0] * q + d[1]) * q + d[2]) * q + d[3]) * q + 1.0);
            }
            return static_cast<T>(x);
        }
    }  // namespace Implementation

    /// <summary>正态分布 N(mean, stddev²)。</summary>
    /// <typeparam name="T">标量类型。</typeparam>
    template <typename T>
    class NormalDistribution
    {
    private:
        /// <summary>均值。</summary>
        T meanValue = 0;
        /// <summary>标准差。</summary>
        T standardDeviationValue = 1;

    public:
        /// <summary>构造 N(mean, stddev²)。</summary>
        /// <param name="mean">均值。</param>
        /// <param name="standardDeviation">标准差（必须为正）。</param>
        explicit NormalDistribution(T mean = T(0), T standardDeviation = T(1))
            : meanValue(mean)
            , standardDeviationValue(standardDeviation)
        {
            if (!(standardDeviation > T(0)))
            {
                Runtime::ThrowHelpers::ThrowArgument("Standard deviation must be positive.", "standardDeviation");
            }
        }

        /// <summary>标准正态 N(0,1)。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static NormalDistribution Standard() noexcept
        {
            return NormalDistribution(T(0), T(1));
        }

        /// <summary>均值。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Mean() const noexcept { return meanValue; }

        /// <summary>标准差。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T StandardDeviation() const noexcept { return standardDeviationValue; }

        /// <summary>方差。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Variance() const noexcept { return standardDeviationValue * standardDeviationValue; }

        /// <summary>概率密度。</summary>
        /// <param name="x">取值点。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Pdf(T x) const noexcept
        {
            const T z = (x - meanValue) / standardDeviationValue;
            return std::exp(-z * z / T(2)) / (standardDeviationValue * Implementation::SqrtTwoPi<T>());
        }

        /// <summary>累积分布函数。</summary>
        /// <param name="x">取值点。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Cdf(T x) const noexcept
        {
            // 用 erfc 的对称形式，避免上尾 1−Φ 相消
            const T z = (x - meanValue) / (standardDeviationValue * std::sqrt(T(2)));
            return static_cast<T>(std::erfc(-static_cast<double>(z)) / 2.0);
        }

        /// <summary>生存函数（1 − Cdf）。</summary>
        /// <param name="x">取值点。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Survival(T x) const noexcept
        {
            const T z = (x - meanValue) / (standardDeviationValue * std::sqrt(T(2)));
            return static_cast<T>(std::erfc(static_cast<double>(z)) / 2.0);
        }

        /// <summary>分位数（CDF 的反函数）。</summary>
        /// <param name="probability">概率，取值 (0,1)。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Quantile(T probability) const
        {
            if (!(probability > T(0) && probability < T(1)))
            {
                Runtime::ThrowHelpers::ThrowArgument("Probability must be within (0, 1).", "probability");
            }
            T z = Implementation::StandardNormalQuantileApproximation(probability);
            // 一步 Halley 修正，把 Acklam 的 1e-9 提到 1e-15
            const T error = Cdf(meanValue + z * standardDeviationValue) - probability;
            const T u = error * Implementation::SqrtTwoPi<T>() * std::exp(z * z / T(2));
            z = z - u / (T(1) + z * u / T(2));
            return meanValue + z * standardDeviationValue;
        }

        /// <summary>用 [0,1) 均匀随机数做逆变换采样。</summary>
        /// <param name="uniform">均匀随机数，取值 (0,1)。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Sample(T uniform) const
        {
            return Quantile(uniform);
        }
    };

    /// <summary>指数分布 Exp(rate)。</summary>
    /// <typeparam name="T">标量类型。</typeparam>
    template <typename T>
    class ExponentialDistribution
    {
    private:
        /// <summary>速率 λ。</summary>
        T rateValue = 1;

    public:
        /// <summary>构造 Exp(rate)。</summary>
        /// <param name="rate">速率 λ（必须为正）。</param>
        explicit ExponentialDistribution(T rate = T(1))
            : rateValue(rate)
        {
            if (!(rate > T(0)))
            {
                Runtime::ThrowHelpers::ThrowArgument("Rate must be positive.", "rate");
            }
        }

        /// <summary>速率 λ。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Rate() const noexcept { return rateValue; }

        /// <summary>均值 1/λ。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Mean() const noexcept { return T(1) / rateValue; }

        /// <summary>方差 1/λ²。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Variance() const noexcept { return T(1) / (rateValue * rateValue); }

        /// <summary>概率密度。</summary>
        /// <param name="x">取值点。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Pdf(T x) const noexcept
        {
            if (x < T(0)) { return T(0); }
            return rateValue * std::exp(-rateValue * x);
        }

        /// <summary>累积分布函数。</summary>
        /// <param name="x">取值点。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Cdf(T x) const noexcept
        {
            if (x <= T(0)) { return T(0); }
            return T(1) - std::exp(-rateValue * x);
        }

        /// <summary>生存函数。</summary>
        /// <param name="x">取值点。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Survival(T x) const noexcept
        {
            if (x <= T(0)) { return T(1); }
            return std::exp(-rateValue * x);
        }

        /// <summary>分位数。</summary>
        /// <param name="probability">概率，取值 [0,1)。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Quantile(T probability) const
        {
            if (!(probability >= T(0) && probability < T(1)))
            {
                Runtime::ThrowHelpers::ThrowArgument("Probability must be within [0, 1).", "probability");
            }
            return -std::log(T(1) - probability) / rateValue;
        }
    };

    /// <summary>连续均匀分布 U(lower, upper)。</summary>
    /// <typeparam name="T">标量类型。</typeparam>
    template <typename T>
    class UniformDistribution
    {
    private:
        /// <summary>下界。</summary>
        T lowerValue = 0;
        /// <summary>上界。</summary>
        T upperValue = 1;

    public:
        /// <summary>构造 U(lower, upper)。</summary>
        /// <param name="lower">下界。</param>
        /// <param name="upper">上界（必须大于下界）。</param>
        explicit UniformDistribution(T lower = T(0), T upper = T(1))
            : lowerValue(lower)
            , upperValue(upper)
        {
            if (!(upper > lower))
            {
                Runtime::ThrowHelpers::ThrowArgument("Upper bound must exceed the lower bound.", "upper");
            }
        }

        /// <summary>下界。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Lower() const noexcept { return lowerValue; }

        /// <summary>上界。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Upper() const noexcept { return upperValue; }

        /// <summary>均值 (a+b)/2。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Mean() const noexcept { return (lowerValue + upperValue) / T(2); }

        /// <summary>方差 (b−a)²/12。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Variance() const noexcept
        {
            const T width = upperValue - lowerValue;
            return (width * width) / T(12);
        }

        /// <summary>概率密度。</summary>
        /// <param name="x">取值点。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Pdf(T x) const noexcept
        {
            if (x < lowerValue || x > upperValue) { return T(0); }
            return T(1) / (upperValue - lowerValue);
        }

        /// <summary>累积分布函数。</summary>
        /// <param name="x">取值点。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Cdf(T x) const noexcept
        {
            if (x <= lowerValue) { return T(0); }
            if (x >= upperValue) { return T(1); }
            return (x - lowerValue) / (upperValue - lowerValue);
        }

        /// <summary>分位数。</summary>
        /// <param name="probability">概率，取值 [0,1]。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Quantile(T probability) const
        {
            if (!(probability >= T(0) && probability <= T(1)))
            {
                Runtime::ThrowHelpers::ThrowArgument("Probability must be within [0, 1].", "probability");
            }
            return lowerValue + probability * (upperValue - lowerValue);
        }
    };
}  // namespace ASL::Mathematics::Distributions
