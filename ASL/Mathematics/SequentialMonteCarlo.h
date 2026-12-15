#pragma once

// ============================================================================
//  ASL/Mathematics/SequentialMonteCarlo.h
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  库里已有 KalmanFilter.h（线性高斯 + EKF），但都是**高斯假设**的递推：状态后验
//  用一个均值与协方差描述。一旦后验是双峰、强偏或者状态被约束在低维流形上，
//  高斯近似会给出既不是众数也不再是均值的「平均」，甚至协方差不再正定。
//  顺序蒙特卡洛（粒子滤波）用一组带权样本直接表示任意形状的后验，代价是
//  O(N·M) 的运算量与「权退化」这个必须显式处理的问题。
//
//  这与 KalmanFilter.h 是互补关系而不是替代：模型线性能解 Riccati 方程时，
//  卡尔曼滤波在精度与代价上都更好；本模块面向强非线性 / 多峰 / 受约束的场合。
//
//  复用分析
//  --------------------------------------------------------------------------
//  * 随机数：Runtime::Random（可传种子复现），NextDouble / NextGaussian。
//  * 容器：Collections::List<T>；粒子数为万级时按需 Reserve。
//  * 向量运算：只用到 Float64 的逐分量加减乘，不引入 Matrix。
//
//  约定
//  --------------------------------------------------------------------------
//  * 状态维数由构造时给定，粒子状态用扁平数组存放（第 i 个粒子的第 k 个分量在
//    i·dim + k），这样一条 List<Float64> 就够，避免「每个粒子一个 List」的分配开销。
//  * 权重与粒子数同长，恒按「未归一化」存；每次 Normalize 后总和为 1。
//  * 所有会失败的操作返回 bool，并把原因写进 LastError。
//
//  明确不支持
//  --------------------------------------------------------------------------
//  * 连续状态的解析积分：全部用粒子近似，没有 Rao-Blackwell 化的边缘化。
//  * 自适应重采样（ESS 阈值）以外的重采样策略：只提供多项式、残差、系统三种。
//  * 数千维以上的状态：粒子数随维数指数增长是粒子滤波的固有性质，本模块不做
//    降维，也不承诺高维可用。
//  * 并行：单线程实现，随机数序列与线程无关。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "../Runtime/Random.h"

#include <cmath>
#include <limits>

namespace ASL
{
namespace Mathematics
{
    /// <summary>重采样策略。</summary>
    enum class ResamplingScheme
    {
        /// <summary>多项式重采样：按权重做 N 次独立抽样。</summary>
        Multinomial,

        /// <summary>残差重采样：整数部分确定性复制，余数部分多项式抽样（方差更小）。</summary>
        Residual,

        /// <summary>系统重采样：单个均匀随机数加等间隔偏移（方差最小，常用）。</summary>
        Systematic
    };

    /// <summary>粒子滤波的配置。</summary>
    struct ParticleFilterOptions
    {
        /// <summary>粒子数，至少 2。</summary>
        Int32 ParticleCount = 1024;

        /// <summary>重采样策略。</summary>
        ResamplingScheme Scheme = ResamplingScheme::Systematic;

        /// <summary>有效样本数低于 该比例×粒子数 时重采样；1 表示每次更新都重采样。</summary>
        Float64 ResamplingThreshold = 0.5;

        /// <summary>观测似然的方差；必须为正。用于把「预测观测与实测的差」转成权重。</summary>
        Float64 MeasurementVariance = 1.0;

        /// <summary>过程噪声标准差（加到每个状态分量的随机游走上）。</summary>
        Float64 ProcessNoise = 0.0;

        /// <summary>随机种子；相同种子与相同调用序列产生相同结果。</summary>
        Int64 Seed = 20240607;
    };

    /// <summary>一次滤波步骤之后的诊断量。</summary>
    struct ParticleFilterReport
    {
        /// <summary>有效样本数 ESS = 1 / Σ w_i²，取值 [1, N]。</summary>
        Float64 EffectiveSampleSize = 0.0;

        /// <summary>本步是否执行了重采样。</summary>
        bool Resampled = false;

