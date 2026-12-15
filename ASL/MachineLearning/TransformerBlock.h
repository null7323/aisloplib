#pragma once

/// <summary>
/// ASL/MachineLearning/TransformerBlock.h —— Transformer 编码器块（Encoder Block），
/// 对应 Vaswani et al., "Attention Is All You Need", NeurIPS 2017, §3.1
/// "Encoder and Decoder Stacks" 与 §3.1.2 "Sublayer Connection / Layer Normalization"。
/// </summary>
/// <remarks>
/// 理论依据与"为什么"（全部来自 Vaswani 2017 §3.1）：
///   1. 残差连接（§3.1 "每个子层外围都有一个残差连接，后接层归一化"）：
///      out = LayerNorm(x + Sublayer(x))。残差让梯度可以绕过非线性子层直接回传，
///      缓解深层网络的梯度消失，并使恒等映射成为参数的易学初值。
///   2. LayerNorm（§3.1.2，按行 / per-token 做）：对每个样本（矩阵的一行）在特征维
///      d_model 上计算均值与有偏方差，做 gamma*(x-mean)/sqrt(var+eps)+beta。
///      与 BatchNorm 不同，它不依赖 batch 统计量，因此训练/推理行为一致、对序列长度
///      不敏感；eps 防止方差为 0 时除零。方差用"离差平方"而非 E[x^2]-mean^2 计算，
///      后者在 |x| 很大（如 1e6）时会灾难性抵消甚至溢出。
///   3. 前馈网络 FFN（§3.1.3 "Position-wise Feed-Forward Networks"）：
///      FFN(x) = max(0, x W1 + b1) W2 + b2，逐位置独立作用于 d_model 维向量，
///      隐藏维 d_ff 通常取 4*d_model。它给每个位置引入非线性与跨特征混合，
///      与仅做线性投影+注意力的子层互补，是 Transformer 主要的容量来源。
///   4. 确定性初始化：所有权重由固定 seed 的 std::mt19937_64 生成，同 seed 逐元素
///      可复现。不使用 dropout（§3.1 中 dropout 用于正则化），因为本模块的契约是
///      "纯函数式、给定输入与 seed 即完全确定"，随机失活会破坏这一契约。
///
/// 错误处理约定：构造时若 Config 非法（ModelDim=0、Heads=0、
///   ModelDim%Heads!=0、FfnDim=0、Epsilon&lt;=0 或非有限）则标记内部 invalid，
///   之后所有公开方法统一返回 0×0 空矩阵，ParameterCount() 返回 0。
///   选择"标记无效 + 返回空矩阵"而非抛异常，是为了与 Attention.h 的数值内核风格
///   保持一致：调用方可用 IsEmpty() 自行决定降级策略，构造过程绝不崩溃。
///
/// 依赖：Core/Types.h、Mathematics/Matrix.h、MachineLearning/Attention.h
///   以及标准库 &lt;random&gt;/&lt;cmath&gt;/&lt;vector&gt;。header-only。
/// </remarks>

#include "../Core/Types.h"
#include "../Mathematics/Matrix.h"
#include "Attention.h"

#include <cmath>
#include <random>
#include <vector>

namespace ASL::MachineLearning
{
    /// <summary>
    /// Transformer 编码器块：多头自注意力子层 + 位置前馈子层，各带残差与 LayerNorm。
    /// 无状态前向（权重在构造时确定），所有 Forward* 方法为 const。
    /// </summary>
    class TransformerBlock final
    {
    public:
        /// <summary>编码器块配置（Vaswani 2017 §3.1 / §3.1.3）。</summary>
        struct Config final
        {
            /// <summary>模型维度 d_model；必须能被 Heads 整除，默认 64。</summary>
            UInt32 ModelDim = 64;
            /// <summary>注意力头数 h，默认 8（base 模型取值）。</summary>
            UInt32 Heads = 8;
            /// <summary>前馈隐藏维 d_ff，默认 4*ModelDim。</summary>
            UInt32 FfnDim = 256;
            /// <summary>LayerNorm 的防除零项，必须 &gt; 0 且有限，默认 1e-5。</summary>
            Float64 Epsilon = 1e-5;
        };

