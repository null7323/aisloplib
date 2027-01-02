#pragma once

// ============================================================================
//  ASL/Mathematics/StatisticalInference.h
//  统计推断（相关性 / 假设检验 / 重采样 / 密度估计）
//
//  与 Statistics.h 的分工
//  --------------------------------------------------------------------------
//    Statistics.h 管「描述统计」（均值/方差/分位数/矩），本文件管「推断」：
//    协方差与相关矩阵、t 检验、卡方检验、两样本 KS、Bootstrap 区间、
//    核密度估计。p 值依赖 SpecialFunctions 的不完全 gamma / beta 函数。
//
//  约定
//  --------------------------------------------------------------------------
//    * 方差/协方差默认样本口径（n−1），与 Statistics.h 一致；
//    * 分位数用 R type 7 线性插值；并列名次取平均秩；
//    * Bootstrap 接受 seed，同 seed 结果完全可复现；
//    * 不修改入参，空样本 / 维度不一致直接抛异常。
//    * 类型约定：样本与结果都是 Float64。p 值经 SpecialFunctions 的不完全
//      gamma / beta 计算，本质上需要 double 精度；需要高精度累加时请先用
//      StreamingMoments<BigFloat> 汇总，再把结果转 double 传入本模块。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "SpecialFunctions.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>t 检验结果。</summary>
    struct TTestResult
    {
        /// <summary>t 统计量。</summary>
        Float64 Statistic = 0.0;
        /// <summary>自由度。</summary>
        Float64 DegreesOfFreedom = 0.0;
        /// <summary>双尾 p 值。</summary>
        Float64 TwoTailedPValue = 1.0;
    };

    /// <summary>置信区间。</summary>
    struct ConfidenceInterval
    {
        /// <summary>下界。</summary>
        Float64 Lower = 0.0;
        /// <summary>上界。</summary>
        Float64 Upper = 0.0;
        /// <summary>点估计（样本均值）。</summary>
        Float64 Center = 0.0;
    };

    namespace InferenceDetail
    {
        /// <summary>校验两个样本非空且等长。</summary>
        /// <param name="first">样本 A。</param>
        /// <param name="second">样本 B。</param>
        /// <param name="minimum">最少样本数。</param>
        inline void RequirePair(const Collections::List<Float64>& first,
                                const Collections::List<Float64>& second,
                                SizeType minimum)
        {
            if (first.Count() < minimum || first.Count() != second.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("samples");
            }
        }

        /// <summary>样本均值。</summary>
        /// <param name="values">样本。</param>
        /// <returns>均值。</returns>
        [[nodiscard]] inline Float64 Mean(const Collections::List<Float64>& values) noexcept
        {
            Float64 sum = 0.0;
            for (SizeType i = 0; i < values.Count(); ++i) { sum += values[i]; }
            return sum / static_cast<Float64>(values.Count());
        }

        /// <summary>样本方差（n−1 分母）。</summary>
        /// <param name="values">样本。</param>
        /// <returns>方差。</returns>
        [[nodiscard]] inline Float64 SampleVariance(
            const Collections::List<Float64>& values) noexcept
        {
            if (values.Count() < 2) { return 0.0; }
            const Float64 mean = Mean(values);
            Float64 sum = 0.0;
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                const Float64 delta = values[i] - mean;
                sum += delta * delta;
            }
            return sum / static_cast<Float64>(values.Count() - 1);
        }

        /// <summary>由 t 统计量与自由度算双尾 p 值。</summary>
        /// <param name="statistic">t 值。</param>
        /// <param name="degreesOfFreedom">自由度。</param>
        /// <returns>双尾 p 值。</returns>
        [[nodiscard]] inline Float64 TwoTailedPValue(Float64 statistic,
                                                     Float64 degreesOfFreedom) noexcept
        {
            if (!(degreesOfFreedom > 0.0)) { return 1.0; }
            const Float64 square = statistic * statistic;
            const Float64 argument = degreesOfFreedom / (degreesOfFreedom + square);
            return SpecialFunctions::RegularizedBetaI(
                degreesOfFreedom * 0.5, 0.5, argument);
        }
    }

    /// <summary>统计推断静态门面。</summary>
    class StatisticalInference final
    {
    public:
        /// <summary>协方差（默认样本口径）。</summary>
        /// <param name="first">变量 A。</param>
        /// <param name="second">变量 B。</param>
        /// <param name="sample">true 用 n−1，false 用 n。</param>
        /// <returns>协方差。</returns>
        [[nodiscard]] static Float64 Covariance(const Collections::List<Float64>& first,
                                                const Collections::List<Float64>& second,
                                                bool sample = true)
        {
            InferenceDetail::RequirePair(first, second, 2);
            const Float64 meanFirst = InferenceDetail::Mean(first);
            const Float64 meanSecond = InferenceDetail::Mean(second);
            Float64 sum = 0.0;
            for (SizeType i = 0; i < first.Count(); ++i)
            {
                sum += (first[i] - meanFirst) * (second[i] - meanSecond);
            }
            const Float64 divisor = static_cast<Float64>(
                sample ? first.Count() - 1 : first.Count());
            return sum / divisor;
        }

        /// <summary>Pearson 积差相关系数。</summary>
        /// <param name="first">变量 A。</param>
        /// <param name="second">变量 B。</param>
        /// <returns>[-1,1] 相关系数；常量列为 0。</returns>
        [[nodiscard]] static Float64 PearsonCorrelation(
            const Collections::List<Float64>& first,
            const Collections::List<Float64>& second)
        {
            InferenceDetail::RequirePair(first, second, 2);
            const Float64 varianceFirst = InferenceDetail::SampleVariance(first);
            const Float64 varianceSecond = InferenceDetail::SampleVariance(second);
            if (varianceFirst <= 0.0 || varianceSecond <= 0.0) { return 0.0; }
            const Float64 denominator = std::sqrt(varianceFirst * varianceSecond) *
                                        static_cast<Float64>(first.Count() - 1);
            return Covariance(first, second) *
                   static_cast<Float64>(first.Count() - 1) / denominator;
        }

        /// <summary>带并列修正的平均秩（1-based）。</summary>
        /// <param name="values">样本。</param>
        /// <returns>秩列表。</returns>
        [[nodiscard]] static Collections::List<Float64> Ranks(
            const Collections::List<Float64>& values)
        {
            const SizeType n = values.Count();
            std::vector<SizeType> order(n);
            for (SizeType i = 0; i < n; ++i) { order[i] = i; }
            std::sort(order.begin(), order.end(),
                      [&values](SizeType a, SizeType b) { return values[a] < values[b]; });
            std::vector<Float64> ranks(n, 0.0);
            SizeType start = 0;
            while (start < n)
            {
                SizeType end = start + 1;
                while (end < n && values[order[end]] == values[order[start]]) { ++end; }
                const Float64 average = (static_cast<Float64>(start + 1) +
                                         static_cast<Float64>(end)) * 0.5;
                for (SizeType i = start; i < end; ++i) { ranks[order[i]] = average; }
                start = end;
            }
            Collections::List<Float64> result;
            for (SizeType i = 0; i < n; ++i) { result.Add(ranks[i]); }
            return result;
        }

        /// <summary>Spearman 秩相关系数（含并列平均秩）。</summary>
        /// <param name="first">变量 A。</param>
        /// <param name="second">变量 B。</param>
        /// <returns>[-1,1] 秩相关。</returns>
        [[nodiscard]] static Float64 SpearmanRankCorrelation(
            const Collections::List<Float64>& first,
            const Collections::List<Float64>& second)
        {
            return PearsonCorrelation(Ranks(first), Ranks(second));
        }

        /// <summary>R type 7 分位数（会复制并排序，不修改入参）。</summary>
        /// <param name="values">样本。</param>
        /// <param name="probability">概率 p，自动夹到 [0,1]。</param>
        /// <returns>分位数。</returns>
        [[nodiscard]] static Float64 Quantile(const Collections::List<Float64>& values,
                                              Float64 probability)
        {
            if (values.IsEmpty())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("values");
            }
            std::vector<Float64> sorted;
            sorted.reserve(values.Count());
            for (SizeType i = 0; i < values.Count(); ++i) { sorted.push_back(values[i]); }
            std::sort(sorted.begin(), sorted.end());
            if (probability < 0.0) { probability = 0.0; }
            if (probability > 1.0) { probability = 1.0; }
            if (sorted.size() == 1) { return sorted[0]; }
            const Float64 position = probability * static_cast<Float64>(sorted.size() - 1);
            const SizeType lower = static_cast<SizeType>(position);
            const SizeType upper = std::min(lower + 1, sorted.size() - 1);
            const Float64 fraction = position - static_cast<Float64>(lower);
            return sorted[lower] + fraction * (sorted[upper] - sorted[lower]);
        }

        /// <summary>中位数。</summary>
        /// <param name="values">样本。</param>
        /// <returns>中位数。</returns>
        [[nodiscard]] static Float64 Median(const Collections::List<Float64>& values)
        {
            return Quantile(values, 0.5);
        }

        /// <summary>四分位距 IQR = Q3 − Q1。</summary>
        /// <param name="values">样本。</param>
        /// <returns>四分位距。</returns>
        [[nodiscard]] static Float64 InterquartileRange(
            const Collections::List<Float64>& values)
        {
            return Quantile(values, 0.75) - Quantile(values, 0.25);
        }

        /// <summary>协方差矩阵（外层为变量，内层为观测）。</summary>
        /// <param name="columns">列式数据，每列观测数必须一致。</param>
        /// <returns>方阵，[i][j] 为第 i、j 列的样本协方差。</returns>
        [[nodiscard]] static Collections::List<Collections::List<Float64>> CovarianceMatrix(
            const Collections::List<Collections::List<Float64>>& columns)
        {
            const SizeType count = columns.Count();
            if (count == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("columns");
            }
            for (SizeType i = 1; i < count; ++i)
            {
                if (columns[i].Count() != columns[0].Count())
                {
                    Runtime::ThrowHelpers::ThrowArgumentOutOfRange("column lengths differ");
                }
            }
            Collections::List<Collections::List<Float64>> matrix;
            for (SizeType i = 0; i < count; ++i)
            {
                Collections::List<Float64> row;
                for (SizeType j = 0; j < count; ++j)
                {
                    row.Add(Covariance(columns[i], columns[j]));
                }
                matrix.Add(row);
            }
            return matrix;
        }

        /// <summary>相关矩阵（对角线为 1，常量列为 0）。</summary>
        /// <param name="columns">列式数据。</param>
        /// <returns>相关矩阵。</returns>
        [[nodiscard]] static Collections::List<Collections::List<Float64>> CorrelationMatrix(
            const Collections::List<Collections::List<Float64>>& columns)
        {
            const SizeType count = columns.Count();
            if (count == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("columns");
            }
            Collections::List<Collections::List<Float64>> matrix;
            for (SizeType i = 0; i < count; ++i)
            {
                Collections::List<Float64> row;
                for (SizeType j = 0; j < count; ++j)
                {
                    row.Add(i == j ? 1.0 : PearsonCorrelation(columns[i], columns[j]));
                }
                matrix.Add(row);
            }
            return matrix;
        }

        /// <summary>单样本 t 检验（双侧）。</summary>
        /// <param name="sample">样本。</param>
        /// <param name="hypothesizedMean">假设的总体均值。</param>
        /// <returns>t 统计量、自由度、双尾 p 值。</returns>
        [[nodiscard]] static TTestResult OneSampleTTest(
            const Collections::List<Float64>& sample, Float64 hypothesizedMean)
        {
            const SizeType n = sample.Count();
            if (n < 2)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("sample");
            }
            const Float64 variance = InferenceDetail::SampleVariance(sample);
            TTestResult result;
            result.DegreesOfFreedom = static_cast<Float64>(n - 1);
            if (variance <= 0.0)
            {
                result.Statistic = 0.0;
                result.TwoTailedPValue =
                    InferenceDetail::Mean(sample) == hypothesizedMean ? 1.0 : 0.0;
                return result;
            }
            const Float64 standardError = std::sqrt(variance / static_cast<Float64>(n));
            result.Statistic = (InferenceDetail::Mean(sample) - hypothesizedMean) /
                               standardError;
            result.TwoTailedPValue = InferenceDetail::TwoTailedPValue(
                result.Statistic, result.DegreesOfFreedom);
            return result;
        }

        /// <summary>Welch 两样本 t 检验（不假设方差齐性）。</summary>
        /// <param name="first">样本 A。</param>
        /// <param name="second">样本 B。</param>
        /// <returns>t 统计量、Welch 自由度、双尾 p 值。</returns>
        [[nodiscard]] static TTestResult WelchTTest(
            const Collections::List<Float64>& first,
            const Collections::List<Float64>& second)
        {
            if (first.Count() < 2 || second.Count() < 2)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("samples");
            }
            const Float64 n1 = static_cast<Float64>(first.Count());
            const Float64 n2 = static_cast<Float64>(second.Count());
            const Float64 v1 = InferenceDetail::SampleVariance(first) / n1;
            const Float64 v2 = InferenceDetail::SampleVariance(second) / n2;
            TTestResult result;
            const Float64 total = v1 + v2;
            if (total <= 0.0)
            {
                result.Statistic = 0.0;
                result.DegreesOfFreedom = n1 + n2 - 2.0;
                result.TwoTailedPValue = 1.0;
                return result;
            }
            result.Statistic = (InferenceDetail::Mean(first) -
                                InferenceDetail::Mean(second)) / std::sqrt(total);
            result.DegreesOfFreedom = total * total /
                (v1 * v1 / (n1 - 1.0) + v2 * v2 / (n2 - 1.0));
            result.TwoTailedPValue = InferenceDetail::TwoTailedPValue(
                result.Statistic, result.DegreesOfFreedom);
            return result;
        }

        /// <summary>卡方分布上尾概率 P(χ²_df &gt; statistic)。</summary>
        /// <param name="statistic">卡方统计量，非负。</param>
        /// <param name="degreesOfFreedom">自由度，正数。</param>
        /// <returns>上尾 p 值。</returns>
        [[nodiscard]] static Float64 ChiSquarePValue(Float64 statistic,
                                                     Float64 degreesOfFreedom) noexcept
        {
            if (statistic < 0.0 || !(degreesOfFreedom > 0.0)) { return 1.0; }
            const Float64 lower = SpecialFunctions::RegularizedLowerGammaP(
                degreesOfFreedom * 0.5, statistic * 0.5);
            const Float64 value = 1.0 - lower;
            return value < 0.0 ? 0.0 : (value > 1.0 ? 1.0 : value);
        }

        /// <summary>两样本 Kolmogorov–Smirnov 统计量（经验分布最大差）。</summary>
        /// <param name="first">样本 A。</param>
        /// <param name="second">样本 B。</param>
        /// <returns>[0,1] 的 D 统计量。</returns>
        [[nodiscard]] static Float64 KolmogorovSmirnovStatistic(
            const Collections::List<Float64>& first,
            const Collections::List<Float64>& second)
        {
            if (first.IsEmpty() || second.IsEmpty())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("samples");
            }
            std::vector<Float64> a;
            std::vector<Float64> b;
            for (SizeType i = 0; i < first.Count(); ++i) { a.push_back(first[i]); }
            for (SizeType i = 0; i < second.Count(); ++i) { b.push_back(second[i]); }
            std::sort(a.begin(), a.end());
            std::sort(b.begin(), b.end());
            const Float64 sizeA = static_cast<Float64>(a.size());
            const Float64 sizeB = static_cast<Float64>(b.size());
            SizeType i = 0;
            SizeType j = 0;
            Float64 maximum = 0.0;
            while (i < a.size() || j < b.size())
            {
                const Float64 value = j == b.size() ? a[i] :
                                      (i == a.size() ? b[j] : (a[i] < b[j] ? a[i] : b[j]));
                while (i < a.size() && a[i] == value) { ++i; }
                while (j < b.size() && b[j] == value) { ++j; }
                const Float64 difference = std::fabs(
                    static_cast<Float64>(i) / sizeA - static_cast<Float64>(j) / sizeB);
                if (difference > maximum) { maximum = difference; }
            }
            return maximum;
        }

        /// <summary>百分位 Bootstrap 均值置信区间（有放回重采样）。</summary>
        /// <param name="sample">原始样本。</param>
        /// <param name="iterations">重采样次数。</param>
        /// <param name="confidence">置信水平，如 0.95。</param>
        /// <param name="seed">随机种子。</param>
        /// <returns>置信区间与样本均值。</returns>
        [[nodiscard]] static ConfidenceInterval BootstrapMeanInterval(
            const Collections::List<Float64>& sample, SizeType iterations = 2000,
            Float64 confidence = 0.95, UInt32 seed = 42)
        {
            if (sample.IsEmpty() || iterations == 0 ||
                !(confidence > 0.0 && confidence < 1.0))
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("sample/iterations/confidence");
            }
            std::mt19937 generator(seed);
            std::uniform_int_distribution<SizeType> pick(0, sample.Count() - 1);
            std::vector<Float64> means;
            means.reserve(iterations);
            for (SizeType iteration = 0; iteration < iterations; ++iteration)
            {
                Float64 sum = 0.0;
                for (SizeType i = 0; i < sample.Count(); ++i)
                {
                    sum += sample[pick(generator)];
                }
                means.push_back(sum / static_cast<Float64>(sample.Count()));
            }
            std::sort(means.begin(), means.end());
            const Collections::List<Float64> sortedRow = ToRow(means);
            ConfidenceInterval result;
            result.Center = InferenceDetail::Mean(sample);
            const Float64 tail = (1.0 - confidence) * 0.5;
            result.Lower = Quantile(sortedRow, tail);
            result.Upper = Quantile(sortedRow, 1.0 - tail);
            return result;
        }

        /// <summary>高斯核密度估计。</summary>
        /// <param name="sample">样本。</param>
        /// <param name="x">求值点。</param>
        /// <param name="bandwidth">带宽，必须为正。</param>
        /// <returns>密度估计。</returns>
        [[nodiscard]] static Float64 KernelDensityEstimate(
            const Collections::List<Float64>& sample, Float64 x,
            Float64 bandwidth = 1.0) noexcept
        {
            if (sample.IsEmpty() || !(bandwidth > 0.0)) { return 0.0; }
            Float64 sum = 0.0;
            for (SizeType i = 0; i < sample.Count(); ++i)
            {
                const Float64 z = (x - sample[i]) / bandwidth;
                sum += std::exp(-0.5 * z * z);
            }
            constexpr Float64 normalization = 0.3989422804014327;   // 1 / √(2π)
            return sum * normalization /
                   (static_cast<Float64>(sample.Count()) * bandwidth);
        }

        /// <summary>香农熵（自然对数，忽略非正概率）。</summary>
        /// <param name="probabilities">概率列表。</param>
        /// <returns>熵（nat）。</returns>
        [[nodiscard]] static Float64 ShannonEntropy(
            const Collections::List<Float64>& probabilities) noexcept
        {
            Float64 result = 0.0;
            for (SizeType i = 0; i < probabilities.Count(); ++i)
            {
                if (probabilities[i] > 0.0)
                {
                    result -= probabilities[i] * std::log(probabilities[i]);
                }
            }
            return result;
        }

    private:
        /// <summary>把 std::vector 转成 List。</summary>
        /// <param name="values">输入向量。</param>
        /// <returns>List 副本。</returns>
        [[nodiscard]] static Collections::List<Float64> ToRow(
            const std::vector<Float64>& values)
        {
            Collections::List<Float64> result;
            for (Float64 value : values) { result.Add(value); }
            return result;
        }
    };
}
