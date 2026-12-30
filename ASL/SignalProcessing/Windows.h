#pragma once

// ============================================================================
//  ASL/SignalProcessing/Windows.h
//  经典窗函数 —— 频谱分析、FIR 加窗设计、STFT 的预处理
//
//  约定
//  --------------------------------------------------------------------------
//    * 所有窗函数都是「周期窗」还是「对称窗」由 Create 的实现固定为对称窗
//      （分母 length - 1），这样奇数/偶数长度都严格端点对齐，便于 FIR 设计；
//    * 长度为 0 返回空列表，长度为 1 返回 {1.0}（避免除零）；
//    * Kaiser 用 parameter 作为 beta，Gaussian 用 parameter 作为 sigma
//      （相对窗长的比例，0 时取默认 0.4）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"

#include <cmath>

namespace ASL::SignalProcessing
{
    /// <summary>窗函数类型。</summary>
    enum class WindowType : UInt8
    {
        /// <summary>矩形窗（全 1）。</summary>
        Rectangular = 0,
        /// <summary>Bartlett（三角）窗。</summary>
        Bartlett = 1,
        /// <summary>Hann（升余弦）窗。</summary>
        Hann = 2,
        /// <summary>Hamming 窗。</summary>
        Hamming = 3,
        /// <summary>Blackman 窗。</summary>
        Blackman = 4,
        /// <summary>四项 Blackman-Harris 窗（旁瓣约 -92 dB）。</summary>
        BlackmanHarris = 5,
        /// <summary>五项 Flat-Top 窗（幅度精度最好、主瓣最宽）。</summary>
        FlatTop = 6,
        /// <summary>Kaiser 窗（parameter 为 beta）。</summary>
        Kaiser = 7,
        /// <summary>高斯窗（parameter 为相对标准差）。</summary>
        Gaussian = 8,
    };

    /// <summary>窗函数的构造与应用。</summary>
    class Windows final
    {
    public:
        /// <summary>禁用实例化，全部是静态函数。</summary>
        Windows() = delete;

        /// <summary>零阶修正贝塞尔函数 I0（Kaiser 窗用，级数求和）。</summary>
        /// <param name="x">自变量（非负亦可，实现按 x 的平方展开）。</param>
        /// <returns>I0(x)。</returns>
        [[nodiscard]] static Float64 BesselI0(Float64 x) noexcept
        {
            Float64 sum = 1.0;
            Float64 term = 1.0;
            const Float64 half = x * 0.5;
            const Float64 squared = half * half;
            for (Int32 k = 1; k < 64; ++k)
            {
                term *= squared / static_cast<Float64>(k * k);
                sum += term;
                if (term < sum * 1e-17)
                {
                    break;
                }
            }
            return sum;
        }

        /// <summary>
        /// 三角窗递推填充：用旋转递推生成 cos(kθ)，再用切比雪夫多项式导出各阶谐波，
        /// 把每个样本 1~4 次 <c>std::cos</c> 调用降低为常数次乘加。
        /// </summary>
        /// <param name="type">窗类型（Hann / Hamming / Blackman / BlackmanHarris / FlatTop）。</param>
        /// <param name="length">窗长度。</param>
        /// <param name="phaseStep">相邻样本的相位增量（2π/(N-1) 或 2π/N）。</param>
        /// <param name="out">长度已就绪的输出数组。</param>
        /// <remarks>
        /// 旋转矩阵正交，舍入误差随样本数线性增长（N = 10^6 时约 1e-10 相对量级），
        /// 对窗系数的用途远小于双精度有效位；索引 0 的 cos 恒为 1，端点值仍然精确。
        /// </remarks>
        static void FillTrigWindow(WindowType type, SizeType length, Float64 phaseStep,
                                   Collections::List<Float64>& out)
        {
            const Float64 cosStep = std::cos(phaseStep);
            const Float64 sinStep = std::sin(phaseStep);
            Float64 cosCurrent = 1.0;
            Float64 sinCurrent = 0.0;
            for (SizeType index = 0; index < length; ++index)
            {
                Float64 value = 1.0;
                switch (type)
                {
                case WindowType::Hann:
                    value = 0.5 - 0.5 * cosCurrent;
                    break;
                case WindowType::Hamming:
                    value = 0.54 - 0.46 * cosCurrent;
                    break;
                case WindowType::Blackman:
                {
                    const Float64 cos2 = 2.0 * cosCurrent * cosCurrent - 1.0;
                    value = 0.42 - 0.5 * cosCurrent + 0.08 * cos2;
                    break;
                }
                case WindowType::BlackmanHarris:
                {
                    const Float64 square = cosCurrent * cosCurrent;
                    const Float64 cos2 = 2.0 * square - 1.0;
                    const Float64 cos3 = cosCurrent * (4.0 * square - 3.0);
                    value = 0.35875 - 0.48829 * cosCurrent + 0.14128 * cos2 - 0.01168 * cos3;
                    break;
                }
                case WindowType::FlatTop:
                {
                    const Float64 square = cosCurrent * cosCurrent;
                    const Float64 cos2 = 2.0 * square - 1.0;
                    const Float64 cos3 = cosCurrent * (4.0 * square - 3.0);
                    const Float64 cos4 = 8.0 * square * square - 8.0 * square + 1.0;
                    value = (1.0 - 1.93 * cosCurrent + 1.29 * cos2 - 0.388 * cos3 +
                             0.028 * cos4) /
                            4.636;
                    break;
                }
                default:
                    break;
                }
                out[index] = value;
                const Float64 nextCos = cosCurrent * cosStep - sinCurrent * sinStep;
                sinCurrent = sinCurrent * cosStep + cosCurrent * sinStep;
                cosCurrent = nextCos;
            }
        }

