#pragma once

/// <summary>
/// ASL/MachineLearning/Attention.h —— Transformer 注意力机制，对应
/// Vaswani et al., "Attention Is All You Need", NeurIPS 2017, §3.2。
/// </summary>
/// <remarks>
/// 理论依据与"为什么"：
///   1. 缩放因子 1/sqrt(d_k)（§3.2 第一段）：d_k 较大时 QK^T 的点积方差随 d_k
///      线性增长，会把 softmax 推入梯度几乎为零的饱和区。除以 sqrt(d_k) 把点积
///      方差拉回 O(1)，这是原文明确要求、不可省略的步骤。
///   2. softmax 逐行稳定化：softmax 对"整行加同一常数"不变（平移不变性），因此
///      每行先减该行最大值再取 exp，使指数恒 &lt;= 0，避免 exp 大数溢出成 inf。
///      若归一化分母为 0（例如整行都是 -inf 的退化情形），退化为均匀分布，
///      保证输出始终是合法的概率分布而不是 NaN。
///   3. 因果掩码（§3.2 及解码器自回归约束）：把未来位置 j &gt; i 的分数置为足够小的
///      有限数 (-1e30)，经稳定 softmax 后其指数下溢为 0，实现"位置 i 只能看到
///      &lt;= i"。使用有限数而非 -inf 是为了与第 2 条的"减最大值"兼容：
///      (-inf) - (-inf) 会得到 NaN，而 (-1e30) - max 仍是有限负数，exp 后为 0。
///   4. 多头（§3.2.2）：把 d_model 均分为 h 份，每头在独立的 d_k = d_v =
///      d_model/h 子空间内做注意力，拼接后经 W^O 投影回 d_model；不同头可关注
///      不同表示子空间。权重由固定 seed 的确定性 PRNG 生成，保证结果可复现。
///
/// 错误处理约定：维度不合法（Heads 为 0、ModelDim 不能被 Heads 整除、X 的列数
///   与 ModelDim 不符、矩阵内外维不匹配、空矩阵等）统一返回 0×0 空矩阵而非抛异常。
///   注意力是数值内核，调用方可用 IsEmpty() 检查后自行决定降级策略。
///
/// 依赖：Core/Types.h、Mathematics/Matrix.h 以及标准库
///   &lt;random&gt;/&lt;cmath&gt;。header-only。
/// </remarks>

#include "../Core/Types.h"
#include "../Mathematics/Matrix.h"

#include <cmath>
#include <random>

namespace ASL::MachineLearning
{
    /// <summary>
    /// Transformer 注意力机制：缩放点积注意力、因果（掩码）版本与多头注意力。
    /// 所有方法均为无状态静态方法，输出形状与元素值完全由输入决定。
    /// </summary>
    class Attention final
    {
    public:
        /// <summary>
        /// 缩放点积注意力：Attention(Q,K,V) = softmax(QK^T / sqrt(d_k)) V。
        /// </summary>
        /// <remarks>
        /// Q: [n,dK]，K: [m,dK]，V: [m,dV]，输出 [n,dV]。
        /// 缩放因子 sqrt(d_k) 依据 Vaswani 2017 §3.2；softmax 按行做且先减行最大值。
        /// 维度不匹配时返回空矩阵。
        /// </remarks>
        /// <param name="Q">查询矩阵 [n,dK]。</param>
        /// <param name="K">键矩阵 [m,dK]。</param>
        /// <param name="V">值矩阵 [m,dV]。</param>
        /// <returns>注意力输出 [n,dV]；输入非法时为空矩阵。</returns>
        [[nodiscard]] static Mathematics::Matrix<Float64> ScaledDotProduct(
            const Mathematics::Matrix<Float64>& Q,
            const Mathematics::Matrix<Float64>& K,
            const Mathematics::Matrix<Float64>& V)
        {
            return Implementation::Attend(Q, K, V, false);
        }

        /// <summary>
        /// 带因果掩码的缩放点积注意力（自回归）：位置 i 只能看 &lt;= i 的位置。
        /// </summary>
        /// <remarks>
        /// 掩码通过把 j &gt; i 的分数置为 -1e30 实现（见类级注释第 3 条）。
        /// 该定义直接按"列下标 &gt; 行下标"施加，对 n == m 的自注意力即为标准因果掩码；
        /// 当 n != m 时仍按同一规则屏蔽，便于调用方自行对齐。
        /// 维度不匹配时返回空矩阵。
        /// </remarks>
        /// <param name="Q">查询矩阵 [n,dK]。</param>
        /// <param name="K">键矩阵 [m,dK]。</param>
        /// <param name="V">值矩阵 [m,dV]。</param>
        /// <returns>因果注意力输出 [n,dV]；输入非法时为空矩阵。</returns>
        [[nodiscard]] static Mathematics::Matrix<Float64> CausalScaledDotProduct(
            const Mathematics::Matrix<Float64>& Q,
            const Mathematics::Matrix<Float64>& K,
            const Mathematics::Matrix<Float64>& V)
        {
            return Implementation::Attend(Q, K, V, true);
        }

