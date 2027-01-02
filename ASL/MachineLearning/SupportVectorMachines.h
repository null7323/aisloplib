#pragma once

// ============================================================================
//  ASL/MachineLearning/SupportVectorMachines.h
//  支持向量机（对应 ML.NET / LIBSVM 一类核方法与线性 SVM 训练器）
//
//  内容
//  --------------------------------------------------------------------------
//    * KernelKind / KernelOptions —— 线性、多项式、RBF、Sigmoid 四种核
//    * Kernels                   —— 静态核函数门面
//    * SupportVectorMachineModel —— 二分类软间隔 C-SVC，SMO 对偶求解
//    * LinearSvmModel            —— Pegasos 原始形式线性 SVM（ hinge + L2 ）
//
//  设计约定
//  --------------------------------------------------------------------------
//    * 标签允许任意两个数值（如 0/1、-1/+1、2/5）：较小者映射为负类、
//      较大者映射为正类，Predict 返回**原始标签值**。
//    * 核 SVM 预计算 n×n Gram 矩阵，复杂度 O(n²) 空间、O(n²·迭代) 时间，
//      适合中小规模数据；大样本请用 LinearSvmModel。
//    * 所有随机数都来自显式 seed，同一 seed 结果可复现。
//    * 不做自动标准化：核方法对特征尺度敏感，建议先跑
//      MeanVarianceNormalizer。
//    * 多项式核在 (gamma·x·y + coef0) 为负、且 Degree 非整数时按 C++
//      std::pow 语义会得到 NaN；需要非整数次数时请把 Coef0 调到使底数为正。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "MlDataView.h"

#include <cmath>
#include <random>
#include <vector>

namespace ASL::MachineLearning
{
    /// <summary>核函数种类。</summary>
    enum class KernelKind
    {
        /// <summary>线性核 K(x,y) = x·y。</summary>
        Linear,
        /// <summary>多项式核 K(x,y) = (gamma·x·y + coef0)^degree。</summary>
        Polynomial,
        /// <summary>高斯径向基核 K(x,y) = exp(-gamma·||x-y||²)。</summary>
        Rbf,
        /// <summary>Sigmoid 核 K(x,y) = tanh(gamma·x·y + coef0)。</summary>
        Sigmoid
    };

    /// <summary>核函数超参数。</summary>
    struct KernelOptions
    {
        /// <summary>核种类。</summary>
        KernelKind Kind = KernelKind::Rbf;
        /// <summary>gamma 系数（RBF 默认 0.5）。</summary>
        Float64 Gamma = 0.5;
        /// <summary>常数项 coef0（多项式 / Sigmoid）。</summary>
        Float64 Coef0 = 1.0;
        /// <summary>多项式次数。</summary>
        Float64 Degree = 3.0;
    };

    namespace MlSvmDetail
    {
        /// <summary>向量点积。</summary>
        /// <param name="first">向量 A。</param>
        /// <param name="second">向量 B。</param>
        /// <returns>点积。</returns>
        [[nodiscard]] inline Float64 Dot(const MlDataView::Row& first,
                                         const MlDataView::Row& second) noexcept
        {
            Float64 sum = 0.0;
            for (SizeType i = 0; i < first.Count(); ++i) { sum += first[i] * second[i]; }
            return sum;
        }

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

