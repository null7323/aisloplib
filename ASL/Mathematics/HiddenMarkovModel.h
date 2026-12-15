#pragma once

/// <summary>
/// ASL/Mathematics/HiddenMarkovModel.h —— 离散隐马尔可夫模型（HMM）的推理与学习。
/// </summary>
/// <remarks>
/// 算法依据：L. R. Rabiner, "A tutorial on hidden Markov models and selected
/// applications in speech recognition", Proceedings of the IEEE, 77(2):257-286,
/// 1989（Viterbi / forward-backward / Baum-Welch 三大问题）；C. M. Bishop,
/// Pattern Recognition and Machine Learning, Ch.13（log 空间与 EM 的观点）。
///
/// 为什么全程在 log 空间：
///   一条长度为 T 的路径概率是 T+1 个 ≤1 的因子之积。T=200 时典型值约 1e-350，
///   远低于 double 的最小正规化数（约 2.2e-308），线性空间必然下溢成 0，
///   进而让前向概率、γ、EM 计数全部失真。对数把乘积变成求和：
///       log(Π p_k) = Σ log p_k
///   数值稳定，且 argmax 与 log 单调性一致，所以 Viterbi 的最有可能路径不变。
///
/// 为什么用 log-sum-exp：
///   前向/后向递推需要对 N 项 log 概率求和的"log of sum"，直接 exp 再相加会溢出，
///   直接取最大项又会丢概率质量。稳定的做法是提出最大值 m：
///       log Σ exp(x_i) = m + log Σ exp(x_i - m)
///   此时所有指数参数 ≤ 0，exp 绝不溢出；本实现用 log1p(exp(low-high))
///   形式（两项时）以保住 low-high 很小时的有效数字。
///   注意 log(0) 取真正的 -∞ 而非 -1e300 这类有限哨兵：有限哨兵参与
///   exp(sentinel - max) 时，若 max 也是该哨兵会得到 exp(0)=1，把"不可能"
///   错算成"必然"。所有 -∞ 分支都在 Implementation 中显式短路。
///
/// 输入校验策略（全文件统一）：
///   构造时校验 π / A / B 的维度与"行随机"（元素 ∈ [0,1]、行和 ≈ 1，容差 1e-6）。
///   校验失败不抛异常（避免依赖 &lt;stdexcept&gt;），而是得到一个"无效模型"：
///   StateCount()/SymbolCount() 返回 0，Decode()/Infer() 返回空结果且
///   LogProbability = -∞，TrainOneStep() 返回 false。
///   观测符号越界同样返回上述空结果。
///   空观测序列是**合法**输入：返回空 Path / 空 Gamma 且 LogProbability = 0
///   （空序列的概率为 1，log 1 = 0）。这是唯一"空结果但 logP 有限"的情形。
///
/// 本文件同时实现单步 Baum-Welch（TrainOneStep）。EM 的收敛性质：
///   每步单调不降低训练序列的 log P(O|λ)，且参数始终保持在行随机单纯形内；
///   因此 logP 有上界（≤0）而收敛。但目标函数非凸，收敛到的是极大值的
///   一个驻点（局部最优），不保证全局最优；多序列/带平滑的扩展不在此列。
/// </remarks>

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Mathematics/Matrix.h"

