#pragma once

// ============================================================================
//  ASL/MachineLearning/Ensembles.h
//  集成学习（Bagging / Boosting，对应 ML.NET FastForest / FastTree / AdaBoost）
//
//  内容
//  --------------------------------------------------------------------------
//    * RandomForestClassifier    —— 自助采样 + 随机特征子空间的 CART 森林，
//                                   多数投票，并给出 out-of-bag 准确率
//    * AdaBoostClassifier        —— 离散 AdaBoost.M1，弱学习器为决策树桩
//    * GradientBoostingRegressor —— 平方损失的前向分步加法模型（回归树桩）
//
//  约定
//  --------------------------------------------------------------------------
//    * 与库中其它模型一致：Fit → Predict 两段式，标签为 Float64；
//    * 随机森林的随机过程由 Seed 完全确定，重复 Fit 得到相同结果；
//    * 两种 Boosting 都是确定性的（候选阈值取排序后相邻唯一值中点）；
//    * 复杂度：森林 O(T·树构建)、Boosting O(M·d·n²)，面向中小规模表格。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "Classification.h"
#include "MlDataView.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <vector>

namespace ASL::MachineLearning
{
    namespace MlEnsembleDetail
    {
        /// <summary>取出某特征列排序去重后的值。</summary>
        /// <param name="data">数据表。</param>
        /// <param name="feature">列下标。</param>
        /// <returns>升序唯一值。</returns>
        [[nodiscard]] inline std::vector<Float64> UniqueSorted(const MlDataView& data,
                                                               SizeType feature)
        {
            std::vector<Float64> values;
            values.reserve(data.Count());
            for (SizeType r = 0; r < data.Count(); ++r) { values.push_back(data.At(r, feature)); }
            std::sort(values.begin(), values.end());
            values.erase(std::unique(values.begin(), values.end()), values.end());
            return values;
        }

        /// <summary>把一行按给定列下标投影。</summary>
        /// <param name="row">原始行。</param>
        /// <param name="columns">列下标。</param>
        /// <returns>投影后的行。</returns>
        [[nodiscard]] inline MlDataView::Row Project(const MlDataView::Row& row,
                                                     const std::vector<SizeType>& columns)
        {
            MlDataView::Row result;
            for (SizeType c : columns) { result.Add(row[c]); }
            return result;
        }

        /// <summary>由投影列构造子表（可重复采样）。</summary>
        /// <param name="data">原始表。</param>
        /// <param name="indices">行下标（可重复）。</param>
        /// <param name="columns">投影列下标。</param>
        /// <returns>子表。</returns>
        [[nodiscard]] inline MlDataView MakeBag(const MlDataView& data,
                                                const std::vector<SizeType>& indices,
                                                const std::vector<SizeType>& columns)
        {
            MlDataView result;
            for (SizeType index : indices)
            {
                result.Add(Project(data.Features(index), columns), data.Label(index));
            }
            return result;
        }

        /// <summary>多数投票；票数相同时取数值更小的标签。</summary>
        /// <param name="votes">标签序列。</param>
        /// <returns>多数标签。</returns>
        [[nodiscard]] inline Float64 MajorityVote(const Collections::List<Float64>& votes)
        {
            Collections::List<Float64> distinct;
            Collections::List<SizeType> counts;
            for (SizeType i = 0; i < votes.Count(); ++i)
            {
                bool found = false;
                for (SizeType v = 0; v < distinct.Count(); ++v)
                {
                    if (distinct[v] == votes[i]) { counts[v] += 1; found = true; break; }
                }
                if (!found) { distinct.Add(votes[i]); counts.Add(1); }
            }
            Float64 best = distinct[0];
            SizeType bestCount = counts[0];
            for (SizeType v = 1; v < distinct.Count(); ++v)
            {
                if (counts[v] > bestCount || (counts[v] == bestCount && distinct[v] < best))
                {
                    bestCount = counts[v];
                    best = distinct[v];
                }
            }
            return best;
        }
    }

