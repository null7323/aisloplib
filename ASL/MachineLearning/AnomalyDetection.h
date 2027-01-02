#pragma once

// ============================================================================
//  ASL/MachineLearning/AnomalyDetection.h
//  无监督异常检测（对应 ML.NET 的 AnomalyDetectionCatalog / RandomizedPca 一类）
//
//  内容
//  --------------------------------------------------------------------------
//    * ZScoreAnomalyDetector —— 逐特征 z-score，取最大绝对偏差作为分数
//    * LocalOutlierFactor    —— 基于 k 近邻局部可达密度的 LOF
//    * IsolationForest       —— 随机切分孤立树，路径长度换算异常分数
//
//  分数约定
//  --------------------------------------------------------------------------
//    三者都输出「越大越异常」的分数，Predict 统一返回 1=异常 / 0=正常；
//    LOF 与 IsolationForest 的常用经验阈值分别是 1.5 与 0.6。
//    所有随机过程（IsolationForest）由 Seed 决定，可复现。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "MlDataView.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <vector>

namespace ASL::MachineLearning
{
    namespace MlAnomalyDetail
    {
        /// <summary>平方欧氏距离。</summary>
        /// <param name="first">向量 A。</param>
        /// <param name="second">向量 B。</param>
        /// <returns>距离平方。</returns>
        [[nodiscard]] inline Float64 SquaredDistance(const MlDataView::Row& first,
                                                     const MlDataView::Row& second) noexcept
        {
            Float64 sum = 0.0;
            for (SizeType i = 0; i < first.Count(); ++i)
            {
                const Float64 delta = first[i] - second[i];
                sum += delta * delta;
            }
            return sum;
        }