        /// <summary>
        /// 构造编码器块并按固定 seed 初始化全部权重（含 FFN 的 W1/W2/b1/b2 与
        /// LayerNorm 的 gamma/beta）。
        /// </summary>
        /// <remarks>
        /// 为什么 gamma 初始化为 1、beta 初始化为 0：这是 LayerNorm 的恒等起点
        /// （标准化后不引入任何缩放/平移），既符合常见实践，也让"归一化后每行
        /// 均值≈0、方差≈1"这一数学性质可直接成立、便于对拍验证。
        /// W1 用 He 缩放 sqrt(2/d_model)（其后接 ReLU），W2 用 Xavier 缩放
        /// sqrt(1/d_ff)，b1/b2 取 0；缩放避免初始激活爆炸。
        /// 多头注意力的 W^Q/W^K/W^V/W^O 由 Attention::MultiHeadAttention 内部
        /// 以同一 seed 生成，因此整块权重完全由 seed 决定。
        /// Config 非法时不初始化权重，仅把 valid 置 false，所有方法随后返回空矩阵。
        /// </remarks>
        /// <param name="config">编码器块配置。</param>
        /// <param name="seed">确定性 PRNG 种子，默认 42。</param>
        explicit TransformerBlock(const Config& config, UInt32 seed = 42)
            : blockConfig(config)
            , blockSeed(seed)
            , valid(false)
        {
            using MatrixType = Mathematics::Matrix<Float64>;

            /// 为什么集中校验：后续所有索引与维度都假定这些不变量成立，
            /// 且 ModelDim % Heads 在 Heads==0 时会除零。
            if (config.ModelDim == 0 || config.Heads == 0 ||
                (config.ModelDim % config.Heads) != 0 ||
                config.FfnDim == 0 ||
                !(config.Epsilon > 0) || !std::isfinite(config.Epsilon))
            {
                return;
            }

            const SizeType modelDim = static_cast<SizeType>(config.ModelDim);
            const SizeType ffnDim = static_cast<SizeType>(config.FfnDim);

            /// LayerNorm 的仿射参数：gamma=1、beta=0 为恒等起点（见构造函数注释）。
            gamma = MatrixType(1, modelDim, Float64(1));
            beta = MatrixType(1, modelDim, Float64(0));

            /// FFN 偏置取 0（标准做法），权重矩阵按 fan-in 缩放后确定性填充。
            bias1 = MatrixType(1, ffnDim, Float64(0));
            bias2 = MatrixType(1, modelDim, Float64(0));
            weight1 = MatrixType(modelDim, ffnDim);
            weight2 = MatrixType(ffnDim, modelDim);

            std::mt19937_64 engine(static_cast<UInt64>(seed));
            const Float64 w1Std = std::sqrt(Float64(2) /
                                            static_cast<Float64>(modelDim));
            const Float64 w2Std = std::sqrt(Float64(1) /
                                            static_cast<Float64>(ffnDim));
            std::normal_distribution<Float64> w1Distribution(Float64(0), w1Std);
            std::normal_distribution<Float64> w2Distribution(Float64(0), w2Std);

            /// 填充顺序固定（W1 先、W2 后），顺序本身也是可复现性的一部分。
            Float64* const w1Raw = weight1.Data();
            for (SizeType i = 0; i < weight1.Count(); ++i)
            {
                w1Raw[i] = w1Distribution(engine);
            }
            Float64* const w2Raw = weight2.Data();
            for (SizeType i = 0; i < weight2.Count(); ++i)
            {
                w2Raw[i] = w2Distribution(engine);
            }

            valid = true;
        }