        /// <summary>把训练标签校验为恰好两类，并输出原始标签值。</summary>
        /// <param name="data">训练数据。</param>
        /// <param name="negative">较小标签输出。</param>
        /// <param name="positive">较大标签输出。</param>
        inline void ResolveBinaryLabels(const MlDataView& data, Float64& negative, Float64& positive)
        {
            if (data.Count() < 2 || data.FeatureCount() == 0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("SVM needs at least two labeled rows");
            }
            negative = data.Label(0);
            positive = data.Label(0);
            for (SizeType r = 1; r < data.Count(); ++r)
            {
                const Float64 label = data.Label(r);
                if (label < negative) { negative = label; }
                if (label > positive) { positive = label; }
            }
            if (!(negative < positive))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("SVM needs two distinct labels");
            }
            for (SizeType r = 0; r < data.Count(); ++r)
            {
                const Float64 label = data.Label(r);
                if (label != negative && label != positive)
                {
                    Runtime::ThrowHelpers::ThrowInvalidOperation("SVM supports exactly two classes");
                }
            }
        }
    }

    /// <summary>核函数静态门面。</summary>
    class Kernels final
    {
    public:
        /// <summary>计算两个特征向量的核值。</summary>
        /// <param name="options">核超参数。</param>
        /// <param name="first">向量 A。</param>
        /// <param name="second">向量 B。</param>
        /// <returns>核值。</returns>
        [[nodiscard]] static Float64 Compute(const KernelOptions& options,
                                             const MlDataView::Row& first,
                                             const MlDataView::Row& second)
        {
            if (first.Count() != second.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("second");
            }
            const Float64 dot = MlSvmDetail::Dot(first, second);
            switch (options.Kind)
            {
                case KernelKind::Linear:
                    return dot;
                case KernelKind::Polynomial:
                    return std::pow(options.Gamma * dot + options.Coef0, options.Degree);
                case KernelKind::Sigmoid:
                    return std::tanh(options.Gamma * dot + options.Coef0);
                case KernelKind::Rbf:
                default:
                    return std::exp(-options.Gamma * MlSvmDetail::SquaredDistance(first, second));
            }
        }
    };

    /// <summary>C-SVC 训练参数。</summary>
    struct SvmOptions
    {
        /// <summary>软间隔惩罚系数 C，必须为正。</summary>
        Float64 C = 1.0;
        /// <summary>KKT 违反容差。</summary>
        Float64 Tolerance = 1e-3;
        /// <summary>最大外围迭代轮数。</summary>
        SizeType MaxIterations = 500;
        /// <summary>核函数超参数。</summary>
        KernelOptions Kernel = KernelOptions();
        /// <summary>SMO 第二个变量的选择种子。</summary>
        UInt32 Seed = 42;
    };

    /// <summary>核支持向量机二分类器（简化 SMO）。</summary>
    class SupportVectorMachineModel final
    {
    private:
        /// <summary>支持向量。</summary>
        Collections::List<MlDataView::Row> supportVectors_;
        /// <summary>对偶系数 alpha_i * y_i。</summary>
        Collections::List<Float64> coefficients_;
        /// <summary>决策函数偏置。</summary>
        Float64 bias_ = 0.0;
        /// <summary>负类原始标签。</summary>
        Float64 negativeLabel_ = 0.0;
        /// <summary>正类原始标签。</summary>
        Float64 positiveLabel_ = 1.0;
        /// <summary>核参数。</summary>
        KernelOptions kernel_;
        /// <summary>特征维度。</summary>
        SizeType dimension_ = 0;
        /// <summary>实际迭代轮数。</summary>
        SizeType iterations_ = 0;
        /// <summary>训练集准确率。</summary>
        Float64 trainingAccuracy_ = 0.0;
        /// <summary>是否已完成 Fit。</summary>
        bool fitted_ = false;

    public:
        /// <summary>用简化 SMO 求解二分类软间隔对偶问题。</summary>
        /// <param name="data">训练数据；标签必须恰好两类。</param>
        /// <param name="options">训练参数。</param>
        void Fit(const MlDataView& data, const SvmOptions& options = SvmOptions())
        {
            if (!(options.C > 0.0) || options.MaxIterations == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("C/MaxIterations");
            }
            Float64 negative = 0.0;
            Float64 positive = 0.0;
            MlSvmDetail::ResolveBinaryLabels(data, negative, positive);
            const SizeType n = data.Count();
            std::vector<Float64> signs(n, 0.0);
            for (SizeType i = 0; i < n; ++i)
            {
                signs[i] = data.Label(i) == positive ? 1.0 : -1.0;
            }

            // Gram 矩阵：一次算好，迭代中只做 O(1) 查表
            std::vector<std::vector<Float64>> gram(n, std::vector<Float64>(n, 0.0));
            for (SizeType i = 0; i < n; ++i)
            {
                for (SizeType j = i; j < n; ++j)
                {
                    const Float64 value = Kernels::Compute(options.Kernel, data.Features(i),
                                                          data.Features(j));
                    gram[i][j] = value;
                    gram[j][i] = value;
                }
            }

            std::vector<Float64> alpha(n, 0.0);
            Float64 bias = 0.0;
            std::mt19937 generator(options.Seed);
            std::uniform_int_distribution<SizeType> pick(0, n - 2);
            SizeType iterations = 0;
            for (SizeType epoch = 0; epoch < options.MaxIterations; ++epoch)
            {
                iterations = epoch + 1;
                SizeType changed = 0;
                for (SizeType i = 0; i < n; ++i)
                {
                    Float64 fi = bias;
                    for (SizeType j = 0; j < n; ++j) { fi += alpha[j] * signs[j] * gram[i][j]; }
                    const Float64 errorI = fi - signs[i];
                    const bool violates =
                        (signs[i] * errorI < -options.Tolerance && alpha[i] < options.C) ||
                        (signs[i] * errorI > options.Tolerance && alpha[i] > 0.0);
                    if (!violates) { continue; }

                    SizeType j = pick(generator);
                    if (j >= i) { ++j; }
                    Float64 fj = bias;
                    for (SizeType k = 0; k < n; ++k) { fj += alpha[k] * signs[k] * gram[j][k]; }
                    const Float64 errorJ = fj - signs[j];
                    const Float64 eta = gram[i][i] + gram[j][j] - 2.0 * gram[i][j];
                    if (eta <= 1e-12) { continue; }

                    const Float64 oldI = alpha[i];
                    const Float64 oldJ = alpha[j];
                    Float64 low = 0.0;
                    Float64 high = options.C;
                    if (signs[i] == signs[j])
                    {
                        low = oldI + oldJ - options.C;
                        high = oldI + oldJ;
                    }
                    else
                    {
                        low = oldJ - oldI;
                        high = options.C + oldJ - oldI;
                    }
                    if (low < 0.0) { low = 0.0; }
                    if (high > options.C) { high = options.C; }
                    if (!(high > low)) { continue; }

                    Float64 newJ = oldJ + signs[j] * (errorI - errorJ) / eta;
                    if (newJ < low) { newJ = low; }
                    if (newJ > high) { newJ = high; }
                    if (std::fabs(newJ - oldJ) < 1e-12) { continue; }
                    const Float64 newI = oldI + signs[i] * signs[j] * (oldJ - newJ);

                    const Float64 b1 = bias - errorI -
                        signs[i] * (newI - oldI) * gram[i][i] -
                        signs[j] * (newJ - oldJ) * gram[i][j];
                    const Float64 b2 = bias - errorJ -
                        signs[i] * (newI - oldI) * gram[i][j] -
                        signs[j] * (newJ - oldJ) * gram[j][j];
                    if (newI > 0.0 && newI < options.C) { bias = b1; }
                    else if (newJ > 0.0 && newJ < options.C) { bias = b2; }
                    else { bias = (b1 + b2) / 2.0; }
                    alpha[i] = newI;
                    alpha[j] = newJ;
                    ++changed;
                }
                if (changed == 0 && epoch > 0) { break; }
            }

            // 用自由支持向量重新估计偏置，避免 SMO 末次更新留下的漂移
            Float64 biasSum = 0.0;
            SizeType biasCount = 0;
            for (SizeType i = 0; i < n; ++i)
            {
                if (alpha[i] <= options.Tolerance || alpha[i] >= options.C - options.Tolerance)
                {
                    continue;
                }
                Float64 margin = 0.0;
                for (SizeType j = 0; j < n; ++j) { margin += alpha[j] * signs[j] * gram[i][j]; }
                biasSum += signs[i] - margin;
                ++biasCount;
            }
            if (biasCount > 0) { bias = biasSum / static_cast<Float64>(biasCount); }

            supportVectors_ = Collections::List<MlDataView::Row>();
            coefficients_ = Collections::List<Float64>();
            SizeType correct = 0;
            for (SizeType i = 0; i < n; ++i)
            {
                Float64 margin = bias;
                for (SizeType j = 0; j < n; ++j) { margin += alpha[j] * signs[j] * gram[i][j]; }
                if ((margin >= 0.0 && signs[i] > 0.0) || (margin < 0.0 && signs[i] < 0.0))
                {
                    ++correct;
                }
                if (alpha[i] > options.Tolerance)
                {
                    supportVectors_.Add(data.Features(i));
                    coefficients_.Add(alpha[i] * signs[i]);
                }
            }
            bias_ = bias;
            kernel_ = options.Kernel;
            dimension_ = data.FeatureCount();
            negativeLabel_ = negative;
            positiveLabel_ = positive;
            iterations_ = iterations;
            trainingAccuracy_ = static_cast<Float64>(correct) / static_cast<Float64>(n);
            fitted_ = true;
        }

        /// <summary>是否已完成 Fit。</summary>
        /// <returns>已训练时 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept { return fitted_; }

        /// <summary>支持向量个数。</summary>
        /// <returns>个数。</returns>
        [[nodiscard]] SizeType SupportVectorCount() const noexcept
        {
            return supportVectors_.Count();
        }

        /// <summary>对偶系数（alpha_i * y_i）。</summary>
        /// <returns>系数列表。</returns>
        [[nodiscard]] const Collections::List<Float64>& Coefficients() const noexcept
        {
            return coefficients_;
        }

        /// <summary>决策函数偏置。</summary>
        /// <returns>偏置。</returns>
        [[nodiscard]] Float64 Bias() const noexcept { return bias_; }

        /// <summary>SMO 实际迭代轮数。</summary>
        /// <returns>迭代轮数。</returns>
        [[nodiscard]] SizeType Iterations() const noexcept { return iterations_; }

        /// <summary>训练集分类准确率。</summary>
        /// <returns>[0,1] 准确率。</returns>
        [[nodiscard]] Float64 TrainingAccuracy() const noexcept { return trainingAccuracy_; }

        /// <summary>负类原始标签。</summary>
        /// <returns>标签值。</returns>
        [[nodiscard]] Float64 NegativeLabel() const noexcept { return negativeLabel_; }

        /// <summary>正类原始标签。</summary>
        /// <returns>标签值。</returns>
        [[nodiscard]] Float64 PositiveLabel() const noexcept { return positiveLabel_; }

        /// <summary>决策函数值（&gt;=0 判为正类）。</summary>
        /// <param name="row">特征向量。</param>
        /// <returns>决策值。</returns>
        [[nodiscard]] Float64 PredictScore(const MlDataView::Row& row) const
        {
            if (!fitted_ || row.Count() != dimension_)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("SupportVectorMachineModel is not fitted");
            }
            Float64 score = bias_;
            const SizeType supportVectors_Count = supportVectors_.Count();
            for (SizeType i = 0; i < supportVectors_Count; ++i)
            {
                score += coefficients_[i] *
                         Kernels::Compute(kernel_, supportVectors_[i], row);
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

    /// <summary>Pegasos 线性 SVM 训练参数。</summary>
    struct LinearSvmOptions
    {
        /// <summary>L2 正则强度 lambda，必须为正。</summary>
        Float64 Regularization = 0.01;
        /// <summary>迭代轮数。</summary>
        SizeType Epochs = 200;
        /// <summary>是否每轮打乱样本顺序。</summary>
        bool Shuffle = true;
        /// <summary>随机种子。</summary>
        UInt32 Seed = 42;
    };

    /// <summary>Pegasos 原始形式线性 SVM（二分类，hinge loss + L2）。</summary>
    class LinearSvmModel final
    {
    private:
        /// <summary>权重向量。</summary>
        MlDataView::Row weights_;
        /// <summary>截距。</summary>
        Float64 bias_ = 0.0;
        /// <summary>负类原始标签。</summary>
        Float64 negativeLabel_ = 0.0;
        /// <summary>正类原始标签。</summary>
        Float64 positiveLabel_ = 1.0;
        /// <summary>训练集准确率。</summary>
        Float64 trainingAccuracy_ = 0.0;
        /// <summary>是否已完成 Fit。</summary>
        bool fitted_ = false;

    public:
        /// <summary>用 Pegasos 随机梯度下降训练线性 SVM。</summary>
        /// <param name="data">训练数据；标签必须恰好两类。</param>
        /// <param name="options">训练参数。</param>
        void Fit(const MlDataView& data, const LinearSvmOptions& options = LinearSvmOptions())
        {
            if (!(options.Regularization > 0.0) || options.Epochs == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("Regularization/Epochs");
            }
            Float64 negative = 0.0;
            Float64 positive = 0.0;
            MlSvmDetail::ResolveBinaryLabels(data, negative, positive);
            const SizeType n = data.Count();
            const SizeType columns = data.FeatureCount();
            std::vector<Float64> w(columns, 0.0);
            Float64 b = 0.0;
            std::vector<SizeType> order(n);
            for (SizeType i = 0; i < n; ++i) { order[i] = i; }
            std::mt19937 generator(options.Seed);
            UInt64 step = 0;
            const Float64 projection = 1.0 / std::sqrt(options.Regularization);
            for (SizeType epoch = 0; epoch < options.Epochs; ++epoch)
            {
                if (options.Shuffle && n > 1)
                {
                    for (SizeType i = n; i > 1; --i)
                    {
                        std::uniform_int_distribution<SizeType> distribution(0, i - 1);
                        const SizeType pick = distribution(generator);
                        const SizeType temp = order[i - 1];
                        order[i - 1] = order[pick];
                        order[pick] = temp;
                    }
                }
                for (SizeType i = 0; i < n; ++i)
                {
                    ++step;
                    const SizeType r = order[i];
                    const Float64 sign = data.Label(r) == positive ? 1.0 : -1.0;
                    const Float64 eta = 1.0 / (options.Regularization * static_cast<Float64>(step));
                    Float64 score = b;
                    for (SizeType c = 0; c < columns; ++c) { score += w[c] * data.At(r, c); }
                    const Float64 shrink = 1.0 - eta * options.Regularization;
                    for (SizeType c = 0; c < columns; ++c) { w[c] *= shrink; }
                    if (sign * score < 1.0)
                    {
                        for (SizeType c = 0; c < columns; ++c)
                        {
                            w[c] += eta * sign * data.At(r, c);
                        }
                        b += eta * sign;
                    }
                    // 原始 Pegasos 的投影步：||w|| <= 1 / sqrt(lambda)
                    Float64 normSquare = 0.0;
                    for (SizeType c = 0; c < columns; ++c) { normSquare += w[c] * w[c]; }
                    if (normSquare > projection * projection)
                    {
                        const Float64 scale = projection / std::sqrt(normSquare);
                        for (SizeType c = 0; c < columns; ++c) { w[c] *= scale; }
                    }
                }
            }

            weights_ = MlDataView::Row();
            for (SizeType c = 0; c < columns; ++c) { weights_.Add(w[c]); }
            bias_ = b;
            negativeLabel_ = negative;
            positiveLabel_ = positive;
            SizeType correct = 0;
            for (SizeType r = 0; r < n; ++r)
            {
                Float64 score = b;
                for (SizeType c = 0; c < columns; ++c) { score += w[c] * data.At(r, c); }
                const Float64 predicted = score >= 0.0 ? positive : negative;
                if (predicted == data.Label(r)) { ++correct; }
            }
            trainingAccuracy_ = static_cast<Float64>(correct) / static_cast<Float64>(n);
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

        /// <summary>训练集分类准确率。</summary>
        /// <returns>[0,1] 准确率。</returns>
        [[nodiscard]] Float64 TrainingAccuracy() const noexcept { return trainingAccuracy_; }

        /// <summary>决策函数值（&gt;=0 判为正类）。</summary>
        /// <param name="row">特征向量。</param>
        /// <returns>决策值。</returns>
        [[nodiscard]] Float64 PredictScore(const MlDataView::Row& row) const
        {
            if (!fitted_ || row.Count() != weights_.Count())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("LinearSvmModel is not fitted");
            }
            Float64 score = bias_;
            const SizeType weights_Count = weights_.Count();
            for (SizeType c = 0; c < weights_Count; ++c) { score += weights_[c] * row[c]; }
            return score;
        }

        /// <summary>预测类别（返回训练时的原始标签）。</summary>
        /// <param name="row">特征向量。</param>
        /// <returns>类别标签。</returns>
        [[nodiscard]] Float64 Predict(const MlDataView::Row& row) const
        {
            const Float64 positive = positiveLabel_;
            const Float64 negative = negativeLabel_;
            return PredictScore(row) >= 0.0 ? positive : negative;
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
}
