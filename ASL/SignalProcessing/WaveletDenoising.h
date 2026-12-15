#pragma once

// ============================================================================
//  ASL/SignalProcessing/WaveletDenoising.h
//  WaveletDenoising —— 小波阈值去噪（VisuShrink / SureShrink / BayesShrink）
//
//  覆盖范围
//  --------------------------------------------------------------------------
//  对采样信号做多层 DWT 分解 → 估计噪声标准差 → 对细节系数施加阈值 →
//  重构。三种阈值选取规则（第 77 轮起全部内建）：
//
//  * VisuShrink（Donoho & Johnstone，默认）：全局阈值
//        λ = σ · √(2 · ln N)
//    其中 N 为样本总数；σ 由最细层细节系数的 MAD（中位绝对偏差）估计：
//        σ = median(|d₁|) / 0.6745
//    （0.6745 = Φ⁻¹(3/4)，正态分布下使 MAD 成为 σ 的相合估计。）
//
//  * SureShrink（Donoho & Johnstone 1995）：逐层阈值——对每层细节系数
//    最小化 Stein 无偏风险估计
//        SURE(λ) = Σᵢ min(|wᵢ|, λ)² + 2·#{|wᵢ| > λ} − N
//    最优 λ 必落在某个 |wᵢ| 或层上限 λ_univ 处（目标函数的分段抛物线
//    只在这些点改变形状），因此直接在去重后的 {|wᵢ|} ∪ {λ_univ} 候选集
//    上精确求 min，而不是网格扫描。按 DJ 式 (8) 混合规则：搜索域限制在
//    (0, λ_univ]（λ_univ = σ·√(2 ln N)，σ 用噪声标准差而非逐层 MAD——
//    信号主导层的逐层 MAD 会被抬高、放过过收缩阈值）；整层系数远小于
//    噪声（极端稀疏测试 s²_d ≤ −(log₂N)^{3/2}/√N）或 SURE 不优于恒等时
//    退回 λ_univ。已知局限：SURE 假设系数零均值高斯，对"少数大信号
//    系数"的平滑信号层（如带限正弦）天然偏激进——这类信号建议用
//    BayesShrink。
//
//  * BayesShrink（Chang, Yu & Vetterli 2000）：逐层阈值
//        λ_j = σ_ε² / σ_X,j，  σ_X,j = √(max(σ_j² − σ_ε², 0))
//    其中 σ_ε 为噪声标准差（最细层 MAD 估计），σ_j 为第 j 层系数的
//    鲁棒标准差（MAD/0.6745）。σ_X,j = 0（该层是纯噪声）时退回
//    λ_univ = σ_ε·√(2 ln N_j)。
//
//  设计取舍
//  --------------------------------------------------------------------------
//  1. 阈值只作用于**细节系数**，最深层近似系数原样保留——近似承载信号
//     的低频主体，对它阈值化会直接削掉信号本身。
//  2. 软阈值（收缩 |x|-λ，符号不变）比硬阈值（|x|<λ 置零）多一个偏置
//     但无伪吉布斯震荡；两种都提供，默认软阈值。
//  3. 乘子 ThresholdScale（默认 1.0）让调用方可以收紧/放宽 λ：
//     去噪强度与信号保真之间的旋钮。0 即完全重构（等于恒等变换）。
//  4. σ 估计**不用**已知真实噪声——那在真实场景里拿不到；MAD 是
//     鲁棒的标准估计。若调用方已知 σ，可先用 EstimateNoiseSigma 对照。
//  5. 无效参数（空输入 / 奇数长度 / 层数不整除）返回 Success=false 的
//     结果而不是抛异常——与本门类 DaubechiesWavelet 的"空 List 即无效"
//     约定相比，结构化结果能让调用方区分"输入不合法"与"去噪失败原因"。
//  6. SureShrink/BayesShrink 是**逐层**阈值，WaveletDenoiseResult::
//     LevelThresholds 按 d_L → d_1 顺序给出每层实际使用的 λ。
//
//  与其他模块的边界
//  --------------------------------------------------------------------------
//  * 只依赖 DaubechiesWavelet（db2/db4）；Haar 用 DaubechiesWavelet 无法
//    表达（消失矩 1），如需 Haar 去噪可另接 Transforms::HaarMultiLevel；
//  * 纯 CPU、无随机数、无平台分支；header-only。
// ============================================================================