        /// <summary>
        /// 按行（per-token）LayerNorm：gamma*(x-mean)/sqrt(var+eps)+beta。
        /// </summary>
        /// <remarks>
        /// 依据 Vaswani 2017 §3.1.2。逐行在特征维上算均值与有偏方差（除以列数，
        /// 而非列数-1）。方差用离差平方 E[(x-mean)^2] 计算，避免对大数输入发生
        /// 灾难性抵消。输入列数必须等于 ModelDim，否则返回空矩阵。
        /// 由于 gamma=1、beta=0 是恒等起点，输出行满足均值≈0、有偏方差≈1。
        /// </remarks>
        /// <param name="input">输入矩阵 [n,ModelDim]。</param>
        /// <returns>归一化输出 [n,ModelDim]；配置非法或列数不符时为空矩阵。</returns>
        [[nodiscard]] Mathematics::Matrix<Float64> LayerNorm(
            const Mathematics::Matrix<Float64>& input) const
        {
            using MatrixType = Mathematics::Matrix<Float64>;

            if (!valid || input.IsEmpty() ||
                input.ColumnCount() != static_cast<SizeType>(blockConfig.ModelDim))
            {
                return Implementation::Invalid();
            }

            const SizeType rows = input.RowCount();
            const SizeType columns = input.ColumnCount();
            const Float64 count = static_cast<Float64>(columns);

            MatrixType result(rows, columns);
            const Float64* const source = input.Data();
            Float64* const destination = result.Data();
            const Float64* const gammaRaw = gamma.Data();
            const Float64* const betaRaw = beta.Data();

            for (SizeType row = 0; row < rows; ++row)
            {
                const Float64* const sourceRow = source + row * columns;
                Float64* const destinationRow = destination + row * columns;

                /// 均值：沿该行特征维求和后除以列数。
                Float64 mean = 0;
                for (SizeType column = 0; column < columns; ++column)
                {
                    mean += sourceRow[column];
                }
                mean /= count;

                /// 有偏方差：离差平方的均值。Epsilon 在开方前加入以杜绝除零。
                Float64 variance = 0;
                for (SizeType column = 0; column < columns; ++column)
                {
                    const Float64 deviation = sourceRow[column] - mean;
                    variance += deviation * deviation;
                }
                variance /= count;
                const Float64 inverseStd = Float64(1) /
                    std::sqrt(variance + blockConfig.Epsilon);

                /// gamma 缩放 + beta 平移，逐元素应用（ gamma=1、beta=0 时为恒等）。
                for (SizeType column = 0; column < columns; ++column)
                {
                    const Float64 normalized =
                        (sourceRow[column] - mean) * inverseStd;
                    destinationRow[column] =
                        gammaRaw[column] * normalized + betaRaw[column];
                }
            }
            return result;
        }

        /// <summary>
        /// 位置前馈网络 FFN(x)=max(0,x W1+b1) W2+b2（ReLU）。
        /// </summary>
        /// <remarks>
        /// 依据 Vaswani 2017 §3.1.3。W1 为 [ModelDim,FfnDim]、b1 为 [1,FfnDim]、
        /// W2 为 [FfnDim,ModelDim]、b2 为 [1,ModelDim]。偏置按行广播（Matrix 的
        /// operator+ 要求形状完全相同，故在 Implementation 中手动逐行相加）。
        /// ReLU 提供非线性；无 dropout 以保证确定性。
        /// </remarks>
        /// <param name="input">输入矩阵 [n,ModelDim]。</param>
        /// <returns>输出矩阵 [n,ModelDim]；配置非法或列数不符时为空矩阵。</returns>
        [[nodiscard]] Mathematics::Matrix<Float64> FeedForward(
            const Mathematics::Matrix<Float64>& input) const
        {
            using MatrixType = Mathematics::Matrix<Float64>;

            if (!valid || input.IsEmpty() ||
                input.ColumnCount() != static_cast<SizeType>(blockConfig.ModelDim))
            {
                return Implementation::Invalid();
            }

            /// 第一层投影 + 广播偏置：x W1 + b1 -> [n,FfnDim]。
            MatrixType hidden = input * weight1;
            Implementation::AddBroadcast(hidden, bias1);

            /// ReLU：max(0, z)，逐元素原地应用。
            Float64* const hiddenRaw = hidden.Data();
            for (SizeType i = 0; i < hidden.Count(); ++i)
            {
                if (hiddenRaw[i] < Float64(0)) { hiddenRaw[i] = Float64(0); }
            }

            /// 第二层投影 + 广播偏置：hidden W2 + b2 -> [n,ModelDim]。
            MatrixType output = hidden * weight2;
            Implementation::AddBroadcast(output, bias2);
            return output;
        }

