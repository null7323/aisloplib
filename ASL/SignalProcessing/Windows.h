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

            for (SizeType index = 0; index < length; ++index)
            {
                const Float64 n = static_cast<Float64>(index);
                const Float64 phase = twoPi * n / denominator;
                Float64 value = 1.0;
                switch (type)
                {
                case WindowType::Bartlett:
                    value = 1.0 - std::fabs((2.0 * n - denominator) / denominator);
                    break;
                case WindowType::Hann:
                    value = 0.5 - 0.5 * std::cos(phase);
                    break;
                case WindowType::Hamming:
                    value = 0.54 - 0.46 * std::cos(phase);
                    break;
                case WindowType::Blackman:
                    value = 0.42 - 0.5 * std::cos(phase) + 0.08 * std::cos(2.0 * phase);
                    break;
                case WindowType::BlackmanHarris:
                    value = 0.35875 - 0.48829 * std::cos(phase) +
                            0.14128 * std::cos(2.0 * phase) -
                            0.01168 * std::cos(3.0 * phase);
                    break;
                case WindowType::FlatTop:
                    // 五项系数在中心的和为 4.636；归一化到峰值 1，
                    // 使所有窗都落在 [0,1]，便于直接用于幅度校正。
                    value = (1.0 - 1.93 * std::cos(phase) + 1.29 * std::cos(2.0 * phase) -
                             0.388 * std::cos(3.0 * phase) + 0.028 * std::cos(4.0 * phase)) /
                            4.636;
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
