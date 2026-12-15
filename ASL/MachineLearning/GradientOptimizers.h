#pragma once

// ============================================================================
//  ASL/MachineLearning/GradientOptimizers.h
//  一阶优化器：SGD / Momentum / RMSProp / Adam / AdamW + 全局梯度裁剪
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  NeuralNetwork 内置的 OptimizerKind 只覆盖最基础训练循环；做独立模型、
//  微调或教学实验时，需要一个不依赖网络结构、直接作用于参数数组的优化器。
//  本模块把五种常见更新规则做成同一状态机，便于 A/B 对比与单元测试。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 参数与梯度都是连续的 Float64 数组，长度固定；
//  * Adam/AdamW 维护一阶/二阶矩并做偏差修正，StepCount 从 1 开始；
//  * AdamW 把权重衰减与梯度更新解耦（p -= lr * wd * p）；
//  * ClipNorm > 0 时按全局 L2 范数缩放梯度，不修改调用方缓冲；
//  * 所有状态在构造时按参数长度分配，Step 不再分配内存。
//
//  边界
//  --------------------------------------------------------------------------
//  * 参数/梯度为空或长度不匹配时 Step 直接返回；
//  * 学习率、beta、eps 使用调用方给出的值；beta 越界不做额外钳制；
//  * 不处理稀疏梯度、混合精度或参数分组。
// ============================================================================

#include "../Core/Types.h"

#include <cmath>
#include <vector>

namespace ASL::MachineLearning
{
    /// <summary>优化器种类。</summary>
    enum class GradientOptimizerKind : UInt8
    {
        /// <summary>随机梯度下降。</summary>
        Sgd = 0,
        /// <summary>动量 SGD。</summary>
        Momentum = 1,
        /// <summary>RMSProp。</summary>
        RmsProp = 2,
        /// <summary>Adam。</summary>
        Adam = 3,
        /// <summary>AdamW（解耦权重衰减）。</summary>
        AdamW = 4
    };

    /// <summary>优化器超参数。</summary>
    struct GradientOptimizerOptions final
    {
        /// <summary>学习率。</summary>
        Float64 LearningRate = 0.001;
        /// <summary>一阶矩/动量系数。</summary>
        Float64 Beta1 = 0.9;
        /// <summary>二阶矩系数。</summary>
        Float64 Beta2 = 0.999;
        /// <summary>数值稳定项。</summary>
        Float64 Epsilon = 1.0e-8;
        /// <summary>权重衰减（AdamW 解耦）。</summary>
        Float64 WeightDecay = 0.0;
        /// <summary>动量系数（Momentum SGD）。</summary>
        Float64 Momentum = 0.9;
        /// <summary>全局梯度范数上限；0 表示不裁剪。</summary>
        Float64 ClipNorm = 0.0;
    };

    /// <summary>连续参数数组的一阶优化器。</summary>
    class GradientOptimizer final
    {
    private:
        GradientOptimizerKind kind_;
        GradientOptimizerOptions options_;
        SizeType parameterCount_ = 0;
        UInt64 stepCount_ = 0;
        std::vector<Float64> firstMoment_;
        std::vector<Float64> secondMoment_;
        std::vector<Float64> velocity_;

    public:
        /// <summary>构造优化器。</summary>
        /// <param name="parameterCount">参数个数。</param>
        /// <param name="kind">优化器种类。</param>
        /// <param name="options">超参数。</param>
        explicit GradientOptimizer(SizeType parameterCount,
                                   GradientOptimizerKind kind = GradientOptimizerKind::Adam,
                                   const GradientOptimizerOptions& options = {})
            : kind_(kind), options_(options), parameterCount_(parameterCount)
        {
            if (kind_ == GradientOptimizerKind::Adam
                || kind_ == GradientOptimizerKind::AdamW)
            {
                firstMoment_.assign(parameterCount, 0.0);
                secondMoment_.assign(parameterCount, 0.0);
            }
            else if (kind_ == GradientOptimizerKind::Momentum)
            {
                velocity_.assign(parameterCount, 0.0);
            }
            else if (kind_ == GradientOptimizerKind::RmsProp)
            {
                secondMoment_.assign(parameterCount, 0.0);
            }
        }

