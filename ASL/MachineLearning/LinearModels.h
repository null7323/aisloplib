#pragma once

// ============================================================================
//  ASL/MachineLearning/LinearModels.h
//  线性模型（对应 ML.NET 的 SdcaRegression / LbfgsLogisticRegression 一类训练器）
//
//  设计
//  --------------------------------------------------------------------------
//    * LinearRegressionModel 默认走**正规方程**（加 L2 岭项的高斯消元），
//      小维度下是精确解且无需调学习率；UseGradientDescent 可切换批量梯度
//      下降，用于演示大规模数据下的迭代训练。
//    * LogisticRegressionModel 是二元分类（标签必须为 0 / 1），批量梯度
//      下降 + L2 正则，sigmoid 用分段写法避免 exp 溢出。
//    * 两者都是 Fit → Predict 两段式；Predict 可作用于单行或整表。
//    * 不做自动标准化：特征尺度差异大时请先用 MeanVarianceNormalizer。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "MlDataView.h"

#include <cmath>
#include <vector>

namespace ASL::MachineLearning
{
    namespace MlLinearDetail
    {
        /// <summary>把 ASL 行拷成 std::vector（数值内循环用）。</summary>
        /// <param name="row">行。</param>
        /// <returns>向量。</returns>
        [[nodiscard]] inline std::vector<Float64> ToVector(const MlDataView::Row& row)
        {
            std::vector<Float64> result;
            result.reserve(row.Count());
            for (SizeType i = 0; i < row.Count(); ++i) { result.push_back(row[i]); }
            return result;
        }

        /// <summary>部分主元高斯消元；奇异矩阵返回 false。</summary>
        /// <param name="matrix">系数矩阵（会被修改）。</param>
        /// <param name="right">右端向量（会被修改成解）。</param>
        /// <returns>求解成功时 true。</returns>
        [[nodiscard]] inline bool Solve(std::vector<std::vector<Float64>>& matrix,
                                        std::vector<Float64>& right)
        {
            const SizeType n = matrix.size();
            for (SizeType column = 0; column < n; ++column)
            {
                SizeType pivot = column;
                for (SizeType r = column + 1; r < n; ++r)
                {
                    if (std::fabs(matrix[r][column]) > std::fabs(matrix[pivot][column])) { pivot = r; }
                }
                if (std::fabs(matrix[pivot][column]) < 1e-12)
                {
                    return false;
                }
                if (pivot != column)
                {
                    std::swap(matrix[pivot], matrix[column]);
                    std::swap(right[pivot], right[column]);
                }
                for (SizeType r = column + 1; r < n; ++r)
                {
                    const Float64 factor = matrix[r][column] / matrix[column][column];
                    for (SizeType c = column; c < n; ++c)
                    {
                        matrix[r][c] -= factor * matrix[column][c];
                    }
                    right[r] -= factor * right[column];
                }
            }
            std::vector<Float64> solution(n, 0.0);
            for (SizeType i = n; i > 0; --i)
            {
                const SizeType row = i - 1;
                Float64 value = right[row];
                for (SizeType c = row + 1; c < n; ++c)
                {
                    value -= matrix[row][c] * solution[c];
                }
                solution[row] = value / matrix[row][row];
            }
            right = solution;
            return true;
        }

        /// <summary>数值稳定的 sigmoid。</summary>
        /// <param name="value">线性得分。</param>
        /// <returns>(0,1) 区间概率。</returns>
        [[nodiscard]] inline Float64 Sigmoid(Float64 value) noexcept
        {
            if (value >= 0.0)
            {
                return 1.0 / (1.0 + std::exp(-value));
            }
            const Float64 expValue = std::exp(value);
            return expValue / (1.0 + expValue);
        }
    }

    /// <summary>线性回归训练参数。</summary>
    struct LinearModelOptions
    {
        /// <summary>批量梯度下降的学习率。</summary>
        Float64 LearningRate = 0.01;
        /// <summary>梯度下降轮数。</summary>
        SizeType Epochs = 1000;
        /// <summary>L2 正则强度（岭回归；不惩罚截距）。</summary>
        Float64 L2 = 0.0;
        /// <summary>为 false 时用正规方程求精确解，为 true 时用梯度下降。</summary>
        bool UseGradientDescent = false;
        /// <summary>是否拟合截距项。</summary>
        bool FitIntercept = true;
    };

    /// <summary>线性回归 / 岭回归模型。</summary>
    class LinearRegressionModel final
    {
    private:
        /// <summary>权重向量。</summary>
        MlDataView::Row weights_;
        /// <summary>截距。</summary>
        Float64 bias_ = 0.0;
        /// <summary>训练集均方误差。</summary>
        Float64 loss_ = 0.0;
        /// <summary>是否已完成 Fit。</summary>
        bool fitted_ = false;