        /// <summary>零分配缩放点积注意力：输出与分数缓冲由调用方提供。</summary>
        /// <remarks>
        /// ScaledDotProduct 每次调用分配 n×m 的 scores 与 n×dV 的输出；批量推理
        /// 时这两次分配会占相当比例。本重载把两者都交给调用方，内部只做计算。
        /// 分数缓冲需 n×m 个 Float64（用 RequiredScoreScratch 查询）。
        /// 点积用 4 路部分和累加，打破单累加器的依赖链。
        /// </remarks>
        /// <returns>维度合法且缓冲足够时返回 true，否则 false 且不写输出。</returns>
        [[nodiscard]] static bool ScaledDotProductInto(
            const Mathematics::Matrix<Float64>& Q,
            const Mathematics::Matrix<Float64>& K,
            const Mathematics::Matrix<Float64>& V,
            Float64* output, Float64* scores, SizeType scoreFloats)
        {
            const SizeType n = Q.RowCount();
            const SizeType keyDim = Q.ColumnCount();
            const SizeType m = K.RowCount();
            const SizeType valueDim = V.ColumnCount();
            if (n == 0 || keyDim == 0 || m == 0 || valueDim == 0) { return false; }
            if (K.ColumnCount() != keyDim || V.RowCount() != m) { return false; }
            if (output == nullptr || scores == nullptr || scoreFloats < n * m) { return false; }
            Implementation::AttendCore(Q, K, V, false, scores, output);
            return true;
        }

        /// <summary>ScaledDotProductInto 所需的分数缓冲元素数（n×m）。</summary>
        [[nodiscard]] static constexpr SizeType RequiredScoreScratch(SizeType queries,
                                                                       SizeType keys) noexcept
        {
            return queries * keys;
        }

        /// <summary>多头注意力的配置（Vaswani 2017 §3.2.2）。</summary>
        struct MultiHead final
        {
            /// <summary>头数 h，默认 8（原文 base 模型取值）。</summary>
            UInt32 Heads = 8;
            /// <summary>模型维度 d_model，默认 64；必须能被 Heads 整除。</summary>
            UInt32 ModelDim = 64;
            /// <summary>每头维度 d_k = d_v = d_model / h。</summary>
            /// <returns>每头维度；调用方应先保证 Heads != 0。</returns>
            [[nodiscard]] constexpr UInt32 HeadDim() const noexcept { return ModelDim / Heads; }
        };

