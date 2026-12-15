#pragma once

// ============================================================================
//  ASL/MachineLearning/LossFunctions.h
//  常用损失函数与解析梯度：MSE / MAE / Huber / BCE + Logits 交叉熵
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  NeuralNetwork 内有自己的 Loss 历史，但没有可复用的独立损失函数与梯度。
//  手写训练循环时最容易错的是「梯度是否除以样本数」「BCE 概率是否夹取」
//  「多分类交叉熵是否减最大值」。本模块固定这些语义，并用独立 oracle 对拍。
//
//  规则
//  * MSE = mean((p−t)²)，梯度 = 2(p−t)/n；
//  * MAE = mean|p−t|，梯度 = sign(p−t)/n（相等处为 0）；
//  * Huber(delta)：|d|<=delta 用 0.5d²，否则 delta(|d|−0.5delta)；梯度夹取；
//  * BCE：p 先夹到 [eps, 1−eps]，梯度按夹取后的 p 计算；
//  * CrossEntropyFromLogits：先减最大值再 softmax，labels 为类别下标。
//
//  边界
//  --------------------------------------------------------------------------
//  指针为空或 count 为 0 时返回 0 / 不写输出；delta <= 0 按 1、eps <= 0 按 1e-7。
// ============================================================================

#include "../Core/Types.h"

#include <cmath>

namespace ASL::MachineLearning
{
    /// <summary>损失类型。</summary>
    enum class LossKind : UInt8
    {
        /// <summary>均方误差。</summary>
        MeanSquaredError = 0,
        /// <summary>平均绝对误差。</summary>
        MeanAbsoluteError = 1,
        /// <summary>Huber 损失。</summary>
        Huber = 2,
        /// <summary>二元交叉熵。</summary>
        BinaryCrossEntropy = 3
    };

    /// <summary>损失函数内核。</summary>
    class LossFunctions final
    {
    public:
        /// <summary>构造 <c>LossFunctions</c>：按参数初始化实例。</summary>
        LossFunctions() = delete;

        /// <summary>损失值。</summary>
        [[nodiscard]] static Float64 Evaluate(LossKind kind, const Float64* prediction,
                                               const Float64* target, SizeType count,
                                               Float64 delta = 1.0,
                                               Float64 epsilon = 1e-7) noexcept
        {
            if (prediction == nullptr || target == nullptr || count == 0) { return 0.0; }
            const Float64 effectiveDelta = (delta > 0.0) ? delta : 1.0;
            const Float64 effectiveEpsilon = (epsilon > 0.0) ? epsilon : 1e-7;
            Float64 total = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Float64 difference = prediction[i] - target[i];
                switch (kind)
                {
                case LossKind::MeanSquaredError:
                    total += difference * difference;
                    break;
                case LossKind::MeanAbsoluteError:
                    total += std::fabs(difference);
                    break;
                case LossKind::Huber:
                {
                    const Float64 magnitude = std::fabs(difference);
                    total += (magnitude <= effectiveDelta)
                        ? (0.5 * difference * difference)
                        : (effectiveDelta * (magnitude - 0.5 * effectiveDelta));
                    break;
                }
                default:
                {
                    const Float64 clamped = ClampProbability(prediction[i], effectiveEpsilon);
                    total += -(target[i] * std::log(clamped)
                               + (1.0 - target[i]) * std::log(1.0 - clamped));
                    break;
                }
                }
            }
            return total / static_cast<Float64>(count);
        }

        /// <summary>逐元素解析梯度（已除以样本数）。</summary>
        static void Gradient(LossKind kind, const Float64* prediction,
                              const Float64* target, Float64* output, SizeType count,
                              Float64 delta = 1.0, Float64 epsilon = 1e-7) noexcept
        {
            if (prediction == nullptr || target == nullptr || output == nullptr
                || count == 0)
            {
                return;
            }
            const Float64 scale = 1.0 / static_cast<Float64>(count);
            const Float64 effectiveDelta = (delta > 0.0) ? delta : 1.0;
            const Float64 effectiveEpsilon = (epsilon > 0.0) ? epsilon : 1e-7;
            for (SizeType i = 0; i < count; ++i)
            {
                const Float64 difference = prediction[i] - target[i];
                switch (kind)
                {
                case LossKind::MeanSquaredError:
                    output[i] = 2.0 * difference * scale;
                    break;
                case LossKind::MeanAbsoluteError:
                    output[i] = (difference > 0.0 ? 1.0
                                : (difference < 0.0 ? -1.0 : 0.0)) * scale;
                    break;
                case LossKind::Huber:
                {
                    Float64 limited = difference;
                    if (limited > effectiveDelta) { limited = effectiveDelta; }
                    if (limited < -effectiveDelta) { limited = -effectiveDelta; }
                    output[i] = limited * scale;
                    break;
                }
                default:
                {
                    const Float64 probability = ClampProbability(prediction[i],
                                                                  effectiveEpsilon);
                    output[i] = (probability - target[i])
                        / (probability * (1.0 - probability)) * scale;
                    break;
                }
                }
            }
        }

        /// <summary>多分类交叉熵（logits + 类别下标），返回损失并写入梯度。</summary>
        [[nodiscard]] static Float64 CrossEntropyFromLogits(const Float64* logits,
                                                              const SizeType* labels,
                                                              Float64* gradient,
                                                              SizeType samples,
                                                              SizeType classes) noexcept
        {
            if (logits == nullptr || labels == nullptr || samples == 0 || classes == 0)
            {
                return 0.0;
            }
            Float64 total = 0.0;
            const Float64 scale = 1.0 / static_cast<Float64>(samples);
            for (SizeType sample = 0; sample < samples; ++sample)
            {
                const Float64* row = logits + sample * classes;
                Float64 peak = row[0];
                for (SizeType c = 1; c < classes; ++c)
                {
                    if (row[c] > peak) { peak = row[c]; }
                }
                Float64 probabilities[64]{};
                Float64 exponentialSum = 0.0;
                if (classes <= 64)
                {
                    for (SizeType c = 0; c < classes; ++c)
                    {
                        probabilities[c] = std::exp(row[c] - peak);
                        exponentialSum += probabilities[c];
                    }
                    for (SizeType c = 0; c < classes; ++c)
                    {
                        probabilities[c] /= exponentialSum;
                    }
                }
                const SizeType label = (labels[sample] < classes) ? labels[sample] : 0;
                const Float64 selected = (classes <= 64)
                    ? probabilities[label] : (1.0 / static_cast<Float64>(classes));
                total += -std::log((selected > 0.0) ? selected : 1e-12);
                if (gradient != nullptr && classes <= 64)
                {
                    for (SizeType c = 0; c < classes; ++c)
                    {
                        gradient[sample * classes + c] =
                            (probabilities[c] - ((c == label) ? 1.0 : 0.0)) * scale;
                    }
                }
            }
            return total * scale;
        }

    private:
        /// <summary>概率夹取。</summary>
        [[nodiscard]] static Float64 ClampProbability(Float64 value,
                                                       Float64 epsilon) noexcept
        {
            if (value < epsilon) { return epsilon; }
            if (value > 1.0 - epsilon) { return 1.0 - epsilon; }
            return value;
        }
    };
}  // namespace ASL::MachineLearning
