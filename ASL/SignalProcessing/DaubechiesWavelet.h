#pragma once

/// <summary>
/// ASL/SignalProcessing/DaubechiesWavelet.h
/// Daubechies db2 / db4 正交离散小波变换（Mallat 滤波器组，周期延拓）。
/// </summary>
/// <remarks>
/// 设计依据与取舍（为什么这样实现）：
///
/// 1) 滤波器来源。db2（p=2）的四个尺度系数有 Daubechies (1992) 给出的解析式
///    h0=(1+√3)/(4√2)、h1=(3+√3)/(4√2)、h2=(3-√3)/(4√2)、h3=(1-√3)/(4√2)；
///    db4（p=4）的八个系数取自标准 db4 表（与 MATLAB wfilters / pywt 的
///    dec_lo 反序一致，即 Daubechies 的经典 causal 顺序 h[0..2p-1]）。
///    两组系数均满足 ∑h = √2、∑h[k]h[k+2m] = δ[m,0]（正交 QMF 条件）。
///
/// 2) 高通由低通经正交镜像滤波器（QMF）得到：g[k] = (-1)^k · h[2p-1-k]。
///    这不是任意约定：正是该镜像加上 (1) 的偶移位正交性，使分析/综合滤波器组
///    满足 H(z)H(z⁻¹)+G(z)G(z⁻¹)=2 且 H(z)H(-z⁻¹)+G(z)G(-z⁻¹)=0，
///    从而保证完美重构与能量守恒。
///
/// 3) 边界采用周期延拓（circular / periodization），而不是补零或对称延拓。
///    原因：长度 N 可整除 2^layers 时，周期延拓把单层 DWT 变成一个正交的
///    N×N 循环块矩阵（正交变换），于是 Parseval 能量守恒
///      ∑x² = ∑cA² + ∑cD²
///    严格成立，且逆变换无需记录边界处理信息即可逐点还原。
///    取舍：信号首尾被人为接成环，若两端取值差异很大，会在接缝处产生
///    明显的边界细节系数（阶跃信号探针会观察到）；这是换取严格正交与
///    完美重构所付出的代价，补零/对称延拓虽更"自然"却会破坏上述两条性质。
///
/// 4) 分析的下标约定为 cA[i] = ∑_k h[k]·x[2i-k]（偶相位抽取，与 Mallat
///    快速算法 / MATLAB dwt 一致）。对应的综合必须对上采样序列做同样的
///    卷积，即 x[n] = ∑_k h[k]·cA[(n+k)/2] + g[k]·cD[(n+k)/2]（仅 n+k 为偶数时计）。
///    注意索引是 (n+k)/2 而不是 (n-k)/2：后者是与另一个分析约定
///    （x[2i+k]）配对的写法，若与分析端的 2i-k 混用会失去完美重构。
///    这一配对无需时间反转或额外延迟，层间递推也更简洁。
///
/// 5) 多层采用金字塔打包布局：[最深层的 cA | 最深层的 cD | ... | 第 1 层的 cD]，
///    总长度等于输入长度，与 Transforms 中的 Haar 多层布局保持一致，
///    因此 MultiLevelInverse 只需 coefficients 与 layers 即可逐层还原。
///
/// 6) 非法参数（消失矩非 2/4、长度非偶、系数长度非偶、长度不能整除 2^layers、
///    layers=0 以外的退化输入）返回空 List，调用方用 IsEmpty() 判断。
/// </remarks>
/// <seealso cref="ASL::SignalProcessing::Transforms::HaarForward"/>
/// <seealso cref="ASL::SignalProcessing::Transforms::HaarMultiLevel"/>

#include "../Core/Types.h"
#include "../Collections/List.h"

#include <cmath>
#include <vector>

namespace ASL::SignalProcessing
{
    /// <summary>内部实现细节：滤波器表、QMF 镜像、周期索引与下标算术。</summary>
    namespace Implementation
    {
        /// <summary>判断消失矩是否受支持（仅 db2 / db4）。</summary>
        /// <param name="vanishingMoments">消失矩个数。</param>
        /// <returns>为 2 或 4 时返回 true。</returns>
        inline bool IsSupportedVanishingMoments(UInt32 vanishingMoments) noexcept
        {
            return vanishingMoments == 2u || vanishingMoments == 4u;
        }