        /// <summary>
        /// 单个编码器块前向：x = LayerNorm(x+MHA(x)); out = LayerNorm(x+FFN(x))。
        /// </summary>
        /// <remarks>
        /// 依据 Vaswani 2017 §3.1 的"Post-LN"子层连接顺序：每个子层输出先与输入
        /// 做残差相加，再做 LayerNorm。残差用 Matrix 自带的逐元素 operator+（见
        /// Matrix.h：operator+ 对同形状矩阵逐元素相加），无需另行实现。
        /// 多头注意力由 Attention::MultiHeadAttention 以本块的 seed 计算，
        /// 因此同 seed 下整块输出逐元素可复现。不使用 dropout。
        /// </remarks>
        /// <param name="input">输入序列 [n,ModelDim]。</param>
        /// <returns>编码器输出 [n,ModelDim]；任一子层失败时为空矩阵。</returns>
        [[nodiscard]] Mathematics::Matrix<Float64> Forward(
            const Mathematics::Matrix<Float64>& input) const
        {
            using MatrixType = Mathematics::Matrix<Float64>;

            if (!valid || input.IsEmpty() ||
                input.ColumnCount() != static_cast<SizeType>(blockConfig.ModelDim))
            {
                return Implementation::Invalid();
            }

            /// 子层一：多头自注意力 + 残差 + LayerNorm（§3.1）。
            const Attention::MultiHead attentionConfig
            {
                blockConfig.Heads,
                blockConfig.ModelDim
            };
            const MatrixType attended = Attention::MultiHeadAttention(
                input, attentionConfig, blockSeed);
            if (attended.IsEmpty()) { return Implementation::Invalid(); }
            const MatrixType sublayer1 = LayerNorm(input + attended);
            if (sublayer1.IsEmpty()) { return Implementation::Invalid(); }

            /// 子层二：位置前馈 + 残差 + LayerNorm（§3.1）。
            const MatrixType fed = FeedForward(sublayer1);
            if (fed.IsEmpty()) { return Implementation::Invalid(); }
            return LayerNorm(sublayer1 + fed);
        }

        /// <summary>
        /// 多层堆叠：把同一个编码器块连续应用 layers 次。
        /// </summary>
        /// <remarks>
        /// 选择"同一套权重复用 L 次（weight tying / 参数共享）"而非每层独立权重：
        /// 本类只有一个权重集，堆叠时反复调用 Forward 即可，参数量不随层数增长，
        /// 实现简单且确定性明确。若需每层独立权重，应构造 L 个独立 TransformerBlock
        /// 并串联，这属于调用方的编排职责。
        /// layers==0 时返回输入本身（恒等映射）。
        /// </remarks>
        /// <param name="input">输入序列 [n,ModelDim]。</param>
        /// <param name="layers">堆叠层数。</param>
        /// <returns>堆叠输出 [n,ModelDim]；配置非法或任一层失败时为空矩阵。</returns>
        [[nodiscard]] Mathematics::Matrix<Float64> ForwardStacked(
            const Mathematics::Matrix<Float64>& input, UInt32 layers) const
        {
            using MatrixType = Mathematics::Matrix<Float64>;

            if (!valid || input.IsEmpty() ||
                input.ColumnCount() != static_cast<SizeType>(blockConfig.ModelDim))
            {
                return Implementation::Invalid();
            }

            MatrixType current = input;
            for (UInt32 layer = 0; layer < layers; ++layer)
            {
                current = Forward(current);
                if (current.IsEmpty()) { return Implementation::Invalid(); }
            }
            return current;
        }