    public:
        /// <summary>用正规方程或批量梯度下降训练。</summary>
        /// <param name="data">训练数据。</param>
        /// <param name="options">训练参数。</param>
        void Fit(const MlDataView& data, const LinearModelOptions& options = LinearModelOptions())
        {
            const SizeType rows = data.Count();
            const SizeType columns = data.FeatureCount();
            if (rows == 0 || columns == 0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("LinearRegressionModel needs training rows");
            }
            std::vector<Float64> w(columns, 0.0);
            Float64 b = 0.0;

            if (!options.UseGradientDescent)
            {
                const SizeType order = columns + (options.FitIntercept ? 1u : 0u);
                std::vector<std::vector<Float64>> matrix(order, std::vector<Float64>(order, 0.0));
                std::vector<Float64> right(order, 0.0);
                for (SizeType r = 0; r < rows; ++r)
                {
                    std::vector<Float64> x(order, 0.0);
                    for (SizeType c = 0; c < columns; ++c) { x[c] = data.At(r, c); }
                    if (options.FitIntercept) { x[columns] = 1.0; }
                    const Float64 y = data.Label(r);
                    for (SizeType i = 0; i < order; ++i)
                    {
                        right[i] += x[i] * y;
                        for (SizeType j = 0; j < order; ++j)
                        {
                            matrix[i][j] += x[i] * x[j];
                        }
                    }
                }
                if (options.L2 > 0.0)
                {
                    for (SizeType c = 0; c < columns; ++c) { matrix[c][c] += options.L2; }
                }
                if (!MlLinearDetail::Solve(matrix, right))
                {
                    Runtime::ThrowHelpers::ThrowInvalidOperation("singular linear system; try larger L2");
                }
                for (SizeType c = 0; c < columns; ++c) { w[c] = right[c]; }
                b = options.FitIntercept ? right[columns] : 0.0;
            }
            else
            {
                const Float64 scale = 1.0 / static_cast<Float64>(rows);
                for (SizeType epoch = 0; epoch < options.Epochs; ++epoch)
                {
                    std::vector<Float64> gradient(columns, 0.0);
                    Float64 biasGradient = 0.0;
                    for (SizeType r = 0; r < rows; ++r)
                    {
                        Float64 prediction = b;
                        for (SizeType c = 0; c < columns; ++c) { prediction += w[c] * data.At(r, c); }
                        const Float64 error = prediction - data.Label(r);
                        for (SizeType c = 0; c < columns; ++c) { gradient[c] += error * data.At(r, c); }
                        biasGradient += error;
                    }
                    for (SizeType c = 0; c < columns; ++c)
                    {
                        w[c] -= options.LearningRate * (2.0 * scale * gradient[c] + 2.0 * options.L2 * w[c]);
                    }
                    if (options.FitIntercept)
                    {
                        b -= options.LearningRate * 2.0 * scale * biasGradient;
                    }
                }
            }

            weights_ = MlDataView::Row();
            for (SizeType c = 0; c < columns; ++c) { weights_.Add(w[c]); }
            bias_ = b;
            Float64 squareSum = 0.0;
            for (SizeType r = 0; r < rows; ++r)
            {
                Float64 prediction = bias_;
                for (SizeType c = 0; c < columns; ++c) { prediction += w[c] * data.At(r, c); }
                const Float64 error = prediction - data.Label(r);
                squareSum += error * error;
            }
            loss_ = squareSum / static_cast<Float64>(rows);
            fitted_ = true;
        }

        /// <summary>是否已完成 Fit。</summary>
        /// <returns>已训练时 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept { return fitted_; }

        /// <summary>权重向量。</summary>
        /// <returns>权重。</returns>
        [[nodiscard]] const MlDataView::Row& Weights() const noexcept { return weights_; }

        /// <summary>截距。</summary>
        /// <returns>截距。</returns>
        [[nodiscard]] Float64 Bias() const noexcept { return bias_; }

        /// <summary>训练集均方误差。</summary>
        /// <returns>MSE。</returns>
        [[nodiscard]] Float64 TrainingLoss() const noexcept { return loss_; }

        /// <summary>预测单个样本。</summary>
        /// <param name="row">特征向量。</param>
        /// <returns>预测值。</returns>
        [[nodiscard]] Float64 Predict(const MlDataView::Row& row) const
        {
            if (!fitted_ || row.Count() != weights_.Count())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("LinearRegressionModel is not fitted");
            }
            Float64 result = bias_;
            const SizeType weights_Count = weights_.Count();
            for (SizeType c = 0; c < weights_Count; ++c) { result += weights_[c] * row[c]; }
            return result;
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

    /// <summary>逻辑回归训练参数。</summary>
    struct LogisticModelOptions
    {
        /// <summary>学习率。</summary>
        Float64 LearningRate = 0.1;
        /// <summary>迭代轮数。</summary>
        SizeType Epochs = 2000;
        /// <summary>L2 正则强度。</summary>
        Float64 L2 = 0.0001;
    };