#include "DaubechiesWavelet.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace ASL::SignalProcessing
{
    /// <summary>阈值函数类型（收缩方式）。</summary>
    enum class ThresholdKind : UInt8
    {
        /// <summary>软阈值：|x| ≤ λ 置零，否则收缩为 sign(x)·(|x|-λ)。</summary>
        Soft = 0,
        /// <summary>硬阈值：|x| ≤ λ 置零，否则原样保留。</summary>
        Hard = 1,
    };

    /// <summary>阈值选取规则（λ 从哪里来）。</summary>
    enum class ThresholdRule : UInt8
    {
        /// <summary>VisuShrink：全局通用阈值 λ = σ·√(2 ln N)，最保守。</summary>
        VisuShrink = 0,
        /// <summary>SureShrink：逐层最小化 Stein 无偏风险估计（RDB 精确解）。</summary>
        SureShrink = 1,
        /// <summary>BayesShrink：逐层 λ = σ_ε²/σ_X（最大后验收缩）。</summary>
        BayesShrink = 2,
    };

    /// <summary>去噪结果。</summary>
    struct WaveletDenoiseResult final
    {
        /// <summary>去噪后的信号；Success=false 时为空。</summary>
        Collections::List<Float64> Denoised;
        /// <summary>估计的噪声标准差（MAD 估计）。</summary>
        Float64 NoiseSigma = 0.0;
        /// <summary>最细层（d₁）实际使用的阈值 λ；VisuShrink 下即全局 λ。</summary>
        Float64 Threshold = 0.0;
        /// <summary>逐层阈值，按 d_L → d_1 顺序；Success=true 时 Count()==layers。</summary>
        Collections::List<Float64> LevelThresholds;
        /// <summary>输入合法且重构成功时为 true。</summary>
        bool Success = false;
    };

    /// <summary>小波阈值去噪静态门面。</summary>
    class WaveletDenoising final
    {
    public:
        /// <summary>禁用实例化。</summary>
        WaveletDenoising() = delete;

        /// <summary>软阈值函数：|x| ≤ λ 置零，否则 sign(x)·(|x|-λ)。</summary>
        /// <param name="value">系数值。</param>
        /// <param name="threshold">阈值 λ（非负）。</param>
        /// <returns>阈值化后的值。</returns>
        [[nodiscard]] static Float64 SoftThreshold(Float64 value, Float64 threshold) noexcept
        {
            const Float64 magnitude = std::fabs(value);
            if (magnitude <= threshold)
            {
                return 0.0;
            }
            return value > 0.0 ? magnitude - threshold : -(magnitude - threshold);
        }

        /// <summary>硬阈值函数：|x| ≤ λ 置零，否则原样保留。</summary>
        /// <param name="value">系数值。</param>
        /// <param name="threshold">阈值 λ（非负）。</param>
        /// <returns>阈值化后的值。</returns>
        [[nodiscard]] static Float64 HardThreshold(Float64 value, Float64 threshold) noexcept
        {
            return std::fabs(value) <= threshold ? 0.0 : value;
        }

        /// <summary>
        /// 由最细层细节系数估计噪声标准差：σ = median(|d|) / 0.6745。
        /// </summary>
        /// <param name="detailCoefficients">最细层细节系数（MultiLevelForward
        /// 打包布局的最后 n/2 项）。</param>
        /// <returns>σ 估计；输入为空返回 0。</returns>
        [[nodiscard]] static Float64 EstimateNoiseSigma(
            const Collections::List<Float64>& detailCoefficients)
        {
            const SizeType count = detailCoefficients.Count();
            if (count == 0)
            {
                return 0.0;
            }
            std::vector<Float64> magnitudes;
            magnitudes.reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                magnitudes.push_back(std::fabs(detailCoefficients[i]));
            }
            return Median(magnitudes) / 0.6745;
        }

        /// <summary>
        /// SureShrink 逐层阈值（Donoho &amp; Johnstone 1995 式 (8) 混合规则）：
        /// 在候选集 {|wᵢ|} ∪ {λ_univ} 上精确最小化
        /// SURE(λ) = Σ min(|wᵢ|,λ)² + 2·#{|wᵢ|>λ} − N，搜索域限制在
        /// (0, λ_univ]（DJ 混合规则的搜索范围约束）。最优 λ 必在候选点上
        /// 达到（目标函数在相邻候选点之间单调），无需网格扫描。
        /// </summary>
        /// <param name="coefficients">一层细节系数。</param>
        /// <param name="noiseSigma">噪声标准差（通常取最细层 MAD 估计）；
        /// 非正时改用本层 MAD 估计。</param>
        /// <returns>该层的 λ；极端稀疏层（DJ 稀疏测试触发）或 SURE 求不出
        /// 比恒等更优的收缩时返回 λ_univ；输入为空返回 0。</returns>
        [[nodiscard]] static Float64 ComputeSureThreshold(
            const Collections::List<Float64>& coefficients, Float64 noiseSigma = 0.0)
        {
            const SizeType count = coefficients.Count();
            if (count == 0)
            {
                return 0.0;
            }

            std::vector<Float64> magnitudes;
            magnitudes.reserve(count);
            Float64 energySum = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Float64 magnitude = std::fabs(coefficients[i]);
                magnitudes.push_back(magnitude);
                energySum += magnitude * magnitude;
            }
            std::sort(magnitudes.begin(), magnitudes.end());

            const Float64 total = static_cast<Float64>(count);
            Float64 sigma = noiseSigma;
            if (!(sigma > 0.0) || !std::isfinite(sigma))
            {
                sigma = Median(magnitudes) / 0.6745;
            }
            const Float64 universal = sigma * std::sqrt(2.0 * std::log(total));

            // DJ 混合规则的极端稀疏分支：s²_d = (1/N)·Σ((w/σ)² − 1) 低于
            // −(log₂ N)^{3/2}/√N 说明整层系数都远小于噪声（纯噪声层），
            // SURE 的极小值会退化到 λ→0（近似恒等、保留全部噪声），
            // 此时按原文退回 universal 直接收缩。
            const Float64 normalizedEnergy = energySum / (sigma * sigma) - total;
            const Float64 sparseBound = std::pow(std::log2(total), 1.5) / std::sqrt(total);
            if (normalizedEnergy <= -sparseBound)
            {
                return universal;
            }

            // 前缀平方和：prefix[j] = Σ_{i<j} |wᵢ|²
            std::vector<Float64> prefix(count + 1, 0.0);
            for (SizeType i = 0; i < count; ++i)
            {
                prefix[i + 1] = prefix[i] + magnitudes[i] * magnitudes[i];
            }

            // 恒等变换（λ→0+）的风险估计是 N；候选必须严格更优才收缩。
            Float64 bestSure = total;
            Float64 bestLambda = 0.0;

            // 候选点 = 每个去重的 |wᵢ| ≤ λ_univ（DJ 搜索范围约束；
            // SURE 的分段形状只在系数模长处变化）
            for (SizeType i = 0; i < count; )
            {
                const Float64 lambda = magnitudes[i];
                SizeType next = i;
                while (next < count && magnitudes[next] <= lambda) { ++next; }
                if (lambda > 0.0 && lambda <= universal)
                {
                    const Float64 below = static_cast<Float64>(next);
                    const Float64 above = total - below;
                    const Float64 sure = prefix[next] + above * lambda * lambda
                                       + 2.0 * above - total;
                    if (sure < bestSure)
                    {
                        bestSure = sure;
                        bestLambda = lambda;
                    }
                }
                i = next;
            }

            // λ_univ 本身也是候选（可能大于全部 |wᵢ|）
            {
                const SizeType belowCount = static_cast<SizeType>(
                    std::upper_bound(magnitudes.begin(), magnitudes.end(), universal)
                    - magnitudes.begin());
                const Float64 below = static_cast<Float64>(belowCount);
                const Float64 above = total - below;
                const Float64 sure = prefix[belowCount] + above * universal * universal
                                   + 2.0 * above - total;
                if (sure < bestSure)
                {
                    bestSure = sure;
                    bestLambda = universal;
                }
            }

            // SURE 求不出比恒等更优的收缩时退回 λ_univ：该层大概率是
            // 纯噪声，通用阈值能把零散小系数一并清掉。
            return bestLambda > 0.0 ? bestLambda : universal;
        }

        /// <summary>
        /// BayesShrink 逐层阈值：λ = σ_ε²/σ_X，其中 σ_X 由该层系数的
        /// 鲁棒方差扣除噪声方差得到。
        /// </summary>
        /// <param name="coefficients">一层细节系数。</param>
        /// <param name="noiseSigma">噪声标准差 σ_ε（通常取最细层 MAD 估计）。</param>
        /// <returns>该层的 λ；σ_X ≤ 0（纯噪声层）退回 λ_univ；输入为空或
        /// noiseSigma 非正返回 0。</returns>
        [[nodiscard]] static Float64 ComputeBayesThreshold(
            const Collections::List<Float64>& coefficients, Float64 noiseSigma)
        {
            const SizeType count = coefficients.Count();
            if (count == 0 || !(noiseSigma > 0.0) || !std::isfinite(noiseSigma))
            {
                return 0.0;
            }

            std::vector<Float64> magnitudes;
            magnitudes.reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                magnitudes.push_back(std::fabs(coefficients[i]));
            }
            const Float64 levelSigma = Median(magnitudes) / 0.6745;
            const Float64 signalSigma = std::sqrt(
                std::max(levelSigma * levelSigma - noiseSigma * noiseSigma, 0.0));
            if (signalSigma > 0.0)
            {
                return noiseSigma * noiseSigma / signalSigma;
            }
            // 纯噪声层（σ_X = 0）：退回通用阈值，把零散噪声系数清干净。
            return noiseSigma * std::sqrt(2.0 * std::log(static_cast<Float64>(count)));
        }

        /// <summary>
        /// 小波阈值去噪：分解 → 选阈值规则 → 细节系数阈值化 → 重构。
        /// </summary>
        /// <param name="input">输入信号，长度须为 2^layers 的整数倍（db 分解要求）。</param>
        /// <param name="vanishingMoments">消失矩，2（db2）或 4（db4）。</param>
        /// <param name="layers">分解层数（≥1；0 视为直接返回输入）。</param>
        /// <param name="kind">软/硬阈值函数，默认软。</param>
        /// <param name="thresholdScale">λ 的乘子（默认 1.0；0 等于恒等重构）。</param>
        /// <param name="rule">阈值选取规则：VisuShrink（默认，全局）、
        /// SureShrink/BayesShrink（逐层）。</param>
        /// <returns>去噪结果；输入不合法时 Success=false。</returns>
        /// <remarks>
        /// VisuShrink 是"最保守"的全局阈值——去噪后信号偏平滑（过收缩），
        /// 这是已知特性而非缺陷；SureShrink/BayesShrink 是逐层自适应规则，
        /// 信号高频成分丰富时通常保真更好。若仍要进一步收紧/放宽，可配合
        /// thresholdScale 使用。
        /// </remarks>
        [[nodiscard]] static WaveletDenoiseResult Denoise(
            const Collections::List<Float64>& input, UInt32 vanishingMoments, UInt32 layers,
            ThresholdKind kind = ThresholdKind::Soft, Float64 thresholdScale = 1.0,
            ThresholdRule rule = ThresholdRule::VisuShrink)
        {
            WaveletDenoiseResult result;
            const SizeType count = input.Count();
            if (count == 0 || !(thresholdScale >= 0.0) || !std::isfinite(thresholdScale))
            {
                return result;
            }
            if (layers == 0)
            {
                result.Denoised = input;
                result.Success = true;
                return result;
            }
            if (vanishingMoments != 2u && vanishingMoments != 4u)
            {
                return result;
            }

            // 多层分解的合法性：长度须能被 2^layers 整除（与
            // DaubechiesWavelet::MultiLevelForward 的约束一致）。
            SizeType divisor = 1;
            for (UInt32 level = 0; level < layers; ++level)
            {
                divisor *= 2u;
            }
            if (count % divisor != 0)
            {
                return result;
            }

            const Collections::List<Float64> packed =
                DaubechiesWavelet::MultiLevelForward(input, vanishingMoments, layers);
            if (packed.Count() != count)
            {
                return result;
            }

            // 打包布局：[ 最深近似(n/2^L) | d_L | d_{L-1} | … | d_1(n/2) ]，
            // 最细层细节 d₁ 是最后 n/2 项。
            const SizeType approximationLength = count / divisor;
            const SizeType finestDetailLength = count / 2u;
            Collections::List<Float64> finestDetail;
            finestDetail.Reserve(finestDetailLength);
            for (SizeType i = count - finestDetailLength; i < count; ++i)
            {
                finestDetail.Add(packed[i]);
            }
            const Float64 sigma = EstimateNoiseSigma(finestDetail);

            // 逐层确定 λ（d_L → d_1 顺序），VisuShrink 为同一全局值。
            const Float64 universalFinest = sigma *
                std::sqrt(2.0 * std::log(static_cast<Float64>(count)));
            Collections::List<Float64> levelThresholds;
            levelThresholds.Reserve(layers);
            {
                Collections::List<Float64> levelBlock;
                SizeType blockStart = approximationLength;
                for (UInt32 level = layers; level >= 1u; --level)
                {
                    const SizeType length = count >> level;
                    levelBlock.Clear();
                    levelBlock.Reserve(length);
                    for (SizeType i = blockStart; i < blockStart + length; ++i)
                    {
                        levelBlock.Add(packed[i]);
                    }
                    Float64 lambda;
                    switch (rule)
                    {
                    case ThresholdRule::SureShrink:
                        lambda = ComputeSureThreshold(levelBlock, sigma);
                        break;
                    case ThresholdRule::BayesShrink:
                        lambda = ComputeBayesThreshold(levelBlock, sigma);
                        break;
                    default:  // VisuShrink：全局 λ
                        lambda = universalFinest;
                        break;
                    }
                    levelThresholds.Add(thresholdScale * lambda);
                    blockStart += length;
                }
            }

            // 近似块原样保留，各细节块用本层 λ 阈值化。
            Collections::List<Float64> coefficients;
            coefficients.Reserve(count);
            for (SizeType i = 0; i < approximationLength; ++i)
            {
                coefficients.Add(packed[i]);
            }
            {
                SizeType blockStart = approximationLength;
                for (UInt32 level = layers; level >= 1u; --level)
                {
                    const SizeType length = count >> level;
                    const Float64 lambda = levelThresholds[layers - level];
                    for (SizeType i = blockStart; i < blockStart + length; ++i)
                    {
                        if (kind == ThresholdKind::Soft)
                        {
                            coefficients.Add(SoftThreshold(packed[i], lambda));
                        }
                        else
                        {
                            coefficients.Add(HardThreshold(packed[i], lambda));
                        }
                    }
                    blockStart += length;
                }
            }

            result.Denoised = DaubechiesWavelet::MultiLevelInverse(
                coefficients, vanishingMoments, layers);
            if (result.Denoised.Count() != count)
            {
                return result;
            }
            result.NoiseSigma = sigma;
            result.LevelThresholds = levelThresholds;
            // 最细层 d₁ 的 λ（VisuShrink 下即全局 λ）作为代表性的 Threshold。
            result.Threshold = levelThresholds[levelThresholds.Count() - 1];
            result.Success = true;
            return result;
        }

    private:
        /// <summary>中位数（内部工作副本上做 nth_element，不改动调用方数据）。</summary>
        /// <param name="values">数值集合（会被就地排序部分元素）。</param>
        /// <returns>中位数。</returns>
        [[nodiscard]] static Float64 Median(std::vector<Float64>& values)
        {
            const SizeType count = values.size();
            if (count == 0)
            {
                return 0.0;
            }
            const SizeType middle = count / 2u;
            std::nth_element(values.begin(), values.begin() + static_cast<std::ptrdiff_t>(middle),
                             values.end());
            if ((count & 1u) != 0u)
            {
                return values[middle];
            }
            // 偶数个：取中间两个的平均——nth_element 已保证 middle 之前
            // 都不大于它，再从中取出前半部分的最大值即可。
            const Float64 upper = values[middle];
            const Float64 lower = *std::max_element(values.begin(),
                                                    values.begin() + static_cast<std::ptrdiff_t>(middle));
            return (lower + upper) / 2.0;
        }
    };
}  // namespace ASL::SignalProcessing