    /// <summary>随机森林训练参数。</summary>
    struct RandomForestOptions
    {
        /// <summary>树的数量。</summary>
        SizeType TreeCount = 12;
        /// <summary>每棵树考虑的特征数；0 表示 floor(sqrt(d))。</summary>
        SizeType MaxFeatures = 0;
        /// <summary>自助采样行数；0 表示与训练集行数相同。</summary>
        SizeType BootstrapCount = 0;
        /// <summary>单棵 CART 树的参数。</summary>
        DecisionTreeOptions Tree = DecisionTreeOptions();
        /// <summary>随机种子。</summary>
        UInt32 Seed = 42;
    };

    /// <summary>随机森林分类器（Bagging + 随机特征子空间）。</summary>
    class RandomForestClassifier final
    {
    private:
        /// <summary>森林中的树。</summary>
        std::vector<DecisionTreeClassifier> trees_;
        /// <summary>每棵树使用的原始列下标。</summary>
        std::vector<std::vector<SizeType>> subsets_;
        /// <summary>每棵树自助采样命中了哪些原始行。</summary>
        std::vector<std::vector<UInt8>> inBag_;
        /// <summary>原始特征维度。</summary>
        SizeType dimension_ = 0;
        /// <summary>out-of-bag 准确率。</summary>
        Float64 outOfBagAccuracy_ = 0.0;
        /// <summary>是否已完成 Fit。</summary>
        bool fitted_ = false;

    public:
        /// <summary>训练随机森林。</summary>
        /// <param name="data">训练数据。</param>
        /// <param name="options">训练参数。</param>
        void Fit(const MlDataView& data, const RandomForestOptions& options = RandomForestOptions())
        {
            const SizeType n = data.Count();
            const SizeType d = data.FeatureCount();
            if (n == 0 || d == 0 || options.TreeCount == 0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("RandomForestClassifier needs training rows");
            }
            SizeType maxFeatures = options.MaxFeatures;
            if (maxFeatures == 0)
            {
                maxFeatures = static_cast<SizeType>(std::sqrt(static_cast<Float64>(d)));
            }
            if (maxFeatures < 1) { maxFeatures = 1; }
            if (maxFeatures > d) { maxFeatures = d; }
            const SizeType bagSize = options.BootstrapCount == 0 ? n : options.BootstrapCount;

            trees_.clear();
            subsets_.clear();
            inBag_.clear();
            std::mt19937 generator(options.Seed);
            std::uniform_int_distribution<SizeType> rowPick(0, n - 1);
            std::vector<SizeType> allFeatures(d);
            for (SizeType c = 0; c < d; ++c) { allFeatures[c] = c; }

            for (SizeType t = 0; t < options.TreeCount; ++t)
            {
                std::vector<SizeType> indices(bagSize);
                std::vector<UInt8> used(n, 0);
                for (SizeType i = 0; i < bagSize; ++i)
                {
                    const SizeType picked = rowPick(generator);
                    indices[i] = picked;
                    used[picked] = 1;
                }
                std::vector<SizeType> shuffled = allFeatures;
                for (SizeType i = d; i > 1; --i)
                {
                    std::uniform_int_distribution<SizeType> featurePick(0, i - 1);
                    const SizeType picked = featurePick(generator);
                    const SizeType temp = shuffled[i - 1];
                    shuffled[i - 1] = shuffled[picked];
                    shuffled[picked] = temp;
                }
                std::vector<SizeType> columns(shuffled.begin(),
                                              shuffled.begin() + static_cast<std::ptrdiff_t>(maxFeatures));
                std::sort(columns.begin(), columns.end());

                DecisionTreeClassifier tree;
                tree.Fit(MlEnsembleDetail::MakeBag(data, indices, columns), options.Tree);
                trees_.push_back(tree);
                subsets_.push_back(columns);
                inBag_.push_back(used);
            }

            // out-of-bag 评估：每个样本只由未采样到它的树投票
            SizeType evaluated = 0;
            SizeType correct = 0;
            for (SizeType r = 0; r < n; ++r)
            {
                Collections::List<Float64> votes;
                for (SizeType t = 0; t < trees_.size(); ++t)
                {
                    if (inBag_[t][r] != 0) { continue; }
                    votes.Add(trees_[t].Predict(
                        MlEnsembleDetail::Project(data.Features(r), subsets_[t])));
                }
                if (votes.IsEmpty()) { continue; }
                ++evaluated;
                if (MlEnsembleDetail::MajorityVote(votes) == data.Label(r)) { ++correct; }
            }
            if (evaluated > 0)
            {
                outOfBagAccuracy_ = static_cast<Float64>(correct) / static_cast<Float64>(evaluated);
            }
            else
            {
                outOfBagAccuracy_ = 0.0;
            }
            dimension_ = d;
            fitted_ = true;
        }