#include <cmath>
#include <limits>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>HMM 内部数值原语；对外不可见，集中处理 log 空间的边界情形。</summary>
    namespace Implementation
    {
        /// <summary>log(0) = -∞。</summary>
        /// <remarks>
        /// 用真正的 IEEE -∞ 而不是有限哨兵，原因见文件头：有限哨兵会在
        /// log-sum-exp 的 exp(x - m) 中产生 exp(0)=1，污染"不可能事件"的概率。
        /// </remarks>
        [[nodiscard]] inline Float64 NegativeInfinity() noexcept
        {
            return -std::numeric_limits<Float64>::infinity();
        }

        /// <summary>数值安全的 log：p ≤ 0 时返回 -∞（Rabiner 1989 的 log 空间约定）。</summary>
        /// <param name="probability">线性概率。</param>
        /// <returns>log(probability)，零概率映射到 -∞。</returns>
        [[nodiscard]] inline Float64 SafeLog(Float64 probability) noexcept
        {
            return probability > 0.0 ? std::log(probability) : NegativeInfinity();
        }

        /// <summary>稳定的 log(exp(a) + exp(b))。</summary>
        /// <param name="a">第一项（log 空间）。</param>
        /// <param name="b">第二项（log 空间）。</param>
        /// <returns>两项之和的 log。</returns>
        /// <remarks>
        /// 提出较大者 m = max(a,b)：log(e^a + e^b) = m + log(1 + e^(low-m))。
        /// low-m ≤ 0，指数永不溢出；log1p 在 low-m 极小（≪1）时比 log(1+x)
        /// 保留更多有效数字（Bishop Ch.13 的数值稳定性讨论）。
        /// 两个 -∞ 必须先短路，否则 (-∞)-(-∞) 会得到 NaN。
        /// </remarks>
        [[nodiscard]] inline Float64 LogAdd(Float64 a, Float64 b) noexcept
        {
            const Float64 negInf = NegativeInfinity();
            if (a == negInf) { return b; }
            if (b == negInf) { return a; }

            const Float64 high = (a > b) ? a : b;
            const Float64 low = (a > b) ? b : a;
            return high + std::log1p(std::exp(low - high));
        }

        /// <summary>对一整列 log 概率做 log-sum-exp（前向/后向递推的核心）。</summary>
        /// <param name="values">待求和的 log 概率。</param>
        /// <returns>log(Σ exp(values[i]))；全为 -∞ 时返回 -∞。</returns>
        [[nodiscard]] inline Float64 LogSumExp(const std::vector<Float64>& values) noexcept
        {
            Float64 accumulated = NegativeInfinity();
            for (const Float64 value : values)
            {
                accumulated = LogAdd(accumulated, value);
            }
            return accumulated;
        }

        /// <summary>校验一行概率是否非负、不超过 1 且行和 ≈ 1。</summary>
        /// <param name="row">线性概率行。</param>
        /// <param name="tolerance">行和与 1 的允许偏差。</param>
        /// <returns>合法时 true。</returns>
        /// <remarks>容差 1e-6 覆盖十进制小数（如 0.1+0.2+0.7）的累加误差。</remarks>
        [[nodiscard]] inline bool IsRowStochastic(const std::vector<Float64>& row,
                                                  Float64 tolerance) noexcept
        {
            Float64 sum = 0.0;
            for (const Float64 value : row)
            {
                if (!std::isfinite(value) || value < 0.0 || value > 1.0) { return false; }
                sum += value;
            }
            return std::abs(sum - 1.0) <= tolerance;
        }
    }

    /// <summary>
    /// 离散隐马尔可夫模型：给定 π、A、B，求解评估（Infer）、解码（Decode）
    /// 与学习（TrainOneStep）三大问题。所有内部概率均为 log 空间。
    /// </summary>
    /// <remarks>
    /// 状态编号 0..N-1，观测符号编号 0..M-1（UInt32）。
    /// B[i][k] = P(观测 k | 状态 i)，即"行是状态、列是符号"。
    /// 不可拷贝性：本类持有模型参数，按值复制是良义的，故不禁止拷贝。
    /// </remarks>
    class HiddenMarkovModel final
    {
    public:
        /// <summary>Viterbi 解码结果。</summary>
        struct ViterbiResult final
        {
            /// <summary>最可能的状态路径，长度等于观测序列长度。</summary>
            Collections::List<UInt32> Path;

            /// <summary>该路径的 log 概率；序列为空时为 0；失败时为 -∞。</summary>
            Float64 LogProbability = 0.0;
        };

        /// <summary>前向-后向推理结果。</summary>
        struct InferenceResult final
        {
            /// <summary>log P(O|λ)；序列为空时为 0；失败时为 -∞。</summary>
            Float64 LogProbability = 0.0;

            /// <summary>平滑后的状态后验 γ[t][i]，形状 [T, N]。</summary>
            Mathematics::Matrix<Float64> Gamma;
        };

    private:
        /// <summary>后验工作区：一次前向-后向同时产出 α、β、γ 与 logP。</summary>
        /// <remarks>Infer 与 TrainOneStep 共用，避免重复前向-后向计算。</remarks>
        struct PosteriorWorkspace final
        {
            /// <summary>前向 log 概率 α[t][i]。</summary>
            std::vector<std::vector<Float64>> Alpha;

            /// <summary>后向 log 概率 β[t][i]。</summary>
            std::vector<std::vector<Float64>> Beta;

            /// <summary>平滑后的状态后验 γ[t][i]（线性空间）。</summary>
            std::vector<std::vector<Float64>> Gamma;

            /// <summary>log P(O|λ)。</summary>
            Float64 LogProbability = 0.0;
        };

        /// <summary>状态数；无效模型为 0。</summary>
        SizeType stateCount_ = 0;

        /// <summary>符号数；无效模型为 0。</summary>
        SizeType symbolCount_ = 0;

        /// <summary>构造校验是否通过。</summary>
        bool valid_ = false;

        /// <summary>初始分布 π（线性空间）。</summary>
        std::vector<Float64> initial_;

        /// <summary>初始分布的 log。</summary>
        std::vector<Float64> initialLog_;

        /// <summary>转移矩阵 A[i][j]（线性空间）。</summary>
        std::vector<std::vector<Float64>> transition_;

        /// <summary>转移矩阵的 log。</summary>
        std::vector<std::vector<Float64>> transitionLog_;

        /// <summary>发射矩阵 B[i][k]（线性空间）。</summary>
        std::vector<std::vector<Float64>> emission_;

        /// <summary>发射矩阵的 log。</summary>
        std::vector<std::vector<Float64>> emissionLog_;

        /// <summary>由线性参数重建 log 参数（构造与每步 EM 后调用）。</summary>
        void RefreshLogs() noexcept
        {
            initialLog_.resize(initial_.size());
            for (SizeType i = 0; i < initial_.size(); ++i)
            {
                initialLog_[i] = Implementation::SafeLog(initial_[i]);
            }

            transitionLog_.assign(stateCount_, std::vector<Float64>(stateCount_));
            for (SizeType i = 0; i < stateCount_; ++i)
            {
                for (SizeType j = 0; j < stateCount_; ++j)
                {
                    transitionLog_[i][j] = Implementation::SafeLog(transition_[i][j]);
                }
            }

            emissionLog_.assign(stateCount_, std::vector<Float64>(symbolCount_));
            for (SizeType i = 0; i < stateCount_; ++i)
            {
                for (SizeType k = 0; k < symbolCount_; ++k)
                {
                    emissionLog_[i][k] = Implementation::SafeLog(emission_[i][k]);
                }
            }
        }

        /// <summary>观测序列能否用于推理：模型有效且每个符号 ∈ [0, M)。</summary>
        /// <param name="observations">观测序列。</param>
        [[nodiscard]] bool Accepts(const Collections::List<UInt32>& observations) const noexcept
        {
            if (!valid_) { return false; }
            for (const UInt32 symbol : observations)
            {
                if (static_cast<SizeType>(symbol) >= symbolCount_) { return false; }
            }
            return true;
        }

        /// <summary>构造输入校验失败 / 符号越界时的 Viterbi 空结果。</summary>
        [[nodiscard]] static ViterbiResult FailedDecode() noexcept
        {
            ViterbiResult result;
            result.LogProbability = Implementation::NegativeInfinity();
            return result;
        }

        /// <summary>构造输入校验失败 / 符号越界时的推理空结果。</summary>
        [[nodiscard]] static InferenceResult FailedInfer() noexcept
        {
            InferenceResult result;
            result.LogProbability = Implementation::NegativeInfinity();
            return result;
        }

        /// <summary>
        /// 计算 α、β、γ 与 log P(O|λ)。调用前须保证 Accepts(observations)
        /// 为真且序列非空。
        /// </summary>
        /// <param name="observations">非空且合法的观测序列。</param>
        /// <returns>前向-后向工作区。</returns>
        /// <remarks>
        /// α_t(j) = log B[j][o_t] + logsumexp_i (α_{t-1}(i) + log A[i][j])；
        /// β_t(i) = logsumexp_j (log A[i][j] + log B[j][o_{t+1}] + β_{t+1}(j))；
        /// log P = logsumexp_i α_{T-1}(i)；
        /// γ_t(i) = exp(α_t(i) + β_t(i) - log P)  （Bishop Ch.13, Eq. 13.33）。
        /// </remarks>
        [[nodiscard]] PosteriorWorkspace
            ComputePosteriors(const Collections::List<UInt32>& observations) const
        {
            const SizeType timeSteps = observations.Count();
            const Float64 negInf = Implementation::NegativeInfinity();

            PosteriorWorkspace work;
            work.Alpha.assign(timeSteps, std::vector<Float64>(stateCount_, negInf));
            work.Beta.assign(timeSteps, std::vector<Float64>(stateCount_, negInf));
            work.Gamma.assign(timeSteps, std::vector<Float64>(stateCount_, 0.0));

            // 初始化：α_0(j) = log π_j + log B[j][o_0]。
            for (SizeType j = 0; j < stateCount_; ++j)
            {
                work.Alpha[0][j] = initialLog_[j] + emissionLog_[j][observations[0]];
            }

            // 前向递推：每一列先收集 α_{t-1}(i) + log A[i][j]，再一次性 logsumexp。
            std::vector<Float64> column(stateCount_);
            for (SizeType t = 1; t < timeSteps; ++t)
            {
                const SizeType symbol = static_cast<SizeType>(observations[t]);
                for (SizeType j = 0; j < stateCount_; ++j)
                {
                    for (SizeType i = 0; i < stateCount_; ++i)
                    {
                        column[i] = work.Alpha[t - 1][i] + transitionLog_[i][j];
                    }
                    work.Alpha[t][j] = emissionLog_[j][symbol] +
                                       Implementation::LogSumExp(column);
                }
            }

            const std::vector<Float64> finalColumn(work.Alpha[timeSteps - 1]);
            work.LogProbability = Implementation::LogSumExp(finalColumn);

            // 后向递推：β_{T-1}(i) = log 1 = 0，从后往前。
            for (SizeType i = 0; i < stateCount_; ++i)
            {
                work.Beta[timeSteps - 1][i] = 0.0;
            }
            for (SizeType t = timeSteps - 1; t > 0; --t)
            {
                const SizeType nextSymbol = static_cast<SizeType>(observations[t]);
                for (SizeType i = 0; i < stateCount_; ++i)
                {
                    for (SizeType j = 0; j < stateCount_; ++j)
                    {
                        column[j] = transitionLog_[i][j] +
                                    emissionLog_[j][nextSymbol] + work.Beta[t][j];
                    }
                    work.Beta[t - 1][i] = Implementation::LogSumExp(column);
                }
            }

            // γ = exp(α + β - logP)。logP = -∞（该序列在本模型下概率为 0）
            // 时后验无定义，约定全 0；正常情形下 α+β-logP ≤ 0，exp ∈ [0,1]，
            // 仅因浮点舍入可能略微越界，故显式夹紧到 [0,1]（保持语义而非"修补"）。
            if (work.LogProbability != negInf)
            {
                for (SizeType t = 0; t < timeSteps; ++t)
                {
                    for (SizeType i = 0; i < stateCount_; ++i)
                    {
                        const Float64 value = std::exp(work.Alpha[t][i] +
                                                       work.Beta[t][i] -
                                                       work.LogProbability);
                        work.Gamma[t][i] = value < 0.0 ? 0.0 : (value > 1.0 ? 1.0 : value);
                    }
                }
            }
            return work;
        }

    public:
        /// <summary>由初始分布、转移矩阵、发射矩阵构造模型。</summary>
        /// <param name="initial">π[N]，行随机（和为 1）。</param>
        /// <param name="transition">A[N][N]，行随机。</param>
        /// <param name="emission">B[N][M]，行随机；行是状态、列是符号。</param>
        /// <remarks>
        /// 校验失败不抛异常，而是进入"无效模型"状态（见文件头）：
        /// StateCount()==0、Decode/Infer 返回空结果、TrainOneStep() 返回 false。
        /// </remarks>
        HiddenMarkovModel(const Collections::List<Float64>& initial,
                          const Mathematics::Matrix<Float64>& transition,
                          const Mathematics::Matrix<Float64>& emission)
        {
            const SizeType states = initial.Count();
            if (states == 0) { return; }
            if (transition.RowCount() != states || transition.ColumnCount() != states) { return; }

            const SizeType symbols = emission.ColumnCount();
            if (emission.RowCount() != states || symbols == 0) { return; }

            // 先线性复制再统一校验：避免把半个模型写进成员。
            initial_.resize(states);
            for (SizeType i = 0; i < states; ++i) { initial_[i] = initial[i]; }

            transition_.assign(states, std::vector<Float64>(states));
            for (SizeType i = 0; i < states; ++i)
            {
                for (SizeType j = 0; j < states; ++j) { transition_[i][j] = transition(i, j); }
            }

            emission_.assign(states, std::vector<Float64>(symbols));
            for (SizeType i = 0; i < states; ++i)
            {
                for (SizeType k = 0; k < symbols; ++k) { emission_[i][k] = emission(i, k); }
            }

            constexpr Float64 tolerance = 1e-6;
            if (!Implementation::IsRowStochastic(initial_, tolerance)) { return; }
            for (SizeType i = 0; i < states; ++i)
            {
                if (!Implementation::IsRowStochastic(transition_[i], tolerance)) { return; }
            }
            for (SizeType i = 0; i < states; ++i)
            {
                if (!Implementation::IsRowStochastic(emission_[i], tolerance)) { return; }
            }

            stateCount_ = states;
            symbolCount_ = symbols;
            valid_ = true;
            RefreshLogs();
        }

        /// <summary>Viterbi 解码：求最可能的状态路径及其 log 概率。</summary>
        /// <param name="observations">观测序列。</param>
        /// <returns>最可能路径与 log 概率；空序列返回空路径与 0；失败返回空路径与 -∞。</returns>
        /// <remarks>
        /// δ_t(j) = max_i [ δ_{t-1}(i) + log A[i][j] ] + log B[j][o_t]，
        /// ψ_t(j) = argmax_i [ δ_{t-1}(i) + log A[i][j] ]。
        /// 用 max 而非 logsumexp 是 Viterbi 与前向算法的唯一结构差别
        /// （Rabiner 1989, Problem 2）；log 单调保证 argmax 与线性空间一致。
        /// 全程为加法，-∞ 参与加法仍为 -∞，故不可能路径被自然淘汰。
        /// </remarks>
        [[nodiscard]] ViterbiResult Decode(const Collections::List<UInt32>& observations) const
        {
            if (!Accepts(observations)) { return FailedDecode(); }

            const SizeType timeSteps = observations.Count();
            ViterbiResult result;
            if (timeSteps == 0)
            {
                result.LogProbability = 0.0;
                return result;
            }

            const Float64 negInf = Implementation::NegativeInfinity();
            std::vector<std::vector<Float64>> delta(
                timeSteps, std::vector<Float64>(stateCount_, negInf));
            std::vector<std::vector<SizeType>> backpointer(
                timeSteps, std::vector<SizeType>(stateCount_, 0));

            const SizeType first = static_cast<SizeType>(observations[0]);
            for (SizeType j = 0; j < stateCount_; ++j)
            {
                delta[0][j] = initialLog_[j] + emissionLog_[j][first];
            }

            for (SizeType t = 1; t < timeSteps; ++t)
            {
                const SizeType symbol = static_cast<SizeType>(observations[t]);
                for (SizeType j = 0; j < stateCount_; ++j)
                {
                    Float64 best = negInf;
                    SizeType bestState = 0;
                    for (SizeType i = 0; i < stateCount_; ++i)
                    {
                        const Float64 candidate = delta[t - 1][i] +
                                                  transitionLog_[i][j] +
                                                  emissionLog_[j][symbol];
                        if (candidate > best)
                        {
                            best = candidate;
                            bestState = i;
                        }
                    }
                    delta[t][j] = best;
                    backpointer[t][j] = bestState;
                }
            }

            // 终止：取末列最大 δ，再沿 backpointer 回溯。
            Float64 bestLog = negInf;
            SizeType bestState = 0;
            for (SizeType j = 0; j < stateCount_; ++j)
            {
                if (delta[timeSteps - 1][j] > bestLog)
                {
                    bestLog = delta[timeSteps - 1][j];
                    bestState = j;
                }
            }

            result.Path.Resize(timeSteps);
            result.Path[timeSteps - 1] = static_cast<UInt32>(bestState);
            for (SizeType t = timeSteps - 1; t > 0; --t)
            {
                result.Path[t - 1] = static_cast<UInt32>(backpointer[t][result.Path[t]]);
            }
            result.LogProbability = bestLog;
            return result;
        }

        /// <summary>前向-后向推理：P(O|λ) 的 log 概率与每时刻状态后验 γ。</summary>
        /// <param name="observations">观测序列。</param>
        /// <returns>log P(O|λ) 与 [T, N] 的 γ 矩阵；空序列返回 0 与空矩阵；失败返回 -∞ 与空矩阵。</returns>
        /// <remarks>
        /// 前向与后向都由同一份 PosteriorWorkspace 计算，γ 归一化由构造保证，
        /// 每行 Σ_i γ[t][i] ≈ 1。log P(O) = logsumexp_i α[T-1][i]（Rabiner 1989,
        /// Problem 1）。log 空间使 200 步以上长序列也不会下溢。
        /// </remarks>
        [[nodiscard]] InferenceResult Infer(const Collections::List<UInt32>& observations) const
        {
            if (!Accepts(observations)) { return FailedInfer(); }

            const SizeType timeSteps = observations.Count();
            InferenceResult result;
            if (timeSteps == 0)
            {
                result.LogProbability = 0.0;
                return result;
            }

            const PosteriorWorkspace work = ComputePosteriors(observations);
            result.LogProbability = work.LogProbability;
            result.Gamma = Mathematics::Matrix<Float64>(timeSteps, stateCount_);
            for (SizeType t = 0; t < timeSteps; ++t)
            {
                for (SizeType i = 0; i < stateCount_; ++i)
                {
                    result.Gamma(t, i) = work.Gamma[t][i];
                }
            }
            return result;
        }

        /// <summary>Baum-Welch 单步 EM 更新：用一条观测序列重估 π、A、B。</summary>
        /// <param name="observations">非空且合法的观测序列。</param>
        /// <returns>更新成功返回 true；无效模型、空序列、越界符号或概率为 0 时返回 false。</returns>
        /// <remarks>
        /// E 步复用 ComputePosteriors 得 γ 与 ξ：
        ///   ξ_t(i,j) = exp(α_t(i) + log A[i][j] + log B[j][o_{t+1}]
        ///                  + β_{t+1}(j) - log P)      （Bishop Ch.13, Eq. 13.36）。
        /// M 步：
        ///   π'_i = γ_0(i)；
        ///   A'_ij = Σ_t ξ_t(i,j) / Σ_t γ_t(i)；
        ///   B'_jk = Σ_{t:o_t=k} γ_t(j) / Σ_t γ_t(j)。
        /// 每个分母都是对应分子在全空间上的和，故更新后每行仍严格为随机分布
        /// （分母为 0 的不可达状态保留原值）。EM 单调不降低 logP，收敛到局部驻点，
        /// 非凸目标不保证全局最优（见文件头）。
        /// </remarks>
        [[nodiscard]] bool TrainOneStep(const Collections::List<UInt32>& observations)
        {
            if (!Accepts(observations)) { return false; }
            if (observations.Count() == 0) { return false; }

            const SizeType timeSteps = observations.Count();
            const PosteriorWorkspace work = ComputePosteriors(observations);
            if (work.LogProbability == Implementation::NegativeInfinity()) { return false; }

            // π' = γ_0：γ 每行归一，故 π' 自动是分布。
            std::vector<Float64> newInitial(stateCount_);
            for (SizeType i = 0; i < stateCount_; ++i)
            {
                newInitial[i] = work.Gamma[0][i];
            }

            // A'：分母是该状态在 t=0..T-2 的 γ 之和；Σ_j ξ_t(i,j) = γ_t(i)
            // 保证新行和为 1。
            std::vector<std::vector<Float64>> newTransition(
                stateCount_, std::vector<Float64>(stateCount_, 0.0));
            for (SizeType i = 0; i < stateCount_; ++i)
            {
                Float64 denominator = 0.0;
                for (SizeType t = 0; t + 1 < timeSteps; ++t)
                {
                    denominator += work.Gamma[t][i];
                }
                for (SizeType j = 0; j < stateCount_; ++j)
                {
                    if (denominator <= 0.0)
                    {
                        newTransition[i][j] = transition_[i][j];
                        continue;
                    }
                    Float64 numerator = 0.0;
                    for (SizeType t = 0; t + 1 < timeSteps; ++t)
                    {
                        const SizeType nextSymbol = static_cast<SizeType>(observations[t + 1]);
                        const Float64 logXi = work.Alpha[t][i] +
                                              transitionLog_[i][j] +
                                              emissionLog_[j][nextSymbol] +
                                              work.Beta[t + 1][j] -
                                              work.LogProbability;
                        numerator += std::exp(logXi);
                    }
                    newTransition[i][j] = numerator / denominator;
                }
            }

            // B'：分子按符号分桶累加 γ，分母是该状态在所有时刻的 γ 之和。
            std::vector<std::vector<Float64>> newEmission(
                stateCount_, std::vector<Float64>(symbolCount_, 0.0));
            for (SizeType j = 0; j < stateCount_; ++j)
            {
                Float64 denominator = 0.0;
                for (SizeType t = 0; t < timeSteps; ++t)
                {
                    denominator += work.Gamma[t][j];
                }
                for (SizeType k = 0; k < symbolCount_; ++k)
                {
                    if (denominator <= 0.0)
                    {
                        newEmission[j][k] = emission_[j][k];
                        continue;
                    }
                    Float64 numerator = 0.0;
                    for (SizeType t = 0; t < timeSteps; ++t)
                    {
                        if (static_cast<SizeType>(observations[t]) == k)
                        {
                            numerator += work.Gamma[t][j];
                        }
                    }
                    newEmission[j][k] = numerator / denominator;
                }
            }

            initial_.swap(newInitial);
            transition_.swap(newTransition);
            emission_.swap(newEmission);
            RefreshLogs();
            return true;
        }

        /// <summary>状态数；无效模型返回 0。</summary>
        [[nodiscard]] SizeType StateCount() const noexcept
        {
            return valid_ ? stateCount_ : 0;
        }

        /// <summary>观测符号数；无效模型返回 0。</summary>
        [[nodiscard]] SizeType SymbolCount() const noexcept
        {
            return valid_ ? symbolCount_ : 0;
        }
    };
}
