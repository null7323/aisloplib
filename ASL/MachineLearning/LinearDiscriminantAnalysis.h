#pragma once

// ============================================================================
//  ASL/MachineLearning/LinearDiscriminantAnalysis.h
//  LinearDiscriminantAnalysisModel —— Fisher 线性判别分析（Fisher 1936）
//
//  依据
//  --------------------------------------------------------------------------
//    Fisher, R. A. (1936). "The use of multiple measurements in taxonomic
//    problems". Annals of Eugenics 7(2):179-188.
//    Hastie, Tibshirani, Friedman, "The Elements of Statistical Learning",
//    2nd ed., Ch. 4.3.3 (Regularized Discriminant Analysis) 与 Ch. 4.3.2。
//
//  为什么这样实现
//  --------------------------------------------------------------------------
//    * LDA 求的是广义特征问题 S_B w = λ S_W w（S_B 类间散度、S_W 类内散度），
//      而 JacobiEigen 只能作用于「实对称」矩阵。S_W^{-1} S_B 一般不对称，
//      直接对角化行不通。这里采用 ESL Ch.4.3.3 的白化（whitening）技巧：
//      先对对称的 S_W 做 Jacobi 分解 S_W = U Λ Uᵀ，构造 S_W^{-1/2}；
//      再令 A = S_W^{-1/2} S_B S_W^{-1/2}（对称），对 A 做 Jacobi 分解得到
//      白化空间里的特征向量 z，最后回变换 w = S_W^{-1/2} z。
//      该做法与 S_W^{-1} S_B 的特征向量完全等价（S_W 非奇异时），但全程只
//      用对称矩阵的 JacobiEigen，数值上更稳。
//    * S_W 求逆的数值限制：S_W 常因样本数不足 / 特征共线而奇异或病态，
//      直接求逆会放大噪声。这里在 S_W 对角线上加 ridge = 1e-6·trace(S_W)/d
//      （ESL 的正则化判别分析思想；trace/d 是平均方差尺度，使 ridge 随数据
//      自适应），并对特征值设下限避免除零。代价是引入微小偏差，换取可逆性。
//      超高维（d 接近或大于 n）时应改用 PCA 预降维或收缩协方差，本实现不覆盖。
//    * Predict 采用最近质心法：把样本与各类质心都投影到同一判别子空间，
//      再按欧氏距离取最近者；该子空间内的距离与原始 S_W 度量下的马氏距离
//      一致（当保留全部判别维时），是 Fisher 判别的标准决策规则。
//
//  仅依赖现有 ASL 头与标准库 <cmath>/<vector>，header-only。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../Collections/List.h"
#include "../Mathematics/Matrix.h"
#include "../Mathematics/MatrixDecomposition.h"
#include "MlDataView.h"

#include <cmath>
#include <vector>

namespace ASL::MachineLearning
{
    /// <summary>
    /// Fisher 线性判别分析模型。Fit 学习判别子空间，Transform 投影，
    /// Predict 在投影空间内做最近质心分类。
    /// </summary>
    class LinearDiscriminantAnalysisModel final
    {
    private:
        /// <summary>样本总均值 μ（投影前中心化用）。</summary>
        MlDataView::Row mean_;

        /// <summary>投影矩阵 W（d×components，每列为一个判别方向）。</summary>
        Mathematics::Matrix<Float64> projection_;

        /// <summary>每个类别的原始标签值，下标与 projectedCentroids_ 对齐。</summary>
        std::vector<Float64> classLabels_;

        /// <summary>各类在判别子空间中的质心（每个长度 components）。</summary>
        std::vector<MlDataView::Row> projectedCentroids_;

        /// <summary>判别维数。</summary>
        UInt32 componentCount_ = 0;

        /// <summary>是否已完成 Fit。</summary>
        bool fitted_ = false;

        /// <summary>要求已完成 Fit，否则抛异常（Transform/Predict 的前置条件）。</summary>
        /// <param name="operation">用于报错的操作名。</param>
        void RequireFitted(const char* operation) const
        {
            if (!fitted_)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(operation);
            }
        }

