#pragma once

// ============================================================================
//  ASL/MachineLearning/NeuralNetwork.h
//  全连接神经网络（MLP）：mini-batch 反向传播 + SGD/Momentum/Adam + 早停
//
//  覆盖
//  --------------------------------------------------------------------------
//    * NeuralNetworkOptions   —— 隐藏层拓扑 / 激活 / 优化器 / L2 / 早停；
//    * NeuralNetworkModel     —— Fit（mini-batch 反向传播）/ Predict /
//                                PredictLabel（多分类）/ Loss 历史；
//    * ActivationKind         —— ReLU / LeakyReLU / Tanh / Sigmoid；
//    * OptimizerKind          —— Sgd / Momentum / Adam；
//    * TaskKind               —— Regression（MSE）/ Classification（交叉熵 +
//                                softmax 输出）。
//
//  约定
//  --------------------------------------------------------------------------
//    * 输入输出均为 Float64；分类标签 0..ClassCount-1；
//    * 权重初始化 He（ReLU 隐藏层）/ Xavier（其余），seed 可复现；
//    * 早停按验证集损失（无验证集时用训练集损失），patience 轮无改善即停，
//      并回滚到历史最优权重；
//    * 纯标量实现（std::vector 扁平矩阵），顺序前向 / 反向，面向中小数据；
//    * mini-batch：每批累积梯度后统一应用，Adam 时间步按批计数。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "MlDataView.h"
#include "Metrics.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <random>
#include <vector>

namespace ASL::MachineLearning
{
    /// <summary>激活函数种类。</summary>
    enum class ActivationKind : UInt8
    {
        /// <summary>ReLU（隐藏层默认）。</summary>
        Relu = 0,
        /// <summary>LeakyReLU（负斜率 0.01）。</summary>
        LeakyRelu = 1,
        /// <summary>Tanh。</summary>
        Tanh = 2,
        /// <summary>Sigmoid。</summary>
        Sigmoid = 3,
    };

    /// <summary>优化器种类。</summary>
    enum class OptimizerKind : UInt8
    {
        /// <summary>朴素 SGD。</summary>
        Sgd = 0,
        /// <summary>带动量的 SGD。</summary>
        Momentum = 1,
        /// <summary>Adam（β₁=0.9，β₂=0.999）。</summary>
        Adam = 2,
    };

    /// <summary>任务种类。</summary>
    enum class NeuralTaskKind : UInt8
    {
        /// <summary>回归（MSE 损失，输出 1 维线性）。</summary>
        Regression = 0,
        /// <summary>多分类（交叉熵 + softmax，输出 = 类别数）。</summary>
        Classification = 1,
    };

    /// <summary>神经网络训练参数。</summary>
    struct NeuralNetworkOptions
    {
        /// <summary>隐藏层尺寸（每项一层；空 = 线性模型）。</summary>
        Collections::List<SizeType> HiddenLayers;
        /// <summary>隐藏层激活函数。</summary>
        ActivationKind Activation = ActivationKind::Relu;
        /// <summary>任务种类。</summary>
        NeuralTaskKind Task = NeuralTaskKind::Regression;
        /// <summary>分类任务的类别数（Regression 时忽略）。</summary>
        SizeType ClassCount = 2;
        /// <summary>训练轮数上限。</summary>
        UInt32 Epochs = 200;
        /// <summary>mini-batch 大小（0 = 全批）。</summary>
        UInt32 BatchSize = 32;
        /// <summary>优化器种类。</summary>
        OptimizerKind Optimizer = OptimizerKind::Adam;
        /// <summary>学习率。</summary>
        Float64 LearningRate = 0.01;
        /// <summary>动量系数（Momentum 优化器）。</summary>
        Float64 Momentum = 0.9;
        /// <summary>L2 正则强度（每批按 (1-L2) 收缩权重）。</summary>
        Float64 L2 = 0.0;
        /// <summary>早停耐心（监控损失连续无改善轮数；0 = 关闭）。</summary>
        UInt32 Patience = 10;
        /// <summary>随机种子（可复现）。</summary>
        UInt32 Seed = 42;
        /// <summary>是否对输入做标准化（用训练集统计量）。</summary>
        bool NormalizeInputs = true;
    };

    /// <summary>全连接神经网络模型。</summary>
    class NeuralNetworkModel final
    {
    private:
        /// <summary>追加一个小端 32 位整数。</summary>
        /// <param name="output">目标缓冲。</param>
        /// <param name="value">值。</param>
        static void AppendUInt32(std::vector<Byte>& output, UInt32 value)
        {
            output.push_back(static_cast<Byte>(value & 0xFFu));
            output.push_back(static_cast<Byte>((value >> 8) & 0xFFu));
            output.push_back(static_cast<Byte>((value >> 16) & 0xFFu));
            output.push_back(static_cast<Byte>((value >> 24) & 0xFFu));
        }

        /// <summary>追加一个小端 64 位浮点（按 IEEE-754 位模式）。</summary>
        /// <param name="output">目标缓冲。</param>
        /// <param name="value">值。</param>
        static void AppendFloat64(std::vector<Byte>& output, Float64 value)
        {
            UInt64 bits = 0;
            std::memcpy(&bits, &value, sizeof(bits));
            for (int i = 0; i < 8; ++i)
            {
                output.push_back(static_cast<Byte>((bits >> (8 * i)) & 0xFFu));
            }
        }

