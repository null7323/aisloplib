#pragma once

// ============================================================================
//  ASL/Mathematics/Statistics.h
//  描述统计与流式累加器（Boost.Accumulators / Boost.Math.Statistics 风格）
//
//  BCL 没有统计模块（System.Math 只有标量函数），这里是独立补充。
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 全部作用于 Span<const T>，不要求调用者先拷贝；需要排序的（中位数、分位数）
//    在内部复制一份，不改动入参；
//  * 方差/协方差默认**样本**口径（除以 n−1），与 .NET 的 LINQ Average 之外的
//    统计库（numpy ddof=1、Python statistics.variance）一致；要总体口径传
//    Sample=false；
//  * 偏度/峰度用"调整"（无偏）定义，与 Excel SKEW / KURT、scipy
//    skew(bias=False) / kurtosis(fisher=True, bias=False) 对齐；
//  * 分位数用 R type 7 / numpy 线性插值口径：
//    h = (n−1)·q，在相邻两个次序统计量之间线性插值；
//  * RunningStatistics 用 Welford / Pébay 单遍算法维护一至四阶中心矩，
//    数值上比"累加 Σx^k"稳定得多，且支持 Merge 做并行分块合并。
// ============================================================================

#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace ASL::Mathematics::Statistics
{
    namespace Implementation
    {
        template <typename T>
        /// <summary>把 Span 复制成可排序的 List。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="values">输入序列。</param>
        /// <returns>已排序的副本。</returns>
        [[nodiscard]] Collections::List<T> SortedCopy(Collections::Span<const T> values)
        {
            Collections::List<T> copy(values.Data(), values.Data() + values.Count());
            std::sort(copy.Data(), copy.Data() + copy.Count());
            return copy;
        }

        /// <summary>要求序列非空。</summary>
        /// <param name="count">元素个数。</param>
        /// <param name="operation">用于报错的操作名。</param>
        inline void RequireNotEmpty(SizeType count, const char* operation)
        {
            if (count == 0)
            {
                Runtime::ThrowHelpers::ThrowArgument(operation, "values");
            }
        }
    }  // namespace Implementation

    template <typename T>
    /// <summary>算术平均值。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <param name="values">输入序列。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] T Mean(Collections::Span<const T> values)
    {
        Implementation::RequireNotEmpty(values.Count(), "Mean requires at least one value.");
        double total = 0.0;
        for (SizeType i = 0; i < values.Count(); ++i)
        {
            total += static_cast<double>(values[i]);
        }
        return static_cast<T>(total / static_cast<double>(values.Count()));
    }

    template <typename T>
    /// <summary>求和。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <param name="values">输入序列。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] T Sum(Collections::Span<const T> values)
    {
        double total = 0.0;
        for (SizeType i = 0; i < values.Count(); ++i)
        {
            total += static_cast<double>(values[i]);
        }
        return static_cast<T>(total);
    }

    template <typename T>
    /// <summary>最小值（空序列返回 quiet_NaN）。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <param name="values">输入序列。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] T MinValue(Collections::Span<const T> values)
    {
        if (values.IsEmpty()) { return std::numeric_limits<T>::quiet_NaN(); }
        T best = values[0];
        for (SizeType i = 1; i < values.Count(); ++i)
        {
            if (values[i] < best) { best = values[i]; }
        }
        return best;
    }

    template <typename T>
    /// <summary>最大值（空序列返回 quiet_NaN）。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <param name="values">输入序列。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] T MaxValue(Collections::Span<const T> values)
    {
        if (values.IsEmpty()) { return std::numeric_limits<T>::quiet_NaN(); }
        T best = values[0];
        for (SizeType i = 1; i < values.Count(); ++i)
        {
            if (values[i] > best) { best = values[i]; }
        }
        return best;
    }

    template <typename T>
    /// <summary>极差（最大值 − 最小值）。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <param name="values">输入序列。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] T Range(Collections::Span<const T> values)
    {
        return static_cast<T>(MaxValue(values) - MinValue(values));
    }

    template <typename T>
    /// <summary>方差（默认样本口径，除以 n−1）。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <param name="values">输入序列。</param>
    /// <param name="sample">true 为样本方差，false 为总体方差。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] T Variance(Collections::Span<const T> values, bool sample = true)
    {
        const SizeType count = values.Count();
        Implementation::RequireNotEmpty(count, "Variance requires at least one value.");
        if (sample && count < 2)
        {
            Runtime::ThrowHelpers::ThrowArgument("Sample variance requires at least two values.", "values");
        }
        const double average = static_cast<double>(Mean(values));
        double total = 0.0;
        for (SizeType i = 0; i < count; ++i)
        {
            const double delta = static_cast<double>(values[i]) - average;
            total += delta * delta;
        }
        const double divisor = static_cast<double>(sample ? count - 1 : count);
        return static_cast<T>(total / divisor);
    }

    template <typename T>
    /// <summary>标准差（默认样本口径）。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <param name="values">输入序列。</param>
    /// <param name="sample">true 为样本标准差。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] T StandardDeviation(Collections::Span<const T> values, bool sample = true)
    {
        return static_cast<T>(std::sqrt(static_cast<double>(Variance(values, sample))));
    }

    template <typename T>
    /// <summary>中位数（等价于 <c>Quantile(values, 0.5)</c>）。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <param name="values">输入序列。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] T Median(Collections::Span<const T> values)
    {
        Implementation::RequireNotEmpty(values.Count(), "Median requires at least one value.");
        const Collections::List<T> sorted = Implementation::SortedCopy(values);
        const SizeType middle = sorted.Count() / 2;
        if ((sorted.Count() % 2) != 0)
        {
            return sorted[middle];
        }
        return static_cast<T>((static_cast<double>(sorted[middle - 1]) +
                               static_cast<double>(sorted[middle])) / 2.0);
    }

    template <typename T>
    /// <summary>
    /// 分位数（R type 7 / numpy 线性插值口径）。
    /// </summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <param name="values">输入序列。</param>
    /// <param name="quantile">分位点，取值 [0,1]。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] T Quantile(Collections::Span<const T> values, double quantile)
    {
        Implementation::RequireNotEmpty(values.Count(), "Quantile requires at least one value.");
        if (!(quantile >= 0.0 && quantile <= 1.0))
        {
            Runtime::ThrowHelpers::ThrowArgument("Quantile must be within [0, 1].", "quantile");
        }
        const Collections::List<T> sorted = Implementation::SortedCopy(values);
        const double position = static_cast<double>(sorted.Count() - 1) * quantile;
        const SizeType lower = static_cast<SizeType>(std::floor(position));
        const SizeType upper = static_cast<SizeType>(std::ceil(position));
        if (lower == upper) { return sorted[lower]; }
        const double fraction = position - static_cast<double>(lower);
        return static_cast<T>(static_cast<double>(sorted[lower]) +
                              (static_cast<double>(sorted[upper]) - static_cast<double>(sorted[lower])) * fraction);
    }

    template <typename T>
    /// <summary>
    /// 偏度（调整/无偏口径，对应 Excel SKEW、scipy skew(bias=False)）。
    /// 需要至少 3 个样本。
    /// </summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <param name="values">输入序列。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] T Skewness(Collections::Span<const T> values)
    {
        const SizeType count = values.Count();
        if (count < 3)
        {
            Runtime::ThrowHelpers::ThrowArgument("Skewness requires at least three values.", "values");
        }
        const double average = static_cast<double>(Mean(values));
        double m2 = 0.0;
        double m3 = 0.0;
        for (SizeType i = 0; i < count; ++i)
        {
            const double delta = static_cast<double>(values[i]) - average;
            m2 += delta * delta;
            m3 += delta * delta * delta;
        }
        m2 /= static_cast<double>(count);
        m3 /= static_cast<double>(count);
        const double n = static_cast<double>(count);
        const double g1 = m3 / std::pow(m2, 1.5);
        return static_cast<T>(g1 * std::sqrt(n * (n - 1.0)) / (n - 2.0));
    }

    template <typename T>
    /// <summary>
    /// 超额峰度（调整/无偏口径，对应 Excel KURT、scipy kurtosis(fisher=True, bias=False)）。
    /// 需要至少 4 个样本。
    /// </summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <param name="values">输入序列。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] T Kurtosis(Collections::Span<const T> values)
    {
        const SizeType count = values.Count();
        if (count < 4)
        {
            Runtime::ThrowHelpers::ThrowArgument("Kurtosis requires at least four values.", "values");
        }
        const double average = static_cast<double>(Mean(values));
        double m2 = 0.0;
        double m4 = 0.0;
        for (SizeType i = 0; i < count; ++i)
        {
            const double delta = static_cast<double>(values[i]) - average;
            const double squared = delta * delta;
            m2 += squared;
            m4 += squared * squared;
        }
        m2 /= static_cast<double>(count);
        m4 /= static_cast<double>(count);
        const double n = static_cast<double>(count);
        const double g2 = m4 / (m2 * m2) - 3.0;
        return static_cast<T>(((n + 1.0) * g2 + 6.0) * (n - 1.0) / ((n - 2.0) * (n - 3.0)));
    }

    template <typename T>
    /// <summary>协方差（默认样本口径）。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <param name="x">第一组观测。</param>
    /// <param name="y">第二组观测。</param>
    /// <param name="sample">true 为样本协方差。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] T Covariance(Collections::Span<const T> x, Collections::Span<const T> y, bool sample = true)
    {
        if (x.Count() != y.Count())
        {
            Runtime::ThrowHelpers::ThrowArgument("Covariance requires equal-length sequences.", "y");
        }
        const SizeType count = x.Count();
        Implementation::RequireNotEmpty(count, "Covariance requires at least one value.");
        if (sample && count < 2)
        {
            Runtime::ThrowHelpers::ThrowArgument("Sample covariance requires at least two values.", "y");
        }
        const double averageX = static_cast<double>(Mean(x));
        const double averageY = static_cast<double>(Mean(y));
        double total = 0.0;
        for (SizeType i = 0; i < count; ++i)
        {
            total += (static_cast<double>(x[i]) - averageX) * (static_cast<double>(y[i]) - averageY);
        }
        return static_cast<T>(total / static_cast<double>(sample ? count - 1 : count));
    }

    template <typename T>
    /// <summary>Pearson 相关系数。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <param name="x">第一组观测。</param>
    /// <param name="y">第二组观测。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] T Correlation(Collections::Span<const T> x, Collections::Span<const T> y)
    {
        const double covariance = static_cast<double>(Covariance(x, y, true));
        const double deviationX = static_cast<double>(StandardDeviation(x, true));
        const double deviationY = static_cast<double>(StandardDeviation(y, true));
        return static_cast<T>(covariance / (deviationX * deviationY));
    }

    /// <summary>一元线性回归结果。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    template <typename T>
    struct LinearFit
    {
        /// <summary>斜率。</summary>
        T Slope = 0;
        /// <summary>截距。</summary>
        T Intercept = 0;
        /// <summary>决定系数 R²。</summary>
        T RSquared = 0;

        /// <summary>在给定 x 处求预测值。</summary>
        /// <param name="x">自变量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Predict(T x) const noexcept
        {
            return static_cast<T>(Slope * x + Intercept);
        }
    };

    template <typename T>
    /// <summary>最小二乘一元线性回归 y = slope·x + intercept。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <param name="x">自变量序列。</param>
    /// <param name="y">因变量序列。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] LinearFit<T> LinearRegression(Collections::Span<const T> x, Collections::Span<const T> y)
    {
        if (x.Count() != y.Count() || x.Count() < 2)
        {
            Runtime::ThrowHelpers::ThrowArgument(
                "LinearRegression requires two equal-length sequences with at least two points.", "y");
        }
        const double averageX = static_cast<double>(Mean(x));
        const double averageY = static_cast<double>(Mean(y));
        double covariance = 0.0;
        double varianceX = 0.0;
        double totalY = 0.0;
        const SizeType xCount = x.Count();
        for (SizeType i = 0; i < xCount; ++i)
        {
            const double dx = static_cast<double>(x[i]) - averageX;
            const double dy = static_cast<double>(y[i]) - averageY;
            covariance += dx * dy;
            varianceX += dx * dx;
            totalY += dy * dy;
        }
        if (varianceX == 0.0)
        {
            Runtime::ThrowHelpers::ThrowArgument("LinearRegression requires distinct x values.", "x");
        }
        LinearFit<T> fit;
        fit.Slope = static_cast<T>(covariance / varianceX);
        fit.Intercept = static_cast<T>(averageY - static_cast<double>(fit.Slope) * averageX);
        fit.RSquared = totalY == 0.0
            ? static_cast<T>(1)
            : static_cast<T>((covariance * covariance) / (varianceX * totalY));
        return fit;
    }

    /// <summary>
    /// 流式统计量（单遍 Welford / Pébay 算法，支持合并）。
    /// </summary>
    /// <typeparam name="T">元素类型。</typeparam>
    template <typename T>
    class RunningStatistics
    {
    private:
        /// <summary>样本数。</summary>
        SizeType count = 0;
        /// <summary>均值。</summary>
        double mean = 0.0;
        /// <summary>二阶中心矩之和。</summary>
        double m2 = 0.0;
        /// <summary>三阶中心矩之和。</summary>
        double m3 = 0.0;
        /// <summary>四阶中心矩之和。</summary>
        double m4 = 0.0;
        /// <summary>总和。</summary>
        double total = 0.0;
        /// <summary>最小值。</summary>
        double minimum = 0.0;
        /// <summary>最大值。</summary>
        double maximum = 0.0;

    public:
        /// <summary>样本数。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return count; }

        /// <summary>是否为空。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return count == 0; }

        /// <summary>均值（空时返回 NaN）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Mean() const noexcept
        {
            return count == 0 ? std::numeric_limits<T>::quiet_NaN() : static_cast<T>(mean);
        }

        /// <summary>总和。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Sum() const noexcept { return static_cast<T>(total); }

        /// <summary>最小值（空时返回 NaN）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T MinValue() const noexcept
        {
            return count == 0 ? std::numeric_limits<T>::quiet_NaN() : static_cast<T>(minimum);
        }

        /// <summary>最大值（空时返回 NaN）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T MaxValue() const noexcept
        {
            return count == 0 ? std::numeric_limits<T>::quiet_NaN() : static_cast<T>(maximum);
        }

        /// <summary>方差（默认样本口径）。</summary>
        /// <param name="sample">true 为样本方差。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Variance(bool sample = true) const
        {
            const SizeType divisor = sample ? (count > 0 ? count - 1 : 0) : count;
            if (divisor == 0) { return std::numeric_limits<T>::quiet_NaN(); }
            return static_cast<T>(m2 / static_cast<double>(divisor));
        }

        /// <summary>标准差（默认样本口径）。</summary>
        /// <param name="sample">true 为样本标准差。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T StandardDeviation(bool sample = true) const
        {
            return static_cast<T>(std::sqrt(static_cast<double>(Variance(sample))));
        }

        /// <summary>偏度（调整口径）。</summary>
        /// <returns>样本不足 3 个时返回 NaN。</returns>
        [[nodiscard]] T Skewness() const
        {
            if (count < 3) { return std::numeric_limits<T>::quiet_NaN(); }
            const double n = static_cast<double>(count);
            const double m2Mean = m2 / n;
            const double m3Mean = m3 / n;
            const double g1 = m3Mean / std::pow(m2Mean, 1.5);
            return static_cast<T>(g1 * std::sqrt(n * (n - 1.0)) / (n - 2.0));
        }

        /// <summary>超额峰度（调整口径）。</summary>
        /// <returns>样本不足 4 个时返回 NaN。</returns>
        [[nodiscard]] T Kurtosis() const
        {
            if (count < 4) { return std::numeric_limits<T>::quiet_NaN(); }
            const double n = static_cast<double>(count);
            const double m2Mean = m2 / n;
            const double m4Mean = m4 / n;
            const double g2 = m4Mean / (m2Mean * m2Mean) - 3.0;
            return static_cast<T>(((n + 1.0) * g2 + 6.0) * (n - 1.0) / ((n - 2.0) * (n - 3.0)));
        }

        /// <summary>加入一个样本。</summary>
        /// <param name="value">样本值。</param>
        void Add(T value)
        {
            const double x = static_cast<double>(value);
            ++count;
            if (count == 1)
            {
                mean = x;
                total = x;
                minimum = x;
                maximum = x;
                return;
            }
            total += x;
            if (x < minimum) { minimum = x; }
            if (x > maximum) { maximum = x; }

            const double previous = static_cast<double>(count - 1);
            const double n = static_cast<double>(count);
            const double delta = x - mean;
            const double deltaN = delta / n;
            const double deltaN2 = deltaN * deltaN;
            const double term = delta * deltaN * previous;

            m4 += term * deltaN2 * (n * n - 3.0 * n + 3.0) + 6.0 * deltaN2 * m2 - 4.0 * deltaN * m3;
            m3 += term * deltaN * (n - 2.0) - 3.0 * deltaN * m2;
            m2 += term;
            mean += deltaN;
        }

        /// <summary>批量加入样本。</summary>
        /// <param name="values">输入序列。</param>
        void AddRange(Collections::Span<const T> values)
        {
            for (SizeType i = 0; i < values.Count(); ++i) { Add(values[i]); }
        }

        /// <summary>把另一个累加器合并进来（并行分块统计）。</summary>
        /// <param name="other">另一个累加器。</param>
        void Merge(const RunningStatistics& other)
        {
            if (other.count == 0) { return; }
            if (count == 0)
            {
                *this = other;
                return;
            }
            const double nA = static_cast<double>(count);
            const double nB = static_cast<double>(other.count);
            const double n = nA + nB;
            const double delta = other.mean - mean;
            const double delta2 = delta * delta;

            m4 = m4 + other.m4 +
                 delta2 * delta2 * nA * nB * (nA * nA - nA * nB + nB * nB) / (n * n * n) +
                 6.0 * delta2 * (nA * nA * other.m2 + nB * nB * m2) / (n * n) +
                 4.0 * delta * (nA * other.m3 - nB * m3) / n;
            m3 = m3 + other.m3 +
                 delta2 * delta * nA * nB * (nA - nB) / (n * n) +
                 3.0 * delta * (nA * other.m2 - nB * m2) / n;
            m2 = m2 + other.m2 + delta2 * nA * nB / n;

            total += other.total;
            if (other.minimum < minimum) { minimum = other.minimum; }
            if (other.maximum > maximum) { maximum = other.maximum; }
            mean += delta * nB / n;
            count += other.count;
        }

        /// <summary>清空。</summary>
        void Reset() noexcept
        {
            count = 0;
            mean = 0.0;
            m2 = 0.0;
            m3 = 0.0;
            m4 = 0.0;
            total = 0.0;
            minimum = 0.0;
            maximum = 0.0;
        }
    };

    // ------------------------------------------------------------------------
    //  List<T> 便捷重载（避免调用处写 Span）
    // ------------------------------------------------------------------------

    template <typename T>
    /// <summary>算术平均值（List 重载）。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <param name="values">输入序列。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] T Mean(const Collections::List<T>& values)
    {
        return Mean(Collections::Span<const T>(values.Data(), values.Count()));
    }

    template <typename T>
    /// <summary>方差（List 重载）。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <param name="values">输入序列。</param>
    /// <param name="sample">true 为样本方差。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] T Variance(const Collections::List<T>& values, bool sample = true)
    {
        return Variance(Collections::Span<const T>(values.Data(), values.Count()), sample);
    }

    template <typename T>
    /// <summary>标准差（List 重载）。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <param name="values">输入序列。</param>
    /// <param name="sample">true 为样本标准差。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] T StandardDeviation(const Collections::List<T>& values, bool sample = true)
    {
        return StandardDeviation(Collections::Span<const T>(values.Data(), values.Count()), sample);
    }

    template <typename T>
    /// <summary>中位数（List 重载）。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <param name="values">输入序列。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] T Median(const Collections::List<T>& values)
    {
        return Median(Collections::Span<const T>(values.Data(), values.Count()));
    }

    template <typename T>
    /// <summary>分位数（List 重载）。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <param name="values">输入序列。</param>
    /// <param name="quantile">分位点。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] T Quantile(const Collections::List<T>& values, double quantile)
    {
        return Quantile(Collections::Span<const T>(values.Data(), values.Count()), quantile);
    }
}  // namespace ASL::Mathematics::Statistics