        /// <summary>
        /// 多头注意力：X[n,d_model] 经 W^Q/W^K/W^V 投影，按头切开分别做注意力，
        /// 拼接后经 W^O 投影，返回 [n,ModelDim]。
        /// </summary>
        /// <remarks>
        /// 权重均为 [ModelDim,ModelDim]，由 std::mt19937_64(seed) 与
        /// std::normal_distribution(0, 0.02) 按 W^Q、W^K、W^V、W^O 顺序确定性生成，
        /// 因此相同 seed 逐元素一致。小标准差符合常见 Transformer 初始化实践，
        /// 避免初始点积过大把 softmax 推入饱和区。
        /// 非法配置（Heads == 0、ModelDim % Heads != 0、HeadDim == 0、
        /// X 列数 != ModelDim、空矩阵）返回空矩阵。
        /// </remarks>
        /// <param name="X">输入序列 [n,ModelDim]。</param>
        /// <param name="config">多头配置。</param>
        /// <param name="seed">确定性 PRNG 种子。</param>
        /// <returns>多头注意力输出 [n,ModelDim]；配置非法时为空矩阵。</returns>
        [[nodiscard]] static Mathematics::Matrix<Float64> MultiHeadAttention(
            const Mathematics::Matrix<Float64>& X, const MultiHead& config, UInt32 seed = 42)
        {
            using MatrixType = Mathematics::Matrix<Float64>;

            const SizeType sequenceLength = X.RowCount();
            const SizeType inputDim = X.ColumnCount();
            const UInt32 heads = config.Heads;
            const UInt32 modelDim = config.ModelDim;

            // 为什么先集中校验：HeadDim() 内含除法，且后面所有索引都假定这些不变量成立。
            if (heads == 0 || modelDim == 0 || (modelDim % heads) != 0) { return Implementation::Invalid(); }
            const UInt32 headDim = config.HeadDim();
            if (headDim == 0 || sequenceLength == 0 || inputDim == 0) { return Implementation::Invalid(); }
            if (inputDim != static_cast<SizeType>(modelDim)) { return Implementation::Invalid(); }

            // 固定 seed 的确定性 PRNG：保证同一 seed 下权重矩阵逐元素可复现。
            std::mt19937_64 engine(static_cast<UInt64>(seed));
            std::normal_distribution<Float64> normal(Float64(0), Float64(0.02));
            const auto makeWeights = [&engine, &normal, modelDim]() -> MatrixType
            {
                MatrixType weights(static_cast<SizeType>(modelDim), static_cast<SizeType>(modelDim));
                Float64* const raw = weights.Data();
                for (SizeType i = 0; i < weights.Count(); ++i)
                {
                    raw[i] = normal(engine);
                }
                return weights;
            };

            // W^Q/W^K/W^V/W^O 依序生成，顺序固定也是可复现性的一部分。
            const MatrixType wq = makeWeights();
            const MatrixType wk = makeWeights();
            const MatrixType wv = makeWeights();
            const MatrixType wo = makeWeights();

            // 线性投影：X @ W^* -> [n, d_model]。
            const MatrixType projectedQ = X * wq;
            const MatrixType projectedK = X * wk;
            const MatrixType projectedV = X * wv;

            // 按头在列方向等分：头 h 占用列 [h*headDim, (h+1)*headDim)。
            // 每头独立做缩放点积注意力（§3.2.2 的并行 head）。
            MatrixType concatenated(sequenceLength, static_cast<SizeType>(modelDim));
            for (UInt32 head = 0; head < heads; ++head)
            {
                const SizeType offset = static_cast<SizeType>(head) * headDim;
                MatrixType headQ(sequenceLength, headDim);
                MatrixType headK(sequenceLength, headDim);
                MatrixType headV(sequenceLength, headDim);
                for (SizeType row = 0; row < sequenceLength; ++row)
                {
                    for (SizeType column = 0; column < headDim; ++column)
                    {
                        headQ(row, column) = projectedQ(row, offset + column);
                        headK(row, column) = projectedK(row, offset + column);
                        headV(row, column) = projectedV(row, offset + column);
                    }
                }
                const MatrixType headOutput = Implementation::Attend(headQ, headK, headV, false);
                for (SizeType row = 0; row < sequenceLength; ++row)
                {
                    for (SizeType column = 0; column < headDim; ++column)
                    {
                        concatenated(row, offset + column) = headOutput(row, column);
                    }
                }
            }

            // 拼接结果乘 W^O 投影回 d_model（§3.2.2 的最后一步）。
            return concatenated * wo;
        }

    private:
        /// <summary>内部实现细节（对外不可见）。</summary>
        struct Implementation final
        {
            /// <summary>因果掩码使用的"足够小"的有限分数。</summary>
            /// <remarks>
            /// 选用有限数而非 -inf：稳定 softmax 要计算 score - max，
            /// 若两者同为 -inf 会得到 NaN；-1e30 减去任何有限 max 仍为有限负数，
            /// exp 后下溢为 0，等价于被屏蔽。
            /// </remarks>
            static constexpr Float64 MaskedScore = Float64(-1e30);

            /// <summary>构造 0×0 空矩阵，作为所有非法输入的统一返回值。</summary>
            /// <returns>空矩阵。</returns>
            [[nodiscard]] static Mathematics::Matrix<Float64> Invalid() noexcept
            {
                return Mathematics::Matrix<Float64>();
            }

            /// <summary>对单行原地做数值稳定 softmax。</summary>
            /// <remarks>
            /// 先减行最大值（softmax 平移不变性，避免 exp 溢出），再 exp、求和、归一化。
            /// 分母为 0 或非有限时退化为均匀分布：这种情况只可能来自整行 -inf 之类
            /// 的退化输入，此时任何"合法概率分布"都无信息量，取均匀分布可避免 NaN
            /// 污染下游计算。
            /// </remarks>
            /// <param name="row">指向该行首个元素的指针。</param>
            /// <param name="count">该行元素个数（调用方保证 &gt; 0）。</param>
            static void SoftmaxRow(Float64* const row, const SizeType count) noexcept
            {
                Float64 maximum = row[0];
                for (SizeType j = 1; j < count; ++j)
                {
                    if (row[j] > maximum) { maximum = row[j]; }
                }

                Float64 denominator = 0;
                for (SizeType j = 0; j < count; ++j)
                {
                    row[j] = std::exp(row[j] - maximum);
                    denominator += row[j];
                }

                if (denominator == 0 || !std::isfinite(denominator))
                {
                    const Float64 uniform = Float64(1) / static_cast<Float64>(count);
                    for (SizeType j = 0; j < count; ++j)
                    {
                        row[j] = uniform;
                    }
                    return;
                }

                for (SizeType j = 0; j < count; ++j)
                {
                    row[j] /= denominator;
                }
            }