    /// <summary>二元逻辑回归分类器（标签 0 / 1）。</summary>
    class LogisticRegressionModel final
    {
    private:
        /// <summary>权重向量。</summary>
        MlDataView::Row weights_;
        /// <summary>截距。</summary>
        Float64 bias_ = 0.0;
        /// <summary>最后一次训练损失（平均交叉熵 + L2）。</summary>
        Float64 loss_ = 0.0;
        /// <summary>是否已完成 Fit。</summary>
        bool fitted_ = false;

    public:
        /// <summary>批量梯度下降训练。</summary>
        /// <param name="data">训练数据；标签必须是 0 或 1。</param>
        /// <param name="options">训练参数。</param>
        void Fit(const MlDataView& data, const LogisticModelOptions& options = LogisticModelOptions())
        {
            const SizeType rows = data.Count();
            const SizeType columns = data.FeatureCount();
            if (rows == 0 || columns == 0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("LogisticRegressionModel needs training rows");
            }
            for (SizeType r = 0; r < rows; ++r)
            {
                const Float64 label = data.Label(r);
                if (label != 0.0 && label != 1.0)
                {
                    Runtime::ThrowHelpers::ThrowInvalidOperation("logistic labels must be 0 or 1");
                }
            }
            std::vector<Float64> w(columns, 0.0);
            Float64 b = 0.0;
            const Float64 scale = 1.0 / static_cast<Float64>(rows);
            for (SizeType epoch = 0; epoch < options.Epochs; ++epoch)
            {
                std::vector<Float64> gradient(columns, 0.0);
                Float64 biasGradient = 0.0;
                for (SizeType r = 0; r < rows; ++r)
                {
                    Float64 score = b;
                    for (SizeType c = 0; c < columns; ++c) { score += w[c] * data.At(r, c); }
                    const Float64 error = MlLinearDetail::Sigmoid(score) - data.Label(r);
                    for (SizeType c = 0; c < columns; ++c) { gradient[c] += error * data.At(r, c); }
                    biasGradient += error;
                }
                for (SizeType c = 0; c < columns; ++c)
                {
                    w[c] -= options.LearningRate * (scale * gradient[c] + 2.0 * options.L2 * w[c]);
                }
                b -= options.LearningRate * scale * biasGradient;
            }

            weights_ = MlDataView::Row();
            double penalty = 0.0;
            for (SizeType c = 0; c < columns; ++c)
            {
                weights_.Add(w[c]);
                penalty += w[c] * w[c];
            }
            bias_ = b;
            Float64 crossEntropy = 0.0;
            for (SizeType r = 0; r < rows; ++r)
            {
                Float64 score = bias_;
                for (SizeType c = 0; c < columns; ++c) { score += w[c] * data.At(r, c); }
                Float64 probability = MlLinearDetail::Sigmoid(score);
                if (probability < 1e-12) { probability = 1e-12; }
                if (probability > 1.0 - 1e-12) { probability = 1.0 - 1e-12; }
                const Float64 y = data.Label(r);
                crossEntropy -= y * std::log(probability) + (1.0 - y) * std::log(1.0 - probability);
            }
            loss_ = scale * crossEntropy + options.L2 * penalty;
            fitted_ = true;
        }

        /// <summary>是否已完成 Fit。</summary>
        /// <returns>已训练时 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept { return fitted_; }

        /// <summary>权重向量。</summary>
        /// <returns>权重。</returns>
        [[nodiscard]] const MlDataView::Row& Weights() const noexcept { return weights_; }

        /// <summary>截距。</summary>
        /// <returns>截距。</returns>
        [[nodiscard]] Float64 Bias() const noexcept { return bias_; }

        /// <summary>训练损失。</summary>
        /// <returns>平均交叉熵 + L2 惩罚。</returns>
        [[nodiscard]] Float64 TrainingLoss() const noexcept { return loss_; }

        /// <summary>预测正类概率。</summary>
        /// <param name="row">特征向量。</param>
        /// <returns>(0,1) 概率。</returns>
        [[nodiscard]] Float64 PredictProbability(const MlDataView::Row& row) const
        {
            if (!fitted_ || row.Count() != weights_.Count())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("LogisticRegressionModel is not fitted");
            }
            Float64 score = bias_;
            const SizeType weights_Count = weights_.Count();
            for (SizeType c = 0; c < weights_Count; ++c) { score += weights_[c] * row[c]; }
            return MlLinearDetail::Sigmoid(score);
        }

        /// <summary>按阈值输出 0 / 1 标签。</summary>
        /// <param name="row">特征向量。</param>
        /// <param name="threshold">判定阈值。</param>
        /// <returns>0 或 1。</returns>
        [[nodiscard]] Float64 PredictLabel(const MlDataView::Row& row,
                                           Float64 threshold = 0.5) const
        {
            return PredictProbability(row) >= threshold ? 1.0 : 0.0;
        }
    };
}