        /// <summary>一层参数。</summary>
        struct Layer
        {
            /// <summary>权重 W[输出][输入]。</summary>
            std::vector<Float64> weights;
            /// <summary>偏置 b[输出]。</summary>
            std::vector<Float64> biases;
            /// <summary>权重梯度累积（同形状）。</summary>
            std::vector<Float64> weightGradients;
            /// <summary>偏置梯度累积。</summary>
            std::vector<Float64> biasGradients;
            /// <summary>输入维度。</summary>
            SizeType inputs = 0;
            /// <summary>输出维度。</summary>
            SizeType outputs = 0;
        };

        /// <summary>优化器状态（Momentum 一阶矩 / Adam 双矩）。</summary>
        struct OptimizerState
        {
            /// <summary>权重一阶矩。</summary>
            std::vector<Float64> weightFirst;
            /// <summary>偏置一阶矩。</summary>
            std::vector<Float64> biasFirst;
            /// <summary>权重二阶矩（Adam）。</summary>
            std::vector<Float64> weightSecond;
            /// <summary>偏置二阶矩（Adam）。</summary>
            std::vector<Float64> biasSecond;
        };

        /// <summary>模型参数。</summary>
        NeuralNetworkOptions options_;
        /// <summary>层序列（输入 → 隐藏… → 输出）。</summary>
        Collections::List<Layer> layers_;
        /// <summary>每层优化器状态。</summary>
        Collections::List<OptimizerState> optimizerStates_;
        /// <summary>输入标准化均值。</summary>
        std::vector<Float64> inputMean_;
        /// <summary>输入标准化标准差。</summary>
        std::vector<Float64> inputStd_;
        /// <summary>输入标准化的 1/std（预计算，Forward 热路径用乘法）。</summary>
        std::vector<Float64> inputInvStd_;
        /// <summary>训练损失历史（每轮）。</summary>
        Collections::List<Float64> lossHistory_;
        /// <summary>是否已完成 Fit。</summary>
        bool fitted_ = false;
        /// <summary>实际训练轮数。</summary>
        UInt32 epochsRun_ = 0;

        /// <summary>激活函数前向。</summary>
        [[nodiscard]] static Float64 Activate(ActivationKind kind, Float64 value) noexcept
        {
            switch (kind)
            {
                case ActivationKind::Relu:      return value > 0.0 ? value : 0.0;
                case ActivationKind::LeakyRelu: return value > 0.0 ? value : 0.01 * value;
                case ActivationKind::Tanh:      return std::tanh(value);
                case ActivationKind::Sigmoid:   return 1.0 / (1.0 + std::exp(-value));
                default:                        return value > 0.0 ? value : 0.0;
            }
        }

        /// <summary>激活函数对预激活值的导数。</summary>
        [[nodiscard]] static Float64 ActivateDerivative(ActivationKind kind,
                                                        Float64 preActivation,
                                                        Float64 activated) noexcept
        {
            switch (kind)
            {
                case ActivationKind::Relu:      return preActivation > 0.0 ? 1.0 : 0.0;
                case ActivationKind::LeakyRelu: return preActivation > 0.0 ? 1.0 : 0.01;
                case ActivationKind::Tanh:      return 1.0 - activated * activated;
                case ActivationKind::Sigmoid:   return activated * (1.0 - activated);
                default:                        return preActivation > 0.0 ? 1.0 : 0.0;
            }
        }

        /// <summary>构建一层（含 He / Xavier 初始化）。</summary>
        [[nodiscard]] Layer MakeLayer(SizeType inputs, SizeType outputs, bool isOutputLayer,
                                      std::mt19937& random) const
        {
            Layer layer;
            layer.inputs = inputs;
            layer.outputs = outputs;
            layer.weights.resize(static_cast<SizeType>(inputs * outputs));
            layer.biases.assign(outputs, 0.0);
            layer.weightGradients.assign(layer.weights.size(), 0.0);
            layer.biasGradients.assign(outputs, 0.0);
            const bool he = !isOutputLayer && options_.Activation == ActivationKind::Relu;
            const Float64 scale = he
                                      ? std::sqrt(2.0 / static_cast<Float64>(inputs))
                                      : std::sqrt(1.0 / static_cast<Float64>(inputs));
            std::normal_distribution<Float64> distribution(0.0, scale);
            for (SizeType i = 0; i < layer.weights.size(); ++i)
            {
                layer.weights[i] = distribution(random);
            }
            return layer;
        }

        /// <summary>最宽层的宽度（输入/输出取大者）。</summary>
        [[nodiscard]] SizeType MaxLayerWidth() const noexcept
        {
            SizeType width = 0;
            const SizeType layers_Count = layers_.Count();
            for (SizeType i = 0; i < layers_Count; ++i)
            {
                if (layers_[i].inputs > width) { width = layers_[i].inputs; }
                if (layers_[i].outputs > width) { width = layers_[i].outputs; }
            }
            return width;
        }

