#pragma once

// ============================================================================
//  ASL/MachineLearning/SpectralClustering.h
//  SpectralClusteringModel —— 谱聚类（Ng-Jordan-Weiss 归一化谱聚类）
//
//  实现要点
//  --------------------------------------------------------------------------
//    * 流程：RBF 亲和矩阵 W → 归一化拉普拉斯 L_sym = I - D^{-1/2} W D^{-1/2}
//      → 取最小的 k 个特征向量构成嵌入 → 按行归一化 → 在嵌入空间跑 KMeans。
//    * 与 KMeans 的区别：KMeans 只能切凸簇（按到中心的欧氏距离），
//      谱聚类先把数据映射到拉普拉斯特征空间，连通结构（环形、月牙形等
//      非凸簇）在嵌入空间里变得线性可分。
//    * 特征分解用循环 Jacobi 旋转（对称阵全谱 + 特征向量，O(n³)/扫）：
//      MachineLearning 门类刻意不依赖 Mathematics 门类（保持独立可用），
//      因此在此自含一份对称 Jacobi 实现，而不是引用
//      Mathematics::MatrixDecomposition 的 JacobiEigen。
//    * Predict 的样本外扩展：新样本对训练样本的 RBF 亲和向量做加权平均
//      得到嵌入点，再取最近中心。对训练分布外很远的样本，亲和全为 0
//      附近、嵌入退化为原点附近——调用方应检查亲和和质量。
//
//  数据类型约定
//  --------------------------------------------------------------------------
//    特征与标签都用 Float64；簇编号 0..k-1；随机仅用于 KMeans 初始化，
//    接受 seed，结果可复现。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "Clustering.h"
#include "MlDataView.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace ASL::MachineLearning
{
    /// <summary>谱聚类训练参数。</summary>
    struct SpectralClusteringOptions
    {
        /// <summary>簇数（会被夹到 [1, 样本数]）。</summary>
        SizeType ClusterCount = 2;
        /// <summary>RBF 亲和的缩放系数：W_ij = exp(-gamma * ‖x_i - x_j‖²)。
        /// gamma 越大亲和衰减越快、图越稀疏；应按数据尺度调节。</summary>
        Float64 Gamma = 1.0;
        /// <summary>KMeans（嵌入空间）最大迭代轮数。</summary>
        SizeType KMeansIterations = 100;
        /// <summary>KMeans 随机种子。</summary>
        UInt32 Seed = 42;
        /// <summary>Jacobi 特征分解最大扫描次数。</summary>
        SizeType JacobiMaxSweeps = 100;
    };

    /// <summary>谱聚类模型。</summary>
    class SpectralClusteringModel final
    {
    private:
        /// <summary>每个训练样本的簇编号。</summary>
        Collections::List<SizeType> labels_;
        /// <summary>拉普拉斯特征值（升序）。</summary>
        Collections::List<Float64> eigenValues_;
        /// <summary>嵌入空间的 KMeans 模型（Predict 用）。</summary>
        KMeansModel embeddingKMeans_;
        /// <summary>训练样本副本（Predict 的亲和计算用）。</summary>
        std::vector<std::vector<Float64>> trainingRows_;
        /// <summary>RBF 亲和缩放系数。</summary>
        Float64 gamma_ = 1.0;
        /// <summary>训练特征数（Predict 的维度校验用）。</summary>
        SizeType trainingFeatureCount_ = 0;
        SizeType clusterCount_ = 0;

        /// <summary>平方欧氏距离。</summary>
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

        /// <summary>
        /// 对称矩阵循环 Jacobi 特征分解：把 A 旋转成对角阵，累计旋转得特征向量。
        /// </summary>
        /// <param name="a">输入对称矩阵（会被就地旋转成对角阵）。</param>
        /// <param name="v">输出正交特征向量矩阵（列对应特征值）。</param>
        /// <param name="n">阶数。</param>
        /// <param name="maxSweeps">最大扫描次数。</param>
        /// <returns>是否在扫描上限内收敛（对角外元素范数足够小）。</returns>
        static bool JacobiEigenSymmetric(std::vector<std::vector<Float64>>& a,
                                         std::vector<std::vector<Float64>>& v,
                                         SizeType n, SizeType maxSweeps)
        {
            v.assign(n, std::vector<Float64>(n, 0.0));
            for (SizeType i = 0; i < n; ++i) { v[i][i] = 1.0; }
            if (n <= 1) { return true; }

            // 收敛阈值为相对量：跳过旋转的残差（|apq|<1e-15）会随 n(n-1)/2
            // 积累，绝对阈值 1e-24 在大样本（n≳1400）时永不满足
            const Float64 frobeniusNormSquared = [&]() {
                Float64 sum = 0.0;
                for (SizeType i = 0; i < n; ++i)
                {
                    for (SizeType j = 0; j < n; ++j)
                    {
                        sum += a[i][j] * a[i][j];
                    }
                }
                return sum;
            }();
            const Float64 offDiagonalTolerance =
                1e-24 * std::max(frobeniusNormSquared, 1.0);

            for (SizeType sweep = 0; sweep < maxSweeps; ++sweep)
            {
                // 收敛判定：对角线外元素平方和（相对量）
                Float64 offDiagonal = 0.0;
                for (SizeType i = 0; i + 1 < n; ++i)
                {
                    for (SizeType j = i + 1; j < n; ++j)
                    {
                        offDiagonal += a[i][j] * a[i][j];
                    }
                }
                if (offDiagonal < offDiagonalTolerance)
                {
                    return true;
                }
                for (SizeType p = 0; p + 1 < n; ++p)
                {
                    for (SizeType q = p + 1; q < n; ++q)
                    {
                        if (std::fabs(a[p][q]) < 1e-15)
                        {
                            continue;
                        }
                        // 经典 Jacobi 旋转角：tan(2θ) = 2apq / (app - aqq)
                        const Float64 theta = (a[q][q] - a[p][p]) / (2.0 * a[p][q]);
                        const Float64 sign = theta >= 0.0 ? 1.0 : -1.0;
                        const Float64 tangent = sign /
                            (std::fabs(theta) + std::sqrt(theta * theta + 1.0));
                        const Float64 cosine = 1.0 / std::sqrt(tangent * tangent + 1.0);
                        const Float64 sine = tangent * cosine;
                        // 行/列 p、q 的旋转（A ← Jᵀ A J）
                        for (SizeType i = 0; i < n; ++i)
                        {
                            const Float64 aip = a[i][p];
                            const Float64 aiq = a[i][q];
                            a[i][p] = cosine * aip - sine * aiq;
                            a[i][q] = sine * aip + cosine * aiq;
                        }
                        for (SizeType i = 0; i < n; ++i)
                        {
                            const Float64 api = a[p][i];
                            const Float64 aqi = a[q][i];
                            a[p][i] = cosine * api - sine * aqi;
                            a[q][i] = sine * api + cosine * aqi;
                        }
                        // 同步旋转特征向量
                        for (SizeType i = 0; i < n; ++i)
                        {
                            const Float64 vip = v[i][p];
                            const Float64 viq = v[i][q];
                            v[i][p] = cosine * vip - sine * viq;
                            v[i][q] = sine * vip + cosine * viq;
                        }
                    }
                }
            }
            return false;
        }

    public:
        /// <summary>训练谱聚类。</summary>
        /// <param name="data">数据表（标签被忽略）。</param>
        /// <param name="options">训练参数。</param>
        void Fit(const MlDataView& data, const SpectralClusteringOptions& options = SpectralClusteringOptions())
        {
            const SizeType rows = data.Count();
            const SizeType columns = data.FeatureCount();
            if (rows == 0 || columns == 0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("SpectralClusteringModel needs training rows");
            }
            SizeType clusters = options.ClusterCount < 1 ? 1 : options.ClusterCount;
            if (clusters > rows) { clusters = rows; }
            if (!(options.Gamma > 0.0))
            {
                Runtime::ThrowHelpers::ThrowArgument("Gamma must be positive.", "options.Gamma");
            }
            if (!(options.JacobiMaxSweeps > 0))
            {
                Runtime::ThrowHelpers::ThrowArgument("JacobiMaxSweeps must be positive.", "options.JacobiMaxSweeps");
            }

            gamma_ = options.Gamma;
            trainingFeatureCount_ = columns;
            clusterCount_ = clusters;
            trainingRows_.assign(rows, std::vector<Float64>());
            for (SizeType r = 0; r < rows; ++r)
            {
                const auto& featureRow = data.Features(r);
                trainingRows_[r].reserve(columns);
                for (SizeType c = 0; c < columns; ++c)
                {
                    trainingRows_[r].push_back(featureRow[c]);
                }
            }

            // RBF 亲和矩阵（对角置 0，标准 NJW 约定）
            std::vector<std::vector<Float64>> laplacian(rows, std::vector<Float64>(rows, 0.0));
            std::vector<Float64> degree(rows, 0.0);
            for (SizeType i = 0; i < rows; ++i)
            {
                for (SizeType j = i + 1; j < rows; ++j)
                {
                    const Float64 affinity =
                        std::exp(-gamma_ * SquaredDistance(trainingRows_[i], trainingRows_[j]));
                    laplacian[i][j] = -affinity;
                    laplacian[j][i] = -affinity;
                    degree[i] += affinity;
                    degree[j] += affinity;
                }
            }
            // L_sym = I - D^{-1/2} W D^{-1/2}。laplacian 里已存 -W（对角 0），
            // 乘 s_i·s_j 后非对角直接是 -w_ij·s_i·s_j，对角补 1。
            for (SizeType i = 0; i < rows; ++i)
            {
                const Float64 scale = 1.0 / std::sqrt(std::max(degree[i], 1e-300));
                for (SizeType j = 0; j < rows; ++j)
                {
                    const Float64 scaleJ = 1.0 / std::sqrt(std::max(degree[j], 1e-300));
                    laplacian[i][j] = laplacian[i][j] * scale * scaleJ;
                }
                laplacian[i][i] += 1.0;
            }

            // Jacobi 特征分解 → 升序取前 k 个特征向量
            std::vector<std::vector<Float64>> vectors;
            if (!JacobiEigenSymmetric(laplacian, vectors, rows, options.JacobiMaxSweeps))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(
                    "SpectralClusteringModel Jacobi eigendecomposition did not converge");
            }
            std::vector<SizeType> order(rows);
            for (SizeType i = 0; i < rows; ++i) { order[i] = i; }
            std::sort(order.begin(), order.end(),
                      [&laplacian](SizeType left, SizeType right)
                      { return laplacian[left][left] < laplacian[right][right]; });
            eigenValues_ = Collections::List<Float64>();
            for (SizeType i = 0; i < rows; ++i) { eigenValues_.Add(laplacian[order[i]][order[i]]); }

            // 嵌入：前 k 个特征向量为列 → 按行归一化（NJW）
            MlDataView embedding;
            for (SizeType r = 0; r < rows; ++r)
            {
                MlDataView::Row embeddedRow;
                Float64 normSquared = 0.0;
                for (SizeType k = 0; k < clusters; ++k)
                {
                    normSquared += vectors[r][order[k]] * vectors[r][order[k]];
                }
                const Float64 norm = std::sqrt(std::max(normSquared, 1e-300));
                for (SizeType k = 0; k < clusters; ++k)
                {
                    embeddedRow.Add(vectors[r][order[k]] / norm);
                }
                embedding.Add(embeddedRow, 0.0);
            }

            // 嵌入空间 KMeans（复用已验证实现）
            KMeansOptions kmeansOptions;
            kmeansOptions.ClusterCount = clusters;
            kmeansOptions.MaxIterations = options.KMeansIterations;
            kmeansOptions.Seed = options.Seed;
            kmeansOptions.UseKMeansPlusPlus = true;
            embeddingKMeans_.Fit(embedding, kmeansOptions);

            labels_ = Collections::List<SizeType>();
            for (SizeType r = 0; r < rows; ++r) { labels_.Add(embeddingKMeans_.Labels()[r]); }
        }

        /// <summary>簇数。</summary>
        [[nodiscard]] SizeType ClusterCount() const noexcept { return clusterCount_; }

        /// <summary>训练样本的簇编号（0..k-1）。</summary>
        [[nodiscard]] const Collections::List<SizeType>& Labels() const noexcept { return labels_; }

        /// <summary>归一化拉普拉斯的特征值（升序，长度 = 样本数）。</summary>
        /// <remarks>谱聚类质量诊断：最小的 k 个特征值应明显小于其余
        /// （谱隙越大簇结构越清晰）；λ₁ 应接近 0（图连通时必为 0）。</remarks>
        [[nodiscard]] const Collections::List<Float64>& EigenValues() const noexcept { return eigenValues_; }

        /// <summary>为新样本分配簇（样本外扩展）。</summary>
        /// <param name="row">特征向量。</param>
        /// <returns>簇编号。</returns>
        /// <remarks>采用最近亲和策略：取 RBF 亲和最大的训练样本的簇编号
        /// （亲和即 RBF 核权重，与核方法的最近邻语义一致）。远离训练分布的
        /// 样本亲和趋近 0，但最近邻的相对大小仍有意义；若需要更稳健的
        /// 样本外扩展，应把新样本并入数据后重新 Fit。</remarks>
        [[nodiscard]] SizeType Predict(const MlDataView::Row& row) const
        {
            if (clusterCount_ == 0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("SpectralClusteringModel is not fitted");
            }
            // 维度校验：训练特征数与查询维度不一致时 SquaredDistance 会
            // 以 query 长度循环索引训练行（裸下标）→ 堆越界读
            if (row.Count() != trainingFeatureCount_)
            {
                Runtime::ThrowHelpers::ThrowArgument(
                    "SpectralClusteringModel feature dimension mismatch",
                    "row");
            }
            const SizeType rows = static_cast<SizeType>(trainingRows_.size());
            std::vector<Float64> query(row.Count());
            const SizeType rowCount = row.Count();
            for (SizeType c = 0; c < rowCount; ++c) { query[c] = row[c]; }

            SizeType best = 0;
            Float64 bestAffinity = -1.0;
            for (SizeType r = 0; r < rows; ++r)
            {
                const Float64 affinity =
                    std::exp(-gamma_ * SquaredDistance(query, trainingRows_[r]));
                if (affinity > bestAffinity) { bestAffinity = affinity; best = r; }
            }
            return labels_[best];
        }
    };
}
