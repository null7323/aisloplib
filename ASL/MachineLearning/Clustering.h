#pragma once

// ============================================================================
//  ASL/MachineLearning/Clustering.h
//  KMeansModel —— K 均值聚类（对应 ML.NET 的 KMeans trainer）
//
//  实现要点
//  --------------------------------------------------------------------------
//    * 默认 KMeans++ 初始化：按到已有中心的距离平方加权采样，显著减少
//      陷入局部最优的概率；所有随机都来自可注入 seed 的 mt19937，结果可复现。
//    * 空簇处理：把「离自己中心最远的样本」作为新中心，避免除零；
//      中心不再变化即提前收敛。
//    * Fit 保存每个训练样本的簇编号与最终 inertia（簇内平方和），
//      Predict 用最近中心给新样本分配簇。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "MlDataView.h"

#include <cmath>
#include <random>
#include <vector>

namespace ASL::MachineLearning
{
    /// <summary>KMeans 训练参数。</summary>
    struct KMeansOptions
    {
        /// <summary>簇数（会被夹到 [1, 样本数]）。</summary>
        SizeType ClusterCount = 3;
        /// <summary>最大迭代轮数。</summary>
        SizeType MaxIterations = 100;
        /// <summary>随机种子。</summary>
        UInt32 Seed = 42;
        /// <summary>为 true 用 KMeans++ 初始化，否则均匀随机挑样本。</summary>
        bool UseKMeansPlusPlus = true;
    };

    /// <summary>K 均值聚类模型。</summary>
    class KMeansModel final
    {
    private:
        /// <summary>簇中心。</summary>
        Collections::List<MlDataView::Row> centroids_;
        /// <summary>每个训练样本的簇编号。</summary>
        Collections::List<SizeType> labels_;
        /// <summary>簇内平方和。</summary>
        Float64 inertia_ = 0.0;
        /// <summary>实际迭代轮数。</summary>
        SizeType iterations_ = 0;

        /// <summary>平方欧氏距离。</summary>
        /// <param name="first">第一个向量。</param>
        /// <param name="second">第二个向量。</param>
        /// <returns>距离平方。</returns>
        [[nodiscard]] static Float64 SquaredDistance(const std::vector<Float64>& first,
                                                     const std::vector<Float64>& second) noexcept
        {
            Float64 sum = 0.0;
            const SizeType firstSize = first.size();
            for (SizeType i = 0; i < firstSize; ++i)
            {
                const Float64 delta = first[i] - second[i];
                sum += delta * delta;
            }
            return sum;
        }

        /// <summary>找最近中心。</summary>
        /// <param name="point">样本。</param>
        /// <returns>簇编号。</returns>
        [[nodiscard]] SizeType Nearest(const std::vector<Float64>& point) const
        {
            SizeType best = 0;
            Float64 bestDistance = SquaredDistance(point, ToVector(centroids_[0]));
            for (SizeType k = 1; k < centroids_.Count(); ++k)
            {
                const Float64 distance = SquaredDistance(point, ToVector(centroids_[k]));
                if (distance < bestDistance) { bestDistance = distance; best = k; }
            }
            return best;
        }

        /// <summary>List → vector（数值内循环用）。</summary>
        /// <param name="row">行。</param>
        /// <returns>向量。</returns>
        [[nodiscard]] static std::vector<Float64> ToVector(const MlDataView::Row& row)
        {
            std::vector<Float64> result;
            result.reserve(row.Count());
            for (SizeType i = 0; i < row.Count(); ++i) { result.push_back(row[i]); }
            return result;
        }

