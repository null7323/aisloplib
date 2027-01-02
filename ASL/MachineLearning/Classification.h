#pragma once

// ============================================================================
//  ASL/MachineLearning/Classification.h
//  经典统计分类器（对应 ML.NET 的 KNN / NaiveBayes / FastTree 一类训练器）
//
//    * KNearestNeighborsModel —— 惰性学习：保存训练样本，欧氏距离 + 多数投票；
//      距离平票按样本顺序（确定性），标签平票取数值更小的类。
//    * GaussianNaiveBayesModel —— 每个类、每个特征拟合独立高斯，最大化
//      log 先验 + log 似然；方差加 1e-9 防止常量列除零。
//    * DecisionTreeClassifier —— CART 分类树（Gini 不纯度、候选阈值取排序后
//      相邻唯一值的中点），支持 MaxDepth / MinSamplesSplit，不剪枝。
//
//  三者都是 Fit → Predict 两段式，标签用 Float64 表示，支持任意整数编码的类。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "MlDataView.h"

#include <cmath>
#include <vector>

namespace ASL::MachineLearning
{
    /// <summary>K 近邻分类器。</summary>
    class KNearestNeighborsModel final
    {
    private:
        /// <summary>保存的训练特征。</summary>
        Collections::List<MlDataView::Row> rows_;
        /// <summary>保存的训练标签。</summary>
        Collections::List<Float64> labels_;

        /// <summary>平方欧氏距离。</summary>
        /// <param name="first">样本 A。</param>
        /// <param name="second">样本 B。</param>
        /// <returns>距离平方。</returns>
        [[nodiscard]] static Float64 SquaredDistance(const MlDataView::Row& first,
                                                     const MlDataView::Row& second)
        {
            Float64 sum = 0.0;
            for (SizeType c = 0; c < first.Count(); ++c)
            {
                const Float64 delta = first[c] - second[c];
                sum += delta * delta;
            }
            return sum;
        }

    public:
        /// <summary>保存训练样本。</summary>
        /// <param name="data">训练数据。</param>
        void Fit(const MlDataView& data)
        {
            rows_ = Collections::List<MlDataView::Row>();
            labels_ = Collections::List<Float64>();
            for (SizeType r = 0; r < data.Count(); ++r)
            {
                rows_.Add(data.Features(r));
                labels_.Add(data.Label(r));
            }
        }