        /// <summary>
        /// 取低通尺度滤波系数 h[0..2p-1]（Daubechies causal 顺序）。
        /// 用函数内静态表避免每次变换都重新构造小数组。
        /// </summary>
        /// <param name="vanishingMoments">消失矩个数（2 或 4）。</param>
        /// <returns>低通系数表的常量引用；非法输入返回空表。</returns>
        inline const std::vector<Float64>& LowPassTable(UInt32 vanishingMoments)
        {
            /// <summary>db2 / p=2：由 (1±√3)/(4√2) 解析式算出的四个系数。</summary>
            static const std::vector<Float64> db2 =
            {
                0.4829629131445341,   // (1 + √3) / (4√2)
                0.8365163037378079,   // (3 + √3) / (4√2)
                0.2241438680420134,   // (3 - √3) / (4√2)
                -0.1294095225512604   // (1 - √3) / (4√2)
            };
            /// <summary>db4 / p=4：标准 db4 低通表（权威数值，与 wfilters 一致）。</summary>
            static const std::vector<Float64> db4 =
            {
                0.2303778133088965,
                0.7148465705529157,
                0.6308807679298589,
                -0.0279837694168599,
                -0.1870348117190931,
                0.0308413818355607,
                0.0328830116668852,
                -0.0105974017850690
            };
            /// <summary>非法消失矩对应的空表。</summary>
            static const std::vector<Float64> none;

            if (vanishingMoments == 2u)
            {
                return db2;
            }
            if (vanishingMoments == 4u)
            {
                return db4;
            }
            return none;
        }

        /// <summary>
        /// 由正交镜像关系生成高通系数 g[k] = (-1)^k · h[2p-1-k]。
        /// 该镜像使滤波器组满足 QMF 条件，是完美重构的代数前提。
        /// </summary>
        /// <param name="lowPass">低通系数 h[0..2p-1]。</param>
        /// <returns>等长的高通系数 g[0..2p-1]。</returns>
        inline std::vector<Float64> HighPassFromLowPass(const std::vector<Float64>& lowPass)
        {
            const SizeType taps = lowPass.size();
            std::vector<Float64> highPass(taps);
            for (SizeType k = 0; k < taps; ++k)
            {
                const Float64 sign = ((k & 1u) == 0u) ? 1.0 : -1.0;
                highPass[k] = sign * lowPass[taps - 1u - k];
            }
            return highPass;
        }

        /// <summary>
        /// 周期延拓索引：把可能为负的整数索引折叠到 [0, period)。
        /// 使用有符号中间量再取正模，避免无符号回绕导致错误索引。
        /// </summary>
        /// <param name="index">原始（可能有负）索引。</param>
        /// <param name="period">周期，必须大于 0。</param>
        /// <returns>[0, period) 内的等价索引。</returns>
        inline SizeType WrapIndex(Int64 index, SizeType period) noexcept
        {
            const Int64 length = static_cast<Int64>(period);
            Int64 wrapped = index % length;
            if (wrapped < 0)
            {
                wrapped += length;
            }
            return static_cast<SizeType>(wrapped);
        }