        /// <summary>本步累积的观测对数似然（按归一化权重加权）。</summary>
        Float64 LogLikelihood = 0.0;

        /// <summary>重采样前最大归一化权重，用于观察权退化。</summary>
        Float64 MaxWeight = 0.0;
    };

    /// <summary>
    /// 自举粒子滤波（bootstrap / SIR）及其诊断。
    /// </summary>
    /// <remarks>
    /// 用法：构造时给状态维数与粒子数，随后交替调用 Predict 与 Update。
    /// 状态转移与观测模型都由调用方以回调给出，因此对模型形式没有限制。
    ///
    /// 权重退化是粒子滤波的固有问题：本模块**不**隐藏它，而是通过
    /// ParticleFilterReport::EffectiveSampleSize 暴露出来，由调用方决定粒子数是否够。
    /// </remarks>
    class ParticleFilter final
    {
    public:
        /// <summary>按状态维数、配置构造，并把粒子初始化在原点。</summary>
        /// <param name="stateDimension">状态维数，至少 1。</param>
        /// <param name="options">配置。</param>
        explicit ParticleFilter(SizeType stateDimension, const ParticleFilterOptions& options = ParticleFilterOptions())
            : dimension_(stateDimension)
            , options_(options)
            , random_(options.Seed)
        {
            if (dimension_ == 0) { dimension_ = 1; }
            Int32 count = options_.ParticleCount;
            if (count < 2) { count = 2; }
            count_ = static_cast<SizeType>(count);
            states_.Resize(count_ * dimension_, 0.0);
            weights_.Resize(count_, 1.0 / static_cast<Float64>(count_));
            scratch_.Resize(count_ * dimension_, 0.0);
        }

        /// <summary>状态维数。</summary>
        /// <returns>构造时给定的维数。</returns>
        [[nodiscard]] SizeType StateDimension() const noexcept { return dimension_; }

        /// <summary>粒子数。</summary>
        /// <returns>实际使用的粒子数。</returns>
        [[nodiscard]] SizeType ParticleCount() const noexcept { return count_; }

        /// <summary>最近一次失败的原因；成功时为空串。</summary>
        /// <returns>错误描述。</returns>
        [[nodiscard]] const String& LastError() const noexcept { return lastError_; }

        /// <summary>读第 index 个粒子的第 component 个状态分量。</summary>
        /// <param name="index">粒子下标。</param>
        /// <param name="component">状态分量下标。</param>
        /// <returns>状态值；越界返回 0。</returns>
        [[nodiscard]] Float64 StateAt(SizeType index, SizeType component) const
        {
            if (index >= count_ || component >= dimension_) { return 0.0; }
            return states_[index * dimension_ + component];
        }

        /// <summary>读第 index 个粒子的归一化权重。</summary>
        /// <param name="index">粒子下标。</param>
        /// <returns>权重；越界返回 0。</returns>
        [[nodiscard]] Float64 WeightAt(SizeType index) const
        {
            if (index >= count_) { return 0.0; }
            return weights_[index];
        }

        /// <summary>把所有粒子放到同一个状态上，并把权重设为均匀。</summary>
        /// <param name="state">目标状态，长度必须等于状态维数。</param>
        /// <returns>长度不匹配时返回 false 并记录错误。</returns>
        bool Initialize(const Collections::List<Float64>& state)
        {
            if (state.Count() != dimension_)
            {
                lastError_ = String("Initialize: state length does not match the state dimension.");
                return false;
            }
            const Float64 uniform = 1.0 / static_cast<Float64>(count_);
            for (SizeType index = 0; index < count_; ++index)
            {
                for (SizeType component = 0; component < dimension_; ++component)
                {
                    states_[index * dimension_ + component] = state[component];
                }
                weights_[index] = uniform;
            }
            lastError_ = String();
            return true;
        }

