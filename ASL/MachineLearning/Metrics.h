#pragma once

// ============================================================================
//  ASL/MachineLearning/Metrics.h
//  评估指标与交叉验证（对应 ML.NET 的 Evaluate / CrossValidate 结果对象）
//
//    RegressionMetrics            MSE / RMSE / MAE / R²
//    BinaryClassificationMetrics  Accuracy / Precision / Recall / F1 / AUC + 混淆矩阵
//    ClusteringMetrics            Inertia / Silhouette（轮廓系数，O(n²)）
//
//  AUC 用 Mann-Whitney U 统计量，分数相同时按平均秩处理，因此在有并列分数时
//  也给出正确值。CrossValidation::MeanScore 是模板：训练器接收训练表返回模型，
//  评分器接收模型与验证表返回分数，返回 k 折平均分。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "MlDataView.h"

#include <cmath>
#include <vector>

namespace ASL::MachineLearning
{
    /// <summary>二分类混淆矩阵。</summary>
    struct ConfusionMatrix
    {
        /// <summary>真正例。</summary>
        UInt64 TruePositive = 0;
        /// <summary>假正例。</summary>
        UInt64 FalsePositive = 0;
        /// <summary>真负例。</summary>
        UInt64 TrueNegative = 0;
        /// <summary>假负例。</summary>
        UInt64 FalseNegative = 0;
    };

    /// <summary>回归评估指标。</summary>
    struct RegressionMetrics
    {
        /// <summary>均方误差。</summary>
        Float64 MeanSquaredError = 0.0;
        /// <summary>均方根误差。</summary>
        Float64 RootMeanSquaredError = 0.0;
        /// <summary>平均绝对误差。</summary>
        Float64 MeanAbsoluteError = 0.0;
        /// <summary>决定系数 R²。</summary>
        Float64 RSquared = 0.0;
    };

    /// <summary>二分类评估指标。</summary>
    struct BinaryClassificationMetrics
    {
        /// <summary>准确率。</summary>
        Float64 Accuracy = 0.0;
        /// <summary>精确率。</summary>
        Float64 Precision = 0.0;
        /// <summary>召回率。</summary>
        Float64 Recall = 0.0;
        /// <summary>F1 分数。</summary>
        Float64 F1Score = 0.0;
        /// <summary>ROC 曲线下面积。</summary>
        Float64 AreaUnderRocCurve = 0.0;
        /// <summary>阈值下的混淆矩阵。</summary>
        ConfusionMatrix Confusion;
    };

    /// <summary>聚类评估指标。</summary>
    struct ClusteringMetrics
    {
        /// <summary>簇内平方和。</summary>
        Float64 Inertia = 0.0;
        /// <summary>平均轮廓系数，范围约 [-1,1]。</summary>
        Float64 Silhouette = 0.0;
    };