        /// <summary>是否已完成 Fit。</summary>
        /// <returns>已训练时 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept { return fitted_; }

        /// <summary>树的数量。</summary>
        /// <returns>树数。</returns>
        [[nodiscard]] SizeType TreeCount() const noexcept { return trees_.size(); }

        /// <summary>out-of-bag 准确率；无可用样本时为 0。</summary>
        /// <returns>[0,1] 准确率。</returns>
        [[nodiscard]] Float64 OutOfBagAccuracy() const noexcept { return outOfBagAccuracy_; }

        /// <summary>多数投票预测类别。</summary>
        /// <param name="row">特征向量。</param>
        /// <returns>类别标签。</returns>
        [[nodiscard]] Float64 Predict(const MlDataView::Row& row) const
        {
            if (!fitted_ || row.Count() != dimension_)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("RandomForestClassifier is not fitted");
            }
            Collections::List<Float64> votes;
            const SizeType trees_Size = trees_.size();
            for (SizeType t = 0; t < trees_Size; ++t)
            {
                votes.Add(trees_[t].Predict(MlEnsembleDetail::Project(row, subsets_[t])));
            }
            return MlEnsembleDetail::MajorityVote(votes);
        }

        /// <summary>预测整表。</summary>
        /// <param name="data">数据表。</param>
        /// <returns>标签向量。</returns>
        [[nodiscard]] MlDataView::Row Predict(const MlDataView& data) const
        {
            MlDataView::Row result;
            const SizeType dataCount = data.Count();
            for (SizeType r = 0; r < dataCount; ++r) { result.Add(Predict(data.Features(r))); }
            return result;
        }

