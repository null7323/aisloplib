#pragma once

/// <summary>
/// ASL/MachineLearning/TransformerDecoder.h —— Transformer 解码器块（Decoder Block），
/// 对应 Vaswani et al., "Attention Is All You Need", NeurIPS 2017, §3.1
/// "Decoder Stacks"：带因果掩码的多头自注意力、（可选）编码器-解码器交叉注意力、
/// 位置前馈网络三个子层，每个子层外围都有残差连接后接 LayerNorm（§3.1.2 Post-LN）。
/// </summary>
/// <remarks>
/// 为什么采用以下设计（依据 Vaswani 2017 §3.1）：
///   1. 因果性（§3.1 解码器："masking ... so that the predictions for position i
///      can depend only on the known outputs at positions less than i"）：自注意力
///      必须屏蔽 j&gt;i。Attention::MultiHeadAttention 内部固定使用非因果内核，
///      无法满足该约束，因此本类在 Implementation 中自行完成"线性投影→分头→
///      因果缩放点积→拼接→W^O"，逐头调用 Attention::CausalScaledDotProduct 施加掩码。
///   2. 交叉注意力（§3.1）：Q 来自自注意力子层输出，K/V 来自 source 序列；解码器
///      需要 attend 到全部输入位置，故不施加因果掩码，逐头调用
///      Attention::ScaledDotProduct。source 列数必须等于 ModelDim。
///   3. Step 与 Forward 严格一致：Step 把已生成前缀与单个新 token 拼接为完整序列，
///      复用同一内部前向并取最后一行。因果性保证"前缀不变则位置 i 的输出不变"，
///      因此 Step 返回值逐元素等于 Forward(prefix+newToken, source) 的最后一行，
///      不引入 KV 缓存近似带来的偏差。
///   4. 残差与 LayerNorm（§3.1.2）、FFN（§3.1.3）直接复用 TransformerBlock 的
///      const 方法 LayerNorm/FeedForward，避免重复实现与权重口径漂移。
///   5. 确定性：全部权重由固定 seed 的 std::mt19937_64 + N(0,0.02) 依序生成，
///      self/cross 的八块投影矩阵互不重复；不使用 dropout，保证给定输入与 seed
///      即完全复现。
/// 错误处理：配置非法（维度为 0、ModelDim 不能被 Heads 整除、Epsilon 非正/非有限）
///   或输入维度不匹配统一返回 0×0 空矩阵而非抛异常，与 Attention/TransformerBlock
///   的数值内核风格一致，调用方可用 IsEmpty() 自行降级。
/// 依赖：Core/Types.h、Mathematics/Matrix.h、MachineLearning/Attention.h、
///   MachineLearning/TransformerBlock.h 与标准库 &lt;random&gt;/&lt;cmath&gt;/&lt;vector&gt;。header-only。
/// </remarks>

#include "../Core/Types.h"
#include "../Mathematics/Matrix.h"
#include "Attention.h"
#include "TransformerBlock.h"

#include <cmath>
#include <random>
#include <vector>

namespace ASL::MachineLearning
{
    /// <summary>
    /// Transformer 解码器块：因果多头自注意力子层 +（可选）交叉注意力子层 +
    /// 位置前馈子层，三层均为"残差 + LayerNorm"的 Post-LN 结构（§3.1）。
    /// 权重在构造时由 seed 一次性决定，所有公开前向方法均为 const 且无状态。
    /// </summary>
    class TransformerDecoder final
    {
    public:
        /// <summary>解码器块配置（Vaswani 2017 §3.1 / §3.1.2 / §3.1.3）。</summary>
        struct Config final
        {
            /// <summary>模型维度 d_model；必须能被 Heads 整除，默认 64。</summary>
            UInt32 ModelDim = 64;
            /// <summary>注意力头数 h，默认 8（base 模型取值）。</summary>
            UInt32 Heads = 8;
            /// <summary>前馈隐藏维 d_ff，默认 256（约 4*d_model）。</summary>
            UInt32 FfnDim = 256;
            /// <summary>LayerNorm 防除零项，必须 &gt; 0 且有限，默认 1e-5。</summary>
            Float64 Epsilon = 1e-5;
            /// <summary>
            /// 是否启用交叉注意力子层；false 时跳过该子层，用于纯自回归语言解码。
            /// </summary>
            bool UseCrossAttention = true;
        };