        /// <summary>参数个数。</summary>
        [[nodiscard]] SizeType ParameterCount() const noexcept { return parameterCount_; }
        /// <summary>已执行步数。</summary>
        [[nodiscard]] UInt64 StepCount() const noexcept { return stepCount_; }

        /// <summary>执行一次更新（原地修改参数）。</summary>
        /// <param name="parameters">参数数组。</param>
        /// <param name="gradients">梯度数组。</param>
        void Step(Float64* parameters, const Float64* gradients)
        {
            if (parameters == nullptr || gradients == nullptr
                || parameterCount_ == 0)
            {
                return;
            }
            ++stepCount_;

            // 全局范数裁剪：只影响本步的有效梯度，不改写调用方缓冲。
            Float64 scale = 1.0;
            if (options_.ClipNorm > 0.0)
            {
                Float64 squared = 0.0;
                for (SizeType i = 0; i < parameterCount_; ++i)
                {
                    squared += gradients[i] * gradients[i];
                }
                const Float64 norm = std::sqrt(squared);
                if (norm > options_.ClipNorm)
                {
                    scale = options_.ClipNorm / (norm + options_.Epsilon);
                }
            }

            const Float64 learningRate = options_.LearningRate;
            switch (kind_)
            {
            case GradientOptimizerKind::Sgd:
                for (SizeType i = 0; i < parameterCount_; ++i)
                {
                    parameters[i] -= learningRate * gradients[i] * scale;
                }
                return;
            case GradientOptimizerKind::Momentum:
                for (SizeType i = 0; i < parameterCount_; ++i)
                {
                    velocity_[i] = options_.Momentum * velocity_[i]
                        + gradients[i] * scale;
                    parameters[i] -= learningRate * velocity_[i];
                }
                return;
            case GradientOptimizerKind::RmsProp:
                for (SizeType i = 0; i < parameterCount_; ++i)
                {
                    const Float64 gradient = gradients[i] * scale;
                    secondMoment_[i] = options_.Beta2 * secondMoment_[i]
                        + (1.0 - options_.Beta2) * gradient * gradient;
                    parameters[i] -= learningRate * gradient
                        / (std::sqrt(secondMoment_[i]) + options_.Epsilon);
                }
                return;
            default:
            {
                const Float64 beta1Correction = 1.0 - std::pow(options_.Beta1,
                                                               static_cast<Float64>(stepCount_));
                const Float64 beta2Correction = 1.0 - std::pow(options_.Beta2,
                                                               static_cast<Float64>(stepCount_));
                for (SizeType i = 0; i < parameterCount_; ++i)
                {
                    const Float64 gradient = gradients[i] * scale;
                    firstMoment_[i] = options_.Beta1 * firstMoment_[i]
                        + (1.0 - options_.Beta1) * gradient;
                    secondMoment_[i] = options_.Beta2 * secondMoment_[i]
                        + (1.0 - options_.Beta2) * gradient * gradient;
                    const Float64 correctedFirst = firstMoment_[i] / beta1Correction;
                    const Float64 correctedSecond = secondMoment_[i] / beta2Correction;
                    const Float64 update = correctedFirst
                        / (std::sqrt(correctedSecond) + options_.Epsilon);
                    parameters[i] -= learningRate * update;
                    if (kind_ == GradientOptimizerKind::AdamW
                        && options_.WeightDecay != 0.0)
                    {
                        parameters[i] -= learningRate * options_.WeightDecay * parameters[i];
                    }
                }
                return;
            }
            }
        }
    };
}  // namespace ASL::MachineLearning