    public:
        /// <summary>
        /// 拟合 Fisher LDA。label 为类别编号（0,1,2,… 的 Float64），
        /// components 必须满足 1 ≤ components &lt; 类别数 且 ≤ 特征维数。
        /// </summary>
        /// <param name="data">带标签的训练表。</param>
        /// <param name="components">保留的判别维数。</param>
        void Fit(const MlDataView& data, UInt32 components)
        {
            const SizeType rows = data.Count();
            const SizeType d = data.FeatureCount();
            if (rows < 2 || d == 0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(
                    "LinearDiscriminantAnalysisModel needs at least two non-empty rows");
            }

            // 按标签分组：标签是 Float64 的类别编号，这里线性查找映射成类下标。
            std::vector<Float64> labels;
            std::vector<std::vector<SizeType>> groups;
            for (SizeType r = 0; r < rows; ++r)
            {
                const Float64 label = data.Label(r);
                SizeType index = groups.size();
                for (SizeType k = 0; k < labels.size(); ++k)
                {
                    if (labels[k] == label) { index = k; break; }
                }
                if (index == groups.size())
                {
                    labels.push_back(label);
                    groups.push_back(std::vector<SizeType>());
                }
                groups[index].push_back(r);
            }
            const SizeType classCount = groups.size();

            // 参数校验：components 必须落在 [1, 类别数) 且不超特征维数。
            if (components == 0 || static_cast<SizeType>(components) >= classCount ||
                static_cast<SizeType>(components) > d)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("components");
            }

            // 1) 总均值 μ 与各类均值 μ_k。
            mean_ = MlDataView::Row();
            for (SizeType j = 0; j < d; ++j)
            {
                Float64 sum = 0.0;
                for (SizeType r = 0; r < rows; ++r) { sum += data.At(r, j); }
                mean_.Add(sum / static_cast<Float64>(rows));
            }
            std::vector<std::vector<Float64>> classMeans(
                classCount, std::vector<Float64>(d, 0.0));
            for (SizeType k = 0; k < classCount; ++k)
            {
                const Float64 n = static_cast<Float64>(groups[k].size());
                for (SizeType r : groups[k])
                {
                    for (SizeType j = 0; j < d; ++j) { classMeans[k][j] += data.At(r, j) / n; }
                }
            }

            // 2) 类内散度 S_W 与类间散度 S_B（均对称、半正定）。
            Mathematics::Matrix<Float64> within(d, d);
            Mathematics::Matrix<Float64> between(d, d);
            for (SizeType k = 0; k < classCount; ++k)
            {
                for (SizeType r : groups[k])
                {
                    std::vector<Float64> centered(d);
                    for (SizeType j = 0; j < d; ++j)
                    {
                        centered[j] = data.At(r, j) - classMeans[k][j];
                    }
                    for (SizeType i = 0; i < d; ++i)
                    {
                        for (SizeType j = 0; j < d; ++j)
                        {
                            within(i, j) += centered[i] * centered[j];
                        }
                    }
                }
                const Float64 n = static_cast<Float64>(groups[k].size());
                std::vector<Float64> shift(d);
                for (SizeType j = 0; j < d; ++j) { shift[j] = classMeans[k][j] - mean_[j]; }
                for (SizeType i = 0; i < d; ++i)
                {
                    for (SizeType j = 0; j < d; ++j)
                    {
                        between(i, j) += n * shift[i] * shift[j];
                    }
                }
            }

            // 3) S_W 加 ridge 后对角化，构造 S_W^{-1/2}（白化矩阵）。
            //    ridge 取平均方差的 1e-6；零迹退化数据用绝对下限兜底。
            Float64 ridge = 1e-6 * (within.Trace() / static_cast<Float64>(d));
            if (!(ridge > 0.0)) { ridge = 1e-12; }
            for (SizeType i = 0; i < d; ++i) { within(i, i) += ridge; }

            const Mathematics::EigenResult<Float64> eigW =
                Mathematics::MatrixDecomposition<Float64>::JacobiEigen(within);
            Mathematics::Matrix<Float64> scaledVectors = eigW.Vectors;
            for (SizeType c = 0; c < d; ++c)
            {
                const Float64 lambda = eigW.Values[c] > 0.0 ? eigW.Values[c] : ridge;
                const Float64 scale = 1.0 / std::sqrt(lambda);
                for (SizeType r = 0; r < d; ++r) { scaledVectors(r, c) *= scale; }
            }
            // S_W^{-1/2} = U diag(1/√λ) Uᵀ，对称。
            const Mathematics::Matrix<Float64> whitening =
                scaledVectors * eigW.Vectors.Transpose();

