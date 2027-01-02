#pragma once

// ============================================================================
//  ASL/Mathematics/TimeSeries.h
//  时间序列：移动平均、指数平滑、Holt / Holt-Winters、自相关、差分、季节指数
//
//  内容
//  --------------------------------------------------------------------------
//    TimeSeries::SimpleMovingAverage   —— 简单移动平均（前 window−1 项为 NaN）
//    TimeSeries::ExponentialSmoothing  —— 单指数平滑（水平项）
//    TimeSeries::HoltLinear            —— 双指数平滑（水平 + 趋势）与预测
//    TimeSeries::HoltWinters           —— 三指数平滑（水平 + 趋势 + 加法季节）
//    TimeSeries::Autocorrelation       —— 均值中心化的自相关系数
//    TimeSeries::Difference            —— 逐阶差分
//    TimeSeries::SeasonalIndices       —— 加法季节指数（去均值，中心化移动平均）
//    TimeSeries::LinearTrend           —— 最小二乘线性趋势
//
//  约定
//  --------------------------------------------------------------------------
//    * 所有函数按时间顺序接收观测值，不修改入参；
//    * 平滑类结果与输入等长，无法估计的前若干项用 quiet_NaN 填充；
//    * Holt-Winters 使用加法模型，要求样本数 ≥ 2×seasonLength；
//    * 参数越界（窗口为 0、alpha ∉ (0,1]、季节长度过大）直接抛异常。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "ScalarTraits.h"
#include "../Runtime/Exceptions.h"

