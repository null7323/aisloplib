#pragma once

// ============================================================================
//  ASL/MachineLearning/Bandits.h
//  多臂老虎机：ε-greedy / UCB1 / Thompson 采样（Beta-Bernoulli）
//
//  背景
//  --------------------------------------------------------------------------
//  推荐、A/B 测试、超参数搜索都要在「探索」与「利用」之间取舍。本模块提供
//  三种经典策略的确定性实现（自带可复现的 PRNG），奖励范围按 [0,1] 约定：
//    * ε-greedy：以 ε 概率均匀探索，否则选经验均值最高的臂；
//    * UCB1：先各试一次，再选 mean + c·sqrt(ln N / n_i)，c 默认 sqrt(2)；
//    * Thompson：维护 Beta(1+Σr, 1+Σ(1−r)) 后验，每轮采样一次并选最大者。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * Update 的奖励必须在 [0,1] 且有限；越界/NaN 的更新被忽略（不计入拉杆数）；
//  * SelectArm 返回臂下标；没有可用臂（armCount==0）时返回 0，Update 忽略；
//  * 同一 seed 下选择序列完全确定，便于回归测试；
//  * Thompson 的 Beta 采样用 Marsaglia–Tsang gamma + Box–Muller 正态，
//    形状参数始终 ≥1（先验为 1，奖励非负）。
//
//  复杂度
//  --------------------------------------------------------------------------
//  SelectArm：ε-greedy/UCB1 O(臂数)，Thompson O(臂数 × 采样常数)；
//  Update O(1)。除固定大小的统计数组外不再分配。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace ASL::MachineLearning
{
    /// <summary>老虎机策略。</summary>
    enum class BanditPolicy : UInt8
    {
        /// <summary>枚举值 <c>EpsilonGreedy</c>。</summary>
        EpsilonGreedy = 0,
        /// <summary>枚举值 <c>Ucb1</c>。</summary>
        Ucb1 = 1,
        /// <summary>枚举值 <c>ThompsonSampling</c>。</summary>
        ThompsonSampling = 2
    };

    /// <summary>策略参数。</summary>
    struct BanditOptions final
    {
        /// <summary>ε-greedy 的探索概率（0..1）。</summary>
        Float64 Epsilon = 0.1;
        /// <summary>UCB1 的探索系数。</summary>
        Float64 ExplorationConstant = 1.4142135623730951;
    };

    /// <summary>单臂统计。</summary>
    struct BanditArmStatistics final
    {
        /// <summary>被选择的次数。</summary>
        SizeType Pulls = 0;
        /// <summary>累计奖励。</summary>
        Float64 TotalReward = 0.0;
        /// <summary>经验均值（未拉过为 0）。</summary>
        [[nodiscard]] Float64 Mean() const noexcept
        {
            return (Pulls == 0) ? 0.0
                                : TotalReward / static_cast<Float64>(Pulls);
        }
    };

    /// <summary>多臂老虎机智能体。</summary>
    class MultiArmedBandit final
    {
    public:
        /// <summary>构造；armCount 为 0 时对象仍可安全调用。</summary>
        MultiArmedBandit(SizeType armCount, BanditPolicy policy,
                         BanditOptions options = BanditOptions{},
                         UInt64 seed = 0x9E3779B97F4A7C15ull)
            : policy_(policy), options_(options), random_(seed)
        {
            arms_.resize(armCount);
            alpha_.assign(armCount, 1.0);
            beta_.assign(armCount, 1.0);
        }

        /// <summary>臂数。</summary>
        [[nodiscard]] SizeType ArmCount() const noexcept { return arms_.size(); }

        /// <summary>总拉杆数。</summary>
        [[nodiscard]] SizeType TotalPulls() const noexcept { return totalPulls_; }

        /// <summary>策略。</summary>
        [[nodiscard]] BanditPolicy Policy() const noexcept { return policy_; }

        /// <summary>单臂统计；越界返回空统计的引用安全副本。</summary>
        [[nodiscard]] BanditArmStatistics Statistics(SizeType arm) const
        {
            if (arm >= arms_.size())
            {
                return BanditArmStatistics{};
            }
            return arms_[arm];
        }

        /// <summary>选择下一个臂。</summary>
        [[nodiscard]] SizeType SelectArm()
        {
            if (arms_.empty())
            {
                return 0;
            }
            switch (policy_)
            {
            case BanditPolicy::Ucb1:
                return SelectUcb1();
            case BanditPolicy::ThompsonSampling:
                return SelectThompson();
            case BanditPolicy::EpsilonGreedy:
            default:
                return SelectEpsilonGreedy();
            }
        }

        /// <summary>更新被选臂的统计；非法奖励被忽略。</summary>
        void Update(SizeType arm, Float64 reward) noexcept
        {
            if (arm >= arms_.size() || !std::isfinite(reward)
                || reward < 0.0 || reward > 1.0)
            {
                return;
            }
            BanditArmStatistics& statistics = arms_[arm];
            ++statistics.Pulls;
            statistics.TotalReward += reward;
            ++totalPulls_;
            if (policy_ == BanditPolicy::ThompsonSampling)
            {
                alpha_[arm] += reward;
                beta_[arm] += 1.0 - reward;
            }
        }

        /// <summary>全部单臂统计。</summary>
        [[nodiscard]] const std::vector<BanditArmStatistics>& Statistics() const noexcept
        {
            return arms_;
        }

    private:
        /// <summary>均匀分布 (0,1)。</summary>
        [[nodiscard]] Float64 Uniform() noexcept
        {
            // xorshift64*，再取高 53 位映射到 (0,1)。
            random_ ^= random_ >> 12;
            random_ ^= random_ << 25;
            random_ ^= random_ >> 27;
            const UInt64 value = random_ * 0x2545F4914F6CDD1Dull;
            return (static_cast<Float64>(value >> 11) + 0.5)
                   * (1.0 / 9007199254740992.0);
        }

        /// <summary>标准正态（Box–Muller）。</summary>
        [[nodiscard]] Float64 StandardNormal() noexcept
        {
            const Float64 u1 = Uniform();
            const Float64 u2 = Uniform();
            return std::sqrt(-2.0 * std::log(u1))
                   * std::cos(6.283185307179586 * u2);
        }

        /// <summary>Gamma(shape, 1) 采样，shape ≥ 1（Marsaglia–Tsang）。</summary>
        [[nodiscard]] Float64 SampleGamma(Float64 shape) noexcept
        {
            const Float64 d = shape - 1.0 / 3.0;
            const Float64 c = 1.0 / std::sqrt(9.0 * d);
            for (;;)
            {
                Float64 x = 0.0;
                Float64 v = 0.0;
                do
                {
                    x = StandardNormal();
                    v = 1.0 + c * x;
                } while (v <= 0.0);
                v = v * v * v;
                const Float64 u = Uniform();
                const Float64 x2 = x * x;
                if (u < 1.0 - 0.0331 * x2 * x2)
                {
                    return d * v;
                }
                if (std::log(u) < 0.5 * x2 + d * (1.0 - v + std::log(v)))
                {
                    return d * v;
                }
            }
        }

        /// <summary>Beta(a,b) 采样，a,b ≥ 1。</summary>
        [[nodiscard]] Float64 SampleBeta(Float64 a, Float64 b) noexcept
        {
            const Float64 left = SampleGamma(a);
            const Float64 right = SampleGamma(b);
            const Float64 sum = left + right;
            return (sum > 0.0) ? left / sum : 0.5;
        }

        /// <summary>最大经验均值；并列取最小下标。</summary>
        [[nodiscard]] SizeType GreedyArm() const noexcept
        {
            SizeType best = 0;
            Float64 bestMean = arms_[0].Mean();
            for (SizeType index = 1; index < arms_.size(); ++index)
            {
                const Float64 mean = arms_[index].Mean();
                if (mean > bestMean)
                {
                    best = index;
                    bestMean = mean;
                }
            }
            return best;
        }

        /// <summary>ε-greedy 选择。</summary>
        [[nodiscard]] SizeType SelectEpsilonGreedy() noexcept
        {
            const Float64 epsilon = std::clamp(options_.Epsilon, 0.0, 1.0);
            if (Uniform() < epsilon)
            {
                return static_cast<SizeType>(
                    Uniform() * static_cast<Float64>(arms_.size()))
                       % arms_.size();
            }
            return GreedyArm();
        }

        /// <summary>UCB1 选择。</summary>
        [[nodiscard]] SizeType SelectUcb1() const noexcept
        {
            const SizeType arms_Size = arms_.size();
            for (SizeType index = 0; index < arms_Size; ++index)
            {
                if (arms_[index].Pulls == 0)
                {
                    return index;
                }
            }
            const Float64 total = static_cast<Float64>(totalPulls_);
            const Float64 constant = (options_.ExplorationConstant > 0.0)
                                         ? options_.ExplorationConstant
                                         : 0.0;
            SizeType best = 0;
            Float64 bestScore = -std::numeric_limits<Float64>::infinity();
            for (SizeType index = 0; index < arms_.size(); ++index)
            {
                const Float64 pulls = static_cast<Float64>(arms_[index].Pulls);
                const Float64 score = arms_[index].Mean()
                                      + constant
                                            * std::sqrt(std::log(total) / pulls);
                if (score > bestScore)
                {
                    best = index;
                    bestScore = score;
                }
            }
            return best;
        }

        /// <summary>Thompson 选择。</summary>
        [[nodiscard]] SizeType SelectThompson() noexcept
        {
            SizeType best = 0;
            Float64 bestSample = -1.0;
            for (SizeType index = 0; index < arms_.size(); ++index)
            {
                const Float64 sample = SampleBeta(alpha_[index], beta_[index]);
                if (sample > bestSample)
                {
                    best = index;
                    bestSample = sample;
                }
            }
            return best;
        }

        std::vector<BanditArmStatistics> arms_;
        std::vector<Float64> alpha_;
        std::vector<Float64> beta_;
        BanditPolicy policy_ = BanditPolicy::EpsilonGreedy;
        BanditOptions options_{};
        UInt64 random_ = 0x9E3779B97F4A7C15ull;
        SizeType totalPulls_ = 0;
    };
}  // namespace ASL::MachineLearning