        /// <summary>预测类别所获票数占比，可作为置信度参考。</summary>
        /// <param name="row">特征向量。</param>
        /// <returns>[0,1] 占比。</returns>
        [[nodiscard]] Float64 PredictConfidence(const MlDataView::Row& row) const
        {
            if (!fitted_ || row.Count() != dimension_)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("RandomForestClassifier is not fitted");
            }
            const Float64 predicted = Predict(row);
            SizeType agreed = 0;
            const SizeType trees_Size = trees_.size();
            for (SizeType t = 0; t < trees_Size; ++t)
            {
                if (trees_[t].Predict(MlEnsembleDetail::Project(row, subsets_[t])) == predicted)
                {
                    ++agreed;
                }
            }
            return static_cast<Float64>(agreed) / static_cast<Float64>(trees_.size());
        }
    };

    /// <summary>AdaBoost 训练参数。</summary>
    struct AdaBoostOptions
    {
        /// <summary>最大弱学习器数量。</summary>
        SizeType Iterations = 50;
    };

    /// <summary>离散 AdaBoost.M1 二分类器（决策树桩弱学习器）。</summary>
    class AdaBoostClassifier final
    {
    private:
        /// <summary>决策树桩：h(x) = (x[feature] &gt; threshold ? 1 : -1) * polarity。</summary>
        struct Stump
        {
            /// <summary>分裂特征。</summary>
            SizeType Feature = 0;
            /// <summary>分裂阈值。</summary>
            Float64 Threshold = 0.0;
            /// <summary>极性（+1 或 -1）。</summary>
            Float64 Polarity = 1.0;
        };

        /// <summary>弱学习器。</summary>
        std::vector<Stump> stumps_;
        /// <summary>每个弱学习器的权重 alpha。</summary>
        MlDataView::Row alphas_;
        /// <summary>负类原始标签。</summary>
        Float64 negativeLabel_ = 0.0;
        /// <summary>正类原始标签。</summary>
        Float64 positiveLabel_ = 1.0;
        /// <summary>特征维度。</summary>
        SizeType dimension_ = 0;
        /// <summary>训练集准确率。</summary>
        Float64 trainingAccuracy_ = 0.0;
        /// <summary>是否已完成 Fit。</summary>
        bool fitted_ = false;

        /// <summary>弱学习器输出 ±1。</summary>
        /// <param name="stump">树桩。</param>
        /// <param name="row">样本。</param>
        /// <returns>+1 或 -1。</returns>
        [[nodiscard]] static Float64 Evaluate(const Stump& stump,
                                              const MlDataView::Row& row) noexcept
        {
            return (row[stump.Feature] > stump.Threshold ? 1.0 : -1.0) * stump.Polarity;
        }

    public:
        /// <summary>训练 AdaBoost 二分类器。</summary>
        /// <param name="data">训练数据；标签必须恰好两类。</param>
        /// <param name="options">训练参数。</param>
        void Fit(const MlDataView& data, const AdaBoostOptions& options = AdaBoostOptions())
        {
            const SizeType n = data.Count();
            const SizeType d = data.FeatureCount();
            if (n < 2 || d == 0 || options.Iterations == 0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("AdaBoostClassifier needs training rows");
            }
            Float64 negative = data.Label(0);
            Float64 positive = data.Label(0);
            for (SizeType r = 1; r < n; ++r)
            {
                if (data.Label(r) < negative) { negative = data.Label(r); }
                if (data.Label(r) > positive) { positive = data.Label(r); }
            }
            if (!(negative < positive))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("AdaBoost needs two distinct labels");
            }
            std::vector<Float64> signs(n, 0.0);
            for (SizeType r = 0; r < n; ++r)
            {
                const Float64 label = data.Label(r);
                if (label != negative && label != positive)
                {
                    Runtime::ThrowHelpers::ThrowInvalidOperation("AdaBoost supports exactly two classes");
                }
                signs[r] = label == positive ? 1.0 : -1.0;
            }

            stumps_.clear();
            alphas_ = MlDataView::Row();
            std::vector<Float64> weights(n, 1.0 / static_cast<Float64>(n));
            std::vector<std::vector<Float64>> unique(d);
            for (SizeType c = 0; c < d; ++c)
            {
                unique[c] = MlEnsembleDetail::UniqueSorted(data, c);
            }

            for (SizeType iteration = 0; iteration < options.Iterations; ++iteration)
            {
                Stump best;
                Float64 bestError = std::numeric_limits<Float64>::infinity();
                Float64 weightSum = 0.0;
                for (SizeType r = 0; r < n; ++r) { weightSum += weights[r]; }
                // 常数弱学习器：全预测 +1 / -1
                Float64 errorPositive = 0.0;
                for (SizeType r = 0; r < n; ++r)
                {
                    if (signs[r] < 0.0) { errorPositive += weights[r]; }
                }
                if (errorPositive < bestError)
                {
                    bestError = errorPositive;
                    best.Feature = 0;
                    best.Threshold = std::numeric_limits<Float64>::lowest();
                    best.Polarity = 1.0;
                }
                if (weightSum - errorPositive < bestError)
                {
                    bestError = weightSum - errorPositive;
                    best.Feature = 0;
                    best.Threshold = std::numeric_limits<Float64>::lowest();
                    best.Polarity = -1.0;
                }
                for (SizeType c = 0; c < d; ++c)
                {
                    for (SizeType t = 0; t + 1 < unique[c].size(); ++t)
                    {
                        const Float64 threshold = (unique[c][t] + unique[c][t + 1]) / 2.0;
                        Float64 above = 0.0;   // 预测为 +1（x > threshold）时的加权错误
                        for (SizeType r = 0; r < n; ++r)
                        {
                            const Float64 prediction = data.At(r, c) > threshold ? 1.0 : -1.0;
                            if (prediction != signs[r]) { above += weights[r]; }
                        }
                        if (above < bestError)
                        {
                            bestError = above;
                            best.Feature = c;
                            best.Threshold = threshold;
                            best.Polarity = 1.0;
                        }
                        if (weightSum - above < bestError)
                        {
                            bestError = weightSum - above;
                            best.Feature = c;
                            best.Threshold = threshold;
                            best.Polarity = -1.0;
                        }
                    }
                }

                const Float64 clamped = std::max(bestError, 1e-12);
                if (clamped >= weightSum * 0.5 || clamped >= 0.5) { break; }
                const Float64 alpha = 0.5 * std::log((weightSum - clamped) / clamped);
                stumps_.push_back(best);
                alphas_.Add(alpha);
                Float64 total = 0.0;
                for (SizeType r = 0; r < n; ++r)
                {
                    weights[r] *= std::exp(-alpha * signs[r] *
                                           Evaluate(best, data.Features(r)));
                    total += weights[r];
                }
                if (total > 0.0)
                {
                    for (SizeType r = 0; r < n; ++r) { weights[r] /= total; }
                }
                if (bestError <= 1e-12) { break; }
            }

            negativeLabel_ = negative;
            positiveLabel_ = positive;
            dimension_ = d;
            SizeType correct = 0;
            for (SizeType r = 0; r < n; ++r)
            {
                Float64 score = 0.0;
                for (SizeType m = 0; m < stumps_.size(); ++m)
                {
                    score += alphas_[m] * Evaluate(stumps_[m], data.Features(r));
                }
                const Float64 predicted = score >= 0.0 ? positive : negative;
                if (predicted == data.Label(r)) { ++correct; }
            }
            trainingAccuracy_ = static_cast<Float64>(correct) / static_cast<Float64>(n);
            fitted_ = true;
        }

        /// <summary>是否已完成 Fit。</summary>
        /// <returns>已训练时 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept { return fitted_; }

        /// <summary>实际训练的弱学习器数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType EstimatorCount() const noexcept { return stumps_.size(); }

        /// <summary>弱学习器权重 alpha。</summary>
        /// <returns>权重列表。</returns>
        [[nodiscard]] const MlDataView::Row& Alphas() const noexcept { return alphas_; }

        /// <summary>训练集准确率。</summary>
        /// <returns>[0,1] 准确率。</returns>
        [[nodiscard]] Float64 TrainingAccuracy() const noexcept { return trainingAccuracy_; }

        /// <summary>加权投票得分（&gt;=0 判为正类）。</summary>
        /// <param name="row">特征向量。</param>
        /// <returns>决策值。</returns>
        [[nodiscard]] Float64 PredictScore(const MlDataView::Row& row) const
        {
            if (!fitted_ || row.Count() != dimension_)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("AdaBoostClassifier is not fitted");
            }
            Float64 score = 0.0;
            const SizeType stumps_Size = stumps_.size();
            for (SizeType m = 0; m < stumps_Size; ++m)
            {
                score += alphas_[m] * Evaluate(stumps_[m], row);
            }
            return score;
        }

        /// <summary>预测类别（返回训练时的原始标签）。</summary>
        /// <param name="row">特征向量。</param>
        /// <returns>类别标签。</returns>
        [[nodiscard]] Float64 Predict(const MlDataView::Row& row) const
        {
            return PredictScore(row) >= 0.0 ? positiveLabel_ : negativeLabel_;
        }

        /// <summary>预测整表。</summary>
        /// <param name="data">数据表。</param>
        /// <returns>标签向量。</returns>
        [[nodiscard]] MlDataView::Row Predict(const MlDataView& data) const
        {
            MlDataView::Row result;
            const SizeType dataCount = data.Count();
            for (SizeType r = 0; r < dataCount; ++r) { result.Add(Predict(data.Features(r))); }
            return result;
        }
    };

    /// <summary>梯度提升回归参数。</summary>
    struct GradientBoostingOptions
    {
        /// <summary>加法阶段数。</summary>
        SizeType Estimators = 50;
        /// <summary>收缩率（学习率）。</summary>
        Float64 LearningRate = 0.1;
        /// <summary>叶子最少样本数。</summary>
        SizeType MinSamplesLeaf = 1;
    };

    /// <summary>平方损失梯度提升回归器（弱学习器为回归树桩）。</summary>
    class GradientBoostingRegressor final
    {
    private:
        /// <summary>回归树桩：左右叶分别输出常数。</summary>
        struct Stump
        {
            /// <summary>分裂特征。</summary>
            SizeType Feature = 0;
            /// <summary>分裂阈值。</summary>
            Float64 Threshold = 0.0;
            /// <summary>左叶（&lt;= 阈值）输出。</summary>
            Float64 LeftValue = 0.0;
            /// <summary>右叶输出。</summary>
            Float64 RightValue = 0.0;
        };

        /// <summary>加法阶段。</summary>
        std::vector<Stump> stumps_;
        /// <summary>初始常数（训练集标签均值）。</summary>
        Float64 baseValue_ = 0.0;
        /// <summary>收缩率。</summary>
        Float64 learningRate_ = 0.1;
        /// <summary>特征维度。</summary>
        SizeType dimension_ = 0;
        /// <summary>训练集均方误差。</summary>
        Float64 trainingLoss_ = 0.0;
        /// <summary>是否已完成 Fit。</summary>
        bool fitted_ = false;

    public:
        /// <summary>训练梯度提升回归器。</summary>
        /// <param name="data">训练数据，标签为实数。</param>
        /// <param name="options">训练参数。</param>
        void Fit(const MlDataView& data,
                 const GradientBoostingOptions& options = GradientBoostingOptions())
        {
            const SizeType n = data.Count();
            const SizeType d = data.FeatureCount();
            if (n == 0 || d == 0 || options.Estimators == 0 || !(options.LearningRate > 0.0))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("GradientBoostingRegressor needs training rows");
            }
            Float64 mean = 0.0;
            for (SizeType r = 0; r < n; ++r) { mean += data.Label(r); }
            mean /= static_cast<Float64>(n);
            std::vector<Float64> residuals(n);
            for (SizeType r = 0; r < n; ++r) { residuals[r] = data.Label(r) - mean; }
            std::vector<std::vector<Float64>> unique(d);
            for (SizeType c = 0; c < d; ++c)
            {
                unique[c] = MlEnsembleDetail::UniqueSorted(data, c);
            }
            const SizeType minLeaf = options.MinSamplesLeaf < 1 ? 1 : options.MinSamplesLeaf;

            stumps_.clear();
            for (SizeType stage = 0; stage < options.Estimators; ++stage)
            {
                Stump best;
                bool found = false;
                Float64 bestGain = 0.0;
                Float64 parentSum = 0.0;
                for (SizeType r = 0; r < n; ++r) { parentSum += residuals[r]; }
                const Float64 parentMean = parentSum / static_cast<Float64>(n);
                Float64 parentSse = 0.0;
                for (SizeType r = 0; r < n; ++r)
                {
                    const Float64 delta = residuals[r] - parentMean;
                    parentSse += delta * delta;
                }
                for (SizeType c = 0; c < d; ++c)
                {
                    for (SizeType t = 0; t + 1 < unique[c].size(); ++t)
                    {
                        const Float64 threshold = (unique[c][t] + unique[c][t + 1]) / 2.0;
                        SizeType leftCount = 0;
                        Float64 leftSum = 0.0;
                        for (SizeType r = 0; r < n; ++r)
                        {
                            if (data.At(r, c) <= threshold)
                            {
                                ++leftCount;
                                leftSum += residuals[r];
                            }
                        }
                        const SizeType rightCount = n - leftCount;
                        if (leftCount < minLeaf || rightCount < minLeaf) { continue; }
                        const Float64 leftMean = leftSum / static_cast<Float64>(leftCount);
                        const Float64 rightMean = (parentSum - leftSum) /
                                                 static_cast<Float64>(rightCount);
                        Float64 sse = 0.0;
                        for (SizeType r = 0; r < n; ++r)
                        {
                            const Float64 prediction = data.At(r, c) <= threshold
                                                       ? leftMean : rightMean;
                            const Float64 delta = residuals[r] - prediction;
                            sse += delta * delta;
                        }
                        const Float64 gain = parentSse - sse;
                        if (!found || gain > bestGain + 1e-15)
                        {
                            found = true;
                            bestGain = gain;
                            best.Feature = c;
                            best.Threshold = threshold;
                            best.LeftValue = leftMean;
                            best.RightValue = rightMean;
                        }
                    }
                }
                if (!found || bestGain <= 1e-15) { break; }
                stumps_.push_back(best);
                for (SizeType r = 0; r < n; ++r)
                {
                    const Float64 prediction = data.At(r, best.Feature) <= best.Threshold
                                               ? best.LeftValue : best.RightValue;
                    residuals[r] -= options.LearningRate * prediction;
                }
            }

            baseValue_ = mean;
            learningRate_ = options.LearningRate;
            dimension_ = d;
            Float64 squareSum = 0.0;
            for (SizeType r = 0; r < n; ++r)
            {
                Float64 prediction = baseValue_;
                for (SizeType m = 0; m < stumps_.size(); ++m)
                {
                    const Stump& stump = stumps_[m];
                    prediction += learningRate_ *
                        (data.At(r, stump.Feature) <= stump.Threshold
                         ? stump.LeftValue : stump.RightValue);
                }
                const Float64 delta = prediction - data.Label(r);
                squareSum += delta * delta;
            }
            trainingLoss_ = squareSum / static_cast<Float64>(n);
            fitted_ = true;
        }

        /// <summary>是否已完成 Fit。</summary>
        /// <returns>已训练时 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept { return fitted_; }

        /// <summary>实际训练的加法阶段数。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType EstimatorCount() const noexcept { return stumps_.size(); }

        /// <summary>初始常数（标签均值）。</summary>
        /// <returns>基线值。</returns>
        [[nodiscard]] Float64 BaseValue() const noexcept { return baseValue_; }

        /// <summary>训练集均方误差。</summary>
        /// <returns>MSE。</returns>
        [[nodiscard]] Float64 TrainingLoss() const noexcept { return trainingLoss_; }

        /// <summary>预测单个样本。</summary>
        /// <param name="row">特征向量。</param>
        /// <returns>预测值。</returns>
        [[nodiscard]] Float64 Predict(const MlDataView::Row& row) const
        {
            if (!fitted_ || row.Count() != dimension_)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("GradientBoostingRegressor is not fitted");
            }
            Float64 prediction = baseValue_;
            const SizeType stumps_Size = stumps_.size();
            for (SizeType m = 0; m < stumps_Size; ++m)
            {
                const Stump& stump = stumps_[m];
                prediction += learningRate_ *
                    (row[stump.Feature] <= stump.Threshold
                     ? stump.LeftValue : stump.RightValue);
            }
            return prediction;
        }

        /// <summary>预测整表。</summary>
        /// <param name="data">数据表。</param>
        /// <returns>预测值向量。</returns>
        [[nodiscard]] MlDataView::Row Predict(const MlDataView& data) const
        {
            MlDataView::Row result;
            const SizeType dataCount = data.Count();
            for (SizeType r = 0; r < dataCount; ++r) { result.Add(Predict(data.Features(r))); }
            return result;
        }
    };
}
