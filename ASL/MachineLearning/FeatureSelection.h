#pragma once

// ============================================================================
//  ASL/MachineLearning/FeatureSelection.h
//  监督/无监督特征选择（对应 ML.NET 的 FeatureSelectionCatalog）
//
//  内容
//  --------------------------------------------------------------------------
//    * VarianceThresholdSelector   —— 删除方差过低（含常量）的列
//    * AnovaFSelector              —— 分类任务的单因素方差分析 F 值
//    * CorrelationFeatureSelector —— 回归任务的 Pearson 相关系数
//
//  统一形态
//  --------------------------------------------------------------------------
//    Fit(...) → Scores() / SelectK(k) → Transform(row) / Transform(data)。
//    Transform(data) 会保留标签列，便于接回 LinearRegressionModel 等训练器。
//    并列分数按列下标升序取，结果确定可复现。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "MlDataView.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace ASL::MachineLearning
{
    namespace MlFeatureDetail
    {
        /// <summary>把一行按选中的列投影。</summary>
        /// <param name="row">原始行。</param>
        /// <param name="selected">列下标。</param>
        /// <returns>投影行。</returns>
        [[nodiscard]] inline MlDataView::Row Project(
            const MlDataView::Row& row, const Collections::List<SizeType>& selected)
        {
            MlDataView::Row result;
            for (SizeType i = 0; i < selected.Count(); ++i)
            {
                result.Add(row[selected[i]]);
            }
            return result;
        }

        /// <summary>把整表按选中的列投影（保留标签）。</summary>
        /// <param name="data">原始表。</param>
        /// <param name="selected">列下标。</param>
        /// <returns>投影表。</returns>
        [[nodiscard]] inline MlDataView ProjectData(
            const MlDataView& data, const Collections::List<SizeType>& selected)
        {
            MlDataView result;
            for (SizeType r = 0; r < data.Count(); ++r)
            {
                result.Add(Project(data.Features(r), selected), data.Label(r));
            }
            return result;
        }

        /// <summary>按 |score| 降序取前 k 个列下标，平票按列号升序。</summary>
        /// <param name="scores">每列分数。</param>
        /// <param name="k">选取数量。</param>
        /// <returns>列下标列表（按下标升序排列，便于顺序稳定）。</returns>
        [[nodiscard]] inline Collections::List<SizeType> TopK(
            const MlDataView::Row& scores, SizeType k)
        {
            const SizeType count = scores.Count();
            const SizeType take = std::min(k, count);
            std::vector<SizeType> order(count);
            for (SizeType i = 0; i < count; ++i) { order[i] = i; }
            std::stable_sort(order.begin(), order.end(),
                             [&scores](SizeType a, SizeType b)
                             {
                                 const Float64 left = std::fabs(scores[a]);
                                 const Float64 right = std::fabs(scores[b]);
                                 if (left > right) { return true; }
                                 if (left < right) { return false; }
                                 return a < b;
                             });
            std::vector<SizeType> picked(order.begin(),
                                         order.begin() + static_cast<std::ptrdiff_t>(take));
            std::sort(picked.begin(), picked.end());
            Collections::List<SizeType> result;
            for (SizeType index : picked) { result.Add(index); }
            return result;
        }

        /// <summary>检查 Transform 前是否已 Fit。</summary>
        /// <param name="fitted">是否已训练。</param>
        /// <param name="row">待投影行。</param>
        /// <param name="dimension">期望维度。</param>
        /// <param name="typeName">类型名。</param>
        inline void RequireRow(bool fitted, const MlDataView::Row& row, SizeType dimension,
                               const char* typeName)
        {
            if (!fitted || row.Count() != dimension)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(typeName);
            }
        }

        /// <summary>检查整表 Transform 前是否已 Fit（允许空表）。</summary>
        /// <param name="fitted">是否已训练。</param>
        /// <param name="data">待投影表。</param>
        /// <param name="dimension">期望维度。</param>
        /// <param name="typeName">类型名。</param>
        inline void RequireData(bool fitted, const MlDataView& data, SizeType dimension,
                                const char* typeName)
        {
            if (!fitted || (!data.IsEmpty() && data.FeatureCount() != dimension))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(typeName);
            }
        }
    }

    /// <summary>方差阈值特征选择器。</summary>
    class VarianceThresholdSelector final
    {
    private:
        /// <summary>每列的总体方差。</summary>
        MlDataView::Row variances_;
        /// <summary>被选中的列下标。</summary>
        Collections::List<SizeType> selected_;
        /// <summary>原始特征维度。</summary>
        SizeType dimension_ = 0;
        /// <summary>是否已完成 Fit。</summary>
        bool fitted_ = false;

    public:
        /// <summary>拟合各列方差并筛掉不高于阈值的列。</summary>
        /// <param name="data">训练数据（标签被忽略）。</param>
        /// <param name="threshold">方差阈值，严格大于该值才保留。</param>
        void Fit(const MlDataView& data, Float64 threshold = 0.0)
        {
            const SizeType n = data.Count();
            const SizeType d = data.FeatureCount();
            if (n == 0 || d == 0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("VarianceThresholdSelector needs training rows");
            }
            std::vector<Float64> means(d, 0.0);
            for (SizeType r = 0; r < n; ++r)
            {
                for (SizeType c = 0; c < d; ++c) { means[c] += data.At(r, c); }
            }
            for (SizeType c = 0; c < d; ++c) { means[c] /= static_cast<Float64>(n); }
            variances_ = MlDataView::Row();
            for (SizeType c = 0; c < d; ++c)
            {
                // 两遍法：E[x²]-E[x]² 在均值很大而方差很小时会灾难性抵消
                Float64 squareSum = 0.0;
                for (SizeType r = 0; r < n; ++r)
                {
                    const Float64 delta = data.At(r, c) - means[c];
                    squareSum += delta * delta;
                }
                variances_.Add(squareSum / static_cast<Float64>(n));
            }
            selected_ = Collections::List<SizeType>();
            for (SizeType c = 0; c < d; ++c)
            {
                if (variances_[c] > threshold) { selected_.Add(c); }
            }
            dimension_ = d;
            fitted_ = true;
        }

        /// <summary>是否已完成 Fit。</summary>
        /// <returns>已训练时 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept { return fitted_; }

        /// <summary>每列的总体方差。</summary>
        /// <returns>方差向量。</returns>
        [[nodiscard]] const MlDataView::Row& Variances() const noexcept { return variances_; }

        /// <summary>被保留的列下标。</summary>
        /// <returns>列下标列表。</returns>
        [[nodiscard]] const Collections::List<SizeType>& SelectedFeatures() const noexcept
        {
            return selected_;
        }

        /// <summary>被保留的列数。</summary>
        /// <returns>列数。</returns>
        [[nodiscard]] SizeType SelectedCount() const noexcept { return selected_.Count(); }

        /// <summary>投影单行。</summary>
        /// <param name="row">原始行。</param>
        /// <returns>投影行。</returns>
        [[nodiscard]] MlDataView::Row Transform(const MlDataView::Row& row) const
        {
            MlFeatureDetail::RequireRow(fitted_, row, dimension_,
                                        "VarianceThresholdSelector is not fitted");
            return MlFeatureDetail::Project(row, selected_);
        }

        /// <summary>投影整表（保留标签）。</summary>
        /// <param name="data">原始表。</param>
        /// <returns>投影表。</returns>
        [[nodiscard]] MlDataView Transform(const MlDataView& data) const
        {
            MlFeatureDetail::RequireData(fitted_, data, dimension_,
                                         "VarianceThresholdSelector is not fitted");
            return MlFeatureDetail::ProjectData(data, selected_);
        }
    };

    /// <summary>ANOVA F 值特征选择器（分类任务）。</summary>
    class AnovaFSelector final
    {
    private:
        /// <summary>每列的 F 统计量。</summary>
        MlDataView::Row scores_;
        /// <summary>当前选中的列下标。</summary>
        Collections::List<SizeType> selected_;
        /// <summary>原始特征维度。</summary>
        SizeType dimension_ = 0;
        /// <summary>是否已完成 Fit。</summary>
        bool fitted_ = false;

    public:
        /// <summary>按标签分组，计算每列的单因素方差分析 F 值。</summary>
        /// <param name="data">训练数据，标签为类别编号。</param>
        void Fit(const MlDataView& data)
        {
            const SizeType n = data.Count();
            const SizeType d = data.FeatureCount();
            if (n < 2 || d == 0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("AnovaFSelector needs training rows");
            }
            Collections::List<Float64> classes;
            std::vector<SizeType> groupOf(n, 0);
            for (SizeType r = 0; r < n; ++r)
            {
                SizeType group = classes.Count();
                for (SizeType c = 0; c < classes.Count(); ++c)
                {
                    if (classes[c] == data.Label(r)) { group = c; break; }
                }
                if (group == classes.Count()) { classes.Add(data.Label(r)); }
                groupOf[r] = group;
            }
            const SizeType groupCount = classes.Count();
            scores_ = MlDataView::Row();
            if (groupCount < 2 || n <= groupCount)
            {
                for (SizeType c = 0; c < d; ++c) { scores_.Add(0.0); }
            }
            else
            {
                for (SizeType c = 0; c < d; ++c)
                {
                    std::vector<Float64> sums(groupCount, 0.0);
                    std::vector<SizeType> counts(groupCount, 0);
                    Float64 total = 0.0;
                    for (SizeType r = 0; r < n; ++r)
                    {
                        const Float64 value = data.At(r, c);
                        sums[groupOf[r]] += value;
                        counts[groupOf[r]] += 1;
                        total += value;
                    }
                    const Float64 overall = total / static_cast<Float64>(n);
                    Float64 between = 0.0;
                    for (SizeType g = 0; g < groupCount; ++g)
                    {
                        const Float64 mean = sums[g] / static_cast<Float64>(counts[g]);
                        const Float64 delta = mean - overall;
                        between += static_cast<Float64>(counts[g]) * delta * delta;
                    }
                    Float64 within = 0.0;
                    for (SizeType r = 0; r < n; ++r)
                    {
                        const Float64 mean = sums[groupOf[r]] /
                                            static_cast<Float64>(counts[groupOf[r]]);
                        const Float64 delta = data.At(r, c) - mean;
                        within += delta * delta;
                    }
                    Float64 f = 0.0;
                    if (within <= 1e-12)
                    {
                        f = between > 1e-12 ? 1e12 : 0.0;
                    }
                    else
                    {
                        f = (between / static_cast<Float64>(groupCount - 1)) /
                            (within / static_cast<Float64>(n - groupCount));
                    }
                    scores_.Add(f);
                }
            }
            dimension_ = d;
            selected_ = MlFeatureDetail::TopK(scores_, d);
            fitted_ = true;
        }

        /// <summary>是否已完成 Fit。</summary>
        /// <returns>已训练时 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept { return fitted_; }

        /// <summary>每列的 F 统计量。</summary>
        /// <returns>分数向量。</returns>
        [[nodiscard]] const MlDataView::Row& Scores() const noexcept { return scores_; }

        /// <summary>当前选中的列下标。</summary>
        /// <returns>列下标列表。</returns>
        [[nodiscard]] const Collections::List<SizeType>& SelectedFeatures() const noexcept
        {
            return selected_;
        }

        /// <summary>按 F 值选取前 k 列。</summary>
        /// <param name="k">列数，自动夹到 [0, 原始维度]。</param>
        /// <returns>选中的列下标。</returns>
        const Collections::List<SizeType>& SelectK(SizeType k)
        {
            if (!fitted_)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("AnovaFSelector is not fitted");
            }
            selected_ = MlFeatureDetail::TopK(scores_, k);
            return selected_;
        }

        /// <summary>按当前选择投影单行。</summary>
        /// <param name="row">原始行。</param>
        /// <returns>投影行。</returns>
        [[nodiscard]] MlDataView::Row Transform(const MlDataView::Row& row) const
        {
            MlFeatureDetail::RequireRow(fitted_, row, dimension_,
                                        "AnovaFSelector is not fitted");
            return MlFeatureDetail::Project(row, selected_);
        }

        /// <summary>按当前选择投影整表（保留标签）。</summary>
        /// <param name="data">原始表。</param>
        /// <returns>投影表。</returns>
        [[nodiscard]] MlDataView Transform(const MlDataView& data) const
        {
            MlFeatureDetail::RequireData(fitted_, data, dimension_,
                                         "AnovaFSelector is not fitted");
            return MlFeatureDetail::ProjectData(data, selected_);
        }
    };

    /// <summary>Pearson 相关系数特征选择器（回归任务）。</summary>
    class CorrelationFeatureSelector final
    {
    private:
        /// <summary>每列与标签的相关系数。</summary>
        MlDataView::Row scores_;
        /// <summary>当前选中的列下标。</summary>
        Collections::List<SizeType> selected_;
        /// <summary>原始特征维度。</summary>
        SizeType dimension_ = 0;
        /// <summary>是否已完成 Fit。</summary>
        bool fitted_ = false;

    public:
        /// <summary>计算每列与标签的 Pearson 相关系数。</summary>
        /// <param name="data">训练数据，标签为实数。</param>
        void Fit(const MlDataView& data)
        {
            const SizeType n = data.Count();
            const SizeType d = data.FeatureCount();
            if (n < 2 || d == 0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("CorrelationFeatureSelector needs training rows");
            }
            Float64 labelSum = 0.0;
            for (SizeType r = 0; r < n; ++r) { labelSum += data.Label(r); }
            const Float64 labelMean = labelSum / static_cast<Float64>(n);
            Float64 labelVariance = 0.0;
            for (SizeType r = 0; r < n; ++r)
            {
                const Float64 delta = data.Label(r) - labelMean;
                labelVariance += delta * delta;
            }
            scores_ = MlDataView::Row();
            for (SizeType c = 0; c < d; ++c)
            {
                Float64 featureMean = 0.0;
                for (SizeType r = 0; r < n; ++r) { featureMean += data.At(r, c); }
                featureMean /= static_cast<Float64>(n);
                Float64 covariance = 0.0;
                Float64 featureVariance = 0.0;
                for (SizeType r = 0; r < n; ++r)
                {
                    const Float64 featureDelta = data.At(r, c) - featureMean;
                    covariance += featureDelta * (data.Label(r) - labelMean);
                    featureVariance += featureDelta * featureDelta;
                }
                const Float64 denominator = std::sqrt(featureVariance * labelVariance);
                scores_.Add(denominator > 1e-12 ? covariance / denominator : 0.0);
            }
            dimension_ = d;
            selected_ = MlFeatureDetail::TopK(scores_, d);
            fitted_ = true;
        }

        /// <summary>是否已完成 Fit。</summary>
        /// <returns>已训练时 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept { return fitted_; }

        /// <summary>每列与标签的相关系数。</summary>
        /// <returns>相关系数向量。</returns>
        [[nodiscard]] const MlDataView::Row& Scores() const noexcept { return scores_; }

        /// <summary>当前选中的列下标。</summary>
        /// <returns>列下标列表。</returns>
        [[nodiscard]] const Collections::List<SizeType>& SelectedFeatures() const noexcept
        {
            return selected_;
        }

        /// <summary>按 |相关系数| 选取前 k 列。</summary>
        /// <param name="k">列数，自动夹到 [0, 原始维度]。</param>
        /// <returns>选中的列下标。</returns>
        const Collections::List<SizeType>& SelectK(SizeType k)
        {
            if (!fitted_)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("CorrelationFeatureSelector is not fitted");
            }
            selected_ = MlFeatureDetail::TopK(scores_, k);
            return selected_;
        }

        /// <summary>按当前选择投影单行。</summary>
        /// <param name="row">原始行。</param>
        /// <returns>投影行。</returns>
        [[nodiscard]] MlDataView::Row Transform(const MlDataView::Row& row) const
        {
            MlFeatureDetail::RequireRow(fitted_, row, dimension_,
                                        "CorrelationFeatureSelector is not fitted");
            return MlFeatureDetail::Project(row, selected_);
        }

        /// <summary>按当前选择投影整表（保留标签）。</summary>
        /// <param name="data">原始表。</param>
        /// <returns>投影表。</returns>
        [[nodiscard]] MlDataView Transform(const MlDataView& data) const
        {
            MlFeatureDetail::RequireData(fitted_, data, dimension_,
                                         "CorrelationFeatureSelector is not fitted");
            return MlFeatureDetail::ProjectData(data, selected_);
        }
    };
}