        /// <summary>返回可训练参数总量；配置非法时返回 0。</summary>
        /// <remarks>
        /// 计数口径：多头注意力 4*d_model^2（W^Q/W^K/W^V/W^O，由 Attention 内部生成）
        /// + FFN 的 d_model*d_ff + d_ff + d_ff*d_model + d_model
        /// + LayerNorm 的 gamma(d_model) + beta(d_model)。
        /// </remarks>
        /// <returns>参数个数（UInt32）。</returns>
        [[nodiscard]] UInt32 ParameterCount() const noexcept
        {
            if (!valid) { return 0; }
            const UInt64 modelDim = static_cast<UInt64>(blockConfig.ModelDim);
            const UInt64 ffnDim = static_cast<UInt64>(blockConfig.FfnDim);
            const UInt64 total =
                UInt64(4) * modelDim * modelDim +   // W^Q, W^K, W^V, W^O
                modelDim * ffnDim + ffnDim +        // W1, b1
                ffnDim * modelDim + modelDim +      // W2, b2
                modelDim + modelDim;                // gamma, beta
            return static_cast<UInt32>(total);
        }

    private:
        /// <summary>内部实现细节（对外不可见）。</summary>
        struct Implementation final
        {
            /// <summary>构造 0×0 空矩阵，作为所有非法输入/配置的统一返回值。</summary>
            /// <returns>空矩阵。</returns>
            [[nodiscard]] static Mathematics::Matrix<Float64> Invalid() noexcept
            {
                return Mathematics::Matrix<Float64>();
            }

            /// <summary>把 [1,columns] 的偏置逐行加到矩阵的每一行（广播）。</summary>
            /// <remarks>
            /// Matrix::operator+ 要求两侧形状完全相同，无法直接把 [1,c] 加到 [n,c]，
            /// 故按行主序手动累加：目标元素 (i,j) 加上 bias(0,j)。
            /// </remarks>
            /// <param name="matrix">待累加的 [n,columns] 矩阵（就地修改）。</param>
            /// <param name="bias">[1,columns] 的行偏置。</param>
            static void AddBroadcast(Mathematics::Matrix<Float64>& matrix,
                                     const Mathematics::Matrix<Float64>& bias) noexcept
            {
                const ASL::SizeType rows = matrix.RowCount();
                const ASL::SizeType columns = matrix.ColumnCount();
                const Float64* const biasRaw = bias.Data();
                Float64* const destination = matrix.Data();
                for (ASL::SizeType row = 0; row < rows; ++row)
                {
                    Float64* const destinationRow = destination + row * columns;
                    for (ASL::SizeType column = 0; column < columns; ++column)
                    {
                        destinationRow[column] += biasRaw[column];
                    }
                }
            }
        };

        /// <summary>本块配置副本。</summary>
        Config blockConfig;
        /// <summary>确定性 PRNG 种子（同时传给注意力子层）。</summary>
        UInt32 blockSeed;
        /// <summary>Config 是否合法；非法时所有方法返回空矩阵。</summary>
        bool valid;

        /// <summary>LayerNorm 仿射参数 [1,ModelDim]：gamma=1、beta=0。</summary>
        Mathematics::Matrix<Float64> gamma;
        /// <summary>LayerNorm 仿射参数 [1,ModelDim]：beta=0。</summary>
        Mathematics::Matrix<Float64> beta;

        /// <summary>FFN 第一层权重 W1 [ModelDim,FfnDim]。</summary>
        Mathematics::Matrix<Float64> weight1;
        /// <summary>FFN 第一层偏置 b1 [1,FfnDim]，初始化为 0。</summary>
        Mathematics::Matrix<Float64> bias1;
        /// <summary>FFN 第二层权重 W2 [FfnDim,ModelDim]。</summary>
        Mathematics::Matrix<Float64> weight2;
        /// <summary>FFN 第二层偏置 b2 [1,ModelDim]，初始化为 0。</summary>
        Mathematics::Matrix<Float64> bias2;
    };
}