        /// <summary>
        /// 检查 length 能否被 2^layers 整除。逐次折半而不是先算 2^layers，
        /// 避免层数很大时整数溢出；一旦出现奇数或折半到 0 即可提前判定失败。
        /// </summary>
        /// <param name="length">待检查的长度。</param>
        /// <param name="layers">层数。</param>
        /// <returns>可整除且折半后仍非空时返回 true。</returns>
        inline bool IsDivisibleByPowerOfTwo(SizeType length, UInt32 layers) noexcept
        {
            if (length == 0u)
            {
                return false;
            }
            for (UInt32 level = 0u; level < layers; ++level)
            {
                if ((length & 1u) != 0u)
                {
                    return false;
                }
                length >>= 1;
                if (length == 0u)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>
        /// 单层分析核心：周期延拓卷积 + 偶相位下采样，返回 [cA | cD]。
        /// 前半段 cA[i] = Σ_k h[k]·x[2i-k]，后半段 cD[i] = Σ_k g[k]·x[2i-k]。
        /// </summary>
        /// <param name="input">输入信号（长度必须为正偶数）。</param>
        /// <param name="vanishingMoments">消失矩（2 或 4）。</param>
        /// <returns>长度与输入相同的打包系数 [cA | cD]。</returns>
        inline Collections::List<Float64> ForwardCore(
            const Collections::List<Float64>& input, UInt32 vanishingMoments)
        {
            const SizeType count = input.Count();
            const SizeType half = count / 2u;
            const std::vector<Float64>& lowPass = LowPassTable(vanishingMoments);
            const std::vector<Float64> highPass = HighPassFromLowPass(lowPass);
            const SizeType taps = lowPass.size();

            Collections::List<Float64> result;
            result.Resize(count, 0.0);
            for (SizeType i = 0u; i < half; ++i)
            {
                const Int64 center = static_cast<Int64>(i) * 2;
                Float64 approximation = 0.0;
                Float64 detail = 0.0;
                for (SizeType k = 0u; k < taps; ++k)
                {
                    const SizeType sampleIndex =
                        WrapIndex(center - static_cast<Int64>(k), count);
                    const Float64 sample = input[sampleIndex];
                    approximation += lowPass[k] * sample;
                    detail += highPass[k] * sample;
                }
                result[i] = approximation;
                result[half + i] = detail;
            }
            return result;
        }

        /// <summary>
        /// 单层综合核心：对 cA/cD 插零上采样后与 h/g 卷积，周期延拓还原原信号。
        /// x[n] = Σ_{n+k 偶} h[k]·cA[(n+k)/2] + g[k]·cD[(n+k)/2]；
        /// 系数下标同样按 half 取模，因为下采样后的 cA/cD 自身就是长度 half 的周期序列。
        /// </summary>
        /// <param name="coefficients">打包系数 [cA | cD]（长度必须为正偶数）。</param>
        /// <param name="vanishingMoments">消失矩（2 或 4）。</param>
        /// <returns>还原的信号，长度与 coefficients 相同。</returns>
        inline Collections::List<Float64> InverseCore(
            const Collections::List<Float64>& coefficients, UInt32 vanishingMoments)
        {
            const SizeType count = coefficients.Count();
            const SizeType half = count / 2u;
            const std::vector<Float64>& lowPass = LowPassTable(vanishingMoments);
            const std::vector<Float64> highPass = HighPassFromLowPass(lowPass);
            const SizeType taps = lowPass.size();

            Collections::List<Float64> result;
            result.Resize(count, 0.0);
            for (SizeType n = 0u; n < count; ++n)
            {
                Float64 sample = 0.0;
                for (SizeType k = 0u; k < taps; ++k)
                {
                    /// <summary>仅 n+k 为偶数时上采样序列非零。</summary>
                    if (((n + k) & 1u) != 0u)
                    {
                        continue;
                    }
                    const SizeType coefficientIndex = WrapIndex(
                        static_cast<Int64>((n + k) / 2u), half);
                    sample += lowPass[k] * coefficients[coefficientIndex] +
                              highPass[k] * coefficients[half + coefficientIndex];
                }
                result[n] = sample;
            }
            return result;
        }
    }  // namespace Implementation

    /// <summary>
    /// Daubechies db2 / db4 正交离散小波变换。
    /// 全部为静态函数，不可实例化；与 Transforms 中的 Haar 模块相互独立。
    /// </summary>
    class DaubechiesWavelet final
    {
    public:
        /// <summary>禁用实例化。</summary>
        DaubechiesWavelet() = delete;

        /// <summary>
        /// 正向单层 DWT：卷积 + 偶相位下采样，返回 [cA | cD]，各 n/2 项。
        /// 周期延拓使该变换正交，因此满足 Parseval 能量守恒。
        /// </summary>
        /// <param name="input">输入信号，长度必须为正偶数。</param>
        /// <param name="vanishingMoments">消失矩，只能为 2（db2）或 4（db4）。</param>
        /// <returns>[cA | cD]；参数非法时返回空 List。</returns>
        [[nodiscard]] static Collections::List<Float64> Forward(
            const Collections::List<Float64>& input, UInt32 vanishingMoments)
        {
            if (!Implementation::IsSupportedVanishingMoments(vanishingMoments))
            {
                return Collections::List<Float64>();
            }
            const SizeType count = input.Count();
            if (count == 0u || (count & 1u) != 0u)
            {
                return Collections::List<Float64>();
            }
            return Implementation::ForwardCore(input, vanishingMoments);
        }

        /// <summary>
        /// 反向单层 IDWT：上采样 + 卷积，拼回原信号。
        /// 与 Forward 使用同一组 h/g，故 Inverse(Forward(x)) 逐点等于 x（浮点容差内）。
        /// </summary>
        /// <param name="coefficients">Forward 输出的 [cA | cD]，长度必须为正偶数。</param>
        /// <param name="vanishingMoments">消失矩，只能为 2 或 4。</param>
        /// <returns>重构信号；参数非法时返回空 List。</returns>
        [[nodiscard]] static Collections::List<Float64> Inverse(
            const Collections::List<Float64>& coefficients, UInt32 vanishingMoments)
        {
            if (!Implementation::IsSupportedVanishingMoments(vanishingMoments))
            {
                return Collections::List<Float64>();
            }
            const SizeType count = coefficients.Count();
            if (count == 0u || (count & 1u) != 0u)
            {
                return Collections::List<Float64>();
            }
            return Implementation::InverseCore(coefficients, vanishingMoments);
        }

        /// <summary>
        /// 多层 DWT：对近似系数反复做单层分解 layers 次。
        /// 长度必须能被 2^layers 整除；返回金字塔布局
        /// [最深 cA | 最深 cD | ... | 第 1 层 cD]，总长度等于输入长度。
        /// layers=0 时不分解，原样返回输入。
        /// </summary>
        /// <param name="input">输入信号。</param>
        /// <param name="vanishingMoments">消失矩，只能为 2 或 4。</param>
        /// <param name="layers">分解层数。</param>
        /// <returns>打包的多层系数；参数非法时返回空 List。</returns>
        [[nodiscard]] static Collections::List<Float64> MultiLevelForward(
            const Collections::List<Float64>& input, UInt32 vanishingMoments, UInt32 layers)
        {
            if (!Implementation::IsSupportedVanishingMoments(vanishingMoments))
            {
                return Collections::List<Float64>();
            }
            if (layers == 0u)
            {
                return input;
            }
            if (input.IsEmpty() ||
                !Implementation::IsDivisibleByPowerOfTwo(input.Count(), layers))
            {
                return Collections::List<Float64>();
            }

            /// <summary>逐层分解：保留每层细节，仅把近似系数送入下一层。</summary>
            Collections::List<Float64> current = input;
            std::vector<Collections::List<Float64>> details;
            details.reserve(layers);
            for (UInt32 level = 0u; level < layers; ++level)
            {
                const Collections::List<Float64> packed =
                    Implementation::ForwardCore(current, vanishingMoments);
                const SizeType half = current.Count() / 2u;

                Collections::List<Float64> approximation;
                approximation.Resize(half, 0.0);
                Collections::List<Float64> detail;
                detail.Resize(half, 0.0);
                for (SizeType i = 0u; i < half; ++i)
                {
                    approximation[i] = packed[i];
                    detail[i] = packed[half + i];
                }
                details.push_back(detail);
                current = approximation;
            }

            /// <summary>打包：最深近似在前，细节由深到浅排列。</summary>
            for (SizeType level = details.size(); level > 0u; --level)
            {
                const Collections::List<Float64>& detail = details[level - 1u];
                for (SizeType i = 0u; i < detail.Count(); ++i)
                {
                    current.PushBack(detail[i]);
                }
            }
            return current;
        }

        /// <summary>
        /// 多层 IDWT：按 MultiLevelForward 的打包布局逐层由深到浅重构。
        /// 每层 cD 的长度恰等于该层近似长度，故只需 layers 与总长度即可切分。
        /// layers=0 时原样返回 coefficients。
        /// </summary>
        /// <param name="coefficients">MultiLevelForward 输出的打包系数。</param>
        /// <param name="vanishingMoments">消失矩，只能为 2 或 4。</param>
        /// <param name="layers">分解时使用的层数。</param>
        /// <returns>重构信号；参数非法时返回空 List。</returns>
        [[nodiscard]] static Collections::List<Float64> MultiLevelInverse(
            const Collections::List<Float64>& coefficients, UInt32 vanishingMoments, UInt32 layers)
        {
            if (!Implementation::IsSupportedVanishingMoments(vanishingMoments))
            {
                return Collections::List<Float64>();
            }
            if (layers == 0u)
            {
                return coefficients;
            }
            if (coefficients.IsEmpty() ||
                !Implementation::IsDivisibleByPowerOfTwo(coefficients.Count(), layers))
            {
                return Collections::List<Float64>();
            }

            /// <summary>最深层的近似长度 = 总长度 / 2^layers。</summary>
            SizeType deepest = coefficients.Count();
            for (UInt32 level = 0u; level < layers; ++level)
            {
                deepest /= 2u;
            }

            Collections::List<Float64> current;
            current.Resize(deepest, 0.0);
            for (SizeType i = 0u; i < deepest; ++i)
            {
                current[i] = coefficients[i];
            }

            /// <summary>由深到浅逐层合并当前近似与该层细节，再调用单层综合。</summary>
            SizeType cursor = deepest;
            for (UInt32 level = layers; level > 0u; --level)
            {
                const SizeType detailCount = current.Count();
                Collections::List<Float64> packed;
                packed.Resize(detailCount * 2u, 0.0);
                for (SizeType i = 0u; i < detailCount; ++i)
                {
                    packed[i] = current[i];
                    packed[detailCount + i] = coefficients[cursor + i];
                }
                cursor += detailCount;
                current = Implementation::InverseCore(packed, vanishingMoments);
            }
            return current;
        }

        /// <summary>
        /// 暴露低通尺度滤波系数 h[0..2p-1] 供外部核对。
        /// db2 为解析式四项；db4 为权威表八项（∑h=√2、∑h²=1）。
        /// </summary>
        /// <param name="vanishingMoments">消失矩，只能为 2 或 4。</param>
        /// <returns>低通系数列表；非法消失矩返回空 List。</returns>
        [[nodiscard]] static Collections::List<Float64> LowPassCoefficients(
            UInt32 vanishingMoments)
        {
            if (!Implementation::IsSupportedVanishingMoments(vanishingMoments))
            {
                return Collections::List<Float64>();
            }
            const std::vector<Float64>& table = Implementation::LowPassTable(vanishingMoments);
            return Collections::List<Float64>(table.begin(), table.end());
        }
    };
}  // namespace ASL::SignalProcessing