    /// <summary>评估指标门面。</summary>
    class ModelMetrics final
    {
    public:
        /// <summary>计算回归指标。</summary>
        /// <param name="actual">真实值。</param>
        /// <param name="predicted">预测值。</param>
        /// <returns>指标。</returns>
        [[nodiscard]] static RegressionMetrics Regression(const MlDataView::Row& actual,
                                                          const MlDataView::Row& predicted)
        {
            if (actual.Count() != predicted.Count() || actual.IsEmpty())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("regression inputs must be non-empty and equal length");
            }
            const SizeType count = actual.Count();
            Float64 squareSum = 0.0;
            Float64 absoluteSum = 0.0;
            Float64 actualMean = 0.0;
            for (SizeType i = 0; i < count; ++i) { actualMean += actual[i]; }
            actualMean /= static_cast<Float64>(count);
            Float64 totalSum = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Float64 error = actual[i] - predicted[i];
                squareSum += error * error;
                absoluteSum += std::fabs(error);
                const Float64 deviation = actual[i] - actualMean;
                totalSum += deviation * deviation;
            }
            RegressionMetrics result;
            result.MeanSquaredError = squareSum / static_cast<Float64>(count);
            result.RootMeanSquaredError = std::sqrt(result.MeanSquaredError);
            result.MeanAbsoluteError = absoluteSum / static_cast<Float64>(count);
            result.RSquared = totalSum == 0.0
                ? (squareSum == 0.0 ? 1.0 : 0.0)
                : 1.0 - squareSum / totalSum;
            return result;
        }

        /// <summary>计算二分类指标（score 为正类概率 / 决策分数）。</summary>
        /// <param name="actualLabels">真实标签（正数视为正类）。</param>
        /// <param name="scores">模型分数。</param>
        /// <param name="threshold">判定阈值。</param>
        /// <returns>指标。</returns>
        [[nodiscard]] static BinaryClassificationMetrics BinaryClassification(
            const MlDataView::Row& actualLabels, const MlDataView::Row& scores,
            Float64 threshold = 0.5)
        {
            if (actualLabels.Count() != scores.Count() || actualLabels.IsEmpty())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("classification inputs must be non-empty and equal length");
            }
            const SizeType count = actualLabels.Count();
            BinaryClassificationMetrics result;
            UInt64 positives = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const bool actual = actualLabels[i] > 0.0;
                const bool predicted = scores[i] >= threshold;
                if (actual) { ++positives; }
                if (actual && predicted) { ++result.Confusion.TruePositive; }
                else if (actual) { ++result.Confusion.FalseNegative; }
                else if (predicted) { ++result.Confusion.FalsePositive; }
                else { ++result.Confusion.TrueNegative; }
            }
            const Float64 total = static_cast<Float64>(count);
            result.Accuracy = static_cast<Float64>(result.Confusion.TruePositive +
                                                  result.Confusion.TrueNegative) / total;
            const UInt64 predictedPositive = result.Confusion.TruePositive + result.Confusion.FalsePositive;
            result.Precision = predictedPositive == 0 ? 0.0 :
                static_cast<Float64>(result.Confusion.TruePositive) / static_cast<Float64>(predictedPositive);
            result.Recall = positives == 0 ? 0.0 :
                static_cast<Float64>(result.Confusion.TruePositive) / static_cast<Float64>(positives);
            result.F1Score = (result.Precision + result.Recall) == 0.0 ? 0.0 :
                2.0 * result.Precision * result.Recall / (result.Precision + result.Recall);

            // AUC：按分数排序，用平均秩处理并列（Mann-Whitney U）
            const UInt64 negatives = count - positives;
            if (positives == 0 || negatives == 0)
            {
                result.AreaUnderRocCurve = 1.0;
                return result;
            }
            std::vector<SizeType> order(count);
            for (SizeType i = 0; i < count; ++i) { order[i] = i; }
            for (SizeType i = 1; i < count; ++i)
            {
                const SizeType current = order[i];
                const Float64 score = scores[current];
                SizeType j = i;
                while (j > 0 && scores[order[j - 1]] > score) { order[j] = order[j - 1]; --j; }
                order[j] = current;
            }
            Float64 positiveRankSum = 0.0;
            SizeType start = 0;
            while (start < count)
            {
                SizeType end = start + 1;
                while (end < count && scores[order[end]] == scores[order[start]]) { ++end; }
                const Float64 averageRank = (static_cast<Float64>(start + 1) +
                                             static_cast<Float64>(end)) / 2.0;
                for (SizeType t = start; t < end; ++t)
                {
                    if (actualLabels[order[t]] > 0.0) { positiveRankSum += averageRank; }
                }
                start = end;
            }
            const Float64 p = static_cast<Float64>(positives);
            result.AreaUnderRocCurve =
                (positiveRankSum - p * (p + 1.0) / 2.0) / (p * static_cast<Float64>(negatives));
            return result;
        }

        /// <summary>计算聚类指标。</summary>
        /// <param name="data">数据表。</param>
        /// <param name="labels">每个样本的簇编号。</param>
        /// <param name="centroids">簇中心。</param>
        /// <returns>指标。</returns>
        [[nodiscard]] static ClusteringMetrics Clustering(
            const MlDataView& data, const Collections::List<SizeType>& labels,
            const Collections::List<MlDataView::Row>& centroids)
        {
            if (data.Count() != labels.Count() || data.IsEmpty())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("clustering inputs must be non-empty and equal length");
            }
            const SizeType count = data.Count();
            ClusteringMetrics result;
            for (SizeType i = 0; i < count; ++i)
            {
                Float64 distance = 0.0;
                for (SizeType c = 0; c < data.FeatureCount(); ++c)
                {
                    const Float64 delta = data.At(i, c) - centroids[labels[i]][c];
                    distance += delta * delta;
                }
                result.Inertia += distance;
            }
            // 轮廓系数：a = 同簇平均距离，b = 最近其它簇平均距离
            Float64 silhouetteSum = 0.0;
            SizeType evaluated = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                Float64 ownDistance = 0.0;
                SizeType ownCount = 0;
                Float64 bestOther = 0.0;
                bool firstOther = true;
                for (SizeType cluster = 0; cluster < centroids.Count(); ++cluster)
                {
                    Float64 distance = 0.0;
                    SizeType members = 0;
                    for (SizeType j = 0; j < count; ++j)
                    {
                        if (j == i || labels[j] != cluster) { continue; }
                        ++members;
                        for (SizeType c = 0; c < data.FeatureCount(); ++c)
                        {
                            const Float64 delta = data.At(i, c) - data.At(j, c);
                            distance += delta * delta;
                        }
                    }
                    if (members == 0) { continue; }
                    const Float64 average = std::sqrt(distance) / static_cast<Float64>(members);
                    if (cluster == labels[i]) { ownDistance = average; ownCount = members; }
                    else if (firstOther || average < bestOther) { bestOther = average; firstOther = false; }
                }
                if (ownCount == 0 || firstOther) { continue; }   // 单样本簇跳过
                const Float64 scale = ownDistance > bestOther ? ownDistance : bestOther;
                if (scale > 0.0)
                {
                    silhouetteSum += (bestOther - ownDistance) / scale;
                    ++evaluated;
                }
            }
            result.Silhouette = evaluated == 0 ? 0.0 : silhouetteSum / static_cast<Float64>(evaluated);
            return result;
        }

        /// <summary>分类准确率（标签完全相等的比例）。</summary>
        /// <param name="actual">真实标签。</param>
        /// <param name="predicted">预测标签。</param>
        /// <returns>[0,1] 准确率。</returns>
        [[nodiscard]] static Float64 Accuracy(const MlDataView::Row& actual,
                                              const MlDataView::Row& predicted)
        {
            if (actual.Count() != predicted.Count() || actual.IsEmpty())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("accuracy inputs must be non-empty and equal length");
            }
            SizeType correct = 0;
            for (SizeType i = 0; i < actual.Count(); ++i)
            {
                if (actual[i] == predicted[i]) { ++correct; }
            }
            return static_cast<Float64>(correct) / static_cast<Float64>(actual.Count());
        }
    };

    /// <summary>k 折交叉验证辅助。</summary>
    class CrossValidation final
    {
    public:
        /// <summary>返回 k 折评分的平均值。</summary>
        /// <param name="data">完整数据。</param>
        /// <param name="folds">折数，至少 2。</param>
        /// <param name="seed">随机种子。</param>
        /// <param name="trainer">接收训练表、返回模型的回调。</param>
        /// <param name="scorer">接收模型与验证表、返回分数的回调。</param>
        /// <returns>平均分。</returns>
        template <typename Trainer, typename Scorer>
        [[nodiscard]] static Float64 MeanScore(const MlDataView& data, SizeType folds, UInt32 seed,
                                                Trainer&& trainer, Scorer&& scorer)
        {
            Float64 total = 0.0;
            for (SizeType fold = 0; fold < folds; ++fold)
            {
                MlDataView training;
                MlDataView testing;
                data.CrossValidationFold(folds, fold, training, testing, seed);
                auto model = trainer(training);
                total += scorer(model, testing);
            }
            return total / static_cast<Float64>(folds);
        }
    };
}