    public:
        /// <summary>训练 KMeans。</summary>
        /// <param name="data">数据表（标签被忽略）。</param>
        /// <param name="options">训练参数。</param>
        void Fit(const MlDataView& data, const KMeansOptions& options = KMeansOptions())
        {
            const SizeType rows = data.Count();
            const SizeType columns = data.FeatureCount();
            if (rows == 0 || columns == 0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("KMeansModel needs training rows");
            }
            SizeType clusters = options.ClusterCount < 1 ? 1 : options.ClusterCount;
            if (clusters > rows) { clusters = rows; }

            std::vector<std::vector<Float64>> points(rows);
            for (SizeType r = 0; r < rows; ++r) { points[r] = ToVector(data.Features(r)); }

            std::mt19937 generator(options.Seed);
            std::vector<std::vector<Float64>> centers;
            std::uniform_int_distribution<SizeType> pickIndex(0, rows - 1);
            centers.push_back(points[pickIndex(generator)]);
            if (options.UseKMeansPlusPlus)
            {
                while (centers.size() < clusters)
                {
                    std::vector<Float64> weights(rows, 0.0);
                    Float64 total = 0.0;
                    for (SizeType r = 0; r < rows; ++r)
                    {
                        Float64 nearest = SquaredDistance(points[r], centers[0]);
                        for (SizeType k = 1; k < centers.size(); ++k)
                        {
                            const Float64 distance = SquaredDistance(points[r], centers[k]);
                            if (distance < nearest) { nearest = distance; }
                        }
                        weights[r] = nearest;
                        total += nearest;
                    }
                    if (total <= 0.0)
                    {
                        centers.push_back(points[pickIndex(generator)]);
                        continue;
                    }
                    std::uniform_real_distribution<Float64> pickValue(0.0, total);
                    Float64 target = pickValue(generator);
                    SizeType chosen = rows - 1;
                    for (SizeType r = 0; r < rows; ++r)
                    {
                        target -= weights[r];
                        if (target <= 0.0) { chosen = r; break; }
                    }
                    centers.push_back(points[chosen]);
                }
            }
            else
            {
                while (centers.size() < clusters) { centers.push_back(points[pickIndex(generator)]); }
            }

            std::vector<SizeType> assignment(rows, 0);
            iterations_ = 0;
            for (SizeType iteration = 0; iteration < options.MaxIterations; ++iteration)
            {
                iterations_ = iteration + 1;
                for (SizeType r = 0; r < rows; ++r)
                {
                    SizeType best = 0;
                    Float64 bestDistance = SquaredDistance(points[r], centers[0]);
                    for (SizeType k = 1; k < clusters; ++k)
                    {
                        const Float64 distance = SquaredDistance(points[r], centers[k]);
                        if (distance < bestDistance) { bestDistance = distance; best = k; }
                    }
                    assignment[r] = best;
                }
                std::vector<std::vector<Float64>> updated(clusters, std::vector<Float64>(columns, 0.0));
                std::vector<SizeType> counts(clusters, 0);
                for (SizeType r = 0; r < rows; ++r)
                {
                    ++counts[assignment[r]];
                    for (SizeType c = 0; c < columns; ++c) { updated[assignment[r]][c] += points[r][c]; }
                }
                for (SizeType k = 0; k < clusters; ++k)
                {
                    if (counts[k] == 0)
                    {
                        // 空簇：换到离自己中心最远的样本上
                        Float64 farthest = -1.0;
                        SizeType farthestIndex = 0;
                        for (SizeType r = 0; r < rows; ++r)
                        {
                            const Float64 distance = SquaredDistance(points[r], centers[k]);
                            if (distance > farthest) { farthest = distance; farthestIndex = r; }
                        }
                        updated[k] = points[farthestIndex];
                    }
                    else
                    {
                        for (SizeType c = 0; c < columns; ++c)
                        {
                            updated[k][c] /= static_cast<Float64>(counts[k]);
                        }
                    }
                }
                Float64 movement = 0.0;
                for (SizeType k = 0; k < clusters; ++k)
                {
                    movement += SquaredDistance(centers[k], updated[k]);
                }
                centers = updated;
                if (movement < 1e-18) { break; }
            }

            centroids_ = Collections::List<MlDataView::Row>();
            for (SizeType k = 0; k < clusters; ++k)
            {
                MlDataView::Row center;
                for (SizeType c = 0; c < columns; ++c) { center.Add(centers[k][c]); }
                centroids_.Add(center);
            }
            labels_ = Collections::List<SizeType>();
            inertia_ = 0.0;
            for (SizeType r = 0; r < rows; ++r)
            {
                const SizeType best = Nearest(points[r]);
                labels_.Add(best);
                inertia_ += SquaredDistance(points[r], ToVector(centroids_[best]));
            }
        }

        /// <summary>簇数。</summary>
        /// <returns>簇数。</returns>
        [[nodiscard]] SizeType ClusterCount() const noexcept { return centroids_.Count(); }

        /// <summary>簇中心。</summary>
        /// <returns>中心列表。</returns>
        [[nodiscard]] const Collections::List<MlDataView::Row>& Centroids() const noexcept { return centroids_; }

        /// <summary>训练样本的簇编号。</summary>
        /// <returns>编号列表。</returns>
        [[nodiscard]] const Collections::List<SizeType>& Labels() const noexcept { return labels_; }

        /// <summary>簇内平方和。</summary>
        /// <returns>inertia。</returns>
        [[nodiscard]] Float64 Inertia() const noexcept { return inertia_; }

        /// <summary>实际迭代轮数。</summary>
        /// <returns>轮数。</returns>
        [[nodiscard]] SizeType Iterations() const noexcept { return iterations_; }

        /// <summary>为新样本分配最近簇。</summary>
        /// <param name="row">特征向量。</param>
        /// <returns>簇编号。</returns>
        [[nodiscard]] SizeType Predict(const MlDataView::Row& row) const
        {
            if (centroids_.IsEmpty())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("KMeansModel is not fitted");
            }
            return Nearest(ToVector(row));
        }
    };
}