        /// <summary>单样本前向。激活[0] = 标准化后的输入；激活[k] = 第 k 层输出。</summary>
        /// <remarks>输入维度必须与第一层的 inputs 一致——不一致时逐层按
        /// layer.inputs 累加会越界读，训练维度与预测维度不一致必须显式报错。</remarks>
        void Forward(const MlDataView::Row& features,
                     std::vector<std::vector<Float64>>& activations,
                     std::vector<std::vector<Float64>>& preActivations) const
        {
            const SizeType columns = features.Count();
            if (layers_.IsEmpty() || columns != layers_[0].inputs)
            {
                Runtime::ThrowHelpers::ThrowArgument(
                    "NeuralNetworkModel feature dimension mismatch", "features");
            }
            std::vector<Float64> current(columns, 0.0);
            const bool normalize = options_.NormalizeInputs;
            for (SizeType i = 0; i < columns; ++i)
            {
                current[i] = features[i];
                if (normalize && i < inputInvStd_.size())
                {
                    current[i] = (current[i] - inputMean_[i]) * inputInvStd_[i];
                }
            }
            activations.push_back(current);
            const SizeType layers_Count = layers_.Count();
            for (SizeType layerIndex = 0; layerIndex < layers_Count; ++layerIndex)
            {
                const Layer& layer = layers_[layerIndex];
                const bool isOutput = layerIndex + 1 == layers_.Count();
                std::vector<Float64> pre(layer.outputs, 0.0);
                for (SizeType o = 0; o < layer.outputs; ++o)
                {
                    Float64 sum = layer.biases[o];
                    const Float64* weightRow = layer.weights.data() +
                                               static_cast<SizeType>(o * layer.inputs);
                    for (SizeType i = 0; i < layer.inputs; ++i)
                    {
                        sum += weightRow[i] * current[i];
                    }
                    pre[o] = sum;
                }
                preActivations.push_back(pre);
                std::vector<Float64> activated(layer.outputs, 0.0);
                if (isOutput && options_.Task == NeuralTaskKind::Classification)
                {
                    // softmax（数值稳定：减最大值）
                    Float64 maximum = pre[0];
                    for (SizeType o = 1; o < layer.outputs; ++o)
                    {
                        maximum = pre[o] > maximum ? pre[o] : maximum;
                    }
                    Float64 total = 0.0;
                    for (SizeType o = 0; o < layer.outputs; ++o)
                    {
                        activated[o] = std::exp(pre[o] - maximum);
                        total += activated[o];
                    }
                    for (SizeType o = 0; o < layer.outputs; ++o)
                    {
                        activated[o] /= total;
                    }
                }
                else if (isOutput)
                {
                    // 回归输出：线性（不加激活）
                    activated = pre;
                }
                else
                {
                    for (SizeType o = 0; o < layer.outputs; ++o)
                    {
                        activated[o] = Activate(options_.Activation, pre[o]);
                    }
                }
                activations.push_back(activated);
                current = activated;
            }
        }

        /// <summary>计算全数据平均损失。</summary>
        [[nodiscard]] Float64 EvaluateLoss(const MlDataView& data) const
        {
            if (data.Count() == 0)
            {
                return 0.0;
            }
            Float64 total = 0.0;
            std::vector<std::vector<Float64>> activations;
            std::vector<std::vector<Float64>> preActivations;
            const SizeType dataCount = data.Count();
            for (SizeType row = 0; row < dataCount; ++row)
            {
                activations.clear();
                preActivations.clear();
                Forward(data.Features(row), activations, preActivations);
                const std::vector<Float64>& output = activations.back();
                if (options_.Task == NeuralTaskKind::Regression)
                {
                    const Float64 difference = output[0] - data.Label(row);
                    total += difference * difference;
                }
                else
                {
                    const Float64 labelValue = data.Label(row) + 0.5;
                    if (!(labelValue >= 0.0) ||
                        labelValue >= static_cast<Float64>(output.size()))
                    {
                        // 标签越界（回归值误传 / 负数编码缺失类）：跳过该样本，
                        // 避免浮点转无符号的 UB（守卫必须在转换**之前**）
                        continue;
                    }
                    const SizeType label = static_cast<SizeType>(labelValue);
                    const Float64 probability =
                        label < output.size() ? output[label] : 1e-15;
                    total -= std::log(probability < 1e-15 ? 1e-15 : probability);
                }
            }
            return total / static_cast<Float64>(data.Count());
        }

        /// <summary>把权重展平成快照（早停回滚用）。</summary>
        [[nodiscard]] std::vector<Float64> Snapshot() const
        {
            std::vector<Float64> snapshot;
            const SizeType layers_Count = layers_.Count();
            for (SizeType layerIndex = 0; layerIndex < layers_Count; ++layerIndex)
            {
                const Layer& layer = layers_[layerIndex];
                snapshot.insert(snapshot.end(), layer.weights.begin(), layer.weights.end());
                snapshot.insert(snapshot.end(), layer.biases.begin(), layer.biases.end());
            }
            return snapshot;
        }

        /// <summary>从快照恢复权重。</summary>
        void Restore(const std::vector<Float64>& snapshot)
        {
            SizeType offset = 0;
            for (SizeType layerIndex = 0; layerIndex < layers_.Count(); ++layerIndex)
            {
                Layer& layer = layers_[layerIndex];
                const SizeType weightCount = static_cast<SizeType>(layer.weights.size());
                std::copy(snapshot.begin() + static_cast<SizeType>(offset),
                          snapshot.begin() + static_cast<SizeType>(offset + weightCount),
                          layer.weights.begin());
                offset += weightCount;
                std::copy(snapshot.begin() + static_cast<SizeType>(offset),
                          snapshot.begin() + static_cast<SizeType>(offset + layer.outputs),
                          layer.biases.begin());
                offset += layer.outputs;
            }
        }

        /// <summary>单参数优化器更新（按批调用）。</summary>
        static void ApplyUpdate(std::vector<Float64>& firstMoment,
                                std::vector<Float64>& secondMoment, SizeType index,
                                Float64 gradient, Float64& parameter,
                                const NeuralNetworkOptions& options, UInt32 step)
        {
            switch (options.Optimizer)
            {
                case OptimizerKind::Sgd:
                    parameter -= options.LearningRate * gradient;
                    break;
                case OptimizerKind::Momentum:
                    firstMoment[index] = options.Momentum * firstMoment[index] -
                                         options.LearningRate * gradient;
                    parameter += firstMoment[index];
                    break;
                case OptimizerKind::Adam:
                {
                    const Float64 beta1 = 0.9;
                    const Float64 beta2 = 0.999;
                    firstMoment[index] = beta1 * firstMoment[index] +
                                         (1.0 - beta1) * gradient;
                    secondMoment[index] = beta2 * secondMoment[index] +
                                          (1.0 - beta2) * gradient * gradient;
                    const Float64 correction1 =
                        1.0 - std::pow(beta1, static_cast<Float64>(step));
                    const Float64 correction2 =
                        1.0 - std::pow(beta2, static_cast<Float64>(step));
                    parameter -= options.LearningRate *
                                 (firstMoment[index] / correction1) /
                                 (std::sqrt(secondMoment[index] / correction2) + 1e-8);
                    break;
                }
                default:
                    parameter -= options.LearningRate * gradient;
                    break;
            }
        }