        /// <summary>
        /// 构造解码器块并以固定 seed 初始化全部权重（自注意力与交叉注意力各四块
        /// [ModelDim,ModelDim] 投影矩阵；FFN 与 LayerNorm 由内部 TransformerBlock 生成）。
        /// </summary>
        /// <remarks>
        /// 为什么八块投影矩阵用同一个 engine 依序生成：顺序固定本身即可复现性的一部分，
        /// 且保证 self 与 cross 的 W^Q/W^K/W^V/W^O 互不相等，两个子层学到不同的投影。
        /// 标准差取 0.02 与 Attention::MultiHeadAttention 一致，避免初始 softmax 饱和。
        /// Config 非法时不初始化权重、valid 置 false，之后所有方法返回空矩阵。
        /// </remarks>
        /// <param name="config">解码器块配置。</param>
        /// <param name="seed">确定性 PRNG 种子，默认 42。</param>
        explicit TransformerDecoder(const Config& config, UInt32 seed = 42)
            : decoderConfig(config)
            , valid(false)
            // 显式构造 TransformerBlock::Config：两个 Config 虽字段同名但类型不同，
            // 且本解码器只复用其 LayerNorm/FeedForward，字段需逐项透传。
            , block(TransformerBlock::Config{
                        config.ModelDim, config.Heads, config.FfnDim, config.Epsilon},
                    seed)
        {
            using MatrixType = Mathematics::Matrix<Float64>;

            // 为什么集中校验：HeadDim 含除法，且后续所有索引都假定这些不变量成立。
            if (config.ModelDim == 0 || config.Heads == 0 ||
                (config.ModelDim % config.Heads) != 0 ||
                config.FfnDim == 0 ||
                !(config.Epsilon > 0) || !std::isfinite(config.Epsilon))
            {
                return;
            }

            const SizeType modelDim = static_cast<SizeType>(config.ModelDim);
            std::mt19937_64 engine(static_cast<UInt64>(seed));
            std::normal_distribution<Float64> normal(Float64(0), Float64(0.02));

            // 依序生成：self W^Q/W^K/W^V/W^O，随后 cross W^Q/W^K/W^V/W^O。
            const auto makeWeights = [&engine, &normal, modelDim]() -> MatrixType
            {
                MatrixType weights(modelDim, modelDim);
                Float64* const raw = weights.Data();
                for (SizeType i = 0; i < weights.Count(); ++i)
                {
                    raw[i] = normal(engine);
                }
                return weights;
            };

            selfWq = makeWeights();
            selfWk = makeWeights();
            selfWv = makeWeights();
            selfWo = makeWeights();
            crossWq = makeWeights();
            crossWk = makeWeights();
            crossWv = makeWeights();
            crossWo = makeWeights();

            valid = true;
        }

        /// <summary>
        /// 完整解码器块前向：因果自注意力 →（可选）交叉注意力 → FFN，
        /// 每个子层后接残差与 LayerNorm（Vaswani 2017 §3.1）。
        /// </summary>
        /// <remarks>
        /// 输出 [target.RowCount, ModelDim]。source 列数必须等于 ModelDim；
        /// UseCrossAttention=false 时忽略 source。任一步维度非法返回空矩阵。
        /// </remarks>
        /// <param name="target">目标序列 [n,ModelDim]。</param>
        /// <param name="source">源序列 [m,ModelDim]，交叉注意力的 K/V 来源。</param>
        /// <returns>解码输出 [n,ModelDim]；输入非法时为空矩阵。</returns>
        [[nodiscard]] Mathematics::Matrix<Float64> Forward(
            const Mathematics::Matrix<Float64>& target,
            const Mathematics::Matrix<Float64>& source) const
        {
            return ForwardCore(target, source);
        }