#include <cmath>
#include <limits>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>线性趋势 y = slope·t + intercept。</summary>
    template <typename T = Float64>
    struct TrendLine
    {
        /// <summary>斜率（每个时间步的变化量）。</summary>
        T Slope = ScalarTraits<T>::Zero();
        /// <summary>截距（t = 0 处的值）。</summary>
        T Intercept = ScalarTraits<T>::Zero();
    };

    /// <summary>Holt 双指数平滑结果。</summary>
    template <typename T = Float64>
    struct HoltLinearResult
    {
        /// <summary>样本内一步预测（首项为原值）。</summary>
        Collections::List<T> Fitted;
        /// <summary>最终水平项。</summary>
        T Level = ScalarTraits<T>::Zero();
        /// <summary>最终趋势项。</summary>
        T Trend = ScalarTraits<T>::Zero();
        /// <summary>水平平滑系数。</summary>
        T Alpha = ScalarTraits<T>::Zero();
        /// <summary>趋势平滑系数。</summary>
        T Beta = ScalarTraits<T>::Zero();

        /// <summary>向前预测若干步。</summary>
        /// <param name="steps">步数。</param>
        /// <returns>预测值列表。</returns>
        [[nodiscard]] Collections::List<T> Forecast(SizeType steps) const
        {
            Collections::List<T> result;
            for (SizeType h = 1; h <= steps; ++h)
            {
                result.Add(Level + ScalarTraits<T>::FromSize(h) * Trend);
            }
            return result;
        }
    };

    /// <summary>Holt-Winters 加法模型结果。</summary>
    template <typename T = Float64>
    struct HoltWintersResult
    {
        /// <summary>样本内一步预测（前 seasonLength 项为 NaN）。</summary>
        Collections::List<T> Fitted;
        /// <summary>最终水平项。</summary>
        T Level = ScalarTraits<T>::Zero();
        /// <summary>最终趋势项。</summary>
        T Trend = ScalarTraits<T>::Zero();
        /// <summary>季节项（长度 = seasonLength，和约为 0）。</summary>
        Collections::List<T> Seasonal;
        /// <summary>水平平滑系数。</summary>
        T Alpha = ScalarTraits<T>::Zero();
        /// <summary>趋势平滑系数。</summary>
        T Beta = ScalarTraits<T>::Zero();
        /// <summary>季节平滑系数。</summary>
        T Gamma = ScalarTraits<T>::Zero();
        /// <summary>季节长度。</summary>
        SizeType SeasonLength = 0;
        /// <summary>样本数（预测起点）。</summary>
        SizeType SampleCount = 0;

        /// <summary>向前预测若干步（加法季节项）。</summary>
        /// <param name="steps">步数。</param>
        /// <returns>预测值列表。</returns>
        [[nodiscard]] Collections::List<T> Forecast(SizeType steps) const
        {
            Collections::List<T> result;
            if (SeasonLength == 0) { return result; }
            for (SizeType h = 1; h <= steps; ++h)
            {
                const SizeType index = (SampleCount + h - 1) % SeasonLength;
                result.Add(Level + ScalarTraits<T>::FromSize(h) * Trend + Seasonal[index]);
            }
            return result;
        }
    };

    /// <summary>时间序列静态门面。</summary>
    template <typename T = Float64>
    class TimeSeries final
    {
    private:
        /// <summary>NaN。</summary>
        /// <returns>quiet_NaN。</returns>
        [[nodiscard]] static T NotANumber() noexcept
        {
            return std::numeric_limits<T>::quiet_NaN();
        }

        /// <summary>校验非空。</summary>
        /// <param name="values">序列。</param>
        /// <param name="minimum">最少样本数。</param>
        static void RequireSize(const Collections::List<T>& values, SizeType minimum)
        {
            if (values.Count() < minimum)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("values");
            }
        }

        /// <summary>校验平滑系数。</summary>
        /// <param name="value">系数。</param>
        static void RequireRate(T value)
        {
            if (!(value > ScalarTraits<T>::Zero() && value <= ScalarTraits<T>::One()))
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("smoothing rate");
            }
        }

    public:
        /// <summary>简单移动平均；前 window−1 项为 NaN。</summary>
        /// <param name="values">观测值。</param>
        /// <param name="window">窗口长度，至少 1 且不超过样本数。</param>
        /// <returns>与输入等长的移动平均。</returns>
        [[nodiscard]] static Collections::List<T> SimpleMovingAverage(
            const Collections::List<T>& values, SizeType window)
        {
            RequireSize(values, 1);
            if (window == 0 || window > values.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("window");
            }
            Collections::List<T> result;
            T sum = ScalarTraits<T>::Zero();
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                sum += values[i];
                if (i >= window) { sum -= values[i - window]; }
                result.Add(i + 1 >= window ? sum / ScalarTraits<T>::FromSize(window)
                                           : NotANumber());
            }
            return result;
        }

        /// <summary>单指数平滑（首项取原值）。</summary>
        /// <param name="values">观测值。</param>
        /// <param name="alpha">平滑系数，必须在 (0,1]。</param>
        /// <returns>与输入等长的平滑序列。</returns>
        [[nodiscard]] static Collections::List<T> ExponentialSmoothing(
            const Collections::List<T>& values, T alpha)
        {
            RequireSize(values, 1);
            RequireRate(alpha);
            Collections::List<T> result;
            T level = values[0];
            result.Add(level);
            for (SizeType i = 1; i < values.Count(); ++i)
            {
                level = alpha * values[i] + (ScalarTraits<T>::One() - alpha) * level;
                result.Add(level);
            }
            return result;
        }

        /// <summary>Holt 双指数平滑（水平 + 趋势）。</summary>
        /// <param name="values">观测值，至少 2 项。</param>
        /// <param name="alpha">水平平滑系数。</param>
        /// <param name="beta">趋势平滑系数。</param>
        /// <returns>拟合结果与预测参数。</returns>
        [[nodiscard]] static HoltLinearResult<T> HoltLinear(
            const Collections::List<T>& values, T alpha, T beta)
        {
            RequireSize(values, 2);
            RequireRate(alpha);
            RequireRate(beta);
            HoltLinearResult<T> result;
            result.Alpha = alpha;
            result.Beta = beta;
            T level = values[0];
            T trend = values[1] - values[0];
            result.Fitted.Add(values[0]);
            for (SizeType i = 1; i < values.Count(); ++i)
            {
                result.Fitted.Add(level + trend);
                const T previousLevel = level;
                level = alpha * values[i] + (ScalarTraits<T>::One() - alpha) * (level + trend);
                trend = beta * (level - previousLevel) + (ScalarTraits<T>::One() - beta) * trend;
            }
            result.Level = level;
            result.Trend = trend;
            return result;
        }

        /// <summary>Holt-Winters 加法模型（水平 + 趋势 + 季节）。</summary>
        /// <param name="values">观测值，至少 2×seasonLength。</param>
        /// <param name="seasonLength">季节长度，至少 2。</param>
        /// <param name="alpha">水平平滑系数。</param>
        /// <param name="beta">趋势平滑系数。</param>
        /// <param name="gamma">季节平滑系数。</param>
        /// <returns>拟合结果与预测参数。</returns>
        [[nodiscard]] static HoltWintersResult<T> HoltWinters(
            const Collections::List<T>& values, SizeType seasonLength,
            T alpha, T beta, T gamma)
        {
            if (seasonLength < 2 || values.Count() < 2 * seasonLength)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("seasonLength");
            }
            RequireRate(alpha);
            RequireRate(beta);
            RequireRate(gamma);

            T firstSeason = ScalarTraits<T>::Zero();
            T secondSeason = ScalarTraits<T>::Zero();
            for (SizeType i = 0; i < seasonLength; ++i)
            {
                firstSeason += values[i];
                secondSeason += values[i + seasonLength];
            }
            firstSeason /= ScalarTraits<T>::FromSize(seasonLength);
            secondSeason /= ScalarTraits<T>::FromSize(seasonLength);
            T level = firstSeason;
            T trend = (secondSeason - firstSeason) /
                            ScalarTraits<T>::FromSize(seasonLength);
            std::vector<T> seasonal(seasonLength, ScalarTraits<T>::Zero());
            for (SizeType i = 0; i < seasonLength; ++i)
            {
                seasonal[i] = values[i] - firstSeason;
            }

            HoltWintersResult<T> result;
            result.Alpha = alpha;
            result.Beta = beta;
            result.Gamma = gamma;
            result.SeasonLength = seasonLength;
            result.SampleCount = values.Count();
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                result.Fitted.Add(NotANumber());
            }
            for (SizeType i = seasonLength; i < values.Count(); ++i)
            {
                const T forecast = level + trend + seasonal[i % seasonLength];
                result.Fitted[i] = forecast;
                const T previousLevel = level;
                level = alpha * (values[i] - seasonal[i % seasonLength]) +
                        (ScalarTraits<T>::One() - alpha) * (level + trend);
                trend = beta * (level - previousLevel) + (ScalarTraits<T>::One() - beta) * trend;
                seasonal[i % seasonLength] = gamma * (values[i] - level) +
                                             (ScalarTraits<T>::One() - gamma) * seasonal[i % seasonLength];
            }
            result.Level = level;
            result.Trend = trend;
            T seasonalSum = ScalarTraits<T>::Zero();
            for (T value : seasonal) { seasonalSum += value; }
            const T seasonalMean = seasonalSum / ScalarTraits<T>::FromSize(seasonLength);
            // 季节项去均值后把均值并入水平项，保证 level + seasonal 的拟合值不变
            result.Level += seasonalMean;
            for (T value : seasonal) { result.Seasonal.Add(value - seasonalMean); }
            return result;
        }

        /// <summary>自相关函数（均值中心化，分母为总平方和）。</summary>
        /// <param name="values">观测值，至少 2 项。</param>
        /// <param name="maxLag">最大滞后阶数，必须小于样本数。</param>
        /// <returns>长度 maxLag+1 的列表，r[0] 恒为 1。</returns>
        [[nodiscard]] static Collections::List<T> Autocorrelation(
            const Collections::List<T>& values, SizeType maxLag)
        {
            RequireSize(values, 2);
            if (maxLag >= values.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("maxLag");
            }
            T mean = ScalarTraits<T>::Zero();
            for (SizeType i = 0; i < values.Count(); ++i) { mean += values[i]; }
            mean /= ScalarTraits<T>::FromSize(values.Count());
            T total = ScalarTraits<T>::Zero();
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                const T delta = values[i] - mean;
                total += delta * delta;
            }
            Collections::List<T> result;
            result.Add(ScalarTraits<T>::One());
            if (total <= ScalarTraits<T>::Zero())
            {
                for (SizeType lag = 1; lag <= maxLag; ++lag) { result.Add(ScalarTraits<T>::Zero()); }
                return result;
            }
            for (SizeType lag = 1; lag <= maxLag; ++lag)
            {
                T sum = ScalarTraits<T>::Zero();
                for (SizeType i = lag; i < values.Count(); ++i)
                {
                    sum += (values[i] - mean) * (values[i - lag] - mean);
                }
                result.Add(sum / total);
            }
            return result;
        }

        /// <summary>逐阶差分。</summary>
        /// <param name="values">观测值。</param>
        /// <param name="order">差分阶数，必须小于样本数。</param>
        /// <returns>差分后的序列（长度 = 原长 − order）。</returns>
        [[nodiscard]] static Collections::List<T> Difference(
            const Collections::List<T>& values, SizeType order = 1)
        {
            RequireSize(values, 1);
            if (order >= values.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("order");
            }
            std::vector<T> current;
            current.reserve(values.Count());
            for (SizeType i = 0; i < values.Count(); ++i) { current.push_back(values[i]); }
            for (SizeType level = 0; level < order; ++level)
            {
                std::vector<T> next(current.size() - 1);
                for (SizeType i = 0; i + 1 < current.size(); ++i)
                {
                    next[i] = current[i + 1] - current[i];
                }
                current = std::move(next);
            }
            Collections::List<T> result;
            for (T value : current) { result.Add(value); }
            return result;
        }

        /// <summary>加法季节指数（去均值中心化移动平均）。</summary>
        /// <param name="values">观测值，至少 2×seasonLength。</param>
        /// <param name="seasonLength">季节长度。</param>
        /// <returns>长度 seasonLength、和约为 0 的季节指数。</returns>
        [[nodiscard]] static Collections::List<T> SeasonalIndices(
            const Collections::List<T>& values, SizeType seasonLength)
        {
            if (seasonLength < 2 || values.Count() < 2 * seasonLength)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("seasonLength");
            }
            std::vector<T> sums(seasonLength, ScalarTraits<T>::Zero());
            std::vector<SizeType> counts(seasonLength, 0);
            // 中心化移动平均：偶数窗口取前后各 half，奇数窗口取对称邻域
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                const SizeType half = seasonLength / 2;
                SizeType low = 0;
                SizeType high = 0;
                if (seasonLength % 2 == 0)
                {
                    if (i < half - 1 || i + half >= values.Count()) { continue; }
                    low = i - half + 1;
                    high = i + half;
                }
                else
                {
                    if (i < half || i + half >= values.Count()) { continue; }
                    low = i - half;
                    high = i + half;
                }
                T sum = ScalarTraits<T>::Zero();
                for (SizeType k = low; k <= high; ++k) { sum += values[k]; }
                const T movingAverage = sum / ScalarTraits<T>::FromSize(high - low + 1);
                sums[i % seasonLength] += values[i] - movingAverage;
                counts[i % seasonLength] += 1;
            }
            Collections::List<T> result;
            T total = ScalarTraits<T>::Zero();
            for (SizeType i = 0; i < seasonLength; ++i)
            {
                const T value = counts[i] == 0 ? ScalarTraits<T>::Zero() :
                    sums[i] / ScalarTraits<T>::FromSize(counts[i]);
                result.Add(value);
                total += value;
            }
            const T mean = total / ScalarTraits<T>::FromSize(seasonLength);
            for (SizeType i = 0; i < seasonLength; ++i)
            {
                result[i] = result[i] - mean;
            }
            return result;
        }

        /// <summary>最小二乘线性趋势。</summary>
        /// <param name="values">观测值，至少 2 项。</param>
        /// <returns>斜率与截距。</returns>
        [[nodiscard]] static TrendLine<T> LinearTrend(
            const Collections::List<T>& values)
        {
            RequireSize(values, 2);
            const T n = ScalarTraits<T>::FromSize(values.Count());
            const T meanTime = (n - ScalarTraits<T>::One()) * ScalarTraits<T>::FromDouble(0.5);
            T meanValue = ScalarTraits<T>::Zero();
            for (SizeType i = 0; i < values.Count(); ++i) { meanValue += values[i]; }
            meanValue /= n;
            T covariance = ScalarTraits<T>::Zero();
            T variance = ScalarTraits<T>::Zero();
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                const T dt = ScalarTraits<T>::FromSize(i) - meanTime;
                covariance += dt * (values[i] - meanValue);
                variance += dt * dt;
            }
            TrendLine<T> result;
            result.Slope = variance > ScalarTraits<T>::Zero() ? covariance / variance : ScalarTraits<T>::Zero();
            result.Intercept = meanValue - result.Slope * meanTime;
            return result;
        }
    };
}