    public:
        /// <summary>构造空模型（Fit 时初始化）。</summary>
        NeuralNetworkModel() = default;

        /// <summary>训练（mini-batch 反向传播 + 早停）。</summary>
        /// <param name="data">训练数据。</param>
        /// <param name="validation">可选验证集（早停依据；空 = 用训练集）。</param>
        /// <param name="options">训练参数。</param>
        void Fit(const MlDataView& data, const MlDataView& validation = MlDataView(),
                 const NeuralNetworkOptions& options = NeuralNetworkOptions())
        {
            const SizeType rows = data.Count();
            const SizeType columns = data.FeatureCount();
            if (rows == 0 || columns == 0)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(
                    "NeuralNetworkModel needs training rows");
            }
            if (options.Task == NeuralTaskKind::Classification && options.ClassCount < 2)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("ClassCount must be >= 2");
            }
            options_ = options;
            lossHistory_.Clear();
            fitted_ = false;

            // ---- 输入标准化统计量 ----------------------------------------------
            inputMean_.assign(columns, 0.0);
            inputStd_.assign(columns, 1.0);
            inputInvStd_.assign(columns, 1.0);
            if (options_.NormalizeInputs)
            {
                for (SizeType row = 0; row < rows; ++row)
                {
                    for (SizeType column = 0; column < columns; ++column)
                    {
                        inputMean_[column] += data.At(row, column);
                    }
                }
                for (SizeType column = 0; column < columns; ++column)
                {
                    inputMean_[column] /= static_cast<Float64>(rows);
                }
                for (SizeType row = 0; row < rows; ++row)
                {
                    for (SizeType column = 0; column < columns; ++column)
                    {
                        const Float64 difference = data.At(row, column) - inputMean_[column];
                        inputStd_[column] += difference * difference;
                    }
                }
                for (SizeType column = 0; column < columns; ++column)
                {
                    inputStd_[column] = std::sqrt(inputStd_[column] /
                                                  static_cast<Float64>(rows));
                    inputInvStd_[column] = inputStd_[column] > 0.0
                                               ? 1.0 / inputStd_[column]
                                               : 0.0;
                }
            }

            // ---- 建层 + 优化器状态 ----------------------------------------------
            std::mt19937 random(options_.Seed);
            layers_.Clear();
            optimizerStates_.Clear();
            SizeType previousWidth = columns;
            for (SizeType i = 0; i < options_.HiddenLayers.Count(); ++i)
            {
                layers_.Add(MakeLayer(previousWidth, options_.HiddenLayers[i], false, random));
                optimizerStates_.Add(OptimizerState());
                previousWidth = options_.HiddenLayers[i];
            }
            const SizeType outputWidth = options_.Task == NeuralTaskKind::Regression
                                             ? 1u
                                             : options_.ClassCount;
            layers_.Add(MakeLayer(previousWidth, outputWidth, true, random));
            optimizerStates_.Add(OptimizerState());
            for (SizeType layerIndex = 0; layerIndex < layers_.Count(); ++layerIndex)
            {
                Layer& layer = layers_[layerIndex];
                OptimizerState& state = optimizerStates_[layerIndex];
                state.weightFirst.assign(layer.weights.size(), 0.0);
                state.biasFirst.assign(layer.outputs, 0.0);
                state.weightSecond.assign(layer.weights.size(), 0.0);
                state.biasSecond.assign(layer.outputs, 0.0);
            }

            // ---- 训练主循环 ------------------------------------------------------
            const SizeType outputCount = outputWidth;
            const SizeType batchSize =
                options_.BatchSize == 0 ? rows : static_cast<SizeType>(options_.BatchSize);
            const UInt32 patience = options_.Patience;
            Float64 bestLoss = 0.0;
            UInt32 stallRounds = 0;
            std::vector<Float64> bestSnapshot;
            UInt32 adamStep = 0;
            epochsRun_ = 0;

