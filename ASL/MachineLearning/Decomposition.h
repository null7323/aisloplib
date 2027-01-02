#pragma once

// ============================================================================
//  ASL/MachineLearning/Decomposition.h
//  PcaModel —— 主成分分析（对应 ML.NET 的 Pca / RandomizedPca 变换）
//
//  实现
//  --------------------------------------------------------------------------
//    * 中心化后用样本协方差矩阵（分母 n-1）；
//    * 用幂迭代 + 紧缩（deflation）依次求前 k 个主成分，避免引入特征值
//      分解的完整实现；初始向量固定为全 1，因此结果确定性、可复现；
//    * Transform 投影到主成分空间，InverseTransform 用前 k 个成分重建，
//      两者一起可以度量降维损失。
//    * 适合特征维度不太大的数值表；超大稀疏矩阵应改用随机化 SVD。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "MlDataView.h"

#include <cmath>
#include <vector>

namespace ASL::MachineLearning
{
    /// <summary>主成分分析模型。</summary>
    class PcaModel final
    {
    private:
        /// <summary>训练集均值（中心化用）。</summary>
        MlDataView::Row mean_;
        /// <summary>主成分方向（每行一个单位向量）。</summary>
        Collections::List<MlDataView::Row> components_;
        /// <summary>每个主成分解释的方差（协方差特征值）。</summary>
        MlDataView::Row explainedVariance_;
        /// <summary>是否已完成 Fit。</summary>
        bool fitted_ = false;

        /// <summary>矩阵乘向量。</summary>
        /// <param name="matrix">方阵。</param>
        /// <param name="vector">向量。</param>
        /// <returns>乘积。</returns>
        [[nodiscard]] static std::vector<Float64> Multiply(const std::vector<std::vector<Float64>>& matrix,
                                                           const std::vector<Float64>& vector)
        {
            std::vector<Float64> result(matrix.size(), 0.0);
            for (SizeType i = 0; i < matrix.size(); ++i)
            {
                const SizeType vectorSize = vector.size();
                for (SizeType j = 0; j < vectorSize; ++j)
                {
                    result[i] += matrix[i][j] * vector[j];
                }
            }
            return result;
        }

    public:
        /// <summary>拟合 PCA。</summary>
        /// <param name="data">数据表（标签忽略）。</param>
        /// <param name="componentCount">主成分数，夹到 [1, 特征数]。</param>
        /// <param name="iterations">每个成分的幂迭代次数。</param>
        void Fit(const MlDataView& data, SizeType componentCount = 2, SizeType iterations = 200)
        {
            const SizeType rows = data.Count();
            const SizeType columns = data.FeatureCount();
            if (rows < 2 || columns == 0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("PcaModel needs at least two rows");
            }
            SizeType wanted = componentCount < 1 ? 1 : componentCount;
            if (wanted > columns) { wanted = columns; }

            mean_ = MlDataView::Row();
            for (SizeType c = 0; c < columns; ++c)
            {
                Float64 sum = 0.0;
                for (SizeType r = 0; r < rows; ++r) { sum += data.At(r, c); }
                mean_.Add(sum / static_cast<Float64>(rows));
            }
            std::vector<std::vector<Float64>> covariance(columns, std::vector<Float64>(columns, 0.0));
            for (SizeType r = 0; r < rows; ++r)
            {
                std::vector<Float64> centered(columns);
                for (SizeType c = 0; c < columns; ++c) { centered[c] = data.At(r, c) - mean_[c]; }
                for (SizeType i = 0; i < columns; ++i)
                {
                    for (SizeType j = 0; j < columns; ++j)
                    {
                        covariance[i][j] += centered[i] * centered[j];
                    }
                }
            }
            const Float64 denominator = static_cast<Float64>(rows - 1);
            for (SizeType i = 0; i < columns; ++i)
            {
                for (SizeType j = 0; j < columns; ++j) { covariance[i][j] /= denominator; }
            }

            components_ = Collections::List<MlDataView::Row>();
            explainedVariance_ = MlDataView::Row();
            std::vector<std::vector<Float64>> residual = covariance;
            for (SizeType component = 0; component < wanted; ++component)
            {
                std::vector<Float64> direction(columns, 1.0 / std::sqrt(static_cast<Float64>(columns)));
                for (SizeType step = 0; step < iterations; ++step)
                {
                    std::vector<Float64> next = Multiply(residual, direction);
                    Float64 norm = 0.0;
                    for (Float64 value : next) { norm += value * value; }
                    norm = std::sqrt(norm);
                    if (norm < 1e-12) { break; }
                    for (SizeType c = 0; c < columns; ++c) { direction[c] = next[c] / norm; }
                }
                const std::vector<Float64> product = Multiply(residual, direction);
                Float64 eigenvalue = 0.0;
                for (SizeType c = 0; c < columns; ++c) { eigenvalue += direction[c] * product[c]; }
                if (eigenvalue < 0.0) { eigenvalue = 0.0; }
                MlDataView::Row componentRow;
                for (SizeType c = 0; c < columns; ++c) { componentRow.Add(direction[c]); }
                components_.Add(componentRow);
                explainedVariance_.Add(eigenvalue);
                // 紧缩：移除已解释的方向
                for (SizeType i = 0; i < columns; ++i)
                {
                    for (SizeType j = 0; j < columns; ++j)
                    {
                        residual[i][j] -= eigenvalue * direction[i] * direction[j];
                    }
                }
            }
            fitted_ = true;
        }

        /// <summary>是否已完成 Fit。</summary>
        /// <returns>已拟合时 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept { return fitted_; }

        /// <summary>主成分方向。</summary>
        /// <returns>方向列表。</returns>
        [[nodiscard]] const Collections::List<MlDataView::Row>& Components() const noexcept { return components_; }

        /// <summary>各主成分解释的方差。</summary>
        /// <returns>特征值向量。</returns>
        [[nodiscard]] const MlDataView::Row& ExplainedVariance() const noexcept { return explainedVariance_; }

        /// <summary>训练集均值。</summary>
        /// <returns>均值向量。</returns>
        [[nodiscard]] const MlDataView::Row& Mean() const noexcept { return mean_; }

        /// <summary>投影到主成分空间。</summary>
        /// <param name="row">原始特征。</param>
        /// <returns>主成分得分。</returns>
        [[nodiscard]] MlDataView::Row Transform(const MlDataView::Row& row) const
        {
            if (!fitted_ || row.Count() != mean_.Count())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("PcaModel is not fitted");
            }
            MlDataView::Row scores;
            const SizeType components_Count = components_.Count();
            for (SizeType k = 0; k < components_Count; ++k)
            {
                Float64 score = 0.0;
                const SizeType rowCount = row.Count();
                for (SizeType c = 0; c < rowCount; ++c)
                {
                    score += components_[k][c] * (row[c] - mean_[c]);
                }
                scores.Add(score);
            }
            return scores;
        }

        /// <summary>用前 k 个主成分重建原特征。</summary>
        /// <param name="scores">主成分得分。</param>
        /// <returns>重建的（中心化前的）特征。</returns>
        [[nodiscard]] MlDataView::Row InverseTransform(const MlDataView::Row& scores) const
        {
            if (!fitted_)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("PcaModel is not fitted");
            }
            MlDataView::Row result;
            const SizeType mean_Count = mean_.Count();
            for (SizeType c = 0; c < mean_Count; ++c)
            {
                Float64 value = mean_[c];
                for (SizeType k = 0; k < scores.Count() && k < components_.Count(); ++k)
                {
                    value += scores[k] * components_[k][c];
                }
                result.Add(value);
            }
            return result;
        }
    };
}
