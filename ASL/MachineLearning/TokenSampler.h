#pragma once

// ============================================================================
//  ASL/MachineLearning/TokenSampler.h
//  LLM 解码采样：temperature / top-k / top-p（nucleus）+ 确定性 RNG
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  语言模型输出 logits 后需要选 token。贪心会重复，纯随机又失控；temperature
//  调节分布平坦度，top-k 截断长尾，top-p 保留累积概率达到阈值的最小集合。
//  本模块把三者组合成一个无分配（除候选索引外）的采样器，RNG 可播种复现。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * temperature ≤0 直接退化为 argmax；
//  * 先按缩放后的 logit 降序排序，平局按 token 下标升序，保证确定性；
//  * top-k=0 表示不截断；top-p<=0 或 >=1 表示不截断；
//  * softmax 先减最大值防溢出；采样用 splitmix64 的 53 位均匀数；
//  * Sample 只使用有限 logits；NaN/Inf 不在契约内。
//
//  边界
//  --------------------------------------------------------------------------
//  * count=0 返回 0；top-k 大于 count 时按 count 处理；
//  * top-p 截断后至少保留一个候选；
//  * 采样器状态随每次 Sample 前进，复制采样器会复制 RNG 状态。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace ASL::MachineLearning
{
    /// <summary>采样参数。</summary>
    struct TokenSamplingOptions final
    {
        /// <summary>温度；≤0 表示贪心。</summary>
        Float64 Temperature = 1.0;
        /// <summary>top-k；0 表示不截断。</summary>
        UInt32 TopK = 0;
        /// <summary>top-p；≤0 或 ≥1 表示不截断。</summary>
        Float64 TopP = 1.0;
    };

    /// <summary>确定性 token 采样器。</summary>
    class TokenSampler final
    {
    private:
        UInt64 state_;

        /// <summary>splitmix64。</summary>
        [[nodiscard]] UInt64 NextBits() noexcept
        {
            state_ += 0x9E3779B97F4A7C15ull;
            UInt64 value = state_;
            value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ull;
            value = (value ^ (value >> 27)) * 0x94D049BB133111EBull;
            return value ^ (value >> 31);
        }

    public:
        /// <summary>构造采样器。</summary>
        /// <param name="seed">随机种子。</param>
        explicit TokenSampler(UInt64 seed = 0x123456789ABCDEFull) noexcept
            : state_(seed)
        {}

        /// <summary>下一个 [0,1) 均匀数。</summary>
        [[nodiscard]] Float64 NextUniform() noexcept
        {
            return static_cast<Float64>(NextBits() >> 11) * (1.0 / 9007199254740992.0);
        }

        /// <summary>按 logits 采样一个 token。</summary>
        /// <param name="logits">logits 数组。</param>
        /// <param name="count">token 数。</param>
        /// <param name="options">采样参数。</param>
        /// <returns>token 下标。</returns>
        [[nodiscard]] UInt32 Sample(const Float64* logits, SizeType count,
                                    const TokenSamplingOptions& options)
        {
            if (logits == nullptr || count == 0) { return 0; }
            if (options.Temperature <= 0.0)
            {
                SizeType best = 0;
                for (SizeType i = 1; i < count; ++i)
                {
                    if (logits[i] > logits[best]) { best = i; }
                }
                return static_cast<UInt32>(best);
            }

            std::vector<UInt32> candidates(count);
            for (SizeType i = 0; i < count; ++i)
            {
                candidates[i] = static_cast<UInt32>(i);
            }
            const Float64 inverseTemperature = 1.0 / options.Temperature;
            std::stable_sort(candidates.begin(), candidates.end(),
                             [&](UInt32 left, UInt32 right)
                             {
                                 return logits[left] > logits[right];
                             });

            if (options.TopK > 0 && options.TopK < candidates.size())
            {
                candidates.resize(options.TopK);
            }

            // softmax（减最大值）。
            const Float64 maximum = logits[candidates[0]] * inverseTemperature;
            Float64 sum = 0.0;
            std::vector<Float64> probabilities(candidates.size(), 0.0);
            for (SizeType i = 0; i < candidates.size(); ++i)
            {
                const Float64 value = std::exp(
                    logits[candidates[i]] * inverseTemperature - maximum);
                probabilities[i] = value;
                sum += value;
            }

            // top-p：保留累积概率达到阈值的最小前缀。
            SizeType keep = candidates.size();
            if (options.TopP > 0.0 && options.TopP < 1.0 && sum > 0.0)
            {
                Float64 cumulative = 0.0;
                for (SizeType i = 0; i < candidates.size(); ++i)
                {
                    cumulative += probabilities[i] / sum;
                    if (cumulative >= options.TopP)
                    {
                        keep = i + 1;
                        break;
                    }
                }
            }

            Float64 keptSum = 0.0;
            for (SizeType i = 0; i < keep; ++i) { keptSum += probabilities[i]; }
            if (keptSum <= 0.0) { return candidates[0]; }
            Float64 target = NextUniform() * keptSum;
            for (SizeType i = 0; i < keep; ++i)
            {
                target -= probabilities[i];
                if (target < 0.0) { return candidates[i]; }
            }
            return candidates[keep - 1];
        }
    };
}  // namespace ASL::MachineLearning