            // 4) A = S_W^{-1/2} S_B S_W^{-1/2}，对称化以消除舍入造成的微小不对称。
            Mathematics::Matrix<Float64> scatter =
                whitening * between * whitening;
            for (SizeType i = 0; i < d; ++i)
            {
                for (SizeType j = 0; j < i; ++j)
                {
                    const Float64 value = (scatter(i, j) + scatter(j, i)) * 0.5;
                    scatter(i, j) = value;
                    scatter(j, i) = value;
                }
            }

            // 5) 对 A 做 Jacobi 分解，取前 components 个特征向量并回变换。
            const Mathematics::EigenResult<Float64> eigA =
                Mathematics::MatrixDecomposition<Float64>::JacobiEigen(scatter);
            Mathematics::Matrix<Float64> selected(d, static_cast<SizeType>(components));
            for (SizeType c = 0; c < static_cast<SizeType>(components); ++c)
            {
                for (SizeType r = 0; r < d; ++r) { selected(r, c) = eigA.Vectors(r, c); }
            }
            projection_ = whitening * selected;  // d×components

            // 6) 存各类在判别子空间中的质心 Wᵀ(μ_k - μ) 供 Predict 使用。
            classLabels_ = labels;
            projectedCentroids_.clear();
            for (SizeType k = 0; k < classCount; ++k)
            {
                MlDataView::Row centroid;
                for (SizeType c = 0; c < static_cast<SizeType>(components); ++c)
                {
                    Float64 value = 0.0;
                    for (SizeType j = 0; j < d; ++j)
                    {
                        value += projection_(j, c) * (classMeans[k][j] - mean_[j]);
                    }
                    centroid.Add(value);
                }
                projectedCentroids_.push_back(centroid);
            }

            componentCount_ = components;
            fitted_ = true;
        }

        /// <summary>把样本投影到前 ComponentCount() 个判别向量，返回投影坐标。</summary>
        /// <param name="row">待投影样本（维度须与训练数据一致）。</param>
        /// <returns>长度为 ComponentCount() 的坐标。</returns>
        [[nodiscard]] Collections::List<Float64> Transform(const MlDataView::Row& row) const
        {
            RequireFitted("LinearDiscriminantAnalysisModel must be fitted before Transform");
            const SizeType d = static_cast<SizeType>(mean_.Count());
            if (row.Count() != d)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("row");
            }
            Collections::List<Float64> result;
            for (SizeType c = 0; c < static_cast<SizeType>(componentCount_); ++c)
            {
                Float64 value = 0.0;
                for (SizeType j = 0; j < d; ++j)
                {
                    value += projection_(j, c) * (row[j] - mean_[j]);
                }
                result.Add(value);
            }
            return result;
        }

        /// <summary>最近质心分类：投影后取距离最近的类别质心，返回其标签值。</summary>
        /// <param name="row">待分类样本。</param>
        /// <returns>预测类别编号（Float64）。</returns>
        [[nodiscard]] Float64 Predict(const MlDataView::Row& row) const
        {
            RequireFitted("LinearDiscriminantAnalysisModel must be fitted before Predict");
            const Collections::List<Float64> projected = Transform(row);
            Float64 bestDistance = 0.0;
            SizeType bestIndex = 0;
            const SizeType projectedCentroids_Size = projectedCentroids_.size();
            for (SizeType k = 0; k < projectedCentroids_Size; ++k)
            {
                const MlDataView::Row& centroid = projectedCentroids_[k];
                Float64 distance = 0.0;
                for (SizeType c = 0; c < static_cast<SizeType>(componentCount_); ++c)
                {
                    const Float64 delta = projected[c] - centroid[c];
                    distance += delta * delta;
                }
                if (k == 0 || distance < bestDistance)
                {
                    bestDistance = distance;
                    bestIndex = k;
                }
            }
            return classLabels_[bestIndex];
        }

        /// <summary>已学习的判别维数。</summary>
        /// <returns>components。</returns>
        [[nodiscard]] UInt32 ComponentCount() const noexcept { return componentCount_; }

        /// <summary>是否已成功 Fit。</summary>
        /// <returns>已拟合时 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept { return fitted_; }
    };
}