        /// <summary>用高斯散布在给定均值附近初始化，适合「初始状态不确定」的场合。</summary>
        /// <param name="mean">均值，长度必须等于状态维数。</param>
        /// <param name="standardDeviation">每个分量的标准差；负值按 0 处理。</param>
        /// <returns>长度不匹配时返回 false。</returns>
        bool InitializeGaussian(const Collections::List<Float64>& mean, Float64 standardDeviation)
        {
            if (mean.Count() != dimension_)
            {
                lastError_ = String("InitializeGaussian: mean length does not match the state dimension.");
                return false;
            }
            const Float64 spread = standardDeviation > 0.0 ? standardDeviation : 0.0;
            const Float64 uniform = 1.0 / static_cast<Float64>(count_);
            for (SizeType index = 0; index < count_; ++index)
            {
                for (SizeType component = 0; component < dimension_; ++component)
                {
                    const Float64 noise = spread > 0.0 ? random_.NextGaussian() * spread : 0.0;
                    states_[index * dimension_ + component] = mean[component] + noise;
                }
                weights_[index] = uniform;
            }
            lastError_ = String();
            return true;
        }

        /// <summary>一步状态转移：对每个粒子作用 transition，并叠加过程噪声。</summary>
        /// <param name="transition">回调：参数为（输入状态指针, 输出状态指针, 状态维数）。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 过程噪声是各分量独立的零均值高斯，标准差取 options.ProcessNoise。
        /// 转移函数应写成纯函数（不修改输入缓冲区），它在粒子上逐个调用。
        /// </remarks>
        template <typename TTransition>
        bool Predict(TTransition&& transition)
        {
            for (SizeType index = 0; index < count_; ++index)
            {
                const SizeType base = index * dimension_;
                transition(&states_[base], &scratch_[base], dimension_);
                if (options_.ProcessNoise > 0.0)
                {
                    for (SizeType component = 0; component < dimension_; ++component)
                    {
                        scratch_[base + component] += random_.NextGaussian() * options_.ProcessNoise;
                    }
                }
            }
            // 转移后的粒子替换旧粒子，权重不动（自举滤波的标准做法）。
            states_ = scratch_;
            lastError_ = String();
            return true;
        }

        /// <summary>一步观测更新：按 likelihood 重新加权。</summary>
        /// <param name="likelihood">回调：参数为（状态指针, 状态维数），返回**非负**似然。</param>
        /// <param name="report">输出诊断量；可为 nullptr。</param>
        /// <returns>成功返回 true；所有似然都为 0 时返回 false（此时权重被重置为均匀）。</returns>
        /// <remarks>
        /// 似然直接用「预测观测的高斯密度」即可；本模块只负责乘权重与归一化，
        /// 不对似然的形状做任何假设。若全部似然为 0（观测落在所有粒子的支撑之外），
        /// 说明粒子集已失效，本方法把权重重置为均匀并返回 false —— 静默保留
        /// 全零权重会让后续每一步都退化。
        /// </remarks>
        template <typename TLikelihood>
        bool Update(TLikelihood&& likelihood, ParticleFilterReport* report = nullptr)
        {
            // total 是**上一轮归一化权重**乘本轮似然后的和，因此 log(total) 正是
            // 本步的增量对数似然（上一轮 Σw=1 时自洽）。不要拿它当绝对似然。
            Float64 total = 0.0;
            for (SizeType index = 0; index < count_; ++index)
            {
                const SizeType base = index * dimension_;
                Float64 value = likelihood(&states_[base], dimension_);
                if (!(value > 0.0)) { value = 0.0; }
                weights_[index] *= value;
                total += weights_[index];
            }

            if (!(total > 0.0))
            {
                // 全部退化：重置为均匀并明确报告失败。
                const Float64 uniform = 1.0 / static_cast<Float64>(count_);
                for (SizeType index = 0; index < count_; ++index) { weights_[index] = uniform; }
                lastError_ = String("Update: all likelihoods are zero; weights were reset to uniform.");
                if (report != nullptr)
                {
                    report->EffectiveSampleSize = static_cast<Float64>(count_);
                    report->Resampled = false;
                    report->LogLikelihood = -std::numeric_limits<Float64>::infinity();
                    report->MaxWeight = uniform;
                }
                return false;
            }

            const Float64 inverse = 1.0 / total;
            Float64 squared = 0.0;
            Float64 maximum = 0.0;
            for (SizeType index = 0; index < count_; ++index)
            {
                weights_[index] *= inverse;
                squared += weights_[index] * weights_[index];
                if (weights_[index] > maximum) { maximum = weights_[index]; }
            }
            const Float64 ess = squared > 0.0 ? 1.0 / squared : 0.0;

            ParticleFilterReport local;
            local.EffectiveSampleSize = ess;
            local.MaxWeight = maximum;
            local.LogLikelihood = std::log(total);
            local.Resampled = false;

            const Float64 threshold =
                options_.ResamplingThreshold * static_cast<Float64>(count_);
            if (ess < threshold)
            {
                ResampleInternal(options_.Scheme);
                local.Resampled = true;
            }

            if (report != nullptr) { *report = local; }
            lastError_ = String();
            return true;
        }