        /// <summary>
        /// 无源序列的纯自回归解码：等价于以空 source 调用双参数 Forward。
        /// </summary>
        /// <remarks>
        /// 当 UseCrossAttention=true 时交叉注意力必须有 K/V，空 source 会导致
        /// 维度检查失败并返回空矩阵；故本重载仅在 UseCrossAttention=false 时可用
        /// （即"UseCrossAttention 为 false 或 source 为空"的契约）。
        /// </remarks>
        /// <param name="target">目标序列 [n,ModelDim]。</param>
        /// <returns>解码输出 [n,ModelDim]；不适用或输入非法时为空矩阵。</returns>
        [[nodiscard]] Mathematics::Matrix<Float64> Forward(
            const Mathematics::Matrix<Float64>& target) const
        {
            return ForwardCore(target, Mathematics::Matrix<Float64>());
        }

        /// <summary>
        /// 单步增量解码：已生成前缀 + 一个新 token（1 行），返回 1 行输出。
        /// </summary>
        /// <remarks>
        /// 为什么拼接后复用整段前向而不是做 KV 缓存：因果注意力保证第 i 行只依赖
        /// j&lt;=i 的键/值，前缀表示在追加新 token 后保持不变，因此拼接法与
        /// Forward(prefix+newToken, source) 的最后一行逐元素严格相等；KV 缓存若与
        /// 全序列投影/归一化口径不一致则会产生偏差，这里以正确性优先，不做缓存优化。
        /// prefix 允许为空（表示从第一个 token 开始）；newToken 必须为 1 行且列数为
        /// ModelDim。Step 的返回形状恒为 [1,ModelDim]。
        /// </remarks>
        /// <param name="prefix">已生成前缀 [p,ModelDim]，可为空。</param>
        /// <param name="newToken">新 token [1,ModelDim]。</param>
        /// <param name="source">源序列 [m,ModelDim]，UseCrossAttention=false 时忽略。</param>
        /// <returns>单步输出 [1,ModelDim]；输入非法时为空矩阵。</returns>
        [[nodiscard]] Mathematics::Matrix<Float64> Step(
            const Mathematics::Matrix<Float64>& prefix,
            const Mathematics::Matrix<Float64>& newToken,
            const Mathematics::Matrix<Float64>& source) const
        {
            using MatrixType = Mathematics::Matrix<Float64>;

            if (!valid) { return Implementation::Invalid(); }
            if (newToken.IsEmpty() || newToken.RowCount() != 1 ||
                newToken.ColumnCount() != static_cast<SizeType>(decoderConfig.ModelDim))
            {
                return Implementation::Invalid();
            }

            const SizeType prefixRows = prefix.IsEmpty() ? SizeType(0) : prefix.RowCount();
            if (!prefix.IsEmpty() &&
                prefix.ColumnCount() != static_cast<SizeType>(decoderConfig.ModelDim))
            {
                return Implementation::Invalid();
            }

            // 拼接 [prefix; newToken]：逐行复制，避免依赖 Matrix 的列表构造开销。
            MatrixType full(prefixRows + 1, static_cast<SizeType>(decoderConfig.ModelDim));
            for (SizeType row = 0; row < prefixRows; ++row)
            {
                for (SizeType column = 0;
                     column < static_cast<SizeType>(decoderConfig.ModelDim); ++column)
                {
                    full(row, column) = prefix(row, column);
                }
            }
            for (SizeType column = 0;
                 column < static_cast<SizeType>(decoderConfig.ModelDim); ++column)
            {
                full(prefixRows, column) = newToken(0, column);
            }

            const MatrixType output = ForwardCore(full, source);
            if (output.IsEmpty()) { return Implementation::Invalid(); }

            // 仅取最后一行：即新 token 位置的输出 [1,ModelDim]。
            MatrixType last(1, static_cast<SizeType>(decoderConfig.ModelDim));
            for (SizeType column = 0;
                 column < static_cast<SizeType>(decoderConfig.ModelDim); ++column)
            {
                last(0, column) = output(prefixRows, column);
            }
            return last;
        }