        /// <summary>多数投票预测标签。</summary>
        /// <param name="row">待预测样本。</param>
        /// <param name="neighbors">近邻数，夹到 [1, 训练样本数]。</param>
        /// <returns>预测标签。</returns>
        [[nodiscard]] Float64 Predict(const MlDataView::Row& row, SizeType neighbors = 3) const
        {
            if (rows_.IsEmpty())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("KNearestNeighborsModel is not fitted");
            }
            SizeType k = neighbors < 1 ? 1 : neighbors;
            if (k > rows_.Count()) { k = rows_.Count(); }
            std::vector<SizeType> order(rows_.Count());
            const SizeType rows_Count = rows_.Count();
            for (SizeType i = 0; i < rows_Count; ++i) { order[i] = i; }
            // 按距离排序，距离相同保持原顺序（插入排序，k 通常很小）
            for (SizeType i = 1; i < order.size(); ++i)
            {
                const SizeType current = order[i];
                const Float64 distance = SquaredDistance(row, rows_[current]);
                SizeType j = i;
                while (j > 0 && SquaredDistance(row, rows_[order[j - 1]]) > distance)
                {
                    order[j] = order[j - 1];
                    --j;
                }
                order[j] = current;
            }
            Collections::List<Float64> distinct;
            Collections::List<SizeType> votes;
            for (SizeType i = 0; i < k; ++i)
            {
                const Float64 label = labels_[order[i]];
                bool found = false;
                for (SizeType v = 0; v < distinct.Count(); ++v)
                {
                    if (distinct[v] == label) { votes[v] += 1; found = true; break; }
                }
                if (!found) { distinct.Add(label); votes.Add(1); }
            }
            Float64 bestLabel = distinct[0];
            SizeType bestVotes = votes[0];
            for (SizeType v = 1; v < distinct.Count(); ++v)
            {
                if (votes[v] > bestVotes || (votes[v] == bestVotes && distinct[v] < bestLabel))
                {
                    bestVotes = votes[v];
                    bestLabel = distinct[v];
                }
            }
            return bestLabel;
        }
    };

    /// <summary>高斯朴素贝叶斯分类器。</summary>
    class GaussianNaiveBayesModel final
    {
    private:
        /// <summary>类别标签（按首次出现顺序）。</summary>
        MlDataView::Row classes_;
        /// <summary>每类的先验 log 概率。</summary>
        MlDataView::Row logPrior_;
        /// <summary>每类各特征的均值（按类展平）。</summary>
        std::vector<std::vector<Float64>> means_;
        /// <summary>每类各特征的方差（加 1e-9）。</summary>
        std::vector<std::vector<Float64>> variances_;
        /// <summary>特征维度。</summary>
        SizeType columns_ = 0;

    public:
        /// <summary>拟合每类的高斯参数与先验。</summary>
        /// <param name="data">训练数据。</param>
        void Fit(const MlDataView& data)
        {
            const SizeType rows = data.Count();
            columns_ = data.FeatureCount();
            if (rows == 0 || columns_ == 0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("GaussianNaiveBayesModel needs training rows");
            }
            classes_ = MlDataView::Row();
            std::vector<SizeType> classIndex(rows, 0);
            for (SizeType r = 0; r < rows; ++r)
            {
                const Float64 label = data.Label(r);
                SizeType found = classes_.Count();
                for (SizeType c = 0; c < classes_.Count(); ++c)
                {
                    if (classes_[c] == label) { found = c; break; }
                }
                if (found == classes_.Count()) { classes_.Add(label); }
                classIndex[r] = found;
            }
            const SizeType classCount = classes_.Count();
            means_.assign(classCount, std::vector<Float64>(columns_, 0.0));
            variances_.assign(classCount, std::vector<Float64>(columns_, 0.0));
            std::vector<SizeType> counts(classCount, 0);
            for (SizeType r = 0; r < rows; ++r)
            {
                const SizeType c = classIndex[r];
                ++counts[c];
                for (SizeType j = 0; j < columns_; ++j) { means_[c][j] += data.At(r, j); }
            }
            for (SizeType c = 0; c < classCount; ++c)
            {
                if (counts[c] == 0) { continue; }
                for (SizeType j = 0; j < columns_; ++j)
                {
                    means_[c][j] /= static_cast<Float64>(counts[c]);
                }
            }
            for (SizeType r = 0; r < rows; ++r)
            {
                const SizeType c = classIndex[r];
                for (SizeType j = 0; j < columns_; ++j)
                {
                    const Float64 delta = data.At(r, j) - means_[c][j];
                    variances_[c][j] += delta * delta;
                }
            }
            logPrior_ = MlDataView::Row();
            for (SizeType c = 0; c < classCount; ++c)
            {
                for (SizeType j = 0; j < columns_; ++j)
                {
                    variances_[c][j] = variances_[c][j] / static_cast<Float64>(counts[c]) + 1e-9;
                }
                logPrior_.Add(std::log(static_cast<Float64>(counts[c]) / static_cast<Float64>(rows)));
            }
        }

        /// <summary>类别数量。</summary>
        /// <returns>类数。</returns>
        [[nodiscard]] SizeType ClassCount() const noexcept { return classes_.Count(); }

        /// <summary>预测类别。</summary>
        /// <param name="row">特征向量。</param>
        /// <returns>类别标签。</returns>
        [[nodiscard]] Float64 Predict(const MlDataView::Row& row) const
        {
            if (classes_.IsEmpty() || row.Count() != columns_)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("GaussianNaiveBayesModel is not fitted");
            }
            Float64 bestScore = 0.0;
            Float64 bestLabel = 0.0;
            static constexpr Float64 logTwoPi = 1.8378770664093453;
            const SizeType classes_Count = classes_.Count();
            for (SizeType c = 0; c < classes_Count; ++c)
            {
                Float64 score = logPrior_[c];
                for (SizeType j = 0; j < columns_; ++j)
                {
                    const Float64 delta = row[j] - means_[c][j];
                    score -= 0.5 * (logTwoPi + std::log(variances_[c][j]) +
                                    delta * delta / variances_[c][j]);
                }
                if (c == 0 || score > bestScore)
                {
                    bestScore = score;
                    bestLabel = classes_[c];
                }
            }
            return bestLabel;
        }
    };

    /// <summary>决策树参数。</summary>
    struct DecisionTreeOptions
    {
        /// <summary>最大深度（根节点为 0）。</summary>
        SizeType MaxDepth = 4;
        /// <summary>节点至少多少样本才继续分裂。</summary>
        SizeType MinSamplesSplit = 2;
    };

    /// <summary>CART 分类树（Gini 不纯度）。</summary>
    class DecisionTreeClassifier final
    {
    private:
        /// <summary>树节点；Left/Right 为 nodes_ 下标，-1 表示叶节点。</summary>
        struct Node
        {
            /// <summary>是否为叶。</summary>
            bool Leaf = true;
            /// <summary>叶节点的多数类标签。</summary>
            Float64 Label = 0.0;
            /// <summary>分裂特征下标。</summary>
            SizeType Feature = 0;
            /// <summary>分裂阈值（&lt;= 走左）。</summary>
            Float64 Threshold = 0.0;
            /// <summary>左子节点下标。</summary>
            Int64 Left = -1;
            /// <summary>右子节点下标。</summary>
            Int64 Right = -1;
            /// <summary>该节点样本数。</summary>
            SizeType Samples = 0;
        };

        /// <summary>节点数组（根为 0）。</summary>
        std::vector<Node> nodes_;
        /// <summary>最大实际深度。</summary>
        SizeType depth_ = 0;

        /// <summary>统计多数类标签。</summary>
        /// <param name="data">数据表。</param>
        /// <param name="indices">样本下标。</param>
        /// <returns>多数类。</returns>
        [[nodiscard]] static Float64 MajorityLabel(const MlDataView& data,
                                                   const std::vector<SizeType>& indices)
        {
            Collections::List<Float64> distinct;
            Collections::List<SizeType> counts;
            for (SizeType index : indices)
            {
                const Float64 label = data.Label(index);
                bool found = false;
                for (SizeType v = 0; v < distinct.Count(); ++v)
                {
                    if (distinct[v] == label) { counts[v] += 1; found = true; break; }
                }
                if (!found) { distinct.Add(label); counts.Add(1); }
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

        /// <summary>计算一组样本标签的 Gini 不纯度。</summary>
        /// <param name="data">数据表。</param>
        /// <param name="indices">样本下标。</param>
        /// <returns>Gini。</returns>
        [[nodiscard]] static Float64 Gini(const MlDataView& data,
                                          const std::vector<SizeType>& indices)
        {
            Collections::List<Float64> distinct;
            Collections::List<SizeType> counts;
            for (SizeType index : indices)
            {
                const Float64 label = data.Label(index);
                bool found = false;
                for (SizeType v = 0; v < distinct.Count(); ++v)
                {
                    if (distinct[v] == label) { counts[v] += 1; found = true; break; }
                }
                if (!found) { distinct.Add(label); counts.Add(1); }
            }
            Float64 sum = 0.0;
            const Float64 total = static_cast<Float64>(indices.size());
            for (SizeType v = 0; v < distinct.Count(); ++v)
            {
                const Float64 p = static_cast<Float64>(counts[v]) / total;
                sum += p * p;
            }
            return 1.0 - sum;
        }

        /// <summary>递归构建节点。</summary>
        /// <param name="data">数据表。</param>
        /// <param name="indices">当前样本。</param>
        /// <param name="currentDepth">当前深度。</param>
        /// <param name="options">参数。</param>
        /// <returns>节点下标。</returns>
        Int64 Build(const MlDataView& data, const std::vector<SizeType>& indices,
                    SizeType currentDepth, const DecisionTreeOptions& options)
        {
            Node node;
            node.Samples = indices.size();
            node.Label = MajorityLabel(data, indices);
            if (currentDepth > depth_) { depth_ = currentDepth; }
            const Float64 currentGini = Gini(data, indices);
            if (currentGini == 0.0 || currentDepth >= options.MaxDepth ||
                indices.size() < options.MinSamplesSplit)
            {
                nodes_.push_back(node);
                return static_cast<Int64>(nodes_.size() - 1);
            }
            Float64 bestGain = 0.0;
            SizeType bestFeature = 0;
            Float64 bestThreshold = 0.0;
            for (SizeType feature = 0; feature < data.FeatureCount(); ++feature)
            {
                std::vector<Float64> values;
                values.reserve(indices.size());
                for (SizeType index : indices) { values.push_back(data.At(index, feature)); }
                // 排序 + 去重，候选阈值取相邻值中点
                for (SizeType i = 1; i < values.size(); ++i)
                {
                    const Float64 value = values[i];
                    SizeType j = i;
                    while (j > 0 && values[j - 1] > value) { values[j] = values[j - 1]; --j; }
                    values[j] = value;
                }
                std::vector<Float64> unique;
                for (SizeType i = 0; i < values.size(); ++i)
                {
                    if (unique.empty() || values[i] != unique.back()) { unique.push_back(values[i]); }
                }
                for (SizeType t = 0; t + 1 < unique.size(); ++t)
                {
                    const Float64 threshold = (unique[t] + unique[t + 1]) / 2.0;
                    std::vector<SizeType> left;
                    std::vector<SizeType> right;
                    for (SizeType index : indices)
                    {
                        if (data.At(index, feature) <= threshold) { left.push_back(index); }
                        else { right.push_back(index); }
                    }
                    if (left.empty() || right.empty()) { continue; }
                    const Float64 gain = currentGini -
                        (static_cast<Float64>(left.size()) / indices.size()) * Gini(data, left) -
                        (static_cast<Float64>(right.size()) / indices.size()) * Gini(data, right);
                    if (gain > bestGain + 1e-12)
                    {
                        bestGain = gain;
                        bestFeature = feature;
                        bestThreshold = threshold;
                    }
                }
            }
            if (bestGain <= 0.0)
            {
                nodes_.push_back(node);
                return static_cast<Int64>(nodes_.size() - 1);
            }
            node.Leaf = false;
            node.Feature = bestFeature;
            node.Threshold = bestThreshold;
            const Int64 self = static_cast<Int64>(nodes_.size());
            nodes_.push_back(node);          // 先占好位置，保证父在子之前
            std::vector<SizeType> left;
            std::vector<SizeType> right;
            for (SizeType index : indices)
            {
                if (data.At(index, bestFeature) <= bestThreshold) { left.push_back(index); }
                else { right.push_back(index); }
            }
            const Int64 leftChild = Build(data, left, currentDepth + 1, options);
            const Int64 rightChild = Build(data, right, currentDepth + 1, options);
            nodes_[static_cast<SizeType>(self)].Left = leftChild;
            nodes_[static_cast<SizeType>(self)].Right = rightChild;
            return self;
        }

    public:
        /// <summary>训练 CART 分类树。</summary>
        /// <param name="data">训练数据。</param>
        /// <param name="options">参数。</param>
        void Fit(const MlDataView& data, const DecisionTreeOptions& options = DecisionTreeOptions())
        {
            if (data.IsEmpty())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("DecisionTreeClassifier needs training rows");
            }
            nodes_.clear();
            depth_ = 0;
            std::vector<SizeType> indices(data.Count());
            for (SizeType i = 0; i < data.Count(); ++i) { indices[i] = i; }
            (void)Build(data, indices, 0, options);
        }

        /// <summary>预测类别。</summary>
        /// <param name="row">特征向量。</param>
        /// <returns>类别标签。</returns>
        [[nodiscard]] Float64 Predict(const MlDataView::Row& row) const
        {
            if (nodes_.empty())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("DecisionTreeClassifier is not fitted");
            }
            Int64 current = 0;
            while (!nodes_[static_cast<SizeType>(current)].Leaf)
            {
                const Node& node = nodes_[static_cast<SizeType>(current)];
                current = row[node.Feature] <= node.Threshold ? node.Left : node.Right;
            }
            return nodes_[static_cast<SizeType>(current)].Label;
        }

        /// <summary>节点总数。</summary>
        /// <returns>节点数。</returns>
        [[nodiscard]] SizeType NodeCount() const noexcept { return nodes_.size(); }

        /// <summary>树的最大深度。</summary>
        /// <returns>深度。</returns>
        [[nodiscard]] SizeType Depth() const noexcept { return depth_; }
    };
}