            /// <summary>注意力内核：计算 scores = QK^T/sqrt(d_k)，按行 softmax 后乘 V。</summary>
            /// <remarks>
            /// 显式按元素累加点积（而不是先 K.Transpose() 再矩阵乘）可以避免为转置
            /// 分配临时矩阵；两者数学上完全等价。因果标志为真时额外屏蔽 j &gt; i。
            /// </remarks>
            /// <param name="Q">查询矩阵 [n,dK]。</param>
            /// <param name="K">键矩阵 [m,dK]。</param>
            /// <param name="V">值矩阵 [m,dV]。</param>
            /// <param name="causal">是否施加因果掩码。</param>
            /// <returns>输出 [n,dV]；维度非法时为空矩阵。</returns>
            /// <summary>核心计算：分数写入 scores（n×m），结果写入 output（n×dV）。</summary>
            static void AttendCore(const Mathematics::Matrix<Float64>& Q,
                                    const Mathematics::Matrix<Float64>& K,
                                    const Mathematics::Matrix<Float64>& V,
                                    const bool causal, Float64* scores, Float64* output) noexcept
            {
                const SizeType n = Q.RowCount();
                const SizeType keyDim = Q.ColumnCount();
                const SizeType m = K.RowCount();
                const SizeType valueDim = V.ColumnCount();
                const Float64 scale = Float64(1) / std::sqrt(static_cast<Float64>(keyDim));
                const Float64* const queryData = Q.Data();
                const Float64* const keyData = K.Data();
                const Float64* const valueData = V.Data();

                for (SizeType i = 0; i < n; ++i)
                {
                    const Float64* const queryRow = queryData + i * keyDim;
                    for (SizeType j = 0; j < m; ++j)
                    {
                        if (causal && j > i)
                        {
                            scores[i * m + j] = MaskedScore;
                            continue;
                        }
                        const Float64* const keyRow = keyData + j * keyDim;
                        // 4 路部分和：单累加器会串行等待浮点加法延迟。
                        Float64 sum0 = 0, sum1 = 0, sum2 = 0, sum3 = 0;
                        SizeType d = 0;
                        for (; d + 4 <= keyDim; d += 4)
                        {
                            sum0 += queryRow[d] * keyRow[d];
                            sum1 += queryRow[d + 1] * keyRow[d + 1];
                            sum2 += queryRow[d + 2] * keyRow[d + 2];
                            sum3 += queryRow[d + 3] * keyRow[d + 3];
                        }
                        for (; d < keyDim; ++d) { sum0 += queryRow[d] * keyRow[d]; }
                        scores[i * m + j] = ((sum0 + sum1) + (sum2 + sum3)) * scale;
                    }
                    SoftmaxRow(scores + i * m, m);
                }

                // 加权求和：softmax(scores) @ V，按行 axpy，写入 output。
                for (SizeType i = 0; i < n; ++i)
                {
                    Float64* const outRow = output + i * valueDim;
                    for (SizeType c = 0; c < valueDim; ++c) { outRow[c] = 0; }
                    for (SizeType j = 0; j < m; ++j)
                    {
                        const Float64 weight = scores[i * m + j];
                        if (weight == 0) { continue; }
                        const Float64* const valueRow = valueData + j * valueDim;
                        for (SizeType c = 0; c < valueDim; ++c)
                        {
                            outRow[c] += weight * valueRow[c];
                        }
                    }
                }
            }

            /// <summary>函数 <c>Attend</c>：按参数完成对应操作。</summary>
            /// <param name="Q">输入参数 <c>Q</c>。</param>
            /// <param name="K">输入参数 <c>K</c>。</param>
            /// <param name="V">输入参数 <c>V</c>。</param>
            /// <param name="causal">输入参数 <c>causal</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static Mathematics::Matrix<Float64> Attend(
                const Mathematics::Matrix<Float64>& Q,
                const Mathematics::Matrix<Float64>& K,
                const Mathematics::Matrix<Float64>& V,
                const bool causal)
            {
                using MatrixType = Mathematics::Matrix<Float64>;

                const SizeType n = Q.RowCount();
                const SizeType keyDim = Q.ColumnCount();
                const SizeType m = K.RowCount();
                const SizeType valueDim = V.ColumnCount();

                // 集中校验所有维度不变量，后续循环即可安全使用 operator() 与 Data()。
                if (n == 0 || keyDim == 0 || m == 0 || valueDim == 0) { return Invalid(); }
                if (K.ColumnCount() != keyDim || V.RowCount() != m) { return Invalid(); }

                MatrixType scores(n, m);
                MatrixType result(n, valueDim);
                AttendCore(Q, K, V, causal, scores.Data(), result.Data());
                return result;
            }
        };
    };
}