        /// <summary>按权重计算状态的后验均值。</summary>
        /// <param name="mean">输出，长度等于状态维数。</param>
        /// <returns>成功返回 true；容器长度不足时返回 false。</returns>
        [[nodiscard]] bool PosteriorMean(Collections::List<Float64>& mean) const
        {
            if (dimension_ == 0) { return false; }
            mean.Resize(dimension_, 0.0);
            for (SizeType index = 0; index < count_; ++index)
            {
                const SizeType base = index * dimension_;
                for (SizeType component = 0; component < dimension_; ++component)
                {
                    mean[component] += weights_[index] * states_[base + component];
                }
            }
            return true;
        }

        /// <summary>按权重计算状态的后验协方差（对角元）。</summary>
        /// <param name="mean">后验均值，可先由 PosteriorMean 得到。</param>
        /// <param name="variance">输出，长度等于状态维数。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool PosteriorVariance(const Collections::List<Float64>& mean,
                                             Collections::List<Float64>& variance) const
        {
            if (mean.Count() != dimension_) { return false; }
            variance.Resize(dimension_, 0.0);
            for (SizeType index = 0; index < count_; ++index)
            {
                const SizeType base = index * dimension_;
                for (SizeType component = 0; component < dimension_; ++component)
                {
                    const Float64 delta = states_[base + component] - mean[component];
                    variance[component] += weights_[index] * delta * delta;
                }
            }
            return true;
        }

        /// <summary>手动触发一次重采样。</summary>
        /// <param name="scheme">策略。</param>
        /// <returns>始终返回 true。</returns>
        bool Resample(ResamplingScheme scheme)
        {
            ResampleInternal(scheme);
            return true;
        }

        /// <summary>当前有效样本数 ESS = 1 / Σ w_i²。</summary>
        /// <returns>ESS，取值 [1, N]。</returns>
        [[nodiscard]] Float64 EffectiveSampleSize() const
        {
            Float64 squared = 0.0;
            for (SizeType index = 0; index < count_; ++index)
            {
                squared += weights_[index] * weights_[index];
            }
            return squared > 0.0 ? 1.0 / squared : 0.0;
        }