        /// <summary>返回参与计算的可训练参数总量；配置非法时返回 0。</summary>
        /// <remarks>
        /// 计数口径（依据 Vaswani 2017 §3.1 的块结构）：
        ///   自注意力 4*d_model^2 +（启用时）交叉注意力 4*d_model^2
        ///   + FFN 的 d_model*d_ff + d_ff + d_ff*d_model + d_model
        ///   + LayerNorm 的 gamma(d_model) + beta(d_model)。
        /// 复用的内部 TransformerBlock 构造时会额外生成一套其自身未使用的注意力
        /// 投影权重（4*d_model^2），本解码器从不调用其 Forward，故不计入有效参数量；
        /// 三处 LayerNorm 共用 TransformerBlock 的一对恒等 gamma/beta（gamma=1,beta=0），
        /// 故只计一对而非三对。
        /// </remarks>
        /// <returns>参数个数（UInt32）。</returns>
        [[nodiscard]] UInt32 ParameterCount() const noexcept
        {
            if (!valid) { return 0; }
            const UInt64 modelDim = static_cast<UInt64>(decoderConfig.ModelDim);
            const UInt64 ffnDim = static_cast<UInt64>(decoderConfig.FfnDim);
            UInt64 total = UInt64(4) * modelDim * modelDim;   // 因果自注意力 MHA
            if (decoderConfig.UseCrossAttention)
            {
                total += UInt64(4) * modelDim * modelDim;      // 交叉注意力 MHA
            }
            total += modelDim * ffnDim + ffnDim;               // W1, b1
            total += ffnDim * modelDim + modelDim;             // W2, b2
            total += modelDim + modelDim;                      // gamma, beta
            return static_cast<UInt32>(total);
        }

