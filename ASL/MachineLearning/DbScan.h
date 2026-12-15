#pragma once

// ============================================================================
//  ASL/MachineLearning/DbScan.h
//  DBSCAN 密度聚类：基于邻域的簇发现，不需要预先指定簇数
//
//  与 KMeans 的分工
//  --------------------------------------------------------------------------
//    * KMeans（Clustering.h）：簇数已知、簇大致球形、每个点必属一簇；
//    * DBSCAN（本文件）：簇数未知、簇形状任意，且能识别**离群点**
//      （不属于任何簇的噪声）。参数只有 eps（邻域半径）与 minPoints
//      （核心点的最小邻域样本数，含自身）。
//
//  算法
//  --------------------------------------------------------------------------
//    1. 对每个未访问样本 p，收集 eps 邻域内的样本数；
//    2. 邻域样本数 >= minPoints → p 是核心点，新建簇并扩展：
//       邻域内每个样本加入簇；若它也是核心点，继续扩展（广度优先）；
//    3. 邻域不足的样本标记为噪声；后续若被某核心点的邻域覆盖，
//       改判为该簇的边界点（不再是噪声）。
//
//  约定
//  --------------------------------------------------------------------------
//    * 距离用欧氏距离的平方比较（避免每对样本都开方），结果一致；
//    * 标签：簇编号 0..ClusterCount-1，噪声 = NoiseLabel（SizeType 最大值）；
//    * 暴力邻域搜索 O(n²)，适合中小规模（万级）；更大规模请先降维。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "MlDataView.h"

#include <cmath>
#include <vector>

namespace ASL::MachineLearning
{
    /// <summary>DBSCAN 参数。</summary>
    struct DbScanOptions
    {
        /// <summary>邻域半径（欧氏距离）。</summary>
        Float64 Epsilon = 1.0;
        /// <summary>核心点阈值（邻域内样本数下限，**含自身**）。</summary>
        SizeType MinPoints = 5;
    };

    /// <summary>DBSCAN 聚类模型。</summary>
    class DbScanModel final
    {
    public:
        /// <summary>噪声标签（不在任何簇中的样本）。</summary>
        static constexpr SizeType NoiseLabel = static_cast<SizeType>(-1);

        /// <summary>构造空模型（Fit 后可用）。</summary>
        DbScanModel() = default;