            for (UInt32 epoch = 0; epoch < options_.Epochs; ++epoch)
            {
                std::vector<SizeType> order(rows);
                for (SizeType i = 0; i < rows; ++i) { order[i] = i; }
                std::shuffle(order.begin(), order.end(), random);

                // 梯度清零
                for (SizeType layerIndex = 0; layerIndex < layers_.Count(); ++layerIndex)
                {
                    Layer& layer = layers_[layerIndex];
                    std::fill(layer.weightGradients.begin(), layer.weightGradients.end(), 0.0);
                    std::fill(layer.biasGradients.begin(), layer.biasGradients.end(), 0.0);
                }

                Float64 epochLoss = 0.0;
                SizeType batchRows = 0;
                for (SizeType orderIndex = 0; orderIndex < rows; ++orderIndex)
                {
                    const SizeType rowIndex = order[orderIndex];

                    // 前向
                    std::vector<std::vector<Float64>> activations;
                    std::vector<std::vector<Float64>> preActivations;
                    Forward(data.Features(rowIndex), activations, preActivations);
                    const std::vector<Float64>& output = activations.back();

                    // 输出层误差（对预激活/概率的导数）
                    std::vector<Float64> delta(output.size(), 0.0);
                    if (options_.Task == NeuralTaskKind::Regression)
                    {
                        delta[0] = output[0] - data.Label(rowIndex);
                        epochLoss += delta[0] * delta[0];
                    }
                    else
                    {
                        const Float64 labelValue = data.Label(rowIndex) + 0.5;
                        // 标签越界（回归值误传 / 负数编码缺失类）：跳过该样本——
                        // 浮点转 SizeType 的 UB（守卫必须在转换之前），
                        // 且静默当 class 0 训练会污染模型
                        if (!(labelValue >= 0.0) ||
                            labelValue >= static_cast<Float64>(output.size()))
                        {
                            continue;
                        }
                        const SizeType label = static_cast<SizeType>(labelValue);
                        for (SizeType o = 0; o < output.size(); ++o)
                        {
                            delta[o] = output[o] -
                                       (o == label && label < outputCount ? 1.0 : 0.0);
                        }
                        const Float64 probability =
                            label < output.size() ? output[label] : 1e-15;
                        epochLoss -= std::log(probability < 1e-15 ? 1e-15 : probability);
                    }

                    // 反向：把 delta 累积进本层梯度，并向前层传播
                    for (SizeType layerIndex = layers_.Count(); layerIndex-- > 0;)
                    {
                        Layer& layer = layers_[layerIndex];
                        const std::vector<Float64>& inputs = activations[layerIndex];
                        const bool isOutput = layerIndex + 1 == layers_.Count();
                        std::vector<Float64> previousDelta(layer.inputs, 0.0);
                        for (SizeType o = 0; o < layer.outputs; ++o)
                        {
                            Float64 neuronDelta = delta[o];
                            if (!isOutput)
                            {
                                neuronDelta *= ActivateDerivative(
                                    options_.Activation, preActivations[layerIndex][o],
                                    activations[layerIndex + 1][o]);
                            }
                            Float64* weightRow = layer.weights.data() +
                                                 static_cast<SizeType>(o * layer.inputs);
                            Float64* weightGradientRow =
                                layer.weightGradients.data() +
                                static_cast<SizeType>(o * layer.inputs);
                            for (SizeType i = 0; i < layer.inputs; ++i)
                            {
                                weightGradientRow[i] += neuronDelta * inputs[i];
                                previousDelta[i] += neuronDelta * weightRow[i];
                            }
                            layer.biasGradients[o] += neuronDelta;
                        }
                        if (layerIndex > 0)
                        {
                            delta = previousDelta;
                        }
                    }
                    ++batchRows;

                    // 批末：统一应用更新
                    if (batchRows == batchSize || orderIndex + 1 == rows)
                    {
                        const Float64 scale = 1.0 / static_cast<Float64>(batchRows);
                        ++adamStep;
                        for (SizeType layerIndex = 0; layerIndex < layers_.Count();
                             ++layerIndex)
                        {
                            Layer& layer = layers_[layerIndex];
                            OptimizerState& state = optimizerStates_[layerIndex];
                            for (SizeType i = 0; i < layer.weights.size(); ++i)
                            {
                                ApplyUpdate(state.weightFirst, state.weightSecond, i,
                                            layer.weightGradients[i] * scale,
                                            layer.weights[i], options_, adamStep);
                            }
                            for (SizeType o = 0; o < layer.outputs; ++o)
                            {
                                ApplyUpdate(state.biasFirst, state.biasSecond, o,
                                            layer.biasGradients[o] * scale, layer.biases[o],
                                            options_, adamStep);
                            }
                        }
                        batchRows = 0;
                        // 下一批前清零梯度
                        if (orderIndex + 1 < rows)
                        {
                            for (SizeType layerIndex = 0; layerIndex < layers_.Count();
                                 ++layerIndex)
                            {
                                Layer& layer = layers_[layerIndex];
                                std::fill(layer.weightGradients.begin(),
                                          layer.weightGradients.end(), 0.0);
                                std::fill(layer.biasGradients.begin(),
                                          layer.biasGradients.end(), 0.0);
                            }
                        }
                    }
                }
                epochsRun_ = epoch + 1;

                // L2 权重收缩
                if (options_.L2 > 0.0)
                {
                    for (SizeType layerIndex = 0; layerIndex < layers_.Count(); ++layerIndex)
                    {
                        Layer& layer = layers_[layerIndex];
                        for (SizeType i = 0; i < layer.weights.size(); ++i)
                        {
                            layer.weights[i] *= (1.0 - options_.L2);
                        }
                    }
                }

                // 监控损失 + 早停。训练损失直接用训练循环里累积的样本损失
                // （回归 = Σδ²/rows，分类 = 平均交叉熵，与 EvaluateLoss 同口径），
                // 省掉每轮一次的全量前向；验证集仍单独评估。
                const Float64 trainLoss = epochLoss / static_cast<Float64>(rows);
                const Float64 monitorLoss =
                    validation.IsEmpty() ? trainLoss : EvaluateLoss(validation);
                lossHistory_.Add(trainLoss);
                if (epoch == 0 || monitorLoss < bestLoss)
                {
                    bestLoss = monitorLoss;
                    bestSnapshot = Snapshot();
                    stallRounds = 0;
                }
                else
                {
                    ++stallRounds;
                    if (patience != 0 && stallRounds >= patience)
                    {
                        break;
                    }
                }
            }
            if (bestSnapshot.empty() == false)
            {
                Restore(bestSnapshot);
            }
            fitted_ = true;
        }

        /// <summary>预测（回归输出 1 维；分类输出各类概率）。</summary>
        /// <param name="features">特征向量。</param>
        /// <returns>输出向量。</returns>
        [[nodiscard]] Collections::List<Float64> Predict(const MlDataView::Row& features) const
        {
            if (fitted_ == false)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("NeuralNetworkModel is not fitted");
            }
            std::vector<std::vector<Float64>> activations;
            std::vector<std::vector<Float64>> preActivations;
            Forward(features, activations, preActivations);
            Collections::List<Float64> result;
            for (Float64 value : activations.back())
            {
                result.Add(value);
            }
            return result;
        }

        /// <summary>零分配推理：把输出写进调用方缓冲区。</summary>
        /// <remarks>
        /// Predict 每次调用会为每层分配 pre/activated 两个 vector，再拷进
        /// List 返回；批量推理时这些分配会占大头（实测 2 万样本约 4 倍差距）。
        /// 本重载用两块 maxWidth 宽的 scratch 交替复用，输出直接写进 output。
        /// 取舍：调用方要自己准备 scratch（2×maxWidth 个 Float64），换来
        /// 单样本推理零分配；不确定宽度时先用 RequiredScratch() 查询。
        /// </remarks>
        /// <returns>缓冲区足够时返回 true，否则返回 false 且不写输出。</returns>
        [[nodiscard]] bool PredictInto(const MlDataView::Row& features, Float64* output,
                                        SizeType capacity, Float64* scratch,
                                        SizeType scratchFloats) const
        {
            if (fitted_ == false)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("NeuralNetworkModel is not fitted");
            }
            if (output == nullptr || scratch == nullptr || layers_.IsEmpty()) { return false; }
            const SizeType outputWidth = layers_[layers_.Count() - 1].outputs;
            if (capacity < outputWidth) { return false; }
            const SizeType width = MaxLayerWidth();
            if (scratchFloats < width * 2) { return false; }
            const SizeType columns = features.Count();
            if (columns != layers_[0].inputs) { return false; }

            Float64* current = scratch;
            Float64* next = scratch + width;
            const bool normalize = options_.NormalizeInputs;
            for (SizeType i = 0; i < columns; ++i)
            {
                current[i] = features[i];
                if (normalize && i < inputInvStd_.size())
                {
                    current[i] = (current[i] - inputMean_[i]) * inputInvStd_[i];
                }
            }
            const SizeType layers_Count = layers_.Count();
            for (SizeType layerIndex = 0; layerIndex < layers_Count; ++layerIndex)
            {
                const Layer& layer = layers_[layerIndex];
                const bool isOutput = layerIndex + 1 == layers_.Count();
                for (SizeType o = 0; o < layer.outputs; ++o)
                {
                    Float64 sum = layer.biases[o];
                    const Float64* weightRow = layer.weights.data()
                        + static_cast<SizeType>(o * layer.inputs);
                    for (SizeType i = 0; i < layer.inputs; ++i)
                    {
                        sum += weightRow[i] * current[i];
                    }
                    next[o] = sum;
                }
                if (isOutput && options_.Task == NeuralTaskKind::Classification)
                {
                    Float64 maximum = next[0];
                    for (SizeType o = 1; o < layer.outputs; ++o)
                    {
                        maximum = (next[o] > maximum) ? next[o] : maximum;
                    }
                    Float64 total = 0.0;
                    for (SizeType o = 0; o < layer.outputs; ++o)
                    {
                        next[o] = std::exp(next[o] - maximum);
                        total += next[o];
                    }
                    for (SizeType o = 0; o < layer.outputs; ++o) { next[o] /= total; }
                }
                else if (!isOutput)
                {
                    for (SizeType o = 0; o < layer.outputs; ++o)
                    {
                        next[o] = Activate(options_.Activation, next[o]);
                    }
                }
                Float64* swap = current;
                current = next;
                next = swap;
            }
            for (SizeType o = 0; o < outputWidth; ++o) { output[o] = current[o]; }
            return true;
        }

        /// <summary>PredictInto 所需的 scratch 元素数（2×最宽层）。</summary>
        [[nodiscard]] SizeType RequiredScratch() const noexcept
        {
            return MaxLayerWidth() * 2;
        }

        /// <summary>层数（含输出层）。</summary>
        /// <returns>层数。</returns>
        [[nodiscard]] SizeType LayerCount() const noexcept { return layers_.Count(); }

        /// <summary>
        /// 序列化为字节流。只包含**推理所需**的状态：拓扑、权重、偏置、
        /// 输入标准化统计量、任务与激活类型。
        /// </summary>
        /// <remarks>
        /// 不含优化器矩估计与损失历史：加载后可以继续推理，但要继续训练时
        /// 优化器会从零开始（这是有意的取舍——矩估计是训练瞬态，存了会
        /// 让格式随优化器实现细节变化）。
        /// 字节序固定为小端，跨平台可交换。
        /// </remarks>
        /// <returns>字节流；未训练时为空。</returns>
        [[nodiscard]] std::vector<Byte> Serialize() const
        {
            std::vector<Byte> output;
            if (!IsFitted()) { return output; }

            static const char magic[8] = {'A', 'S', 'L', 'M', 'L', 'P', '0', '1'};
            output.insert(output.end(), magic, magic + 8);

            const SizeType layerCount = layers_.Count();
            const SizeType inputDim = layers_[0].inputs;
            AppendUInt32(output, static_cast<UInt32>(layerCount));
            AppendUInt32(output, static_cast<UInt32>(inputDim));
            AppendUInt32(output, static_cast<UInt32>(options_.Task));
            AppendUInt32(output, static_cast<UInt32>(options_.Activation));
            AppendUInt32(output, options_.NormalizeInputs ? 1u : 0u);
            AppendUInt32(output, epochsRun_);

            for (SizeType l = 0; l < layerCount; ++l)
            {
                const Layer& layer = layers_[l];
                AppendUInt32(output, static_cast<UInt32>(layer.inputs));
                AppendUInt32(output, static_cast<UInt32>(layer.outputs));
                for (Float64 weight : layer.weights) { AppendFloat64(output, weight); }
                for (Float64 bias : layer.biases) { AppendFloat64(output, bias); }
            }

            // 标准化统计量：按 inputDim 固定长度写出（未启用时写 0），
            // 这样校验长度时不必分支。
            const bool hasNormalization =
                options_.NormalizeInputs && inputMean_.size() == inputDim &&
                inputInvStd_.size() == inputDim;
            for (SizeType i = 0; i < inputDim; ++i)
            {
                AppendFloat64(output, hasNormalization ? inputMean_[i] : 0.0);
            }
            for (SizeType i = 0; i < inputDim; ++i)
            {
                AppendFloat64(output, hasNormalization ? inputInvStd_[i] : 0.0);
            }

            AppendUInt32(output, 0x4C434D58u);   // "XMLC" 结束标记
            return output;
        }

        /// <summary>从字节流恢复模型。</summary>
        /// <param name="data">字节流。</param>
        /// <param name="length">字节数。</param>
        /// <param name="model">输出模型（成功时被整体替换）。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>成功返回 true。</returns>
        static bool Deserialize(const Byte* data, SizeType length, NeuralNetworkModel& model,
                                String* error = nullptr)
        {
            const auto fail = [error](const char* message)
            {
                if (error != nullptr) { *error = String(message); }
                return false;
            };

            static const char magic[8] = {'A', 'S', 'L', 'M', 'L', 'P', '0', '1'};
            if (data == nullptr || length < 8) { return fail("model stream too short"); }
            if (std::memcmp(data, magic, 8) != 0) { return fail("bad model magic"); }

            SizeType cursor = 8;
            const auto readUInt32 = [&](UInt32& value) -> bool
            {
                if (cursor + 4 > length) { return false; }
                value = static_cast<UInt32>(data[cursor]) |
                        (static_cast<UInt32>(data[cursor + 1]) << 8) |
                        (static_cast<UInt32>(data[cursor + 2]) << 16) |
                        (static_cast<UInt32>(data[cursor + 3]) << 24);
                cursor += 4;
                return true;
            };
            const auto readFloat64 = [&](Float64& value) -> bool
            {
                if (cursor + 8 > length) { return false; }
                UInt64 bits = 0;
                for (int i = 0; i < 8; ++i)
                {
                    bits |= static_cast<UInt64>(data[cursor + static_cast<SizeType>(i)])
                            << (8 * i);
                }
                std::memcpy(&value, &bits, sizeof(value));
                cursor += 8;
                return true;
            };

            UInt32 layerCount = 0;
            UInt32 inputDim = 0;
            UInt32 taskKind = 0;
            UInt32 activationKind = 0;
            UInt32 normalize = 0;
            UInt32 epochsRun = 0;
            if (!readUInt32(layerCount) || !readUInt32(inputDim) || !readUInt32(taskKind) ||
                !readUInt32(activationKind) || !readUInt32(normalize) || !readUInt32(epochsRun))
            {
                return fail("truncated model header");
            }
            if (layerCount == 0 || layerCount > 64)
            {
                return fail("implausible layer count");
            }

            NeuralNetworkModel restored;
            for (UInt32 l = 0; l < layerCount; ++l)
            {
                UInt32 inputs = 0;
                UInt32 outputs = 0;
                if (!readUInt32(inputs) || !readUInt32(outputs))
                {
                    return fail("truncated layer descriptor");
                }
                if (inputs == 0 || outputs == 0 || inputs > 100000u || outputs > 100000u)
                {
                    return fail("implausible layer shape");
                }
                Layer layer;
                layer.inputs = inputs;
                layer.outputs = outputs;
                const SizeType weightCount = static_cast<SizeType>(inputs) * outputs;
                layer.weights.resize(weightCount);
                layer.biases.resize(outputs);
                layer.weightGradients.assign(weightCount, 0.0);
                layer.biasGradients.assign(outputs, 0.0);
                for (SizeType i = 0; i < weightCount; ++i)
                {
                    if (!readFloat64(layer.weights[i])) { return fail("truncated weights"); }
                }
                for (SizeType i = 0; i < outputs; ++i)
                {
                    if (!readFloat64(layer.biases[i])) { return fail("truncated biases"); }
                }
                restored.layers_.Add(std::move(layer));
            }

            restored.inputMean_.assign(inputDim, 0.0);
            restored.inputStd_.assign(inputDim, 1.0);
            restored.inputInvStd_.assign(inputDim, 1.0);
            for (SizeType i = 0; i < inputDim; ++i)
            {
                if (!readFloat64(restored.inputMean_[i])) { return fail("truncated normalization"); }
            }
            for (SizeType i = 0; i < inputDim; ++i)
            {
                if (!readFloat64(restored.inputInvStd_[i])) { return fail("truncated normalization"); }
                const Float64 inverse = restored.inputInvStd_[i];
                restored.inputStd_[i] = inverse != 0.0 ? 1.0 / inverse : 1.0;
            }

            UInt32 trailer = 0;
            if (!readUInt32(trailer)) { return fail("truncated trailer"); }
            if (trailer != 0x4C434D58u) { return fail("bad model trailer"); }
            if (cursor != length) { return fail("trailing bytes in model stream"); }

            // 重建选项：隐藏层拓扑由层的输出维度推出（最后一层是输出层）。
            restored.options_ = NeuralNetworkOptions();
            restored.options_.Task = taskKind == 1 ? NeuralTaskKind::Classification
                                                   : NeuralTaskKind::Regression;
            restored.options_.Activation = static_cast<ActivationKind>(activationKind);
            restored.options_.NormalizeInputs = normalize != 0;
            for (SizeType l = 0; l + 1 < restored.layers_.Count(); ++l)
            {
                restored.options_.HiddenLayers.Add(restored.layers_[l].outputs);
            }
            restored.options_.ClassCount = restored.layers_.Count() != 0
                                               ? restored.layers_[restored.layers_.Count() - 1].outputs
                                               : 1;
            restored.epochsRun_ = epochsRun;
            restored.fitted_ = true;
            restored.lossHistory_.Clear();

            model = std::move(restored);
            if (error != nullptr) { error->Clear(); }
            return true;
        }

        /// <summary>分类预测标签（回归返回预测值）。</summary>
        /// <param name="features">特征向量。</param>
        /// <returns>标签。</returns>
        [[nodiscard]] Float64 PredictLabel(const MlDataView::Row& features) const
        {
            // 小网络走栈缓冲，避免 Predict 的 List 分配；超宽时回退到通用路径。
            constexpr SizeType StackWidth = 256;
            const SizeType width = MaxLayerWidth();
            if (layers_.IsEmpty() || width * 2 > StackWidth)
            {
                const Collections::List<Float64> output = Predict(features);
                if (options_.Task == NeuralTaskKind::Regression) { return output[0]; }
                SizeType best = 0;
                for (SizeType i = 1; i < output.Count(); ++i)
                {
                    if (output[i] > output[best]) { best = i; }
                }
                return static_cast<Float64>(best);
            }
            Float64 scratch[StackWidth] = {};
            Float64 output[StackWidth] = {};
            const SizeType outputWidth = layers_[layers_.Count() - 1].outputs;
            if (!PredictInto(features, output, StackWidth, scratch, StackWidth))
            {
                return 0.0;
            }
            if (options_.Task == NeuralTaskKind::Regression) { return output[0]; }
            SizeType best = 0;
            for (SizeType i = 1; i < outputWidth; ++i)
            {
                if (output[i] > output[best]) { best = i; }
            }
            return static_cast<Float64>(best);
        }

        /// <summary>训练损失历史。</summary>
        /// <returns>每轮平均训练损失。</returns>
        [[nodiscard]] const Collections::List<Float64>& LossHistory() const noexcept
        {
            return lossHistory_;
        }

        /// <summary>实际训练轮数（早停后小于 Epochs）。</summary>
        /// <returns>轮数。</returns>
        [[nodiscard]] UInt32 EpochsRun() const noexcept
        {
            return epochsRun_;
        }

        /// <summary>是否已完成 Fit。</summary>
        /// <returns>已训练返回 true。</returns>
        [[nodiscard]] bool IsFitted() const noexcept
        {
            return fitted_;
        }
    };

    /// <summary>网格搜索：对"参数提供者"枚举组合，返回得分最高的配置。</summary>
    /// <typeparam name="TModel">模型类型（须有 Fit/Predict 能力与默认构造）。</typeparam>
    /// <remarks>
    /// 由于各模型参数类型不同，GridSearch 用回调解耦：调用方提供
    /// <c>trial(index) → 是否继续</c> 的枚举骨架与评分逻辑，本类只负责
    /// 组合枚举（笛卡尔积）与最优索引追踪。
    /// </remarks>
    class GridSearch final
    {
    public:
        /// <summary>构造 <c>GridSearch</c>：按参数初始化实例。</summary>
        GridSearch() = delete;

        /// <summary>对若干候选值列表做笛卡尔积枚举，逐组合回调评分。</summary>
        /// <typeparam name="T">候选值类型。</typeparam>
        /// <param name="candidates">每个超参数的候选值列表。</param>
        /// <param name="score">
        /// 评分回调：入参是各超参数的当前下标组合；返回分数（越大越好）。
        /// </param>
        /// <returns>最优组合的下标（长度 = candidates.Count()）与最优分数。</returns>
        template <typename T>
        [[nodiscard]] static std::pair<Collections::List<SizeType>, Float64> Search(
            const Collections::List<Collections::List<T>>& candidates,
            const std::function<Float64(const Collections::List<SizeType>&)>& score)
        {
            Collections::List<SizeType> best;
            Float64 bestScore = -1e308;
            const SizeType dimensions = candidates.Count();
            Collections::List<SizeType> indices;
            for (SizeType i = 0; i < dimensions; ++i)
            {
                indices.Add(0);
                if (candidates[i].IsEmpty())
                {
                    return std::make_pair(indices, bestScore == -1e308 ? 0.0 : bestScore);
                }
            }
            const SizeType total = TotalCombinations(candidates);
            for (SizeType combination = 0; combination < total; ++combination)
            {
                const Float64 current = score(indices);
                if (current > bestScore)
                {
                    bestScore = current;
                    best = indices;
                }
                // 进位到下一组合
                for (SizeType digit = dimensions; digit-- > 0;)
                {
                    indices[digit] += 1;
                    if (indices[digit] < candidates[digit].Count())
                    {
                        break;
                    }
                    indices[digit] = 0;
                }
            }
            return std::make_pair(best, bestScore);
        }

    private:
        /// <summary>组合总数。</summary>
        template <typename T>
        [[nodiscard]] static SizeType TotalCombinations(
            const Collections::List<Collections::List<T>>& candidates)
        {
            SizeType total = 1;
            for (SizeType i = 0; i < candidates.Count(); ++i)
            {
                total *= candidates[i].Count();
            }
            return total;
        }
    };
}  // namespace ASL::MachineLearning