        /// <summary>该窗类型是否可用三角递推填充（只有纯余弦组合的窗适用）。</summary>
        /// <param name="type">窗类型。</param>
        /// <returns>适用时返回 true。</returns>
        [[nodiscard]] static bool IsTrigWindow(WindowType type) noexcept
        {
            return type == WindowType::Hann || type == WindowType::Hamming ||
                   type == WindowType::Blackman || type == WindowType::BlackmanHarris ||
                   type == WindowType::FlatTop;
        }

        /// <summary>生成长度为 length 的对称窗。</summary>
        /// <param name="type">窗类型。</param>
        /// <param name="length">采样点数。</param>
        /// <param name="parameter">Kaiser 的 beta 或 Gaussian 的 sigma 比例。</param>
        /// <returns>窗系数列表。</returns>
        [[nodiscard]] static Collections::List<Float64> Create(
            WindowType type, SizeType length, Float64 parameter = 0.0)
        {
            Collections::List<Float64> result;
            if (length == 0)
            {
                return result;
            }
            result.Resize(length, 0.0);
            if (length == 1)
            {
                result[0] = 1.0;
                return result;
            }
            const Float64 denominator = static_cast<Float64>(length - 1);
            const Float64 twoPi = 6.283185307179586476925286766559;
            const Float64 beta = parameter;
            const Float64 sigma = parameter > 0.0 ? parameter : 0.4;
            const Float64 i0Beta = BesselI0(beta);

            if (IsTrigWindow(type))
            {
                FillTrigWindow(type, length, twoPi / denominator, result);
                return result;
            }

            for (SizeType index = 0; index < length; ++index)
            {
                const Float64 n = static_cast<Float64>(index);
                Float64 value = 1.0;
                switch (type)
                {
                case WindowType::Bartlett:
                    value = 1.0 - std::fabs((2.0 * n - denominator) / denominator);
                    break;
                case WindowType::Kaiser:
                {
                    const Float64 ratio = (2.0 * n - denominator) / denominator;
                    value = BesselI0(beta * std::sqrt(std::fmax(0.0, 1.0 - ratio * ratio))) / i0Beta;
                    break;
                }
                case WindowType::Gaussian:
                {
                    const Float64 centered = (n - denominator * 0.5) / (sigma * denominator * 0.5);
                    value = std::exp(-0.5 * centered * centered);
                    break;
                }
                case WindowType::Rectangular:
                default:
                    value = 1.0;
                    break;
                }
                result[index] = value;
            }
            return result;
        }

        /// <summary>对样本原地加窗。</summary>
        /// <param name="samples">样本序列，长度保持不变。</param>
        /// <param name="type">窗类型。</param>
        /// <param name="parameter">Kaiser 的 beta 或 Gaussian 的 sigma 比例。</param>
        static void ApplyInPlace(Collections::List<Float64>& samples, WindowType type,
                                 Float64 parameter = 0.0)
        {
            const Collections::List<Float64> window = Create(type, samples.Count(), parameter);
            for (SizeType index = 0; index < samples.Count(); ++index)
            {
                samples[index] *= window[index];
            }
        }

        /// <summary>相干增益（窗系数均值）。</summary>
        /// <param name="window">窗系数。</param>
        /// <returns>均值；空窗返回 0。</returns>
        [[nodiscard]] static Float64 CoherentGain(const Collections::List<Float64>& window) noexcept
        {
            if (window.IsEmpty())
            {
                return 0.0;
            }
            Float64 sum = 0.0;
            for (SizeType index = 0; index < window.Count(); ++index)
            {
                sum += window[index];
            }
            return sum / static_cast<Float64>(window.Count());
        }

        /// <summary>噪声带宽对应的能量和（系数平方和）。</summary>
        /// <param name="window">窗系数。</param>
        /// <returns>平方和；空窗返回 0。</returns>
        [[nodiscard]] static Float64 Energy(const Collections::List<Float64>& window) noexcept
        {
            Float64 sum = 0.0;
            for (SizeType index = 0; index < window.Count(); ++index)
            {
                sum += window[index] * window[index];
            }
            return sum;
        }
    };
}  // namespace ASL::SignalProcessing