    private:
        /// <summary>一次重采样的具体实现，结束后权重归一化为均匀。</summary>
        /// <param name="scheme">策略。</param>
        void ResampleInternal(ResamplingScheme scheme)
        {
            const SizeType total = count_ * dimension_;
            scratch_.Resize(total, 0.0);

            if (scheme == ResamplingScheme::Systematic)
            {
                // 单个均匀随机数 + 等间隔偏移；累积权重落在哪个区间就复制哪个粒子。
                const Float64 step = 1.0 / static_cast<Float64>(count_);
                Float64 position = random_.NextDouble() * step;
                Float64 cumulative = weights_[0];
                SizeType source = 0;
                for (SizeType index = 0; index < count_; ++index)
                {
                    while (position > cumulative && source + 1 < count_)
                    {
                        ++source;
                        cumulative += weights_[source];
                    }
                    const SizeType from = source * dimension_;
                    const SizeType to = index * dimension_;
                    for (SizeType component = 0; component < dimension_; ++component)
                    {
                        scratch_[to + component] = states_[from + component];
                    }
                    position += step;
                }
            }
            else if (scheme == ResamplingScheme::Residual)
            {
                // 整数部分确定性复制，余数部分按归一化残差做多项式抽样。
                Collections::List<Float64> residual;
                residual.Resize(count_, 0.0);
                SizeType filled = 0;
                for (SizeType index = 0; index < count_; ++index)
                {
                    const Float64 scaled = weights_[index] * static_cast<Float64>(count_);
                    SizeType copies = static_cast<SizeType>(scaled);
                    if (copies > count_) { copies = count_; }
                    residual[index] = scaled - static_cast<Float64>(copies);
                    const SizeType from = index * dimension_;
                    for (SizeType copy = 0; copy < copies && filled < count_; ++copy)
                    {
                        const SizeType to = filled * dimension_;
                        for (SizeType component = 0; component < dimension_; ++component)
                        {
                            scratch_[to + component] = states_[from + component];
                        }
                        ++filled;
                    }
                }
                // 余下的名额按残差权重抽取。
                Float64 residualTotal = 0.0;
                for (SizeType index = 0; index < count_; ++index) { residualTotal += residual[index]; }
                if (filled < count_)
                {
                    if (residualTotal > 0.0)
                    {
                        for (SizeType index = filled; index < count_; ++index)
                        {
                            Float64 draw = random_.NextDouble() * residualTotal;
                            SizeType source = 0;
                            Float64 cumulative = residual[0];
                            while (draw > cumulative && source + 1 < count_)
                            {
                                ++source;
                                cumulative += residual[source];
                            }
                            const SizeType from = source * dimension_;
                            const SizeType to = index * dimension_;
                            for (SizeType component = 0; component < dimension_; ++component)
                            {
                                scratch_[to + component] = states_[from + component];
                            }
                        }
                    }
                    else
                    {
                        // 残差全为零（权重恰好都是 1/N）：直接按顺序补齐。
                        for (SizeType index = filled; index < count_; ++index)
                        {
                            const SizeType from = (index % count_) * dimension_;
                            const SizeType to = index * dimension_;
                            for (SizeType component = 0; component < dimension_; ++component)
                            {
                                scratch_[to + component] = states_[from + component];
                            }
                        }
                    }
                }
            }
            else
            {
                // 多项式：对每个名额做一次独立的多项式抽样。
                for (SizeType index = 0; index < count_; ++index)
                {
                    const Float64 draw = random_.NextDouble();
                    SizeType source = 0;
                    Float64 cumulative = weights_[0];
                    while (draw > cumulative && source + 1 < count_)
                    {
                        ++source;
                        cumulative += weights_[source];
                    }
                    const SizeType from = source * dimension_;
                    const SizeType to = index * dimension_;
                    for (SizeType component = 0; component < dimension_; ++component)
                    {
                        scratch_[to + component] = states_[from + component];
                    }
                }
            }

            states_ = scratch_;
            const Float64 uniform = 1.0 / static_cast<Float64>(count_);
            for (SizeType index = 0; index < count_; ++index) { weights_[index] = uniform; }
        }

        /// <summary>状态维数。</summary>
        SizeType dimension_ = 1;

        /// <summary>配置副本。</summary>
        ParticleFilterOptions options_;

        /// <summary>粒子数（与 options_.ParticleCount 的最大合法值一致）。</summary>
        SizeType count_ = 2;

        /// <summary>扁平存放的粒子状态，第 i 个粒子的第 k 维在 i·dimension_ + k。</summary>
        Collections::List<Float64> states_;

        /// <summary>与粒子一一对应的未归一化→归一化权重。</summary>
        Collections::List<Float64> weights_;

        /// <summary>转移/重采样用的暂存区，避免每步分配。</summary>
        Collections::List<Float64> scratch_;

        /// <summary>随机源；种子来自配置，因此结果可复现。</summary>
        Runtime::Random random_;

        /// <summary>最近一次失败原因。</summary>
        String lastError_;
    };
}
}