        /// <summary>执行 DBSCAN 聚类。</summary>
        /// <param name="data">样本表。</param>
        /// <param name="options">参数（Epsilon / MinPoints）。</param>
        void Fit(const MlDataView& data,
                 const DbScanOptions& options = DbScanOptions())
        {
            const SizeType rows = data.Count();
            labels_.Clear();
            clusterCount_ = 0;
            coreCount_ = 0;
            if (rows == 0)
            {
                return;
            }
            const Float64 epsSquared =
                options.Epsilon * options.Epsilon;
            if (epsSquared <= 0.0)
            {
                return;
            }

            // 预计算平方距离矩阵（n² 内存；万级样本约 800MB 上限的保护：
            // 超过 2 万行退化为按需计算，不缓存）
            const bool cacheDistances = rows <= 20000u;
            std::vector<Float64> distanceCache;
            if (cacheDistances)
            {
                distanceCache.assign(static_cast<SizeType>(rows * rows), 0.0);
                for (SizeType i = 0; i < rows; ++i)
                {
                    for (SizeType j = i + 1; j < rows; ++j)
                    {
                        Float64 sum = 0.0;
                        for (SizeType column = 0; column < data.FeatureCount(); ++column)
                        {
                            const Float64 difference =
                                data.At(i, column) - data.At(j, column);
                            sum += difference * difference;
                        }
                        distanceCache[i * rows + j] = sum;
                        distanceCache[j * rows + i] = sum;
                    }
                }
            }
            const auto squaredDistance = [&](SizeType i, SizeType j) -> Float64
            {
                if (i == j) { return 0.0; }
                if (cacheDistances)
                {
                    return distanceCache[i * rows + j];
                }
                Float64 sum = 0.0;
                for (SizeType column = 0; column < data.FeatureCount(); ++column)
                {
                    const Float64 difference =
                        data.At(i, column) - data.At(j, column);
                    sum += difference * difference;
                }
                return sum;
            };
            const auto collectNeighborhood = [&](SizeType seed,
                                                 Collections::List<SizeType>& neighbors)
            {
                neighbors.Clear();
                for (SizeType j = 0; j < rows; ++j)
                {
                    if (squaredDistance(seed, j) <= epsSquared)
                    {
                        neighbors.Add(j);
                    }
                }
            };

            labels_.Resize(rows);
            for (SizeType i = 0; i < rows; ++i)
            {
                labels_[i] = NoiseLabel;
            }
            std::vector<bool> visited(rows, false);

            Collections::List<SizeType> neighborhood;
            Collections::List<SizeType> seedNeighbors;
            for (SizeType seed = 0; seed < rows; ++seed)
            {
                if (visited[seed])
                {
                    continue;
                }
                visited[seed] = true;
                collectNeighborhood(seed, neighborhood);
                if (neighborhood.Count() < options.MinPoints)
                {
                    continue;   // 暂记为噪声；被后续核心点覆盖时改判
                }
                // 新簇：广度优先扩展
                const SizeType cluster = clusterCount_;
                ++clusterCount_;
                labels_[seed] = cluster;
                ++coreCount_;
                Collections::List<SizeType> queue;
                for (SizeType i = 0; i < neighborhood.Count(); ++i)
                {
                    queue.Add(neighborhood[i]);
                }
                for (SizeType head = 0; head < queue.Count(); ++head)
                {
                    const SizeType member = queue[head];
                    // 只把噪声改判为本簇的边界点；已属于其他簇的点保持不变
                    // （DBSCAN 语义：先到先得，簇间不重判）
                    if (labels_[member] == NoiseLabel)
                    {
                        labels_[member] = cluster;
                    }
                    if (visited[member])
                    {
                        continue;
                    }
                    visited[member] = true;
                    collectNeighborhood(member, seedNeighbors);
                    if (seedNeighbors.Count() >= options.MinPoints)
                    {
                        // member 也是核心点：继续扩展
                        ++coreCount_;
                        labels_[member] = cluster;
                        for (SizeType i = 0; i < seedNeighbors.Count(); ++i)
                        {
                            const SizeType candidate = seedNeighbors[i];
                            if (labels_[candidate] == NoiseLabel)
                            {
                                labels_[candidate] = cluster;
                            }
                            if (visited[candidate] == false)
                            {
                                queue.Add(candidate);
                            }
                        }
                    }
                }
            }
        }

        /// <summary>每个样本的簇编号（噪声 = NoiseLabel）。</summary>
        /// <returns>标签列表。</returns>
        [[nodiscard]] const Collections::List<SizeType>& Labels() const noexcept
        {
            return labels_;
        }

        /// <summary>发现的簇数。</summary>
        /// <returns>簇数。</returns>
        [[nodiscard]] SizeType ClusterCount() const noexcept
        {
            return clusterCount_;
        }

        /// <summary>核心点数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType CoreCount() const noexcept
        {
            return coreCount_;
        }

        /// <summary>样本是否为噪声（不属于任何簇）。</summary>
        /// <param name="row">样本行号。</param>
        /// <returns>是噪声返回 true。</returns>
        [[nodiscard]] bool IsNoise(SizeType row) const
        {
            return row < labels_.Count() && labels_[row] == NoiseLabel;
        }

    private:
        /// <summary>字段 <c>labels_</c>（每个样本的簇编号 / NoiseLabel）。</summary>
        Collections::List<SizeType> labels_;
        /// <summary>保存 <c>clusterCount_</c> 的状态；类型与取值范围见声明。</summary>
        SizeType clusterCount_ = 0;
        /// <summary>保存 <c>coreCount_</c> 的状态；类型与取值范围见声明。</summary>
        SizeType coreCount_ = 0;
    };
}  // namespace ASL::MachineLearning
