#pragma once

// ============================================================================
//  ASL/MachineLearning/GaussianMixture.h
//  一维高斯混合模型：EM 训练、对数似然与硬分类
//
//  背景
//  --------------------------------------------------------------------------
//  一维数据的多峰分布（传感器读数、时长、金额）常用 GMM 建模：
//      p(x) = Σ_k w_k · N(x | μ_k, σ_k²)。
//  EM 交替计算责任度（E）与加权矩（M），每轮对数似然单调不降。
//  本模块面向教学与小规模拟合：确定性初始化（分位数均值）、方差下限、
//  空组件重播种，结果可复现。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 组件数 k 必须 1..数据点数；数据必须非空且全部有限；
//  * 方差下限 1e-9，避免单点组件导致密度无穷；
//  * 收敛条件：对数似然提升 < tolerance 或达到最大迭代次数；
//  * Predict 返回后验概率最大的组件；权重为 0 的组件不会被选中；
//  * 组件顺序与初始化有关，不保证按均值排序（测试可自行排序比较）。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace ASL::MachineLearning
{
    /// <summary>一维高斯组件。</summary>
    struct GaussianComponent final
    {
        /// <summary>混合权重。</summary>
        Float64 Weight = 0.0;
        /// <summary>均值。</summary>
        Float64 Mean = 0.0;
        /// <summary>方差。</summary>
        Float64 Variance = 0.0;
    };

    /// <summary>一维高斯混合模型。</summary>
    class GaussianMixture final
    {
    public:
        /// <summary>构造；k 非法时 Fit 会失败。</summary>
        GaussianMixture(SizeType componentCount, SizeType maximumIterations = 200,
                        Float64 tolerance = 1e-7)
            : componentCount_(componentCount),
              maximumIterations_(maximumIterations),
              tolerance_((tolerance > 0.0) ? tolerance : 1e-7)
        {
        }

        /// <summary>拟合数据。</summary>
        bool Fit(const std::vector<Float64>& data)
        {
            fitted_ = false;
            components_.clear();
            if (componentCount_ == 0 || data.empty()
                || componentCount_ > data.size())
            {
                return false;
            }
            for (const Float64 value : data)
            {
                if (!std::isfinite(value))
                {
                    return false;
                }
            }
            std::vector<Float64> sorted = data;
            std::sort(sorted.begin(), sorted.end());
            Float64 globalMean = 0.0;
            for (const Float64 value : sorted)
            {
                globalMean += value;
            }
            globalMean /= static_cast<Float64>(sorted.size());
            Float64 globalVariance = 0.0;
            for (const Float64 value : sorted)
            {
                const Float64 delta = value - globalMean;
                globalVariance += delta * delta;
            }
            globalVariance /= static_cast<Float64>(sorted.size());
            if (globalVariance < 1e-12)
            {
                globalVariance = 1e-12;
            }

            components_.assign(componentCount_, GaussianComponent{});
            for (SizeType component = 0; component < componentCount_; ++component)
            {
                const SizeType index = std::min(
                    sorted.size() - 1,
                    (sorted.size() * (component * 2 + 1)) / (componentCount_ * 2));
                components_[component].Weight =
                    1.0 / static_cast<Float64>(componentCount_);
                components_[component].Mean = sorted[index];
                components_[component].Variance = globalVariance;
            }

            std::vector<Float64> responsibilities(componentCount_, 0.0);
            Float64 previousLikelihood = -std::numeric_limits<Float64>::infinity();
            for (SizeType iteration = 0; iteration < maximumIterations_;
                 ++iteration)
            {
                const Float64 likelihood = LogLikelihood(data);
                if (std::isfinite(previousLikelihood)
                    && likelihood - previousLikelihood < tolerance_)
                {
                    break;
                }
                previousLikelihood = likelihood;

                std::vector<Float64> weights(componentCount_, 0.0);
                std::vector<Float64> means(componentCount_, 0.0);
                std::vector<Float64> variances(componentCount_, 0.0);
                for (const Float64 value : data)
                {
                    Float64 total = 0.0;
                    for (SizeType component = 0; component < componentCount_;
                         ++component)
                    {
                        responsibilities[component] = Posterior(
                            components_[component], value);
                        total += responsibilities[component];
                    }
                    if (total <= 0.0)
                    {
                        total = 1.0;
                    }
                    for (SizeType component = 0; component < componentCount_;
                         ++component)
                    {
                        const Float64 weight = responsibilities[component] / total;
                        weights[component] += weight;
                        means[component] += weight * value;
                        variances[component] += weight * value * value;
                    }
                }
                const Float64 count = static_cast<Float64>(data.size());
                for (SizeType component = 0; component < componentCount_;
                     ++component)
                {
                    components_[component].Weight = weights[component] / count;
                    if (weights[component] <= 1e-12)
                    {
                        // 空组件：放回一个确定性位置，保持总权重。
                        components_[component].Weight =
                            1e-6 / static_cast<Float64>(componentCount_);
                        components_[component].Mean =
                            sorted[component % sorted.size()];
                        components_[component].Variance = globalVariance;
                        continue;
                    }
                    const Float64 mean = means[component] / weights[component];
                    Float64 variance =
                        variances[component] / weights[component] - mean * mean;
                    if (variance < 1e-9)
                    {
                        variance = 1e-9;
                    }
                    components_[component].Mean = mean;
                    components_[component].Variance = variance;
                }
                NormalizeWeights();
            }
            fitted_ = true;
            return true;
        }

        /// <summary>是否已拟合。</summary>
        [[nodiscard]] bool Fitted() const noexcept { return fitted_; }

        /// <summary>组件参数。</summary>
        [[nodiscard]] const std::vector<GaussianComponent>& Components() const noexcept
        {
            return components_;
        }

        /// <summary>数据对数似然。</summary>
        [[nodiscard]] Float64 LogLikelihood(
            const std::vector<Float64>& data) const
        {
            if (components_.empty() || data.empty())
            {
                return -std::numeric_limits<Float64>::infinity();
            }
            Float64 total = 0.0;
            for (const Float64 value : data)
            {
                Float64 sum = 0.0;
                for (const GaussianComponent& component : components_)
                {
                    sum += component.Weight * Density(component, value);
                }
                total += std::log(std::max(sum, 1e-300));
            }
            return total;
        }

        /// <summary>硬分类：返回后验最大的组件。</summary>
        [[nodiscard]] SizeType Predict(Float64 value) const noexcept
        {
            SizeType best = 0;
            Float64 bestScore = -1.0;
            const SizeType components_Size = components_.size();
            for (SizeType component = 0; component < components_Size;
                 ++component)
            {
                const Float64 score = components_[component].Weight
                                      * Density(components_[component], value);
                if (score > bestScore)
                {
                    best = component;
                    bestScore = score;
                }
            }
            return best;
        }

    private:
        /// <summary>高斯密度。</summary>
        [[nodiscard]] static Float64 Density(
            const GaussianComponent& component, Float64 value) noexcept
        {
            const Float64 variance =
                (component.Variance > 1e-9) ? component.Variance : 1e-9;
            const Float64 delta = value - component.Mean;
            return std::exp(-0.5 * delta * delta / variance)
                   / std::sqrt(6.283185307179586 * variance);
        }

        /// <summary>后验（未归一化）。</summary>
        [[nodiscard]] static Float64 Posterior(
            const GaussianComponent& component, Float64 value) noexcept
        {
            return component.Weight * Density(component, value);
        }

        /// <summary>权重归一化。</summary>
        void NormalizeWeights()
        {
            Float64 total = 0.0;
            for (const GaussianComponent& component : components_)
            {
                total += component.Weight;
            }
            if (total <= 0.0)
            {
                return;
            }
            for (GaussianComponent& component : components_)
            {
                component.Weight /= total;
            }
        }

        std::vector<GaussianComponent> components_;
        SizeType componentCount_ = 1;
        SizeType maximumIterations_ = 200;
        Float64 tolerance_ = 1e-7;
        bool fitted_ = false;
    };
}  // namespace ASL::MachineLearning