        /// <summary>校验维度一致性。</summary>
        /// <param name="row">待检查行。</param>
        /// <param name="dimension">期望维度。</param>
        /// <param name="fitted">是否已训练。</param>
        /// <param name="typeName">类型名。</param>
        inline void RequireRow(const MlDataView::Row& row, SizeType dimension, bool fitted,
                               const char* typeName)
        {
            if (!fitted || row.Count() != dimension)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(typeName);
            }
        }
    }

    /// <summary>z-score 检测器参数。</summary>
    struct ZScoreOptions
    {
        /// <summary>判定异常的绝对 z 值阈值。</summary>
        Float64 Threshold = 3.0;
    };

    /// <summary>逐特征 z-score 异常检测器。</summary>
    class ZScoreAnomalyDetector final
    {
    private:
        /// <summary>各特征均值。</summary>
        MlDataView::Row mean_;
        /// <summary>各特征标准差（常量列记为 1）。</summary>
        MlDataView::Row deviation_;
        /// <summary>异常阈值。</summary>
        Float64 threshold_ = 3.0;
        /// <summary>特征维度。</summary>
        SizeType dimension_ = 0;
        /// <summary>是否已完成 Fit。</summary>
        bool fitted_ = false;

    public:
        /// <summary>拟合各特征的均值与总体标准差。</summary>
        /// <param name="data">训练数据（标签被忽略）。</param>
        /// <param name="options">参数。</param>
        void Fit(const MlDataView& data, const ZScoreOptions& options = ZScoreOptions())
        {
            const SizeType n = data.Count();
            const SizeType d = data.FeatureCount();
            if (n == 0 || d == 0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("ZScoreAnomalyDetector needs training rows");
            }
            std::vector<Float64> means(d, 0.0);
            std::vector<Float64> variances(d, 0.0);
            for (SizeType r = 0; r < n; ++r)
            {
                for (SizeType c = 0; c < d; ++c) { means[c] += data.At(r, c); }
            }
            for (SizeType c = 0; c < d; ++c) { means[c] /= static_cast<Float64>(n); }
            for (SizeType r = 0; r < n; ++r)
            {
                for (SizeType c = 0; c < d; ++c)
                {
                    const Float64 delta = data.At(r, c) - means[c];
                    variances[c] += delta * delta;
                }
            }
            mean_ = MlDataView::Row();
            deviation_ = MlDataView::Row();
            for (SizeType c = 0; c < d; ++c)
            {
                mean_.Add(means[c]);
                const Float64 deviation = std::sqrt(variances[c] / static_cast<Float64>(n));
                deviation_.Add(deviation < 1e-12 ? 1.0 : deviation);
            }
            threshold_ = options.Threshold;
            dimension_ = d;
            fitted_ = true;
        }

        /// <summary>是否已完成 Fit。</summary>
        /// <returns>已训练时 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept { return fitted_; }

        /// <summary>各特征均值。</summary>
        /// <returns>均值向量。</returns>
        [[nodiscard]] const MlDataView::Row& Mean() const noexcept { return mean_; }

        /// <summary>各特征标准差。</summary>
        /// <returns>标准差向量。</returns>
        [[nodiscard]] const MlDataView::Row& StandardDeviation() const noexcept
        {
            return deviation_;
        }

        /// <summary>当前异常阈值。</summary>
        /// <returns>阈值。</returns>
        [[nodiscard]] Float64 Threshold() const noexcept { return threshold_; }

        /// <summary>异常分数：各特征绝对 z 值的最大值。</summary>
        /// <param name="row">特征向量。</param>
        /// <returns>越大越异常。</returns>
        [[nodiscard]] Float64 Score(const MlDataView::Row& row) const
        {
            MlAnomalyDetail::RequireRow(row, dimension_, fitted_,
                                        "ZScoreAnomalyDetector is not fitted");
            Float64 worst = 0.0;
            for (SizeType c = 0; c < dimension_; ++c)
            {
                const Float64 z = std::fabs((row[c] - mean_[c]) / deviation_[c]);
                if (z > worst) { worst = z; }
            }
            return worst;
        }

        /// <summary>按当前阈值判定 1=异常 / 0=正常。</summary>
        /// <param name="row">特征向量。</param>
        /// <returns>1 或 0。</returns>
        [[nodiscard]] Float64 Predict(const MlDataView::Row& row) const
        {
            return Score(row) > threshold_ ? 1.0 : 0.0;
        }
    };

    /// <summary>LOF 参数。</summary>
    struct LofOptions
    {
        /// <summary>近邻数 k，自动夹到 [1, n-1]。</summary>
        SizeType Neighbors = 5;
    };

    /// <summary>局部离群因子（Local Outlier Factor）检测器。</summary>
    class LocalOutlierFactor final
    {
    private:
        /// <summary>训练样本。</summary>
        Collections::List<MlDataView::Row> rows_;
        /// <summary>每点的 k-距离。</summary>
        std::vector<Float64> kDistance_;
        /// <summary>每点的局部可达密度。</summary>
        std::vector<Float64> density_;
        /// <summary>每个训练点的 LOF。</summary>
        std::vector<Float64> scores_;
        /// <summary>实际近邻数。</summary>
        SizeType neighbors_ = 0;
        /// <summary>特征维度。</summary>
        SizeType dimension_ = 0;
        /// <summary>是否已完成 Fit。</summary>
        bool fitted_ = false;

        /// <summary>取 k 个最近训练点的下标及 k-距离。</summary>
        /// <param name="query">查询点。</param>
        /// <param name="excludeSelf">需要排除的训练点下标，或 SIZE_MAX。</param>
        /// <param name="neighbors">近邻下标输出。</param>
        /// <param name="distance">k-距离输出。</param>
        void FindNeighbors(const MlDataView::Row& query, SizeType excludeSelf,
                           std::vector<SizeType>& neighbors, Float64& distance) const
        {
            std::vector<std::pair<Float64, SizeType>> candidates;
            candidates.reserve(rows_.Count());
            const SizeType rows_Count = rows_.Count();
            for (SizeType i = 0; i < rows_Count; ++i)
            {
                if (i == excludeSelf) { continue; }
                candidates.emplace_back(MlAnomalyDetail::SquaredDistance(query, rows_[i]), i);
            }
            std::sort(candidates.begin(), candidates.end(),
                      [](const std::pair<Float64, SizeType>& a,
                         const std::pair<Float64, SizeType>& b)
                      {
                          return a.first < b.first || (a.first == b.first && a.second < b.second);
                      });
            const SizeType count = std::min(neighbors_, candidates.size());
            neighbors.clear();
            distance = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                neighbors.push_back(candidates[i].second);
                distance = std::max(distance, std::sqrt(candidates[i].first));
            }
        }

        /// <summary>平均可达距离的倒数（局部可达密度）。</summary>
        /// <param name="query">查询点。</param>
        /// <param name="neighbors">近邻下标。</param>
        /// <returns>局部可达密度。</returns>
        [[nodiscard]] Float64 LocalDensity(const MlDataView::Row& query,
                                           const std::vector<SizeType>& neighbors) const
        {
            if (neighbors.empty()) { return 1.0 / 1e-9; }
            Float64 sum = 0.0;
            for (SizeType index : neighbors)
            {
                const Float64 distance = std::sqrt(
                    MlAnomalyDetail::SquaredDistance(query, rows_[index]));
                sum += std::max(kDistance_[index], distance);
            }
            const Float64 average = sum / static_cast<Float64>(neighbors.size());
            return 1.0 / std::max(average, 1e-9);
        }

    public:
        /// <summary>拟合训练集的距离、密度与 LOF。</summary>
        /// <param name="data">训练数据（标签被忽略）。</param>
        /// <param name="options">参数。</param>
        void Fit(const MlDataView& data, const LofOptions& options = LofOptions())
        {
            const SizeType n = data.Count();
            if (n < 2 || data.FeatureCount() == 0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("LocalOutlierFactor needs at least two rows");
            }
            rows_ = Collections::List<MlDataView::Row>();
            for (SizeType r = 0; r < n; ++r) { rows_.Add(data.Features(r)); }
            neighbors_ = options.Neighbors < 1 ? 1 : options.Neighbors;
            if (neighbors_ > n - 1) { neighbors_ = n - 1; }
            dimension_ = data.FeatureCount();

            std::vector<std::vector<Float64>> distances(n, std::vector<Float64>(n, 0.0));
            for (SizeType i = 0; i < n; ++i)
            {
                for (SizeType j = i + 1; j < n; ++j)
                {
                    const Float64 value = std::sqrt(
                        MlAnomalyDetail::SquaredDistance(rows_[i], rows_[j]));
                    distances[i][j] = value;
                    distances[j][i] = value;
                }
            }
            std::vector<std::vector<SizeType>> neighborhood(n);
            kDistance_.assign(n, 0.0);
            for (SizeType i = 0; i < n; ++i)
            {
                std::vector<Float64> sorted;
                sorted.reserve(n - 1);
                for (SizeType j = 0; j < n; ++j)
                {
                    if (j != i) { sorted.push_back(distances[i][j]); }
                }
                std::sort(sorted.begin(), sorted.end());
                kDistance_[i] = sorted[neighbors_ - 1];
                for (SizeType j = 0; j < n; ++j)
                {
                    if (j != i && distances[i][j] <= kDistance_[i] + 1e-12)
                    {
                        neighborhood[i].push_back(j);
                    }
                }
            }
            density_.assign(n, 0.0);
            for (SizeType i = 0; i < n; ++i)
            {
                Float64 sum = 0.0;
                for (SizeType j : neighborhood[i])
                {
                    sum += std::max(kDistance_[j], distances[i][j]);
                }
                const Float64 count = static_cast<Float64>(neighborhood[i].size());
                const Float64 average = count > 0.0 ? sum / count : 1e-9;
                density_[i] = 1.0 / std::max(average, 1e-9);
            }
            scores_.assign(n, 1.0);
            for (SizeType i = 0; i < n; ++i)
            {
                if (neighborhood[i].empty()) { continue; }
                Float64 sum = 0.0;
                for (SizeType j : neighborhood[i]) { sum += density_[j]; }
                scores_[i] = sum / (static_cast<Float64>(neighborhood[i].size()) * density_[i]);
            }
            fitted_ = true;
        }

        /// <summary>是否已完成 Fit。</summary>
        /// <returns>已训练时 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept { return fitted_; }

        /// <summary>实际近邻数。</summary>
        /// <returns>k。</returns>
        [[nodiscard]] SizeType NeighborCount() const noexcept { return neighbors_; }

        /// <summary>训练样本数。</summary>
        /// <returns>样本数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return rows_.Count(); }

        /// <summary>训练集中某点的 LOF。</summary>
        /// <param name="index">样本下标。</param>
        /// <returns>LOF 分数。</returns>
        [[nodiscard]] Float64 TrainingScore(SizeType index) const
        {
            if (!fitted_ || index >= scores_.size())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            return scores_[index];
        }

        /// <summary>训练集 LOF 分数向量。</summary>
        /// <returns>分数向量。</returns>
        [[nodiscard]] MlDataView::Row TrainingScores() const
        {
            MlDataView::Row result;
            const SizeType scores_Size = scores_.size();
            for (SizeType i = 0; i < scores_Size; ++i) { result.Add(scores_[i]); }
            return result;
        }

        /// <summary>新样本相对训练集的 LOF 分数。</summary>
        /// <param name="row">特征向量。</param>
        /// <returns>越大越异常。</returns>
        [[nodiscard]] Float64 Score(const MlDataView::Row& row) const
        {
            MlAnomalyDetail::RequireRow(row, dimension_, fitted_,
                                        "LocalOutlierFactor is not fitted");
            std::vector<SizeType> neighbors;
            Float64 distance = 0.0;
            (void)distance;
            FindNeighbors(row, std::numeric_limits<SizeType>::max(), neighbors, distance);
            Float64 sum = 0.0;
            for (SizeType index : neighbors)
            {
                const Float64 value = std::sqrt(
                    MlAnomalyDetail::SquaredDistance(row, rows_[index]));
                sum += std::max(kDistance_[index], value);
            }
            const Float64 average = neighbors.empty()
                                    ? 1e-9
                                    : sum / static_cast<Float64>(neighbors.size());
            const Float64 queryDensity = 1.0 / std::max(average, 1e-9);
            Float64 neighborDensity = 0.0;
            for (SizeType index : neighbors) { neighborDensity += density_[index]; }
            if (neighbors.empty()) { return 1.0; }
            return neighborDensity / (static_cast<Float64>(neighbors.size()) * queryDensity);
        }

        /// <summary>按阈值判定 1=异常 / 0=正常。</summary>
        /// <param name="row">特征向量。</param>
        /// <param name="threshold">LOF 阈值。</param>
        /// <returns>1 或 0。</returns>
        [[nodiscard]] Float64 Predict(const MlDataView::Row& row,
                                      Float64 threshold = 1.5) const
        {
            return Score(row) > threshold ? 1.0 : 0.0;
        }
    };

    /// <summary>孤立森林参数。</summary>
    struct IsolationForestOptions
    {
        /// <summary>树的数量。</summary>
        SizeType TreeCount = 32;
        /// <summary>每棵树的子采样大小，0 表示全量。</summary>
        SizeType SampleSize = 0;
        /// <summary>最大树深，0 表示 ceil(log2(SampleSize))。</summary>
        SizeType MaxDepth = 0;
        /// <summary>随机种子。</summary>
        UInt32 Seed = 42;
    };

    /// <summary>孤立森林异常检测器。</summary>
    class IsolationForest final
    {
    private:
        /// <summary>孤立树节点。</summary>
        struct Node
        {
            /// <summary>是否叶节点。</summary>
            bool Leaf = true;
            /// <summary>分裂特征。</summary>
            SizeType Feature = 0;
            /// <summary>分裂值。</summary>
            Float64 Split = 0.0;
            /// <summary>左子树根下标。</summary>
            Int64 Left = -1;
            /// <summary>右子树根下标。</summary>
            Int64 Right = -1;
            /// <summary>叶节点样本数。</summary>
            SizeType Size = 0;
            /// <summary>叶节点深度。</summary>
            SizeType Depth = 0;
        };

        /// <summary>所有孤立树。</summary>
        std::vector<std::vector<Node>> forest_;
        /// <summary>子采样大小。</summary>
        SizeType sampleSize_ = 0;
        /// <summary>最大深度。</summary>
        SizeType maxDepth_ = 0;
        /// <summary>特征维度。</summary>
        SizeType dimension_ = 0;
        /// <summary>是否已完成 Fit。</summary>
        bool fitted_ = false;

        /// <summary>二叉搜索树 unsuccessful search 的平均路径长度修正 c(n)。</summary>
        /// <param name="count">样本数。</param>
        /// <returns>平均路径长度。</returns>
        [[nodiscard]] static Float64 AveragePathCorrection(SizeType count) noexcept
        {
            if (count <= 1) { return 0.0; }
            if (count == 2) { return 1.0; }
            const Float64 n = static_cast<Float64>(count);
            return 2.0 * (std::log(n - 1.0) + 0.5772156649015329) -
                   2.0 * (n - 1.0) / n;
        }

        /// <summary>递归构建孤立树。</summary>
        /// <param name="nodes">节点数组。</param>
        /// <param name="data">训练表。</param>
        /// <param name="indices">当前样本。</param>
        /// <param name="depth">当前深度。</param>
        /// <param name="generator">随机数发生器。</param>
        /// <returns>节点下标。</returns>
        Int64 Build(std::vector<Node>& nodes, const MlDataView& data,
                    const std::vector<SizeType>& indices, SizeType depth,
                    std::mt19937& generator)
        {
            Node node;
            node.Size = indices.size();
            node.Depth = depth;
            if (indices.size() <= 1 || depth >= maxDepth_)
            {
                nodes.push_back(node);
                return static_cast<Int64>(nodes.size() - 1);
            }
            std::uniform_int_distribution<SizeType> featurePick(0, dimension_ - 1);
            const SizeType offset = featurePick(generator);
            SizeType feature = 0;
            Float64 minimum = 0.0;
            Float64 maximum = 0.0;
            bool splittable = false;
            for (SizeType attempt = 0; attempt < dimension_; ++attempt)
            {
                const SizeType candidate = (offset + attempt) % dimension_;
                Float64 low = data.At(indices[0], candidate);
                Float64 high = low;
                for (SizeType i = 1; i < indices.size(); ++i)
                {
                    const Float64 value = data.At(indices[i], candidate);
                    if (value < low) { low = value; }
                    if (value > high) { high = value; }
                }
                if (high > low)
                {
                    feature = candidate;
                    minimum = low;
                    maximum = high;
                    splittable = true;
                    break;
                }
            }
            if (!splittable)
            {
                nodes.push_back(node);
                return static_cast<Int64>(nodes.size() - 1);
            }
            std::uniform_real_distribution<Float64> splitPick(minimum, maximum);
            const Float64 split = splitPick(generator);
            std::vector<SizeType> left;
            std::vector<SizeType> right;
            for (SizeType index : indices)
            {
                if (data.At(index, feature) <= split) { left.push_back(index); }
                else { right.push_back(index); }
            }
            if (left.empty() || right.empty())
            {
                nodes.push_back(node);
                return static_cast<Int64>(nodes.size() - 1);
            }
            node.Leaf = false;
            node.Feature = feature;
            node.Split = split;
            const Int64 self = static_cast<Int64>(nodes.size());
            nodes.push_back(node);
            const Int64 leftChild = Build(nodes, data, left, depth + 1, generator);
            const Int64 rightChild = Build(nodes, data, right, depth + 1, generator);
            nodes[static_cast<SizeType>(self)].Left = leftChild;
            nodes[static_cast<SizeType>(self)].Right = rightChild;
            return self;
        }

        /// <summary>单棵树从根走到叶的路径长度。</summary>
        /// <param name="nodes">节点数组。</param>
        /// <param name="row">样本。</param>
        /// <param name="index">当前节点下标。</param>
        /// <returns>路径长度（含 c(n) 修正）。</returns>
        [[nodiscard]] static Float64 PathLength(const std::vector<Node>& nodes,
                                                const MlDataView::Row& row,
                                                SizeType index)
        {
            const Node& node = nodes[index];
            if (node.Leaf)
            {
                return static_cast<Float64>(node.Depth) +
                       AveragePathCorrection(node.Size);
            }
            const SizeType next = row[node.Feature] <= node.Split
                                  ? static_cast<SizeType>(node.Left)
                                  : static_cast<SizeType>(node.Right);
            return PathLength(nodes, row, next);
        }

    public:
        /// <summary>训练孤立森林。</summary>
        /// <param name="data">训练数据（标签被忽略）。</param>
        /// <param name="options">参数。</param>
        void Fit(const MlDataView& data,
                 const IsolationForestOptions& options = IsolationForestOptions())
        {
            const SizeType n = data.Count();
            const SizeType d = data.FeatureCount();
            if (n == 0 || d == 0 || options.TreeCount == 0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("IsolationForest needs training rows");
            }
            sampleSize_ = options.SampleSize == 0 ? n : std::min(options.SampleSize, n);
            if (sampleSize_ < 1) { sampleSize_ = 1; }
            if (options.MaxDepth > 0)
            {
                maxDepth_ = options.MaxDepth;
            }
            else
            {
                maxDepth_ = 0;
                SizeType capacity = 1;
                while (capacity < sampleSize_ && maxDepth_ < 64)
                {
                    capacity *= 2;
                    ++maxDepth_;
                }
            }
            dimension_ = d;
            std::mt19937 generator(options.Seed);
            std::uniform_int_distribution<SizeType> samplePick(0, n - 1);
            forest_.clear();
            for (SizeType t = 0; t < options.TreeCount; ++t)
            {
                std::vector<SizeType> sample(sampleSize_);
                for (SizeType i = 0; i < sampleSize_; ++i)
                {
                    sample[i] = samplePick(generator);
                }
                std::vector<Node> nodes;
                nodes.reserve(sampleSize_ * 2 + 1);
                (void)Build(nodes, data, sample, 0, generator);
                forest_.push_back(nodes);
            }
            fitted_ = true;
        }

        /// <summary>是否已完成 Fit。</summary>
        /// <returns>已训练时 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept { return fitted_; }

        /// <summary>树的数量。</summary>
        /// <returns>树数。</returns>
        [[nodiscard]] SizeType TreeCount() const noexcept { return forest_.size(); }

        /// <summary>子采样大小。</summary>
        /// <returns>每棵树的样本数。</returns>
        [[nodiscard]] SizeType SampleSize() const noexcept { return sampleSize_; }

        /// <summary>森林平均路径长度。</summary>
        /// <param name="row">特征向量。</param>
        /// <returns>平均路径长度。</returns>
        [[nodiscard]] Float64 AveragePathLength(const MlDataView::Row& row) const
        {
            MlAnomalyDetail::RequireRow(row, dimension_, fitted_,
                                        "IsolationForest is not fitted");
            Float64 sum = 0.0;
            const SizeType forest_Size = forest_.size();
            for (SizeType t = 0; t < forest_Size; ++t)
            {
                sum += PathLength(forest_[t], row, 0);
            }
            return sum / static_cast<Float64>(forest_.size());
        }

        /// <summary>异常分数 2^(-E[h] / c(psi))，越接近 1 越异常。</summary>
        /// <param name="row">特征向量。</param>
        /// <returns>(0,1) 分数。</returns>
        [[nodiscard]] Float64 Score(const MlDataView::Row& row) const
        {
            const Float64 correction = AveragePathCorrection(sampleSize_);
            if (correction <= 0.0) { return 0.5; }
            return std::pow(2.0, -AveragePathLength(row) / correction);
        }

        /// <summary>按阈值判定 1=异常 / 0=正常。</summary>
        /// <param name="row">特征向量。</param>
        /// <param name="threshold">异常分数阈值。</param>
        /// <returns>1 或 0。</returns>
        [[nodiscard]] Float64 Predict(const MlDataView::Row& row,
                                      Float64 threshold = 0.6) const
        {
            return Score(row) >= threshold ? 1.0 : 0.0;
        }
    };
}