        /// <summary>
        /// 检查注意力权重矩阵是否为合法因果掩码：上三角（列下标 &gt; 行下标）必须全为 0。
        /// </summary>
        /// <remarks>
        /// 因果性要求位置 i 对 j&gt;i 的注意力权重严格为 0（Vaswani 2017 §3.1）。
        /// 掩码经稳定 softmax 后被屏蔽位置指数下溢为 0，故用容差 1e-12 判定即可；
        /// 空矩阵不含任何有效权重，返回 false。检查覆盖任意 [n,m] 形状。
        /// </remarks>
        /// <param name="attentionWeights">注意力权重矩阵 [n,m]。</param>
        /// <returns>上三角全为 0 时 true，否则 false。</returns>
        [[nodiscard]] static bool IsCausalMaskCorrect(
            const Mathematics::Matrix<Float64>& attentionWeights)
        {
            if (attentionWeights.IsEmpty()) { return false; }
            const SizeType rows = attentionWeights.RowCount();
            const SizeType columns = attentionWeights.ColumnCount();
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType column = row + 1; column < columns; ++column)
                {
                    if (std::abs(attentionWeights(row, column)) > Float64(1e-12))
                    {
                        return false;
                    }
                }
            }
            return true;
        }

    private:
        /// <summary>内部实现细节（对外不可见）：纯函数形式，不持有实例状态。</summary>
        struct Implementation final
        {
            /// <summary>构造 0×0 空矩阵，作为所有非法输入/配置的统一返回值。</summary>
            /// <returns>空矩阵。</returns>
            [[nodiscard]] static Mathematics::Matrix<Float64> Invalid() noexcept
            {
                return Mathematics::Matrix<Float64>();
            }

            /// <summary>
            /// 多头注意力通用核心：Q/K/V 各自线性投影后分头，逐头做（非）因果注意力，
            /// 拼接后经 W^O 投影回 d_model。
            /// </summary>
            /// <remarks>
            /// 自注意力：qInput=kInput=vInput=target，causal=true（§3.1 解码器掩码）。
            /// 交叉注意力：qInput=自注意力输出，kInput=vInput=source，causal=false。
            /// 因果与非因果分别落到 Attention::CausalScaledDotProduct 与
            /// Attention::ScaledDotProduct，缩放与 softmax 稳定性由该设施保证。
            /// </remarks>
            /// <param name="wq">查询投影 [d_model,d_model]。</param>
            /// <param name="wk">键投影 [d_model,d_model]。</param>
            /// <param name="wv">值投影 [d_model,d_model]。</param>
            /// <param name="wo">输出投影 [d_model,d_model]。</param>
            /// <param name="qInput">查询输入 [n,d_model]。</param>
            /// <param name="kInput">键输入 [m,d_model]。</param>
            /// <param name="vInput">值输入 [m,d_model]。</param>
            /// <param name="causal">是否施加因果掩码。</param>
            /// <param name="heads">头数 h。</param>
            /// <param name="modelDim">模型维度 d_model。</param>
            /// <returns>输出 [n,d_model]；维度非法时为空矩阵。</returns>
            [[nodiscard]] static Mathematics::Matrix<Float64> MultiHead(
                const Mathematics::Matrix<Float64>& wq,
                const Mathematics::Matrix<Float64>& wk,
                const Mathematics::Matrix<Float64>& wv,
                const Mathematics::Matrix<Float64>& wo,
                const Mathematics::Matrix<Float64>& qInput,
                const Mathematics::Matrix<Float64>& kInput,
                const Mathematics::Matrix<Float64>& vInput,
                const bool causal,
                const UInt32 heads,
                const UInt32 modelDim)
            {
                using MatrixType = Mathematics::Matrix<Float64>;

                if (heads == 0 || modelDim == 0 || (modelDim % heads) != 0)
                {
                    return Invalid();
                }
                const SizeType headDim = static_cast<SizeType>(modelDim / heads);
                const SizeType dim = static_cast<SizeType>(modelDim);
                const SizeType n = qInput.RowCount();
                const SizeType m = kInput.RowCount();
                if (headDim == 0 || n == 0 || m == 0) { return Invalid(); }
                if (qInput.ColumnCount() != dim || kInput.ColumnCount() != dim ||
                    vInput.ColumnCount() != dim || vInput.RowCount() != m)
                {
                    return Invalid();
                }

                // 线性投影：X @ W^* -> [*, d_model]；逐行线性，不依赖序列其余行。
                const MatrixType projectedQ = qInput * wq;
                const MatrixType projectedK = kInput * wk;
                const MatrixType projectedV = vInput * wv;
                if (projectedQ.IsEmpty() || projectedK.IsEmpty() || projectedV.IsEmpty())
                {
                    return Invalid();
                }

                MatrixType concatenated(n, dim);
                for (SizeType head = 0; head < static_cast<SizeType>(heads); ++head)
                {
                    const SizeType offset = head * headDim;
                    MatrixType headQ(n, headDim);
                    MatrixType headK(m, headDim);
                    MatrixType headV(m, headDim);
                    for (SizeType row = 0; row < n; ++row)
                    {
                        for (SizeType column = 0; column < headDim; ++column)
                        {
                            headQ(row, column) = projectedQ(row, offset + column);
                        }
                    }
                    for (SizeType row = 0; row < m; ++row)
                    {
                        for (SizeType column = 0; column < headDim; ++column)
                        {
                            headK(row, column) = projectedK(row, offset + column);
                            headV(row, column) = projectedV(row, offset + column);
                        }
                    }

                    const MatrixType headOutput = causal
                        ? Attention::CausalScaledDotProduct(headQ, headK, headV)
                        : Attention::ScaledDotProduct(headQ, headK, headV);
                    if (headOutput.IsEmpty()) { return Invalid(); }

                    for (SizeType row = 0; row < n; ++row)
                    {
                        for (SizeType column = 0; column < headDim; ++column)
                        {
                            concatenated(row, offset + column) = headOutput(row, column);
                        }
                    }
                }

                return concatenated * wo;
            }
        };

        /// <summary>内部前向编排：三个子层依次经过残差 + LayerNorm。</summary>
        /// <remarks>
        /// 顺序严格对应 Vaswani 2017 §3.1 解码器块：
        ///   s = LayerNorm(target + CausalMHA(target));
        ///   c = UseCrossAttention ? LayerNorm(s + CrossMHA(s, source)) : s;
        ///   out = LayerNorm(c + FFN(c)).
        /// LayerNorm/FeedForward 复用 TransformerBlock 的 const 方法；其逐行性质
        /// 保证"前缀不变则前缀行输出不变"，从而支撑 Step 与 Forward 的一致性。
        /// </remarks>
        /// <param name="target">目标序列 [n,ModelDim]。</param>
        /// <param name="source">源序列 [m,ModelDim]。</param>
        /// <returns>解码输出 [n,ModelDim]；输入非法时为空矩阵。</returns>
        [[nodiscard]] Mathematics::Matrix<Float64> ForwardCore(
            const Mathematics::Matrix<Float64>& target,
            const Mathematics::Matrix<Float64>& source) const
        {
            using MatrixType = Mathematics::Matrix<Float64>;

            if (!valid || target.IsEmpty() ||
                target.ColumnCount() != static_cast<SizeType>(decoderConfig.ModelDim))
            {
                return Implementation::Invalid();
            }

            // 子层一：因果多头自注意力 + 残差 + LayerNorm（§3.1 掩码自注意力）。
            const MatrixType selfAttended = Implementation::MultiHead(
                selfWq, selfWk, selfWv, selfWo,
                target, target, target, true,
                decoderConfig.Heads, decoderConfig.ModelDim);
            if (selfAttended.IsEmpty()) { return Implementation::Invalid(); }
            const MatrixType sublayer1 = block.LayerNorm(target + selfAttended);
            if (sublayer1.IsEmpty()) { return Implementation::Invalid(); }

            // 子层二：交叉注意力 + 残差 + LayerNorm（§3.1，Q 来自解码器、K/V 来自编码器）。
            MatrixType sublayer2 = sublayer1;
            if (decoderConfig.UseCrossAttention)
            {
                if (source.IsEmpty() ||
                    source.ColumnCount() != static_cast<SizeType>(decoderConfig.ModelDim))
                {
                    return Implementation::Invalid();
                }
                const MatrixType crossAttended = Implementation::MultiHead(
                    crossWq, crossWk, crossWv, crossWo,
                    sublayer1, source, source, false,
                    decoderConfig.Heads, decoderConfig.ModelDim);
                if (crossAttended.IsEmpty()) { return Implementation::Invalid(); }
                sublayer2 = block.LayerNorm(sublayer1 + crossAttended);
                if (sublayer2.IsEmpty()) { return Implementation::Invalid(); }
            }

            // 子层三：位置前馈 + 残差 + LayerNorm（§3.1.3）。
            const MatrixType fed = block.FeedForward(sublayer2);
            if (fed.IsEmpty()) { return Implementation::Invalid(); }
            return block.LayerNorm(sublayer2 + fed);
        }

        /// <summary>本块配置副本。</summary>
        Config decoderConfig;
        /// <summary>Config 是否合法；非法时所有方法返回空矩阵。</summary>
        bool valid;
        /// <summary>复用的编码器块，仅调用其 LayerNorm/FeedForward（均含权重）。</summary>
        TransformerBlock block;

        /// <summary>因果自注意力投影 W^Q/W^K/W^V/W^O，各 [ModelDim,ModelDim]。</summary>
        Mathematics::Matrix<Float64> selfWq;
        Mathematics::Matrix<Float64> selfWk;
        Mathematics::Matrix<Float64> selfWv;
        Mathematics::Matrix<Float64> selfWo;

        /// <summary>交叉注意力投影 W^Q/W^K/W^V/W^O，各 [ModelDim,ModelDim]。</summary>
        Mathematics::Matrix<Float64> crossWq;
        Mathematics::Matrix<Float64> crossWk;
        Mathematics::Matrix<Float64> crossWv;
        Mathematics::Matrix<Float64> crossWo;
    };
}
